#include <stdint.h>
#include <NDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>
#include <assert.h>
#include <fcntl.h>

static int evtdev = -1;
static int fbdev = -1;
static int sbdev = -1, sbctldev = -1;
static int screen_w = 0, screen_h = 0;
static int canvas_w = 0, canvas_h = 0;
static int canvas_x = 0, canvas_y = 0;

uint32_t NDL_GetTicks() {
  struct timeval now;
  if (gettimeofday(&now, NULL) != 0) return 0;
  uint64_t ms = (uint64_t)now.tv_sec * 1000u + (uint64_t)now.tv_usec / 1000u;
  return (uint32_t)ms;
}

int NDL_PollEvent(char *buf, int len) {
  if (buf == NULL || len <= 0) return 0;
  if (evtdev < 0) evtdev = open("/dev/events", O_RDONLY);
  if (evtdev < 0) return 0;
  int nread = read(evtdev, buf, (size_t)len - 1);
  if (nread <= 0) return 0;
  buf[nread] = '\0';
  return 1;
}

void NDL_OpenCanvas(int *w, int *h) {
  if (getenv("NWM_APP")) {
    int fbctl = 4;
    fbdev = 5;
    screen_w = *w; screen_h = *h;
    char buf[64];
    int len = sprintf(buf, "%d %d", screen_w, screen_h);
    // let NWM resize the window and create the frame buffer
    write(fbctl, buf, len);
    while (1) {
      // 3 = evtdev
      int nread = read(3, buf, sizeof(buf) - 1);
      if (nread <= 0) continue;
      buf[nread] = '\0';
      if (strcmp(buf, "mmap ok") == 0) break;
    }
    close(fbctl);
    canvas_w = screen_w;
    canvas_h = screen_h;
    canvas_x = canvas_y = 0;
    return;
  }

  int dispdev = open("/proc/dispinfo", O_RDONLY);
  assert(dispdev >= 0);
  char buf[64];
  int nread = read(dispdev, buf, sizeof(buf) - 1);
  assert(nread > 0);
  buf[nread] = '\0';
  close(dispdev);
  assert(sscanf(buf, "WIDTH : %d\nHEIGHT : %d", &screen_w, &screen_h) == 2);

  if (*w == 0 && *h == 0) {
    *w = screen_w;
    *h = screen_h;
  }
  else {
    if (*w == 0) *w = screen_w;
    if (*h == 0) *h = screen_h;
  }
  assert(*w > 0 && *h > 0 && *w <= screen_w && *h <= screen_h);
  canvas_w = *w;
  canvas_h = *h;
  canvas_x = (screen_w - canvas_w) / 2;
  canvas_y = (screen_h - canvas_h) / 2;
  fbdev = open("/dev/fb", O_WRONLY);
  assert(fbdev >= 0);
}

void NDL_DrawRect(uint32_t *pixels, int x, int y, int w, int h) {
  if (pixels == NULL || w <= 0 || h <= 0 || canvas_w <= 0 || canvas_h <= 0) return;
  const int src_stride = w;
  int src_x = 0, src_y = 0;
  if (x < 0) { src_x = -x; w += x; x = 0; }
  if (y < 0) { src_y = -y; h += y; y = 0; }
  if (x >= canvas_w || y >= canvas_h || w <= 0 || h <= 0) return;
  if (w > canvas_w - x) w = canvas_w - x;
  if (h > canvas_h - y) h = canvas_h - y;

  for (int row = 0; row < h; row++) {
    off_t offset = (off_t)(((canvas_y + y + row) * screen_w +
        canvas_x + x) * (int)sizeof(uint32_t));
    if (lseek(fbdev, offset, SEEK_SET) != offset) return;
    const uint8_t *line = (const uint8_t *)(pixels +
        (src_y + row) * src_stride + src_x);
    size_t remaining = (size_t)w * sizeof(uint32_t);
    while (remaining > 0) {
      int nwrite = write(fbdev, line, remaining);
      if (nwrite <= 0) return;
      line += nwrite;
      remaining -= (size_t)nwrite;
    }
  }
}

void NDL_OpenAudio(int freq, int channels, int samples) {
  if (freq <= 0 || channels <= 0 || samples <= 0) return;
  if (sbdev >= 0 || sbctldev >= 0) NDL_CloseAudio();
  sbdev = open("/dev/sb", O_WRONLY);
  sbctldev = open("/dev/sbctl", O_RDWR);
  if (sbdev < 0 || sbctldev < 0) {
    NDL_CloseAudio();
    return;
  }
  int args[3] = {freq, channels, samples};
  if (write(sbctldev, args, sizeof(args)) != (int)sizeof(args)) {
    NDL_CloseAudio();
  }
}

void NDL_CloseAudio() {
  if (sbdev >= 0) close(sbdev);
  if (sbctldev >= 0) close(sbctldev);
  sbdev = sbctldev = -1;
}

int NDL_PlayAudio(void *buf, int len) {
  if (sbdev < 0 || buf == NULL || len <= 0) return 0;
  return write(sbdev, buf, (size_t)len);
}

int NDL_QueryAudio() {
  if (sbctldev < 0) return 0;
  char value[32];
  int nread = read(sbctldev, value, sizeof(value) - 1);
  if (nread <= 0) return 0;
  value[nread] = '\0';
  int free = atoi(value);
  return free > 0 ? free : 0;
}

int NDL_Init(uint32_t flags) {
  (void)flags;
  if (getenv("NWM_APP")) {
    evtdev = 3;
  }
  else {
    evtdev = open("/dev/events", O_RDONLY);
  }
  return 0;
}

void NDL_Quit() {
  NDL_CloseAudio();
  if (!getenv("NWM_APP")) {
    if (evtdev >= 0) close(evtdev);
    if (fbdev >= 0) close(fbdev);
  }
  evtdev = fbdev = -1;
}
