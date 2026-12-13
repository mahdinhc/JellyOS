/* Statistics app: 1-var / 2-var editor, results, regressions, stat calc with estimates. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>

enum { ST_NONE, ST_EDIT, ST_RES, ST_CALC };
enum { M_1VAR = 0x50000, M_2VAR, M_RES1, M_RES2, M_REGRES, M_CALC, M_REG = 0x50100, M_FREQ = 0x50200, M_INS, M_DELALL, M_TYPE, M_BACKEDIT, M_SORTA, M_SORTD, M_RCALC = 0x50300 };
enum { R_LIN, R_QUAD, R_LOG, R_EXP, R_ABEXP, R_POW, R_INV };
#define MAXR 80
static double D[MAXR * 3]; static grid G; static int st = ST_NONE, nvar = 1, freq = 0, regt = R_LIN, reg_for_calc = 0;
static rline L[24]; static int nL, topL, selL; static calcscr SC;
static const char *const H1[] = { "x", "Freq" }, *const H1F[] = { "x", "Freq" }, *const H2[] = { "x", "y", "Freq" };

typedef struct { int n; double sx, sx2, sx3, sx4, sy, sy2, sxy, sx2y, ymin, ymax, xmin, xmax; double mn, q1, med, q3, mx; } Sums;
static Sums S;
static const char *const SNAME[64] = { "\xce\xa3x", "\xce\xa3x\xc2\xb2", "\xce\xa3y", "\xce\xa3y\xc2\xb2", "\xce\xa3xy", "\xce\xa3x\xc2\xb3", "\xce\xa3x\xc2\xb2y", "\xce\xa3x\xe2\x81\xb4", "x\xc2\xaf", "\xcf\x83\xc2\xb2x", "\xcf\x83x", "s\xc2\xb2x", "sx", "n",
  "y\xc2\xaf", "\xcf\x83\xc2\xb2y", "\xcf\x83y", "s\xc2\xb2y", "sy", "minX", "Q1", "Med", "Q3", "maxX", "minY", "maxY", "a", "b", "c", "r", "P(", "Q(", "R(", "?" };
const char *jy_stat_name(int idx) { static const char *E[] = { "x\xcb\x86", "y\xcb\x86", "x\xcb\x86" "1", "x\xcb\x86" "2", "t" }; if (idx >= 48 && idx < 53) return E[idx - 48]; return idx < 34 ? SNAME[idx] : "?"; }

static int cols(void) { return nvar + freq; }
static void gather(double **xs, double **ys, double **fs, int *n) {
  static double ax[MAXR], ay[MAXR], af[MAXR]; int c = cols(), k = 0;
  for (int r = 0; r < G.rows; r++) { double *row = &D[r * c]; ax[k] = row[0]; ay[k] = nvar == 2 ? row[1] : 0; af[k] = freq ? row[c - 1] : 1; k++; }
  *xs = ax; *ys = ay; *fs = af; *n = k;
}
static double wsel(const double *x, const double *f, const int *ord, int n, double k) { /* k-th smallest (1-based) with frequencies */
  double acc = 0; for (int i = 0; i < n; i++) { acc += f[ord[i]]; if (acc >= k) return x[ord[i]]; } return x[ord[n - 1]]; }
static double wmed(const double *x, const double *f, const int *ord, int n, double lo, double cnt) { /* median of elements lo+1..lo+cnt */
  if (cnt <= 0) return 0; if (fmod(cnt, 2) == 1) return wsel(x, f, ord, n, lo + (cnt + 1) / 2);
  return (wsel(x, f, ord, n, lo + cnt / 2) + wsel(x, f, ord, n, lo + cnt / 2 + 1)) / 2; }
static void compute(void) {
  double *x, *y, *f; int n; gather(&x, &y, &f, &n); memset(&S, 0, sizeof S);
  S.xmin = S.ymin = 1e300; S.xmax = S.ymax = -1e300; int ord[MAXR];
  for (int i = 0; i < n; i++) { double w = f[i], xi = x[i], yi = y[i]; S.n += (int)w; S.sx += w * xi; S.sx2 += w * xi * xi; S.sx3 += w * xi * xi * xi; S.sx4 += w * xi * xi * xi * xi;
    S.sy += w * yi; S.sy2 += w * yi * yi; S.sxy += w * xi * yi; S.sx2y += w * xi * xi * yi; if (xi < S.xmin) S.xmin = xi; if (xi > S.xmax) S.xmax = xi; if (yi < S.ymin) S.ymin = yi; if (yi > S.ymax) S.ymax = yi; ord[i] = i; }
  for (int i = 1; i < n; i++) { int t = ord[i], j = i - 1; while (j >= 0 && x[ord[j]] > x[t]) { ord[j + 1] = ord[j]; j--; } ord[j + 1] = t; }
  S.mn = S.xmin; S.mx = S.xmax; if (n) { double N = S.n; S.med = wmed(x, f, ord, n, 0, N); double h = floor(N / 2); S.q1 = wmed(x, f, ord, n, 0, h); S.q3 = wmed(x, f, ord, n, N - h, h); }
}
static int reg_fit(int type, double *a, double *b, double *c, double *r) {
  double *x, *y, *f; int n; gather(&x, &y, &f, &n); if (S.n < 2) return E_MATH;
  if (type == R_QUAD) {
    double A[3][4] = { { S.sx4, S.sx3, S.sx2, S.sx2y }, { S.sx3, S.sx2, S.sx, S.sxy }, { S.sx2, S.sx, (double)S.n, S.sy } };
    for (int i = 0; i < 3; i++) { int p = i; for (int j = i + 1; j < 3; j++) if (fabs(A[j][i]) > fabs(A[p][i])) p = j; if (fabs(A[p][i]) < 1e-14) return E_MATH;
      for (int k = 0; k < 4; k++) { double t = A[i][k]; A[i][k] = A[p][k]; A[p][k] = t; } for (int j = 0; j < 3; j++) if (j != i) { double m = A[j][i] / A[i][i]; for (int k = i; k < 4; k++) A[j][k] -= m * A[i][k]; } }
    *c = A[0][3] / A[0][0]; *b = A[1][3] / A[1][1]; *a = A[2][3] / A[2][2]; *r = NAN; return E_OK; }
  double sw = 0, su = 0, sv = 0, suu = 0, svv = 0, suv = 0;
  for (int i = 0; i < n; i++) { double u = x[i], v = y[i], w = f[i];
    if (type == R_LOG || type == R_POW) { if (u <= 0) return E_MATH; u = log(u); } if (type == R_INV) { if (u == 0) return E_MATH; u = 1 / u; }
    if (type == R_EXP || type == R_ABEXP || type == R_POW) { if (v <= 0) return E_MATH; v = log(v); }
    sw += w; su += w * u; sv += w * v; suu += w * u * u; svv += w * v * v; suv += w * u * v; }
  double den = sw * suu - su * su; if (fabs(den) < 1e-300) return E_MATH;
  double B = (sw * suv - su * sv) / den, A = (sv - B * su) / sw;
  double rr = (sw * suv - su * sv) / sqrt(fmax(den * (sw * svv - sv * sv), 1e-300)); if (!isfinite(rr)) rr = NAN;
  *r = rr; *c = 0;
  switch (type) { case R_EXP: *a = exp(A); *b = B; break; case R_ABEXP: *a = exp(A); *b = exp(B); break; case R_POW: *a = exp(A); *b = B; break; default: *a = A; *b = B; }
  return E_OK;
}
static double est_y(double x, double a, double b, double c) {
  switch (regt) { case R_QUAD: return a + b * x + c * x * x; case R_LOG: return a + b * log(x); case R_EXP: return a * exp(b * x); case R_ABEXP: return a * pow(b, x); case R_POW: return a * pow(x, b); case R_INV: return a + b / x; default: return a + b * x; }
}
static int stat_hook(int idx, const jv *arg, jv *o) {
  compute(); double N = S.n, mx = N ? S.sx / N : 0, my = N ? S.sy / N : 0; double a = 0, b = 0, c = 0, r = 0; double v = 0;
  if (idx >= 100 || (idx >= 26 && idx <= 29)) { if (nvar == 2 || idx >= 130) { int e = reg_fit(regt, &a, &b, &c, &r); if (e) return e; } else if (idx >= 26 && idx <= 29) return E_SYNTAX; }
  if (idx >= 30 && idx <= 32) { double t = arg->x, p = norm_cdf(t); v = idx == 30 ? p : idx == 31 ? fabs(p - 0.5) : 1 - p; if (idx == 32 && t < 0) v = p; jv_real(o, v); return E_OK; }
  if (idx >= 100) {
    double x = arg->x; int k = idx - 100;
    if (k == 4) { double sd = N > 1 ? sqrt((S.sx2 - S.sx * S.sx / N) / (N - 1)) : 0; if (sd == 0) return E_MATH; jv_real(o, (x - mx) / sd); return E_OK; }
    if (nvar != 2) return E_SYNTAX;
    if (k == 1) { jv_real(o, est_y(x, a, b, c)); return E_OK; }
    if (k == 0 || k == 2 || k == 3) {
      if (regt == R_QUAD) { if (c == 0) return E_MATH; double D = b * b - 4 * c * (a - x); if (D < 0) return E_MATH; double s = sqrt(D); jv_real(o, k == 3 ? (-b - s) / (2 * c) : (-b + s) / (2 * c)); return E_OK; }
      if (k != 0) return E_SYNTAX;
      switch (regt) { case R_LIN: if (b == 0) return E_MATH; v = (x - a) / b; break; case R_LOG: v = exp((x - a) / b); break; case R_EXP: if (x / a <= 0) return E_MATH; v = log(x / a) / b; break;
        case R_ABEXP: if (x / a <= 0) return E_MATH; v = log(x / a) / log(b); break; case R_POW: v = pow(x / a, 1 / b); break; default: if (x == a) return E_MATH; v = b / (x - a); }
      jv_real(o, v); return E_OK; }
    return E_SYNTAX;
  }
  switch (idx) {
    case 0: v = S.sx; break; case 1: v = S.sx2; break; case 2: v = S.sy; break; case 3: v = S.sy2; break; case 4: v = S.sxy; break; case 5: v = S.sx3; break; case 6: v = S.sx2y; break; case 7: v = S.sx4; break;
    case 8: v = mx; break; case 9: v = N ? S.sx2 / N - mx * mx : 0; break; case 10: v = sqrt(fmax(0, N ? S.sx2 / N - mx * mx : 0)); break; case 11: v = N > 1 ? (S.sx2 - S.sx * S.sx / N) / (N - 1) : 0; break;
    case 12: v = sqrt(fmax(0, N > 1 ? (S.sx2 - S.sx * S.sx / N) / (N - 1) : 0)); break; case 13: v = N; break; case 14: v = my; break; case 15: v = N ? S.sy2 / N - my * my : 0; break;
    case 16: v = sqrt(fmax(0, N ? S.sy2 / N - my * my : 0)); break; case 17: v = N > 1 ? (S.sy2 - S.sy * S.sy / N) / (N - 1) : 0; break; case 18: v = sqrt(fmax(0, N > 1 ? (S.sy2 - S.sy * S.sy / N) / (N - 1) : 0)); break;
    case 19: v = S.mn; break; case 20: v = S.q1; break; case 21: v = S.med; break; case 22: v = S.q3; break; case 23: v = S.mx; break; case 24: v = S.ymin; break; case 25: v = S.ymax; break;
    case 26: v = a; break; case 27: v = b; break; case 28: v = c; break; case 29: v = r; break; default: return E_SYNTAX; }
  jv_nice(o, v); if (o->ex && fabs(o->x - v) > 1e-9 * (fabs(v) + 1)) jv_real(o, v); return E_OK;
}
static void add(const char *lab, int idx) { jv v; if (stat_hook(idx, NULL, &v)) return; snprintf(L[nL].label, sizeof L[nL].label, "%s =", jy_stat_name(idx)); L[nL].val = v.x; L[nL].text[0] = 0; nL++; }
static void build_list(int kind) {
  nL = 0; compute(); topL = selL = 0;
  if (kind == 1) { static const int ix[] = { 8, 0, 1, 10, 12, 13, 19, 20, 21, 22, 23 }; for (int i = 0; i < 11; i++) add("", ix[i]); }
  else if (kind == 2) { static const int ix[] = { 8, 0, 1, 10, 12, 13, 14, 2, 3, 16, 18, 4, 5, 6, 7, 19, 23, 24, 25 }; for (int i = 0; i < 19; i++) add("", ix[i]); }
  else { int ix[4] = { 26, 27, 28, 29 }; for (int i = 0; i < 4; i++) { if (regt == R_QUAD && i == 3) continue; if (regt != R_QUAD && i == 2) continue; add("", ix[i]); } }
}
static const char *const RN[] = { "Linear Reg", "Quad Reg", "Log Reg", "e^ Reg", "ab^ Reg", "Power Reg", "Inv Reg" };
static menuitem REGM[7], MENU1[2], MENU2[3], TYPEM[2], TOOLM[6];
static void reg_menu(int base) { for (int i = 0; i < 7; i++) REGM[i] = (menuitem){ RN[i], base + i, 0, 0 }; ui_menu_open("Regression", REGM, 7, 0); }
static void open_type(void) { TYPEM[0] = (menuitem){ "1-Variable", M_1VAR, 0, 0 }; TYPEM[1] = (menuitem){ "2-Variable", M_2VAR, 0, 0 }; ui_menu_open("Stat Type", TYPEM, 2, 0); }
static void s_enter(void) { jy_stat_hook = stat_hook; st = ST_NONE; open_type(); }
static void start_edit(int nv) { nvar = nv; freq = 0; for (int i = 0; i < MAXR * 3; i++) D[i] = NAN; grid_init(&G, D, cols(), MAXR, 0, nv == 1 ? H1 : H2); st = ST_EDIT; }
static void reconf(void) { /* toggle frequency keeping data */
  double old[MAXR * 3]; int oc = cols(); memcpy(old, D, sizeof old); int rows = G.rows; freq = !freq; int nc = cols();
  for (int i = 0; i < MAXR * 3; i++) D[i] = NAN;
  for (int r = 0; r < rows; r++) { for (int c = 0; c < nvar; c++) D[r * nc + c] = old[r * oc + c]; if (freq) D[r * nc + nc - 1] = 1; }
  static const char *h1f[] = { "x", "Freq" }, *h2f[] = { "x", "y", "Freq" }, *h1[] = { "x" }, *h2[] = { "x", "y" };
  grid_init(&G, D, nc, MAXR, rows, freq ? (nvar == 1 ? h1f : h2f) : (nvar == 1 ? h1 : h2));
}
static void s_key(int k) {
  if (st == ST_NONE) { if (k == JK_OK || k == JK_EXE) open_type(); return; }
  if (st == ST_EDIT) {
    if (k == JK_OK && !G.in.ed.n) { if (nvar == 1) { MENU1[0] = (menuitem){ "1-Var Results", M_RES1, 0, 0 }; MENU1[1] = (menuitem){ "Statistics Calc", M_CALC, 0, 0 }; ui_menu_open("Statistics", MENU1, 2, 0); }
      else { MENU2[0] = (menuitem){ "2-Var Results", M_RES2, 0, 0 }; MENU2[1] = (menuitem){ "Reg Results", M_REGRES, 0, 0 }; MENU2[2] = (menuitem){ "Statistics Calc", M_CALC, 0, 0 }; ui_menu_open("Statistics", MENU2, 3, 0); } return; }
    grid_key(&G, k); return; }
  if (st == ST_RES) {
    if (k == JK_UP && selL > 0) selL--; else if (k == JK_DOWN && selL + 1 < nL) selL++; else if (k == JK_AC || k == JK_BACK || k == JK_OK) st = ST_EDIT;
    if (selL < topL) topL = selL; if (selL >= topL + 4) topL = selL - 3; return; }
  if (st == ST_CALC) { g_cs = &SC; if (k == JK_AC && SC.ed.n == 0 && !SC.shown) { st = ST_EDIT; return; } cs_key(&SC, k); }
}
static void s_draw(void) {
  if (st == ST_NONE) gfx_text(&jy_fontL, 4, 24, "Statistics: [OK]", 2);
  else if (st == ST_EDIT) grid_draw(&G, 8);
  else if (st == ST_RES) list_draw(L, nL, topL, selL);
  else cs_draw(&SC);
}
static int s_menu(int id) {
  switch (id) {
    case M_1VAR: start_edit(1); return 0; case M_2VAR: start_edit(2); return 0;
    case M_RES1: compute(); build_list(1); st = ST_RES; return 0; case M_RES2: build_list(2); st = ST_RES; return 0;
    case M_REGRES: reg_for_calc = 0; ui_menu_close(); reg_menu(M_REG); return 1;
    case M_CALC: if (nvar == 2) { reg_for_calc = 1; ui_menu_close(); reg_menu(M_REG); return 1; } cs_init(&SC, 0); g_cs = &SC; st = ST_CALC; return 0;
    case M_FREQ: reconf(); return 0; case M_INS: grid_insert_row(&G); return 0; case M_DELALL: grid_clear(&G); return 0; case M_TYPE: ui_menu_close(); open_type(); return 1;
    case M_BACKEDIT: st = ST_EDIT; return 0;
    case M_SORTA: case M_SORTD: { int c = cols(), n = G.rows; for (int i = 1; i < n; i++) { double row[3]; memcpy(row, &D[i * c], c * sizeof(double)); int j = i - 1;
        while (j >= 0 && (id == M_SORTA ? D[j * c] > row[0] : D[j * c] < row[0])) { memcpy(&D[(j + 1) * c], &D[j * c], c * sizeof(double)); j--; } memcpy(&D[(j + 1) * c], row, c * sizeof(double)); } return 0; }
  }
  if (id >= M_REG && id < M_REG + 7) { regt = id - M_REG; if (reg_for_calc) { cs_init(&SC, 0); g_cs = &SC; st = ST_CALC; } else { build_list(3); st = ST_RES; } return 0; }
  return 0;
}
static void s_tools(void) {
  if (st == ST_EDIT) { TOOLM[0] = (menuitem){ freq ? "Frequency: Off" : "Frequency: On", M_FREQ, 0, 0 }; TOOLM[1] = (menuitem){ "Insert Row", M_INS, 0, 0 }; TOOLM[2] = (menuitem){ "Delete All", M_DELALL, 0, 0 }; TOOLM[3] = (menuitem){ "Change Type", M_TYPE, 0, 0 }; TOOLM[4] = (menuitem){ "Sort x Ascending", M_SORTA, 0, 0 }; TOOLM[5] = (menuitem){ "Sort x Descending", M_SORTD, 0, 0 }; ui_open_tools(TOOLM, 6); }
  else if (st == ST_CALC) { TOOLM[0] = (menuitem){ "Stat Editor", M_BACKEDIT, 0, 0 }; ui_open_tools(TOOLM, 1); }
}
#define SI(l, i) { l, 0x10000 | (TK_STAT0 + (i)), 0, 0 }
static const menuitem C_SUM[] = { SI("\xce\xa3x", 0), SI("\xce\xa3x\xc2\xb2", 1), SI("\xce\xa3y", 2), SI("\xce\xa3y\xc2\xb2", 3), SI("\xce\xa3xy", 4), SI("\xce\xa3x\xc2\xb3", 5), SI("\xce\xa3x\xc2\xb2y", 6), SI("\xce\xa3x\xe2\x81\xb4", 7) };
static const menuitem C_MEAN[] = { SI("x\xc2\xaf", 8), SI("\xcf\x83\xc2\xb2x", 9), SI("\xcf\x83x", 10), SI("s\xc2\xb2x", 11), SI("sx", 12), SI("n", 13), SI("y\xc2\xaf", 14), SI("\xcf\x83\xc2\xb2y", 15), SI("\xcf\x83y", 16), SI("s\xc2\xb2y", 17), SI("sy", 18) };
static const menuitem C_MIN[] = { SI("minX", 19), SI("Q1", 20), SI("Med", 21), SI("Q3", 22), SI("maxX", 23), SI("minY", 24), SI("maxY", 25) };
static const menuitem C_REG[] = { SI("a", 26), SI("b", 27), SI("c", 28), SI("r", 29), SI("x\xcb\x86", 48), SI("y\xcb\x86", 49), SI("x\xcb\x86" "1", 50), SI("x\xcb\x86" "2", 51) };
static const menuitem C_ND[] = { SI("P(", 30), SI("Q(", 31), SI("R(", 32), SI("\xe2\x96\xb6t", 52) };
static const menuitem C_ALL[] = { { "Summation", 0, C_SUM, 8 }, { "Mean/SD", 0, C_MEAN, 11 }, { "Min/Max/Quartile", 0, C_MIN, 7 }, { "Regression", 0, C_REG, 8 }, { "Norm Dist", 0, C_ND, 4 } };
static void s_catalog(void) { if (st == ST_CALC) ui_open_catalog(&SC, C_ALL, 5); }
const appvt app_stat = { s_enter, s_key, s_draw, s_menu, s_tools, s_catalog };
