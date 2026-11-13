#define _XOPEN_SOURCE 700
#include "checkpointfs.h"
#include "bonus.h"
#include "newfs.h"
static void parent_path(const char *path, char *parent) {
    strcpy(parent, path); char *slash = strrchr(parent, '/');
    if (slash == parent) slash[1] = 0; else *slash = 0;
}
static int copy_file(const char *source, const char *target) {
    struct stat st, dest;
    int ret = newfs_getattr(source, &st);
    if (ret < 0) return ret;
    if (!S_ISREG(st.st_mode)) return -EISDIR;
    ret = newfs_getattr(target, &dest);
    if (!ret) return -EEXIST;
    if (ret != -ENOENT) return ret;
    if ((ret = newfs_mknod(target, S_IFREG | 0644, 0)) < 0) return ret;
    char buf[4096]; struct fuse_file_info fi = {0};
    for (off_t pos = 0; pos < st.st_size;) {
        size_t take = st.st_size-pos < (off_t)sizeof(buf) ? (size_t)(st.st_size-pos) : sizeof(buf);
        int n = newfs_read(source, buf, take, pos, &fi);
        if (n <= 0) { ret = n < 0 ? n : -EIO; goto fail; }
        size_t done = 0;
        while (done < (size_t)n) {
            ret = newfs_write(target, buf+done, n-done, pos+done, &fi);
            if (ret <= 0) { if (!ret) ret = -EIO; goto fail; }
            done += ret;
        }
        pos += n;
    }
    return 0;
fail:
    newfs_unlink(target);
    return ret;
}
int checkpointfs_create(const char *source, const char *id) {
    char target[CHECKPOINTFS_PATH_MAX], parent[CHECKPOINTFS_PATH_MAX];
    struct stat st;
    CHECK(checkpointfs_path(source, id, target, sizeof(target)));
    CHECK(newfs_getattr(source, &st));
    if (!S_ISREG(st.st_mode)) return -EISDIR;
    parent_path(target, parent);
    int ret = newfs_getattr(parent, &st);
    if (ret == -ENOENT) { CHECK(newfs_mkdir(parent, 0755)); }
    else if (ret < 0) return ret;
    else if (!S_ISDIR(st.st_mode)) return -ENOTDIR;
    return copy_file(source, target);
}
int checkpointfs_copy(const char *source, const char *source_id, const char *target_id) {
    char from[CHECKPOINTFS_PATH_MAX], to[CHECKPOINTFS_PATH_MAX];
    CHECK(checkpointfs_path(source, source_id, from, sizeof(from)));
    CHECK(checkpointfs_path(source, target_id, to, sizeof(to)));
    return copy_file(from, to);
}
int checkpointfs_restore(const char *source, const char *hist_id, const char *new_id) {
    struct stat st;
    CHECK(newfs_getattr(source, &st));
    if (!S_ISREG(st.st_mode)) return -EISDIR;
    char target[CHECKPOINTFS_PATH_MAX];
    CHECK(checkpointfs_path(source, new_id, target, sizeof(target)));
    CHECK(checkpointfs_copy(source, hist_id, new_id));
    /* Keep the old inode open until the replacement link succeeds. */
    struct fuse_file_info old = {0};
    int ret = newfs_open(source, &old);
    if (ret < 0) { newfs_unlink(target); return ret; }
    ret = newfs_unlink(source);
    if (!ret) {
        ret = newfs_link(target, source);
        if (ret < 0) {
            struct newfs_inode *parent, *node;
            char name[MAX_NAME_LEN];
            if (!newfs_node_for_io(source, &old, &node) && !newfs_parent(source, &parent, name) &&
                !newfs_dir_add(parent, name, node->disk.ino)) {
                node->disk.nlink++; node->dirty = 1;
            }
        }
    }
    newfs_release(source, &old);
    if (ret < 0) newfs_unlink(target);
    return ret;
}
