#define _XOPEN_SOURCE 700
#include "newfs.h"
#include <limits.h>
int newfs_node_for_io(const char *path, struct fuse_file_info *fi, struct newfs_inode **out) {
    if (fi && fi->fh && fi->fh <= NEWFS_NINODES) {
        *out = super.nodes[fi->fh-1];
        return *out ? 0 : -EBADF;
    }
    return newfs_lookup(path, out);
}
int newfs_read(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi) {
    if (offset < 0) return -EINVAL;
    struct newfs_inode *node;
    int ret = newfs_node_for_io(path, fi, &node);
    if (ret < 0) return ret;
    if (!S_ISREG(node->disk.mode)) return -EISDIR;
    if ((uint64_t)offset >= node->disk.size) return 0;
    if (size > node->disk.size-offset) size = node->disk.size-offset;
    return newfs_io(node, buf, size, (uint32_t)offset, 0);
}
int newfs_write(const char *path, const char *buf, size_t size, off_t offset, struct fuse_file_info *fi) {
    if (offset < 0) return -EINVAL;
    if (size > INT_MAX || (uint64_t)offset+size > (uint64_t)NEWFS_MAX_BLOCKS*NEWFS_BSIZE) return -EFBIG;
    struct newfs_inode *node;
    int ret = newfs_node_for_io(path, fi, &node);
    if (ret < 0) return ret;
    if (!S_ISREG(node->disk.mode)) return -EISDIR;
    if (!size) return 0;
    uint32_t old_size = node->disk.size;
    if ((uint64_t)offset+size > old_size) {
        ret = newfs_resize(node, (uint32_t)(offset+size));
        if (ret < 0) return ret;
    }
    ret = newfs_io(node, (void *)buf, size, offset, 1);
    if (ret < 0 && node->disk.size > old_size) newfs_resize(node, old_size);
    return ret;
}
int newfs_truncate(const char *path, off_t size) {
    if (size < 0) return -EINVAL;
    if ((uint64_t)size > (uint64_t)NEWFS_MAX_BLOCKS*NEWFS_BSIZE) return -EFBIG;
    struct newfs_inode *node;
    int ret = newfs_lookup(path, &node);
    if (ret < 0) return ret;
    if (!S_ISREG(node->disk.mode)) return -EISDIR;
    return newfs_resize(node, size);
}
static void unreference(struct newfs_inode *node) {
    node->disk.nlink--; node->dirty = 1;
    if (!node->disk.nlink && !node->opens) newfs_drop(node);
}
static int remove_node(const char *path, int directory) {
    struct newfs_inode *parent, *node;
    char name[MAX_NAME_LEN];
    int ret = newfs_parent(path, &parent, name);
    if (ret < 0 || (ret = newfs_lookup(path, &node)) < 0) return ret;
    if (directory && !S_ISDIR(node->disk.mode)) return -ENOTDIR;
    if (!directory && S_ISDIR(node->disk.mode)) return -EISDIR;
    if (directory && node->disk.dir_count) return -ENOTEMPTY;
    if ((ret = newfs_dir_remove(parent, name)) < 0) return ret;
    unreference(node);
    return 0;
}
int newfs_unlink(const char *path) { return remove_node(path, 0); }
int newfs_rmdir(const char *path) { return remove_node(path, 1); }
int newfs_link(const char *source, const char *target) {
    struct newfs_inode *node, *parent;
    char name[MAX_NAME_LEN];
    int ret = newfs_lookup(source, &node);
    if (ret < 0) return ret;
    if (S_ISDIR(node->disk.mode)) return -EPERM;
    if (node->disk.nlink == UINT32_MAX) return -EMLINK;
    if ((ret = newfs_parent(target, &parent, name)) < 0 ||
        (ret = newfs_dir_add(parent, name, node->disk.ino)) < 0) return ret;
    node->disk.nlink++; node->dirty = 1;
    return 0;
}
int newfs_rename(const char *from, const char *to) {
    struct newfs_inode *node, *old_parent, *new_parent, *victim = NULL;
    char old_name[MAX_NAME_LEN], new_name[MAX_NAME_LEN];
    int ret = newfs_lookup(from, &node);
    if (ret < 0 || (ret = newfs_parent(from, &old_parent, old_name)) < 0 ||
        (ret = newfs_parent(to, &new_parent, new_name)) < 0) return ret;
    if (S_ISDIR(node->disk.mode)) {
        /* Walk ancestors by inode identity, rejecting a directory cycle. */
        char parent_path[4096];
        if (strlen(to) >= sizeof(parent_path)) return -ENAMETOOLONG;
        strcpy(parent_path, to);
        char *slash;
        while ((slash = strrchr(parent_path, '/')) != NULL) {
            if (slash == parent_path) parent_path[1] = 0; else *slash = 0;
            struct newfs_inode *ancestor;
            if ((ret = newfs_lookup(parent_path, &ancestor)) < 0) return ret;
            if (ancestor == node) return -EINVAL;
            if (slash == parent_path) break;
        }
    }
    uint32_t index = 0;
    struct newfs_dentry existing;
    ret = newfs_dir_find(new_parent, new_name, &existing, &index);
    if (!ret) {
        if ((ret = newfs_load(existing.ino, &victim)) < 0) return ret;
        if (victim == node) return 0;
        if (S_ISDIR(node->disk.mode) && !S_ISDIR(victim->disk.mode)) return -ENOTDIR;
        if (!S_ISDIR(node->disk.mode) && S_ISDIR(victim->disk.mode)) return -EISDIR;
        if (S_ISDIR(victim->disk.mode) && victim->disk.dir_count) return -ENOTEMPTY;
        existing.ino = node->disk.ino;
        if ((ret = newfs_io(new_parent, &existing, sizeof(existing), index*sizeof(existing), 1)) < 0) return ret;
    } else if (ret == -ENOENT) {
        /* Same-directory rename requires no extra directory capacity. */
        if (old_parent == new_parent) {
            if ((ret = newfs_dir_find(old_parent, old_name, &existing, &index)) < 0) return ret;
            strcpy(existing.name, new_name);
            ret = newfs_io(old_parent, &existing, sizeof(existing), index*sizeof(existing), 1);
            return ret < 0 ? ret : 0;
        }
        if ((ret = newfs_dir_add(new_parent, new_name, node->disk.ino)) < 0) return ret;
    } else return ret;
    if ((ret = newfs_dir_remove(old_parent, old_name)) < 0) return ret;
    if (victim) unreference(victim);
    return 0;
}
int newfs_open(const char *path, struct fuse_file_info *fi) {
    struct newfs_inode *node;
    int ret = newfs_lookup(path, &node);
    if (ret < 0) return ret;
    if (!S_ISREG(node->disk.mode)) return -EISDIR;
    if (fi) { fi->fh = node->disk.ino+1; node->opens++; }
    return 0;
}
int newfs_release(const char *path, struct fuse_file_info *fi) {
    (void)path;
    if (!fi || !fi->fh) return 0;
    struct newfs_inode *node;
    int ret = newfs_node_for_io(path, fi, &node);
    if (ret < 0) return ret;
    if (node->opens) node->opens--;
    fi->fh = 0;
    if (!node->opens && !node->disk.nlink) newfs_drop(node);
    return 0;
}
int newfs_opendir(const char *path, struct fuse_file_info *fi) {
    (void)fi; struct newfs_inode *node;
    int ret = newfs_lookup(path, &node);
    if (ret < 0) return ret;
    return S_ISDIR(node->disk.mode) ? 0 : -ENOTDIR;
}
int newfs_access(const char *path, int mask) {
    struct newfs_inode *node;
    int ret = newfs_lookup(path, &node);
    if (ret < 0) return ret;
    unsigned int perms = (node->disk.mode >> 6) & 7;
    return (perms & mask) == (unsigned int)mask ? 0 : -EACCES;
}
int newfs_chmod(const char *path, mode_t mode) {
    struct newfs_inode *node;
    int ret = newfs_lookup(path, &node);
    if (ret < 0) return ret;
    node->disk.mode = (node->disk.mode & S_IFMT) | (mode & 0777); node->dirty = 1;
    return 0;
}
int newfs_chown(const char *path, uid_t uid, gid_t gid) {
    struct newfs_inode *node;
    int ret = newfs_lookup(path, &node);
    if (ret < 0) return ret;
    return ((uid == (uid_t)-1 || uid == getuid()) && (gid == (gid_t)-1 || gid == getgid())) ? 0 : -EPERM;
}
int newfs_fsync(const char *path, int datasync, struct fuse_file_info *fi) {
    (void)path; (void)datasync; (void)fi; return newfs_sync();
}
