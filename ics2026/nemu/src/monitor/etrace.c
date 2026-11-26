#include <common.h>
#include <etrace.h>

#ifdef CONFIG_ETRACE
static bool etrace_enabled(void) {
  static int enabled = -1;
  if (enabled < 0) {
    const char *value = getenv("NEMU_ETRACE");
    enabled = value == NULL || strcmp(value, "0") != 0;
  }
  return enabled;
}

static void etrace_raise_to(FILE *fp, vaddr_t pc, word_t cause,
    vaddr_t mtvec, vaddr_t mepc) {
  fprintf(fp, "[ETRACE] raise pc=" FMT_WORD " cause=" FMT_WORD
      " mtvec=" FMT_WORD " mepc=" FMT_WORD "\n",
      pc, cause, mtvec, mepc);
  fflush(fp);
}

static void etrace_mret_to(FILE *fp, vaddr_t pc, vaddr_t target) {
  fprintf(fp, "[ETRACE] mret  pc=" FMT_WORD " target=" FMT_WORD "\n",
      pc, target);
  fflush(fp);
}

void etrace_raise(vaddr_t pc, word_t cause, vaddr_t mtvec, vaddr_t mepc) {
  if (!etrace_enabled()) return;
  etrace_raise_to(stdout, pc, cause, mtvec, mepc);
  extern FILE *log_fp;
  if (log_fp != NULL && log_fp != stdout) {
    etrace_raise_to(log_fp, pc, cause, mtvec, mepc);
  }
}

void etrace_mret(vaddr_t pc, vaddr_t target) {
  if (!etrace_enabled()) return;
  etrace_mret_to(stdout, pc, target);
  extern FILE *log_fp;
  if (log_fp != NULL && log_fp != stdout) {
    etrace_mret_to(log_fp, pc, target);
  }
}
#endif
