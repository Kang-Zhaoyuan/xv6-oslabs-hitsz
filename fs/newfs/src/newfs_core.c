#define _XOPEN_SOURCE 700
#include "newfs.h"
#include <limits.h>
_Static_assert(sizeof(struct newfs_inode_d) == 128, "disk inode must be 128 bytes");
struct newfs_super super = {.fd = -1};
struct custom_options newfs_options;
static int used(const unsigned char *map, uint32_t n) { return (map[n/8] >> (n%8)) & 1; }
static void mark(unsigned char *map, uint32_t n, int value) {
    if (value) map[n/8] |= 1u << (n%8);
    else map[n/8] &= ~(1u << (n%8));
}
/* Only this layer talks to the driver. Every transfer is one aligned 512B IO. */
static int disk_io(uint32_t number, unsigned char *data, int write) {
    if (number >= super.disk.total_blocks) return -EIO;
    if (ddriver_seek(super.fd, (off_t)number * NEWFS_BSIZE, SEEK_SET) < 0) return -EIO;
    for (unsigned int i = 0; i < NEWFS_BSIZE; i += 512) {
        int ret = write ? ddriver_write(super.fd, (char *)data+i, 512)
                        : ddriver_read(super.fd, (char *)data+i, 512);
        if (ret != 512) return ret < 0 ? ret : -EIO;
    }
    return 0;
}
static int block(uint32_t number, struct newfs_block **out) {
    if (number >= super.disk.total_blocks) return -EIO;
    if (!super.blocks[number]) {
        struct newfs_block *b = calloc(1, sizeof(*b));
        if (!b) return -ENOMEM;
        int ret = disk_io(number, b->data, 0);
        if (ret < 0) { free(b); return ret; }
        super.blocks[number] = b;
    }
    *out = super.blocks[number];
    return 0;
}
static int alloc_block(uint32_t *out) {
    for (uint32_t n = 0; n < super.disk.data_blocks; n++) {
        if (used(super.data_map, n)) continue;
        uint32_t physical = super.disk.data_start+n;
        if (!super.blocks[physical]) {
            super.blocks[physical] = calloc(1, sizeof(struct newfs_block));
            if (!super.blocks[physical]) return -ENOMEM;
        }
        memset(super.blocks[physical]->data, 0, NEWFS_BSIZE);
        super.blocks[physical]->dirty = 1;
        mark(super.data_map, n, 1);
        *out = physical;
        return 0;
    }
    return -ENOSPC;
}
static void free_block(uint32_t physical) {
    if (physical < super.disk.data_start || physical >= super.disk.total_blocks) return;
    mark(super.data_map, physical-super.disk.data_start, 0);
    free(super.blocks[physical]);
    super.blocks[physical] = NULL;
}

/* Direct + single + double indirect addressing; metadata blocks are allocated lazily. */
static int pointer_table(uint32_t *slot, int create, struct newfs_block **out) {
    if (!*slot) {
        if (!create) { *out = NULL; return 0; }
        int ret = alloc_block(slot);
        if (ret < 0) return ret;
    }
    // Bonous 4, 读入内存的操作
    return block(*slot, out);
}
static int map_block(struct newfs_inode *node, uint32_t index, int create, uint32_t *out) {
    // inode 是当前文件、index 是当前文件的第几个块、create 是是否创建、out 是返回的物理块号
    // Bonous 4 Code, Bonus 4
    if (index >= NEWFS_MAX_BLOCKS) return -EFBIG;
    uint32_t *slot;
    struct newfs_block *first = NULL, *second = NULL;
    int ret;
    if (index < NEWFS_DIRECT) slot = &node->disk.direct[index]; // 如果很小，index小于6，直接返回直接块指针
    else if ((index -= NEWFS_DIRECT) < NEWFS_PTRS) { // 如果小于间接块指针的数量，返回间接块指针
        ret = pointer_table(&node->disk.indirect, create, &first); // 一级总表
        if (ret < 0) return ret;
        if (!first) { *out = 0; return 0; }
        slot = &((uint32_t *)first->data)[index]; //拿到格子的地址
    } else {
        index -= NEWFS_PTRS;
        ret = pointer_table(&node->disk.double_indirect, create, &first);
        if (ret < 0) return ret;
        if (!first) { *out = 0; return 0; }
        ret = pointer_table(&((uint32_t *)first->data)[index/NEWFS_PTRS], create, &second);
        if (ret < 0) return ret;
        if (create) first->dirty = 1;
        if (!second) { *out = 0; return 0; }
        slot = &((uint32_t *)second->data)[index%NEWFS_PTRS];
    }
    if (!*slot && create) {
        // 如果 slot 为空，且是写模式，就分配一个新的物理块
        ret = alloc_block(slot);
        if (ret < 0) return ret;
        if (first) first->dirty = 1;
        if (second) second->dirty = 1;
        node->dirty = 1; // 沿途都标注为脏
    }
    *out = *slot; // 读模式直接读就完事了
    return 0;
}
static int empty_table(struct newfs_block *b) {
    uint32_t *entries = (uint32_t *)b->data;
    for (uint32_t i = 0; i < NEWFS_PTRS; i++) if (entries[i]) return 0;
    return 1;
}
/* Prune empty metadata tables, including allocations left by a failed expansion. */
static void prune_tables(struct newfs_inode *node) {
    struct newfs_block *b;
    if (node->disk.indirect && !block(node->disk.indirect, &b) && empty_table(b)) {
        free_block(node->disk.indirect); node->disk.indirect = 0;
    }
    if (node->disk.double_indirect && !block(node->disk.double_indirect, &b)) {
        uint32_t *slots = (uint32_t *)b->data;
        for (uint32_t i = 0; i < NEWFS_PTRS; i++) {
            struct newfs_block *child;
            if (slots[i] && !block(slots[i], &child) && empty_table(child)) {
                free_block(slots[i]); slots[i] = 0; b->dirty = 1;
            }
        }
        if (empty_table(b)) { free_block(node->disk.double_indirect); node->disk.double_indirect = 0; }
    }
    node->dirty = 1;
}
static void unmap_block(struct newfs_inode *node, uint32_t index) {
    uint32_t *slot;
    struct newfs_block *b;
    if (index < NEWFS_DIRECT) slot = &node->disk.direct[index];
    else if ((index -= NEWFS_DIRECT) < NEWFS_PTRS) {
        if (!node->disk.indirect || block(node->disk.indirect, &b) < 0) return;
        slot = &((uint32_t *)b->data)[index]; b->dirty = 1;
    } else {
        index -= NEWFS_PTRS;
        if (!node->disk.double_indirect || block(node->disk.double_indirect, &b) < 0) return;
        uint32_t number = ((uint32_t *)b->data)[index/NEWFS_PTRS];
        if (!number || block(number, &b) < 0) return;
        slot = &((uint32_t *)b->data)[index%NEWFS_PTRS]; b->dirty = 1;
    }
    free_block(*slot); *slot = 0; node->dirty = 1;
}
int newfs_io(struct newfs_inode *node, void *buffer, size_t size, uint32_t offset, int write) {
    size_t done = 0;
    if ((uint64_t)offset+size > (uint64_t)NEWFS_MAX_BLOCKS*NEWFS_BSIZE) return -EFBIG;
    while (done < size) {
        uint32_t pos = offset+(uint32_t)done, physical;
        size_t take = NEWFS_BSIZE-pos%NEWFS_BSIZE;
        if (take > size-done) take = size-done;
        int ret = map_block(node, pos/NEWFS_BSIZE, write, &physical);
        if (ret < 0) return ret;
        if (!physical) memset((char *)buffer+done, 0, take);
        else {
            struct newfs_block *b;
            if ((ret = block(physical, &b)) < 0) return ret;
            if (write) { memcpy(b->data+pos%NEWFS_BSIZE, (char *)buffer+done, take); b->dirty = 1; }
            else memcpy((char *)buffer+done, b->data+pos%NEWFS_BSIZE, take);
        }
        done += take;
    }
    return (int)done;
}
int newfs_resize(struct newfs_inode *node, uint32_t size) {
    if ((uint64_t)size > (uint64_t)NEWFS_MAX_BLOCKS*NEWFS_BSIZE) return -EFBIG;
    uint32_t old_count = (node->disk.size+NEWFS_BSIZE-1)/NEWFS_BSIZE;
    uint32_t count = (size+NEWFS_BSIZE-1)/NEWFS_BSIZE;
    if (size > node->disk.size) {
        /* Allocate before changing visible size; roll back on ENOSPC. */
        uint32_t n;
        for (n = old_count; n < count; n++) {
            uint32_t physical;
            int ret = map_block(node, n, 1, &physical);
            if (ret < 0) {
                while (n > old_count) unmap_block(node, --n);
                prune_tables(node);
                return ret;
            }
        }
    } else {
        for (uint32_t n = count; n < old_count; n++) unmap_block(node, n);
        if (count && size%NEWFS_BSIZE) {
            uint32_t physical;
            int ret = map_block(node, count-1, 0, &physical);
            if (ret < 0) return ret;
            if (physical) {
                struct newfs_block *b;
                if ((ret = block(physical, &b)) < 0) return ret;
                memset(b->data+size%NEWFS_BSIZE, 0, NEWFS_BSIZE-size%NEWFS_BSIZE);
                b->dirty = 1;
            }
        }
    }
    prune_tables(node);
    node->disk.size = size;
    node->dirty = 1;
    return 0;
}
int newfs_load(uint32_t ino, struct newfs_inode **out) {
    if (ino >= NEWFS_NINODES || !used(super.inode_map, ino)) return -EIO;
    if (!super.nodes[ino]) {
        struct newfs_inode *node = calloc(1, sizeof(*node));
        if (!node) return -ENOMEM;
        struct newfs_block *b;
        int ret = block(super.disk.inode_start+ino/8, &b);
        if (ret < 0) { free(node); return ret; }
        memcpy(&node->disk, b->data+(ino%8)*128, 128);
        if (node->disk.ino != ino || !node->disk.nlink ||
            (!S_ISREG(node->disk.mode) && !S_ISDIR(node->disk.mode)) ||
            node->disk.size > NEWFS_MAX_BLOCKS*NEWFS_BSIZE) { free(node); return -EIO; }
        super.nodes[ino] = node;
    }
    *out = super.nodes[ino];
    return 0;
}
int newfs_alloc(mode_t mode, struct newfs_inode **out) {
    for (uint32_t n = 0; n < NEWFS_NINODES; n++) {
        if (used(super.inode_map, n)) continue;
        struct newfs_inode *node = calloc(1, sizeof(*node));
        if (!node) return -ENOMEM;
        node->disk.ino = n;
        node->disk.mode = mode;
        node->disk.nlink = 1;
        node->dirty = 1;
        super.nodes[n] = node;
        mark(super.inode_map, n, 1);
        *out = node;
        return 0;
    }
    return -ENOSPC;
}
void newfs_drop(struct newfs_inode *node) {
    newfs_resize(node, 0);
    uint32_t ino = node->disk.ino;
    mark(super.inode_map, ino, 0);
    super.nodes[ino] = NULL;
    free(node);
}
int newfs_dir_find(struct newfs_inode *dir, const char *name, struct newfs_dentry *out, uint32_t *index) {
    if (!S_ISDIR(dir->disk.mode)) return -ENOTDIR;
    for (uint32_t i = 0; i < dir->disk.dir_count; i++) {
        struct newfs_dentry d;
        int ret = newfs_io(dir, &d, sizeof(d), i*sizeof(d), 0);
        if (ret < 0) return ret;
        if (!memchr(d.name, 0, sizeof(d.name))) return -EIO;
        if (!strcmp(d.name, name)) {
            if (out) *out = d;
            if (index) *index = i;
            return 0;
        }
    }
    return -ENOENT;
}
int newfs_dir_add(struct newfs_inode *dir, const char *name, uint32_t ino) {
    int ret = newfs_dir_find(dir, name, NULL, NULL);
    if (!ret) return -EEXIST;
    if (ret != -ENOENT) return ret;
    uint32_t old_size = dir->disk.size;
    struct newfs_dentry d = {.ino = ino};
    if (strlen(name) >= sizeof(d.name)) return -ENAMETOOLONG;
    strcpy(d.name, name);
    ret = newfs_resize(dir, old_size+sizeof(d));
    if (ret < 0) return ret;
    ret = newfs_io(dir, &d, sizeof(d), old_size, 1);
    if (ret < 0) { newfs_resize(dir, old_size); return ret; }
    dir->disk.dir_count++;
    dir->dirty = 1;
    return 0;
}
int newfs_dir_remove(struct newfs_inode *dir, const char *name) {
    uint32_t index;
    int ret = newfs_dir_find(dir, name, NULL, &index);
    if (ret < 0) return ret;
    for (uint32_t i = index+1; i < dir->disk.dir_count; i++) {
        struct newfs_dentry d;
        if ((ret = newfs_io(dir, &d, sizeof(d), i*sizeof(d), 0)) < 0 ||
            (ret = newfs_io(dir, &d, sizeof(d), (i-1)*sizeof(d), 1)) < 0) return ret;
    }
    dir->disk.dir_count--;
    return newfs_resize(dir, dir->disk.dir_count*sizeof(struct newfs_dentry));
}
int newfs_lookup(const char *path, struct newfs_inode **out) {
    if (!path || path[0] != '/') return -EINVAL;
    if (strlen(path) >= 4096) return -ENAMETOOLONG;
    struct newfs_inode *current;
    int ret = newfs_load(super.disk.root_ino, &current);
    if (ret < 0) return ret;
    const char *p = path+1;
    while (*p) {
        if (*p == '/') { p++; continue; }
        const char *end = strchr(p, '/');
        size_t len = end ? (size_t)(end-p) : strlen(p);
        if (len >= MAX_NAME_LEN) return -ENAMETOOLONG;
        char name[MAX_NAME_LEN];
        memcpy(name, p, len); name[len] = 0;
        struct newfs_dentry d;
        if ((ret = newfs_dir_find(current, name, &d, NULL)) < 0 ||
            (ret = newfs_load(d.ino, &current)) < 0) return ret;
        p += len;
        if (*p && !S_ISDIR(current->disk.mode)) return -ENOTDIR;
    }
    *out = current;
    return 0;
}
int newfs_parent(const char *path, struct newfs_inode **out, char name[MAX_NAME_LEN]) {
    if (!path || path[0] != '/') return -EINVAL;
    size_t len = strlen(path);
    if (len >= 4096) return -ENAMETOOLONG;
    while (len > 1 && path[len-1] == '/') len--;
    if (len == 1) return -EBUSY;
    char copy[4096]; memcpy(copy, path, len); copy[len] = 0;
    char *slash = strrchr(copy, '/');
    if (strlen(slash+1) >= MAX_NAME_LEN) return -ENAMETOOLONG;
    strcpy(name, slash+1);
    if (!strcmp(name, ".") || !strcmp(name, "..")) return -EINVAL;
    if (slash == copy) slash[1] = 0; else *slash = 0;
    int ret = newfs_lookup(copy, out);
    if (ret < 0) return ret;
    return S_ISDIR((*out)->disk.mode) ? 0 : -ENOTDIR;
}
int newfs_sync(void) {
    // Bonous 4, 将内存中的 inode 和 block 写回磁盘
    int ret;
    for (uint32_t i = 0; i < NEWFS_NINODES; i++) {
        struct newfs_inode *node = super.nodes[i];
        if (!node || !node->dirty) continue; // 没改过的跳过
        struct newfs_block *b;
        if ((ret = block(super.disk.inode_start+i/8, &b)) < 0) return ret;
        memcpy(b->data+(i%8)*128, &node->disk, 128);
        b->dirty = 1;
        node->dirty = 0;
    }
    /* Flush data and inode records before publishing their allocation maps. */
    for (uint32_t i = super.disk.inode_start; i < super.disk.total_blocks; i++) {
        struct newfs_block *b = super.blocks[i];
        if (b && b->dirty) {
            if ((ret = disk_io(i, b->data, 1)) < 0) return ret;
            b->dirty = 0;
        }
    }
    if ((ret = disk_io(super.disk.inode_map, super.inode_map, 1)) < 0) return ret;
    for (uint32_t i = 0; i < NEWFS_MAP_BLOCKS; i++)
        if ((ret = disk_io(super.disk.data_map+i, super.data_map+i*NEWFS_BSIZE, 1)) < 0) return ret;
    unsigned char sb[NEWFS_BSIZE] = {0};
    memcpy(sb, &super.disk, sizeof(super.disk));
    if ((ret = disk_io(0, sb, 1)) < 0) return ret;
    return fsync(super.fd) < 0 ? -errno : 0;
}
void newfs_umount(void) {
    if (super.fd < 0) return;
    if (super.blocks) {
        int ret = newfs_sync();
        if (ret < 0) fprintf(stderr, "newfs: sync failed: %s\n", strerror(-ret));
        for (uint32_t i = 0; i < super.disk.total_blocks; i++) free(super.blocks[i]);
        free(super.blocks);
    }
    for (uint32_t i = 0; i < NEWFS_NINODES; i++) free(super.nodes[i]);
    ddriver_close(super.fd);
    memset(&super, 0, sizeof(super)); super.fd = -1;
}
int newfs_mount(void) {
    super.fd = ddriver_open(newfs_options.device);
    if (super.fd < 0) return super.fd;
    int bytes = 0, io = 0;
    ddriver_ioctl(super.fd, IOC_REQ_DEVICE_SIZE, &bytes);
    ddriver_ioctl(super.fd, IOC_REQ_DEVICE_IO_SZ, &io);
    if (io != 512 || bytes/NEWFS_BSIZE <= NEWFS_DATA_START || bytes/NEWFS_BSIZE > NEWFS_BSIZE*NEWFS_MAP_BLOCKS*8) return -EINVAL;
    // 底层 io 必须是 512B，总块数必须大于 NEWFS_DATA_START, 总块数必须小于 NEWFS_BSIZE*NEWFS_MAP_BLOCKS*8
    super.disk.total_blocks = bytes/NEWFS_BSIZE;
    unsigned char sb[NEWFS_BSIZE];
    int ret = disk_io(0, sb, 0);
    if (ret < 0) return ret;
    struct newfs_super_d saved; memcpy(&saved, sb, sizeof(saved));
    struct newfs_super_d expected = {
        NEWFS_MAGIC, 1, NEWFS_BSIZE, bytes/NEWFS_BSIZE,
        1, 2, NEWFS_INODE_START, NEWFS_INODE_BLOCKS,
        NEWFS_DATA_START, bytes/NEWFS_BSIZE-NEWFS_DATA_START, NEWFS_NINODES, 0
    }; // 硬拼一块标准块
    if (saved.magic && memcmp(&saved, &expected, sizeof(saved))) return -EINVAL;
    super.disk = expected;
    super.blocks = calloc(super.disk.total_blocks, sizeof(*super.blocks));
    if (!super.blocks) return -ENOMEM;
    if (saved.magic == NEWFS_MAGIC) {
        if ((ret = disk_io(1, super.inode_map, 0)) < 0 ||
            0) return ret;
        for (uint32_t i = 0; i < NEWFS_MAP_BLOCKS; i++)
            if ((ret = disk_io(2+i, super.data_map+i*NEWFS_BSIZE, 0)) < 0) return ret;
        struct newfs_inode *root;
        return newfs_load(0, &root);
    }
    struct newfs_inode *root;
    return newfs_alloc(S_IFDIR | 0777, &root);
}
