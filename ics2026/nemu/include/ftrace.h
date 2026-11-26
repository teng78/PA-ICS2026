/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
***************************************************************************************/

#ifndef __FTRACE_H__
#define __FTRACE_H__

#include <common.h>

bool init_ftrace(const char *const *elf_files, size_t nr_elf_files);
void ftrace_step(vaddr_t pc, vaddr_t snpc, vaddr_t dnpc, uint32_t inst);

#endif
