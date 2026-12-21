#define _XOPEN_SOURCE 700
#include "checkpointfs.h"
#include "bonus.h"
#include "newfs.h"
static void parent_path(const char *path, char *parent) {
    strcpy(parent, path); char *slash = strrchr(parent, '/');
    if (slash == parent) slash[1] = 0; else *slash = 0;
}
static int copy_file(const char *source, const char *target) {
    // Bonous 2 Code, Bonus 2
    struct stat st, dest;
    int ret = newfs_getattr(source, &st);
    if (ret < 0) return ret;
    if (!S_ISREG(st.st_mode)) return -EISDIR;
    // st.st_mode 里面展示了文件的权限，如果不是普通文件，直接拒绝继续。
    ret = newfs_getattr(target, &dest);
    if (!ret) return -EEXIST;
    if (ret != -ENOENT) return ret;
    if ((ret = newfs_mknod(target, S_IFREG | 0644, 0)) < 0) return ret;
    // S_IFREG 表示普通文件，0644 表示权限 rw-r--r--，即拥有者可以读可以写，但是其他人只能读，不能写。
    // S_ISREG stands for is regular,
    // EISDIR stands for is directory, and this is an ERROR message
    // ENOENT stands for no such file or directory
    char buf[4096]; struct fuse_file_info fi = {0};
    for (off_t pos = 0; pos < st.st_size;) {
        size_t take = st.st_size-pos < (off_t)sizeof(buf) ? (size_t)(st.st_size-pos) : sizeof(buf);
        int n = newfs_read(source, buf, take, pos, &fi);
        // 从 source 的 pos 字节开始，读取 take 字节到 buf 中，返回实际读取的字节数 n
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
    // newfs_write 以及 newfs_read 的五元组：
    // 操作谁，缓冲区，字节长度，开始操作的位置（偏移量），文件信息指针
fail:
    newfs_unlink(target);
    return ret;
}
int checkpointfs_create(const char *source, const char *id) {
    // Bonous 2 Code, Bonus 2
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
    // Bonous 2 Code, Bonus 2
    char from[CHECKPOINTFS_PATH_MAX], to[CHECKPOINTFS_PATH_MAX];
    CHECK(checkpointfs_path(source, source_id, from, sizeof(from)));
    CHECK(checkpointfs_path(source, target_id, to, sizeof(to)));
    return copy_file(from, to);
    // 从一个快照复制到另一个快照，源快照和目标快照都在同一个工作文件下
}
int checkpointfs_restore(const char *source, const char *hist_id, const char *new_id) {
    // Bonous 2 Code, Bonus 2
    struct stat st;
    CHECK(newfs_getattr(source, &st));
    if (!S_ISREG(st.st_mode)) return -EISDIR;
    char target[CHECKPOINTFS_PATH_MAX];
    CHECK(checkpointfs_path(source, new_id, target, sizeof(target)));
    // checkpointfs_path 生成目标快照的路径，并且检查路径是否合法
    CHECK(checkpointfs_copy(source, hist_id, new_id));
    // checkpointfs_copy 将历史快照复制到新的快照路径
    // Keep the old inode open until the replacement link succeeds.
    struct fuse_file_info old = {0};
    int ret = newfs_open(source, &old);  // 计数+1, 保持旧的 inode 打开，直到替换链接成功
    if (ret < 0) { newfs_unlink(target); return ret; }
    ret = newfs_unlink(source); // 牛逼1：删掉老的路径
    if (!ret) {
        ret = newfs_link(target, source); // 牛逼2：创建新的路径，指向新快照
        if (ret < 0) {
            struct newfs_inode *parent, *node;
            char name[MAX_NAME_LEN];
            if (!newfs_node_for_io(source, &old, &node) && !newfs_parent(source, &parent, name) &&
                !newfs_dir_add(parent, name, node->disk.ino)) {
                node->disk.nlink++; node->dirty = 1;
            }
        }
    }
    newfs_release(source, &old);  // 计数-1, 释放旧的 inode
    if (ret < 0) newfs_unlink(target);
    return ret;
}
