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
#include <memory/vaddr.h>
#include <memory/paddr.h>

paddr_t isa_mmu_translate(vaddr_t vaddr, int len, int type) {
  (void)type;
  if ((vaddr & PAGE_MASK) + len > PAGE_SIZE) return MEM_RET_CROSS_PAGE;
  paddr_t root = (cpu.satp & 0x003fffff) << 12;
  uint32_t pde = paddr_read(root + ((vaddr >> 22) & 0x3ff) * 4, 4);
  Assert(pde & 1, "Invalid Sv32 directory: va=0x%x satp=0x%x", vaddr, cpu.satp);
  paddr_t table = (pde >> 10) << 12;
  // In Sv32 an R/X entry at either level is a leaf. For a first-level leaf,
  // VPN[0] supplies the low PPN bits instead of indexing a second-level table.
  if (pde & 0xa) {
    Assert((table & 0x3fffff) == 0, "Misaligned Sv32 megapage: va=0x%x pde=0x%x", vaddr, pde);
    return table | (vaddr & 0x3ff000) | MEM_RET_OK;
  }
  uint32_t pte = paddr_read(table + ((vaddr >> 12) & 0x3ff) * 4, 4);
  Assert(pte & 1, "Invalid Sv32 page: va=0x%x pde=0x%x", vaddr, pde);
  // NEMU's MMU API returns the page base and status, not the final byte address.
  return ((pte >> 10) << 12) | MEM_RET_OK;
}
