#include <am.h>
#include <klib.h>
#include <klib-macros.h>

#define PAGE 4096
static uintptr_t freep;
static AddrSpace spaces[2];
static Context *contexts[2], *boot;
static unsigned char kstacks[2][8192] __attribute__((aligned(16)));
static unsigned yields[2], completed;
static int active = -1, failed;
static int timer_reentry, in_handler;
static volatile unsigned nested_timers;
extern char user_begin[], user_end[];

static void *allocate(int size) {
  uintptr_t p = freep;
  freep += size;
  assert(size > 0 && size % PAGE == 0 && freep <= (uintptr_t)heap.end);
  memset((void *)p, 0xa5, size);
  return (void *)p;
}
static void release(void *p) { (void)p; }
static Context *handler(Event e, Context *c) {
  if (e.event == EVENT_IRQ_TIMER) {
    if (in_handler) {
      assert(c->np == 0 && c->pdir == spaces[active].ptr);
      assert((uintptr_t)c >= (uintptr_t)kstacks[active]);
      assert((uintptr_t)(c + 1) <= (uintptr_t)(kstacks[active] + sizeof(kstacks[active])));
      nested_timers++;
    }
    return c;
  }
  if (active < 0) {
    assert(e.event == EVENT_YIELD);
    boot = c;
    active = 0;
    return contexts[active];
  }
  assert(c->np == 1 && c->pdir == spaces[active].ptr);
  if (e.event == EVENT_SYSCALL) {
    assert(c->GPR1 == 42);
    if (c->GPRx) {
      printf("STACK_CORRUPTION: context=%d initial_sp=%x offset=%u got=%x expected=1234abcd\n",
        active, (unsigned)c->gpr[9], (unsigned)c->gpr[5], (unsigned)c->gpr[11]);
      failed = 1;
      return boot;
    }
    completed++;
    if (completed == 2) return boot;
  } else {
    assert(e.event == EVENT_YIELD);
    yields[active]++;
    if (timer_reentry && yields[active] == 1) {
      unsigned before = nested_timers;
      in_handler = 1;
      iset(true);
      while (nested_timers == before) asm volatile("" ::: "memory");
      iset(false);
      in_handler = 0;
    }
  }
  contexts[active] = c;
  active ^= 1;
  return contexts[active];
}
int main(const char *args) {
  freep = ROUNDUP((uintptr_t)heap.start, PAGE);
  timer_reentry = args[0] == 't';
  if (args[0] == 'v') {
    vme_init(allocate, release);
    cte_init(handler);
  } else {
    cte_init(handler);
    vme_init(allocate, release);
  }
  memset(kstacks, 0xa5, sizeof(kstacks));
  for (int id = 0; id < 2; id++) {
    protect(&spaces[id]);
    void *code = allocate(PAGE), *stack = allocate(PAGE);
    memcpy(code, user_begin, user_end - user_begin);
    map(&spaces[id], spaces[id].area.start, code, MMAP_READ);
    map(&spaces[id], (char *)spaces[id].area.end - PAGE, stack, MMAP_READ | MMAP_WRITE);
    Area kstack = {kstacks[id], kstacks[id] + sizeof(kstacks[id])};
    contexts[id] = ucontext(&spaces[id], kstack, spaces[id].area.start);
    // ucontext() 不设置用户 sp，由调用方显式设置
    contexts[id]->gpr[2] = (uintptr_t)spaces[id].area.end - (args[0] == 'e' ? 128 : 0);
  }
  yield();
  if (failed) return 1;
  assert(completed == 2 && yields[0] == 128 && yields[1] == 128);
  assert(!timer_reentry || nested_timers >= 2);
  printf("PA4_ENTRY_PASS: mode=%c user_yields=%u/%u nested_timers=%u; stack canaries preserved without startup code\n",
    args[0], yields[0], yields[1], nested_timers);
  return 0;
}
