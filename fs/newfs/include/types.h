#ifndef NEWFS_TYPES_H
#define NEWFS_TYPES_H
#include <stdint.h>
#define MAX_NAME_LEN 128
#define NEWFS_BSIZE 1024u
#define NEWFS_NINODES 1024u
#define NEWFS_DIRECT 6u
#define NEWFS_PTRS (NEWFS_BSIZE / sizeof(uint32_t))
#define NEWFS_MAX_BLOCKS (NEWFS_DIRECT + NEWFS_PTRS + NEWFS_PTRS*NEWFS_PTRS)
#ifndef LAB5_DISK_MB
#define LAB5_DISK_MB 4
#endif
#define NEWFS_MAP_BLOCKS ((LAB5_DISK_MB*1024u+8191u)/8192u)
#define NEWFS_INODE_START (2u+NEWFS_MAP_BLOCKS)
#define NEWFS_INODE_BLOCKS 128u
#define NEWFS_DATA_START (NEWFS_INODE_START + NEWFS_INODE_BLOCKS)
#define NEWFS_MAGIC 0x3546534eu
/* Fixed-width disk structures contain no pointers or host-size fields. */
struct newfs_super_d {
    uint32_t magic, version, block_size, total_blocks;
    uint32_t inode_map, data_map, inode_start, inode_blocks;
    uint32_t data_start, data_blocks, inode_count, root_ino;
};
struct newfs_inode_d {
    uint32_t ino, mode, size, nlink, dir_count;
    uint32_t direct[NEWFS_DIRECT];
    uint32_t indirect, double_indirect;
    uint32_t reserved[19];
};
struct newfs_dentry {
    char name[MAX_NAME_LEN];
    uint32_t ino;
};
struct newfs_inode {
    struct newfs_inode_d disk;
    int dirty;
    unsigned int opens;
};
struct newfs_block { unsigned char data[NEWFS_BSIZE]; int dirty; };
struct newfs_super {
    int fd;
    struct newfs_super_d disk;
    unsigned char inode_map[NEWFS_BSIZE], data_map[NEWFS_BSIZE*NEWFS_MAP_BLOCKS];
    struct newfs_inode *nodes[NEWFS_NINODES];
    struct newfs_block **blocks;
};
struct custom_options { char *device; };
#endif
