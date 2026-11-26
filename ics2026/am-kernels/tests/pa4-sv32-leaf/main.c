#include <am.h>
#include <klib.h>
#include <klib-macros.h>

// Construct ISA page tables directly. No AM map/vme_init or OS initialization.
#define PAGE 4096u
#define MEGA 0x400000u
static uint32_t roots[2][1024] __attribute__((aligned(PAGE)));
static uint32_t small_tables[2][1024] __attribute__((aligned(PAGE)));
static uint32_t small_data[2][1024] __attribute__((aligned(PAGE)));
static uintptr_t physical[2];
static unsigned active, switches;

static uint32_t pte(uintptr_t pa, uint32_t flags) { return ((pa >> 12) << 10) | flags; }
static void activate(unsigned id) {
  uintptr_t satp=0x80000000u | ((uintptr_t)roots[id] >> 12);
  asm volatile("csrw satp, %0; sfence.vma" : : "r"(satp) : "memory");
}
static Context *handler(Event ev, Context *c) {
  if (ev.event == EVENT_IRQ_TIMER) return c;
  assert(ev.event == EVENT_YIELD);
  active ^= 1;
  switches++;
  activate(active);
  return c;
}
int main(const char *args) {
  cte_init(handler);
  uintptr_t base=ROUNDUP((uintptr_t)heap.start,MEGA);
  assert(base+2*MEGA <= (uintptr_t)heap.end);
  for (unsigned id=0;id<2;id++) {
    physical[id]=base+id*MEGA;
    for (unsigned i=0;i<32;i++) roots[id][512+i]=pte(0x80000000u+i*MEGA,0xf);
    roots[id][640]=pte(0xa0000000u,0xf);
    roots[id][256]=pte(physical[id],0xf);
    roots[id][257]=pte((uintptr_t)small_tables[id],1);
    small_tables[id][0]=pte((uintptr_t)small_data[id],0xf);
    *(uint32_t *)(physical[id]+0xffc)=0x12340000+id;
    *(uint32_t *)(physical[id]+0x1000)=0x23450000+id;
    *(uint32_t *)(physical[id]+MEGA-4)=0x34560000+id;
    small_data[id][0]=0x45670000+id;
    uint32_t *code=(void *)(physical[id]+0x2000);
    code[0]=((100+id)<<20)|0x513; // addi a0,zero,100+id
    code[1]=0x8067;              // ret
  }
  if (args[0]=='b') {
    roots[0][256]=pte(physical[0]+PAGE,0xf);
    printf("EXPECT_INVALID_MEGAPAGE: first-level leaf PPN[0] must be zero\n");
  }
  printf("SV32_LEAF_BEGIN: first-level leaves, mixed page sizes, virtual code, yield\n");
  activate(0);
  for (unsigned i=0;i<128;i++) {
    assert(active==(i&1));
    assert(*(volatile uint32_t *)0x40000ffc==0x12340000+active);
    assert(*(volatile uint32_t *)0x40001000==0x23450000+active);
    assert(*(volatile uint32_t *)0x403ffffc==0x34560000+active);
    assert(*(volatile uint32_t *)0x40400000==0x45670000+active);
    int (*entry)(void)=(void *)0x40002000;
    assert(entry()==100+active);
    *(volatile uint32_t *)0x40123454=0xabcd0000+i;
    assert(*(volatile uint32_t *)(physical[active]+0x123454)==0xabcd0000+i);
    yield();
  }
  assert(switches==128);
  asm volatile("csrw satp, zero; sfence.vma" : : : "memory");
  printf("PA4_SV32_LEAF_PASS: 128 A/B yields, 4 MiB leaves and 4 KiB pages, read/write/execute\n");
  return 0;
}
