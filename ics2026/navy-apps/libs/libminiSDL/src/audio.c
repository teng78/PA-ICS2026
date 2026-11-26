#include <NDL.h>
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SDL_AudioSpec current;
static uint8_t *callback_buf;
static int audio_opened;
static int audio_paused = 1;
static int audio_locked;
static int callback_running;

static uint16_t read_le16(const uint8_t *p) {
  return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t read_le32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
      ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int SDL_OpenAudio(SDL_AudioSpec *desired, SDL_AudioSpec *obtained) {
  if (desired == NULL || desired->freq <= 0 || desired->channels == 0 ||
      desired->samples == 0 || desired->callback == NULL ||
      (desired->format != AUDIO_U8 && desired->format != AUDIO_S16)) return -1;
  if (audio_opened) SDL_CloseAudio();

  current = *desired;
  current.size = (uint32_t)current.samples * current.channels *
      (current.format == AUDIO_S16 ? 2u : 1u);
  callback_buf = malloc(current.size);
  if (callback_buf == NULL) return -1;
  NDL_OpenAudio(current.freq, current.channels, current.samples);
  audio_opened = 1;
  audio_paused = 1;
  audio_locked = callback_running = 0;
  if (obtained != NULL) *obtained = current;
  return 0;
}

void SDL_CloseAudio() {
  audio_paused = 1;
  audio_opened = 0;
  NDL_CloseAudio();
  free(callback_buf);
  callback_buf = NULL;
  memset(&current, 0, sizeof(current));
}

void SDL_PauseAudio(int pause_on) {
  audio_paused = pause_on != 0;
}

void SDL_MixAudio(uint8_t *dst, uint8_t *src, uint32_t len, int volume) {
  if (dst == NULL || src == NULL || volume <= 0) return;
  if (volume > SDL_MIX_MAXVOLUME) volume = SDL_MIX_MAXVOLUME;
  if (current.format == AUDIO_U8) {
    for (uint32_t i = 0; i < len; i++) {
      int sample = (int)dst[i] + ((int)src[i] - 128) * volume / SDL_MIX_MAXVOLUME;
      if (sample < 0) sample = 0;
      if (sample > 255) sample = 255;
      dst[i] = (uint8_t)sample;
    }
  }
  else {
    len &= ~1u;
    int16_t *d = (int16_t *)dst;
    int16_t *s = (int16_t *)src;
    for (uint32_t i = 0; i < len / 2; i++) {
      int sample = (int)d[i] + (int)s[i] * volume / SDL_MIX_MAXVOLUME;
      if (sample < -32768) sample = -32768;
      if (sample > 32767) sample = 32767;
      d[i] = (int16_t)sample;
    }
  }
}

SDL_AudioSpec *SDL_LoadWAV(const char *file, SDL_AudioSpec *spec, uint8_t **audio_buf, uint32_t *audio_len) {
  if (file == NULL || spec == NULL || audio_buf == NULL || audio_len == NULL) return NULL;
  *audio_buf = NULL;
  *audio_len = 0;
  FILE *fp = fopen(file, "rb");
  if (fp == NULL) return NULL;
  if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
  long file_size = ftell(fp);
  if (file_size < 44 || fseek(fp, 0, SEEK_SET) != 0) { fclose(fp); return NULL; }
  uint8_t *wav = malloc((size_t)file_size);
  if (wav == NULL) { fclose(fp); return NULL; }
  if (fread(wav, 1, (size_t)file_size, fp) != (size_t)file_size) {
    free(wav); fclose(fp); return NULL;
  }
  fclose(fp);

  if (memcmp(wav, "RIFF", 4) != 0 || memcmp(wav + 8, "WAVE", 4) != 0) {
    free(wav); return NULL;
  }
  const uint8_t *fmt = NULL, *data = NULL;
  uint32_t fmt_size = 0, data_size = 0;
  size_t pos = 12;
  while (pos + 8 <= (size_t)file_size) {
    uint32_t chunk_size = read_le32(wav + pos + 4);
    size_t content = pos + 8;
    if (chunk_size > (size_t)file_size - content) break;
    if (memcmp(wav + pos, "fmt ", 4) == 0) {
      fmt = wav + content;
      fmt_size = chunk_size;
    }
    else if (memcmp(wav + pos, "data", 4) == 0) {
      data = wav + content;
      data_size = chunk_size;
    }
    pos = content + chunk_size + (chunk_size & 1u);
  }
  if (fmt == NULL || fmt_size < 16 || data == NULL ||
      read_le16(fmt) != 1 || (read_le16(fmt + 14) != 8 && read_le16(fmt + 14) != 16)) {
    free(wav); return NULL;
  }
  uint8_t *pcm = malloc(data_size == 0 ? 1 : data_size);
  if (pcm == NULL) { free(wav); return NULL; }
  memcpy(pcm, data, data_size);
  memset(spec, 0, sizeof(*spec));
  spec->channels = (uint8_t)read_le16(fmt + 2);
  spec->freq = (int)read_le32(fmt + 4);
  spec->format = read_le16(fmt + 14) == 16 ? AUDIO_S16 : AUDIO_U8;
  spec->size = data_size;
  *audio_buf = pcm;
  *audio_len = data_size;
  free(wav);
  return spec;
}

void SDL_FreeWAV(uint8_t *audio_buf) {
  free(audio_buf);
}

void SDL_LockAudio() {
  audio_locked++;
}

void SDL_UnlockAudio() {
  if (audio_locked > 0) audio_locked--;
}

void CallbackHelper(void) {
  if (!audio_opened || audio_paused || audio_locked || callback_running ||
      callback_buf == NULL || NDL_QueryAudio() < (int)current.size) return;
  callback_running = 1;
  memset(callback_buf, current.format == AUDIO_U8 ? 128 : 0, current.size);
  current.callback(current.userdata, callback_buf, (int)current.size);
  NDL_PlayAudio(callback_buf, (int)current.size);
  callback_running = 0;
}
