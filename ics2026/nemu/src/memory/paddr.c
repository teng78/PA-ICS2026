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

#include <memory/host.h>
#include <memory/paddr.h>
#include <device/mmio.h>
#include <isa.h>

#if   defined(CONFIG_PMEM_MALLOC)
static uint8_t *pmem = NULL;
#else // CONFIG_PMEM_GARRAY
static uint8_t pmem[CONFIG_MSIZE] PG_ALIGN = {};
#endif

uint8_t* guest_to_host(paddr_t paddr) { return pmem + paddr - CONFIG_MBASE; }
paddr_t host_to_guest(uint8_t *haddr) { return haddr - pmem + CONFIG_MBASE; }

static word_t pmem_read(paddr_t addr, int len) {
  word_t ret = host_read(guest_to_host(addr), len);
  return ret;
}

static void pmem_write(paddr_t addr, int len, word_t data) {
  host_write(guest_to_host(addr), len, data);
}

#ifdef CONFIG_MTRACE
static bool mtrace_in_range(paddr_t addr, int len) {
#ifdef CONFIG_MTRACE_FILTER
  paddr_t start = (paddr_t)CONFIG_MTRACE_START;
  paddr_t end = (paddr_t)CONFIG_MTRACE_END;
  if (len <= 0 || addr < start || addr > end) {
    return false;
  }
  return (paddr_t)(len - 1) <= end - addr;
#else
  return true;
#endif
}

static void mtrace_log(const char *operation, const char *type,
    paddr_t addr, int len, word_t data) {
  if (mtrace_in_range(addr, len)) {
    log_write("[MTRACE] %-5s TYPE=%-4s PC=" FMT_WORD
        " ADDR=" FMT_PADDR " LEN=%d DATA=" FMT_WORD "\n",
        operation, type, cpu.pc, addr, len, data);
  }
}
#endif

static void out_of_bound(paddr_t addr) {
  panic("address = " FMT_PADDR " is out of bound of pmem [" FMT_PADDR ", " FMT_PADDR "] at pc = " FMT_WORD,
      addr, PMEM_LEFT, PMEM_RIGHT, cpu.pc);
}

void init_mem() {
#if   defined(CONFIG_PMEM_MALLOC)
  pmem = malloc(CONFIG_MSIZE);
  assert(pmem);
#endif
  IFDEF(CONFIG_MEM_RANDOM, memset(pmem, rand(), CONFIG_MSIZE));
  Log("physical memory area [" FMT_PADDR ", " FMT_PADDR "]", PMEM_LEFT, PMEM_RIGHT);
}

word_t paddr_read(paddr_t addr, int len) {
  if (likely(in_pmem(addr))) {
    word_t data = pmem_read(addr, len);
    IFDEF(CONFIG_MTRACE, mtrace_log("READ", "PMEM", addr, len, data));
    return data;
  }
#ifdef CONFIG_DEVICE
  word_t data = mmio_read(addr, len);
  IFDEF(CONFIG_MTRACE, mtrace_log("READ", "MMIO", addr, len, data));
  return data;
#endif
  out_of_bound(addr);
  return 0;
}

void paddr_write(paddr_t addr, int len, word_t data) {
  if (likely(in_pmem(addr))) {
    pmem_write(addr, len, data);
    IFDEF(CONFIG_MTRACE, mtrace_log("WRITE", "PMEM", addr, len, data));
    return;
  }
#ifdef CONFIG_DEVICE
  mmio_write(addr, len, data);
  IFDEF(CONFIG_MTRACE, mtrace_log("WRITE", "MMIO", addr, len, data));
  return;
#endif
  out_of_bound(addr);
}
