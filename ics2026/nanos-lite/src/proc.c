#include <proc.h>

#define MAX_NR_PROC 4

#ifndef DEFAULT_PROGRAM
# define DEFAULT_PROGRAM "/bin/nterm"
#endif

static PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;
static PCB *fg_pcb = &pcb[0];
static PCB *bg_pcb;
static int fg_event;

int take_fg_event(void) {
  if (current != fg_pcb) return AM_KEY_NONE;
  int key = fg_event;
  fg_event = AM_KEY_NONE;
  return key;
}

void switch_fg_pcb(int index) {
#if SYSTEM_DEMO
  assert(index >= 0 && index < 3);
  if (fg_pcb != &pcb[index]) {
    fg_pcb = &pcb[index];
    fg_event = AM_KEY_F1 + index;
    Log("Foreground switched to F%d", index + 1);
  }
#else
  (void)index;
#endif
}

void switch_boot_pcb() {
  current = &pcb_boot;
}

void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    Log("Hello World from Nanos-lite with arg '%d' for the %dth time!", (uintptr_t)arg, j);
    j ++;
    uint64_t start = io_read(AM_TIMER_UPTIME).us;
    while (io_read(AM_TIMER_UPTIME).us - start < 500000) {}
  }
}

void context_kload(PCB *p, void (*entry)(void *), void *arg) {
  p->cp = kcontext((Area){p->stack, p + 1}, entry, arg);
}

void init_proc() {
  switch_boot_pcb();

  Log("Initializing processes...");

#if SYSTEM_DEMO
  char *pal_argv[] = {"/bin/pal", "--skip", NULL};
  char *bird_argv[] = {"/bin/bird", NULL};
  char *slider_argv[] = {"/bin/nslider", NULL};
  context_uload(&pcb[0], pal_argv[0], pal_argv, NULL);
  context_uload(&pcb[1], bird_argv[0], bird_argv, NULL);
  context_uload(&pcb[2], slider_argv[0], slider_argv, NULL);
  bg_pcb = &pcb[3];
#else
  char *argv[] = {DEFAULT_PROGRAM, NULL};
  char *pal_argv[] = {DEFAULT_PROGRAM, "--skip", NULL};
  context_uload(&pcb[0], DEFAULT_PROGRAM,
      strcmp(DEFAULT_PROGRAM, "/bin/pal") == 0 ? pal_argv : argv, NULL);
  bg_pcb = &pcb[1];
#endif
  char *hello_argv[] = {"/bin/hello", NULL};
  context_uload(bg_pcb, "/bin/hello", hello_argv, NULL);

}

Context* schedule(Context *prev) {
  current->cp = prev;
  static unsigned ticks;
  current = (++ticks % 20 == 0 ? bg_pcb : fg_pcb);
  return current->cp;
}
