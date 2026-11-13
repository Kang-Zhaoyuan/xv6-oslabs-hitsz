#define _XOPEN_SOURCE 700
#include "vectorfs.h"
#include "bonus.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
struct ranked_document { const char *source; double rate; };
static int compare(const void *a, const void *b) {
    const struct ranked_document *x = a, *y = b;
    if (x->rate != y->rate) return x->rate > y->rate ? -1 : 1;
    return strcmp(x->source, y->source);
}
int vectorfs_search(const char *query, struct vectorfs_result results[VECTORFS_TOP_K], size_t *count) {
    struct vectorfs_document *docs = NULL;
    size_t n = 0; *count = 0;
    CHECK(vectorfs_load_documents(&docs, &n));
    if (!n) { vectorfs_documents_free(docs, n); return 0; }
    struct ranked_document *ranked = calloc(n, sizeof(*ranked));
    if (!ranked) { vectorfs_documents_free(docs, n); return -ENOMEM; }
    float vector[VECTORFS_DIMENSION];
    int ret = vectorfs_embed(query, strlen(query), vector);
    if (ret < 0) goto done;
    for (size_t i = 0; i < n; i++) {
        ranked[i].source = docs[i].relative_path;
        ranked[i].rate = vectorfs_similarity(vector, docs[i].embedding);
    }
    qsort(ranked, n, sizeof(*ranked), compare);
    size_t k = n < VECTORFS_TOP_K ? n : VECTORFS_TOP_K;
    for (size_t i = 0; i < k; i++) {
        if (strlen(ranked[i].source) >= sizeof(results[i].source)) { ret = -ENAMETOOLONG; goto done; }
        strcpy(results[i].source, ranked[i].source);
        results[i].rate = ranked[i].rate; results[i].rank = i;
    }
    *count = k;
done:
    free(ranked); vectorfs_documents_free(docs, n); return ret;
}
static int result_target(const char *path, const char *query, size_t rank, char target[VECTORFS_TARGET_MAX]) {
    const struct vectorfs_result *results;
    size_t count;
    CHECK(vectorfs_cache_get(query, &results, &count));
    if (rank >= count) return -ENOENT;
    char name[VECTORFS_RESULT_NAME_MAX];
    CHECK(vectorfs_result_name(&results[rank], name, sizeof(name)));
    size_t len = strlen(path);
    while (len && path[len-1] == '/') len--;
    size_t start = len;
    while (start && path[start-1] != '/') start--;
    if (strlen(name) != len-start || strncmp(path+start, name, len-start)) return -ENOENT;
    return vectorfs_result_target(&results[rank], target, VECTORFS_TARGET_MAX);
}
int vectorfs_getattr(const char *path, struct stat *st) {
    memset(st, 0, sizeof(*st));
    char *query = NULL; double rate; size_t rank;
    int kind = vectorfs_parse_path(path, &query, &rate, &rank), ret = 0;
    if (kind < 0) { free(query); return kind; }
    if (kind < 2) { st->st_mode = S_IFDIR | 0555; st->st_nlink = 2; }
    else {
        char target[VECTORFS_TARGET_MAX];
        ret = result_target(path, query, rank, target);
        if (!ret) { st->st_mode = S_IFLNK | 0777; st->st_nlink = 1; st->st_size = strlen(target); }
    }
    st->st_uid = getuid(); st->st_gid = getgid();
    free(query); return ret;
}
int vectorfs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi) {
    (void)fi;
    if (offset < 0) return -EINVAL;
    char *query = NULL; double rate; size_t rank;
    int kind = vectorfs_parse_path(path, &query, &rate, &rank), ret = 0;
    if (kind < 0) { free(query); return kind; }
    if (kind == 2) { free(query); return -ENOTDIR; }
    const struct vectorfs_result *results = NULL; size_t count = 0;
    if (kind == 1 && (ret = vectorfs_cache_get(query, &results, &count)) < 0) { free(query); return ret; }
    for (uint64_t i = offset; i < count+2; i++) {
        char name[VECTORFS_RESULT_NAME_MAX];
        if (i < 2) strcpy(name, i ? ".." : ".");
        else if ((ret = vectorfs_result_name(&results[i-2], name, sizeof(name))) < 0) break;
        if (filler(buf, name, NULL, i+1)) break;
    }
    free(query); return ret;
}
int vectorfs_readlink(const char *path, char *buf, size_t size) {
    if (!buf || !size) return -EINVAL;
    char *query = NULL; double rate; size_t rank;
    int kind = vectorfs_parse_path(path, &query, &rate, &rank), ret;
    if (kind != 2) { free(query); return kind < 0 ? kind : -EINVAL; }
    char target[VECTORFS_TARGET_MAX];
    ret = result_target(path, query, rank, target);
    if (!ret) { size_t n = strlen(target); if (n >= size) n = size-1; memcpy(buf, target, n); buf[n] = 0; }
    free(query); return ret;
}
