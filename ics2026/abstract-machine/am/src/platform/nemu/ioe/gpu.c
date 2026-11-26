#include <am.h>
#include <klib.h>
#include <nemu.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)

void __am_gpu_init() {
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  uint32_t config = inl(VGACTL_ADDR);
  int width = config >> 16;
  int height = config & 0xffff;

  *cfg = (AM_GPU_CONFIG_T) {
    .present = true, .has_accel = false,
    .width = width, .height = height,
    .vmemsz = width * height * sizeof(uint32_t)
  };
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  uint32_t config = inl(VGACTL_ADDR);
  int screen_w = config >> 16;
  int screen_h = config & 0xffff;

  if (ctl->pixels != NULL && ctl->w > 0 && ctl->h > 0) {
    int64_t left = ctl->x;
    int64_t top = ctl->y;
    int64_t right = left + ctl->w;
    int64_t bottom = top + ctl->h;

    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > screen_w) right = screen_w;
    if (bottom > screen_h) bottom = screen_h;

    if (left < right && top < bottom) {
      uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
      uint32_t *pixels = ctl->pixels;
      size_t row_size = (right - left) * sizeof(uint32_t);

      for (int64_t y = top; y < bottom; y++) {
        size_t src_offset = (y - ctl->y) * ctl->w + (left - ctl->x);
        size_t dst_offset = y * screen_w + left;
        memcpy(fb + dst_offset, pixels + src_offset, row_size);
      }
    }
  }

  if (ctl->sync) {
    outl(SYNC_ADDR, 1);
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}
