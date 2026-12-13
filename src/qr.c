/* Compact QR Code encoder (byte mode, ECC level L, versions 1..11) for the QR function. */
#include "core.h"
#include <stdio.h>

static const struct { int total, ecpb, g1n, g1d, g2n, g2d; } QV[12] = { {0}, {26,7,1,19,0,0}, {44,10,1,34,0,0}, {70,15,1,55,0,0}, {100,20,1,80,0,0}, {134,26,1,108,0,0}, {172,18,2,68,0,0},
  {196,20,2,78,0,0}, {242,24,2,97,0,0}, {292,30,2,116,0,0}, {346,18,2,68,2,69}, {404,20,4,81,0,0} };
static const int ALIGN[12][3] = { {0}, {0}, {6,18,0}, {6,22,0}, {6,26,0}, {6,30,0}, {6,34,0}, {6,22,38}, {6,24,42}, {6,26,46}, {6,28,50}, {6,30,54} };
static uint8_t EXP[512], LOG[256];
static void gf_init(void) { static int d; if (d) return; d = 1; int x = 1; for (int i = 0; i < 255; i++) { EXP[i] = (uint8_t)x; LOG[x] = (uint8_t)i; x <<= 1; if (x & 256) x ^= 0x11D; } for (int i = 255; i < 512; i++) EXP[i] = EXP[i - 255]; }
static uint8_t gmul(uint8_t a, uint8_t b) { return a && b ? EXP[LOG[a] + LOG[b]] : 0; }
static void rs(const uint8_t *data, int n, int ec, uint8_t *out) {
  uint8_t gen[40] = { 1 }; int gl = 1;
  for (int i = 0; i < ec; i++) { uint8_t ng[40] = { 0 }; for (int j = 0; j < gl; j++) { ng[j] ^= gmul(gen[j], 1); ng[j + 1] ^= gmul(gen[j], EXP[i]); } memcpy(gen, ng, sizeof gen); gl++; }
  uint8_t r[40] = { 0 };
  for (int i = 0; i < n; i++) { uint8_t f = data[i] ^ r[0]; memmove(r, r + 1, ec - 1); r[ec - 1] = 0; if (f) for (int j = 0; j < ec; j++) r[j] ^= gmul(gen[j + 1], f); }
  memcpy(out, r, ec);
}
#define QMAXS 61
uint8_t QR_MOD[QMAXS][QMAXS], QR_FN[QMAXS][QMAXS]; int QR_SIZE;
static void setf(int x, int y, int v) { if (x < 0 || y < 0 || x >= QR_SIZE || y >= QR_SIZE) return; QR_MOD[y][x] = (uint8_t)v; QR_FN[y][x] = 1; }
int qr_encode(const uint8_t *data, int len, int ver) {
  gf_init(); if (ver < 1 || ver > 11) return -1;
  int cap = 0; int ndata = QV[ver].g1n * QV[ver].g1d + QV[ver].g2n * QV[ver].g2d; cap = ndata - 2 - (ver >= 10 ? 1 : 0);
  if (len > cap) return -2;
  uint8_t cw[400] = { 0 }; int nb = 0;
  #define BITS(v, n) for (int b_ = (n) - 1; b_ >= 0; b_--) { if ((v) >> b_ & 1) cw[nb >> 3] |= 0x80 >> (nb & 7); nb++; }
  BITS(4, 4); BITS(len, ver >= 10 ? 16 : 8); for (int i = 0; i < len; i++) BITS(data[i], 8);
  int term = ndata * 8 - nb; if (term > 4) term = 4; nb += term; nb = (nb + 7) & ~7;
  for (int pad = 0xEC; nb < ndata * 8; nb += 8, pad ^= 0xEC ^ 0x11) cw[nb >> 3] = (uint8_t)pad;
  /* split into blocks */
  int nblk = QV[ver].g1n + QV[ver].g2n, off = 0; const uint8_t *bd[8]; int bl[8]; uint8_t ecs[8][40];
  for (int b = 0; b < nblk; b++) { bl[b] = b < QV[ver].g1n ? QV[ver].g1d : QV[ver].g2d; bd[b] = cw + off; off += bl[b]; rs(bd[b], bl[b], QV[ver].ecpb, ecs[b]); }
  uint8_t fin[500]; int fn = 0; int maxd = QV[ver].g2n ? QV[ver].g2d : QV[ver].g1d;
  for (int i = 0; i < maxd; i++) for (int b = 0; b < nblk; b++) if (i < bl[b]) fin[fn++] = bd[b][i];
  for (int i = 0; i < QV[ver].ecpb; i++) for (int b = 0; b < nblk; b++) fin[fn++] = ecs[b][i];
  QR_SIZE = 17 + 4 * ver; memset(QR_MOD, 0, sizeof QR_MOD); memset(QR_FN, 0, sizeof QR_FN);
  for (int i = 0; i < QR_SIZE; i++) { setf(6, i, i % 2 == 0); setf(i, 6, i % 2 == 0); }
  int fc[3][2] = { {3, 3}, {QR_SIZE - 4, 3}, {3, QR_SIZE - 4} };
  for (int f = 0; f < 3; f++) for (int dy = -4; dy <= 4; dy++) for (int dx = -4; dx <= 4; dx++) { int d = abs(dx) > abs(dy) ? abs(dx) : abs(dy); setf(fc[f][0] + dx, fc[f][1] + dy, d != 2 && d != 4); }
  if (ver >= 2) { int n = ver >= 7 ? 3 : 2; for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { if ((i == 0 && j == 0) || (i == 0 && j == n - 1) || (i == n - 1 && j == 0)) continue;
    for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) { int d = abs(dx) > abs(dy) ? abs(dx) : abs(dy); setf(ALIGN[ver][i] + dx, ALIGN[ver][j] + dy, d != 1); } } }
  /* format (L, mask 0) */
  { int d = (1 << 3) | 0, rem = d; for (int i = 0; i < 10; i++) rem = (rem << 1) ^ ((rem >> 9) * 0x537); int bits = ((d << 10) | rem) ^ 0x5412; int s = QR_SIZE;
    for (int i = 0; i <= 5; i++) setf(8, i, bits >> i & 1); setf(8, 7, bits >> 6 & 1); setf(8, 8, bits >> 7 & 1); setf(7, 8, bits >> 8 & 1); for (int i = 9; i < 15; i++) setf(14 - i, 8, bits >> i & 1);
    for (int i = 0; i < 8; i++) setf(s - 1 - i, 8, bits >> i & 1); for (int i = 8; i < 15; i++) setf(8, s - 15 + i, bits >> i & 1); setf(8, s - 8, 1); }
  if (ver >= 7) { int rem = ver; for (int i = 0; i < 12; i++) rem = (rem << 1) ^ ((rem >> 11) * 0x1F25); int bits = (ver << 12) | rem; for (int i = 0; i < 18; i++) { int a = QR_SIZE - 11 + i % 3, b = i / 3; setf(a, b, bits >> i & 1); setf(b, a, bits >> i & 1); } }
  int bi = 0;
  for (int right = QR_SIZE - 1; right >= 1; right -= 2) { if (right == 6) right = 5;
    for (int vert = 0; vert < QR_SIZE; vert++) for (int j = 0; j < 2; j++) { int x = right - j; int up = ((right + 1) & 2) == 0; int y = up ? QR_SIZE - 1 - vert : vert;
      if (!QR_FN[y][x] && bi < fn * 8) { QR_MOD[y][x] = fin[bi >> 3] >> (7 - (bi & 7)) & 1; bi++; } } }
  for (int y = 0; y < QR_SIZE; y++) for (int x = 0; x < QR_SIZE; x++) if (!QR_FN[y][x] && (x + y) % 2 == 0) QR_MOD[y][x] ^= 1;
  return QR_SIZE;
}
void ui_show_qr(void) {
  extern calcscr *g_cs; char payload[160]; char res[64] = "";
  if (g_cs && g_cs->shown && g_cs->res.t == V_REAL) ui_value_to_str(&g_cs->res, res, sizeof res); else ui_value_to_str(&M.ans, res, sizeof res);
  snprintf(payload, sizeof payload, "JellyOS %s|%s", JY_VERSION, res);
  int ver = M.st.qr_ver == 3 ? 3 : 11; int sz = qr_encode((const uint8_t *)payload, (int)strlen(payload), ver);
  if (sz < 0) { ver = 11; sz = qr_encode((const uint8_t *)payload, (int)strlen(payload), ver); }
  gfx_fill(0, 0, JY_LCD_W, JY_LCD_H, 0); if (sz < 0) { gfx_text(&jy_fontL, 4, 20, "Not Supported", 2); return; }
  int m = sz * 2 <= 62 ? 2 : 1; int ox = 10, oy = (JY_LCD_H - sz * m) / 2 + 0;
  gfx_fill(ox - 2, oy - 2 < 0 ? 0 : oy - 2, sz * m + 4, sz * m + 4, 0);
  for (int y = 0; y < sz; y++) for (int x = 0; x < sz; x++) if (QR_MOD[y][x]) gfx_fill(ox + x * m, oy + y * m, m, m, 2);
  char b[24]; snprintf(b, sizeof b, "V%d", ver); gfx_text(&jy_fontM, 100, 8, "QR Code", 2); gfx_text(&jy_fontS, 100, 24, b, 2); gfx_text(&jy_fontS, 100, 34, "1/1", 2);
  gfx_text(&jy_fontS, 100, 50, "[AC] back", 2);
}
