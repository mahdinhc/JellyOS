/* Graph (2D) and Graph 3D apps. Functions are evaluated in radians.
   2D: four functions Y1..Y4 (Y1 = f(x), Y2 = g(x) are shared with Calculate), function / parametric / polar modes,
   trace, pan, zoom presets and a window editor, root / y-intercept / min / max / intersect / slope / curvature /
   integral (shaded) / tangent line / table, derivative overlay, grid and axis labels. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* =============================== 2D graph =============================== */
enum { GT_FUNC, GT_PARAM, GT_POLAR };
static double gx0 = -6, gx1 = 6, gy0 = -3, gy1 = 3, cur_x = 0, mark_x, tmin = 0, tmax = 6.283185307179586, sh_a, sh_b, tan_x;
static int gsel, pan, has_mark, gtype, gon[4] = { 1, 1, 1, 1 }, gridon = 1, labon, dshow, shade, tangent, tbl, tbl_top, gdef, wstep;
static char gst[44]; static tok Y3t[TK_MAXLEN], Y4t[TK_MAXLEN]; static uint8_t Y3n, Y4n; static double tbl_x0, tbl_dx = 1;
enum { G_TRACE = 0x5b000, G_ROOT, G_ISECT, G_MIN, G_MAX, G_DYDX, G_INT, G_ZIN, G_ZOUT, G_STD, G_FIT, G_DEF0 = 0x5b020, G_TOG0 = 0x5b030,
  G_YINT = 0x5b040, G_D2, G_TANG, G_TABLE, G_SQUARE, G_TRIG, G_WINDOW, G_GOTO, G_TYPE, G_TRANGE, G_GRID, G_LABELS, G_DERIV, G_RESET, G_TYPEPICK = 0x5b200 };
static const char *const GTN[3] = { "y = f(x)", "Parametric x(t), y(t)", "Polar r(\xce\xb8)" };
static const tok *ytok(int w, int *n) { switch (w) { case 0: *n = M.fxn; return M.fx; case 1: *n = M.gxn; return M.gx; case 2: *n = Y3n; return Y3t; default: *n = Y4n; return Y4t; } }
static int yhas(int w) { int n; ytok(w, &n); return n > 0; }
static int yvis(int w) { return gon[w] && yhas(w); }
static double fcur(int w, double x) { int n; const tok *t = ytok(w, &n); return xfev(t, n, x, 0, 0); }
static double fdiff(double x) { int b = gsel; for (int k = 1; k <= 4; k++) { int w = (gsel + k) % 4; if (yvis(w)) { b = w; break; } } return fcur(gsel, x) - fcur(b, x); }
static void gdef_cb(const tok *t, int n) { tok *d = gdef == 0 ? M.fx : gdef == 1 ? M.gx : gdef == 2 ? Y3t : Y4t; memcpy(d, t, n * sizeof(tok)); uint8_t *c = gdef == 0 ? &M.fxn : gdef == 1 ? &M.gxn : gdef == 2 ? &Y3n : &Y4n; *c = (uint8_t)n; gon[gdef] = 1; }
static void norm_sel(void) { if (yvis(gsel)) return; for (int w = 0; w < 4; w++) if (yvis(w)) { gsel = w; return; } }
static void g_enter(void) { g_xtick = NULL; tbl = 0; if (!M.fxn && !M.gxn) M.fxn = (uint8_t)jy_text_to_toks("x^2-4x+1", M.fx, TK_MAXLEN); gst[0] = 0; norm_sel(); }
static double ptx(double t) { return fcur(0, t); } static double pty(double t) { return fcur(1, t); }
/* value of curve point for the current type at parameter u (x for functions) */
static void curve_pt(int w, double u, double *X, double *Y) {
  if (gtype == GT_FUNC) { *X = u; *Y = fcur(w, u); }
  else if (gtype == GT_PARAM) { *X = ptx(u); *Y = pty(u); }
  else { double r = fcur(w, u); *X = r * cos(u); *Y = r * sin(u); }
}
static void g_fit(void) {
  double lo = 1e300, hi = -1e300;
  if (gtype == GT_FUNC) { for (int i = 0; i < 192; i++) { double x = gx0 + (gx1 - gx0) * i / 191; for (int w = 0; w < 4; w++) if (yvis(w)) { double y = fcur(w, x); if (isfinite(y) && fabs(y) < 1e9) { if (y < lo) lo = y; if (y > hi) hi = y; } } } }
  else { double xl = 1e300, xh = -1e300; for (int i = 0; i <= 300; i++) for (int w = 0; w < (gtype == GT_POLAR ? 4 : 1); w++) if (gtype == GT_PARAM || yvis(w)) { double X, Y; curve_pt(w, tmin + (tmax - tmin) * i / 300, &X, &Y); if (isfinite(X + Y)) { if (Y < lo) lo = Y; if (Y > hi) hi = Y; if (X < xl) xl = X; if (X > xh) xh = X; } }
    if (xl < xh) { double m = (xh - xl) * .1 + 1e-9; gx0 = xl - m; gx1 = xh + m; } }
  if (lo > hi) return; if (hi - lo < 1e-9) { lo -= 1; hi += 1; } double m = (hi - lo) * 0.1; gy0 = lo - m; gy1 = hi + m;
}
static double root_near(double (*F)(double), double x0, int *ok) {
  double w = gx1 - gx0, st = w / 600; *ok = 0;
  for (int k = 1; k <= 600; k++) for (int sg = -1; sg <= 1; sg += 2) { double a = x0 + sg * (k - 1) * st, b = x0 + sg * k * st, fa = F(a), fb = F(b);
    if (isfinite(fa) && isfinite(fb) && fa * fb <= 0 && fabs(fa - fb) < 1e6) { for (int i = 0; i < 80; i++) { double m = 0.5 * (a + b), fm = F(m); if (fa * fm <= 0) { b = m; } else { a = m; fa = fm; } } *ok = 1; return 0.5 * (a + b); } }
  return 0; }
static double fsel_f(double x) { return fcur(gsel, x); }
static double neg_f(double x) { return -fcur(gsel, x); }
static double d1(double x) { double h = (gx1 - gx0) * 1e-5; return (fcur(gsel, x + h) - fcur(gsel, x - h)) / (2 * h); }
static double d2(double x) { double h = (gx1 - gx0) * 1e-3; return (fcur(gsel, x + h) - 2 * fcur(gsel, x) + fcur(gsel, x - h)) / (h * h); }
static double extremum(double (*F)(double), double x0, int *ok) {   /* nearest local maximum of F in the window */
  double w = gx1 - gx0; int N = 400; double best = 0, bd = 1e300; *ok = 0;
  for (int i = 1; i < N; i++) { double x = gx0 + w * i / N, a = F(x - w / N), b = F(x), c = F(x + w / N);
    if (isfinite(a + b + c) && b >= a && b >= c && (b > a || b > c)) { double d = fabs(x - x0); if (d < bd) { bd = d; best = x; *ok = 1; } } }
  if (!*ok) return 0; double lo = best - w / N, hi = best + w / N;
  for (int i = 0; i < 100; i++) { double m1 = lo + (hi - lo) / 3, m2 = hi - (hi - lo) / 3; if (F(m1) < F(m2)) lo = m1; else hi = m2; } return 0.5 * (lo + hi); }
static double integ(double a, double b) { int n = 2000; double h = (b - a) / n, s = fcur(gsel, a) + fcur(gsel, b); for (int i = 1; i < n; i++) s += fcur(gsel, a + i * h) * (i & 1 ? 4 : 2); return s * h / 3; }
static void g_status(void) {
  if (gtype == GT_FUNC) { double y = fcur(gsel, cur_x); snprintf(gst, sizeof gst, "Y%d x=%.5g y=%.5g", gsel + 1, cur_x, y); }
  else { double X, Y; curve_pt(gsel, cur_x, &X, &Y); snprintf(gst, sizeof gst, "t=%.4g x=%.4g y=%.4g", cur_x, X, Y); }
}
static void ask_window(void);
static void win_cb(const tok *t, int n) { jv v; if (ui_pick_value(t, n, &v) || v.t != V_REAL) { ui_error(E_ARG, 0); return; }
  static double w[4]; w[wstep] = v.x; if (wstep < 3) { wstep++; ask_window(); return; }
  if (w[0] >= w[1] || w[2] >= w[3]) { ui_error(E_ARG, 0); return; } gx0 = w[0]; gx1 = w[1]; gy0 = w[2]; gy1 = w[3]; }
static void ask_window(void) { static const char *L[4] = { "Xmin =", "Xmax =", "Ymin =", "Ymax =" }; ui_input(L[wstep], NULL, 0, win_cb, 0); }
static void goto_cb(const tok *t, int n) { jv v; if (ui_pick_value(t, n, &v) || v.t != V_REAL) { ui_error(E_ARG, 0); return; } cur_x = v.x; if (gtype == GT_FUNC) { double w = gx1 - gx0; if (cur_x < gx0 || cur_x > gx1) { gx0 = cur_x - w / 2; gx1 = cur_x + w / 2; } } pan = 0; g_status(); }
static void trange_cb(const tok *t, int n) { static int step; static double a; jv v; if (ui_pick_value(t, n, &v) || v.t != V_REAL) { ui_error(E_ARG, 0); step = 0; return; }
  if (!step) { a = v.x; step = 1; ui_input("t max =", NULL, 0, trange_cb, 0); } else { step = 0; if (v.x > a) { tmin = a; tmax = v.x; } else ui_error(E_ARG, 0); } }
static menuitem ANA[10], ZM[8], FNM[16], OPM[5], TOPM[5]; static char FNL[8][14];
static int fn_only(void) { if (gtype != GT_FUNC) { ui_message("Function mode only", "Type: y = f(x)"); return 1; } return 0; }
static int g_menu(int id) {
  int ok; double x;
  if (id >= G_DEF0 && id < G_DEF0 + 4) { gdef = id - G_DEF0; static const char *L[4] = { "Y1 =", "Y2 =", "Y3 =", "Y4 =" }; int n; const tok *t = ytok(gdef, &n); ui_input(gtype == GT_PARAM && gdef < 2 ? (gdef ? "y(t) =" : "x(t) =") : gtype == GT_POLAR && gdef < 4 ? "r(\xce\xb8) =" : L[gdef], t, n, gdef_cb, 0); return 1; }
  if (id >= G_TOG0 && id < G_TOG0 + 4) { gon[id - G_TOG0] ^= 1; norm_sel(); return 0; }
  switch (id) {
    case G_TRACE: pan = !pan; return 0;
    case G_ROOT: if (fn_only()) return 1; x = root_near(fsel_f, cur_x, &ok); if (!ok) { ui_message("No root in view", ""); return 1; } cur_x = x; snprintf(gst, sizeof gst, "Root x=%.8g", x); return 0;
    case G_YINT: if (fn_only()) return 1; cur_x = 0; { double y = fcur(gsel, 0); if (!isfinite(y)) { ui_message("Undefined at x=0", ""); return 1; } snprintf(gst, sizeof gst, "Y-int (0, %.8g)", y); } return 0;
    case G_ISECT: if (fn_only()) return 1; { int n = 0; for (int w = 0; w < 4; w++) n += yvis(w); if (n < 2) { ui_message("Need two functions", "Define and show Y1..Y4"); return 1; } }
      x = root_near(fdiff, cur_x, &ok); if (!ok) { ui_message("No intersection", ""); return 1; } cur_x = x; snprintf(gst, sizeof gst, "Isect x=%.6g y=%.6g", x, fcur(gsel, x)); return 0;
    case G_MAX: if (fn_only()) return 1; x = extremum(fsel_f, cur_x, &ok); if (!ok) { ui_message("No maximum in view", ""); return 1; } cur_x = x; snprintf(gst, sizeof gst, "Max x=%.6g y=%.6g", x, fcur(gsel, x)); return 0;
    case G_MIN: if (fn_only()) return 1; x = extremum(neg_f, cur_x, &ok); if (!ok) { ui_message("No minimum in view", ""); return 1; } cur_x = x; snprintf(gst, sizeof gst, "Min x=%.6g y=%.6g", x, fcur(gsel, x)); return 0;
    case G_DYDX: if (fn_only()) return 1; snprintf(gst, sizeof gst, "dy/dx=%.8g at x=%.4g", d1(cur_x), cur_x); return 0;
    case G_D2: if (fn_only()) return 1; snprintf(gst, sizeof gst, "d2y/dx2=%.6g at x=%.4g", d2(cur_x), cur_x); return 0;
    case G_INT: if (fn_only()) return 1; if (!has_mark) { has_mark = 1; mark_x = cur_x; shade = 0; snprintf(gst, sizeof gst, "Lower limit a=%.5g set", mark_x); } else { has_mark = 0; sh_a = mark_x; sh_b = cur_x; shade = 1; snprintf(gst, sizeof gst, "Int %.4g..%.4g = %.8g", mark_x, cur_x, integ(mark_x, cur_x)); } return 0;
    case G_TANG: if (fn_only()) return 1; tangent = !tangent; tan_x = cur_x; if (tangent) { double m = d1(cur_x), y = fcur(gsel, cur_x); snprintf(gst, sizeof gst, "y=%.5g*x%+.5g", m, y - m * cur_x); } return 0;
    case G_TABLE: if (fn_only()) return 1; tbl = 1; tbl_x0 = cur_x; tbl_dx = (gx1 - gx0) / 12; tbl_dx = pow(10, floor(log10(tbl_dx))) * (tbl_dx / pow(10, floor(log10(tbl_dx))) < 2 ? 1 : tbl_dx / pow(10, floor(log10(tbl_dx))) < 5 ? 2 : 5); return 0;
    case G_ZIN: { double c = 0.5 * (gx0 + gx1), w = (gx1 - gx0) / 4; gx0 = c - w; gx1 = c + w; c = 0.5 * (gy0 + gy1); w = (gy1 - gy0) / 4; gy0 = c - w; gy1 = c + w; return 0; }
    case G_ZOUT: { double c = 0.5 * (gx0 + gx1), w = (gx1 - gx0); gx0 = c - w; gx1 = c + w; c = 0.5 * (gy0 + gy1); w = (gy1 - gy0); gy0 = c - w; gy1 = c + w; return 0; }
    case G_STD: gx0 = -6; gx1 = 6; gy0 = -3; gy1 = 3; return 0;
    case G_SQUARE: { double cx = 0.5 * (gx0 + gx1), cy = 0.5 * (gy0 + gy1), w = (gx1 - gx0) * 47.0 / 191.0; gy0 = cy - w / 2; gy1 = cy + w / 2; (void)cx; return 0; }
    case G_TRIG: gx0 = -6.2831853; gx1 = 6.2831853; gy0 = -1.9; gy1 = 1.9; return 0;
    case G_FIT: g_fit(); return 0;
    case G_WINDOW: wstep = 0; ask_window(); return 1;
    case G_GOTO: ui_input(gtype == GT_FUNC ? "Go to x =" : "Go to t =", NULL, 0, goto_cb, 0); return 1;
    case G_TYPE: { static const char *L[3]; for (int i = 0; i < 3; i++) L[i] = GTN[i]; ui_list_pick("Graph Type", L, 3, gtype, G_TYPEPICK); return 1; }
    case G_TYPEPICK: gtype = ui_picked(); shade = tangent = has_mark = 0; cur_x = gtype == GT_FUNC ? 0 : tmin; gst[0] = 0; if (gtype != GT_FUNC) { g_fit(); } ui_menu_close(); return 1;
    case G_TRANGE: ui_input("t min =", NULL, 0, trange_cb, 0); return 1;
    case G_GRID: gridon = !gridon; return 0; case G_LABELS: labon = !labon; return 0; case G_DERIV: if (fn_only()) return 1; dshow = !dshow; return 0;
    case G_RESET: gx0 = -6; gx1 = 6; gy0 = -3; gy1 = 3; shade = tangent = has_mark = dshow = 0; gtype = GT_FUNC; for (int i = 0; i < 4; i++) gon[i] = 1; gst[0] = 0; return 0;
  }
  return 0;
}
static void g_tools(void) {
  static const struct { const char *l; int id; } A[] = { { "Root", G_ROOT }, { "Y-Intercept", G_YINT }, { "Minimum", G_MIN }, { "Maximum", G_MAX }, { "Intersect", G_ISECT }, { "dy/dx", G_DYDX }, { "d2y/dx2", G_D2 }, { "Integral (a..x)", G_INT }, { "Tangent line", G_TANG }, { "Table of values", G_TABLE } };
  static const struct { const char *l; int id; } Z[] = { { "Zoom In", G_ZIN }, { "Zoom Out", G_ZOUT }, { "Standard View", G_STD }, { "Trig View", G_TRIG }, { "Square View", G_SQUARE }, { "Fit Height", G_FIT }, { "Set Window", G_WINDOW }, { "Go to x / t", G_GOTO } };
  for (int i = 0; i < 10; i++) ANA[i] = (menuitem){ A[i].l, A[i].id, 0, 0 };
  for (int i = 0; i < 8; i++) ZM[i] = (menuitem){ Z[i].l, Z[i].id, 0, 0 };
  int n = 0; static const char *D[4] = { "Define Y1", "Define Y2", "Define Y3", "Define Y4" };
  for (int i = 0; i < 4; i++) FNM[n++] = (menuitem){ D[i], G_DEF0 + i, 0, 0 };
  for (int i = 0; i < 4; i++) { snprintf(FNL[i], sizeof FNL[i], "Y%d: %s", i + 1, gon[i] ? "On" : "Off"); FNM[n++] = (menuitem){ FNL[i], G_TOG0 + i, 0, 0 }; }
  FNM[n++] = (menuitem){ "Graph Type", G_TYPE, 0, 0 }; FNM[n++] = (menuitem){ "t / \xce\xb8 range", G_TRANGE, 0, 0 };
  static char gl[16], ll[16], dl[16]; snprintf(gl, sizeof gl, "Grid: %s", gridon ? "On" : "Off"); snprintf(ll, sizeof ll, "Labels: %s", labon ? "On" : "Off"); snprintf(dl, sizeof dl, "f' curve: %s", dshow ? "On" : "Off");
  OPM[0] = (menuitem){ gl, G_GRID, 0, 0 }; OPM[1] = (menuitem){ ll, G_LABELS, 0, 0 }; OPM[2] = (menuitem){ dl, G_DERIV, 0, 0 }; OPM[3] = (menuitem){ "Reset graph", G_RESET, 0, 0 };
  TOPM[0] = (menuitem){ pan ? "Mode: Pan" : "Mode: Trace", G_TRACE, 0, 0 }; TOPM[1] = (menuitem){ "Analysis", 0, ANA, 10 }; TOPM[2] = (menuitem){ "Zoom / Window", 0, ZM, 8 }; TOPM[3] = (menuitem){ "Functions", 0, FNM, n }; TOPM[4] = (menuitem){ "Options", 0, OPM, 4 };
  ui_open_tools(TOPM, 5);
}
static void step_sel(int dir) { for (int k = 1; k <= 4; k++) { int w = (gsel + dir * k + 8) % 4; if (yvis(w)) { gsel = w; return; } } }
static void g_key(int k) {
  double w = gx1 - gx0, hgt = gy1 - gy0;
  if (tbl) { if (k == JK_UP) tbl_x0 -= tbl_dx; else if (k == JK_DOWN) tbl_x0 += tbl_dx; else if (k == JK_LEFT) tbl_dx /= 2; else if (k == JK_RIGHT) tbl_dx *= 2; else if (k == JK_AC || k == JK_BACK || k == JK_OK || k == JK_EXE) { tbl = 0; cur_x = tbl_x0; g_status(); } return; }
  if (k == JK_OK) { pan = !pan; return; }
  if (k == JK_EXE) { g_menu(G_GOTO); return; }
  if (k == JK_ADD) { g_menu(G_ZIN); return; } if (k == JK_SUB) { g_menu(G_ZOUT); return; }
  if (k == JK_AC) { gst[0] = 0; has_mark = 0; shade = 0; tangent = 0; return; }
  if (pan) { if (k == JK_LEFT) { gx0 -= w / 8; gx1 -= w / 8; } if (k == JK_RIGHT) { gx0 += w / 8; gx1 += w / 8; } if (k == JK_UP) { gy0 += hgt / 8; gy1 += hgt / 8; } if (k == JK_DOWN) { gy0 -= hgt / 8; gy1 -= hgt / 8; } }
  else {
    double stp = gtype == GT_FUNC ? w / 191 : (tmax - tmin) / 240;
    if (k == JK_LEFT) cur_x -= stp; if (k == JK_RIGHT) cur_x += stp;
    if (k == JK_UP) step_sel(-1); if (k == JK_DOWN) step_sel(1);
    if (gtype == GT_FUNC) { if (cur_x < gx0) { gx0 -= w / 4; gx1 -= w / 4; } if (cur_x > gx1) { gx0 += w / 4; gx1 += w / 4; } }
    else { if (cur_x < tmin) cur_x = tmin; if (cur_x > tmax) cur_x = tmax; }
    if (k == JK_LEFT || k == JK_RIGHT || k == JK_UP || k == JK_DOWN) g_status();
  }
}
static int PX(double x) { return (int)lround((x - gx0) / (gx1 - gx0) * 191); }
static int PY(double y) { return 8 + (int)lround((gy1 - y) / (gy1 - gy0) * 47); }
static double nice_step(double span) { double s = span / 8, p = pow(10, floor(log10(s))), m = s / p; return (m < 1.5 ? 1 : m < 3.5 ? 2 : m < 7.5 ? 5 : 10) * p; }
static void lab(int x, int y, double v) { char b[16]; snprintf(b, sizeof b, "%.4g", v); gfx_text(&jy_fontS, x, y, b, 1); }
static void draw_table(void) {
  gfx_text(&jy_fontM, 3, 9, "x", 2); char h[16]; snprintf(h, sizeof h, "Y%d", gsel + 1); gfx_text(&jy_fontM, 100, 9, h, 2); gfx_hline(0, 191, 17, 1);
  for (int r = 0; r < 4; r++) { double x = tbl_x0 + r * tbl_dx, y = fcur(gsel, x); char b[24]; snprintf(b, sizeof b, "%.8g", x); gfx_text(&jy_fontM, 3, 19 + r * 9, b, 2);
    if (isfinite(y)) snprintf(b, sizeof b, "%.8g", y); else snprintf(b, sizeof b, "undef"); gfx_text(&jy_fontM, 100, 19 + r * 9, b, 2); }
  g_xtitle = "Table"; gfx_hline(0, 191, 56, 1); gfx_text(&jy_fontS, 2, 57, "UP/DOWN scroll  L/R step  EXE back", 2);
}
static void g_draw(void) {
  if (tbl) { draw_table(); return; }
  norm_sel(); g_xtitle = pan ? "Graph: pan" : gtype == GT_FUNC ? "Graph: trace" : gtype == GT_PARAM ? "Param" : "Polar";
  gfx_clip(0, 8, 191, 55);
  double sx = nice_step(gx1 - gx0), sy = nice_step(gy1 - gy0);
  if (gridon) { for (double x = ceil(gx0 / sx) * sx; x <= gx1; x += sx) { int p = PX(x); for (int y = 8; y < 56; y += 4) gfx_px(p, y, 1); }
    for (double y = ceil(gy0 / sy) * sy; y <= gy1; y += sy) { int p = PY(y); for (int x = 0; x < 192; x += 4) gfx_px(x, p, 1); } }
  if (gx0 <= 0 && gx1 >= 0) gfx_vline(PX(0), 8, 55, 2); if (gy0 <= 0 && gy1 >= 0) gfx_hline(0, 191, PY(0), 2);
  if (labon) { int ay = gy0 <= 0 && gy1 >= 0 ? PY(0) + 1 : 48, ax = gx0 <= 0 && gx1 >= 0 ? PX(0) + 2 : 1; if (ay > 48) ay = 48; if (ay < 9) ay = 9; if (ax > 168) ax = 168;
    int k = 0; for (double x = ceil(gx0 / sx) * sx; x <= gx1; x += sx, k++) if (fabs(x) > sx / 2 && (k & 1) == 0) lab(PX(x) + 1, ay, x);
    k = 0; for (double y = ceil(gy0 / sy) * sy; y <= gy1; y += sy, k++) if (fabs(y) > sy / 2 && (k & 1) == 0) lab(ax, PY(y) - 3, y); }
  if (gtype == GT_FUNC) {
    if (shade && yhas(gsel)) { double a = sh_a < sh_b ? sh_a : sh_b, b = sh_a < sh_b ? sh_b : sh_a; for (int i = 0; i < 192; i += 2) { double x = gx0 + (gx1 - gx0) * i / 191; if (x < a || x > b) continue; double y = fcur(gsel, x); if (!isfinite(y)) continue; int y0 = PY(0), y1 = PY(y); gfx_vline(i, y0, y1, 1); } }
    for (int w = 0; w < 4; w++) if (yvis(w)) { int px = 0, py = 0, have = 0;
      for (int i = 0; i < 192; i++) { double y = fcur(w, gx0 + (gx1 - gx0) * i / 191); if (!isfinite(y) || fabs(y) > 1e7) { have = 0; continue; } int yy = PY(y);
        if (have && abs(yy - py) < 90) gfx_line(px, py, i, yy, 2); else gfx_px(i, yy, 2); px = i; py = yy; have = 1; if (w & 1) gfx_px(i, yy + 1, 2); } }
    if (dshow && yhas(gsel)) for (int i = 0; i < 192; i++) { double x = gx0 + (gx1 - gx0) * i / 191, h = (gx1 - gx0) * 1e-4, d = (fcur(gsel, x + h) - fcur(gsel, x - h)) / (2 * h); if (isfinite(d) && fabs(d) < 1e6 && (i & 1)) gfx_px(i, PY(d), 2); }
    if (tangent && yhas(gsel)) { double m = d1(tan_x), y = fcur(gsel, tan_x); if (isfinite(m + y)) gfx_line(PX(gx0), PY(y + m * (gx0 - tan_x)), PX(gx1), PY(y + m * (gx1 - tan_x)), 1); }
    if (has_mark) gfx_vline(PX(mark_x), 8, 55, 1);
  } else {
    int nw = gtype == GT_PARAM ? 1 : 4;
    for (int w = 0; w < nw; w++) if (gtype == GT_PARAM || yvis(w)) { int px = 0, py = 0, have = 0;
      for (int i = 0; i <= 400; i++) { double X, Y; curve_pt(w, tmin + (tmax - tmin) * i / 400, &X, &Y); if (!isfinite(X + Y) || fabs(X) > 1e7 || fabs(Y) > 1e7) { have = 0; continue; } int xx = PX(X), yy = PY(Y);
        if (have && abs(xx - px) < 200 && abs(yy - py) < 200) gfx_line(px, py, xx, yy, 2); px = xx; py = yy; have = 1; } }
  }
  if (!pan && (gtype != GT_FUNC || yhas(gsel))) { double X, Y; curve_pt(gsel, cur_x, &X, &Y); if (isfinite(X + Y)) { int cx = PX(X), cy = PY(Y); if (cy >= 8 && cy <= 55) { gfx_hline(cx - 4, cx + 4, cy, 2); gfx_vline(cx, cy - 4, cy + 4, 2); } } }
  gfx_noclip(); gfx_hline(0, 191, 56, 1);
  if (!gst[0] && !pan) g_status();
  gfx_text(&jy_fontS, 2, 57, pan ? "arrows: pan   OK: trace   EXE: go to" : gst, 2);
}
const appvt app_graph = { g_enter, g_key, g_draw, g_menu, g_tools, NULL };

/* =============================== 3D graph =============================== */
enum { M_SURF, M_CURVE, M_PSURF, M_FIELD, M_IMPL, M_SPHER, M_NMODE };
enum { D_MODE = 0x5c000, D_E1 = 0x5c010, D_E2, D_E3, D_TRACE = 0x5c020, D_HIDE, D_TANG, D_CONT, D_SLICE, D_MAX, D_MIN, D_VOL, D_GRAD, D_RANGE, D_PICK = 0x5c040, D_QUAL = 0x5c050, D_SPIN, D_VIEW, D_CRIT, D_PART, D_GOTO, D_AXIS, D_PRANGE, D_VIEWPICK = 0x5c060, D_QUALPICK = 0x5c070 };
static tok E3t[3][TK_MAXLEN]; static int E3n[3], mode3, edef;
static double yaw = 0.6, pit = 0.5, zoom = 1, RR = 2, tx = 0.6, ty = -0.4; static int trace3, hide3 = 1, tang3, cont3, sect3; static char st3[48];
static const char *const MODE_NAME[M_NMODE] = { "z=f(x,y)", "Curve (t)", "Surface (u,v)", "Vector field", "Implicit f=0", "Spherical r(u,v)" };
static int qual = 1, spin3, sliceax, axes3 = 1; static double p0 = 0, p1 = 6.283185307179586, q0 = 0, q1 = 6.283185307179586;
static void set_e(int i, const char *s) { E3n[i] = jy_text_to_toks(s, E3t[i], TK_MAXLEN); }
static void set_defaults(void) {
  memset(E3n, 0, sizeof E3n);
  switch (mode3) {
    case M_SURF: set_e(0, "(x^2-y^2)/3"); RR = 2; break;
    case M_CURVE: set_e(0, "cos(x)*(1+0.3*cos(3x))"); set_e(1, "sin(x)*(1+0.3*cos(3x))"); set_e(2, "0.6*sin(3x)"); break;
    case M_PSURF: set_e(0, "(2+cos(y))*cos(x)"); set_e(1, "(2+cos(y))*sin(x)"); set_e(2, "sin(y)"); break;
    case M_FIELD: set_e(0, "-y"); set_e(1, "x"); set_e(2, "0.3"); RR = 2; break;
    case M_IMPL: set_e(0, "x^2+y^2+z^2-2"); RR = 2; break;
    case M_SPHER: set_e(0, "1+0.4*cos(3x)*sin(y)"); q0 = 0; q1 = M_PI; break;
  }
  if (mode3 != M_SPHER) { q0 = 0; q1 = 6.283185307179586; } p0 = 0; p1 = 6.283185307179586;
  trace3 = tang3 = cont3 = sect3 = 0; st3[0] = 0;
}
static double ev3(int i, double x, double y, double z) { return E3n[i] ? xfev(E3t[i], E3n[i], x, y, z) : NAN; }
static void d3_cb(const tok *t, int n) { memcpy(E3t[edef], t, n * sizeof(tok)); E3n[edef] = n; }
static void spin_tick(uint32_t ms) { if (spin3) yaw += ms * 0.0008; }
static void d3_enter(void) { g_xtick = spin3 ? spin_tick : NULL; if (!E3n[0]) set_defaults(); }
/* projection with per-mode centre/scale */
static double pcx, pcy, pcz, psx, psy, psz;
static void proj3(double x, double y, double z, int *X, int *Y, double *depth) {
  double a = (x - pcx) * psx, b = (y - pcy) * psy, c = (z - pcz) * psz; if (!isfinite(c)) c = 0; double s = 30 * zoom;
  double u = a * cos(yaw) - b * sin(yaw), v = a * sin(yaw) + b * cos(yaw);
  *X = 96 + (int)lround(u * s); *Y = 32 - (int)lround((c * cos(pit) + v * sin(pit)) * s); if (depth) *depth = v;
}
static void seg3(double a, double b, double c, double d, double e, double f, int lv) { int x0, y0, x1, y1; proj3(a, b, c, &x0, &y0, 0); proj3(d, e, f, &x1, &y1, 0); if (abs(x0) < 2000 && abs(y0) < 2000 && abs(x1) < 2000 && abs(y1) < 2000) gfx_line(x0, y0, x1, y1, lv); }
static void axlab(double x, double y, double z, const char *t) { int X, Y; proj3(x, y, z, &X, &Y, 0); gfx_text(&jy_fontS, X - 2, Y - 3, t, 2); }
static void box3(double x0, double x1, double y0, double y1, double z0, double z1) {
  if (axes3) { double ex = (x1 - x0) * .12, ey = (y1 - y0) * .12, ez = (z1 - z0) * .12; axlab(x1 + ex, y0, z0, "x"); axlab(x0, y1 + ey, z0, "y"); axlab(x0, y0, z1 + ez, "z"); }
  for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { double X = i ? x1 : x0, Y = j ? y1 : y0; seg3(X, Y, z0, X, Y, z1, 1); }
  for (int k = 0; k < 2; k++) { double Z = k ? z1 : z0; seg3(x0, y0, Z, x1, y0, Z, 1); seg3(x0, y1, Z, x1, y1, Z, 1); seg3(x0, y0, Z, x0, y1, Z, 1); seg3(x1, y0, Z, x1, y1, Z, 1); } }
typedef struct { double depth; int i, j; } cell3;
static int far_first(const void *a, const void *b) { double d = ((const cell3 *)b)->depth - ((const cell3 *)a)->depth; return d > 0 ? 1 : d < 0 ? -1 : 0; }
#define NMAX 22
static int NM = 14;
static double PT[NMAX + 1][NMAX + 1][3];
static void mesh_draw(void) {      /* painter's algorithm over the (NM x NM) mesh in PT */
  cell3 q[NMAX * NMAX]; int n = 0;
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
  if (sect3) { int ox = 0, oy = 0; for (int i = 0; i < 192; i++) { double x = -RR + i * 2 * RR / 191; double v = sliceax ? fxy(tx, x) : fxy(x, ty); int y = 54 - (int)lround((v - lo) / (hi - lo + 1e-12) * 44); if (i && isfinite(v)) gfx_line(ox, oy, i, y, 2); ox = i; oy = y; } gfx_vline(96, 8, 55, 1); return; }
  mesh_draw(); box3(-RR, RR, -RR, RR, lo, hi);
  double z = fxy(tx, ty);
  if (tang3) { double a, b, m = RR / 3; d3_grad(tx, ty, &a, &b); for (int i = -1; i <= 1; i++) { double o = i * m; seg3(tx - m, ty + o, z - a * m + b * o, tx + m, ty + o, z + a * m + b * o, 2); seg3(tx + o, ty - m, z + a * o - b * m, tx + o, ty + m, z + a * o + b * m, 2); } }
  if (trace3) { int a, b; proj3(tx, ty, z, &a, &b, 0); for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++) if (abs(i) < 2 && abs(j) < 2) gfx_px(a + i, b + j, 2); gfx_vline(a, b - 8, b - 3, 2); }
}
static void draw_curve(void) {
  int N = 160; double lo[3] = { 1e300, 1e300, 1e300 }, hi[3] = { -1e300, -1e300, -1e300 }; static double P[161][3];
  for (int i = 0; i <= N; i++) { double t = p0 + (p1 - p0) * i / N; for (int c = 0; c < 3; c++) { P[i][c] = ev3(c, t, 0, 0); if (isfinite(P[i][c])) { if (P[i][c] < lo[c]) lo[c] = P[i][c]; if (P[i][c] > hi[c]) hi[c] = P[i][c]; } } }
  for (int c = 0; c < 3; c++) if (lo[c] > hi[c]) { lo[c] = -1; hi[c] = 1; }
  double e = 1e-9; for (int c = 0; c < 3; c++) if (hi[c] - lo[c] > e) e = hi[c] - lo[c];
  pcx = (lo[0] + hi[0]) / 2; pcy = (lo[1] + hi[1]) / 2; pcz = (lo[2] + hi[2]) / 2; psx = psy = psz = 1.9 / e;
  box3(lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]);
  for (int i = 1; i <= N; i++) if (isfinite(P[i][0] + P[i][1] + P[i][2] + P[i - 1][0] + P[i - 1][1] + P[i - 1][2])) seg3(P[i - 1][0], P[i - 1][1], P[i - 1][2], P[i][0], P[i][1], P[i][2], 2);
}
static void draw_psurf(void) {
  for (int i = 0; i <= NM; i++) for (int j = 0; j <= NM; j++) { double u = p0 + (p1 - p0) * i / NM, v = q0 + (q1 - q0) * j / NM; for (int c = 0; c < 3; c++) PT[i][j][c] = ev3(c, u, v, 0); }
  bounds_from_mesh(1); mesh_draw();
}
static void draw_spher(void) {
  for (int i = 0; i <= NM; i++) for (int j = 0; j <= NM; j++) { double u = p0 + (p1 - p0) * i / NM, v = q0 + (q1 - q0) * j / NM, r = ev3(0, u, v, 0); if (!isfinite(r)) r = 0; PT[i][j][0] = r * sin(v) * cos(u); PT[i][j][1] = r * sin(v) * sin(u); PT[i][j][2] = r * cos(v); }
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
  switch (mode3) { case M_SURF: draw_surface(); break; case M_CURVE: draw_curve(); break; case M_PSURF: draw_psurf(); break; case M_FIELD: draw_field(); break; case M_IMPL: draw_implicit(); break; case M_SPHER: draw_spher(); break; }
  gfx_noclip(); gfx_hline(0, 191, 56, 1);
  if (!st3[0] && mode3 == M_SURF && trace3) snprintf(st3, sizeof st3, "x=%.2f y=%.2f z=%.4g", tx, ty, fxy(tx, ty));
  gfx_text(&jy_fontS, 2, 57, st3[0] ? st3 : (trace3 ? "arrows: move  OK: rotate" : "arrows: rotate  +/-: zoom"), 2); if (mode3 == M_SURF && trace3) st3[0] = 0;
}
static double volume3(void) { int n = 60; double h = 2 * RR / n, s = 0; for (int i = 0; i <= n; i++) for (int j = 0; j <= n; j++) { int wi = i == 0 || i == n ? 1 : i & 1 ? 4 : 2, wj = j == 0 || j == n ? 1 : j & 1 ? 4 : 2; double v = fxy(-RR + i * h, -RR + j * h); if (isfinite(v)) s += wi * wj * v; } return s * h * h / 9; }
static void extreme3(int want) { double best = -1e300; for (int i = 0; i <= 120; i++) for (int j = 0; j <= 120; j++) { double x = -RR + i * RR / 60, y = -RR + j * RR / 60, v = want * fxy(x, y); if (isfinite(v) && v > best) { best = v; tx = x; ty = y; } } trace3 = 1; }
static menuitem DM[24];
static void range_cb(const tok *t, int n) { jv v; if (ui_pick_value(t, n, &v) || v.t != V_REAL || v.x <= 0 || v.x > 1e6) { ui_error(E_ARG, 0); return; } RR = v.x; }
static double pr_tmp[4]; static int pr_step, pr_n;
static void pr_ask(void) { static const char *L[4] = { "u / t min =", "u / t max =", "v min =", "v max =" }; ui_input(L[pr_step], NULL, 0, NULL, 0); }
static void pr_cb(const tok *t, int n) { jv v; if (ui_pick_value(t, n, &v) || v.t != V_REAL) { ui_error(E_ARG, 0); return; } pr_tmp[pr_step++] = v.x;
  if (pr_step < pr_n) { static const char *L[4] = { "u / t min =", "u / t max =", "v min =", "v max =" }; ui_input(L[pr_step], NULL, 0, pr_cb, 0); return; }
  if (pr_tmp[0] >= pr_tmp[1] || (pr_n == 4 && pr_tmp[2] >= pr_tmp[3])) { ui_error(E_ARG, 0); return; } p0 = pr_tmp[0]; p1 = pr_tmp[1]; if (pr_n == 4) { q0 = pr_tmp[2]; q1 = pr_tmp[3]; } }
static void goto_cb3(const tok *t, int n) { static int step; static double a; jv v; if (ui_pick_value(t, n, &v) || v.t != V_REAL) { ui_error(E_ARG, 0); step = 0; return; }
  if (!step) { a = v.x; step = 1; ui_input("y =", NULL, 0, goto_cb3, 0); } else { step = 0; tx = a; ty = v.x; trace3 = 1; } }
static void critical3(void) {                      /* Newton's method on the gradient, from the trace point */
  double x = tx, y = ty, h = 1e-3; int ok = 0;
  for (int it = 0; it < 60; it++) {
    double a, b; d3_grad(x, y, &a, &b); double fxx = (fxy(x + h, y) - 2 * fxy(x, y) + fxy(x - h, y)) / (h * h), fyy = (fxy(x, y + h) - 2 * fxy(x, y) + fxy(x, y - h)) / (h * h),
      fxy_ = (fxy(x + h, y + h) - fxy(x + h, y - h) - fxy(x - h, y + h) + fxy(x - h, y - h)) / (4 * h * h), det = fxx * fyy - fxy_ * fxy_;
    if (!isfinite(a + b + det) || fabs(det) < 1e-12) break;
    double dx = (fyy * a - fxy_ * b) / det, dy = (fxx * b - fxy_ * a) / det; x -= dx; y -= dy;
    if (fabs(dx) + fabs(dy) < 1e-9) { ok = 1; break; } }
  if (!ok || !isfinite(fxy(x, y))) { snprintf(st3, sizeof st3, "No critical point found"); return; }
  double fxx = (fxy(x + h, y) - 2 * fxy(x, y) + fxy(x - h, y)) / (h * h), fyy = (fxy(x, y + h) - 2 * fxy(x, y) + fxy(x, y - h)) / (h * h), fxy_ = (fxy(x + h, y + h) - fxy(x + h, y - h) - fxy(x - h, y + h) + fxy(x - h, y - h)) / (4 * h * h), det = fxx * fyy - fxy_ * fxy_;
  tx = x; ty = y; trace3 = 1;
  snprintf(st3, sizeof st3, "%s (%.3g,%.3g) z=%.4g", det < 0 ? "Saddle" : fxx > 0 ? "Min" : "Max", x, y, fxy(x, y));
}
static void d3_key(int k) {
  st3[0] = 0; double d = RR / 20;
  if (k == JK_OK) { trace3 = !trace3; return; }
  if (k == JK_EXE) { spin3 = !spin3; g_xtick = spin3 ? spin_tick : NULL; return; }
  if (k == JK_ADD) { zoom *= 1.15; return; } if (k == JK_SUB) { zoom /= 1.15; return; }
  if (trace3 && mode3 == M_SURF) { if (k == JK_LEFT) tx -= d; if (k == JK_RIGHT) tx += d; if (k == JK_UP) ty += d; if (k == JK_DOWN) ty -= d; return; }
  if (k == JK_LEFT) yaw -= 0.15; if (k == JK_RIGHT) yaw += 0.15; if (k == JK_UP) pit += 0.1; if (k == JK_DOWN) pit -= 0.1;
}
static int d3_menu(int id) {
  if (id == D_PICK) { mode3 = ui_picked(); set_defaults(); ui_menu_close(); return 1; }
  if (id == D_VIEWPICK) { static const double V[4][2] = { { 0.6, 0.5 }, { 0, 1.5708 }, { 0, 0 }, { 1.5708, 0 } }; int i = ui_picked(); yaw = V[i][0]; pit = V[i][1]; ui_menu_close(); return 1; }
  if (id == D_QUALPICK) { static const int Q[3] = { 10, 14, 20 }; qual = ui_picked(); NM = Q[qual]; ui_menu_close(); return 1; }
  switch (id) {
    case D_MODE: { static const char *L[M_NMODE]; for (int i = 0; i < M_NMODE; i++) L[i] = MODE_NAME[i]; ui_list_pick("Graph Type", L, M_NMODE, mode3, D_PICK); return 1; }
    case D_E1: case D_E2: case D_E3: { edef = id - D_E1; static const char *T[3][6] = { { "z =", "x(t) =", "x(u,v) =", "Fx =", "f(x,y,z) =", "r(u,v) =" }, { "", "y(t) =", "y(u,v) =", "Fy =", "", "" }, { "", "z(t) =", "z(u,v) =", "Fz =", "", "" } }; ui_input(T[edef][mode3], E3t[edef], E3n[edef], d3_cb, 0); return 1; }
    case D_TRACE: trace3 = !trace3; return 0; case D_HIDE: hide3 = !hide3; return 0; case D_TANG: tang3 = !tang3; return 0; case D_CONT: cont3 = !cont3; sect3 = 0; return 0;
    case D_SLICE: sect3 = !sect3; cont3 = 0; return 0; case D_AXIS: axes3 = !axes3; return 0;
    case D_MAX: extreme3(1); snprintf(st3, sizeof st3, "MAX %.4g at (%.2f,%.2f)", fxy(tx, ty), tx, ty); return 0; case D_MIN: extreme3(-1); snprintf(st3, sizeof st3, "MIN %.4g at (%.2f,%.2f)", fxy(tx, ty), tx, ty); return 0;
    case D_CRIT: critical3(); return 0;
    case D_PART: { double a, b; d3_grad(tx, ty, &a, &b); snprintf(st3, sizeof st3, "fx=%.4g fy=%.4g at (%.2f,%.2f)", a, b, tx, ty); return 0; }
    case D_VOL: snprintf(st3, sizeof st3, "Integral = %.6g", volume3()); return 0;
    case D_GRAD: { double a, b; d3_grad(tx, ty, &a, &b); snprintf(st3, sizeof st3, "grad=(%.4g,%.4g) |g|=%.4g", a, b, hypot(a, b)); return 0; }
    case D_GOTO: ui_input("x =", NULL, 0, goto_cb3, 0); return 1;
    case D_RANGE: ui_input("Range R =", NULL, 0, range_cb, 0); return 1;
    case D_PRANGE: pr_n = mode3 == M_CURVE ? 2 : 4; pr_step = 0; ui_input("u / t min =", NULL, 0, pr_cb, 0); return 1;
    case D_SPIN: spin3 = !spin3; g_xtick = spin3 ? spin_tick : NULL; return 0;
    case D_VIEW: { static const char *L[4] = { "Isometric", "Top", "Front", "Side" }; ui_list_pick("View", L, 4, 0, D_VIEWPICK); return 1; }
    case D_QUAL: { static const char *L[3] = { "Fast", "Normal", "Fine" }; ui_list_pick("Mesh quality", L, 3, qual, D_QUALPICK); return 1; }
  }
  return 0;
}
static menuitem VWM[5], DSM[5], ANM[11], EDM[3]; static char HL[24], AL[24], SL[24];
static void d3_tools(void) { int n = 0, e = 0;
  DM[n++] = (menuitem){ "Graph Type", D_MODE, 0, 0 };
  static const char *N1[M_NMODE] = { "Edit z(x,y)", "Edit x(t)", "Edit x(u,v)", "Edit Fx", "Edit f(x,y,z)", "Edit r(u,v)" }, *N2[M_NMODE] = { 0, "Edit y(t)", "Edit y(u,v)", "Edit Fy", 0, 0 }, *N3[M_NMODE] = { 0, "Edit z(t)", "Edit z(u,v)", "Edit Fz", 0, 0 };
  EDM[e++] = (menuitem){ N1[mode3], D_E1, 0, 0 }; if (N2[mode3]) EDM[e++] = (menuitem){ N2[mode3], D_E2, 0, 0 }; if (N3[mode3]) EDM[e++] = (menuitem){ N3[mode3], D_E3, 0, 0 };
  DM[n++] = (menuitem){ "Equation", 0, EDM, e };
  DM[n++] = (menuitem){ "Range R", D_RANGE, 0, 0 }; if (mode3 == M_CURVE || mode3 == M_PSURF || mode3 == M_SPHER) DM[n++] = (menuitem){ "Parameter range", D_PRANGE, 0, 0 };
  snprintf(HL, sizeof HL, "Hidden Lines: %s", hide3 ? "On" : "Off"); snprintf(AL, sizeof AL, "Axes: %s", axes3 ? "On" : "Off"); snprintf(SL, sizeof SL, "Auto spin: %s", spin3 ? "On" : "Off");
  DSM[0] = (menuitem){ HL, D_HIDE, 0, 0 }; DSM[1] = (menuitem){ AL, D_AXIS, 0, 0 }; DSM[2] = (menuitem){ SL, D_SPIN, 0, 0 }; DSM[3] = (menuitem){ "Mesh quality", D_QUAL, 0, 0 }; DSM[4] = (menuitem){ "View preset", D_VIEW, 0, 0 };
  DM[n++] = (menuitem){ "Display", 0, DSM, 5 };
  if (mode3 == M_SURF) { int a = 0; ANM[a++] = (menuitem){ "Trace", D_TRACE, 0, 0 }; ANM[a++] = (menuitem){ "Go to (x,y)", D_GOTO, 0, 0 }; ANM[a++] = (menuitem){ "Tangent Plane", D_TANG, 0, 0 }; ANM[a++] = (menuitem){ "Contour View", D_CONT, 0, 0 };
    ANM[a++] = (menuitem){ sliceax ? "Slice x=const" : "Slice y=const", D_SLICE, 0, 0 }; ANM[a++] = (menuitem){ "Maximum", D_MAX, 0, 0 }; ANM[a++] = (menuitem){ "Minimum", D_MIN, 0, 0 }; ANM[a++] = (menuitem){ "Critical point", D_CRIT, 0, 0 };
    ANM[a++] = (menuitem){ "Partials fx, fy", D_PART, 0, 0 }; ANM[a++] = (menuitem){ "Gradient", D_GRAD, 0, 0 }; ANM[a++] = (menuitem){ "Integral (volume)", D_VOL, 0, 0 }; DM[n++] = (menuitem){ "Analysis", 0, ANM, a }; }
  ui_open_tools(DM, n); }
const appvt app_g3d = { d3_enter, d3_key, d3_draw, d3_menu, d3_tools, NULL };
