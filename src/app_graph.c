/* Graph (2D) and Graph 3D apps. Functions are evaluated in radians. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* =============================== 2D graph: f(x) and g(x) =============================== */
static double gx0 = -6, gx1 = 6, gy0 = -3, gy1 = 3, cur_x = 0, mark_x; static int gsel, pan, has_mark; static char gst[40];
enum { G_TRACE = 0x5b000, G_ROOT, G_ISECT, G_MIN, G_MAX, G_DYDX, G_INT, G_ZIN, G_ZOUT, G_STD, G_FIT, G_DEFF, G_DEFG };
static menuitem GM[14]; static int gdef;
static double fcur(int which, double x) { return which ? xfev(M.gx, M.gxn, x, 0, 0) : xfev(M.fx, M.fxn, x, 0, 0); }
static double fdiff(double x) { return xfev(M.fx, M.fxn, x, 0, 0) - xfev(M.gx, M.gxn, x, 0, 0); }
static int gdef_has(int w) { return w ? M.gxn : M.fxn; }
static void gdef_cb(const tok *t, int n) { if (gdef == 0) { memcpy(M.fx, t, n * sizeof(tok)); M.fxn = (uint8_t)n; } else { memcpy(M.gx, t, n * sizeof(tok)); M.gxn = (uint8_t)n; } }
static void g_enter(void) { g_xtick = NULL; if (!M.fxn && !M.gxn) { M.fxn = (uint8_t)jy_text_to_toks("x^2-4x+1", M.fx, TK_MAXLEN); } gst[0] = 0; }
static void g_fit(void) {
  double lo = 1e300, hi = -1e300; for (int i = 0; i < 192; i++) { double x = gx0 + (gx1 - gx0) * i / 191; for (int w = 0; w < 2; w++) if (gdef_has(w)) { double y = fcur(w, x); if (isfinite(y) && fabs(y) < 1e9) { if (y < lo) lo = y; if (y > hi) hi = y; } } }
  if (lo > hi) return; if (hi - lo < 1e-9) { lo -= 1; hi += 1; } double m = (hi - lo) * 0.1; gy0 = lo - m; gy1 = hi + m;
}
static double root_near(double (*F)(double), double x0, int *ok) {
  double w = gx1 - gx0, st = w / 600; *ok = 0;
  for (int k = 1; k <= 600; k++) for (int sg = -1; sg <= 1; sg += 2) { double a = x0 + sg * (k - 1) * st, b = x0 + sg * k * st, fa = F(a), fb = F(b);
    if (isfinite(fa) && isfinite(fb) && fa * fb <= 0 && fabs(fa - fb) < 1e6) { for (int i = 0; i < 80; i++) { double m = 0.5 * (a + b), fm = F(m); if (fa * fm <= 0) { b = m; } else { a = m; fa = fm; } } *ok = 1; return 0.5 * (a + b); } }
  return 0; }
static double fsel_f(double x) { return fcur(gsel, x); }
static double neg_f(double x) { return -fcur(gsel, x); }
static double extremum(double (*F)(double), double x0, int *ok) {   /* nearest local maximum of F in the window */
  double w = gx1 - gx0; int N = 400; double best = 0, bd = 1e300; *ok = 0;
  for (int i = 1; i < N; i++) { double x = gx0 + w * i / N, a = F(x - w / N), b = F(x), c = F(x + w / N);
    if (isfinite(a + b + c) && b >= a && b >= c && (b > a || b > c)) { double d = fabs(x - x0); if (d < bd) { bd = d; best = x; *ok = 1; } } }
  if (!*ok) return 0; double lo = best - w / N, hi = best + w / N;
  for (int i = 0; i < 100; i++) { double m1 = lo + (hi - lo) / 3, m2 = hi - (hi - lo) / 3; if (F(m1) < F(m2)) lo = m1; else hi = m2; } return 0.5 * (lo + hi); }
static double integ(double a, double b) { int n = 2000; double h = (b - a) / n, s = fcur(gsel, a) + fcur(gsel, b); for (int i = 1; i < n; i++) s += fcur(gsel, a + i * h) * (i & 1 ? 4 : 2); return s * h / 3; }
static void g_status(void) { double y = fcur(gsel, cur_x); snprintf(gst, sizeof gst, "%s x=%.5g y=%.5g", gsel ? "g" : "f", cur_x, y); }
static int g_menu(int id) {
  int ok; double x;
  switch (id) {
    case G_TRACE: pan = !pan; return 0;
    case G_ROOT: x = root_near(fsel_f, cur_x, &ok); if (!ok) { ui_message("No root in view", ""); return 1; } cur_x = x; snprintf(gst, sizeof gst, "Root x=%.8g", x); return 0;
    case G_ISECT: if (!M.fxn || !M.gxn) { ui_message("Define f(x) and g(x)", ""); return 1; } x = root_near(fdiff, cur_x, &ok); if (!ok) { ui_message("No intersection", ""); return 1; } cur_x = x; snprintf(gst, sizeof gst, "Isect x=%.6g y=%.6g", x, fcur(0, x)); return 0;
    case G_MAX: x = extremum(fsel_f, cur_x, &ok); if (!ok) { ui_message("No maximum in view", ""); return 1; } cur_x = x; snprintf(gst, sizeof gst, "Max x=%.6g y=%.6g", x, fcur(gsel, x)); return 0;
    case G_MIN: x = extremum(neg_f, cur_x, &ok); if (!ok) { ui_message("No minimum in view", ""); return 1; } cur_x = x; snprintf(gst, sizeof gst, "Min x=%.6g y=%.6g", x, fcur(gsel, x)); return 0;
    case G_DYDX: { double h = (gx1 - gx0) * 1e-5; snprintf(gst, sizeof gst, "dy/dx=%.8g at x=%.4g", (fcur(gsel, cur_x + h) - fcur(gsel, cur_x - h)) / (2 * h), cur_x); return 0; }
    case G_INT: if (!has_mark) { has_mark = 1; mark_x = cur_x; snprintf(gst, sizeof gst, "Lower limit a=%.5g set", mark_x); } else { has_mark = 0; snprintf(gst, sizeof gst, "Int %.4g..%.4g = %.8g", mark_x, cur_x, integ(mark_x, cur_x)); } return 0;
    case G_ZIN: { double c = 0.5 * (gx0 + gx1), w = (gx1 - gx0) / 4; gx0 = c - w; gx1 = c + w; c = 0.5 * (gy0 + gy1); w = (gy1 - gy0) / 4; gy0 = c - w; gy1 = c + w; return 0; }
    case G_ZOUT: { double c = 0.5 * (gx0 + gx1), w = (gx1 - gx0); gx0 = c - w; gx1 = c + w; c = 0.5 * (gy0 + gy1); w = (gy1 - gy0); gy0 = c - w; gy1 = c + w; return 0; }
    case G_STD: gx0 = -6; gx1 = 6; gy0 = -3; gy1 = 3; return 0;
    case G_FIT: g_fit(); return 0;
    case G_DEFF: gdef = 0; ui_input("Define f(x) =", M.fx, M.fxn, gdef_cb, 0); return 1;
    case G_DEFG: gdef = 1; ui_input("Define g(x) =", M.gx, M.gxn, gdef_cb, 0); return 1;
  }
  return 0;
}
static void g_tools(void) { int n = 0; static const struct { const char *l; int id; } T[] = { { "Trace / Pan", G_TRACE }, { "Root", G_ROOT }, { "Intersect", G_ISECT }, { "Minimum", G_MIN }, { "Maximum", G_MAX }, { "dy/dx", G_DYDX }, { "Integral (a..x)", G_INT }, { "Zoom In", G_ZIN }, { "Zoom Out", G_ZOUT }, { "Standard View", G_STD }, { "Fit Height", G_FIT }, { "Define f(x)", G_DEFF }, { "Define g(x)", G_DEFG } };
  for (int i = 0; i < 13; i++) GM[n++] = (menuitem){ T[i].l, T[i].id, 0, 0 }; ui_open_tools(GM, n); }
static void g_key(int k) {
  double w = gx1 - gx0, hgt = gy1 - gy0;
  if (k == JK_OK) { pan = !pan; return; }
  if (k == JK_ADD) { g_menu(G_ZIN); return; } if (k == JK_SUB) { g_menu(G_ZOUT); return; }
  if (k == JK_AC) { gst[0] = 0; has_mark = 0; return; }
  if (pan) { if (k == JK_LEFT) { gx0 -= w / 8; gx1 -= w / 8; } if (k == JK_RIGHT) { gx0 += w / 8; gx1 += w / 8; } if (k == JK_UP) { gy0 += hgt / 8; gy1 += hgt / 8; } if (k == JK_DOWN) { gy0 -= hgt / 8; gy1 -= hgt / 8; } }
  else { if (k == JK_LEFT) cur_x -= w / 191; if (k == JK_RIGHT) cur_x += w / 191;
    if ((k == JK_UP || k == JK_DOWN) && M.fxn && M.gxn) gsel = !gsel; else if (!gdef_has(gsel)) gsel = !gsel;
    if (cur_x < gx0) { gx0 -= w / 4; gx1 -= w / 4; } if (cur_x > gx1) { gx0 += w / 4; gx1 += w / 4; } if (k == JK_LEFT || k == JK_RIGHT) g_status(); }
}
static int PX(double x) { return (int)lround((x - gx0) / (gx1 - gx0) * 191); }
static int PY(double y) { return 8 + (int)lround((gy1 - y) / (gy1 - gy0) * 47); }
static double nice_step(double span) { double s = span / 8, p = pow(10, floor(log10(s))), m = s / p; return (m < 1.5 ? 1 : m < 3.5 ? 2 : m < 7.5 ? 5 : 10) * p; }
static void g_draw(void) {
  g_xtitle = pan ? "Graph: pan" : "Graph: trace";
  gfx_clip(0, 8, 191, 55);
  double sx = nice_step(gx1 - gx0), sy = nice_step(gy1 - gy0);
  for (double x = ceil(gx0 / sx) * sx; x <= gx1; x += sx) { int p = PX(x); for (int y = 8; y < 56; y += 4) gfx_px(p, y, 1); }
  for (double y = ceil(gy0 / sy) * sy; y <= gy1; y += sy) { int p = PY(y); for (int x = 0; x < 192; x += 4) gfx_px(x, p, 1); }
  if (gx0 <= 0 && gx1 >= 0) gfx_vline(PX(0), 8, 55, 2); if (gy0 <= 0 && gy1 >= 0) gfx_hline(0, 191, PY(0), 2);
  for (int w = 0; w < 2; w++) if (gdef_has(w)) { int px = 0, py = 0, have = 0;
    for (int i = 0; i < 192; i++) { double y = fcur(w, gx0 + (gx1 - gx0) * i / 191); if (!isfinite(y) || fabs(y) > 1e7) { have = 0; continue; } int yy = PY(y);
      if (have && abs(yy - py) < 90) gfx_line(px, py, i, yy, 2); else gfx_px(i, yy, 2); px = i; py = yy; have = 1; if (w) gfx_px(i, yy + 1, 2); } }
  if (has_mark) gfx_vline(PX(mark_x), 8, 55, 1);
  if (!pan && gdef_has(gsel)) { int cx = PX(cur_x), cy = PY(fcur(gsel, cur_x)); if (cy >= 8 && cy <= 55) { gfx_hline(cx - 4, cx + 4, cy, 2); gfx_vline(cx, cy - 4, cy + 4, 2); } }
  gfx_noclip(); gfx_hline(0, 191, 56, 1);
  if (!gst[0] && !pan) g_status();
  gfx_text(&jy_fontS, 2, 57, pan ? "arrows: pan   OK: trace" : gst, 2);
}
const appvt app_graph = { g_enter, g_key, g_draw, g_menu, g_tools, NULL };

/* =============================== 3D graph =============================== */
enum { M_SURF, M_CURVE, M_PSURF, M_FIELD, M_IMPL, M_NMODE };
enum { D_MODE = 0x5c000, D_E1 = 0x5c010, D_E2, D_E3, D_TRACE = 0x5c020, D_HIDE, D_TANG, D_CONT, D_SLICE, D_MAX, D_MIN, D_VOL, D_GRAD, D_RANGE, D_PICK = 0x5c040 };
static tok E3t[3][TK_MAXLEN]; static int E3n[3], mode3, edef;
static double yaw = 0.6, pit = 0.5, zoom = 1, RR = 2, tx = 0.6, ty = -0.4; static int trace3, hide3 = 1, tang3, cont3, sect3; static char st3[48];
static const char *const MODE_NAME[M_NMODE] = { "z=f(x,y)", "Curve (t)", "Surface (u,v)", "Vector field", "Implicit f=0" };
static void set_e(int i, const char *s) { E3n[i] = jy_text_to_toks(s, E3t[i], TK_MAXLEN); }
static void set_defaults(void) {
  memset(E3n, 0, sizeof E3n);
  switch (mode3) {
    case M_SURF: set_e(0, "(x^2-y^2)/3"); RR = 2; break;
    case M_CURVE: set_e(0, "cos(x)*(1+0.3*cos(3x))"); set_e(1, "sin(x)*(1+0.3*cos(3x))"); set_e(2, "0.6*sin(3x)"); break;
    case M_PSURF: set_e(0, "(2+cos(y))*cos(x)"); set_e(1, "(2+cos(y))*sin(x)"); set_e(2, "sin(y)"); break;
    case M_FIELD: set_e(0, "-y"); set_e(1, "x"); set_e(2, "0.3"); RR = 2; break;
    case M_IMPL: set_e(0, "x^2+y^2+z^2-2"); RR = 2; break;
  }
  trace3 = tang3 = cont3 = sect3 = 0; st3[0] = 0;
}
static double ev3(int i, double x, double y, double z) { return E3n[i] ? xfev(E3t[i], E3n[i], x, y, z) : NAN; }
static void d3_cb(const tok *t, int n) { memcpy(E3t[edef], t, n * sizeof(tok)); E3n[edef] = n; }
static void d3_enter(void) { g_xtick = NULL; if (!E3n[0]) set_defaults(); }
/* projection with per-mode centre/scale */
static double pcx, pcy, pcz, psx, psy, psz;
static void proj3(double x, double y, double z, int *X, int *Y, double *depth) {
  double a = (x - pcx) * psx, b = (y - pcy) * psy, c = (z - pcz) * psz; if (!isfinite(c)) c = 0; double s = 30 * zoom;
  double u = a * cos(yaw) - b * sin(yaw), v = a * sin(yaw) + b * cos(yaw);
  *X = 96 + (int)lround(u * s); *Y = 32 - (int)lround((c * cos(pit) + v * sin(pit)) * s); if (depth) *depth = v;
}
static void seg3(double a, double b, double c, double d, double e, double f, int lv) { int x0, y0, x1, y1; proj3(a, b, c, &x0, &y0, 0); proj3(d, e, f, &x1, &y1, 0); if (abs(x0) < 2000 && abs(y0) < 2000 && abs(x1) < 2000 && abs(y1) < 2000) gfx_line(x0, y0, x1, y1, lv); }
static void box3(double x0, double x1, double y0, double y1, double z0, double z1) {
  for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { double X = i ? x1 : x0, Y = j ? y1 : y0; seg3(X, Y, z0, X, Y, z1, 1); }
  for (int k = 0; k < 2; k++) { double Z = k ? z1 : z0; seg3(x0, y0, Z, x1, y0, Z, 1); seg3(x0, y1, Z, x1, y1, Z, 1); seg3(x0, y0, Z, x0, y1, Z, 1); seg3(x1, y0, Z, x1, y1, Z, 1); } }
typedef struct { double depth; int i, j; } cell3;
static int far_first(const void *a, const void *b) { double d = ((const cell3 *)b)->depth - ((const cell3 *)a)->depth; return d > 0 ? 1 : d < 0 ? -1 : 0; }
#define NM 14
static double PT[NM + 1][NM + 1][3];
static void mesh_draw(void) {      /* painter's algorithm over the (NM x NM) mesh in PT */
  cell3 q[NM * NM]; int n = 0;
  for (int i = 0; i < NM; i++) for (int j = 0; j < NM; j++) { double d[4]; int di[4][2] = { {0,0},{1,0},{1,1},{0,1} }, X, Y; double s = 0; for (int c = 0; c < 4; c++) { double *p = PT[i + di[c][0]][j + di[c][1]]; proj3(p[0], p[1], p[2], &X, &Y, &d[c]); s += d[c]; } q[n++] = (cell3){ s / 4, i, j }; }
  qsort(q, n, sizeof *q, far_first);
  for (int k = 0; k < n; k++) { int i = q[k].i, j = q[k].j, sx[4], sy[4]; int di[4][2] = { {0,0},{1,0},{1,1},{0,1} };
    for (int c = 0; c < 4; c++) { double *p = PT[i + di[c][0]][j + di[c][1]]; proj3(p[0], p[1], p[2], &sx[c], &sy[c], 0); }
    int bad = 0; for (int c = 0; c < 4; c++) if (abs(sx[c]) > 1500 || abs(sy[c]) > 1500) bad = 1; if (bad) continue;
    if (hide3) for (int row = 8; row < 56; row++) { double l = 1e9, r = -1e9;
      for (int c = 0; c < 4; c++) { int d = (c + 1) % 4; if (sy[c] != sy[d] && (row - sy[c]) * (row - sy[d]) <= 0) { double t = sx[c] + (double)(row - sy[c]) * (sx[d] - sx[c]) / (sy[d] - sy[c]); if (t < l) l = t; if (t > r) r = t; } }
      for (int col = (int)ceil(l < 0 ? 0 : l); col <= r && col < 192; col++) gfx_px(col, row, 0); }
    for (int c = 0; c < 4; c++) gfx_line(sx[c], sy[c], sx[(c + 1) % 4], sy[(c + 1) % 4], 2); }
}
static void bounds_from_mesh(int equal) {
  double lo[3] = { 1e300, 1e300, 1e300 }, hi[3] = { -1e300, -1e300, -1e300 };
  for (int i = 0; i <= NM; i++) for (int j = 0; j <= NM; j++) for (int c = 0; c < 3; c++) { double v = PT[i][j][c]; if (isfinite(v)) { if (v < lo[c]) lo[c] = v; if (v > hi[c]) hi[c] = v; } }
  double e = 1e-9; for (int c = 0; c < 3; c++) { if (lo[c] > hi[c]) { lo[c] = -1; hi[c] = 1; } if (hi[c] - lo[c] > e) e = hi[c] - lo[c]; }
  pcx = (lo[0] + hi[0]) / 2; pcy = (lo[1] + hi[1]) / 2; pcz = (lo[2] + hi[2]) / 2;
  if (equal) { psx = psy = psz = 1.9 / e; } else { psx = 1.6 / (hi[0] - lo[0] + 1e-9); psy = 1.6 / (hi[1] - lo[1] + 1e-9); psz = 1.6 / (hi[2] - lo[2] + 1e-9); } }
static double fxy(double x, double y) { return ev3(0, x, y, 0); }
static void d3_grad(double x, double y, double *a, double *b) { double h = 1e-5; *a = (fxy(x + h, y) - fxy(x - h, y)) / (2 * h); *b = (fxy(x, y + h) - fxy(x, y - h)) / (2 * h); }
static void draw_surface(void) {
  double h = 2 * RR / NM;
  for (int i = 0; i <= NM; i++) for (int j = 0; j <= NM; j++) { PT[i][j][0] = -RR + i * h; PT[i][j][1] = -RR + j * h; PT[i][j][2] = fxy(PT[i][j][0], PT[i][j][1]); }
  double lo = 1e300, hi = -1e300; for (int i = 0; i <= NM; i++) for (int j = 0; j <= NM; j++) { double v = PT[i][j][2]; if (isfinite(v)) { if (v < lo) lo = v; if (v > hi) hi = v; } }
  if (lo > hi) { gfx_text(&jy_fontM, 4, 24, "f(x,y) undefined", 2); return; }
  pcx = pcy = 0; pcz = (lo + hi) / 2; psx = psy = 1.0 / RR; psz = hi > lo ? 1.1 / (hi - lo) : 1;
  if (cont3) { for (int sy = 0; sy < 48; sy++) for (int sx = 0; sx < 48; sx++) { double x = -RR + sx * 2 * RR / 47, y = RR - sy * 2 * RR / 47, s = 2 * RR / 47, k = 8 / (hi - lo + 1e-12);
      int a = (int)((fxy(x, y) - lo) * k), b = (int)((fxy(x + s, y) - lo) * k), c = (int)((fxy(x, y - s) - lo) * k); if (a != b || a != c) gfx_px(sx + 72, sy + 8, 2); }
    if (trace3) { int cx = 72 + (int)((tx + RR) * 47 / (2 * RR)), cy = 8 + (int)((RR - ty) * 47 / (2 * RR)); gfx_hline(cx - 3, cx + 3, cy, 2); gfx_vline(cx, cy - 3, cy + 3, 2); } return; }
  if (sect3) { int ox = 0, oy = 0; for (int i = 0; i < 192; i++) { double x = -RR + i * 2 * RR / 191; double v = fxy(x, ty); int y = 54 - (int)lround((v - lo) / (hi - lo + 1e-12) * 44); if (i && isfinite(v)) gfx_line(ox, oy, i, y, 2); ox = i; oy = y; } gfx_vline(96, 8, 55, 1); return; }
  mesh_draw(); box3(-RR, RR, -RR, RR, lo, hi);
  double z = fxy(tx, ty);
  if (tang3) { double a, b, m = RR / 3; d3_grad(tx, ty, &a, &b); for (int i = -1; i <= 1; i++) { double o = i * m; seg3(tx - m, ty + o, z - a * m + b * o, tx + m, ty + o, z + a * m + b * o, 2); seg3(tx + o, ty - m, z + a * o - b * m, tx + o, ty + m, z + a * o + b * m, 2); } }
  if (trace3) { int a, b; proj3(tx, ty, z, &a, &b, 0); for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++) if (abs(i) < 2 && abs(j) < 2) gfx_px(a + i, b + j, 2); gfx_vline(a, b - 8, b - 3, 2); }
}
static void draw_curve(void) {
  int N = 160; double lo[3] = { 1e300, 1e300, 1e300 }, hi[3] = { -1e300, -1e300, -1e300 }; static double P[161][3];
  for (int i = 0; i <= N; i++) { double t = 2 * M_PI * i / N; for (int c = 0; c < 3; c++) { P[i][c] = ev3(c, t, 0, 0); if (isfinite(P[i][c])) { if (P[i][c] < lo[c]) lo[c] = P[i][c]; if (P[i][c] > hi[c]) hi[c] = P[i][c]; } } }
  for (int c = 0; c < 3; c++) if (lo[c] > hi[c]) { lo[c] = -1; hi[c] = 1; }
  double e = 1e-9; for (int c = 0; c < 3; c++) if (hi[c] - lo[c] > e) e = hi[c] - lo[c];
  pcx = (lo[0] + hi[0]) / 2; pcy = (lo[1] + hi[1]) / 2; pcz = (lo[2] + hi[2]) / 2; psx = psy = psz = 1.9 / e;
  box3(lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]);
  for (int i = 1; i <= N; i++) if (isfinite(P[i][0] + P[i][1] + P[i][2] + P[i - 1][0] + P[i - 1][1] + P[i - 1][2])) seg3(P[i - 1][0], P[i - 1][1], P[i - 1][2], P[i][0], P[i][1], P[i][2], 2);
}
static void draw_psurf(void) {
  for (int i = 0; i <= NM; i++) for (int j = 0; j <= NM; j++) { double u = 2 * M_PI * i / NM, v = 2 * M_PI * j / NM; for (int c = 0; c < 3; c++) PT[i][j][c] = ev3(c, u, v, 0); }
  bounds_from_mesh(1); mesh_draw();
}
static void draw_field(void) {
  double s = RR / 1.8; double sc = 0; static double V[5][5][3][3];
  for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) for (int k = 0; k < 2; k++) { double x = -RR + i * 2 * RR / 3, y = -RR + j * 2 * RR / 3, z = -RR / 2 + k * RR; for (int c = 0; c < 3; c++) { V[i][j][k][c] = ev3(c, x, y, z); double m = fabs(V[i][j][k][c]); if (isfinite(m) && m > sc) sc = m; } }
  pcx = pcy = pcz = 0; psx = psy = psz = 1.0 / RR; box3(-RR, RR, -RR, RR, -RR, RR); if (sc < 1e-12) sc = 1;
  for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) for (int k = 0; k < 2; k++) { double x = -RR + i * 2 * RR / 3, y = -RR + j * 2 * RR / 3, z = -RR / 2 + k * RR; double *v = V[i][j][k]; if (!isfinite(v[0] + v[1] + v[2])) continue;
    double ex = x + v[0] / sc * s, ey = y + v[1] / sc * s, ez = z + v[2] / sc * s; seg3(x, y, z, ex, ey, ez, 2); int X, Y; proj3(x, y, z, &X, &Y, 0); gfx_px(X, Y, 2); gfx_px(X + 1, Y, 2); }
}
static void draw_implicit(void) {
  int G = 22; double h = 2 * RR / G; pcx = pcy = pcz = 0; psx = psy = psz = 1.0 / RR; box3(-RR, RR, -RR, RR, -RR, RR);
  for (int zs = -3; zs <= 3; zs++) { double z = zs * RR / 3.4;
    for (int i = 0; i < G; i++) for (int j = 0; j < G; j++) { double x = -RR + i * h, y = -RR + j * h; double v[4] = { ev3(0, x, y, z), ev3(0, x + h, y, z), ev3(0, x + h, y + h, z), ev3(0, x, y + h, z) }; if (!isfinite(v[0] + v[1] + v[2] + v[3])) continue;
      double px[4], py[4]; int n = 0; int ex[4][2] = { {0,1},{1,2},{2,3},{3,0} }; double cx[4] = { x, x + h, x + h, x }, cy[4] = { y, y, y + h, y + h };
      for (int e = 0; e < 4; e++) { double a = v[ex[e][0]], b = v[ex[e][1]]; if ((a < 0) != (b < 0)) { double t = a / (a - b); px[n] = cx[ex[e][0]] + t * (cx[ex[e][1]] - cx[ex[e][0]]); py[n] = cy[ex[e][0]] + t * (cy[ex[e][1]] - cy[ex[e][0]]); n++; } }
      if (n >= 2) seg3(px[0], py[0], z, px[1], py[1], z, 2); if (n == 4) seg3(px[2], py[2], z, px[3], py[3], z, 2); } }
}
static void d3_draw(void) {
  g_xtitle = MODE_NAME[mode3]; gfx_clip(0, 8, 191, 55);
  switch (mode3) { case M_SURF: draw_surface(); break; case M_CURVE: draw_curve(); break; case M_PSURF: draw_psurf(); break; case M_FIELD: draw_field(); break; case M_IMPL: draw_implicit(); break; }
  gfx_noclip(); gfx_hline(0, 191, 56, 1);
  if (!st3[0] && mode3 == M_SURF && trace3) snprintf(st3, sizeof st3, "x=%.2f y=%.2f z=%.4g", tx, ty, fxy(tx, ty));
  gfx_text(&jy_fontS, 2, 57, st3[0] ? st3 : (trace3 ? "arrows: move  OK: rotate" : "arrows: rotate  +/-: zoom"), 2); if (mode3 == M_SURF && trace3) st3[0] = 0;
}
static double volume3(void) { int n = 60; double h = 2 * RR / n, s = 0; for (int i = 0; i <= n; i++) for (int j = 0; j <= n; j++) { int wi = i == 0 || i == n ? 1 : i & 1 ? 4 : 2, wj = j == 0 || j == n ? 1 : j & 1 ? 4 : 2; double v = fxy(-RR + i * h, -RR + j * h); if (isfinite(v)) s += wi * wj * v; } return s * h * h / 9; }
static void extreme3(int want) { double best = -1e300; for (int i = 0; i <= 120; i++) for (int j = 0; j <= 120; j++) { double x = -RR + i * RR / 60, y = -RR + j * RR / 60, v = want * fxy(x, y); if (isfinite(v) && v > best) { best = v; tx = x; ty = y; } } trace3 = 1; }
static menuitem DM[24];
static void d3_key(int k) {
  st3[0] = 0; double d = RR / 20;
  if (k == JK_OK) { trace3 = !trace3; return; }
  if (k == JK_ADD) { zoom *= 1.15; return; } if (k == JK_SUB) { zoom /= 1.15; return; }
  if (trace3 && mode3 == M_SURF) { if (k == JK_LEFT) tx -= d; if (k == JK_RIGHT) tx += d; if (k == JK_UP) ty += d; if (k == JK_DOWN) ty -= d; return; }
  if (k == JK_LEFT) yaw -= 0.15; if (k == JK_RIGHT) yaw += 0.15; if (k == JK_UP) pit += 0.1; if (k == JK_DOWN) pit -= 0.1;
}
static void range_cb(const tok *t, int n) { jv v; if (ui_pick_value(t, n, &v) || v.t != V_REAL || v.x <= 0 || v.x > 1e6) { ui_error(E_ARG, 0); return; } RR = v.x; }
static int d3_menu(int id) {
  if (id == D_PICK) { mode3 = ui_picked(); set_defaults(); ui_menu_close(); return 1; }
  switch (id) {
    case D_MODE: { static const char *L[M_NMODE]; for (int i = 0; i < M_NMODE; i++) L[i] = MODE_NAME[i]; ui_list_pick("Graph Type", L, M_NMODE, mode3, D_PICK); return 1; }
    case D_E1: case D_E2: case D_E3: { edef = id - D_E1; static const char *T[3][5] = { { "z =", "x(t) =", "x(u,v) =", "Fx =", "f(x,y,z) =" }, { "", "y(t) =", "y(u,v) =", "Fy =", "" }, { "", "z(t) =", "z(u,v) =", "Fz =", "" } }; ui_input(T[edef][mode3], E3t[edef], E3n[edef], d3_cb, 0); return 1; }
    case D_TRACE: trace3 = !trace3; return 0; case D_HIDE: hide3 = !hide3; return 0; case D_TANG: tang3 = !tang3; return 0; case D_CONT: cont3 = !cont3; sect3 = 0; return 0; case D_SLICE: sect3 = !sect3; cont3 = 0; return 0;
    case D_MAX: extreme3(1); snprintf(st3, sizeof st3, "MAX %.4g at (%.2f,%.2f)", fxy(tx, ty), tx, ty); return 0; case D_MIN: extreme3(-1); snprintf(st3, sizeof st3, "MIN %.4g at (%.2f,%.2f)", fxy(tx, ty), tx, ty); return 0;
    case D_VOL: snprintf(st3, sizeof st3, "Integral = %.6g", volume3()); return 0;
    case D_GRAD: { double a, b; d3_grad(tx, ty, &a, &b); snprintf(st3, sizeof st3, "grad = (%.4g, %.4g)", a, b); return 0; }
    case D_RANGE: ui_input("Range R =", NULL, 0, range_cb, 0); return 1;
  }
  return 0;
}
static void d3_tools(void) { int n = 0;
  DM[n++] = (menuitem){ "Graph Type", D_MODE, 0, 0 };
  static const char *N1[M_NMODE] = { "Edit z(x,y)", "Edit x(t)", "Edit x(u,v)", "Edit Fx", "Edit f(x,y,z)" }, *N2[M_NMODE] = { 0, "Edit y(t)", "Edit y(u,v)", "Edit Fy", 0 }, *N3[M_NMODE] = { 0, "Edit z(t)", "Edit z(u,v)", "Edit Fz", 0 };
  DM[n++] = (menuitem){ N1[mode3], D_E1, 0, 0 }; if (N2[mode3]) DM[n++] = (menuitem){ N2[mode3], D_E2, 0, 0 }; if (N3[mode3]) DM[n++] = (menuitem){ N3[mode3], D_E3, 0, 0 };
  DM[n++] = (menuitem){ "Range R", D_RANGE, 0, 0 }; DM[n++] = (menuitem){ hide3 ? "Hidden Lines: On" : "Hidden Lines: Off", D_HIDE, 0, 0 };
  if (mode3 == M_SURF) { DM[n++] = (menuitem){ "Trace", D_TRACE, 0, 0 }; DM[n++] = (menuitem){ "Tangent Plane", D_TANG, 0, 0 }; DM[n++] = (menuitem){ "Contour View", D_CONT, 0, 0 }; DM[n++] = (menuitem){ "Slice y=const", D_SLICE, 0, 0 };
    DM[n++] = (menuitem){ "Maximum", D_MAX, 0, 0 }; DM[n++] = (menuitem){ "Minimum", D_MIN, 0, 0 }; DM[n++] = (menuitem){ "Integral (volume)", D_VOL, 0, 0 }; DM[n++] = (menuitem){ "Gradient", D_GRAD, 0, 0 }; }
  ui_open_tools(DM, n); }
const appvt app_g3d = { d3_enter, d3_key, d3_draw, d3_menu, d3_tools, NULL };
