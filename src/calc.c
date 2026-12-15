/* Calculation screen shared by Calculate, Complex, Base-N, Matrix, Vector and Stat-calc. */
#include "core.h"
#include <stdio.h>

calcscr *g_cs = NULL;

void cs_init(calcscr *c, int flags) { memset(c, 0, sizeof *c); c->flags = flags; c->hview = 0; c->nh = 0; }
void cs_insert_toks(calcscr *c, const tok *t, int n) { if (c->shown) { ed_clear(&c->ed); c->shown = 0; } ed_insert_seq(&c->ed, t, n); }

static bool is_op_key(int k, bool shift) {
  if (shift) return k == JK_SQR || k == JK_INV || k == JK_FRAC ? false : false;
  return k == JK_ADD || k == JK_SUB || k == JK_MUL || k == JK_DIV || k == JK_SQR || k == JK_POW || k == JK_INV;
}
static void build_result(calcscr *c) {
  c->rn = 0; c->rscroll = 0;
  if (c->flags & CF_BASEN) {
    int32_t v = (int32_t)(i64)c->res.x; char b[40]; int base = jy_base_mode == 1 ? 16 : jy_base_mode == 2 ? 2 : jy_base_mode == 3 ? 8 : 10;
    if (base == 10) { snprintf(b, sizeof b, "%d", v); } else fmt_int_text((uint32_t)v, b, base, 32);
    for (char *p = b; *p; p++) c->rt[c->rn++] = *p == '-' ? TK_SUB : (tok)*p;
    return;
  }
  if (c->res.t == V_MAT || c->res.t == V_VEC) return;
  c->rn = fmt_value(&c->res, c->rt, 160, c->resmode);
  if (c->rn > 160) c->rn = 160;
}
static void push_hist(calcscr *c) {
  if (c->nh == 8) { memmove(&c->hist[0], &c->hist[1], 7 * sizeof c->hist[0]); c->nh = 7; }
  int k = c->nh++; memcpy(c->hist[k].in, c->ed.t, c->ed.n * sizeof(tok)); c->hist[k].inn = (uint8_t)c->ed.n; c->hist[k].val = c->res; c->hist[k].ok = 1;
  c->hview = 0;
}
static void load_hist(calcscr *c, int idx) {
  ed_set_toks(&c->ed, c->hist[idx].in, c->hist[idx].inn); c->res = c->hist[idx].val; c->shown = 1; c->resmode = RM_STD; c->eng_mode = 0; build_result(c);
}
void cs_exec(calcscr *c) { cs_key(c, JK_EXE); }
const char *g_egg; static int egg_math;
static void do_exec(calcscr *c, bool decimal) {
  g_egg = NULL;
  jv v; int ep = 0;
  if (c->ed.n == 0) return;
  { bool tpl = false; int depth = 0; for (int i = 0; i < c->ed.n; i++) { tok q = c->ed.t[i]; if (TK_IS_OPEN(q)) tpl = true; if (q == TK_LPAR || (q >= TK_FUNC0 && q < TK_FUNC0 + FN_COUNT)) depth++; else if (q == TK_RPAR && depth > 0) depth--; }
    if (!tpl) while (depth-- > 0 && c->ed.n < TK_MAXLEN - 1) c->ed.t[c->ed.n++] = TK_RPAR; }
  int e = jy_eval_toks(c->ed.t, c->ed.n, &v, &ep, c->flags);
  if (!e && (c->flags & CF_BASEN)) { double x = v.x; if (x > 2147483647.0 || x < -2147483648.0) e = E_MATH; }
  if (!e && v.t == V_VEC && v.rows == 1 && v.cols == 2 && !(c->flags & 8)) { /* Pol/Rec returns 2 values: show as r, theta */ }
  if (e) { if (e == E_MATH && ++egg_math >= 10) { g_egg = "Ten times? Really?"; egg_math = 0; } ui_error(e, ep); return; }
  egg_math = 0; if (v.t == V_REAL) { if (fabs(v.x - 0.7734) < 1e-12) g_egg = "turn me over!"; else if (v.x == 42) g_egg = "Don't panic."; }
  c->res = v; c->resmode = decimal ? RM_DEC : RM_STD; c->shown = 1; c->eng_mode = 0; jy_eng_shift = 0;
  if (v.t == V_MAT) { M.matr[4] = v.rows; M.matc[4] = v.cols; memcpy(M.mat[4], v.m, sizeof v.m); M.matdef[4] = 1; c->rn = 0; }
  else if (v.t == V_VEC) { M.vecn[4] = v.cols; memcpy(M.vec[4], v.m, 4 * sizeof(double)); M.vecdef[4] = 1; }
  else M.ans = v;
  build_result(c); push_hist(c);
}
/* Insert helper honouring Math/Line input */
static void put(calcscr *c, tok t) { ed_insert(&c->ed, t); }
static void put_tpl(calcscr *c, tok t) { if (M.st.io >= IO_LL && !(t == TK_NROOTO && 0)) { ed_template(&c->ed, t, 0); } else ed_template(&c->ed, t, 0); }
static void put_pow(calcscr *c) { if (M.st.io >= IO_LL) { put(c, TK_CARET); put(c, TK_LPAR); } else ed_template(&c->ed, TK_POWO, 0); }
static void put_fn(calcscr *c, int fn) { put(c, TK_FUNC0 + fn); }

static tok alpha_tok(int key) {
  bool base = (g_cs && (g_cs->flags & CF_BASEN));
  switch (key) {
    case JK_NEG: return base ? TK_HEX0 : TK_VAR0; case JK_DMS: return base ? TK_HEX0 + 1 : TK_VAR0 + 1; case JK_INV: return base ? TK_HEX0 + 2 : TK_VAR0 + 2;
    case JK_SIN: return base ? TK_HEX0 + 3 : TK_VAR0 + 3; case JK_COS: return base ? TK_HEX0 + 4 : TK_VAR0 + 4; case JK_TAN: return base ? TK_HEX0 + 5 : TK_VAR0 + 5;
    case JK_VARX: return TK_VAR0 + 6; case JK_RPAR: return TK_VAR0 + 7; case JK_LPAR: return TK_VAR0 + 8;
  }
  return 0;
}
void cs_key(calcscr *c, int key) {
  bool sh = g_shift, al = g_alpha; g_cs = c;
  if (key != JK_UP && key != JK_DOWN && key != JK_LEFT && key != JK_RIGHT && key != JK_EXE && key != JK_OK && key != JK_FORMAT && key != JK_STO && key != JK_ENG) { c->undo = c->ed; c->hasundo = 1; }
  bool base = (c->flags & CF_BASEN) != 0;
  if (c->eng_mode && c->shown) {
    if (key == JK_RIGHT) { jy_eng_shift++; build_result(c); c->rn = fmt_value(&c->res, c->rt, 160, RM_ENG); return; }
    if (key == JK_LEFT) { jy_eng_shift--; c->rn = fmt_value(&c->res, c->rt, 160, RM_ENG); return; }
    if (key == JK_AC || key == JK_EXE || key == JK_OK) { c->eng_mode = 0; jy_eng_shift = 0; c->resmode = RM_STD; build_result(c); return; }
    c->eng_mode = 0; jy_eng_shift = 0;
  }
  if (key == JK_AC) { ed_clear(&c->ed); c->shown = 0; return; }
  if (key == JK_UP || key == JK_DOWN) {
    if (c->nh && (c->shown || c->ed.n == 0 || key == JK_UP) && c->ed.n == 0 + (c->shown ? c->ed.n : 0)) {
      if (key == JK_UP) { if (!c->shown) { c->hview = 0; load_hist(c, c->nh - 1); } else if (c->hview + 1 < c->nh) { c->hview++; load_hist(c, c->nh - 1 - c->hview); } }
      else if (c->shown && c->hview > 0) { c->hview--; load_hist(c, c->nh - 1 - c->hview); }
      return;
    }
    if (c->shown && c->nh) { if (key == JK_UP && c->hview + 1 < c->nh) { c->hview++; load_hist(c, c->nh - 1 - c->hview); } else if (key == JK_DOWN && c->hview > 0) { c->hview--; load_hist(c, c->nh - 1 - c->hview); } return; }
    ed_updown(&c->ed, key == JK_UP ? -1 : 1); return;
  }
  if (c->shown) {
    if (key == JK_LEFT) { c->shown = 0; c->ed.cur = c->ed.n; return; }
    if (key == JK_RIGHT) { if (c->rn > 40) { c->rscroll += 20; return; } c->shown = 0; c->ed.cur = 0; return; }
    if (key == JK_DEL && !sh) { c->shown = 0; c->ed.cur = c->ed.n; ed_del(&c->ed); return; }
    if (key == JK_EXE || key == JK_OK) { if (sh) { do_exec(c, true); } else do_exec(c, false); return; }
    if (is_op_key(key, sh) && !al) { ed_clear(&c->ed); put(c, TK_ANS); c->shown = 0; }
    else if (key != JK_SHIFT && key != JK_ALPHA && key != JK_FORMAT && key != JK_ENG && key != JK_STO) { ed_clear(&c->ed); c->shown = 0; }
  }
  if (key == JK_EXE) { do_exec(c, sh); return; }
  if (key == JK_OK) { do_exec(c, false); return; }
  if (key == JK_LEFT) { if (sh) c->ed.cur = 0; else ed_left(&c->ed); return; }
  if (key == JK_RIGHT) { if (sh) c->ed.cur = c->ed.n; else ed_right(&c->ed); return; }
  if (key == JK_DEL) { if (sh) c->ed.ovr = !c->ed.ovr; else ed_del(&c->ed); return; }
  if (al) { tok t = alpha_tok(key); if (t) { put(c, t); return; } }
  if (key >= JK_0 && key <= JK_9) { put(c, (tok)('0' + key - JK_0)); return; }
  switch (key) {
    case JK_DOT: if (sh) { put(c, TK_RAN); } else put(c, '.'); break;
    case JK_EXP10:
      if (sh) { put(c, TK_PI); break; }
      put(c, TK_MUL); put(c, '1'); put(c, '0'); put_pow(c); break;
    case JK_ANS: if (sh) put(c, TK_E); else put(c, TK_ANS); break;
    case JK_ADD: put(c, TK_ADD); break; case JK_SUB: put(c, TK_SUB); break; case JK_MUL: put(c, TK_MUL); break; case JK_DIV: put(c, TK_DIV); break;
    case JK_NEG: if (sh) put(c, (c->flags & CF_COMPLEX) ? TK_ANGLE : TK_ANGLE); else put(c, TK_NEG); break;
    case JK_LPAR: if (sh) { if (M.st.io >= IO_LL) put_fn(c, FN_ABS); else ed_template(&c->ed, TK_ABSO, 0); } else put(c, TK_LPAR); break;
    case JK_RPAR: if (sh) put(c, TK_COMMA); else put(c, TK_RPAR); break;
    case JK_FRAC: if (sh) put_tpl(c, TK_MIXED); else if (M.st.io >= IO_LL) put(c, TK_DIV); else put_tpl(c, TK_FRAC); break;
    case JK_SQRT: if (sh) put_fn(c, FN_CBRT); else if (M.st.io >= IO_LL) put_fn(c, FN_SQRT); else put_tpl(c, TK_SQRTO); break;
    case JK_SQR: if (sh) put(c, TK_CUBE); else put(c, TK_SQ); break;
    case JK_POW: if (sh) { if (M.st.io >= IO_LL) { put_fn(c, FN_NRTL); } else put_tpl(c, TK_NROOTO); } else put_pow(c); break;
    case JK_LOG: if (sh) { put(c, '1'); put(c, '0'); put_pow(c); } else if (M.st.io < IO_LL) put_fn(c, FN_LOG); else put_fn(c, FN_LOG); break;
    case JK_LN: if (sh) { put(c, TK_E); put_pow(c); } else put_fn(c, FN_LN); break;
    case JK_INV: if (sh) put(c, TK_FACT); else put(c, TK_INVX); break;
    case JK_DMS: { int last = 0; for (int i = c->ed.cur - 1; i >= 0; i--) { tok t = c->ed.t[i]; if (t == TK_DMSD || t == TK_DMSM || t == TK_DMSS) { last = t; break; } if (!((t >= '0' && t <= '9') || t == '.')) break; }
      put(c, last == TK_DMSD ? TK_DMSM : last == TK_DMSM ? TK_DMSS : TK_DMSD); break; }
    case JK_SIN: put_fn(c, sh ? FN_ASIN : FN_SIN); break; case JK_COS: put_fn(c, sh ? FN_ACOS : FN_COS); break; case JK_TAN: put_fn(c, sh ? FN_ATAN : FN_TAN); break;
    case JK_VARX: put(c, TK_VAR0 + 6); break;
    case JK_ENG: if (c->shown || c->ed.n == 0) { if (c->nh) { c->eng_mode = 1; jy_eng_shift = 0; c->rn = fmt_value(&c->res, c->rt, 160, RM_ENG); c->shown = 1; } } else put(c, TK_VAR0 + 7); break;
    case JK_FORMAT: if (c->flags & CF_EQ) put(c, TK_EQ); else ui_open_format(c); break;
    case JK_STO: ui_open_vars(); break;
    default: break;
  }
  (void)base;
}

/* ---------- drawing ---------- */
static void draw_toks(const tok *t, int n, int x, int yb, int size, int clipx0, int clipx1) { gfx_clip(clipx0, 8, clipx1, JY_LCD_H); lay_draw(t, n, x, yb, size, -1, NULL, 0); gfx_noclip(); }
/* largest text size at which the expression fits in `rows` pixel rows */
static int fit_size(const tok *t, int n, int rows) {
  for (int s = 0; s < 2; s++) { int a, d; lay_measure(t, n, s, &a, &d); if (a + d <= rows) return s; }
  return 2;
}
/* Full display mode: textbook layout, sized so the expression and its result are both visible */
static void draw_full(calcscr *c) {
  int asc, desc, w;
  if (!c->shown) {
    int size = fit_size(c->ed.t, c->ed.n, JY_LCD_H - 8);
    ed_metrics(&c->ed, size, &asc, &desc, &w);
    int yb = 11 + (asc > 12 ? asc : 12); if (yb + desc > JY_LCD_H) yb = JY_LCD_H - desc; if (yb < 8 + asc) yb = 8 + asc;
    ed_draw(&c->ed, 2, yb, size, 186, 1);
    return;
  }
  int rsize = fit_size(c->rt, c->rn, 26), ra, rd;
  int rw = lay_measure(c->rt, c->rn, rsize, &ra, &rd);
  int rx = 190 - rw; if (rw > 184) { rx = 4 - c->rscroll; if (c->rscroll > rw - 180) c->rscroll = rw - 180; }
  int ry = 63 - rd - (rd > 3 ? 0 : 1), limit = ry - ra + 1;   /* first row used by the result */
  int size = fit_size(c->ed.t, c->ed.n, limit - 8);
  ed_metrics(&c->ed, size, &asc, &desc, &w);
  int yb = 11 + (asc > 12 ? asc : 12); if (yb + desc > limit) yb = limit - desc; if (yb < 8 + asc) yb = 8 + asc;
  gfx_clip(0, 8, 190, limit); lay_draw(c->ed.t, c->ed.n, 2, yb, size, -1, NULL, 0); gfx_noclip();
  if (w > 186) gfx_tri(186, 12, 3, 3, 2);
  draw_toks(c->rt, c->rn, rx, ry, rsize, 0, 192);
  if (rw > 184) gfx_tri(0, 50, 2, 3, 2);
  if (c->eng_mode) { gfx_tri(2, 58, 2, 3, 2); gfx_tri(186, 58, 3, 3, 2); }
}
static void draw_matrix(calcscr *c) {
  jv *r = &c->res; int R = r->t == V_VEC ? 1 : r->rows, C = r->t == V_VEC ? r->cols : r->cols; char b[32];
  const jy_font *f = &jy_fontM; int cw = 38; int x0 = 12;
  gfx_text(&jy_fontL, 0, 8, r->t == V_VEC ? "VctAns" : "MatAns", 2); gfx_text(f, 70, 10, "", 2);
  int top = R > 3 ? c->rscroll : 0; if (top > R - 3) top = R > 3 ? R - 3 : 0;
  for (int i = 0; i < R && i < 4; i++) for (int j = 0; j < C; j++) {
    double v = r->m[(top + i) * C + j]; tok t[40]; int n = 0; i64 a, d;
    if (double_to_frac(v, &a, &d, 9999)) { char s[24]; if (d == 1) snprintf(s, sizeof s, "%lld", (long long)a); else snprintf(s, sizeof s, "%lld\xe2\x8c\x9f%lld", (long long)a, (long long)d); for (const char *p = s; *p;) { int cp = utf8_next(&p); t[n++] = cp == '-' ? TK_SUB : cp == 0x231F ? TK_LFRAC : (tok)cp; } }
    else n = fmt_double(v, t, 40, RM_DEC);
    int w = lay_measure(t, n, 1, NULL, NULL); lay_draw(t, n, x0 + j * cw + cw - w - 2, 28 + i * 12 + 2 - (R == 1 ? 8 : 0) + 8, 1, -1, NULL, 0);
  }
  (void)b; gfx_text(&jy_fontM, 0, 22, "\xe2\x8e\xa1", 0);
  gfx_vline(8, 20, 20 + (R > 4 ? 4 : R) * 12 + 2, 2); gfx_vline(x0 + C * cw + 2, 20, 20 + (R > 4 ? 4 : R) * 12 + 2, 2);
}
static void cs_draw_main(calcscr *c) {
  bool line = M.st.io >= IO_LL; int size = 0;
  if (c->shown && (c->res.t == V_MAT || c->res.t == V_VEC) && !(c->flags & CF_BASEN)) { draw_matrix(c); return; }
  if (!line) {
    lay_mode_begin(1, M.st.compact);
    if (lay_full) { draw_full(c); lay_full = 0; return; }
    int asc, desc, w;
    if (c->shown) {
      ed_metrics(&c->ed, size, &asc, &desc, &w);
      draw_toks(c->ed.t, c->ed.n, 2, 8 + 3 + (asc > 12 ? asc : 12), size, 0, 190);
      if (w > 186) gfx_tri(186, 12, 3, 3, 2);
      int rw = lay_measure(c->rt, c->rn, size, &asc, &desc);
      int rx = 190 - rw; if (rw > 184) { rx = 4 - c->rscroll; if (c->rscroll > rw - 180) c->rscroll = rw - 180; }
      draw_toks(c->rt, c->rn, rx, 63 - desc - 1, size, 0, 192);
      if (rw > 184) { gfx_tri(0, 50, 2, 3, 2); }
      if (c->eng_mode) { gfx_tri(2, 58, 2, 3, 2); gfx_tri(186, 58, 3, 3, 2); }
    } else {
      ed_metrics(&c->ed, size, &asc, &desc, &w);
      ed_draw(&c->ed, 2, 8 + 3 + (asc > 12 ? asc : 12), size, 186, 1);
    }
    return;
  }
  /* line mode: stacked history */
  bool small = M.st.ml_small; int rowh = small ? 9 : 14; int nrows = 56 / rowh; size = small ? 1 : 0; int r = nrows - 1;
  const jy_font *f = lay_font(size);
  int newest = c->nh - 1 - (c->shown ? c->hview : -1);
  if (c->shown) {
    draw_toks(c->rt, c->rn, 190 - lay_measure(c->rt, c->rn, size, NULL, NULL), 8 + r * rowh + f->base, size, 0, 192); r--;
    if (r >= 0) { draw_toks(c->ed.t, c->ed.n, 2, 8 + r * rowh + f->base, size, 0, 190); r--; }
    newest = c->nh - 2 - c->hview;
  } else { ed_draw(&c->ed, 2, 8 + r * rowh + f->base, size, 186, 1); r--; newest = c->nh - 1; }
  for (int k = newest; k >= 0 && r >= 1; k--) {
    tok t[160]; int n = fmt_value(&c->hist[k].val, t, 160, RM_STD);
    draw_toks(t, n, 190 - lay_measure(t, n, size, NULL, NULL), 8 + r * rowh + f->base, size, 0, 192); r--;
    draw_toks(c->hist[k].in, c->hist[k].inn, 2, 8 + r * rowh + f->base, size, 0, 190); r--;
  }
}

void cs_draw(calcscr *c) { cs_draw_main(c); if (g_egg && c->shown && g_screen == SC_APP && g_overlay == 0) gfx_text(&jy_fontS, 2, 57, g_egg, 2); }
