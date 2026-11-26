/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <common.h>
#include <device/map.h>
#include <SDL2/SDL.h>

enum {
  reg_freq,
  reg_channels,
  reg_samples,
  reg_sbuf_size,
  reg_init,
  reg_count,
  nr_reg
};

static uint8_t *sbuf = NULL;
static uint32_t *audio_base = NULL;
static uint32_t read_pos = 0;
static uint32_t buffered_bytes = 0;
static bool audio_opened = false;

static void audio_callback(void *userdata, uint8_t *stream, int len) {
  (void)userdata;
  memset(stream, 0, len);
  if (len <= 0 || buffered_bytes == 0) {
    return;
  }

  uint32_t nread = (uint32_t)len < buffered_bytes ? (uint32_t)len : buffered_bytes;
  uint32_t first = nread < CONFIG_SB_SIZE - read_pos ? nread : CONFIG_SB_SIZE - read_pos;
  memcpy(stream, sbuf + read_pos, first);
  memcpy(stream + first, sbuf, nread - first);

  read_pos = (read_pos + nread) % CONFIG_SB_SIZE;
  buffered_bytes -= nread;
}

static void lock_audio() {
  if (audio_opened) {
    SDL_LockAudio();
  }
}

static void unlock_audio() {
  if (audio_opened) {
    SDL_UnlockAudio();
  }
}

static void init_audio_device() {
  Assert(audio_base[reg_freq] > 0, "invalid audio frequency %u", audio_base[reg_freq]);
  Assert(audio_base[reg_channels] == 1 || audio_base[reg_channels] == 2,
      "invalid audio channel count %u", audio_base[reg_channels]);
  Assert(audio_base[reg_samples] > 0 && audio_base[reg_samples] <= UINT16_MAX,
      "invalid audio sample frame count %u", audio_base[reg_samples]);

  if (audio_opened) {
    SDL_PauseAudio(1);
    SDL_CloseAudio();
    audio_opened = false;
  }

  if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
    panic("SDL audio initialization failed: %s", SDL_GetError());
  }

  read_pos = 0;
  buffered_bytes = 0;
  memset(sbuf, 0, CONFIG_SB_SIZE);

  SDL_AudioSpec spec = {};
  spec.freq = audio_base[reg_freq];
  spec.format = AUDIO_S16SYS;
  spec.channels = audio_base[reg_channels];
  spec.samples = audio_base[reg_samples];
  spec.callback = audio_callback;
  spec.userdata = NULL;

  if (SDL_OpenAudio(&spec, NULL) != 0) {
    panic("SDL audio device open failed: %s", SDL_GetError());
  }

  audio_opened = true;
  Log("Audio device initialized: driver=%s freq=%u channels=%u samples=%u buffer=%u",
      SDL_GetCurrentAudioDriver(), audio_base[reg_freq], audio_base[reg_channels],
      audio_base[reg_samples], CONFIG_SB_SIZE);
  SDL_PauseAudio(0);
}

static void audio_io_handler(uint32_t offset, int len, bool is_write) {
  assert(offset % sizeof(uint32_t) == 0 && len == sizeof(uint32_t));
  uint32_t reg = offset / sizeof(uint32_t);
  assert(reg < nr_reg);

  if (reg == reg_init && is_write && audio_base[reg_init] != 0) {
    init_audio_device();
    audio_base[reg_init] = 0;
    return;
  }

  if (reg == reg_count) {
    lock_audio();
    if (is_write) {
      uint32_t added = audio_base[reg_count];
      Assert(added <= CONFIG_SB_SIZE - buffered_bytes,
          "audio stream buffer overflow: count=%u, added=%u, capacity=%u",
          buffered_bytes, added, CONFIG_SB_SIZE);
      buffered_bytes += added;
    }
    audio_base[reg_count] = buffered_bytes;
    unlock_audio();
  }
}

void init_audio() {
  uint32_t space_size = sizeof(uint32_t) * nr_reg;
  audio_base = (uint32_t *)new_space(space_size);
#ifdef CONFIG_HAS_PORT_IO
  add_pio_map ("audio", CONFIG_AUDIO_CTL_PORT, audio_base, space_size, audio_io_handler);
#else
  add_mmio_map("audio", CONFIG_AUDIO_CTL_MMIO, audio_base, space_size, audio_io_handler);
#endif

  sbuf = (uint8_t *)new_space(CONFIG_SB_SIZE);
  add_mmio_map("audio-sbuf", CONFIG_SB_ADDR, sbuf, CONFIG_SB_SIZE, NULL);

  audio_base[reg_sbuf_size] = CONFIG_SB_SIZE;
  audio_base[reg_count] = 0;
}
