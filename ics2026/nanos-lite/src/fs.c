#include <fs.h>

typedef size_t (*ReadFn) (void *buf, size_t offset, size_t len);
typedef size_t (*WriteFn) (const void *buf, size_t offset, size_t len);

typedef struct {
  const char *name;
  size_t size;
  size_t disk_offset;
  size_t open_offset;
  ReadFn read;
  WriteFn write;
} Finfo;

enum {
  FD_STDIN, FD_STDOUT, FD_STDERR, FD_FB, FD_EVENTS, FD_DISPINFO,
  FD_SB, FD_SBCTL
};

size_t ramdisk_read(void *buf, size_t offset, size_t len);
size_t ramdisk_write(const void *buf, size_t offset, size_t len);
size_t serial_write(const void *buf, size_t offset, size_t len);
size_t events_read(void *buf, size_t offset, size_t len);
size_t dispinfo_read(void *buf, size_t offset, size_t len);
size_t fb_write(const void *buf, size_t offset, size_t len);
size_t sb_write(const void *buf, size_t offset, size_t len);
size_t sbctl_read(void *buf, size_t offset, size_t len);
size_t sbctl_write(const void *buf, size_t offset, size_t len);

size_t invalid_read(void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

size_t invalid_write(const void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
  [FD_STDIN]   = {"stdin",          0, 0, 0, invalid_read, invalid_write},
  [FD_STDOUT]  = {"stdout",         0, 0, 0, invalid_read, serial_write},
  [FD_STDERR]  = {"stderr",         0, 0, 0, invalid_read, serial_write},
  [FD_FB]      = {"/dev/fb",        0, 0, 0, invalid_read, fb_write},
  [FD_EVENTS]  = {"/dev/events",    0, 0, 0, events_read, invalid_write},
  [FD_DISPINFO]= {"/proc/dispinfo", 0, 0, 0, dispinfo_read, invalid_write},
  [FD_SB]      = {"/dev/sb",        0, 0, 0, invalid_read, sb_write},
  [FD_SBCTL]   = {"/dev/sbctl",     0, 0, 0, sbctl_read, sbctl_write},
#include "files.h"
};

void init_fs() {
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  assert(cfg.present && cfg.width > 0 && cfg.height > 0);
  file_table[FD_FB].size = (size_t)cfg.width * cfg.height * sizeof(uint32_t);
}

#define NR_FILES (sizeof(file_table) / sizeof(file_table[0]))

static bool valid_fd(int fd) {
  return fd >= 0 && (size_t)fd < NR_FILES;
}

int fs_open(const char *pathname, int flags, int mode) {
  (void)flags;
  (void)mode;
  if (pathname == NULL) return -2;
  for (size_t i = 0; i < NR_FILES; i++) {
    if (strcmp(pathname, file_table[i].name) == 0) {
      file_table[i].open_offset = 0;
      return (int)i;
    }
  }
  return -2; // ENOENT
}

size_t fs_read(int fd, void *buf, size_t len) {
  if (!valid_fd(fd) || (buf == NULL && len != 0)) return (size_t)-1;
  Finfo *f = &file_table[fd];
  size_t ret;
  if (f->read != NULL) {
    ret = f->read(buf, f->open_offset, len);
  }
  else {
    if (f->open_offset >= f->size) return 0;
    if (len > f->size - f->open_offset) len = f->size - f->open_offset;
    ret = ramdisk_read(buf, f->disk_offset + f->open_offset, len);
  }
  if (ret != (size_t)-1 && ret <= SIZE_MAX - f->open_offset) {
    f->open_offset += ret;
  }
  return ret;
}

size_t fs_write(int fd, const void *buf, size_t len) {
  if (!valid_fd(fd) || (buf == NULL && len != 0)) return (size_t)-1;
  Finfo *f = &file_table[fd];
  size_t ret;
  if (f->write != NULL) {
    if (fd == FD_FB) {
      if (f->open_offset >= f->size) return 0;
      if (len > f->size - f->open_offset) len = f->size - f->open_offset;
    }
    ret = f->write(buf, f->open_offset, len);
  }
  else {
    if (f->open_offset >= f->size) return 0;
    if (len > f->size - f->open_offset) len = f->size - f->open_offset;
    ret = ramdisk_write(buf, f->disk_offset + f->open_offset, len);
  }
  if (ret != (size_t)-1 && ret <= SIZE_MAX - f->open_offset) {
    f->open_offset += ret;
  }
  return ret;
}

size_t fs_lseek(int fd, size_t offset, int whence) {
  if (!valid_fd(fd)) return (size_t)-1;
  Finfo *f = &file_table[fd];
  if (f->size == 0) return (size_t)-1;

  intptr_t delta = (intptr_t)offset;
  size_t base;
  switch (whence) {
    case SEEK_SET: base = 0; break;
    case SEEK_CUR: base = f->open_offset; break;
    case SEEK_END: base = f->size; break;
    default: return (size_t)-1;
  }

  size_t target;
  if (delta < 0) {
    size_t magnitude = (size_t)(-(delta + 1)) + 1;
    if (magnitude > base) return (size_t)-1;
    target = base - magnitude;
  }
  else {
    size_t addition = (size_t)delta;
    if (addition > f->size - base) return (size_t)-1;
    target = base + addition;
  }
  f->open_offset = target;
  return target;
}

int fs_close(int fd) {
  return valid_fd(fd) ? 0 : -1;
}

size_t fs_filesz(int fd) {
  return valid_fd(fd) ? file_table[fd].size : (size_t)-1;
}

const char *fs_get_filename(int fd) {
  return valid_fd(fd) ? file_table[fd].name : NULL;
}
