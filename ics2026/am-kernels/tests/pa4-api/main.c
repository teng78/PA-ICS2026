#include <am.h>
#include <klib.h>
#include <klib-macros.h>

#define PAGE 4096
#define CODE ((void *)0x40000000)
#define DATA ((void *)0x40002000)
static uintptr_t freep;
static unsigned allocations, frees, bare_yields, paged_yields;
static unsigned user_yields[2], kernel_yields, nested_yields[2], nesting[2];
static int phase, active = -1;
static AddrSpace spaces[2];
static Context *contexts[3], *boot;
static unsigned char stacks[3][8192 + 7] __attribute__((aligned(16)));
static uint32_t *user_stacks[2], *data_pages[2];
static uintptr_t borrowed_satp;
extern char user_begin[], user_end[], user_loop[], registers_after_ecall[];
extern void register_roundtrip(void);

static uintptr_t csr_satp(void) {
  uintptr_t v;
  asm volatile("csrr %0, satp" : "=r"(v));
  return v;
}
static uintptr_t csr_status(void) {
  uintptr_t v;
  asm volatile("csrr %0, mstatus" : "=r"(v));
  return v;
}
static void *allocate(int size) {
  assert(size > 0 && size % PAGE == 0);
  uintptr_t p = freep;
  freep += size;
  assert(freep <= (uintptr_t)heap.end);
  allocations++;
  memset((void *)p, 0xa5, size);
  return (void *)p;
}
static void release(void *p) { (void)p; frees++; }

static void check_registers(const uintptr_t *regs, uintptr_t sp) {
  for (unsigned i = 1; i < 32; i++) {
    uintptr_t expected = i == 2 ? sp : i == 17 ? (uintptr_t)-1 : 0x5a000000u + i;
    assert(regs[i] == expected);
  }
}
void check_register_snapshot(const uintptr_t *regs, uintptr_t sp) {
  check_registers(regs, sp);
  assert((sp & 15) == 0);
}

static Context *select_next(Context *c) {
  contexts[active] = c;
  active = (active + 1) % 3;
  if (active == 2 && contexts[2]->pdir == NULL) borrowed_satp = csr_satp();
  return contexts[active];
}

static Context *handler(Event e, Context *c) {
  uintptr_t scratch, sp;
  asm volatile("csrr %0, mscratch" : "=r"(scratch));
  asm volatile("mv %0, sp" : "=r"(sp));
  assert(scratch == 0 && (sp & 15) == 0 && !ienabled());
  assert(c->pdir == ((csr_satp() >> 31) ? (void *)(csr_satp() << 12) : NULL));
  if (e.event == EVENT_IRQ_TIMER) return c;
  assert(e.event == EVENT_YIELD && c->mcause == 11);
  if (!phase) {
    if (csr_satp() >> 31) paged_yields++;
    else bare_yields++;
    return c;
  }
  if (active < 0) { boot = c; active = 0; return contexts[0]; }
  unsigned id = active;
  uintptr_t lo = (uintptr_t)stacks[id], hi = (uintptr_t)(stacks[id] + sizeof(stacks[id]));
  assert((uintptr_t)c >= lo && (uintptr_t)c + sizeof(*c) <= hi);
  if (id < 2 && c->np == 0) {
    assert(nesting[id] == 1 && c->mepc >= 0x80000000u);
    assert((c->mstatus & 0x80) == 0);
    nested_yields[id]++;
    return select_next(c);
  }
  if (id < 2) {
    assert(c->np == 1 && c->pdir == spaces[id].ptr);
    assert(c->mepc == (uintptr_t)CODE + (user_loop - user_begin) + 4);
    check_registers(c->gpr, 0x7ffffff0u);
    assert(user_stacks[id][0] == 0xface0000u + id);
    assert(*(volatile uint32_t *)DATA == 0xfeed0000u + id);
    assert(*(volatile uint32_t *)0x40003000 == 0xfeed0000u + id);
    user_yields[id]++;
    if (user_yields[id] % 4 == 0) {
      nesting[id] = 1;
      yield();
      assert(active == id && !ienabled() && c->pdir == spaces[id].ptr);
      nesting[id] = 0;
    }
  } else {
    assert(c->np == 0 && c->mepc == (uintptr_t)registers_after_ecall);
    check_registers(c->gpr, c->gpr[2]);
    assert((c->gpr[2] & 15) == 0);
    kernel_yields++;
  }
  if (user_yields[0] >= 64 && user_yields[1] >= 64 && kernel_yields >= 64) return boot;
  return select_next(c);
}

static void observer(void *arg) {
  assert(arg == (void *)0x12345678 && csr_satp() == borrowed_satp);
  while (1) register_roundtrip();
}

static void check_initial(Context *c, Area stack, void *entry, uintptr_t arg, void *pdir, unsigned np) {
  assert((uintptr_t)c >= (uintptr_t)stack.start && (uintptr_t)(c + 1) <= (uintptr_t)stack.end);
  assert((c->gpr[2] & 15) == 0);
  assert(c->mepc == (uintptr_t)entry && c->GPRx == arg && c->pdir == pdir);
  // 教材 PA4 DiffTest 段（PDF PAGE 296）：内核上下文 MPP=M(0x1880)，
  // 用户上下文 MPP=U + MXR + SUM(0xC0080)；kcontext 与 ucontext 需分别断言。
  uintptr_t want_status = np ? (0x80u | (1u << 19) | (1u << 18)) : 0x1880u;
  assert(c->mcause == 0 && c->mstatus == want_status && c->np == np);
  for (unsigned i = 1; i < 32; i++) if (i != 2 && i != 10) assert(c->gpr[i] == 0);
}

static void check_interrupt_api(void) {
  for (unsigned i = 0; i < 32; i++) {
    iset(false);
    uintptr_t original = csr_status();
    assert(!(original & 8) && !ienabled());
    iset(true);
    assert((csr_status() & 8) && ienabled());
    assert((csr_status() & ~0x88u) == (original & ~0x88u));
    iset(false);
    assert(!(csr_status() & 8) && !ienabled());
  }
}

static void invalid_mapping(char kind) {
  protect(&spaces[0]);
  void *page = allocate(PAGE);
  if (kind != 'u') map(&spaces[0], DATA, page, MMAP_READ | MMAP_WRITE);
  uint32_t *root = spaces[0].ptr;
  if (kind == 'd') root[(uintptr_t)DATA >> 22] = 0;
  if (kind == 'l') {
    uint32_t *table = (void *)((root[(uintptr_t)DATA >> 22] >> 10) << 12);
    table[((uintptr_t)DATA >> 12) & 1023] &= ~1u;
  }
  uintptr_t satp = 0x80000000u | ((uintptr_t)spaces[0].ptr >> 12);
  printf("EXPECT_INVALID_%c: access must terminate NEMU at the invalid PTE\n", kind);
  asm volatile("csrw satp, %0" : : "r"(satp) : "memory");
  volatile uint32_t value = *(volatile uint32_t *)DATA;
  (void)value;
  panic("invalid mapping was accepted");
}

int main(const char *args) {
  freep = ROUNDUP((uintptr_t)heap.start, PAGE);
  if (args[0] == 'v') {
    assert(vme_init(allocate, release));
    assert(cte_init(handler));
  } else {
    assert(cte_init(handler));
    for (unsigned i = 0; i < 16; i++) yield();
    assert(bare_yields == 16);
    check_interrupt_api();
    assert(vme_init(allocate, release));
  }
  check_interrupt_api();
  for (unsigned i = 0; i < 16; i++) yield();
  assert(paged_yields == 16 && allocations > 0 && frees == 0);
  if (args[0] == 'd' || args[0] == 'l' || args[0] == 'u') invalid_mapping(args[0]);
  memset(stacks, 0xa5, sizeof(stacks));
  for (unsigned id = 0; id < 2; id++) {
    protect(&spaces[id]);
    assert(spaces[id].pgsize == PAGE && spaces[id].area.start == CODE);
    assert(spaces[id].area.end == (void *)0x80000000 && spaces[id].ptr != NULL);
    void *code = allocate(PAGE);
    user_stacks[id] = allocate(PAGE);
    data_pages[id] = allocate(PAGE);
    user_stacks[id][0] = 0xface0000u + id;
    data_pages[id][0] = 0xfeed0000u + id;
    memcpy(code, user_begin, user_end - user_begin);
    map(&spaces[id], CODE, code, MMAP_READ);
    // prot=0 is used for kernel identity mappings by the course framework.
    // In this PA's no-permission model it still creates a valid mapping.
    map(&spaces[id], DATA, data_pages[1 - id] ? data_pages[1 - id] : code, MMAP_NONE);
    map(&spaces[id], DATA, data_pages[id], MMAP_WRITE); // replace an existing mapping
    map(&spaces[id], (void *)0x40003000, data_pages[id], MMAP_NONE);
    map(&spaces[id], (void *)0x7ffff000, user_stacks[id], MMAP_READ | MMAP_WRITE);
    Area stack = {stacks[id], stacks[id] + sizeof(stacks[id])};
    contexts[id] = ucontext(&spaces[id], stack, CODE);
    check_initial(contexts[id], stack, CODE, 0, spaces[id].ptr, 1);
    contexts[id]->GPRx = 0x7ffffff0;
  }
  assert(spaces[0].ptr != spaces[1].ptr && data_pages[0] != data_pages[1]);
  Area stack = {stacks[2], stacks[2] + sizeof(stacks[2])};
  contexts[2] = kcontext(stack, observer, (void *)0x12345678);
  check_initial(contexts[2], stack, observer, 0x12345678, NULL, 0);
  phase = 1;
  yield();
  assert(nested_yields[0] >= 16 && nested_yields[1] >= 16);
  assert(data_pages[0][0] == 0xfeed0000 && data_pages[1][0] == 0xfeed0001);
  unprotect(&spaces[0]);
  unprotect(&spaces[1]);
  assert(frees == 0); // PA does not require physical page reclamation.
  printf("PA4_API_PASS: init=%c bare=%u paged=%u user=%u/%u kernel=%u reentry=%u/%u; all GPRs, context init/alignment, NULL pdir, iset/ienabled, remap\n",
    args[0], bare_yields, paged_yields, user_yields[0], user_yields[1], kernel_yields, nested_yields[0], nested_yields[1]);
  return 0;
}
