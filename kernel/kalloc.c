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

struct {
  struct spinlock lock;
  // 每一個 physical page 對應一個 count
  // 紀錄目前有多少個 PTE 參考這個 physical page
  int cnt[PHYSTOP / PGSIZE]; 
} refcnt;

void
kaddref(uint64 pa)
{
  acquire(&refcnt.lock);
  refcnt.cnt[pa / PGSIZE]++;
  release(&refcnt.lock);
}

int
krefcnt(uint64 pa)
{
  int n;
  acquire(&refcnt.lock);
  n = refcnt.cnt[pa / PGSIZE];
  release(&refcnt.lock);
  return n;
}

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  initlock(&refcnt.lock, "refcnt");
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end) // 把一整段可用的 physical memory 一頁一頁加入 free list，讓之後 kalloc() 可以分配
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE){
    refcnt.cnt[(uint64)p / PGSIZE] = 1;
    kfree(p);
  }
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;
  uint64 p;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  p = (uint64)pa / PGSIZE;
  acquire(&refcnt.lock);
  if(refcnt.cnt[p] < 1)
    panic("kfree ref");
  refcnt.cnt[p]--;
  if(refcnt.cnt[p] > 0){
    release(&refcnt.lock);
    return;
  }
  release(&refcnt.lock);

  // Fill with junk to catch dangling refs.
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

  if(r){
    acquire(&refcnt.lock);
    refcnt.cnt[(uint64)r / PGSIZE] = 1;
    release(&refcnt.lock);
    memset((char*)r, 5, PGSIZE); // fill with junk
  }
  return (void*)r;
}
