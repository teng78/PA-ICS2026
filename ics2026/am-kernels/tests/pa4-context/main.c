#include <am.h>
#include <klib.h>
#include <klib-macros.h>

static unsigned char stacks[2][32768] __attribute__((aligned(16)));
static Context *contexts[2];
static int active = -1, rounds;
static unsigned visits[2];

static void check_stack(void) {
  uintptr_t sp;
  asm volatile("mv %0, sp" : "=r"(sp));
  assert((sp & 15) == 0);
}

static void worker(void *arg) {
  uintptr_t value = (uintptr_t)arg;
  assert(value == 0x12345678 || value == 0x9abcde00);
  int id = value == 0x12345678 ? 0 : 1;
  volatile uintptr_t guard[4] = {value, ~value, value + 123, value ^ 0x55aa};
  while (1) {
    check_stack();
    for (int i = 0; i < 4; i++) {
      uintptr_t expected[] = {value, ~value, value + 123, value ^ 0x55aa};
      assert(guard[i] == expected[i]);
    }
    visits[id]++;
    yield();
  }
}

static Context *handler(Event e, Context *prev) {
  check_stack();
  if (e.event == EVENT_IRQ_TIMER) return prev;
  assert(e.event == EVENT_YIELD);
  if (active >= 0) contexts[active] = prev;
  if (++rounds == 41) {
    assert(visits[0] == 20 && visits[1] == 20);
    printf("PA4_CONTEXT_PASS: arguments, aligned stacks, returned context, saved locals\n");
    halt(0);
  }
  active = (active + 1) % 2;
  return contexts[active];
}

int main(void) {
  cte_init(handler);
  contexts[0] = kcontext((Area){stacks[0], stacks[0] + sizeof(stacks[0])}, worker, (void *)0x12345678);
  contexts[1] = kcontext((Area){stacks[1], stacks[1] + sizeof(stacks[1])}, worker, (void *)0x9abcde00);
  yield();
  panic("boot context resumed");
}
