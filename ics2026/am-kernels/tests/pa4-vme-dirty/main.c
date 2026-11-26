#include <am.h>
#include <klib.h>
#include <klib-macros.h>

#define PAGE 4096
#define CODE ((void *)0x40000000)
#define DATA ((volatile uint32_t *)0x40002000)
static AddrSpace spaces[2];
static Context *contexts[2], *boot;
static unsigned char stacks[2][32768] __attribute__((aligned(16)));
static uint32_t *data_pages[2], *code_pages[2];
static uintptr_t freep;
static int phase, active = -1, rounds, visits[2];
extern char payload_begin[], payload_end[];

static void *pgalloc(int bytes) {
  assert(bytes > 0 && bytes % PAGE == 0);
  void *p = (void *)freep;
  freep += bytes;
  assert(freep <= (uintptr_t)heap.end);
  // An AM allocator may return used pages (the bundled simple_pgalloc does
  // not clear them). Poison them to make this reproducible on every run.
  memset(p, 0xa5, bytes);
  return p;
}
static void pgfree(void *p) { panic("unexpected free"); }

static void worker(void *arg) {
  int id = (uintptr_t)arg;
  while (1) {
    assert(*DATA == 0xabc00000u + id * 0x10000u + visits[id]);
    assert(((int (*)(void))CODE)() == 42 + id);
    *DATA += 1;
    visits[id]++;
    yield();
  }
}
static void observer(void *arg) {
  assert(arg == (void *)0x12345678);
  while (1) {
    assert(*DATA == (unsigned)visits[0]);
    assert(data_pages[0][0] == *DATA);
    yield();
  }
}
static Context *handler(Event e, Context *c) {
  if (e.event == EVENT_IRQ_TIMER) return c;
  assert(e.event == EVENT_YIELD);
  uintptr_t satp, sp;
  asm volatile("csrr %0, satp" : "=r"(satp));
  asm volatile("mv %0, sp" : "=r"(sp));
  assert((sp & 15) == 0 && (satp >> 31) == 1);
  assert(c->pdir == (void *)(satp << 12));
  if (active < 0) boot = c;
  else {
    contexts[active] = c;
    if (phase == 2) {
      visits[active]++;
      assert(c->pdir == spaces[0].ptr);
      if (active == 0) {
        assert(c->mepc >= 0x40000000 && c->mepc < 0x40001000);
        assert(c->gpr[2] >= 0x7fff8000 && c->gpr[2] < 0x80000000);
      }
    }
  }
  if (++rounds == 21) {
    assert(visits[0] == 10 && visits[1] == 10);
    if (phase == 1) return boot;
    printf("PA4_VME_DIRTY_PASS: nonidentity fetch/read/write, isolated address spaces, kernel/user stacks, satp capture/switch, NULL kernel pdir\n");
    halt(0);
  }
  active = (active + 1) % 2;
  return contexts[active];
}

int main(void) {
  freep = ROUNDUP((uintptr_t)heap.start, PAGE);
  cte_init(handler);
  vme_init(pgalloc, pgfree);
  for (int i = 0; i < 2; i++) {
    protect(&spaces[i]);
    code_pages[i] = pgalloc(PAGE);
    data_pages[i] = pgalloc(PAGE);
    code_pages[i][0] = ((42u + i) << 20) | 0x513; // addi a0, zero, 42+i
    code_pages[i][1] = 0x00008067; // ret
    data_pages[i][0] = 0xabc00000u + i * 0x10000u;
    map(&spaces[i], CODE, code_pages[i], MMAP_READ | MMAP_WRITE);
    map(&spaces[i], (void *)DATA, data_pages[i], MMAP_READ | MMAP_WRITE);
    contexts[i] = kcontext((Area){stacks[i], stacks[i]+sizeof(stacks[i])}, worker, (void *)(uintptr_t)i);
    assert(contexts[i]->pdir == NULL);
    contexts[i]->pdir = spaces[i].ptr;
  }
  phase = 1;
  yield();
  assert(data_pages[0][0] == 0xabc0000a && data_pages[1][0] == 0xabc1000a);
  phase = 2; active = -1; rounds = 0; visits[0] = visits[1] = 0;
  data_pages[0][0] = 0;
  assert(payload_end - payload_begin < PAGE);
  memcpy(code_pages[0], payload_begin, payload_end - payload_begin);
  void *user_stack = pgalloc(32768);
  for (int i = 0; i < 8; i++)
    map(&spaces[0], (void *)(0x7fff8000u+i*PAGE), (char *)user_stack+i*PAGE, MMAP_READ|MMAP_WRITE);
  contexts[0] = ucontext(&spaces[0], (Area){stacks[0], stacks[0]+sizeof(stacks[0])}, CODE);
  contexts[0]->GPRx = 0x7ffffff0;
  contexts[1] = kcontext((Area){stacks[1], stacks[1]+sizeof(stacks[1])}, observer, (void *)0x12345678);
  assert(contexts[1]->pdir == NULL);
  yield();
  panic("unexpected return");
}
