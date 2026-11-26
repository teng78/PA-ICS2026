#include <NDL.h>
#include <sdl-timer.h>
#include <stdio.h>

void CallbackHelper(void) __attribute__((weak));

SDL_TimerID SDL_AddTimer(uint32_t interval, SDL_NewTimerCallback callback, void *param) {
  (void)interval; (void)callback; (void)param;
  return NULL;
}

int SDL_RemoveTimer(SDL_TimerID id) {
  (void)id;
  return 1;
}

uint32_t SDL_GetTicks() {
  if (CallbackHelper != NULL) CallbackHelper();
  return NDL_GetTicks();
}

void SDL_Delay(uint32_t ms) {
  uint32_t deadline = SDL_GetTicks() + ms;
  while ((int32_t)(SDL_GetTicks() - deadline) < 0) {
    if (CallbackHelper != NULL) CallbackHelper();
  }
}
