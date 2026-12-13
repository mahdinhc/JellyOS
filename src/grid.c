/* Generic numeric grid editor + helpers shared by Statistics, Matrix, Vector, Distribution, Table. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>

void fmt_cell(double v, char *buf, int cap) {
  if (isnan(v)) { buf[0] = 0; return; }
  snprintf(buf, cap, "%.6g", v);
  /* tidy exponent: 1e+10 -> 1e10 */
  char *e = strchr(buf, 'e'); if (e) { char t[24]; snprintf(t, sizeof t, "%.*s%s%d", (int)(e - buf), buf, "E", atoi(e + 1)); snprintf(buf, cap, "%s", t); }
}
void grid_init(grid *g, double *v, int cols, int maxrows, int rows, const char *const *hdr) {
  g->v = v; g->cols = cols; g->maxrows = maxrows; g->rows = rows; g->cr = g->cc = g->top = 0; g->hdr = hdr; g->typing = 0; g->cw = 180 / cols; g->adv = 0;
  cs_init(&g->in, 0);
}
void grid_clear(grid *g) { g->rows = 0; g->cr = g->cc = g->top = 0; for (int i = 0; i < g->maxrows * g->cols; i++) g->v[i] = NAN; }
void grid_insert_row(grid *g) {
  if (g->rows >= g->maxrows || g->cr > g->rows) return; int r = g->cr;
  memmove(&g->v[(r + 1) * g->cols], &g->v[r * g->cols], (g->rows - r) * g->cols * sizeof(double));
  for (int c = 0; c < g->cols; c++) g->v[r * g->cols + c] = c == g->cols - 1 && g->cols > 1 && 0 ? 1 : 0; g->rows++;
}
void grid_delete_row(grid *g) {
  if (g->cr >= g->rows) return; int r = g->cr;
  memmove(&g->v[r * g->cols], &g->v[(r + 1) * g->cols], (g->rows - r - 1) * g->cols * sizeof(double));
  for (int c = 0; c < g->cols; c++) g->v[(g->rows - 1) * g->cols + c] = NAN; g->rows--;
}
static void commit(grid *g) {
  jv v; int ep;
  if (!g->in.ed.n) return;
  if (jy_eval_toks(g->in.ed.t, g->in.ed.n, &v, &ep, 0) || v.t != V_REAL) { ui_error(E_SYNTAX, ep); return; }
  if (g->cr >= g->maxrows) return;
  if (g->cr >= g->rows) { for (int r = g->rows; r <= g->cr; r++) for (int c = 0; c < g->cols; c++) if (isnan(g->v[r * g->cols + c])) g->v[r * g->cols + c] = (r == g->cr && c == g->cc) ? v.x : (c == g->cols - 1 && g->cols > 1 && 0 ? 1 : 0); g->rows = g->cr + 1; }
  g->v[g->cr * g->cols + g->cc] = v.x; ed_clear(&g->in.ed); g->typing = 0;
  if (g->adv) { if (g->cc + 1 < g->cols) g->cc++; else if (g->cr + 1 < g->maxrows) { g->cc = 0; g->cr++; } return; }
  if (g->cr + 1 < g->maxrows) g->cr++;
}
bool grid_key(grid *g, int key) {
  switch (key) {
    case JK_UP: if (g->cr > 0) g->cr--; ed_clear(&g->in.ed); return true;
    case JK_DOWN: if (g->cr + 1 < g->maxrows && g->cr <= g->rows) g->cr++; ed_clear(&g->in.ed); return true;
    case JK_LEFT: if (g->in.ed.n && g->in.ed.cur > 0) { ed_left(&g->in.ed); return true; } if (g->cc > 0) g->cc--; return true;
    case JK_RIGHT: if (g->in.ed.n && g->in.ed.cur < g->in.ed.n) { ed_right(&g->in.ed); return true; } if (g->cc + 1 < g->cols) g->cc++; return true;
    case JK_EXE: case JK_OK: commit(g); return true;
    case JK_AC: ed_clear(&g->in.ed); return true;
    case JK_DEL: if (g->in.ed.n) ed_del(&g->in.ed); else if (!g_shift) grid_delete_row(g); return true;
    default: break;
  }
  if ((key >= JK_0 && key <= JK_9) || key == JK_DOT || key == JK_SUB || key == JK_ADD || key == JK_MUL || key == JK_DIV || key == JK_NEG || key == JK_LPAR || key == JK_RPAR || key == JK_FRAC || key == JK_SQRT ||
      key == JK_SQR || key == JK_POW || key == JK_EXP10 || key == JK_ANS || key == JK_LOG || key == JK_LN || key == JK_SIN || key == JK_COS || key == JK_TAN || key == JK_INV || key == JK_VARX || key == JK_DMS) {
    g->in.shown = 0; cs_key(&g->in, key); g->typing = 1; return true;
  }
  return false;
}
void grid_draw(grid *g, int y0) {
  const jy_font *f = &jy_fontM; char b[40];
  if (g->cr < g->top) g->top = g->cr; if (g->cr >= g->top + 3) g->top = g->cr - 2;
  for (int c = 0; c < g->cols; c++) { int x = c * g->cw; gfx_text(f, x + g->cw / 2 - gfx_text_w(f, g->hdr[c]) / 2, y0, g->hdr[c], 2); }
  gfx_hline(0, 181, y0 + 10, 2);
  for (int r = 0; r < 3; r++) {
    int row = g->top + r; if (row >= g->maxrows) break; int y = y0 + 12 + r * 11;
    for (int c = 0; c < g->cols; c++) {
      int x = c * g->cw; if (c) gfx_vline(x, y0 + 11, y0 + 44, 1);
      double v = row < g->rows ? g->v[row * g->cols + c] : NAN; fmt_cell(v, b, sizeof b);
      if (row == g->cr && c == g->cc && g->in.ed.n) { gfx_fill(x + 1, y - 1, g->cw - 1, 11, 0); }
      else gfx_text_r(f, x + g->cw - 3, y, b, 2);
      if (row == g->cr && c == g->cc) { if (g->in.ed.n) { int a, d, w; ed_metrics(&g->in.ed, 1, &a, &d, &w); (void)a; (void)d; } else gfx_invert(x + 1, y - 1, g->cw - 1, 11); }
    }
  }
  if (g->top + 3 < g->maxrows && g->top + 3 <= g->rows) gfx_tri(184, 52, 1, 3, 2); if (g->top > 0) gfx_tri(184, 22, 0, 3, 2);
  gfx_hline(0, 191, y0 + 45, 1);
  if (g->in.ed.n) ed_draw(&g->in.ed, 1, y0 + 47 + 8, 1, 186, 1);
  else if (g->cr < g->rows) { fmt_cell(g->v[g->cr * g->cols + g->cc], b, sizeof b); gfx_text_r(f, 189, y0 + 48, b, 2); }
}
/* ---------- helpers ---------- */
void jv_nice(jv *o, double x) {
  i64 n, d;
  if (x == floor(x) && fabs(x) < 1e12) { jv_rat(o, (i64)x, 1); return; }
  if (double_to_frac(x, &n, &d, 10000)) { jv_rat(o, n, d); return; }
  /* surd forms: (p + q*sqrt(s))/r small search */
  for (i64 s = 2; s <= 50; s++) { double rs = sqrt((double)s); if (rs == floor(rs)) continue;
    for (i64 den = 1; den <= 6; den++) for (i64 q = -9; q <= 9; q++) { if (!q) continue; double rem = x * den - q * rs; double pr = round(rem); if (fabs(rem - pr) < 1e-11 && fabs(pr) <= 99) {
      jv a, b, c; jv_rat(&a, (i64)pr, den); jv_rat(&b, q, den); jv_rat(&c, s, 1); jv sq; jv_sqrt(&c, &sq); jv_mul(&b, &sq, &c); jv_add(&a, &c, o); return; } } }
  jv_real(o, x);
}
int fmt_nice(double x, tok *out, int max) { jv v; jv_nice(&v, x); return fmt_value(&v, out, max, RM_STD); }
void draw_toks_at(const tok *t, int n, int x, int yb, int size) { lay_draw(t, n, x, yb, size, -1, NULL, 0); }
void draw_toks_right(const tok *t, int n, int xr, int yb, int size) { int w = lay_measure(t, n, size, NULL, NULL); lay_draw(t, n, xr - w, yb, size, -1, NULL, 0); }
void list_draw(const rline *l, int n, int top, int sel) {
  for (int r = 0; r < 4; r++) {
    int i = top + r; if (i >= n) break; int y = 8 + r * 14; tok t[48]; int k = 0;
    gfx_text(&jy_fontM, 2, y + 2, l[i].label, 2); if (l[i].text[0]) { gfx_text_r(&jy_fontM, 186, y + 2, l[i].text, 2); }
    else { k = fmt_value(&(jv){ .t = V_REAL, .ex = 0, .x = l[i].val }, t, 48, RM_DEC); draw_toks_right(t, k, 186, y + 11, 1); }
    if (i == sel) gfx_invert(0, y, 188, 14);
  }
  if (top > 0) gfx_tri(186, 9, 0, 3, 2); if (top + 4 < n) gfx_tri(186, 59, 1, 3, 2);
}
