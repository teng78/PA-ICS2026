#include <NDL.h>
#include <SDL.h>
#include <string.h>

void CallbackHelper(void) __attribute__((weak));
void __SDL_RefreshVideo(void);

#define keyname(k) #k,

static const char *keyname[] = {
  "NONE",
  _KEYS(keyname)
};

#define EVENT_QUEUE_SIZE 64
static SDL_Event event_queue[EVENT_QUEUE_SIZE];
static int event_count = 0;
static uint8_t key_state[sizeof(keyname) / sizeof(keyname[0])];

static int decode_event(const char *buf, SDL_Event *event) {
  if (buf == NULL || event == NULL || buf[0] != 'k' ||
      (buf[1] != 'd' && buf[1] != 'u') || buf[2] != ' ') return 0;
  const char *name = buf + 3;
  size_t name_len = strcspn(name, "\r\n");
  for (size_t i = 1; i < sizeof(keyname) / sizeof(keyname[0]); i++) {
    if (strlen(keyname[i]) == name_len && strncmp(name, keyname[i], name_len) == 0) {
      event->type = buf[1] == 'd' ? SDL_KEYDOWN : SDL_KEYUP;
      event->key.keysym.sym = (uint8_t)i;
      key_state[i] = event->type == SDL_KEYDOWN;
      if (event->type == SDL_KEYDOWN && i >= SDLK_F1 && i <= SDLK_F3)
        __SDL_RefreshVideo();
      return 1;
    }
  }
  return 0;
}

static int queue_take(SDL_Event *event, uint32_t mask, int remove) {
  for (int i = 0; i < event_count; i++) {
    if ((mask & SDL_EVENTMASK(event_queue[i].type)) == 0) continue;
    if (event != NULL) *event = event_queue[i];
    if (remove) {
      memmove(&event_queue[i], &event_queue[i + 1],
          (size_t)(event_count - i - 1) * sizeof(event_queue[0]));
      event_count--;
    }
    return 1;
  }
  return 0;
}

int SDL_PushEvent(SDL_Event *ev) {
  if (ev == NULL || event_count >= EVENT_QUEUE_SIZE) return -1;
  event_queue[event_count++] = *ev;
  return 0;
}

int SDL_PollEvent(SDL_Event *ev) {
  if (CallbackHelper != NULL) CallbackHelper();
  if (ev == NULL) return 0;
  if (queue_take(ev, UINT32_MAX, 1)) return 1;
  char buf[64];
  return NDL_PollEvent(buf, sizeof(buf)) ? decode_event(buf, ev) : 0;
}

int SDL_WaitEvent(SDL_Event *event) {
  if (event == NULL) return 0;
  while (!SDL_PollEvent(event)) SDL_Delay(1);
  return 1;
}

int SDL_PeepEvents(SDL_Event *ev, int numevents, int action, uint32_t mask) {
  if (ev == NULL || numevents <= 0) return 0;
  if (action == SDL_ADDEVENT) {
    int added = 0;
    while (added < numevents && SDL_PushEvent(&ev[added]) == 0) added++;
    return added;
  }
  if (action != SDL_PEEKEVENT && action != SDL_GETEVENT) return -1;
  int found = 0;
  while (found < numevents &&
      queue_take(&ev[found], mask, action == SDL_GETEVENT)) found++;
  return found;
}

uint8_t* SDL_GetKeyState(int *numkeys) {
  if (numkeys != NULL) *numkeys = (int)(sizeof(key_state) / sizeof(key_state[0]));
  return key_state;
}
