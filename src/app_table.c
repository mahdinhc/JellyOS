/* Table app: f(x), g(x) and f(x),g(x) tables. */
#include "core.h"
#include <stdio.h>

enum { T_F = 0x52000, T_G, T_FG, T_TYPE, T_RANGE, T_EDIT };
enum { TS_NONE, TS_TABLE };
static int ts, ttype, defstep, rows; static double start = 1, endv = 5, step = 1; static double XS[46], FV[46], GV[46]; static int cr, cc, top; static form F;
static menuitem TM[3], TT[3];
static void eval_fn(const tok *t, int n, double x, double *out) {
  jv v; int ep; double sx = M.var[6]; uint8_t se = M.varex[6]; M.var[6] = x; M.varex[6] = 0;
  int e = n ? jy_eval_toks(t, n, &v, &ep, 0) : E_SYNTAX; M.var[6] = sx; M.varex[6] = se; *out = (e || v.t != V_REAL) ? NAN : v.x;
}
static int compute(void) {
  int lim = ttype == 2 ? 30 : 45; if (endv <= start || step <= 0) return E_RANGE; double cnt = floor((endv - start) / step + 1e-9) + 1; if (cnt > lim) return E_RANGE;
  rows = (int)cnt; for (int i = 0; i < rows; i++) { XS[i] = start + i * step; if (ttype != 1) eval_fn(M.fx, M.fxn, XS[i], &FV[i]); if (ttype != 0) eval_fn(M.gx, M.gxn, XS[i], &GV[i]); }
  cr = cc = top = 0; return E_OK;
}
static void show_range(void);
static void def_done(const tok *t, int n) {
  if (defstep == 0) { memcpy(M.fx, t, n * sizeof(tok)); M.fxn = (uint8_t)n; if (ttype == 2) { defstep = 1; ui_input("g(x) =", M.gx, M.gxn, def_done, 0); return; } }
  else { memcpy(M.gx, t, n * sizeof(tok)); M.gxn = (uint8_t)n; }
  show_range();
}
static void show_range(void) { static const char *const L[] = { "Start", "End", "Step" }; form_init(&F, 3, L); F.val[0] = start; F.val[1] = endv; F.val[2] = step; F.has[0] = F.has[1] = F.has[2] = 1; ts = 2; }
static void begin(int type) { ttype = type; defstep = type == 1 ? 1 : 0; ui_input(type == 1 ? "g(x) =" : "f(x) =", type == 1 ? M.gx : M.fx, type == 1 ? M.gxn : M.fxn, def_done, 0); }
static void t_enter(void) { ts = TS_NONE; static const char *x; (void)x; TT[0] = (menuitem){ "f(x)", T_F, 0, 0 }; TT[1] = (menuitem){ "g(x)", T_G, 0, 0 }; TT[2] = (menuitem){ "f(x),g(x)", T_FG, 0, 0 }; ui_menu_open("Table Type", TT, 3, 0); }
static void t_key(int k) {
  if (ts == TS_NONE) { if (k == JK_OK) t_enter(); return; }
  if (ts == 2) { if (form_key(&F, k)) { start = F.val[0]; endv = F.val[1]; step = F.val[2]; int e = compute(); if (e) { ui_error(e, 0); return; } ts = 1; } return; }
  int nc = ttype == 2 ? 3 : 2;
  switch (k) { case JK_UP: if (cr > 0) cr--; break; case JK_DOWN: if (cr + 1 < rows) cr++; break; case JK_LEFT: if (cc > 0) cc--; break; case JK_RIGHT: if (cc + 1 < nc) cc++; break; case JK_AC: break; }
  if (cr < top) top = cr; if (cr >= top + 3) top = cr - 2;
}
static void t_draw(void) {
  if (ts == TS_NONE) { gfx_text(&jy_fontL, 4, 24, "Table: [OK]", 2); return; } if (ts == 2) { form_draw(&F); return; }
  int nc = ttype == 2 ? 3 : 2, cw = 180 / nc; const jy_font *f = &jy_fontM; const char *h[3] = { "x", ttype == 1 ? "g(x)" : "f(x)", "g(x)" };
  for (int c = 0; c < nc; c++) gfx_text(f, c * cw + cw / 2 - gfx_text_w(f, h[c]) / 2, 9, h[c], 2); gfx_hline(0, 181, 19, 2);
  for (int r = 0; r < 3; r++) { int i = top + r; if (i >= rows) break; int y = 21 + r * 11;
    for (int c = 0; c < nc; c++) { char b[24]; double v = c == 0 ? XS[i] : (ttype == 1 || c == 2) ? GV[i] : FV[i]; if (isnan(v)) snprintf(b, sizeof b, "ERROR"); else fmt_cell(v, b, sizeof b); gfx_text_r(f, c * cw + cw - 3, y, b, 2); if (c) gfx_vline(c * cw, 20, 53, 1); if (i == cr && c == cc) gfx_invert(c * cw + 1, y - 1, cw - 1, 11); } }
  gfx_hline(0, 191, 54, 1); double v = cc == 0 ? XS[cr] : (ttype == 1 || cc == 2) ? GV[cr] : FV[cr]; char b[32]; if (isnan(v)) snprintf(b, sizeof b, "ERROR"); else snprintf(b, sizeof b, "%.10g", v); gfx_text_r(f, 189, 55, b, 2);
  if (top > 0) gfx_tri(184, 22, 0, 3, 2); if (top + 3 < rows) gfx_tri(184, 46, 1, 3, 2);
}
static int t_menu(int id) {
  switch (id) { case T_F: begin(0); return 1; case T_G: begin(1); return 1; case T_FG: begin(2); return 1;
    case T_TYPE: ui_menu_close(); t_enter(); return 1; case T_RANGE: show_range(); return 0;
    case T_EDIT: defstep = ttype == 1 ? 1 : 0; begin(ttype); return 1; }
  return 0;
}
static void t_tools(void) { if (ts == TS_NONE) return; TM[0] = (menuitem){ "Table Type", T_TYPE, 0, 0 }; TM[1] = (menuitem){ "Table Range", T_RANGE, 0, 0 }; TM[2] = (menuitem){ "Edit Function", T_EDIT, 0, 0 }; ui_open_tools(TM, 3); }
static void t_catalog(void) { }
const appvt app_table = { t_enter, t_key, t_draw, t_menu, t_tools, t_catalog };
