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

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

#define REFCOUNT_SIZE ((PHYSTOP - KERNBASE) / PGSIZE)
// 强制放到 .data 段，不进入BSS，解决BSS溢出卡死
int refcount[REFCOUNT_SIZE] __attribute__((section(".data")));
struct spinlock refcount_lock;

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  initlock(&refcount_lock, "refcount");

  // 手动清零refcount
  for(int i = 0; i < REFCOUNT_SIZE; i++){
    refcount[i] = 0;
  }

  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;
  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  memset(pa, 1, PGSIZE);
  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;
  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if(r) {
    uint64 pa = (uint64)r;
    memset((char*)r, 5, PGSIZE);
    acquire(&refcount_lock);
    uint64 idx = (pa - KERNBASE)/PGSIZE;
    refcount[idx] = 1;
    release(&refcount_lock);
  }
  return (void*)r;
}

// 增加物理页引用计数
void
incref(uint64 pa)
{
  if (pa < KERNBASE || pa >= PHYSTOP)
    return;
  acquire(&refcount_lock);
  uint64 idx = (pa - KERNBASE)/PGSIZE;
  refcount[idx] += 1;
  release(&refcount_lock);
}

void
decref(uint64 pa)
{
  if (pa < KERNBASE || pa >= PHYSTOP)
    return;
  acquire(&refcount_lock);
  uint64 idx = (pa - KERNBASE)/PGSIZE;
  if (refcount[idx] <= 0) {
    panic("decref: refcount <= 0");
  }
  refcount[idx] --;
  uint64 newcnt = refcount[idx];
  release(&refcount_lock);

  if (newcnt == 0) {
    kfree((void *)pa);
  }
}
