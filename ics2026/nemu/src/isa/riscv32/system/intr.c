/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <isa.h>
#include <etrace.h>

word_t isa_raise_intr(word_t NO, vaddr_t epc) {
  cpu.mepc = epc;
  cpu.mcause = NO;
  cpu.mstatus = (cpu.mstatus & ~0x88u) | ((cpu.mstatus & 0x8u) << 4);
  etrace_raise(epc, NO, cpu.mtvec, cpu.mepc);
  return cpu.mtvec;
}

word_t isa_query_intr() {
  if (cpu.INTR && (cpu.mstatus & 0x8u)) {
    cpu.INTR = false;
    return 0x80000007u;
  }
  return INTR_EMPTY;
}
