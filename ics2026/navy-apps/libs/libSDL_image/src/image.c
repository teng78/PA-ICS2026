#define SDL_malloc  malloc
#define SDL_free    free
#define SDL_realloc realloc

#define SDL_STBIMAGE_IMPLEMENTATION
#include "SDL_stbimage.h"

SDL_Surface* IMG_Load_RW(SDL_RWops *src, int freesrc) {
  if (src == NULL) return NULL;
  int64_t size = SDL_RWsize(src);
  if (size <= 0 || size > INT32_MAX || SDL_RWseek(src, 0, RW_SEEK_SET) < 0) {
    if (freesrc) SDL_RWclose(src);
    return NULL;
  }
  unsigned char *data = malloc((size_t)size);
  if (data == NULL) { if (freesrc) SDL_RWclose(src); return NULL; }
  SDL_Surface *surface = NULL;
  if (SDL_RWread(src, data, 1, (size_t)size) == (size_t)size) {
    surface = STBIMG_LoadFromMemory(data, (int)size);
  }
  free(data);
  if (freesrc) SDL_RWclose(src);
  return surface;
}

SDL_Surface* IMG_Load(const char *filename) {
  SDL_RWops *src = SDL_RWFromFile(filename, "rb");
  return src == NULL ? NULL : IMG_Load_RW(src, 1);
}

int IMG_isPNG(SDL_RWops *src) {
  if (src == NULL) return 0;
  int64_t pos = SDL_RWtell(src);
  unsigned char magic[8];
  int result = SDL_RWread(src, magic, 1, sizeof(magic)) == sizeof(magic) &&
      memcmp(magic, "\x89PNG\r\n\x1a\n", sizeof(magic)) == 0;
  if (pos >= 0) SDL_RWseek(src, pos, RW_SEEK_SET);
  return result;
}

SDL_Surface* IMG_LoadJPG_RW(SDL_RWops *src) {
  return IMG_Load_RW(src, 0);
}

char *IMG_GetError() {
  return "Navy does not support IMG_GetError()";
}
