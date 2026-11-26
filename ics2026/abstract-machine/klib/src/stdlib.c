#include <am.h>
#include <klib.h>
#include <klib-macros.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)
static unsigned long int next = 1;

int rand(void) {
  // RAND_MAX assumed to be 32767
  next = next * 1103515245 + 12345;
  return (unsigned int)(next/65536) % 32768;
}

void srand(unsigned int seed) {
  next = seed;
}

int abs(int x) {
  return (x < 0 ? -x : x);
}

int atoi(const char* nptr) {
  int x = 0;
  while (*nptr == ' ') { nptr ++; }
  while (*nptr >= '0' && *nptr <= '9') {
    x = x * 10 + *nptr - '0';
    nptr ++;
  }
  return x;
}

static uintptr_t addr = 0;

void *malloc(size_t size) {
  const uintptr_t alignment = _Alignof(max_align_t);
  uintptr_t end = (uintptr_t)heap.end;

  if (addr == 0) {
    uintptr_t start = (uintptr_t)heap.start;
    uintptr_t padding = -start & (alignment - 1);
    if (start > end || padding > end - start) return NULL;
    addr = start + padding;
  }

  if (addr > end || size > UINTPTR_MAX - (alignment - 1)) return NULL;
  size_t aligned_size = (size + alignment - 1) & ~(alignment - 1);
  if (aligned_size > end - addr) return NULL;

  void *ret = (void *)addr;
  addr += aligned_size;
  return ret;
}

void free(void *ptr) {
  (void)ptr;
}

#endif
