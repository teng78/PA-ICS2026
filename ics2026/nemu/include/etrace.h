#ifndef __ETRACE_H__
#define __ETRACE_H__

#include <common.h>

#ifdef CONFIG_ETRACE
void etrace_raise(vaddr_t pc, word_t cause, vaddr_t mtvec, vaddr_t mepc);
void etrace_mret(vaddr_t pc, vaddr_t target);
#else
static inline void etrace_raise(vaddr_t pc, word_t cause,
    vaddr_t mtvec, vaddr_t mepc) {
}

static inline void etrace_mret(vaddr_t pc, vaddr_t target) {
}
#endif

#endif
