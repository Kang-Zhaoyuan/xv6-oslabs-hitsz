#define _XOPEN_SOURCE 700
#include "newfs.h"
#include "bonus.h"
void *newfs_init(struct fuse_conn_info *conn) { (void)conn; return NULL; }
void newfs_destroy(void *data) { (void)data; newfs_umount(); }
int newfs_getattr(const char *path, struct stat *st) {
    struct newfs_inode *node;
    int ret = newfs_lookup(path, &node);
    if (ret < 0) return ret;
    memset(st, 0, sizeof(*st));
    st->st_ino = node->disk.ino+1;
    st->st_mode = node->disk.mode;
    st->st_nlink = node->disk.nlink;
    st->st_size = node->disk.size;
    st->st_uid = getuid(); st->st_gid = getgid();
    st->st_blksize = NEWFS_BSIZE;
    st->st_blocks = ((node->disk.size+NEWFS_BSIZE-1)/NEWFS_BSIZE)*2;
    return 0;
}
int newfs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi) {
    (void)fi;
    if (offset < 0) return -EINVAL;
    struct newfs_inode *dir;
    int ret = newfs_lookup(path, &dir);
    if (ret < 0) return ret;
    if (!S_ISDIR(dir->disk.mode)) return -ENOTDIR;
    /* The mandatory task explicitly excludes '.' and '..'. */
    for (uint64_t i = offset; i < dir->disk.dir_count; i++) {
        struct newfs_dentry d;
        if ((ret = newfs_io(dir, &d, sizeof(d), i*sizeof(d), 0)) < 0) return ret;
        if (filler(buf, d.name, NULL, i+1)) break;
    }
    return 0;
}
static int create_node(const char *path, mode_t mode) {
    struct newfs_inode *parent, *node;
    char name[MAX_NAME_LEN];
    int ret = newfs_parent(path, &parent, name);
    if (ret < 0) return ret;
    ret = newfs_dir_find(parent, name, NULL, NULL);
    if (!ret) return -EEXIST;
    if (ret != -ENOENT) return ret;
    if ((ret = newfs_alloc(mode, &node)) < 0) return ret;
    if ((ret = newfs_dir_add(parent, name, node->disk.ino)) < 0) newfs_drop(node);
    return ret;
}
int newfs_mkdir(const char *path, mode_t mode) { return create_node(path, S_IFDIR | (mode & 0777)); }
int newfs_mknod(const char *path, mode_t mode, dev_t dev) {
    (void)dev;
    if (!S_ISREG(mode)) return -EINVAL;
    return create_node(path, S_IFREG | (mode & 0777));
}
int newfs_utimens(const char *path, const struct timespec tv[2]) {
    (void)tv; struct newfs_inode *node; return newfs_lookup(path, &node);
}
static struct fuse_operations operations = {
    .init = newfs_init, .destroy = newfs_destroy,
    .getattr = newfs_getattr, .readdir = newfs_readdir,
    .mkdir = newfs_mkdir, .mknod = newfs_mknod,
    .utimens = newfs_utimens, .read = newfs_read, .write = newfs_write,
    .truncate = newfs_truncate, .unlink = newfs_unlink, .rmdir = newfs_rmdir,
    .rename = newfs_rename, .link = newfs_link, .open = newfs_open,
    .opendir = newfs_opendir, .access = newfs_access, .release = newfs_release,
    .fsync = newfs_fsync, .chmod = newfs_chmod, .chown = newfs_chown
};
int main(int argc, char **argv) {
    struct fuse_args args = FUSE_ARGS_INIT(argc, argv);
    const struct fuse_opt options[] = {{"--device=%s", offsetof(struct custom_options, device), 0}, FUSE_OPT_END};
    if (fuse_opt_parse(&args, &newfs_options, options, NULL) < 0) return 1;
    /* Serialize callbacks: the teaching driver's seek+IO pair is not thread safe. */
    fuse_opt_add_arg(&args, "-s");
    int ret = newfs_mount();
    if (ret < 0) {
        fprintf(stderr, "newfs: mount failed: %s\n", strerror(-ret));
        if (super.fd >= 0) ddriver_close(super.fd);
        fuse_opt_free_args(&args); free(newfs_options.device); return 1;
    }
    if ((ret = bonus_register(&operations)) < 0) {
        newfs_umount(); fuse_opt_free_args(&args); free(newfs_options.device); return 1;
    }
    ret = fuse_main(args.argc, args.argv, &operations, NULL);
    newfs_umount();
    fuse_opt_free_args(&args); free(newfs_options.device);
    return ret;
}
