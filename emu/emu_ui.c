/* Calculator body renderer + hit-testing shared by the X11 emulator and the headless screenshot tool. */
#include "emu.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>

typedef struct { const char *lab, *sh, *al; int key, x, y, w, h, style; } EKey;
enum { S_DARK, S_LIGHT, S_SHIFT, S_ALPHA, S_RED, S_BLUE, S_PADK };
static EKey K[80]; static int nk;
static int inited;
#define ADD(l, s, a, k, X, Y, W, H, st) K[nk++] = (EKey){ l, s, a, k, X, Y, W, H, st }
static void layout(void) {
  if (inited) return; inited = 1;
  int X0 = 25, KW = 70, GAP = 10;
  /* header row */
  const char *hl[6] = { "SHIFT", "ALPHA", "HOME", "CATALOG", "TOOLS", "SETTINGS" }; int hk[6] = { JK_SHIFT, JK_ALPHA, JK_HOME, JK_CATALOG, JK_TOOLS, JK_SETTINGS };
  for (int i = 0; i < 6; i++) ADD(hl[i], i == 2 ? "QR" : NULL, NULL, hk[i], X0 + i * 66, 186, 58, 26, i == 0 ? S_SHIFT : i == 1 ? S_ALPHA : S_DARK);
  ADD("BACK", NULL, NULL, JK_BACK, X0, 250, 70, 30, S_DARK); ADD("ON", "OFF", NULL, JK_ON, X0 + 4 * (KW + GAP), 250, 70, 30, S_DARK);
  /* function rows */
  struct { const char *l, *s, *a; int k; } F[] = {
    { "\xe2\x96\xaa\xe2\x8c\x9f\xe2\x96\xaa", "\xe2\x96\xaa\xe2\x96\xaa\xe2\x8c\x9f\xe2\x96\xaa", NULL, JK_FRAC }, { "\xe2\x88\x9a\xe2\x96\xaa", "\xc2\xb3\xe2\x88\x9a", NULL, JK_SQRT },
    { "x\xc2\xb2", "x\xc2\xb3", NULL, JK_SQR }, { "x^\xe2\x96\xaa", "\xe2\x96\xaa\xe2\x88\x9a", NULL, JK_POW }, { "log", "10^x", NULL, JK_LOG },
    { "ln", "e^x", NULL, JK_LN }, { "(-)", "\xe2\x88\xa0", "A", JK_NEG }, { "\xc2\xb0\xe2\x80\xb2\xe2\x80\xb3", NULL, "B", JK_DMS }, { "x\xe2\x81\xbb\xc2\xb9", "x!", "C", JK_INV }, { "sin", "sin\xe2\x81\xbb\xc2\xb9", "D", JK_SIN },
    { "cos", "cos\xe2\x81\xbb\xc2\xb9", "E", JK_COS }, { "tan", "tan\xe2\x81\xbb\xc2\xb9", "F", JK_TAN }, { "(", "|\xe2\x96\xaa|", "z", JK_LPAR }, { ")", ",", "y", JK_RPAR }, { "x", NULL, NULL, JK_VARX } };
  for (int i = 0; i < 15; i++) ADD(F[i].l, F[i].s, F[i].a, F[i].k, X0 + (i % 5) * (KW + GAP), 322 + (i / 5) * 42, KW, 32, S_DARK);
  ADD("STO", NULL, NULL, JK_STO, X0, 448, 150, 32, S_DARK); ADD("ENG", NULL, NULL, JK_ENG, X0 + 160, 448, 150, 32, S_DARK); ADD("FORMAT", NULL, NULL, JK_FORMAT, X0 + 4 * (KW + GAP), 448, 70, 32, S_DARK);
  /* number pad */
  struct { const char *l, *s; int k, st; } N[] = {
    { "7", NULL, JK_7, S_LIGHT }, { "8", NULL, JK_8, S_LIGHT }, { "9", NULL, JK_9, S_LIGHT }, { "DEL", "INS", JK_DEL, S_RED }, { "AC", "OFF", JK_AC, S_RED },
    { "4", NULL, JK_4, S_LIGHT }, { "5", NULL, JK_5, S_LIGHT }, { "6", NULL, JK_6, S_LIGHT }, { "\xc3\x97", NULL, JK_MUL, S_DARK }, { "\xc3\xb7", NULL, JK_DIV, S_DARK },
    { "1", NULL, JK_1, S_LIGHT }, { "2", NULL, JK_2, S_LIGHT }, { "3", NULL, JK_3, S_LIGHT }, { "+", NULL, JK_ADD, S_DARK }, { "-", NULL, JK_SUB, S_DARK },
    { "0", NULL, JK_0, S_LIGHT }, { ".", "Ran#", JK_DOT, S_LIGHT }, { "\xc3\x97" "10^x", "\xcf\x80", JK_EXP10, S_LIGHT }, { "Ans", "e", JK_ANS, S_LIGHT }, { "EXE", "\xe2\x89\x88", JK_EXE, S_BLUE } };
  for (int i = 0; i < 20; i++) ADD(N[i].l, N[i].s, NULL, N[i].k, X0 + (i % 5) * (KW + GAP), 498 + (i / 5) * 50, KW, 40, N[i].st);
}
/* ---------------- tiny software canvas ---------------- */
static uint32_t *IMG; static int IW;
static void px(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < IW && y < EMU_H) IMG[y * IW + x] = c; }
static void fillr(int x, int y, int w, int h, uint32_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, c); }
static uint32_t mix(uint32_t a, uint32_t b, int t) { /* t 0..256 */
  int r = ((a >> 16 & 255) * (256 - t) + (b >> 16 & 255) * t) >> 8, g = ((a >> 8 & 255) * (256 - t) + (b >> 8 & 255) * t) >> 8, bl = ((a & 255) * (256 - t) + (b & 255) * t) >> 8; return (uint32_t)(r << 16 | g << 8 | bl); }
static void rrect(int x, int y, int w, int h, int r, uint32_t c) {
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
    int dx = i < r ? r - i : (i >= w - r ? i - (w - r - 1) : 0), dy = j < r ? r - j : (j >= h - r ? j - (h - r - 1) : 0);
    if (dx * dx + dy * dy <= r * r) px(x + i, y + j, c);
  }
}
static const uint16_t *glyph(const jy_font *f, uint32_t cp) { int lo = 0, hi = f->n - 1; while (lo <= hi) { int m = (lo + hi) / 2; if (f->cp[m] == cp) return f->rows + m * f->h; if (f->cp[m] < cp) lo = m + 1; else hi = m - 1; } return NULL; }
static int u8(const char **s) { const unsigned char *p = (const unsigned char *)*s; int c = *p++; if (c < 0x80) { *s = (const char *)p; return c; } if ((c & 0xE0) == 0xC0) c = ((c & 0x1F) << 6) | (*p++ & 0x3F); else if ((c & 0xF0) == 0xE0) { c = ((c & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F); p += 2; } *s = (const char *)p; return c; }
static int twidth(const jy_font *f, const char *s) { int w = 0; while (*s) { u8(&s); w += f->w; } return w; }
static void text(const jy_font *f, int x, int y, const char *s, uint32_t c) {
  while (*s) { int cp = u8(&s); const uint16_t *g = glyph(f, cp); if (!g) g = glyph(f, '?'); for (int j = 0; j < f->h; j++) for (int i = 0; i < f->w; i++) if (g[j] & (0x8000 >> i)) px(x + i, y + j, c); x += f->w; }
}
static void ctext(const jy_font *f, int cx, int y, const char *s, uint32_t c) { text(f, cx - twidth(f, s) / 2, y, s, c); }

static uint32_t lcd_bg(void) { int t = (jy_contrast() - 1) * 256 / 8; return mix(0xC8D2B0, 0x8A9A78, t); }
void emu_draw_lcd_only(uint32_t *img, int sc) {
  const uint8_t *fb = jy_framebuffer(); uint32_t bg = lcd_bg(), ink = 0x141C12; int w = 192 * sc, h = 64 * sc;
  if (!jy_powered()) bg = 0xB4BEA0;
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    int fx = x / sc, fy = y / sc, ix = x % sc, iy = y % sc; uint8_t v = fb[fy * 192 + fx]; uint32_t c = bg;
    if (v && sc >= 3 && (ix == sc - 1 || iy == sc - 1)) c = mix(bg, ink, 30); else if (v == 2) c = ink; else if (v == 1) c = mix(bg, ink, 110);
    else if (sc >= 3 && (ix == sc - 1 || iy == sc - 1)) c = mix(bg, 0, 8);
    img[y * w + x] = c;
  }
}
void emu_draw_body(uint32_t *img, int pressed, int shift, int alpha) {
  layout(); IMG = img; IW = EMU_W;
  for (int y = 0; y < EMU_H; y++) for (int x = 0; x < EMU_W; x++) img[y * EMU_W + x] = mix(0x2A2D33, 0x23262B, y * 256 / EMU_H);
  rrect(4, 4, EMU_W - 8, EMU_H - 8, 26, 0x33373E); rrect(8, 8, EMU_W - 16, EMU_H - 16, 24, 0x2B2E34);
  /* brand */
  text(&jy_fontL, 28, 16, "JellyOS", 0xE8E8EE); text(&jy_fontS, 28 + 7 * 7 + 6, 22, "SCIENTIFIC  CW-991", 0xB9BCC6);
  /* LCD bezel and screen */
  rrect(18, 36, EMU_W - 36, 140, 8, 0x1A1C20); rrect(24, 41, EMU_W - 48, 130, 4, 0x0E0F11);
  { static uint32_t lcd[384 * 128]; emu_draw_lcd_only(lcd, 2); for (int y = 0; y < 128; y++) for (int x = 0; x < 384; x++) px(28 + x, 42 + y, lcd[y * 384 + x]); }
  (void)shift; (void)alpha;
  /* d-pad */
  int cx = 220, cy = 266, R = 46; uint32_t ring = 0x3E434B;
  for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) { int d2 = x * x + y * y; if (d2 <= R * R) px(cx + x, cy + y, d2 > (R - 2) * (R - 2) ? 0x5A606A : ring); }
  for (int y = -16; y <= 16; y++) for (int x = -16; x <= 16; x++) if (x * x + y * y <= 256) px(cx + x, cy + y, pressed == JK_OK ? 0x6E7580 : 0x2A2D33);
  ctext(&jy_fontM, cx, cy - 5, "OK", 0xE8E8EE);
  { uint32_t a = 0xE8E8EE; for (int i = 0; i < 7; i++) { fillr(cx - i, cy - 36 + i, 2 * i + 1, 1, a); fillr(cx - i, cy + 36 - i, 2 * i + 1, 1, a); fillr(cx - 36 + i, cy - i, 1, 2 * i + 1, a); fillr(cx + 36 - i, cy - i, 1, 2 * i + 1, a); } }
  if (pressed == JK_UP) for (int i = 0; i < 9; i++) fillr(cx - i, cy - 38 + i, 2 * i + 1, 1, 0xFFC857);
  if (pressed == JK_DOWN) for (int i = 0; i < 9; i++) fillr(cx - i, cy + 38 - i, 2 * i + 1, 1, 0xFFC857);
  if (pressed == JK_LEFT) for (int i = 0; i < 9; i++) fillr(cx - 38 + i, cy - i, 1, 2 * i + 1, 0xFFC857);
  if (pressed == JK_RIGHT) for (int i = 0; i < 9; i++) fillr(cx + 38 - i, cy - i, 1, 2 * i + 1, 0xFFC857);
  for (int i = 0; i < nk; i++) {
    EKey *k = &K[i]; int down = pressed == k->key; uint32_t face, edge, fg = 0xF2F2F5;
    switch (k->style) {
      case S_LIGHT: face = 0xE6E7EA; edge = 0xA9ACB3; fg = 0x16181C; break; case S_SHIFT: face = 0xE8B923; edge = 0x9C7C0F; fg = 0x16181C; break;
      case S_ALPHA: face = 0xD94A4A; edge = 0x8E2B2B; break; case S_RED: face = 0xC8573F; edge = 0x7E3426; break; case S_BLUE: face = 0x3C73D6; edge = 0x274B8E; break;
      default: face = 0x40454D; edge = 0x23262B; }
    if ((k->key == JK_SHIFT && shift) || (k->key == JK_ALPHA && alpha)) face = 0xFFF1A8;
    int off = down ? 2 : 0;
    rrect(k->x, k->y + 3, k->w, k->h, 7, edge); rrect(k->x, k->y + off, k->w, k->h, 7, down ? mix(face, 0xFFFFFF, 60) : face);
    int ty = k->y + off + (k->h - 14) / 2 + (k->sh || k->al ? 4 : 0);
    const jy_font *f = &jy_fontL; ctext(f, k->x + k->w / 2, ty, k->lab, fg);
    if (k->sh) text(&jy_fontS, k->x + 4, k->y + off + 1, k->sh, k->style == S_LIGHT || k->style == S_SHIFT ? 0xB8870A : 0xFFD35A);
    if (k->al) text(&jy_fontS, k->x + k->w - 4 - twidth(&jy_fontS, k->al), k->y + off + 1, k->al, 0xFF7A7A);
  }
  text(&jy_fontS, 150, 304 + 8 + 2, "", 0);
}
int emu_hit(int x, int y) {
  layout();
  int dx = x - 220, dy = y - 266;
  if (dx * dx + dy * dy <= 46 * 46) {
    if (dx * dx + dy * dy <= 16 * 16) return JK_OK;
    if (abs(dx) > abs(dy)) return dx < 0 ? JK_LEFT : JK_RIGHT; return dy < 0 ? JK_UP : JK_DOWN;
  }
  for (int i = 0; i < nk; i++) if (x >= K[i].x && x < K[i].x + K[i].w && y >= K[i].y && y < K[i].y + K[i].h + 3) return K[i].key;
  return JK_NONE;
}
static const struct { const char *n; int k; } NAMES[] = {
  { "0", JK_0 }, { "1", JK_1 }, { "2", JK_2 }, { "3", JK_3 }, { "4", JK_4 }, { "5", JK_5 }, { "6", JK_6 }, { "7", JK_7 }, { "8", JK_8 }, { "9", JK_9 },
  { "dot", JK_DOT }, { "exp10", JK_EXP10 }, { "ans", JK_ANS }, { "exe", JK_EXE }, { "add", JK_ADD }, { "sub", JK_SUB }, { "mul", JK_MUL }, { "div", JK_DIV },
  { "del", JK_DEL }, { "ac", JK_AC }, { "shift", JK_SHIFT }, { "alpha", JK_ALPHA }, { "home", JK_HOME }, { "catalog", JK_CATALOG }, { "tools", JK_TOOLS },
  { "settings", JK_SETTINGS }, { "back", JK_BACK }, { "ok", JK_OK }, { "up", JK_UP }, { "down", JK_DOWN }, { "left", JK_LEFT }, { "right", JK_RIGHT }, { "on", JK_ON },
  { "frac", JK_FRAC }, { "sqrt", JK_SQRT }, { "sqr", JK_SQR }, { "pow", JK_POW }, { "log", JK_LOG }, { "ln", JK_LN }, { "neg", JK_NEG }, { "dms", JK_DMS }, { "inv", JK_INV },
  { "sin", JK_SIN }, { "cos", JK_COS }, { "tan", JK_TAN }, { "sto", JK_STO }, { "format", JK_FORMAT }, { "lpar", JK_LPAR }, { "rpar", JK_RPAR }, { "eng", JK_ENG }, { "x", JK_VARX }, { NULL, 0 } };
int emu_key_by_name(const char *name) { for (int i = 0; NAMES[i].n; i++) if (!strcmp(NAMES[i].n, name)) return NAMES[i].k; return JK_NONE; }
int emu_key_by_char(int c) {
  if (c >= '0' && c <= '9') return JK_0 + (c - '0');
  switch (c) { case '.': return JK_DOT; case '+': return JK_ADD; case '-': return JK_SUB; case '*': return JK_MUL; case '/': return JK_DIV; case '(': return JK_LPAR; case ')': return JK_RPAR; case '=': return JK_EXE; case 'x': return JK_VARX; }
  return JK_NONE;
}
