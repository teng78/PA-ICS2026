#include <am.h>
#include <nemu.h>
#include <klib.h>

static AddrSpace kas = {};
static void* (*pgalloc_usr)(int) = NULL;
static void (*pgfree_usr)(void*) = NULL;
static int vme_enable = 0;

static Area segments[] = {      // Kernel memory mappings
  NEMU_PADDR_SPACE
};

#define USER_SPACE RANGE(0x40000000, 0x80000000)

static inline void set_satp(void *pdir) {
  uintptr_t mode = 1ul << (__riscv_xlen - 1);
  asm volatile("csrw satp, %0" : : "r"(mode | ((uintptr_t)pdir >> 12)));
}

static inline uintptr_t get_satp() {
  uintptr_t satp;
  asm volatile("csrr %0, satp" : "=r"(satp));
  return satp << 12;
}

bool vme_init(void* (*pgalloc_f)(int), void (*pgfree_f)(void*)) {
  pgalloc_usr = pgalloc_f;
  pgfree_usr = pgfree_f;

  kas.ptr = pgalloc_f(PGSIZE);
  memset(kas.ptr, 0, PGSIZE);

  /* Map kernel segments with 4MB superpages when a full aligned 4MB block fits
     in the segment: one first-level entry per block, so the whole 128MB PMEM
     needs no second-level tables. Remainders fall back to 4KB map(). */
  int i;
  for (i = 0; i < LENGTH(segments); i ++) {
    uintptr_t seg_start = (uintptr_t)segments[i].start;
    uintptr_t seg_end = (uintptr_t)segments[i].end;
    uintptr_t va = seg_start;
    while (va < seg_end) {
      uintptr_t next4m = (va + 0x3fffff) & ~(uintptr_t)0x3fffff;
      if (next4m == va && va + 0x400000 <= seg_end) {
        ((PTE *)kas.ptr)[(va >> 22) & 0x3ff] =
          ((va >> 12) << 10) | PTE_V | PTE_R | PTE_W | PTE_X | PTE_U | PTE_A | PTE_D;
        va += 0x400000;
      } else {
        map(&kas, (void *)va, (void *)va, 0);
        va += PGSIZE;
      }
    }
  }

  set_satp(kas.ptr);
  vme_enable = 1;

  return true;
}

void protect(AddrSpace *as) {
  PTE *updir = (PTE*)(pgalloc_usr(PGSIZE));
  as->ptr = updir;
  as->area = USER_SPACE;
  as->pgsize = PGSIZE;
  // map kernel space
  memcpy(updir, kas.ptr, PGSIZE);
}

void unprotect(AddrSpace *as) {
}

void __am_get_cur_as(Context *c) {
  c->pdir = (vme_enable ? (void *)get_satp() : NULL);
}

void __am_switch(Context *c) {
  if (vme_enable && c->pdir != NULL) {
    set_satp(c->pdir);
  }
}

void map(AddrSpace *as, void *va, void *pa, int prot) {
  (void)prot; // The PA model does not enforce page permissions.
  assert(((uintptr_t)va & (PGSIZE - 1)) == 0);
  assert(((uintptr_t)pa & (PGSIZE - 1)) == 0);
  PTE *dir = as->ptr;
  unsigned vpn1 = ((uintptr_t)va >> 22) & 0x3ff;
  unsigned vpn0 = ((uintptr_t)va >> 12) & 0x3ff;
  if (!(dir[vpn1] & PTE_V)) {
    void *table = pgalloc_usr(PGSIZE);
    memset(table, 0, PGSIZE);
    dir[vpn1] = (((uintptr_t)table >> 12) << 10) | PTE_V;
  }
  PTE *table = (PTE *)((dir[vpn1] >> 10) << 12);
  table[vpn0] = (((uintptr_t)pa >> 12) << 10) | PTE_V | PTE_R | PTE_W | PTE_X | PTE_U | PTE_A | PTE_D;
}

Context *ucontext(AddrSpace *as, Area kstack, void *entry) {
  Context *c = kcontext(kstack, (void (*)(void *))entry, NULL);
  // Official semantics: ucontext() does not own the user stack. sp keeps the
  // kstack.end value from kcontext(); the caller sets the user sp when needed.
  c->pdir = as->ptr;
  c->np = 1;
  c->mstatus = 0x80 | MSTATUS_MXR | MSTATUS_SUM;
  return c;
}
