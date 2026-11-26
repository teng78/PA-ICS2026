#include <memory.h>
#include <proc.h>

static void *pf = NULL;

void* new_page(size_t nr_page) {
  assert(nr_page <= ((uintptr_t)heap.end - (uintptr_t)pf) / PGSIZE);
  void *p = pf;
  pf = (char *)pf + nr_page * PGSIZE;
  return p;
}

#ifdef HAS_VME
static void* pg_alloc(int n) {
  assert(n > 0 && n % PGSIZE == 0);
  void *p = new_page(n / PGSIZE);
  memset(p, 0, n);
  return p;
}
#endif

void free_page(void *p) {
  panic("not implement yet");
}

/* The brk() system call handler. */
int mm_brk(uintptr_t brk) {
  if (brk <= current->max_brk) return 0;
  if (brk > (uintptr_t)current->as.area.end - STACK_SIZE) return -1;
  uintptr_t old_end = ROUNDUP(current->max_brk, PGSIZE);
  uintptr_t new_end = ROUNDUP(brk, PGSIZE);
  for (uintptr_t va = old_end; va < new_end; va += PGSIZE) {
    void *page = pg_alloc(PGSIZE);
    map(&current->as, (void *)va, page, MMAP_READ | MMAP_WRITE);
  }
  current->max_brk = brk;
  return 0;
}

void init_mm() {
  pf = (void *)ROUNDUP(heap.start, PGSIZE);
  Log("free physical pages starting from %p", pf);

#ifdef HAS_VME
  vme_init(pg_alloc, free_page);
#endif
}
