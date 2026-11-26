#include <proc.h>

#if defined(MULTIPROGRAM) && !defined(TIME_SHARING)
# define MULTIPROGRAM_YIELD() yield()
#else
# define MULTIPROGRAM_YIELD()
#endif

#define NAME(key) \
  [AM_KEY_##key] = #key,

static const char *keyname[256] __attribute__((used)) = {
  [AM_KEY_NONE] = "NONE",
  AM_KEYS(NAME)
};

size_t serial_write(const void *buf, size_t offset, size_t len) {
  MULTIPROGRAM_YIELD();
  (void)offset;
  const char *s = buf;
  for (size_t i = 0; i < len; i++) putch(s[i]);
  return len;
}

size_t events_read(void *buf, size_t offset, size_t len) {
  MULTIPROGRAM_YIELD();
  (void)offset;
  if (len == 0) return 0;
  int activated = take_fg_event();
  AM_INPUT_KEYBRD_T event;
  if (activated != AM_KEY_NONE) {
    // Clear margins left by a differently sized canvas before the new app redraws.
    AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
    uint32_t black[cfg.width];
    memset(black, 0, sizeof(black));
    for (int y = 0; y < cfg.height; y++)
      io_write(AM_GPU_FBDRAW, 0, y, black, cfg.width, 1, y + 1 == cfg.height);
    event = (AM_INPUT_KEYBRD_T){.keydown = true, .keycode = activated};
  } else {
    event = io_read(AM_INPUT_KEYBRD);
    if (event.keycode == AM_KEY_NONE) return 0;
#if SYSTEM_DEMO
    if (event.keycode >= AM_KEY_F1 && event.keycode <= AM_KEY_F3) {
      if (event.keydown) switch_fg_pcb(event.keycode - AM_KEY_F1);
      return 0; // Deliver activation to the selected process on its next read.
    }
#endif
  }
  assert(event.keycode >= 0 && event.keycode < (int)(sizeof(keyname) / sizeof(keyname[0])));

  char line[64];
  size_t n = 0;
  line[n++] = 'k';
  line[n++] = event.keydown ? 'd' : 'u';
  line[n++] = ' ';
  const char *name = keyname[event.keycode];
  while (*name != '\0' && n + 1 < sizeof(line)) line[n++] = *name++;
  line[n++] = '\n';
  if (n > len) return 0;
  memcpy(buf, line, n);
  return n;
}

size_t dispinfo_read(void *buf, size_t offset, size_t len) {
  (void)offset;
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  char info[64];
  int n = sprintf(info, "WIDTH : %d\nHEIGHT : %d\n", cfg.width, cfg.height);
  size_t count = (size_t)n;
  if (count > len) count = len;
  memcpy(buf, info, count);
  return count;
}

size_t fb_write(const void *buf, size_t offset, size_t len) {
  MULTIPROGRAM_YIELD();
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  const size_t fb_size = (size_t)cfg.width * cfg.height * sizeof(uint32_t);
  if (offset >= fb_size || len < sizeof(uint32_t) ||
      offset % sizeof(uint32_t) != 0 || len % sizeof(uint32_t) != 0) return 0;
  if (len > fb_size - offset) len = fb_size - offset;

  size_t first_pixel = offset / sizeof(uint32_t);
  size_t pixel_count = len / sizeof(uint32_t);
  const uint32_t *pixels = buf;
  size_t done = 0;
  while (done < pixel_count) {
    size_t pixel = first_pixel + done;
    int x = (int)(pixel % (size_t)cfg.width);
    int y = (int)(pixel / (size_t)cfg.width);
    size_t row_count = (size_t)cfg.width - (size_t)x;
    if (row_count > pixel_count - done) row_count = pixel_count - done;
    bool sync = done + row_count == pixel_count;
    io_write(AM_GPU_FBDRAW, x, y, (void *)(pixels + done),
        (int)row_count, 1, sync);
    done += row_count;
  }
  return done * sizeof(uint32_t);
}

size_t sb_write(const void *buf, size_t offset, size_t len) {
  (void)offset;
  if (buf == NULL || len == 0) return 0;
  io_write(AM_AUDIO_PLAY, (Area) {
    .start = (void *)buf,
    .end = (void *)((uintptr_t)buf + len),
  });
  return len;
}

size_t sbctl_read(void *buf, size_t offset, size_t len) {
  (void)offset;
  if (buf == NULL || len == 0) return 0;
  AM_AUDIO_CONFIG_T cfg = io_read(AM_AUDIO_CONFIG);
  AM_AUDIO_STATUS_T status = io_read(AM_AUDIO_STATUS);
  int free = cfg.bufsize - status.count;
  if (free < 0) free = 0;

  char value[32];
  int n = sprintf(value, "%d", free);
  size_t count = (size_t)n;
  if (count > len) count = len;
  memcpy(buf, value, count);
  return count;
}

size_t sbctl_write(const void *buf, size_t offset, size_t len) {
  (void)offset;
  if (buf == NULL || len < 3 * sizeof(int)) return 0;
  const int *args = buf;
  if (args[0] <= 0 || args[1] <= 0 || args[2] <= 0) return 0;
  io_write(AM_AUDIO_CTRL, args[0], args[1], args[2]);
  return 3 * sizeof(int);
}

int device_gettimeofday(uint64_t *us) {
  if (us == NULL) return -1;
  *us = io_read(AM_TIMER_UPTIME).us;
  return 0;
}

void init_device() {
  Log("Initializing devices...");
  ioe_init();
}
