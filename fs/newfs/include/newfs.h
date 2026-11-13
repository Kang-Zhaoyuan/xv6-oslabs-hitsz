#ifndef NEWFS_H
#define NEWFS_H
#define FUSE_USE_VERSION 26
#include <fuse.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "ddriver.h"
#include "types.h"
extern struct newfs_super super;
extern struct custom_options newfs_options;
int newfs_mount(void);
int newfs_sync(void);
void newfs_umount(void);
int newfs_lookup(const char *, struct newfs_inode **);
int newfs_parent(const char *, struct newfs_inode **, char name[MAX_NAME_LEN]);
int newfs_load(uint32_t, struct newfs_inode **);
int newfs_alloc(mode_t, struct newfs_inode **);
void newfs_drop(struct newfs_inode *);
int newfs_resize(struct newfs_inode *, uint32_t);
int newfs_io(struct newfs_inode *, void *, size_t, uint32_t, int);
int newfs_dir_find(struct newfs_inode *, const char *, struct newfs_dentry *, uint32_t *);
int newfs_dir_add(struct newfs_inode *, const char *, uint32_t);
int newfs_dir_remove(struct newfs_inode *, const char *);
void *newfs_init(struct fuse_conn_info *);
void newfs_destroy(void *);
int newfs_getattr(const char *, struct stat *);
int newfs_readdir(const char *, void *, fuse_fill_dir_t, off_t, struct fuse_file_info *);
int newfs_mkdir(const char *, mode_t);
int newfs_mknod(const char *, mode_t, dev_t);
int newfs_utimens(const char *, const struct timespec [2]);
int newfs_read(const char *, char *, size_t, off_t, struct fuse_file_info *);
int newfs_write(const char *, const char *, size_t, off_t, struct fuse_file_info *);
int newfs_truncate(const char *, off_t);
int newfs_unlink(const char *);
int newfs_rmdir(const char *);
int newfs_rename(const char *, const char *);
int newfs_link(const char *, const char *);
int newfs_open(const char *, struct fuse_file_info *);
int newfs_opendir(const char *, struct fuse_file_info *);
int newfs_access(const char *, int);
int newfs_release(const char *, struct fuse_file_info *);
int newfs_fsync(const char *, int, struct fuse_file_info *);
int newfs_chmod(const char *, mode_t);
int newfs_chown(const char *, uid_t, gid_t);
int newfs_node_for_io(const char *, struct fuse_file_info *, struct newfs_inode **);
#endif
