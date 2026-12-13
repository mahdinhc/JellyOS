/* Tiny 1-bit (+dim) graphics layer for the 192x64 LCD. */
#include "core.h"
#include <stdlib.h>

uint8_t FB[JY_LCD_W * JY_LCD_H];

void gfx_clear(void) { memset(FB, 0, sizeof FB); }
static int cx0 = 0, cy0 = 0, cx1 = JY_LCD_W, cy1 = JY_LCD_H;
void gfx_clip(int x0, int y0, int x1, int y1) { cx0 = x0; cy0 = y0; cx1 = x1; cy1 = y1; }
void gfx_noclip(void) { cx0 = 0; cy0 = 0; cx1 = JY_LCD_W; cy1 = JY_LCD_H; }
void gfx_px(int x, int y, int c) {
  if (x >= cx0 && x < cx1 && y >= cy0 && y < cy1) FB[y * JY_LCD_W + x] = (uint8_t)c;
}
void gfx_line(int x0, int y0, int x1, int y1, int c) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (;;) { gfx_px(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; } }
}
void gfx_hline(int x0, int x1, int y, int c) {
  if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
  for (int x = x0; x <= x1; x++) gfx_px(x, y, c);
}
void gfx_vline(int x, int y0, int y1, int c) {
  if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
  for (int y = y0; y <= y1; y++) gfx_px(x, y, c);
}
void gfx_rect(int x, int y, int w, int h, int c) {
  gfx_hline(x, x + w - 1, y, c); gfx_hline(x, x + w - 1, y + h - 1, c);
  gfx_vline(x, y, y + h - 1, c); gfx_vline(x + w - 1, y, y + h - 1, c);
}
void gfx_fill(int x, int y, int w, int h, int c) {
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) gfx_px(x + i, y + j, c);
}
void gfx_invert(int x, int y, int w, int h) {
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
    int xx = x + i, yy = y + j;
    if (xx >= cx0 && xx < cx1 && yy >= cy0 && yy < cy1) {
      uint8_t *p = &FB[yy * JY_LCD_W + xx]; *p = *p ? 0 : 2;
    }
  }
}
/* decode one UTF-8 code point and advance */
int utf8_next(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  int c = *p++;
  if (c < 0x80) { *s = (const char *)p; return c; }
  if ((c & 0xE0) == 0xC0) { c = ((c & 0x1F) << 6) | (*p++ & 0x3F); }
  else if ((c & 0xF0) == 0xE0) { c = ((c & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F); p += 2; }
  else { c = '?'; while ((*p & 0xC0) == 0x80) p++; }
  *s = (const char *)p; return c;
}
static const uint16_t *glyph(const jy_font *f, uint32_t cp) {
  int lo = 0, hi = f->n - 1;
  while (lo <= hi) {
    int mid = (lo + hi) >> 1;
    if (f->cp[mid] == cp) return f->rows + mid * f->h;
    if (f->cp[mid] < cp) lo = mid + 1; else hi = mid - 1;
  }
  return NULL;
}
int gfx_char(const jy_font *f, int x, int y, uint32_t cp, int c) {
  const uint16_t *g = glyph(f, cp);
  if (!g) g = glyph(f, '?');
  for (int j = 0; j < f->h; j++) {
    uint16_t r = g[j]; if (!r) continue;
    for (int i = 0; i < f->w; i++) if (r & (0x8000 >> i)) gfx_px(x + i, y + j, c);
  }
  return x + f->w;
}
int gfx_text(const jy_font *f, int x, int y, const char *s, int c) {
  while (*s) x = gfx_char(f, x, y, (uint32_t)utf8_next(&s), c);
  return x;
}
int gfx_text_w(const jy_font *f, const char *s) {
  int w = 0; while (*s) { utf8_next(&s); w += f->w; } return w;
}
/* small solid triangle indicators; dir 0 up 1 down 2 left 3 right */
void gfx_tri(int x, int y, int dir, int sz, int c) {
  for (int i = 0; i < sz; i++) {
    int w = sz - i;
    switch (dir) {
      case 0: gfx_hline(x + i, x + 2 * sz - 2 - i, y + sz - 1 - i, c); (void)w; break;
      case 1: gfx_hline(x + i, x + 2 * sz - 2 - i, y + i, c); break;
      case 2: gfx_vline(x + i, y + sz - 1 - i, y + sz - 1 + i, c); break;
      default: gfx_vline(x + sz - 1 - i, y + sz - 1 - i, y + sz - 1 + i, c); break;
    }
  }
}
