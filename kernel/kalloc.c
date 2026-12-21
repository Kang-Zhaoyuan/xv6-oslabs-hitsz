// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

// 物理页引用计数索引与总数（覆盖 [KERNBASE, PHYSTOP) 全部物理页）
#define PA2IDX(pa) (((uint64)(pa) - KERNBASE) / PGSIZE)
#define NPAGES ((PHYSTOP - KERNBASE) / PGSIZE)

struct {
  struct spinlock lock;
  struct run *freelist;
  int refcnt[NPAGES]; // 每个物理页的引用计数，受 kmem.lock 保护
} kmem;

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE){
    // 启动阶段先将引用计数置 1，使 kfree() 将其减为 0 并加入空闲链表
    // cow 的补充操作
    kmem.refcnt[PA2IDX(p)] = 1;
    kfree(p);
  }
}

// 释放物理页：仅当引用计数降为 0 时才真正放回空闲链表
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  acquire(&kmem.lock);
  if(kmem.refcnt[PA2IDX(pa)] < 1)
    panic("kfree: refcnt");
  if(--kmem.refcnt[PA2IDX(pa)] > 0){
    release(&kmem.lock);
    return;
  }
  release(&kmem.lock);

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// 分配一个 4096 字节物理页，并将其初始引用计数设为 1
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r){
    kmem.freelist = r->next;
    kmem.refcnt[PA2IDX(r)] = 1;
  }
  release(&kmem.lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}

// 增加物理页引用计数（用于 COW fork 共享映射）
void
kref_inc(void *pa)
{
  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kref_inc");

  acquire(&kmem.lock);
  if(kmem.refcnt[PA2IDX(pa)] < 1)
  // refcnt 表示引用计数，这是一个信号量
    panic("kref_inc: refcnt");
  kmem.refcnt[PA2IDX(pa)]++;
  release(&kmem.lock);
}

// 读取物理页当前引用计数
int
kref_get(void *pa)
{
  int cnt;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kref_get");

  acquire(&kmem.lock);
  cnt = kmem.refcnt[PA2IDX(pa)];
  release(&kmem.lock);
  return cnt;
}
