#include <NDL.h>
#include <sdl-video.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>

static SDL_Surface *video_surface;

// Repaint the existing canvas when this process becomes the foreground app.
void __SDL_RefreshVideo(void) {
  if (video_surface != NULL) SDL_UpdateRect(video_surface, 0, 0, 0, 0);
}

void SDL_BlitSurface(SDL_Surface *src, SDL_Rect *srcrect, SDL_Surface *dst, SDL_Rect *dstrect) {
  assert(dst && src);
  int sx = srcrect == NULL ? 0 : srcrect->x;
  int sy = srcrect == NULL ? 0 : srcrect->y;
  int w = srcrect == NULL ? src->w : srcrect->w;
  int h = srcrect == NULL ? src->h : srcrect->h;
  int dx = dstrect == NULL ? 0 : dstrect->x;
  int dy = dstrect == NULL ? 0 : dstrect->y;

#define CLIP_LOW(value, other, length) \
  do { if ((value) < 0) { int delta = -(value); (value) = 0; \
    (other) += delta; (length) -= delta; } } while (0)
  CLIP_LOW(sx, dx, w); CLIP_LOW(sy, dy, h);
  CLIP_LOW(dx, sx, w); CLIP_LOW(dy, sy, h);
#undef CLIP_LOW
  if (sx + w > src->w) w = src->w - sx;
  if (sy + h > src->h) h = src->h - sy;
  if (dx + w > dst->w) w = dst->w - dx;
  if (dy + h > dst->h) h = dst->h - dy;
  if (w <= 0 || h <= 0) { w = h = 0; goto done; }

  int src_bpp = src->format->BytesPerPixel;
  int dst_bpp = dst->format->BytesPerPixel;
  if (src_bpp == dst_bpp &&
      (src_bpp == 1 || (src->format->Rmask == dst->format->Rmask &&
       src->format->Gmask == dst->format->Gmask &&
       src->format->Bmask == dst->format->Bmask))) {
    int begin = 0, end = h, step = 1;
    if (src == dst && dy > sy) { begin = h - 1; end = -1; step = -1; }
    for (int row = begin; row != end; row += step) {
      uint8_t *sp = src->pixels + (sy + row) * src->pitch + sx * src_bpp;
      uint8_t *dp = dst->pixels + (dy + row) * dst->pitch + dx * dst_bpp;
      memmove(dp, sp, (size_t)w * src_bpp);
    }
  }
  else if (src_bpp == 1 && dst_bpp == 4 && src->format->palette != NULL) {
    for (int row = 0; row < h; row++) {
      uint8_t *sp = src->pixels + (sy + row) * src->pitch + sx;
      uint32_t *dp = (uint32_t *)(dst->pixels + (dy + row) * dst->pitch) + dx;
      for (int col = 0; col < w; col++) {
        SDL_Color color = src->format->palette->colors[sp[col]];
        dp[col] = SDL_MapRGBA(dst->format, color.r, color.g, color.b, color.a);
      }
    }
  }
  else if (src_bpp == 4 && dst_bpp == 4) {
    for (int row = 0; row < h; row++) {
      uint32_t *sp = (uint32_t *)(src->pixels + (sy + row) * src->pitch) + sx;
      uint32_t *dp = (uint32_t *)(dst->pixels + (dy + row) * dst->pitch) + dx;
      for (int col = 0; col < w; col++) {
        uint32_t pixel = sp[col];
        uint8_t r = (pixel & src->format->Rmask) >> src->format->Rshift;
        uint8_t g = (pixel & src->format->Gmask) >> src->format->Gshift;
        uint8_t b = (pixel & src->format->Bmask) >> src->format->Bshift;
        uint8_t a = src->format->Amask == 0 ? 0xff :
          (pixel & src->format->Amask) >> src->format->Ashift;
        dp[col] = SDL_MapRGBA(dst->format, r, g, b, a);
      }
    }
  }
  else {
    assert(0);
  }

done:
  if (dstrect != NULL) { dstrect->w = (uint16_t)w; dstrect->h = (uint16_t)h; }
}

void SDL_FillRect(SDL_Surface *dst, SDL_Rect *dstrect, uint32_t color) {
  assert(dst != NULL && dst->pixels != NULL);
  int x = dstrect == NULL ? 0 : dstrect->x;
  int y = dstrect == NULL ? 0 : dstrect->y;
  int w = dstrect == NULL ? dst->w : dstrect->w;
  int h = dstrect == NULL ? dst->h : dstrect->h;
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > dst->w) w = dst->w - x;
  if (y + h > dst->h) h = dst->h - y;
  if (w <= 0 || h <= 0) return;
  if (dst->format->BytesPerPixel == 1) {
    for (int row = 0; row < h; row++)
      memset(dst->pixels + (y + row) * dst->pitch + x, (uint8_t)color, w);
  }
  else {
    assert(dst->format->BytesPerPixel == 4);
    for (int row = 0; row < h; row++) {
      uint32_t *pixels = (uint32_t *)(dst->pixels + (y + row) * dst->pitch) + x;
      for (int col = 0; col < w; col++) pixels[col] = color;
    }
  }
}

void SDL_UpdateRect(SDL_Surface *s, int x, int y, int w, int h) {
  assert(s != NULL && s->pixels != NULL);
  if (w == 0) w = s->w - x;
  if (h == 0) h = s->h - y;
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > s->w) w = s->w - x;
  if (y + h > s->h) h = s->h - y;
  if (w <= 0 || h <= 0) return;

  if (s->format->BytesPerPixel == 4) {
    for (int row = 0; row < h; row++) {
      uint32_t *pixels = (uint32_t *)(s->pixels + (y + row) * s->pitch) + x;
      NDL_DrawRect(pixels, x, y + row, w, 1);
    }
  }
  else {
    assert(s->format->BytesPerPixel == 1 && s->format->palette != NULL);
    uint32_t *line = malloc((size_t)w * sizeof(uint32_t));
    assert(line != NULL);
    for (int row = 0; row < h; row++) {
      uint8_t *indices = s->pixels + (y + row) * s->pitch + x;
      for (int col = 0; col < w; col++) {
        SDL_Color c = s->format->palette->colors[indices[col]];
        line[col] = ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | c.b;
      }
      NDL_DrawRect(line, x, y + row, w, 1);
    }
    free(line);
  }
}

// APIs below are already implemented.

static inline int maskToShift(uint32_t mask) {
  switch (mask) {
    case 0x000000ff: return 0;
    case 0x0000ff00: return 8;
    case 0x00ff0000: return 16;
    case 0xff000000: return 24;
    case 0x00000000: return 24; // hack
    default: assert(0);
  }
}

SDL_Surface* SDL_CreateRGBSurface(uint32_t flags, int width, int height, int depth,
    uint32_t Rmask, uint32_t Gmask, uint32_t Bmask, uint32_t Amask) {
  assert(depth == 8 || depth == 32);
  SDL_Surface *s = malloc(sizeof(SDL_Surface));
  assert(s);
  s->flags = flags;
  s->format = malloc(sizeof(SDL_PixelFormat));
  assert(s->format);
  if (depth == 8) {
    s->format->palette = malloc(sizeof(SDL_Palette));
    assert(s->format->palette);
    s->format->palette->colors = malloc(sizeof(SDL_Color) * 256);
    assert(s->format->palette->colors);
    memset(s->format->palette->colors, 0, sizeof(SDL_Color) * 256);
    s->format->palette->ncolors = 256;
    s->format->Rmask = s->format->Gmask = s->format->Bmask = s->format->Amask = 0;
    s->format->Rshift = s->format->Gshift = s->format->Bshift = s->format->Ashift = 0;
    s->format->Rloss = s->format->Gloss = s->format->Bloss = s->format->Aloss = 0;
  } else {
    s->format->palette = NULL;
    s->format->Rmask = Rmask; s->format->Rshift = maskToShift(Rmask); s->format->Rloss = 0;
    s->format->Gmask = Gmask; s->format->Gshift = maskToShift(Gmask); s->format->Gloss = 0;
    s->format->Bmask = Bmask; s->format->Bshift = maskToShift(Bmask); s->format->Bloss = 0;
    s->format->Amask = Amask; s->format->Ashift = maskToShift(Amask); s->format->Aloss = 0;
  }

  s->format->BitsPerPixel = depth;
  s->format->BytesPerPixel = depth / 8;

  s->w = width;
  s->h = height;
  s->pitch = width * depth / 8;
  assert(s->pitch == width * s->format->BytesPerPixel);

  if (!(flags & SDL_PREALLOC)) {
    s->pixels = malloc(s->pitch * height);
    assert(s->pixels);
  }

  return s;
}

SDL_Surface* SDL_CreateRGBSurfaceFrom(void *pixels, int width, int height, int depth,
    int pitch, uint32_t Rmask, uint32_t Gmask, uint32_t Bmask, uint32_t Amask) {
  SDL_Surface *s = SDL_CreateRGBSurface(SDL_PREALLOC, width, height, depth,
      Rmask, Gmask, Bmask, Amask);
  assert(pitch == s->pitch);
  s->pixels = pixels;
  return s;
}

void SDL_FreeSurface(SDL_Surface *s) {
  if (video_surface == s) video_surface = NULL;
  if (s != NULL) {
    if (s->format != NULL) {
      if (s->format->palette != NULL) {
        if (s->format->palette->colors != NULL) free(s->format->palette->colors);
        free(s->format->palette);
      }
      free(s->format);
    }
    if (s->pixels != NULL && !(s->flags & SDL_PREALLOC)) free(s->pixels);
    free(s);
  }
}

SDL_Surface* SDL_SetVideoMode(int width, int height, int bpp, uint32_t flags) {
  if (flags & SDL_HWSURFACE) NDL_OpenCanvas(&width, &height);
  video_surface = SDL_CreateRGBSurface(flags, width, height, bpp,
      DEFAULT_RMASK, DEFAULT_GMASK, DEFAULT_BMASK, DEFAULT_AMASK);
  return video_surface;
}

void SDL_SoftStretch(SDL_Surface *src, SDL_Rect *srcrect, SDL_Surface *dst, SDL_Rect *dstrect) {
  assert(src && dst);
  assert(dst->format->BitsPerPixel == src->format->BitsPerPixel);
  assert(dst->format->BitsPerPixel == 8);

  int x = (srcrect == NULL ? 0 : srcrect->x);
  int y = (srcrect == NULL ? 0 : srcrect->y);
  int w = (srcrect == NULL ? src->w : srcrect->w);
  int h = (srcrect == NULL ? src->h : srcrect->h);

  assert(dstrect);
  if(w == dstrect->w && h == dstrect->h) {
    /* The source rectangle and the destination rectangle
     * are of the same size. If that is the case, there
     * is no need to stretch, just copy. */
    SDL_Rect rect;
    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
    SDL_BlitSurface(src, &rect, dst, dstrect);
  }
  else {
    assert(0);
  }
}

void SDL_SetPalette(SDL_Surface *s, int flags, SDL_Color *colors, int firstcolor, int ncolors) {
  (void)flags;
  assert(s);
  assert(s->format);
  assert(s->format->palette);
  assert(firstcolor == 0);

  s->format->palette->ncolors = ncolors;
  memcpy(s->format->palette->colors, colors, sizeof(SDL_Color) * ncolors);

  if(s->flags & SDL_HWSURFACE) {
    SDL_UpdateRect(s, 0, 0, 0, 0);
  }
}

static void ConvertPixelsARGB_ABGR(void *dst, void *src, int len) {
  int i;
  uint8_t (*pdst)[4] = dst;
  uint8_t (*psrc)[4] = src;
  union {
    uint8_t val8[4];
    uint32_t val32;
  } tmp;
  int first = len & ~0xf;
  for (i = 0; i < first; i += 16) {
#define macro(i) \
    tmp.val32 = *((uint32_t *)psrc[i]); \
    *((uint32_t *)pdst[i]) = tmp.val32; \
    pdst[i][0] = tmp.val8[2]; \
    pdst[i][2] = tmp.val8[0];

    macro(i + 0); macro(i + 1); macro(i + 2); macro(i + 3);
    macro(i + 4); macro(i + 5); macro(i + 6); macro(i + 7);
    macro(i + 8); macro(i + 9); macro(i +10); macro(i +11);
    macro(i +12); macro(i +13); macro(i +14); macro(i +15);
  }

  for (; i < len; i ++) {
    macro(i);
  }
}

SDL_Surface *SDL_ConvertSurface(SDL_Surface *src, SDL_PixelFormat *fmt, uint32_t flags) {
  assert(src->format->BitsPerPixel == 32);
  assert(src->w * src->format->BytesPerPixel == src->pitch);
  assert(src->format->BitsPerPixel == fmt->BitsPerPixel);

  SDL_Surface* ret = SDL_CreateRGBSurface(flags, src->w, src->h, fmt->BitsPerPixel,
    fmt->Rmask, fmt->Gmask, fmt->Bmask, fmt->Amask);

  assert(fmt->Gmask == src->format->Gmask);
  assert(fmt->Amask == 0 || src->format->Amask == 0 || (fmt->Amask == src->format->Amask));
  ConvertPixelsARGB_ABGR(ret->pixels, src->pixels, src->w * src->h);

  return ret;
}

uint32_t SDL_MapRGBA(SDL_PixelFormat *fmt, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
  assert(fmt->BytesPerPixel == 4);
  uint32_t p = (r << fmt->Rshift) | (g << fmt->Gshift) | (b << fmt->Bshift);
  if (fmt->Amask) p |= (a << fmt->Ashift);
  return p;
}

int SDL_LockSurface(SDL_Surface *s) {
  (void)s;
  return 0;
}

void SDL_UnlockSurface(SDL_Surface *s) {
  (void)s;
}
