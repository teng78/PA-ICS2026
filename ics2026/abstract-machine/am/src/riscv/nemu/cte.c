#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>

static Context* (*user_handler)(Event, Context*) = NULL;

_Static_assert(offsetof(Context, gpr) == 0, "Context.gpr offset mismatch");
_Static_assert(offsetof(Context, pdir) == 0, "Context.pdir offset mismatch");
_Static_assert(offsetof(Context, mcause) == NR_REGS * sizeof(uintptr_t),
    "Context.mcause offset mismatch");
_Static_assert(offsetof(Context, mstatus) == (NR_REGS + 1) * sizeof(uintptr_t),
    "Context.mstatus offset mismatch");
_Static_assert(offsetof(Context, mepc) == (NR_REGS + 2) * sizeof(uintptr_t),
    "Context.mepc offset mismatch");
_Static_assert(offsetof(Context, np) == (NR_REGS + 3) * sizeof(uintptr_t),
    "Context.np offset mismatch");
_Static_assert(sizeof(Context) == (NR_REGS + 4) * sizeof(uintptr_t),
    "Context size mismatch");

void __am_get_cur_as(Context *c);
void __am_switch(Context *c);

Context* __am_irq_handle(Context *c) {
  __am_get_cur_as(c);
  if (user_handler) {
    Event ev = {0};
    switch (c->mcause) {
      case 8: case 11:
        ev.event = (c->GPR1 == (uintptr_t)-1 ? EVENT_YIELD : EVENT_SYSCALL);
        c->mepc += 4;
        break;
      case 0x80000007: ev.event = EVENT_IRQ_TIMER; break;
      default: ev.event = EVENT_ERROR; break;
    }

    c = user_handler(ev, c);
    assert(c != NULL);
  }

  __am_switch(c);
  return c;
}

extern void __am_asm_trap(void);

bool cte_init(Context*(*handler)(Event, Context*)) {
  // initialize exception entry
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));

  asm volatile("csrw mscratch, zero");

  // register event handler
  user_handler = handler;

  return true;
}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  uintptr_t top = (uintptr_t)kstack.end & ~(uintptr_t)15;
  assert(top >= (uintptr_t)kstack.start + sizeof(Context));
  Context *c = (Context *)(top - sizeof(Context));
  memset(c, 0, sizeof(*c));
  c->gpr[2] = top;
  c->GPRx = (uintptr_t)arg;
  c->mepc = (uintptr_t)entry;
  c->mstatus = 0x1880;
  return c;
}

void yield() {
#ifdef __riscv_e
  asm volatile("li a5, -1; ecall");
#else
  asm volatile("li a7, -1; ecall");
#endif
}

bool ienabled() {
  uintptr_t status;
  asm volatile("csrr %0, mstatus" : "=r"(status));
  return (status & 0x8) != 0;
}

void iset(bool enable) {
  uintptr_t status;
  asm volatile("csrr %0, mstatus" : "=r"(status));
  status = enable ? status | 0x8 : status & ~(uintptr_t)0x8;
  asm volatile("csrw mstatus, %0" : : "r"(status) : "memory");
}
