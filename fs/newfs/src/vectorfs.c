#define _XOPEN_SOURCE 700
#include "vectorfs.h"
#include "bonus.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
struct ranked_document { const char *source; double rate; };
static int compare(const void *a, const void *b) {
    // Bonous 3 Code, Bonus 3
    const struct ranked_document *x = a, *y = b;
    if (x->rate != y->rate) return x->rate > y->rate ? -1 : 1;
    return strcmp(x->source, y->source);
    // 提前写好的排名规则
}

int vectorfs_search(const char *query, struct vectorfs_result results[VECTORFS_TOP_K], size_t *count) {
    // Bonous 3 Code, Bonus 3
    // 猫，馆长的白板，实际抄写的行数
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
    // Bonous 3 Code, Bonus 3
    // path 是最开始的淳朴的完整的原本的路径，query 是查询字符串，rank 是排名，target 是结果路径
    // 在 kind = 2 的时候，使用 result_target
    const struct vectorfs_result *results;
    size_t count;
    CHECK(vectorfs_cache_get(query, &results, &count));
    if (rank >= count) return -ENOENT;
    // 不能问一个没有记录的 rank
    char name[VECTORFS_RESULT_NAME_MAX];
    CHECK(vectorfs_result_name(&results[rank], name, sizeof(name)));
    size_t len = strlen(path);
    while (len && path[len-1] == '/') len--;
    // 跳过路径末尾的斜杠
    size_t start = len;
    while (start && path[start-1] != '/') start--;
    if (strlen(name) != len-start || strncmp(path+start, name, len-start)) return -ENOENT;
    return vectorfs_result_target(&results[rank], target, VECTORFS_TARGET_MAX);
}

int vectorfs_getattr(const char *path, struct stat *st) {
    // Bonous 3 Code, Bonus 3
    memset(st, 0, sizeof(*st));
    char *query = NULL; double rate; size_t rank;
    int kind = vectorfs_parse_path(path, &query, &rate, &rank), ret = 0;
    // vectorfs_parse_path() 解析路径，返回 kind 表示路径类型，query 是查询字符串，rate 是评分，rank 是排名
    // kind = 0 表示根目录，kind = 1 表示查询目录，kind = 2 表示结果文件
    if (kind < 0) { free(query); return kind; } // 非法
    if (kind < 2) { st->st_mode = S_IFDIR | 0555; st->st_nlink = 2; }  //直接返回只读目录
    else {
        char target[VECTORFS_TARGET_MAX];
        ret = result_target(path, query, rank, target);
        if (!ret) { st->st_mode = S_IFLNK | 0777; st->st_nlink = 1; st->st_size = strlen(target); }
    }
    st->st_uid = getuid(); st->st_gid = getgid();
    free(query); return ret;
}

int vectorfs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi) {
    // Bonous 3 Code, Bonus 3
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

/*
    一个面对 ls -l "$M/.search/cat" 的典型的输出是：

    lrwxrwxrwx 1 root root 21 ... 1.000000__00 -> ../../documents/a.txt
    lrwxrwxrwx 1 root root 24 ... 0.948683__01 -> ../../documents/os/a.txt
    lrwxrwxrwx 1 root root 21 ... 0.000000__02 -> ../../documents/b.txt
    其中，0.948683__01 由 vectorfs_result_name() 生成，
    ../../documents/os/a.txt 由 vectorfs_readlink() 生成，
    左边的一串是属性，由 vectorfs_getattr() 生成。
*/ 


int vectorfs_readlink(const char *path, char *buf, size_t size) {
    // Bonous 3 Code, Bonus 3
    if (!buf || !size) return -EINVAL;
    char *query = NULL; double rate; size_t rank;
    int kind = vectorfs_parse_path(path, &query, &rate, &rank), ret;
    if (kind != 2) { free(query); return kind < 0 ? kind : -EINVAL; }
    char target[VECTORFS_TARGET_MAX];
    ret = result_target(path, query, rank, target);
    if (!ret) { size_t n = strlen(target); if (n >= size) n = size-1; memcpy(buf, target, n); buf[n] = 0; }
    free(query); return ret;
}
