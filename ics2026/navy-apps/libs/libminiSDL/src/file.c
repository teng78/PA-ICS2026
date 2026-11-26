#include <sdl-file.h>
#include <stdlib.h>
#include <string.h>

static int64_t file_size(SDL_RWops *rw) {
  long pos = ftell(rw->fp);
  if (pos < 0 || fseek(rw->fp, 0, SEEK_END) != 0) return -1;
  long size = ftell(rw->fp);
  if (fseek(rw->fp, pos, SEEK_SET) != 0) return -1;
  return size;
}

static int64_t file_seek(SDL_RWops *rw, int64_t offset, int whence) {
  if (fseek(rw->fp, (long)offset, whence) != 0) return -1;
  return ftell(rw->fp);
}

static size_t file_read(SDL_RWops *rw, void *buf, size_t size, size_t nmemb) {
  return fread(buf, size, nmemb, rw->fp);
}

static size_t file_write(SDL_RWops *rw, const void *buf, size_t size, size_t nmemb) {
  return fwrite(buf, size, nmemb, rw->fp);
}

static int file_close(SDL_RWops *rw) {
  int ret = fclose(rw->fp);
  free(rw);
  return ret;
}

static int64_t mem_size(SDL_RWops *rw) { return rw->mem.size; }

static int64_t mem_seek(SDL_RWops *rw, int64_t offset, int whence) {
  int64_t base;
  if (whence == RW_SEEK_SET) base = 0;
  else if (whence == RW_SEEK_CUR) base = rw->mem.pos;
  else if (whence == RW_SEEK_END) base = rw->mem.size;
  else return -1;
  int64_t next = base + offset;
  if (next < 0 || next > rw->mem.size) return -1;
  rw->mem.pos = next;
  return next;
}

static size_t mem_read(SDL_RWops *rw, void *buf, size_t size, size_t nmemb) {
  if (size == 0 || nmemb == 0) return 0;
  size_t available = (size_t)(rw->mem.size - rw->mem.pos);
  size_t count = nmemb;
  if (count > available / size) count = available / size;
  memcpy(buf, rw->mem.base + rw->mem.pos, count * size);
  rw->mem.pos += (ssize_t)(count * size);
  return count;
}

static size_t mem_write(SDL_RWops *rw, const void *buf, size_t size, size_t nmemb) {
  if (size == 0 || nmemb == 0) return 0;
  size_t available = (size_t)(rw->mem.size - rw->mem.pos);
  size_t count = nmemb;
  if (count > available / size) count = available / size;
  memcpy(rw->mem.base + rw->mem.pos, buf, count * size);
  rw->mem.pos += (ssize_t)(count * size);
  return count;
}

static int mem_close(SDL_RWops *rw) { free(rw); return 0; }

SDL_RWops* SDL_RWFromFile(const char *filename, const char *mode) {
  FILE *fp = fopen(filename, mode);
  if (fp == NULL) return NULL;
  SDL_RWops *rw = calloc(1, sizeof(*rw));
  if (rw == NULL) { fclose(fp); return NULL; }
  rw->type = RW_TYPE_FILE; rw->fp = fp;
  rw->size = file_size; rw->seek = file_seek; rw->read = file_read;
  rw->write = file_write; rw->close = file_close;
  return rw;
}

SDL_RWops* SDL_RWFromMem(void *mem, int size) {
  if (mem == NULL || size < 0) return NULL;
  SDL_RWops *rw = calloc(1, sizeof(*rw));
  if (rw == NULL) return NULL;
  rw->type = RW_TYPE_MEM;
  rw->mem.base = mem; rw->mem.size = size; rw->mem.pos = 0;
  rw->size = mem_size; rw->seek = mem_seek; rw->read = mem_read;
  rw->write = mem_write; rw->close = mem_close;
  return rw;
}
