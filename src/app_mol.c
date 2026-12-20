/* Molecules: a library of molecules plus SMILES entry, drawn as a rotating 3D ball-and-stick model, a textbook
   (skeletal) structure, and an info page (formula, molar mass, composition). Ported from the concepts archive
   (apps/molecules). Geometry is an idealised estimate, not computed quantum chemistry; no charges or stereochemistry. */
#include "core.h"
#include "browse.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAXA 40
#define PI_ 3.14159265358979
typedef struct { char el[3]; double p[3], f[3]; uint8_t arom; } atom_t;
static atom_t A[MAXA]; static int na; static int8_t B[MAXA][MAXA];         /* bond order; 4 = aromatic */
static float D[MAXA][MAXA], Wc[MAXA][MAXA], Wt[MAXA][MAXA]; static uint8_t Wm[MAXA][MAXA];
static const struct { const char *s; int val; double mass; } E[10] = {
  { "H", 1, 1.008 }, { "C", 4, 12.011 }, { "N", 3, 14.007 }, { "O", 2, 15.999 }, { "F", 1, 18.998 }, { "P", 3, 30.974 }, { "S", 2, 32.06 }, { "Cl", 1, 35.45 }, { "Br", 1, 79.904 }, { "I", 1, 126.90 } };
static int el(const char *s) { for (int i = 0; i < 10; i++) if (!strcmp(E[i].s, s)) return i; return -1; }
static int add_atom(const char *s, int ar) { if (na >= MAXA) return -1; strcpy(A[na].el, s); A[na].arom = (uint8_t)ar; return na++; }

/* ------------------------------------------------ SMILES */
static const char *perr = "";
static int parse(const char *s) {
  int prev = -1, order = 0, st[32], n = 0, ring[10], ro[10];
  na = 0; memset(B, 0, sizeof B); memset(ring, -1, sizeof ring); memset(ro, 0, sizeof ro); perr = "check the SMILES";
  for (; *s; s++) {
    if (*s == '(') { if (n == 32 || prev < 0) return 1; st[n++] = prev; }
    else if (*s == ')') { if (!n) return 1; prev = st[--n]; }
    else if (*s == '-') order = 1; else if (*s == '=') order = 2; else if (*s == '#') order = 3;
    else if (*s >= '1' && *s <= '9') {
      int k = *s - '0'; if (prev < 0) return 1;
      if (ring[k] < 0) { ring[k] = prev; ro[k] = order; }
      else { int o = order ? order : ro[k] ? ro[k] : A[prev].arom && A[ring[k]].arom ? 4 : 1; B[prev][ring[k]] = B[ring[k]][prev] = (int8_t)o; ring[k] = -1; }
      order = 0;
    } else {
      char t[3] = { *s, 0, 0 }; int ar = 0;
      if (!strncmp(s, "Cl", 2) || !strncmp(s, "Br", 2)) { t[1] = s[1]; s++; }
      else if (strchr("cnos", *s)) { t[0] = (char)(*s - 32); ar = 1; }
      if (el(t) < 0) { perr = "unknown atom"; return 1; }
      int i = add_atom(t, ar); if (i < 0) { perr = "too many atoms (40 max)"; return 1; }
      if (prev >= 0) B[i][prev] = B[prev][i] = (int8_t)(order ? order : ar && A[prev].arom ? 4 : 1);
      prev = i; order = 0;
    }
  }
  for (int k = 0; k < 10; k++) if (ring[k] >= 0) return 1;
  if (n || !na) return 1;
  int heavy = na;                                  /* implicit hydrogens */
  for (int i = 0; i < heavy; i++) {
    int used = 0, ar = A[i].arom;
    for (int j = 0; j < heavy; j++) if (B[i][j]) used += B[i][j] == 4 ? 1 : B[i][j];
    for (int h = E[el(A[i].el)].val - used - ar; h > 0; h--) { int j = add_atom("H", 0); if (j < 0) { perr = "too many atoms (40 max)"; return 1; } B[i][j] = B[j][i] = 1; }
  }
  return 0;
}
static int heavy_count(void) { int h = 0; for (int i = 0; i < na; i++) if (strcmp(A[i].el, "H")) h++; return h; }

/* ------------------------------------------------ 3D layout (force-directed from bond lengths and angles) */
static uint32_t rs = 7; static int lrand_(void) { rs = rs * 1103515245u + 12345u; return (int)((rs >> 16) & 0x7fff); }
static double blen(int i, int j) {
  double r = 1.5; if (B[i][j] == 2) r = 1.33; if (B[i][j] == 3) r = 1.2; if (B[i][j] == 4) r = 1.39;
  if (!strcmp(A[i].el, "H") || !strcmp(A[j].el, "H")) r = 1.05;
  if (strlen(A[i].el) > 1 || strlen(A[j].el) > 1 || A[i].el[0] == 'S' || A[j].el[0] == 'S') r += .3;
  return r;
}
static double dist3(int i, int j) { double s = 0; for (int k = 0; k < 3; k++) s += (A[i].p[k] - A[j].p[k]) * (A[i].p[k] - A[j].p[k]); return sqrt(s); }
static int reach(int x, int t, int a, int b, int n) {   /* can x reach t within n bonds without passing through a or b? */
  if (x == t) return 1; if (!n) return 0;
  for (int y = 0; y < na; y++) if (B[x][y] && y != a && y != b && reach(y, t, a, b, n - 1)) return 1;
  return 0;
}
static int inring(int x, int a, int b) { return B[x][a] ? reach(x, b, a, -1, 4) : reach(x, a, b, -1, 4); }
static int ringbond(int a, int b) { for (int x = 0; x < na; x++) if (x != b && B[a][x] && inring(x, a, b)) return 1; return 0; }
static void layout(void) {
  memset(D, 0, sizeof D); memset(Wm, 0, sizeof Wm);
  for (int i = 0; i < na; i++) for (int j = 0; j < na; j++) if (B[i][j]) D[i][j] = (float)blen(i, j);
  for (int c = 0; c < na; c++) {                    /* bond angles become 1-3 distances */
    int deg = 0, pi = 0, dbl = 0; for (int j = 0; j < na; j++) if (B[c][j]) { deg++; if (B[c][j] == 3) pi = 2; if (B[c][j] == 2) dbl++; if (B[c][j] == 4) dbl = 1; }
    if (deg > 4) continue;
    double ang = pi == 2 || dbl == 2 ? 180 : dbl ? 120 : 109.5;
    for (int i = 0; i < na; i++) for (int j = 0; j < na; j++) if (i != j && B[c][i] && B[c][j])
      D[i][j] = (float)sqrt(D[c][i] * D[c][i] + D[c][j] * D[c][j] - 2 * D[c][i] * D[c][j] * cos(ang * PI_ / 180));
  }
  int flat[MAXA] = { 0 }, pi[MAXA] = { 0 };       /* atoms on or next to a double or aromatic bond start flat */
  for (int i = 0; i < na; i++) for (int j = 0; j < na; j++) if (B[i][j] == 2 || B[i][j] == 4) pi[i] = 1;
  for (int i = 0; i < na; i++) for (int j = 0; j < na; j++) if (pi[i] || (B[i][j] && pi[j])) flat[i] = 1;
  for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) if (D[i][j] == 0) {   /* planarity targets, found once */
    for (int a = 0; a < na; a++) if (B[i][a]) { int found = 0; for (int b = 0; b < na; b++) if (B[j][b] && (B[a][b] == 2 || B[a][b] == 4)) {
      double x = D[i][a], y = D[a][b], z = D[b][j], w = y + (x + z) * .5, h1 = x * .866, h2 = z * .866;
      double cis = sqrt((y + (x + z) * .5) * (y + (x + z) * .5) + (h1 - h2) * (h1 - h2)), tr = sqrt(w * w + (h1 + h2) * (h1 + h2));
      Wc[i][j] = (float)cis; Wt[i][j] = (float)tr;
      if (ringbond(a, b)) { int ri = inring(i, a, b), rj = inring(j, a, b); Wm[i][j] = (uint8_t)(((ri && rj && reach(i, j, a, b, 3)) || (!ri && !rj)) ? 1 : 2); }
      else Wm[i][j] = 3;
      found = 1; break; }
      if (found) break; }
  }
  rs = 7; for (int i = 0; i < na; i++) for (int k = 0; k < 3; k++) A[i].p[k] = (lrand_() % 1000) / 250.0 - 2;
  int iters = na > 28 ? 3000 : 4000;
  for (int it = 0; it < iters; it++) {
    for (int i = 0; i < na; i++) A[i].f[0] = A[i].f[1] = A[i].f[2] = 0;
    for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) {
      double d = dist3(i, j) + 1e-6, f = 0;
      if (D[i][j]) f = (D[i][j] - d) * (B[i][j] ? 1.0 : .5);
      else { double want = Wm[i][j] == 1 ? Wc[i][j] : Wm[i][j] == 2 ? Wt[i][j] : Wm[i][j] == 3 ? (fabs(d - Wc[i][j]) < fabs(d - Wt[i][j]) ? Wc[i][j] : Wt[i][j]) : 0;
        if (want) f = (want - d) * .15; else if (d < 3.2) f = (3.2 - d) * .03; }
      for (int k = 0; k < 3; k++) { double v = f * (A[i].p[k] - A[j].p[k]) / d; A[i].f[k] += v; A[j].f[k] -= v; }
    }
    for (int i = 0; i < na; i++) for (int k = 0; k < 3; k++) A[i].p[k] += .08 * A[i].f[k] + (it < 1500 ? (lrand_() % 100 - 50) / 20000.0 : 0);
    if (it >= 1500) for (int i = 0; i < na; i++) if (flat[i]) A[i].p[2] *= 0.97;
  }
}
static void orient(void) {                           /* turn the molecule so its widest directions lie across the screen */
  double c[3] = { 0 }, ax[3][3];
  for (int i = 0; i < na; i++) for (int k = 0; k < 3; k++) c[k] += A[i].p[k] / na;
  for (int i = 0; i < na; i++) for (int k = 0; k < 3; k++) A[i].p[k] -= c[k];
  for (int n = 0; n < 2; n++) {
    double v[3] = { n ? -.71 : .57, n ? .23 : .63, n ? .67 : .52 };
    if (n) { double d = 0, l; for (int k = 0; k < 3; k++) d += v[k] * ax[0][k]; for (int k = 0; k < 3; k++) v[k] -= d * ax[0][k]; l = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); for (int k = 0; k < 3; k++) v[k] /= l; }
    for (int it = 0; it < 120; it++) {
      double w[3] = { 0 };
      for (int i = 0; i < na; i++) { double d = 0; for (int k = 0; k < 3; k++) d += A[i].p[k] * v[k]; for (int k = 0; k < 3; k++) w[k] += d * A[i].p[k]; }
      if (n) { double d = 0; for (int k = 0; k < 3; k++) d += w[k] * ax[0][k]; for (int k = 0; k < 3; k++) w[k] -= d * ax[0][k]; }
      double l = sqrt(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]); if (l < 1e-9) break;
      for (int k = 0; k < 3; k++) v[k] = w[k] / l;
    }
    memcpy(ax[n], v, sizeof v);
  }
  for (int k = 0; k < 3; k++) ax[2][k] = ax[0][(k + 1) % 3] * ax[1][(k + 2) % 3] - ax[0][(k + 2) % 3] * ax[1][(k + 1) % 3];
  for (int i = 0; i < na; i++) { double q[3]; for (int n = 0; n < 3; n++) q[n] = A[i].p[0] * ax[n][0] + A[i].p[1] * ax[n][1] + A[i].p[2] * ax[n][2]; memcpy(A[i].p, q, sizeof q); }
}

/* ------------------------------------------------ formula, mass, composition */
static void counts(int *cnt) { for (int k = 0; k < 10; k++) cnt[k] = 0; for (int i = 0; i < na; i++) cnt[el(A[i].el)]++; }
static const char *formula(double *mass) {
  static char s[80]; static const int order[10] = { 1, 0, 2, 3, 4, 5, 6, 7, 8, 9 }; int cnt[10]; counts(cnt); char *o = s; *mass = 0;
  for (int k = 0; k < 10; k++) { int n = cnt[order[k]]; if (n) { o += sprintf(o, "%s", E[order[k]].s); if (n > 1) o += sprintf(o, "%d", n); *mass += n * E[order[k]].mass; } }
  return s;
}

/* ------------------------------------------------ 3D drawing */
static double yaw, pitch, zoom = 1; static int spin;
static void draw3d(void) {
  double c[3] = { 0 }, P[MAXA][3], R = 1;
  for (int i = 0; i < na; i++) for (int k = 0; k < 3; k++) c[k] += A[i].p[k] / na;
  for (int i = 0; i < na; i++) { double r = 0; for (int k = 0; k < 3; k++) r += (A[i].p[k] - c[k]) * (A[i].p[k] - c[k]); if (sqrt(r) > R) R = sqrt(r); }
  double s = zoom * 25 / R;
  for (int i = 0; i < na; i++) {
    double x = A[i].p[0] - c[0], y = A[i].p[1] - c[1], z = A[i].p[2] - c[2];
    double u = x * cos(yaw) - z * sin(yaw), w = x * sin(yaw) + z * cos(yaw);
    P[i][0] = 96 + u * s; P[i][1] = 32 + (y * cos(pitch) - w * sin(pitch)) * s; P[i][2] = y * sin(pitch) + w * cos(pitch);
  }
  gfx_clip(0, 8, JY_LCD_W, 56);
  for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) if (B[i][j]) {
    double dx = P[j][0] - P[i][0], dy = P[j][1] - P[i][1], l = hypot(dx, dy) + 1e-6, ox = -dy / l * 2, oy = dx / l * 2;
    int o = B[i][j] == 4 ? 1 : B[i][j], lv = (P[i][2] + P[j][2]) * .5 < 0 ? 1 : 2;
    for (int k = 0; k < o; k++) { double m = k - (o - 1) / 2.0; gfx_line((int)lround(P[i][0] + ox * m), (int)lround(P[i][1] + oy * m), (int)lround(P[j][0] + ox * m), (int)lround(P[j][1] + oy * m), lv); }
    if (B[i][j] == 4) for (int k = 2; k < 8; k += 2) gfx_px((int)lround(P[i][0] + dx * k / 9 + ox), (int)lround(P[i][1] + dy * k / 9 + oy), lv);
  }
  int done[MAXA] = { 0 };
  for (int n = 0; n < na; n++) {                    /* far atoms first */
    int i = -1; for (int j = 0; j < na; j++) if (!done[j] && (i < 0 || P[j][2] < P[i][2])) i = j;
    done[i] = 1;
    int H = !strcmp(A[i].el, "H"), C = !strcmp(A[i].el, "C"), r = H ? 1 : na > 10 ? 2 : na > 5 ? 3 : 4, x = (int)lround(P[i][0]), y = (int)lround(P[i][1]);
    if (!H && !C && r < 3) r = 3;
    for (int a = -r; a <= r; a++) for (int b = -r; b <= r; b++) if (a * a + b * b <= r * r + r / 2)
      gfx_px(x + a, y + b, C || H ? 2 : a * a + b * b >= (r - 1) * (r - 1) ? 2 : !strcmp(A[i].el, "N") ? ((a + b) & 1 ? 2 : 0) : 0);
  }
  gfx_noclip();
}

/* ------------------------------------------------ textbook (skeletal) drawing */
static int8_t TB[MAXA][MAXA]; static double X[MAXA], Y[MAXA]; static int done_[MAXA], heavy, full, hshow;
static int Rg[32][8], Rn[32], nr, Rd[32];
static int hcount(int v) { int n = 0; for (int i = heavy; i < na; i++) if (TB[v][i]) n++; return n; }
static int N_(void) { return full ? na : heavy; }
static void rings(void) {                           /* smallest ring through each bond */
  nr = 0;
  for (int a = 0; a < heavy; a++) for (int b = a + 1; b < heavy; b++) if (TB[a][b]) {
    int from[MAXA], q[MAXA], h = 0, t = 0; memset(from, -1, sizeof from); q[t++] = a; from[a] = a;
    while (h < t) { int v = q[h++]; for (int w = 0; w < heavy; w++) if (TB[v][w] && from[w] < 0 && !(v == a && w == b)) { from[w] = v; q[t++] = w; } }
    if (from[b] < 0) continue;
    int r[MAXA], n = 0; for (int v = b; v != a; v = from[v]) r[n++] = v; r[n++] = a;
    if (n > 8 || nr == 32) continue;
    int same = 0; for (int k = 0; k < nr && !same; k++) if (Rn[k] == n) { int m = 0; for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) m += r[i] == Rg[k][j]; same = m == n; }
    if (!same) { memcpy(Rg[nr], r, (size_t)n * sizeof(int)); Rn[nr++] = n; }
  }
}
static int kek(int i) {                             /* turn aromatic bonds into alternating 1 and 2 */
  int need = 0;
  for (; i < heavy; i++) { int ar = 0, dbl = 0; for (int j = 0; j < heavy; j++) { if (TB[i][j] == 4) ar = 1; if (TB[i][j] == 2) dbl = 1; }
    if (ar && !dbl && (!strcmp(A[i].el, "C") || !strcmp(A[i].el, "N"))) { need = 1; break; } }
  if (!need) return 1;
  for (int j = 0; j < heavy; j++) if (TB[i][j] == 4) {
    int d = 0; for (int k = 0; k < heavy; k++) d |= TB[j][k] == 2; if (d || (strcmp(A[j].el, "C") && strcmp(A[j].el, "N"))) continue;
    TB[i][j] = TB[j][i] = 2; if (kek(i + 1)) return 1; TB[i][j] = TB[j][i] = 4; }
  return 0;
}
static double room(double x, double y) { double m = 9; for (int i = 0; i < na; i++) if (done_[i]) m = fmin(m, hypot(X[i] - x, Y[i] - y)); return m; }
static double spread(double x, double y) { double m = 0; for (int i = 0; i < na; i++) if (done_[i]) m += hypot(X[i] - x, Y[i] - y); return m; }
static void put(int i, double x, double y) { X[i] = x; Y[i] = y; done_[i] = 1; }
static void polygon(int k, double cx, double cy, int s, int dir) {   /* regular polygon for ring k, starting from placed atom at list position s */
  int n = Rn[k]; double a = atan2(Y[Rg[k][s]] - cy, X[Rg[k][s]] - cx), rad = .5 / sin(PI_ / n);
  for (int i = 1; i < n; i++) { int v = Rg[k][(s + i) % n]; if (!done_[v]) put(v, cx + rad * cos(a + dir * i * 2 * PI_ / n), cy + rad * sin(a + dir * i * 2 * PI_ / n)); }
  Rd[k] = 1;
}
static void fuse(void) {                            /* rings sharing a bond with placed atoms */
  for (int again = 1; again;) { again = 0;
    for (int k = 0; k < nr; k++) if (!Rd[k]) for (int i = 0; i < Rn[k]; i++) {
      int a = Rg[k][i], b = Rg[k][(i + 1) % Rn[k]]; if (!done_[a] || !done_[b]) continue;
      double mx = (X[a] + X[b]) / 2, my = (Y[a] + Y[b]) / 2, h = .5 / tan(PI_ / Rn[k]), nx = -(Y[b] - Y[a]), ny = X[b] - X[a];
      if (spread(mx + nx * h, my + ny * h) < spread(mx - nx * h, my - ny * h)) { nx = -nx; ny = -ny; }
      double cx = mx + nx * h, cy = my + ny * h, da = atan2(Y[b] - cy, X[b] - cx) - atan2(Y[a] - cy, X[a] - cx);
      polygon(k, cx, cy, i, sin(da) > 0 ? 1 : -1); again = 1; break;
    }
  }
}
static void grow(int v, int depth) {
  int n = N_(), deg = 0, from = -1; double sx = 0, sy = 0;
  for (int w = 0; w < n; w++) if (TB[v][w]) { deg++; if (done_[w]) { from = w; sx += X[w] - X[v]; sy += Y[w] - Y[v]; } }
  double back = from >= 0 ? atan2(sy, sx) : PI_;
  int tri = 0, dbl = 0; for (int w = 0; w < n; w++) { tri |= TB[v][w] == 3; dbl += TB[v][w] == 2; }
  for (int w = 0; w < n; w++) if (TB[v][w] && !done_[w]) {
    double cand[12]; int m = 0;
    if (tri || dbl == 2) cand[m++] = back + PI_;
    else if (full && deg > 2 && !dbl) { double c[] = { 0, -PI_ / 2, PI_ / 2, PI_ }; for (int i = 0; i < 4; i++) cand[m++] = c[i]; }
    else { double z = depth & 1 ? -1 : 1; cand[m++] = back + z * 2 * PI_ / 3; cand[m++] = back - z * 2 * PI_ / 3; cand[m++] = back + PI_; cand[m++] = back + PI_ / 2; cand[m++] = back - PI_ / 2; cand[m++] = back + PI_ / 3; cand[m++] = back - PI_ / 3; }
    if (from < 0 && !(full && deg > 2 && !dbl)) { m = 0; cand[m++] = deg == 2 && full ? PI_ * .22 : -PI_ / 6; cand[m++] = deg == 2 && full ? PI_ * .78 : 5 * PI_ / 6; cand[m++] = PI_ / 2; }
    if (from < 0 && (tri || dbl == 2)) { m = 0; cand[m++] = 0; cand[m++] = PI_; }
    int best = 0; double score = -1;
    for (int i = 0; i < m; i++) { double s = room(X[v] + cos(cand[i]), Y[v] + sin(cand[i])); if (s > score + .05) { score = s; best = i; } }
    put(w, X[v] + cos(cand[best]), Y[v] + sin(cand[best]));
    for (int k = 0; k < nr; k++) if (!Rd[k]) for (int i = 0; i < Rn[k]; i++) if (Rg[k][i] == w) {
      double rad = .5 / sin(PI_ / Rn[k]); polygon(k, X[w] + rad * cos(cand[best]), Y[w] + rad * sin(cand[best]), i, 1); fuse(); break; }
  }
  for (int w = 0; w < n; w++) if (TB[v][w] && done_[w] == 1) { done_[w] = 2; grow(w, depth + 1); }
}
static void flat2d(void) {
  heavy = heavy_count(); rings(); kek(0); full = (hshow && !nr) || (!nr && heavy <= 3);
  memset(done_, 0, sizeof done_); memset(Rd, 0, sizeof Rd);
  int start = 0;
  if (nr) { put(Rg[0][0], 0, 0); double rad = .5 / sin(PI_ / Rn[0]); polygon(0, rad * cos(PI_ / 6), rad * sin(PI_ / 6), 0, 1); fuse(); start = Rg[0][0]; }
  else { for (int i = 0; i < heavy; i++) { int d = 0; for (int j = 0; j < heavy; j++) d += !!TB[i][j]; if (d < 2) { start = i; break; } } put(start, 0, 0); }
  done_[start] = 2; grow(start, 0);
  for (int i = 0; i < N_(); i++) if (done_[i] == 1) { done_[i] = 2; grow(i, 1); }
}
static int tb_label(int i, char *s) {               /* text for atom i, "" for a skeletal carbon */
  int h = full ? 0 : hcount(i), left = 0; s[0] = 0;
  if (!full && !strcmp(A[i].el, "C") && heavy > 1) return 0;
  for (int w = 0; w < N_(); w++) if (TB[i][w]) left += X[w] > X[i] + 3 ? 1 : -1;
  char hs[8] = ""; if (h) sprintf(hs, h > 1 ? "H%d" : "H", h);
  if (left > 0) sprintf(s, "%s%s", hs, A[i].el); else sprintf(s, "%s%s", A[i].el, hs);
  return left > 0 ? 1 : 0;
}
static void seg(double a, double b, double c, double d) { gfx_line((int)lround(a), (int)lround(b), (int)lround(c), (int)lround(d), 2); }
static void tb_build(void) {                        /* positions in screen pixels */
  memcpy(TB, B, sizeof TB); flat2d();
  double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
  for (int i = 0; i < N_(); i++) { x0 = fmin(x0, X[i]); x1 = fmax(x1, X[i]); y0 = fmin(y0, Y[i]); y1 = fmax(y1, Y[i]); }
  if (!nr && heavy > 1) {                           /* lay open chains along the screen */
    double mx = 0, my = 0, xx = 0, yy = 0, xy = 0;
    for (int i = 0; i < N_(); i++) { mx += X[i] / N_(); my += Y[i] / N_(); }
    for (int i = 0; i < N_(); i++) { double a = X[i] - mx, b = Y[i] - my; xx += a * a; yy += b * b; xy += a * b; }
    double t = -.5 * atan2(2 * xy, xx - yy);
    if (full) { int far = 0; for (int i = 1; i < heavy; i++) if (hypot(X[i] - X[0], Y[i] - Y[0]) > hypot(X[far] - X[0], Y[far] - Y[0])) far = i; t = -atan2(Y[far] - Y[0], X[far] - X[0]); }
    x0 = y0 = 1e9; x1 = y1 = -1e9;
    for (int i = 0; i < N_(); i++) { double a = X[i], b = Y[i]; X[i] = a * cos(t) - b * sin(t); Y[i] = a * sin(t) + b * cos(t); x0 = fmin(x0, X[i]); x1 = fmax(x1, X[i]); y0 = fmin(y0, Y[i]); y1 = fmax(y1, Y[i]); }
  }
  if (y1 - y0 > x1 - x0) { for (int i = 0; i < N_(); i++) { double t = X[i]; X[i] = -Y[i]; Y[i] = t; } double a = x0, b = x1; x0 = -y1; x1 = -y0; y0 = a; y1 = b; }
  double L = fmin(18, fmin(160 / (x1 - x0 + .01), 40 / (y1 - y0 + .01)));
  for (int i = 0; i < N_(); i++) { X[i] = 96 + (X[i] - (x0 + x1) / 2) * L; Y[i] = 32 + (Y[i] - (y0 + y1) / 2) * L; }
}
static void tb_draw(void) {
  char s[16]; gfx_clip(0, 8, JY_LCD_W, 56);
  for (int i = 0; i < N_(); i++) for (int j = i + 1; j < N_(); j++) if (TB[i][j]) {
    char a[16], b[16]; tb_label(i, a); tb_label(j, b);
    double dx = X[j] - X[i], dy = Y[j] - Y[i], l = hypot(dx, dy) + 1e-9, ux = dx / l, uy = dy / l, g1 = a[0] ? 5 : 0, g2 = b[0] ? 5 : 0;
    double p = X[i] + ux * g1, q = Y[i] + uy * g1, r = X[j] - ux * g2, t = Y[j] - uy * g2, ox = -uy * 2.5, oy = ux * 2.5;
    int o = TB[i][j] == 4 ? 1 : TB[i][j], ring = -1;
    for (int k = 0; k < nr; k++) { int m = 0; for (int n = 0; n < Rn[k]; n++) m += Rg[k][n] == i || Rg[k][n] == j; if (m == 2) { ring = k; break; } }
    if (o == 2 && ring >= 0) {                      /* second line inside the ring */
      double cx = 0, cy = 0; for (int n = 0; n < Rn[ring]; n++) { cx += X[Rg[ring][n]] / Rn[ring]; cy += Y[Rg[ring][n]] / Rn[ring]; }
      if ((cx - X[i]) * ox + (cy - Y[i]) * oy < 0) { ox = -ox; oy = -oy; }
      seg(p, q, r, t); seg(p + ox + ux * 2, q + oy + uy * 2, r + ox - ux * 2, t + oy - uy * 2);
    } else if (o == 2) { seg(p + ox * .6, q + oy * .6, r + ox * .6, t + oy * .6); seg(p - ox * .6, q - oy * .6, r - ox * .6, t - oy * .6); }
    else { seg(p, q, r, t); if (o == 3) { seg(p + ox, q + oy, r + ox, t + oy); seg(p - ox, q - oy, r - ox, t - oy); } }
  }
  for (int i = 0; i < N_(); i++) { int right = tb_label(i, s); if (!s[0]) continue;
    int w = gfx_text_w(&jy_fontS, s), e = gfx_text_w(&jy_fontS, A[i].el), x = (int)lround(X[i]) - (right ? w - e / 2 : e / 2);
    gfx_fill(x - 1, (int)lround(Y[i]) - 4, w + 2, 9, 0); gfx_text(&jy_fontS, x, (int)lround(Y[i]) - 3, s, 2); }
  gfx_noclip();
}

/* ------------------------------------------------ library */
static const char *const LIB[][2] = {
  { "water", "O" }, { "hydrogen_chloride", "Cl" }, { "hydrogen_cyanide", "C#N" }, { "ammonia", "N" }, { "carbon_dioxide", "O=C=O" }, { "hydrogen_peroxide", "OO" },
  { "nitrogen", "N#N" }, { "oxygen", "O=O" }, { "sulfur_hexafluoride", "FS(F)(F)(F)(F)F" },
  { "methane", "C" }, { "ethane", "CC" }, { "ethene", "C=C" }, { "ethyne", "C#C" }, { "propane", "CCC" }, { "propene", "CC=C" }, { "butane", "CCCC" },
  { "cyclopentane", "C1CCCC1" }, { "cyclohexane", "C1CCCCC1" },
  { "methanol", "CO" }, { "ethanol", "CCO" }, { "isopropanol", "CC(O)C" }, { "ethylene_glycol", "OCCO" }, { "formaldehyde", "C=O" }, { "acetaldehyde", "CC=O" },
  { "acetone", "CC(=O)C" }, { "formic_acid", "C(=O)O" }, { "acetic_acid", "CC(=O)O" }, { "ethyl_acetate", "CC(=O)OCC" }, { "methylamine", "CN" },
  { "glycine", "NCC(=O)O" }, { "alanine", "CC(N)C(=O)O" }, { "urea", "NC(=O)N" }, { "chloroform", "ClC(Cl)Cl" }, { "carbon_tetrachloride", "ClC(Cl)(Cl)Cl" },
  { "benzene", "c1ccccc1" }, { "toluene", "Cc1ccccc1" }, { "phenol", "Oc1ccccc1" }, { "pyridine", "c1ccncc1" }, { "naphthalene", "c1ccc2ccccc2c1" },
  { "aspirin", "CC(=O)Oc1ccccc1C(=O)O" }, { "paracetamol", "CC(=O)Nc1ccc(O)cc1" }, { "caffeine", "CN1C=NC2=C1C(=O)N(C)C(=O)N2C" }, { "glucose", "OCC1OC(O)C(O)C(O)C1O" },
  { "ibuprofen", "CC(C)Cc1ccc(cc1)C(C)C(=O)O" }, { "nicotine", "CN1CCCC1c1cccnc1" }, { "dopamine", "NCCc1ccc(O)c(O)c1" }, { "vanillin", "COc1cc(C=O)ccc1O" } };
#define NL ((int)(sizeof LIB / sizeof *LIB))
#define NUSER 6
static char USER[NUSER][48];                       /* saved SMILES, "" = free */
static int user_idx[NUSER], nuser;
static void user_scan(void) { nuser = 0; for (int i = 0; i < NUSER; i++) if (USER[i][0]) user_idx[nuser++] = i; }
size_t mol_persist_size(void) { return sizeof USER; }
void mol_persist_save(void *b) { memcpy(b, USER, sizeof USER); }
void mol_persist_load(const void *b) { memcpy(USER, b, sizeof USER); for (int i = 0; i < NUSER; i++) USER[i][47] = 0; user_scan(); }
int mol_library_check(int *which) {                 /* used by the tests: number of library entries that fail to parse */
  int bad = 0; for (int i = 0; i < NL; i++) if (parse(LIB[i][1])) { if (which && !bad) *which = i; bad++; } return bad;
}
static int count_all(void) { return NL + nuser; }
static const char *smiles_of(int i) { return i < NL ? LIB[i][1] : USER[user_idx[i - NL]]; }
static const char *name_of(int i) {
  static char b[40]; if (i >= NL) { snprintf(b, sizeof b, "User %d", user_idx[i - NL] + 1); return b; }
  snprintf(b, sizeof b, "%s", LIB[i][0]); b[0] = (char)(b[0] >= 'a' && b[0] <= 'z' ? b[0] - 32 : b[0]); for (char *p = b; *p; p++) if (*p == '_') *p = ' '; return b;
}

/* ------------------------------------------------ app state */
enum { S_LIST, S_VIEW, S_ENTRY };
enum { V_3D, V_SKEL, V_INFO, V_NVIEWS };
static int st, sel, ltop, view, cur = -1, custom, itop, ninfo; static char cname[24] = "Custom", csmiles[64], info[14][40];
static ptext PT;
static const char *const PAL[] = { "C", "N", "O", "S", "P", "F", "Cl", "Br", "I", "c", "n", "o", "s", "(", ")", "=", "#", "-", "1", "2", "3", "4", "5", "6" };
enum { M_LIST = 0x71000, M_SMILES, M_3D, M_SKEL, M_INFO, M_SPIN, M_H, M_SAVE, M_DEL, M_RESET };
static void info_build(void) {
  double m; const char *f = formula(&m); int cnt[10], bonds = 0; counts(cnt); ninfo = 0;
  int heavy_n = heavy_count(); for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) if (B[i][j]) bonds++;
  memcpy(TB, B, sizeof TB); heavy = heavy_n; rings();
  snprintf(info[ninfo++], 40, "Formula  %s", f); snprintf(info[ninfo++], 40, "Molar mass  %.3f g/mol", m);
  snprintf(info[ninfo++], 40, "Atoms %d  (heavy %d)", na, heavy_n); snprintf(info[ninfo++], 40, "Bonds %d   Rings %d", bonds, nr);
  if (cnt[1]) { int x = cnt[4] + cnt[7] + cnt[8] + cnt[9], n = cnt[2] + cnt[5]; double dou = (2.0 * cnt[1] + 2 + n - cnt[0] - x) / 2; if (dou >= 0 && fabs(dou - floor(dou)) < 1e-9) snprintf(info[ninfo++], 40, "Unsaturation  %d", (int)dou); }
  for (int k = 0; k < 10 && ninfo < 14; k++) if (cnt[k]) snprintf(info[ninfo++], 40, "%-2s %d x %.3f = %.2f%%", E[k].s, cnt[k], E[k].mass, 100 * cnt[k] * E[k].mass / m);
  { char b[40]; snprintf(b, sizeof b, "%.30s", csmiles); if (ninfo < 14) snprintf(info[ninfo++], 40, "SMILES %s", b); }
}
static void tick(uint32_t ms);
static int load(const char *smiles, const char *name, int is_custom) {
  if (parse(smiles)) return 1;
  snprintf(csmiles, sizeof csmiles, "%s", smiles); snprintf(cname, sizeof cname, "%s", name); custom = is_custom;
  layout(); orient(); info_build(); tb_build(); yaw = 0; pitch = 0; zoom = 1; itop = 0; st = S_VIEW;
  return 0;
}
static void open_index(int i) { cur = i; if (load(smiles_of(i), name_of(i), 0)) { ui_message("Cannot draw", perr); st = S_LIST; } }
static void m_enter(void) { g_xtick = tick; user_scan(); st = S_LIST; spin = 0; }
static const char *list_name(int i) { return name_of(i); }
static void tick(uint32_t ms) {
  if (st == S_LIST && br_tick(ms)) open_index(sel);
  if (st == S_VIEW && view == V_3D && spin) yaw += ms * 0.0009;
}
static void m_key(int k) {
  if (st == S_ENTRY) { int r = pt_key(&PT, k); if (r == 1) { if (load(PT.s, "Custom", 1)) ui_message("Unsupported SMILES", perr); else { cur = -1; view = V_3D; } } else if (r == -1) st = cur >= 0 || custom ? S_VIEW : S_LIST; return; }
  if (st == S_LIST) { if (k == JK_BACK || k == JK_AC) { ui_goto_home(); return; } if (br_key(k, count_all(), &sel)) open_index(sel); return; }
  switch (k) {
    case JK_BACK: case JK_AC: st = S_LIST; spin = 0; return;
    case JK_OK: view = (view + 1) % V_NVIEWS; return;
    case JK_EXE: if (view == V_3D) spin = !spin; return;
    case JK_ADD: if (zoom < 6) zoom *= 1.15; return; case JK_SUB: if (zoom > 0.3) zoom /= 1.15; return;
  }
  if (view == V_3D) { if (k == JK_LEFT) yaw -= .2; else if (k == JK_RIGHT) yaw += .2; else if (k == JK_UP) pitch += .2; else if (k == JK_DOWN) pitch -= .2; }
  else if (view == V_INFO && k == JK_DOWN) { if (itop + 5 < ninfo) itop++; } else if (view == V_INFO && k == JK_UP) { if (itop > 0) itop--; }
  else if ((k == JK_LEFT || k == JK_RIGHT) && !custom && cur >= 0) { int n = count_all(); cur = (cur + (k == JK_RIGHT ? 1 : n - 1)) % n; sel = cur; open_index(cur); }
}
static void m_draw(void) {
  if (st == S_ENTRY) { g_xtitle = "SMILES"; pt_draw(&PT, 10); return; }
  if (st == S_LIST) { g_xtitle = "Molecules"; br_draw(list_name, count_all(), sel, &ltop); return; }
  g_xtitle = cname;
  if (view == V_3D) draw3d(); else if (view == V_SKEL) tb_draw();
  else { for (int r = 0; r < 5 && itop + r < ninfo; r++) gfx_text(&jy_fontM, 3, 10 + r * 10, info[itop + r], 2); if (itop > 0) gfx_tri(184, 9, 0, 3, 2); if (itop + 5 < ninfo) gfx_tri(184, 52, 1, 3, 2); }
  if (view != V_INFO) { double m; const char *f = formula(&m); char b[64]; gfx_hline(0, JY_LCD_W - 1, 56, 1); snprintf(b, sizeof b, "%s  %.2f g/mol", f, m); gfx_text(&jy_fontS, 2, 57, b, 2);
    gfx_text_r(&jy_fontS, 190, 57, view == V_3D ? (spin ? "spin" : "OK:view") : "OK:view", 2); }
}
static menuitem MM[10];
static void m_tools(void) {
  int n = 0; MM[n++] = (menuitem){ "Molecule list", M_LIST, 0, 0 }; MM[n++] = (menuitem){ "Enter SMILES", M_SMILES, 0, 0 };
  if (st == S_VIEW) { MM[n++] = (menuitem){ "3D model", M_3D, 0, 0 }; MM[n++] = (menuitem){ "Textbook structure", M_SKEL, 0, 0 }; MM[n++] = (menuitem){ "Info", M_INFO, 0, 0 };
    MM[n++] = (menuitem){ spin ? "Auto spin: On" : "Auto spin: Off", M_SPIN, 0, 0 }; MM[n++] = (menuitem){ hshow ? "Show H: On" : "Show H: Off", M_H, 0, 0 }; MM[n++] = (menuitem){ "Reset view", M_RESET, 0, 0 };
    if (custom) MM[n++] = (menuitem){ "Save to slot", M_SAVE, 0, 0 }; else if (cur >= NL) MM[n++] = (menuitem){ "Delete this", M_DEL, 0, 0 }; }
  ui_open_tools(MM, n);
}
static int m_menu(int id) {
  switch (id) {
    case M_LIST: st = S_LIST; spin = 0; ui_menu_close(); return 1;
    case M_SMILES: pt_init(&PT, PAL, 24, custom ? csmiles : "", 46, 1); st = S_ENTRY; ui_menu_close(); return 1;
    case M_3D: view = V_3D; return 0; case M_SKEL: view = V_SKEL; return 0; case M_INFO: view = V_INFO; return 0;
    case M_SPIN: spin = !spin; view = V_3D; return 0;
    case M_H: hshow = !hshow; tb_build(); view = V_SKEL; return 0;
    case M_RESET: yaw = pitch = 0; zoom = 1; return 0;
    case M_SAVE: for (int i = 0; i < NUSER; i++) if (!USER[i][0]) { snprintf(USER[i], sizeof USER[i], "%.46s", csmiles); user_scan(); ui_message("Saved", "in the molecule list"); return 1; } ui_message("All 6 slots used", "delete one first"); return 1;
    case M_DEL: if (cur >= NL) { USER[user_idx[cur - NL]][0] = 0; user_scan(); st = S_LIST; sel = 0; cur = -1; } return 0;
  }
  return 0;
}
const appvt app_mol = { m_enter, m_key, m_draw, m_menu, m_tools, NULL };
