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
#include <memory/paddr.h>
#include <memory/vaddr.h>

static paddr_t translate(vaddr_t addr, int len, int type) {
  int mode = isa_mmu_check(addr, len, type);
  if (mode == MMU_DIRECT) return addr;
  Assert(mode == MMU_TRANSLATE, "MMU check failed: va=0x%x mode=%d", addr, mode);
  paddr_t result = isa_mmu_translate(addr, len, type);
  Assert((result & PAGE_MASK) == MEM_RET_OK,
      "MMU translation failed: va=0x%x result=0x%x", addr, result);
  return (result & ~PAGE_MASK) | (addr & PAGE_MASK);
}

word_t vaddr_ifetch(vaddr_t addr, int len) {
  return paddr_read(translate(addr, len, MEM_TYPE_IFETCH), len);
}

word_t vaddr_read(vaddr_t addr, int len) {
  return paddr_read(translate(addr, len, MEM_TYPE_READ), len);
}

void vaddr_write(vaddr_t addr, int len, word_t data) {
  paddr_write(translate(addr, len, MEM_TYPE_WRITE), len, data);
}
