#include <am.h>
#include <klib.h>
#include <klib-macros.h>

static unsigned char stacks[2][32768] __attribute__((aligned(16)));
static Context *contexts[2];
static volatile unsigned progress[2], ticks;
static int active = -1;
static unsigned slices[2];
extern void spin(volatile unsigned *);

static Context *handler(Event e, Context *c) {
  assert(!ienabled());
  if (e.event == EVENT_IRQ_TIMER) {
    assert(c->mcause == 0x80000007 && (c->mstatus & 0x88) == 0x80);
    ticks++;
    if (active < 0) return c;
    assert(progress[active] > 0);
    slices[active]++;
    if (slices[0] >= 30 && slices[1] >= 30) {
      printf("PA4_TIMER_PASS: masked pending IRQ, MIE/MPIE, 60 preemptions, no-yield register loops, both counters progress\n");
      halt(0);
    }
  } else assert(e.event == EVENT_YIELD);
  if (active >= 0) contexts[active] = c;
  active = (active + 1) % 2;
  return contexts[active];
}

static void worker(void *arg) {
  unsigned id = (uintptr_t)arg;
  assert(id < 2 && ienabled());
  spin(&progress[id]);
  panic("spin returned");
}

static void masked_wait(void) {
  iset(false);
  assert(!ienabled());
  unsigned before = ticks;
  uint64_t start = io_read(AM_TIMER_UPTIME).us;
  while (io_read(AM_TIMER_UPTIME).us - start < 50000) {}
  assert(ticks == before);
  iset(true);
  assert(ienabled());
  start = io_read(AM_TIMER_UPTIME).us;
  while (ticks == before && io_read(AM_TIMER_UPTIME).us - start < 50000) {}
  assert(ticks > before);
}

int main(void) {
  ioe_init();
  cte_init(handler);
  masked_wait();
  masked_wait();
  iset(false);
  for (unsigned i = 0; i < 2; i++)
    contexts[i] = kcontext((Area){stacks[i], stacks[i]+sizeof(stacks[i])}, worker, (void *)i);
  yield();
  panic("boot resumed");
}
