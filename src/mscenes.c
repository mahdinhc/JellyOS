#include "core.h"
#include "mscenes.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define TAU 6.2831853f
#define MID 1
#define INK 2
const char *const MSCENE_NAME[MS_COUNT] = { "", "pi: rolling wheel", "pi: eating pie", "pi: digits", "pi: parade", "pi: Buffon's needles",
  "e: growth", "e: compound interest", "e: digits", "phi: golden spiral", "phi: sunflower", "phi: Fibonacci",
  "root: diagonal", "root: sprout", "root: digits", "i: quarter turns", "Euler's identity",
  "sine wave", "unit circle", "integral area", "tangent line", "stacking sum", "factorial burst", "log curve", "dice", "fraction slices" };

static void ln(float x0, float y0, float x1, float y1, int c) { gfx_line((int)lroundf(x0), (int)lroundf(y0), (int)lroundf(x1), (int)lroundf(y1), c); }
static void circ(float cx, float cy, float r, int c) { for (int i = 0; i < 40; i++) ln(cx + r * cosf(i * TAU / 40), cy + r * sinf(i * TAU / 40), cx + r * cosf((i + 1) * TAU / 40), cy + r * sinf((i + 1) * TAU / 40), c); }
static void disc(float cx, float cy, float r, float a0, float a1, int c) {   /* sector a0..a1 (radians, clockwise on screen) */
  for (int y = (int)(cy - r); y <= (int)(cy + r + 1); y++) for (int x = (int)(cx - r); x <= (int)(cx + r + 1); x++) {
    float dx = x - cx, dy = y - cy; if (dx * dx + dy * dy > r * r) continue; float a = atan2f(dy, dx); if (a < 0) a += TAU; if (a >= a0 && a <= a1) gfx_px(x, y, c); } }
static void label(int x, int y, const char *s) { gfx_text(&jy_fontS, x, y, s, INK); }
static void pi_glyph(float x, float y, float s, int c) {  /* s = half width */
  for (int k = 0; k < 2; k++) { ln(x - s, y - s * .6f + k, x + s, y - s * .6f + k, c); ln(x - s * .4f + k, y - s * .6f, x - s * .6f + k, y + s, c); ln(x + s * .4f + k, y - s * .6f, x + s * .4f + k, y + s, c); } }
/* digits scrolling right to left, the newest one highlighted */
static void digits(int x, int y, int w, int h, float t, const char *head, const char *d) {
  int cw = gfx_text_w(&jy_fontS, "0") + 1, n = (int)strlen(d), cols = (w - 4) / cw, shown = 1 + (int)(t * 6) % (n + cols / 2);
  if (shown > n) shown = n;
  label(x + 2, y + 1, head);
  int first = shown > cols ? shown - cols : 0;
  for (int i = first; i < shown; i++) { char b[2] = { d[i], 0 }; int px = x + 2 + (i - first) * cw, py = y + h - 10 - (i == shown - 1 ? 2 : 0); label(px, py, b); }
  gfx_hline(x + 2, x + 2 + (shown - first) * cw, y + h - 1, MID);
}

void mscene_draw(int id, int x, int y, int w, int h, uint32_t ms, int root, int num, int den) {
  if (id <= MS_NONE || id >= MS_COUNT || w < 40 || h < 20) return;
  float t = ms / 1000.f, cy = y + h * .5f, base = y + h - 2; char b[32];
  if (w > 120) w = 120;
  gfx_clip(x, y, x + w, y + h);
  switch (id) {
  case MS_PI_ROLL: {                                   /* one turn of a wheel unrolls exactly pi diameters */
    float d = fminf(h - 7.f, (w - 10) / (3.1416f + 1)), r = d / 2, u = fminf(fmodf(t, 4) / 3, 1), dist = u * 3.14159f * d, cx = x + 3 + r + dist;
    circ(cx, base - r, r, INK); float a = TAU / 4 + u * TAU; ln(cx, base - r, cx + r * cosf(a), base - r + r * sinf(a), INK); disc(cx + r * cosf(a), base - r + r * sinf(a), 1.6f, 0, TAU, INK);
    gfx_hline(x + 3 + (int)r, (int)cx, (int)base + 1, INK); for (int k = 0; k <= 3; k++) if (k * d <= dist + .5f) ln(x + 3 + r + k * d, base - 2, x + 3 + r + k * d, base + 1, INK);
    if (u >= 1) pi_glyph(x + 3 + r + d * 1.5f, y + 4, 4, INK); } break;
  case MS_PI_PIE: {                                    /* a pie gets eaten slice by slice */
    float r = h / 2.f - 1, cx = x + r + 2; int eaten = (int)(t * 2.5f) % 9;
    disc(cx, cy, r, 0, TAU * (8 - eaten) / 8 + .001f, MID); if (eaten < 8) { circ(cx, cy, r, INK); for (int i = 0; i <= 8 - eaten; i++) ln(cx, cy, cx + r * cosf(i * TAU / 8), cy + r * sinf(i * TAU / 8), INK); }
    float mx = cx + r + 9, open = fabsf(sinf(t * 9)) * .7f + .05f; disc(mx, cy, 7, 3.14159f + open, TAU, INK); disc(mx, cy, 7, 0, 3.14159f - open, INK); gfx_px((int)mx - 1, (int)cy - 4, 0);
    for (int i = 0; i < 3; i++) { float u = fmodf(t * 1.7f + i * .33f, 1); gfx_px((int)(mx - 8 - u * 3 + i), (int)(cy + u * 9), INK); }
    if (w > 62) label((int)mx + 11, (int)cy - 3, "yum!"); } break;
  case MS_PI_DIGITS: digits(x, y, w, h, t, "\xcf\x80 =", "3.14159265358979323846264338327950288419716939937510"); break;
  case MS_PI_PARADE: for (int i = 0; i < w / 16; i++) { float ph = t * 5 - i * .9f, hop = fmaxf(0, sinf(ph)) * 8, px = x + 9 + i * 16;
      pi_glyph(px, base - 8 - hop, 5, INK); float st = sinf(t * 10 + i) * 2; gfx_px((int)(px - 3 - st), (int)(base - hop - 1), INK); gfx_px((int)(px + 4 + st), (int)(base - hop - 1), INK);
      gfx_hline((int)(px - 4 + hop * .3f), (int)(px + 4 - hop * .3f), (int)base + 1, MID); } break;
  case MS_PI_NEEDLE: {                                 /* drop needles on lines: crossings estimate pi */
    int gap = 10, shown = (int)(t * 7) % 46, hit = 0; float len = 8; uint32_t s = 12345; int aw = w > 66 ? w - 34 : w;
    for (int lx = x + 2; lx < x + aw; lx += gap) gfx_vline(lx, y, y + h - 1, MID);
    for (int i = 0; i < shown; i++) { s = s * 1103515245u + 12345u; float px = 6 + (s >> 16) % (aw - 12); s = s * 1103515245u + 12345u; float py = 4 + (s >> 16) % (h - 8); s = s * 1103515245u + 12345u; float a = (s >> 16) % 628 / 100.f;
      float x0 = px - cosf(a) * len / 2, x1 = px + cosf(a) * len / 2; ln(x + x0, y + py - sinf(a) * len / 2, x + x1, y + py + sinf(a) * len / 2, INK);
      if ((int)floorf((x0 - 2) / gap) != (int)floorf((x1 - 2) / gap)) hit++; }
    if (w > 66) { label(x + aw + 4, y + 3, "\xcf\x80\xe2\x89\x88"); snprintf(b, sizeof b, "%.2f", hit ? 2.0 * len * shown / (hit * gap) : 0.0); label(x + aw + 4, y + h - 9, b); } } break;
  case MS_E_GROW: {                                    /* e^x draws itself, a rocket rides the tip */
    float u = fminf(fmodf(t, 3.2f) / 2.4f, 1), px = x + 3, py = base; gfx_hline(x + 2, x + w - 3, (int)base, MID); gfx_vline(x + 3, y, (int)base, MID);
    for (int i = 1; i <= 30; i++) { float k = i / 30.f; if (k > u) break; float nx = x + 3 + k * (w - 12), ny = base - (expf(3.2f * k) - 1) / (expf(3.2f) - 1) * (h - 6); ln(px, py, nx, ny, INK); px = nx; py = ny; }
    disc(px, py, 2.2f, 0, TAU, INK); for (int i = 1; i < 4; i++) gfx_px((int)px - i, (int)py + i * 2 + ((ms / 80 + i) & 1), MID); label(x + 7, y + 1, "e^x"); } break;
  case MS_E_COMPOUND: {                                /* (1+1/n)^n climbs toward e */
    int step = (int)(t * 2) % 9; double n = pow(3, step), v = pow(1 + 1 / n, n);
    snprintf(b, sizeof b, "n=%d", (int)n); label(x + 2, y + 1, b); snprintf(b, sizeof b, "%.4f", v); label(x + 2, y + h - 9, b);
    int bx = x + 40; if (w > 64) { gfx_rect(bx, y + h / 2 - 3, w - 44, 7, INK); gfx_fill(bx + 1, y + h / 2 - 2, (int)((w - 46) * (v - 2) / (2.71828 - 2)), 5, MID); label(x + w - 10, y + 1, "e"); } } break;
  case MS_E_DIGITS: digits(x, y, w, h, t, "e =", "2.71828182845904523536028747135266249775724709369995"); break;
  case MS_PHI_SPIRAL: {                                /* grows by phi every quarter turn */
    int n = 12 + (int)(t * 14) % 44; float cx = x + w * .55f, px = 0, py = 0, turn = t * .8f;
    for (int i = 0; i <= n && i <= 48; i++) { float a = i * .26f, r = (h * .62f) * powf(1.618f, (a - 48 * .26f) / 1.5708f * .8f); float nx = cx + r * cosf(a + turn) * 1.7f, ny = cy + r * sinf(a + turn); if (i) { ln(px, py, nx, ny, INK); if (i % 6 == 0) ln(cx, cy, nx, ny, MID); } px = nx; py = ny; }
    disc(px, py, 1.6f, 0, TAU, INK); circ(x + 7, cy, 3.5f, INK); gfx_vline(x + 7, (int)cy - 6, (int)cy + 6, INK); } break;
  case MS_PHI_SEEDS: { int n = (int)(t * 18) % 80 + 4; float cx = x + w * .5f;
    for (int i = 1; i < n; i++) { float a = i * 2.39996f + t * .3f, r = sqrtf((float)i) * (h / 2.f) / sqrtf(84.f); disc(cx + r * cosf(a) * 1.4f, cy + r * sinf(a), i > n - 6 ? 1.3f : .8f, 0, TAU, i % 5 ? INK : MID); }
    label(x + 2, y + 1, "137.5\xc2\xb0"); } break;
  case MS_PHI_FIB: { static const int F[10] = { 1, 1, 2, 3, 5, 8, 13, 21, 34, 55 }; int k = (int)(t * 1.6f) % 8;
    snprintf(b, sizeof b, "%d/%d", F[k + 1], F[k]); label(x + 2, y + 1, b); snprintf(b, sizeof b, "%.4f", (double)F[k + 1] / F[k]); label(x + 2, y + h - 9, b);
    for (int i = 0; i <= k && 40 + i * 6 < w; i++) { int bh = 2 + (int)((h - 4) * powf(F[i] / 34.f, .5f)); if (bh > h - 2) bh = h - 2; gfx_fill(x + 40 + i * 6, (int)base - bh + 1, 4, bh, i == k ? INK : MID); } } break;
  case MS_ROOT_DIAG: { float s = h - 5.f, x0 = x + 4, u = fminf(fmodf(t, 2.5f) / 1.5f, 1); gfx_rect((int)x0, (int)(base - s), (int)s + 1, (int)s + 1, INK);
    ln(x0, base, x0 + s * u, base - s * u, INK); disc(x0 + s * u, base - s * u, 1.6f, 0, TAU, INK);
    snprintf(b, sizeof b, "\xe2\x88\x9a%d", root); if (u >= 1) label((int)(x0 + s + 6), (int)cy - 3, b); } break;
  case MS_ROOT_SPROUT: { float u = fminf(fmodf(t, 4) / 3, 1), gx = x + w * .45f; gfx_hline(x + 4, x + w - 6, (int)cy + 2, INK);
    for (int i = -2; i <= 2; i++) { float px = gx, py = cy + 3; for (int k = 1; k <= (int)(u * 7); k++) { float nx = px + i * 2.2f + sinf(k * 1.7f + i) * 1.2f, ny = py + 1.3f; ln(px, py, nx, ny, MID); px = nx; py = ny; } }
    float top = cy + 2 - u * (h * .5f); ln(gx, cy + 2, gx + sinf(t * 2), top, INK); if (u > .5f) { disc(gx - 3, top + 1, 2.6f * u, 0, TAU, INK); disc(gx + 4, top, 2.6f * u, 0, TAU, INK); }
    snprintf(b, sizeof b, "\xe2\x88\x9a%d", root); label(x + 4, y + 1, b); } break;
  case MS_ROOT_DIGITS: { snprintf(b, sizeof b, "\xe2\x88\x9a%d =", root); char d[40]; snprintf(d, sizeof d, "%.14f", sqrt((double)root)); digits(x, y, w, h, t, b, d); } break;
  case MS_I_ROTATE: { float r = h / 2.f - 3, cx = x + r + 6; int q = (int)(t * 1.4f) % 4; float f = fminf(fmodf(t * 1.4f, 1) * 2, 1), a = -(q + f) * TAU / 4;
    gfx_hline((int)(cx - r - 3), (int)(cx + r + 3), (int)cy, MID); gfx_vline((int)cx, y, y + h, MID); circ(cx, cy, r, MID);
    ln(cx, cy, cx + r * cosf(a), cy + r * sinf(a), INK); disc(cx + r * cosf(a), cy + r * sinf(a), 2, 0, TAU, INK);
    static const char *P[4] = { "i\xc2\xb9 = i", "i\xc2\xb2 = -1", "i\xc2\xb3 = -i", "i\xe2\x81\xb4 = 1" }; label((int)(cx + r + 8), (int)cy - 3, P[q]); } break;
  case MS_EULER: { float r = h / 2.f - 3, cx = x + r + 5, u = fminf(fmodf(t, 3.5f) / 2.2f, 1), a = -u * TAU / 2; circ(cx, cy, r, MID); gfx_hline((int)(cx - r - 2), (int)(cx + r + 2), (int)cy, MID);
    for (float k = 0; k > a; k -= .1f) gfx_px((int)lroundf(cx + r * cosf(k)), (int)lroundf(cy + r * sinf(k)), INK); disc(cx + r * cosf(a), cy + r * sinf(a), 2.2f, 0, TAU, INK);
    if (u >= 1) label((int)(cx + r + 7), (int)cy - 3, "e^(i\xcf\x80)+1=0"); else label((int)(cx + r + 7), (int)cy - 3, "e^(ix)"); } break;
  case MS_SINE: { gfx_hline(x, x + w, (int)cy, MID); float py = 0; for (int i = 0; i < w - 4; i++) { float ny = cy - sinf(i * .16f - t * 5) * (h / 2.f - 3); if (i) ln(x + 1 + i, py, x + 2 + i, ny, INK); py = ny; }
    float bx = w * .5f; disc(x + 2 + bx, cy - sinf(bx * .16f - t * 5) * (h / 2.f - 3) - 2, 2.4f, 0, TAU, INK); } break;
  case MS_UNIT_CIRCLE: { float r = h / 2.f - 2, cx = x + r + 3, a = t * 2.5f, px = cx + r * cosf(a), py = cy - r * sinf(a); circ(cx, cy, r, INK); ln(cx, cy, px, py, INK); disc(px, py, 1.8f, 0, TAU, INK);
    for (int i = 0; cx + r + 5 + i < x + w; i++) { gfx_px((int)(cx + r + 5) + i, (int)lroundf(cy - r * sinf(a - i * .13f)), INK); } ln(px, py, cx + r + 5, py, MID); } break;
  case MS_INTEGRAL: { int n = (w - 20) / 5, fill = (int)(t * 8) % (n + 6); float prev = 0; gfx_hline(x + 2, x + w - 2, (int)base, INK);
    for (int i = 0; i < n * 5; i++) { float v = (h - 7) * (.55f + .4f * sinf(i * .11f + .5f)); if (i / 5 < fill) gfx_vline(x + 4 + i, (int)(base - (h - 7) * (.55f + .4f * sinf((i / 5 * 5 + 2) * .11f + .5f))), (int)base - 1, i % 5 == 4 ? 0 : MID);
      if (i) ln(x + 3 + i, base - prev, x + 4 + i, base - v, INK); prev = v; }
    label(x + w - 12, y + 1, "\xe2\x88\xab"); } break;
  case MS_TANGENT: { float amp = h / 2.f - 4; float prev = 0; for (int i = 0; i < w - 6; i++) { float ny = cy - sinf(i * .1f) * amp; if (i) ln(x + 2 + i, prev, x + 3 + i, ny, MID); prev = ny; }
    float u = fmodf(t * 18, (float)(w - 8)), py = cy - sinf(u * .1f) * amp, m = -cosf(u * .1f) * amp * .1f; ln(x + 3 + u - 11, py - m * 11, x + 3 + u + 11, py + m * 11, INK); disc(x + 3 + u, py, 2.2f, 0, TAU, INK); } break;
  case MS_STACK: { int cols = (w - 14) / 7, n = (int)(t * 7) % (cols * (cols + 1) / 2 + 6), k = 0; if (cols > 9) cols = 9;
    for (int c = 0; c < cols; c++) for (int r = 0; r <= c * (h - 4) / (cols * 3) + 0 && r < (h - 2) / 3; r++, k++) if (k < n) { float drop = k == n - 1 ? (1 - fmodf(t * 7, 1)) * 8 : 0; gfx_fill(x + 3 + c * 7, (int)(base - r * 3 - 2 - drop), 5, 2, c & 1 ? INK : MID); }
    label(x + w - 11, y + 1, "\xce\xa3"); } break;
  case MS_FACTORIAL: { float cx = x + w * .5f, u = fmodf(t, .8f) / .8f; int top = num > 0 && num <= 12 ? num : 6, k = (int)(t / .8f) % (top + 3); if (k >= top) k = top - 1; long f = 1; for (int i = 2; i <= k + 1; i++) f *= i;
    for (int i = 0; i < 4 + k * 3; i++) { float a = i * TAU / (4 + k * 3) + k, r = 16 + u * (w * .5f - 16); ln(cx + r * cosf(a) * 1.3f, cy + r * sinf(a) * .5f, cx + (r + 4) * cosf(a) * 1.3f, cy + (r + 4) * sinf(a) * .5f, i & 1 ? MID : INK); }
    snprintf(b, sizeof b, "%d!=%ld", k + 1, f); label((int)cx - gfx_text_w(&jy_fontS, b) / 2, (int)cy - 3, b); } break;
  case MS_LOG: { float u = fminf(fmodf(t, 3) / 2.2f, 1), px = x + 4, py = base; gfx_vline(x + 3, y, (int)base, MID); gfx_hline(x + 2, x + w - 2, (int)base, MID);
    for (int i = 1; i <= 30 && i / 30.f <= u; i++) { float k = i / 30.f, nx = x + 4 + k * (w - 12), ny = base - logf(1 + k * 30) / logf(31) * (h - 5); ln(px, py, nx, ny, INK); px = nx; py = ny; }
    disc(px, py - 2, 2, 0, TAU, INK); label(x + w - 18, (int)base - 8, "log"); } break;
  case MS_DICE: { static const int PIP[6] = { 0x10, 0x101, 0x111, 0x145, 0x155, 0x16D };
    for (int d = 0; d < 2; d++) { int rolling = fmodf(t, 2.5f) < 1.2f, v = rolling ? (int)(t * 13 + d * 3) % 6 : (d ? 3 : 5), hop = rolling ? (int)(fabsf(sinf(t * 9 + d)) * 5) : 0, dx = x + 4 + d * 20, dy = (int)base - 14 - hop;
      gfx_rect(dx, dy, 15, 15, INK); for (int i = 0; i < 9; i++) if (PIP[v] >> i & 1) gfx_fill(dx + 3 + (i % 3) * 4, dy + 3 + (i / 3) * 4, 2, 2, INK); } } break;
  case MS_SLICES: { float r = h / 2.f - 1, cx = x + r + 3; if (den < 1 || den > 24) break; int lit = (int)(t * 5) % (num + 5); if (lit > num) lit = num;
    disc(cx, cy, r, 0, TAU * lit / den, MID); circ(cx, cy, r, INK); for (int i = 0; i < den && den > 1; i++) ln(cx, cy, cx + r * cosf(i * TAU / den), cy + r * sinf(i * TAU / den), INK);
    snprintf(b, sizeof b, "%d of %d", lit, den); label((int)(cx + r + 6), (int)cy - 3, b); } break;
  }
  gfx_noclip();
}
