#include <am.h>
#include <unistd.h>
#include <stdlib.h>

static uint8_t heap_buffer[8 * 1024 * 1024];
Area heap = { heap_buffer, heap_buffer + sizeof(heap_buffer) };

void putch(char ch) {
  write(1, &ch, 1);
}

void halt(int code) {
  exit(code);
}
