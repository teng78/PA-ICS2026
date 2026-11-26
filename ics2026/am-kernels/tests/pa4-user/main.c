#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#define PAGE 4096
static AddrSpace spaces[2];
static Context *contexts[2];
static unsigned char stacks[2][32768] __attribute__((aligned(16)));
static unsigned *data[2];
static uintptr_t freep;
static int active = -1, nesting;
static unsigned timers[2], reentries[2];
extern char user_begin[], user_end[];
static void *alloc(int size) {
  assert(size > 0 && size % PAGE == 0);
  void *p = (void *)freep;
  freep += size;
  assert(freep <= (uintptr_t)heap.end);
  memset(p, 0, size);
  return p;
}
static void release(void *p) { panic("unexpected free"); }
static Context *next(Context *c) {
  if (active >= 0) contexts[active] = c;
  active = (active + 1) % 2;
  return contexts[active];
}
static Context *handler(Event e, Context *c) {
  assert(!ienabled());
  if (active < 0) { assert(e.event == EVENT_YIELD); return next(c); }
  int id = active;
  assert((uintptr_t)c >= (uintptr_t)stacks[id]);
  assert((uintptr_t)c + sizeof(*c) <= (uintptr_t)(stacks[id]+sizeof(stacks[id])));
  assert(c->pdir == spaces[id].ptr);
  if (e.event == EVENT_IRQ_TIMER) {
    timers[id]++;
    if (timers[0] >= 20 && timers[1] >= 20 && reentries[0] >= 50 && reentries[1] >= 50) {
      assert(data[0][0] == 0x12345678 && data[1][0] == 0x12345679);
      assert(data[0][1] > 1000 && data[1][1] > 1000);
      printf("PA4_USER_PASS: two same-VA users, physical kernel stacks, nested CTE yield, 40+ preemptions, isolated data/registers/stacks\n");
      halt(0);
    }
    return next(c);
  }
  assert(e.event == EVENT_YIELD);
  if (c->mepc >= 0x80000000u) {
    reentries[id]++;
    return next(c);
  }
  assert(c->mepc >= 0x40000000 && c->mepc < 0x40001000);
  assert(c->gpr[2] >= 0x7ffff000 && c->gpr[2] < 0x80000000);
  nesting++;
  yield();
  nesting--;
  assert(active == id && c->pdir == spaces[id].ptr);
  return c;
}
int main(void) {
  cte_init(handler);
  freep = ROUNDUP((uintptr_t)heap.start, PAGE);
  vme_init(alloc, release);
  for (unsigned i=0; i<2; i++) {
    protect(&spaces[i]);
    void *code = alloc(PAGE), *stack = alloc(PAGE);
    data[i] = alloc(PAGE);
    assert(user_end-user_begin < PAGE);
    memcpy(code, user_begin, user_end-user_begin);
    map(&spaces[i], (void *)0x40000000, code, MMAP_READ|MMAP_WRITE);
    map(&spaces[i], (void *)0x40002000, data[i], MMAP_READ|MMAP_WRITE);
    map(&spaces[i], (void *)0x7ffff000, stack, MMAP_READ|MMAP_WRITE);
    contexts[i] = ucontext(&spaces[i], (Area){stacks[i], stacks[i]+sizeof(stacks[i])}, (void *)0x40000000);
    contexts[i]->GPRx = 0x7ffffff0;
    contexts[i]->gpr[11] = 0x12345678+i;
  }
  yield();
  panic("boot returned");
}
