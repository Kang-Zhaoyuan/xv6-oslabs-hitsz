//
// File-system system calls.
// Mostly argument checking, since we don't trust
// user code, and calls into file.c and fs.c.
//

#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "stat.h"
#include "spinlock.h"
#include "proc.h"
#include "fs.h"
#include "sleeplock.h"
#include "file.h"
#include "fcntl.h"

// Fetch the nth word-sized system call argument as a file descriptor
// and return both the descriptor and the corresponding struct file.
static int
argfd(int n, int *pfd, struct file **pf)
{
  int fd;
  struct file *f;

  if(argint(n, &fd) < 0)
    return -1;
  if(fd < 0 || fd >= NOFILE || (f=myproc()->ofile[fd]) == 0)
    return -1;
  if(pfd)
    *pfd = fd;
  if(pf)
    *pf = f;
  return 0;
}

// Allocate a file descriptor for the given file.
// Takes over file reference from caller on success.
static int
fdalloc(struct file *f)
{
  int fd;
  struct proc *p = myproc();

  for(fd = 0; fd < NOFILE; fd++){
    if(p->ofile[fd] == 0){
      p->ofile[fd] = f;
      return fd;
    }
  }
  return -1;
}

uint64
sys_dup(void)
{
  struct file *f;
  int fd;

  if(argfd(0, 0, &f) < 0)
    return -1;
  if((fd=fdalloc(f)) < 0)
    return -1;
  filedup(f);
  return fd;
}

uint64
sys_read(void)
{
  struct file *f;
  int n;
  uint64 p;

  if(argfd(0, 0, &f) < 0 || argint(2, &n) < 0 || argaddr(1, &p) < 0)
    return -1;
  return fileread(f, p, n);
}

uint64
sys_write(void)
{
  struct file *f;
  int n;
  uint64 p;

  if(argfd(0, 0, &f) < 0 || argint(2, &n) < 0 || argaddr(1, &p) < 0)
    return -1;

  return filewrite(f, p, n);
}

uint64
sys_close(void)
{
  int fd;
  struct file *f;

  if(argfd(0, &fd, &f) < 0)
    return -1;
  myproc()->ofile[fd] = 0;
  fileclose(f);
  return 0;
}

uint64
sys_fstat(void)
{
  struct file *f;
  uint64 st; // user pointer to struct stat

  if(argfd(0, 0, &f) < 0 || argaddr(1, &st) < 0)
    return -1;
  return filestat(f, st);
}

// Create the path new as a link to the same inode as old.
uint64
sys_link(void)
{
  char name[DIRSIZ], new[MAXPATH], old[MAXPATH];
  struct inode *dp, *ip;

  if(argstr(0, old, MAXPATH) < 0 || argstr(1, new, MAXPATH) < 0)
    return -1;

  begin_op();
  if((ip = namei(old)) == 0){
    end_op();
    return -1;
  }

  ilock(ip);
  if(ip->type == T_DIR){
    iunlockput(ip);
    end_op();
    return -1;
  }

  ip->nlink++;
  iupdate(ip);
  iunlock(ip);

  if((dp = nameiparent(new, name)) == 0)
    goto bad;
  ilock(dp);
  if(dp->dev != ip->dev || dirlink(dp, name, ip->inum) < 0){
    iunlockput(dp);
    goto bad;
  }
  iunlockput(dp);
  iput(ip);

  end_op();

  return 0;

bad:
  ilock(ip);
  ip->nlink--;
  iupdate(ip);
  iunlockput(ip);
  end_op();
  return -1;
}

// Is the directory dp empty except for "." and ".." ?
static int
isdirempty(struct inode *dp)
{
  int off;
  struct dirent de;

  for(off=2*sizeof(de); off<dp->size; off+=sizeof(de)){
    if(readi(dp, 0, (uint64)&de, off, sizeof(de)) != sizeof(de))
      panic("isdirempty: readi");
    if(de.inum != 0)
      return 0;
  }
  return 1;
}

uint64
sys_unlink(void)
{
  struct inode *ip, *dp;
  struct dirent de;
  char name[DIRSIZ], path[MAXPATH];
  uint off;

  if(argstr(0, path, MAXPATH) < 0)
    return -1;

  begin_op();
  if((dp = nameiparent(path, name)) == 0){
    end_op();
    return -1;
  }

  ilock(dp);

  // Cannot unlink "." or "..".
  if(namecmp(name, ".") == 0 || namecmp(name, "..") == 0)
    goto bad;

  if((ip = dirlookup(dp, name, &off)) == 0)
    goto bad;
  ilock(ip);

  if(ip->nlink < 1)
    panic("unlink: nlink < 1");
  if(ip->type == T_DIR && !isdirempty(ip)){
    iunlockput(ip);
    goto bad;
  }

  memset(&de, 0, sizeof(de));
  if(writei(dp, 0, (uint64)&de, off, sizeof(de)) != sizeof(de))
    panic("unlink: writei");
  if(ip->type == T_DIR){
    dp->nlink--;
    iupdate(dp);
  }
  iunlockput(dp);

  ip->nlink--;
  iupdate(ip);
  iunlockput(ip);

  end_op();

  return 0;

bad:
  iunlockput(dp);
  end_op();
  return -1;
}

static struct inode*
create(char *path, short type, short major, short minor)
{
  struct inode *ip, *dp;
  char name[DIRSIZ];

  if((dp = nameiparent(path, name)) == 0)
    return 0;

  ilock(dp);

  if((ip = dirlookup(dp, name, 0)) != 0){
    iunlockput(dp);
    ilock(ip);
    if(type == T_FILE && (ip->type == T_FILE || ip->type == T_DEVICE))
      return ip;
    iunlockput(ip);
    return 0;
  }

  if((ip = ialloc(dp->dev, type)) == 0)
    panic("create: ialloc");

  ilock(ip);
  ip->major = major;
  ip->minor = minor;
  ip->nlink = 1;
  iupdate(ip);

  if(type == T_DIR){  // Create . and .. entries.
    dp->nlink++;  // for ".."
    iupdate(dp);
    // No ip->nlink++ for ".": avoid cyclic ref count.
    if(dirlink(ip, ".", ip->inum) < 0 || dirlink(ip, "..", dp->inum) < 0)
      panic("create dots");
  }

  if(dirlink(dp, name, ip->inum) < 0)
    panic("create: dirlink");

  iunlockput(dp);

  return ip;
}

uint64
sys_open(void)
{
  char path[MAXPATH];
  int fd, omode;
  struct file *f;
  struct inode *ip;
  int n;

  if((n = argstr(0, path, MAXPATH)) < 0 || argint(1, &omode) < 0)
    return -1;

  begin_op();

  if(omode & O_CREATE){
    ip = create(path, T_FILE, 0, 0);
    if(ip == 0){
      end_op();
      return -1;
    }
  } else {
    if((ip = namei(path)) == 0){
      end_op();
      return -1;
    }
    ilock(ip);
    if(ip->type == T_DIR && omode != O_RDONLY){
      iunlockput(ip);
      end_op();
      return -1;
    }
  }

  if(ip->type == T_DEVICE && (ip->major < 0 || ip->major >= NDEV)){
    iunlockput(ip);
    end_op();
    return -1;
  }

  if((f = filealloc()) == 0 || (fd = fdalloc(f)) < 0){
    if(f)
      fileclose(f);
    iunlockput(ip);
    end_op();
    return -1;
  }

  if(ip->type == T_DEVICE){
    f->type = FD_DEVICE;
    f->major = ip->major;
  } else {
    f->type = FD_INODE;
    f->off = 0;
  }
  f->ip = ip;
  f->readable = !(omode & O_WRONLY);
  f->writable = (omode & O_WRONLY) || (omode & O_RDWR);

  if((omode & O_TRUNC) && ip->type == T_FILE){
    itrunc(ip);
  }

  iunlock(ip);
  end_op();

  return fd;
}

uint64
sys_mkdir(void)
{
  char path[MAXPATH];
  struct inode *ip;

  begin_op();
  if(argstr(0, path, MAXPATH) < 0 || (ip = create(path, T_DIR, 0, 0)) == 0){
    end_op();
    return -1;
  }
  iunlockput(ip);
  end_op();
  return 0;
}

uint64
sys_mknod(void)
{
  struct inode *ip;
  char path[MAXPATH];
  int major, minor;

  begin_op();
  if((argstr(0, path, MAXPATH)) < 0 ||
     argint(1, &major) < 0 ||
     argint(2, &minor) < 0 ||
     (ip = create(path, T_DEVICE, major, minor)) == 0){
    end_op();
    return -1;
  }
  iunlockput(ip);
  end_op();
  return 0;
}

uint64
sys_chdir(void)
{
  char path[MAXPATH];
  struct inode *ip;
  struct proc *p = myproc();
  
  begin_op();
  if(argstr(0, path, MAXPATH) < 0 || (ip = namei(path)) == 0){
    end_op();
    return -1;
  }
  ilock(ip);
  if(ip->type != T_DIR){
    iunlockput(ip);
    end_op();
    return -1;
  }
  iunlock(ip);
  iput(p->cwd);
  end_op();
  p->cwd = ip;
  return 0;
}

uint64
sys_exec(void)
{
  char path[MAXPATH], *argv[MAXARG];
  int i;
  uint64 uargv, uarg;

  if(argstr(0, path, MAXPATH) < 0 || argaddr(1, &uargv) < 0){
    return -1;
  }
  memset(argv, 0, sizeof(argv));
  for(i=0;; i++){
    if(i >= NELEM(argv)){
      goto bad;
    }
    if(fetchaddr(uargv+sizeof(uint64)*i, (uint64*)&uarg) < 0){
      goto bad;
    }
    if(uarg == 0){
      argv[i] = 0;
      break;
    }
    argv[i] = kalloc();
    if(argv[i] == 0)
      goto bad;
    if(fetchstr(uarg, argv[i], PGSIZE) < 0)
      goto bad;
  }

  int ret = exec(path, argv);

  for(i = 0; i < NELEM(argv) && argv[i] != 0; i++)
    kfree(argv[i]);

  return ret;

 bad:
  for(i = 0; i < NELEM(argv) && argv[i] != 0; i++)
    kfree(argv[i]);
  return -1;
}

uint64
sys_pipe(void)
{
  uint64 fdarray; // user pointer to array of two integers
  struct file *rf, *wf;
  int fd0, fd1;
  struct proc *p = myproc();

  if(argaddr(0, &fdarray) < 0)
    return -1;
  if(pipealloc(&rf, &wf) < 0)
    return -1;
  fd0 = -1;
  if((fd0 = fdalloc(rf)) < 0 || (fd1 = fdalloc(wf)) < 0){
    if(fd0 >= 0)
      p->ofile[fd0] = 0;
    fileclose(rf);
    fileclose(wf);
    return -1;
  }
  if(copyout(p->pagetable, fdarray, (char*)&fd0, sizeof(fd0)) < 0 ||
     copyout(p->pagetable, fdarray+sizeof(fd0), (char *)&fd1, sizeof(fd1)) < 0){
    p->ofile[fd0] = 0;
    p->ofile[fd1] = 0;
    fileclose(rf);
    fileclose(wf);
    return -1;
  }
  return 0;
}

// 将脏的 MAP_SHARED 页面写回文件，按日志事务安全上限分段写入
static void
vma_writeback(struct file *f, uint64 pa, uint64 file_off, uint64 n)
{
  int max = ((MAXOPBLOCKS - 1 - 1 - 2) / 2) * BSIZE;
  uint64 i = 0;

  while(i < n){
    begin_op();
    ilock(f->ip);
    if(file_off + i >= f->ip->size){
      iunlock(f->ip);
      end_op();
      break;
    }
    uint64 remain_file = f->ip->size - (file_off + i);
    uint64 n1 = n - i;
    if(n1 > max)
      n1 = max;
    if(n1 > remain_file)
      n1 = remain_file;
    int r = writei(f->ip, 0, pa + i, file_off + i, n1);
    iunlock(f->ip);
    end_op();
    if(r <= 0)
      break;
    i += r;
  }
}

// 解除指定页对齐区间 [start, start+len) 的映射；若为脏的 MAP_SHARED 页则先写回文件
static void
vma_unmap(pagetable_t pagetable, struct vma *v, uint64 start, uint64 len)
{
  for(uint64 va = start; va < start + len; va += PGSIZE){
    pte_t *pte = walk(pagetable, va, 0);
    if(pte == 0 || (*pte & PTE_V) == 0)
      continue; // 懒加载模式下未缺页访问过的页面直接跳过
    uint64 pa = PTE2PA(*pte);
    if(v->flags == MAP_SHARED && (v->prot & PROT_WRITE) && (*pte & PTE_D)){
      uint64 file_off = v->offset + (va - v->addr);
      uint64 max_write = PGSIZE;
      if(va + PGSIZE > v->addr + v->length)
        max_write = v->addr + v->length - va; // 写不能超过一页的上限
      vma_writeback(v->f, pa, file_off, max_write);
    }
    kfree((void*)pa);
    *pte = 0;
  }
  sfence_vma();
}

// 释放进程的所有 VMA 映射并关闭对应文件引用（用于 exit 和 exec）
void
vma_free_all(struct proc *p, pagetable_t pagetable)
{
  for(int i = 0; i < NVMA; i++){
    struct vma *v = &p->vmas[i];
    if(!v->used)
      continue;
    vma_unmap(pagetable, v, v->addr, PGROUNDUP(v->length));
    struct file *f = v->f;
    v->used = 0;
    v->f = 0;
    if(f)
      fileclose(f);
  }
}

// 处理 VMA 区域内的读/写缺页异常：按需分配物理页、从文件读入数据（不足一页补零）并建立映射
int
vma_fault(struct proc *p, uint64 va, uint64 scause)
// MMAP mmap 缺页异常处理函数：按需分配物理页、从文件读入数据（不足一页补零）并建立映射
{
  if(va >= MAXVA)
    return -1;

  struct vma *v = 0;
  for(int i = 0; i < NVMA; i++){
    if(p->vmas[i].used && va >= p->vmas[i].addr && va < p->vmas[i].addr + p->vmas[i].length){
      v = &p->vmas[i];
      break;
    }
  }
  if(v == 0)
    return -1;

  // 校验缺页访问类型是否符合 VMA 保护权限
  if(scause == 13 && !(v->prot & PROT_READ))
    return -1;
  if(scause == 15 && !(v->prot & PROT_WRITE))
    return -1;

  uint64 va0 = PGROUNDDOWN(va);
  pte_t *pte = walk(p->pagetable, va0, 0);
  if(pte && (*pte & PTE_V))
    return -1; // 页表项已存在但仍触发异常，说明属于权限违例而非未映射

  char *mem = kalloc();
  if(mem == 0)
    return -1;
  memset(mem, 0, PGSIZE); // 文件末尾超出部分保持为 0

  uint64 file_off = v->offset + (va0 - v->addr);
  ilock(v->f->ip);
  if(file_off < v->f->ip->size){
    uint64 n = v->f->ip->size - file_off;
    if(n > PGSIZE)
      n = PGSIZE;
    if(readi(v->f->ip, 0, (uint64)mem, file_off, n) != n){
      iunlock(v->f->ip);
      kfree(mem);
      return -1;
    }
  }
  iunlock(v->f->ip);

  int perm = PTE_U;
  if(v->prot & PROT_READ)
    perm |= PTE_R;
  if(v->prot & PROT_WRITE)
    perm |= PTE_R | PTE_W; // RISC-V requires readable writable pages.
  if(v->prot & PROT_EXEC)
    perm |= PTE_X;

  if(mappages(p->pagetable, va0, PGSIZE, (uint64)mem, perm) != 0){
    kfree(mem);
    return -1;
  }
  return 0;
}

// 系统调用 mmap(addr, length, prot, flags, fd, offset)
uint64
sys_mmap(void)
{
  // MMAP mmap 
  uint64 addr;
  int len, prot, flags, off;
  struct file *f;
  struct proc *p = myproc();

  if(argaddr(0, &addr) < 0 || argint(1, &len) < 0 || argint(2, &prot) < 0 ||
     argint(3, &flags) < 0 || argfd(4, 0, &f) < 0 || argint(5, &off) < 0)
    return (uint64)-1;
  //argfd(4, 0, &f)：直接拿第 4 个参数 fd 去查当前进程的 ofile[] 表，拿到内核的 struct file *f
  if(len <= 0 || off < 0 || (off % PGSIZE) != 0)
    return (uint64)-1;
  if(f->type != FD_INODE)
    return (uint64)-1;
  if(flags != MAP_SHARED && flags != MAP_PRIVATE)
    return (uint64)-1;

  // 权限校验：写共享映射要求文件本身可写；写私有映射允许映射只读文件
  if((prot & PROT_READ) && !f->readable)
    return (uint64)-1;
  if((prot & PROT_WRITE) && flags == MAP_SHARED && !f->writable)
    return (uint64)-1;

  struct vma *v = 0;
  for(int i = 0; i < NVMA; i++){
    if(!p->vmas[i].used){
      v = &p->vmas[i];
      break;
    }
  }
  // 找个没用过的 VMA 槽位，如果没有则返回错误
  if(v == 0)
    return (uint64)-1;

  // 自 TRAPFRAME 向下分配不重叠且不侵入进程堆空间的虚拟地址区间
  uint64 map_len = PGROUNDUP((uint64)len);
  uint64 va_end = TRAPFRAME;
  for(;;){
    if(va_end < map_len || va_end - map_len < PGROUNDUP(p->sz))
      return (uint64)-1;
    uint64 va_start = va_end - map_len;
    int conflict = 0;
    for(int i = 0; i < NVMA; i++){
      if(!p->vmas[i].used)
        continue;
      uint64 s = p->vmas[i].addr;
      uint64 e = s + PGROUNDUP(p->vmas[i].length);
      if(va_start < e && va_end > s){
        va_end = s;
        conflict = 1;
        break;
      }
    }
    if(!conflict){
      v->used = 1;
      v->addr = va_start;
      v->length = (uint64)len;
      v->prot = prot;
      v->flags = flags;
      v->f = filedup(f);
      v->offset = (uint64)off;
      return va_start;
    }
  }
}

// 系统调用 munmap(addr, length)：支持整段、头部或尾部解除映射
uint64
sys_munmap(void)
{
  uint64 addr;
  int len;
  struct proc *p = myproc();

  if(argaddr(0, &addr) < 0 || argint(1, &len) < 0)
    return -1;
  if((addr % PGSIZE) != 0 || len <= 0)
    return -1;

  uint64 unmap_start = addr;
  uint64 unmap_len = PGROUNDUP((uint64)len);
  uint64 unmap_end = unmap_start + unmap_len;
  if(unmap_end < unmap_start)
    return -1;

  struct vma *v = 0;
  uint64 v_start = 0, v_end = 0;
  for(int i = 0; i < NVMA; i++){
    if(!p->vmas[i].used)
      continue;
    uint64 s = p->vmas[i].addr;
    uint64 e = s + PGROUNDUP(p->vmas[i].length);
    if(unmap_start >= s && unmap_end <= e && !(unmap_start > s && unmap_end < e)){
      v = &p->vmas[i];
      v_start = s;
      v_end = e;
      break;
    }
  }
  if(v == 0)
    return -1;

  vma_unmap(p->pagetable, v, unmap_start, unmap_len);

  if(unmap_start == v_start && unmap_end == v_end){
    struct file *f = v->f;
    v->used = 0;
    v->f = 0;
    if(f)
      fileclose(f);
  } else if(unmap_start == v_start){
    uint64 delta = unmap_end - v_start;
    v->addr += delta;
    v->offset += delta;
    v->length -= delta;
  } else {
    v->length = unmap_start - v_start;
  }

  return 0;
}
