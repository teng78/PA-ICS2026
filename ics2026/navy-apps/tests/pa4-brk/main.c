#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile unsigned char bss[16389];

int main(int argc, char *argv[], char *envp[]) {
  assert(argc == 1 && strcmp(argv[0], "/bin/pa4-brk") == 0);
  assert(argv[1] == NULL && envp[0] == NULL);
  for (int i = 0; i < sizeof(bss); i++) assert(bss[i] == 0);
  enum { SIZE = 3 * 4096 + 37 };
  unsigned char *before = sbrk(0), *p = sbrk(SIZE);
  assert(p == before);
  for (int i = 0; i < SIZE; i++) { assert(p[i] == 0); p[i] = (i * 17 + 3) & 255; }
  assert(sbrk(-SIZE) == before + SIZE);
  assert(sbrk(SIZE) == before);
  for (int i = 0; i < SIZE; i++) assert(p[i] == ((i * 17 + 3) & 255));
  void *end = sbrk(0);
  assert(sbrk(0x40000000) == (void *)-1 && sbrk(0) == end);
  unsigned char *block = calloc(65539, 1);
  assert(block != NULL);
  for (int i = 0; i < 65539; i++) { assert(block[i] == 0); block[i] = (i ^ 0xa5) & 255; }
  for (int i = 0; i < 65539; i++) assert(block[i] == ((i ^ 0xa5) & 255));
  free(block);
  puts("PA4_BRK_PASS: BSS, argv, new pages, shrink/regrow contents, limit rejection, calloc");
  return 0;
}
