#include <am.h>
#include <NDL.h>
#include <assert.h>
#include <string.h>
#include <sys/time.h>

#define NAME(key) [AM_KEY_##key] = #key,
static const char *key_names[] = { [AM_KEY_NONE] = "NONE", AM_KEYS(NAME) };
static int screen_w, screen_h;

bool ioe_init() {
  NDL_Init(0);
  screen_w = screen_h = 0;
  NDL_OpenCanvas(&screen_w, &screen_h);
  return true;
}

void ioe_read(int reg, void *buf) {
  assert(buf != NULL);
  switch (reg) {
    case AM_UART_CONFIG:
      *(AM_UART_CONFIG_T *)buf = (AM_UART_CONFIG_T){ .present = true };
      break;
    case AM_TIMER_CONFIG:
      *(AM_TIMER_CONFIG_T *)buf = (AM_TIMER_CONFIG_T){ .present = true, .has_rtc = false };
      break;
    case AM_TIMER_UPTIME: {
      struct timeval tv;
      gettimeofday(&tv, NULL);
      *(AM_TIMER_UPTIME_T *)buf = (AM_TIMER_UPTIME_T){
        .us = (uint64_t)tv.tv_sec * 1000000u + (uint64_t)tv.tv_usec
      };
      break;
    }
    case AM_TIMER_RTC:
      *(AM_TIMER_RTC_T *)buf = (AM_TIMER_RTC_T){ .year = 1900 };
      break;
    case AM_INPUT_CONFIG:
      *(AM_INPUT_CONFIG_T *)buf = (AM_INPUT_CONFIG_T){ .present = true };
      break;
    case AM_INPUT_KEYBRD: {
      AM_INPUT_KEYBRD_T *kbd = buf;
      *kbd = (AM_INPUT_KEYBRD_T){ .keydown = false, .keycode = AM_KEY_NONE };
      char event[64];
      if (!NDL_PollEvent(event, sizeof(event))) break;
      kbd->keydown = event[1] == 'd';
      char *name = event + 3;
      name[strcspn(name, "\r\n")] = '\0';
      for (size_t i = 1; i < sizeof(key_names) / sizeof(key_names[0]); i++) {
        if (strcmp(name, key_names[i]) == 0) { kbd->keycode = (int)i; break; }
      }
      break;
    }
    case AM_GPU_CONFIG:
      *(AM_GPU_CONFIG_T *)buf = (AM_GPU_CONFIG_T){
        .present = true, .has_accel = false, .width = screen_w,
        .height = screen_h, .vmemsz = screen_w * screen_h * 4
      };
      break;
    case AM_GPU_STATUS:
      *(AM_GPU_STATUS_T *)buf = (AM_GPU_STATUS_T){ .ready = true };
      break;
    default:
      assert(0 && "unsupported Navy AM read register");
  }
}

void ioe_write(int reg, void *buf) {
  assert(buf != NULL);
  switch (reg) {
    case AM_UART_TX:
      putch(((AM_UART_TX_T *)buf)->data);
      break;
    case AM_GPU_FBDRAW: {
      AM_GPU_FBDRAW_T *draw = buf;
      if (draw->pixels != NULL && draw->w > 0 && draw->h > 0)
        NDL_DrawRect(draw->pixels, draw->x, draw->y, draw->w, draw->h);
      break;
    }
    default:
      assert(0 && "unsupported Navy AM write register");
  }
}
