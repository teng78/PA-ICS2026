#include <am.h>
#include <klib.h>
#include <klib-macros.h>

// Exercise Sv32 independently of AM's map/vme_init implementation. All pages
// are ordinary 4 KiB pages; no U-mode, permission faults, or superpages.
#define PAGE 4096
#define WORDS (PAGE / sizeof(uint32_t))
#define ALIGNED __attribute__((aligned(PAGE)))
static uint32_t roots[2][WORDS] ALIGNED;
static uint32_t ram_tables[32][WORDS] ALIGNED, io_table[WORDS] ALIGNED;
static uint32_t user_tables[2][2][WORDS] ALIGNED;
static uint32_t code_pages[2][WORDS] ALIGNED, data_pages[2][2][WORDS] ALIGNED;
static unsigned char stacks[2][8192] __attribute__((aligned(16)));
static Context *contexts[2], *boot;
static unsigned visits[2], switches;
static int active = -1;

static uint32_t pte(void *p, uint32_t flags) {
  return ((uintptr_t)p >> 12 << 10) | flags;
}

static void use_root(unsigned id) {
  // Use distinct, nonzero ASIDs as well as distinct root page numbers.
  uintptr_t value = 0x80000000u | ((id + 1) << 22) | ((uintptr_t)roots[id] >> 12);
  asm volatile("csrw satp, %0; sfence.vma" : : "r"(value) : "memory");
  uintptr_t actual;
  asm volatile("csrr %0, satp" : "=r"(actual));
  assert(actual == value);
}

static Context *handler(Event ev, Context *ctx) {
  if (ev.event == EVENT_IRQ_TIMER) return ctx;
  assert(ev.event == EVENT_YIELD);
  if (active < 0) boot = ctx;
  else contexts[active] = ctx;
  if (++switches == 129) return boot;
  active = (active + 1) % 2;
  use_root(active);
  return contexts[active];
}

static void worker(void *arg) {
  unsigned id = (uintptr_t)arg;
  volatile uint32_t *last = (void *)0x403ffffc;
  volatile uint32_t *next = (void *)0x40400000;
  int (*entry)(void) = (void *)0x40000000;
  while (1) {
    unsigned round = visits[id];
    assert(*last == 0xa5000000u + id * 0x10000u + round);
    assert(*next == 0x5a000000u + id * 0x10000u + round);
    *last += 1;
    *next += 1;
    // Write code, synchronize instruction fetch, then execute its virtual alias.
    code_pages[id][0] = ((42 + id + round) << 20) | 0x513;
    asm volatile("fence rw, rw; fence.i" : : : "memory");
    assert(entry() == 42 + id + round);
    // Swap the two physical data pages in the current page table, synchronize,
    // and check that the new mapping is visible even before the next yield.
    uint32_t a = user_tables[id][0][1023];
    uint32_t b = user_tables[id][1][0];
    user_tables[id][0][1023] = b;
    user_tables[id][1][0] = a;
    uintptr_t va = 0x403ff000;
    asm volatile("sfence.vma %0, zero" : : "r"(va) : "memory");
    assert(*(volatile uint32_t *)0x403ff000 == 0x5a000001u + id * 0x10000u + round);
    assert(*(volatile uint32_t *)0x40400ffc == 0xa5000001u + id * 0x10000u + round);
    user_tables[id][0][1023] = a;
    user_tables[id][1][0] = b;
    asm volatile("sfence.vma" : : : "memory");
    visits[id]++;
    yield();
  }
}

static void paging_yield(void) {
  cte_init(handler);
  for (unsigned i = 0; i < 32; i++) {
    for (unsigned j = 0; j < WORDS; j++)
      ram_tables[i][j] = ((0x80000000u + i * 0x400000u + j * PAGE) >> 12 << 10) | 0xf;
    for (unsigned id = 0; id < 2; id++) roots[id][512 + i] = pte(ram_tables[i], 1);
  }
  io_table[0] = (0xa0000000u >> 12 << 10) | 0xf;
  for (unsigned id = 0; id < 2; id++) {
    roots[id][640] = pte(io_table, 1);
    roots[id][256] = pte(user_tables[id][0], 1);
    roots[id][257] = pte(user_tables[id][1], 1);
    user_tables[id][0][0] = pte(code_pages[id], 0xf);
    user_tables[id][0][1023] = pte(data_pages[id][0], 0xf);
    user_tables[id][1][0] = pte(data_pages[id][1], 0xf);
    code_pages[id][1] = 0x00008067; // ret
    data_pages[id][0][1023] = 0xa5000000u + id * 0x10000u;
    data_pages[id][1][0] = 0x5a000000u + id * 0x10000u;
    contexts[id] = kcontext((Area){stacks[id], stacks[id] + sizeof(stacks[id])}, worker, (void *)id);
  }
  use_root(0);
  yield();
  assert(visits[0] == 64 && visits[1] == 64);
  asm volatile("csrw satp, zero; sfence.vma" : : : "memory");
  printf("PA4_VME_ISA_PASS: independent Sv32 tables, 128 yields, ASIDs, VPN boundary, remap, instruction fetch synchronization\n");
}

static void csr_check(char op) {
  uintptr_t old, value;
  asm volatile("csrw mscratch, %0" : : "r"(0xa5a5a5a5u));
  switch (op) {
    case 'w':
      asm volatile("csrrwi %0, mscratch, 31" : "=r"(old));
      value = 31;
      break;
    case 's':
      asm volatile("csrrsi %0, mscratch, 26" : "=r"(old));
      value = 0xa5a5a5bfu;
      break;
    case 'c':
      asm volatile("csrrci %0, mscratch, 5" : "=r"(old));
      value = 0xa5a5a5a0u;
      break;
    default:
      old = 0x05000500;
      asm volatile("csrrc %0, mscratch, %0" : "+r"(old));
      value = 0xa0a5a0a5u;
  }
  assert(old == 0xa5a5a5a5u);
  asm volatile("csrr %0, mscratch" : "=r"(old));
  assert(old == value);
  asm volatile("csrw mscratch, zero");
}

static void csr_edges(void) {
  uintptr_t value, old;
  asm volatile("csrrwi zero, mscratch, 31; csrrsi %0, mscratch, 0" : "=r"(old));
  assert(old == 31);
  asm volatile("csrrci %0, mscratch, 0" : "=r"(old));
  assert(old == 31);
  asm volatile("csrrc %0, mscratch, zero" : "=r"(old));
  assert(old == 31);
  value = 0x80000000u;
  asm volatile("csrrs %0, mscratch, %0" : "+r"(value));
  assert(value == 31);
  asm volatile("csrr %0, mscratch" : "=r"(value));
  assert(value == 0x8000001fu);
  value = 0x12345678;
  asm volatile("csrrw %0, mscratch, %0" : "+r"(value));
  assert(value == 0x8000001fu);
  asm volatile("csrrci zero, mscratch, 24; csrrsi zero, mscratch, 3; csrr %0, mscratch" : "=r"(value));
  assert(value == 0x12345663);
  asm volatile("csrrwi zero, mscratch, 0; csrr %0, mscratch" : "=r"(value));
  assert(value == 0);
}

static void mulhsu_check(void) {
  // Constants are computed from signed(rs1) * unsigned(rs2), not guest MULH.
  static const uint32_t vectors[][3] = {
    {0x00000000u, 0x00000000u, 0x00000000u},
    {0x00000000u, 0x00000001u, 0x00000000u},
    {0x00000000u, 0x00000002u, 0x00000000u},
    {0x00000000u, 0x7fffffffu, 0x00000000u},
    {0x00000000u, 0x80000000u, 0x00000000u},
    {0x00000000u, 0xffffffffu, 0x00000000u},
    {0x00000000u, 0xffff0000u, 0x00000000u},
    {0x00000000u, 0x12345678u, 0x00000000u},
    {0x00000000u, 0x87654321u, 0x00000000u},
    {0x00000001u, 0x00000000u, 0x00000000u},
    {0x00000001u, 0x00000001u, 0x00000000u},
    {0x00000001u, 0x00000002u, 0x00000000u},
    {0x00000001u, 0x7fffffffu, 0x00000000u},
    {0x00000001u, 0x80000000u, 0x00000000u},
    {0x00000001u, 0xffffffffu, 0x00000000u},
    {0x00000001u, 0xffff0000u, 0x00000000u},
    {0x00000001u, 0x12345678u, 0x00000000u},
    {0x00000001u, 0x87654321u, 0x00000000u},
    {0x00000002u, 0x00000000u, 0x00000000u},
    {0x00000002u, 0x00000001u, 0x00000000u},
    {0x00000002u, 0x00000002u, 0x00000000u},
    {0x00000002u, 0x7fffffffu, 0x00000000u},
    {0x00000002u, 0x80000000u, 0x00000001u},
    {0x00000002u, 0xffffffffu, 0x00000001u},
    {0x00000002u, 0xffff0000u, 0x00000001u},
    {0x00000002u, 0x12345678u, 0x00000000u},
    {0x00000002u, 0x87654321u, 0x00000001u},
    {0x7fffffffu, 0x00000000u, 0x00000000u},
    {0x7fffffffu, 0x00000001u, 0x00000000u},
    {0x7fffffffu, 0x00000002u, 0x00000000u},
    {0x7fffffffu, 0x7fffffffu, 0x3fffffffu},
    {0x7fffffffu, 0x80000000u, 0x3fffffffu},
    {0x7fffffffu, 0xffffffffu, 0x7ffffffeu},
    {0x7fffffffu, 0xffff0000u, 0x7fff7fffu},
    {0x7fffffffu, 0x12345678u, 0x091a2b3bu},
    {0x7fffffffu, 0x87654321u, 0x43b2a18fu},
    {0x80000000u, 0x00000000u, 0x00000000u},
    {0x80000000u, 0x00000001u, 0xffffffffu},
    {0x80000000u, 0x00000002u, 0xffffffffu},
    {0x80000000u, 0x7fffffffu, 0xc0000000u},
    {0x80000000u, 0x80000000u, 0xc0000000u},
    {0x80000000u, 0xffffffffu, 0x80000000u},
    {0x80000000u, 0xffff0000u, 0x80008000u},
    {0x80000000u, 0x12345678u, 0xf6e5d4c4u},
    {0x80000000u, 0x87654321u, 0xbc4d5e6fu},
    {0xffffffffu, 0x00000000u, 0x00000000u},
    {0xffffffffu, 0x00000001u, 0xffffffffu},
    {0xffffffffu, 0x00000002u, 0xffffffffu},
    {0xffffffffu, 0x7fffffffu, 0xffffffffu},
    {0xffffffffu, 0x80000000u, 0xffffffffu},
    {0xffffffffu, 0xffffffffu, 0xffffffffu},
    {0xffffffffu, 0xffff0000u, 0xffffffffu},
    {0xffffffffu, 0x12345678u, 0xffffffffu},
    {0xffffffffu, 0x87654321u, 0xffffffffu},
    {0xffff0000u, 0x00000000u, 0x00000000u},
    {0xffff0000u, 0x00000001u, 0xffffffffu},
    {0xffff0000u, 0x00000002u, 0xffffffffu},
    {0xffff0000u, 0x7fffffffu, 0xffff8000u},
    {0xffff0000u, 0x80000000u, 0xffff8000u},
    {0xffff0000u, 0xffffffffu, 0xffff0000u},
    {0xffff0000u, 0xffff0000u, 0xffff0001u},
    {0xffff0000u, 0x12345678u, 0xffffedcbu},
    {0xffff0000u, 0x87654321u, 0xffff789au},
    {0x12345678u, 0x00000000u, 0x00000000u},
    {0x12345678u, 0x00000001u, 0x00000000u},
    {0x12345678u, 0x00000002u, 0x00000000u},
    {0x12345678u, 0x7fffffffu, 0x091a2b3bu},
    {0x12345678u, 0x80000000u, 0x091a2b3cu},
    {0x12345678u, 0xffffffffu, 0x12345677u},
    {0x12345678u, 0xffff0000u, 0x12344443u},
    {0x12345678u, 0x12345678u, 0x014b66dcu},
    {0x12345678u, 0x87654321u, 0x09a0cd05u},
    {0x87654321u, 0x00000000u, 0x00000000u},
    {0x87654321u, 0x00000001u, 0xffffffffu},
    {0x87654321u, 0x00000002u, 0xffffffffu},
    {0x87654321u, 0x7fffffffu, 0xc3b2a190u},
    {0x87654321u, 0x80000000u, 0xc3b2a190u},
    {0x87654321u, 0xffffffffu, 0x87654321u},
    {0x87654321u, 0xffff0000u, 0x8765bbbbu},
    {0x87654321u, 0x12345678u, 0xf76c768du},
    {0x87654321u, 0x87654321u, 0xc036b1b9u},
  };
  for (unsigned i=0;i<sizeof(vectors)/sizeof(vectors[0]);i++) {
    uint32_t a=vectors[i][0], b=vectors[i][1], actual;
    asm volatile("mulhsu %0, %1, %2" : "=r"(actual) : "r"(a), "r"(b));
    assert(actual==vectors[i][2]);
    actual=a;
    asm volatile("mulhsu %0, %0, %1" : "+r"(actual) : "r"(b));
    assert(actual==vectors[i][2]);
    actual=b;
    asm volatile("mulhsu %0, %1, %0" : "+r"(actual) : "r"(a));
    assert(actual==vectors[i][2]);
  }
}

int main(const char *args) {
  char op = args[0];
  switch (op) {
    case 'f': asm volatile("fence iorw, iorw" : : : "memory"); break;
    case 'i': asm volatile("fence.i" : : : "memory"); break;
    case 'v': asm volatile("sfence.vma" : : : "memory"); break;
    case 'w': case 's': case 'c': case 'r': csr_check(op); break;
    case 'e': csr_edges(); break;
    case 'm': paging_yield(); return 0;
    case 'h': mulhsu_check(); break;
    default: panic("choose f/i/v/w/s/c/r/e/m/h");
  }
  printf("PA4_ISA_OPERATION_PASS: %c\n", op);
  return 0;
}
