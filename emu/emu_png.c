#include "emu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
static void be32(unsigned char *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(FILE *f, const char *type, const unsigned char *d, uint32_t n) {
  unsigned char h[8]; be32(h, n); memcpy(h + 4, type, 4); fwrite(h, 1, 8, f); if (n) fwrite(d, 1, n, f);
  uLong c = crc32(0, (const Bytef *)type, 4); if (n) c = crc32(c, d, n); unsigned char t[4]; be32(t, (uint32_t)c); fwrite(t, 1, 4, f);
}
int emu_png_write(const char *path, const uint32_t *img, int w, int h) {
  FILE *f = fopen(path, "wb"); if (!f) return -1;
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  unsigned char ih[13]; be32(ih, w); be32(ih + 4, h); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0; chunk(f, "IHDR", ih, 13);
  size_t rb = (size_t)w * 3 + 1; unsigned char *raw = malloc(rb * h);
  for (int y = 0; y < h; y++) { unsigned char *r = raw + y * rb; *r++ = 0; for (int x = 0; x < w; x++) { uint32_t c = img[y * w + x]; *r++ = c >> 16; *r++ = c >> 8; *r++ = c; } }
  uLongf zn = compressBound(rb * h); unsigned char *z = malloc(zn); compress2(z, &zn, raw, rb * h, 9);
  chunk(f, "IDAT", z, (uint32_t)zn); chunk(f, "IEND", NULL, 0); fclose(f); free(raw); free(z); return 0;
}
