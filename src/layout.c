/* Natural textbook layout engine: renders token streams (fractions, roots, powers, ...). */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>

int jy_line_mode = 0;
int lay_full = 0;     /* Full display mode: textbook sizing and stretchy symbols */
const jy_font *lay_font(int size) { return size == 0 ? &jy_fontL : size == 1 ? &jy_fontM : &jy_fontS; }

static const char *FN_NAMES[FN_COUNT] = { "sin(", "cos(", "tan(", "sin\xe2\x81\xbb\xc2\xb9(", "cos\xe2\x81\xbb\xc2\xb9(", "tan\xe2\x81\xbb\xc2\xb9(", "sinh(", "cosh(", "tanh(",
  "sinh\xe2\x81\xbb\xc2\xb9(", "cosh\xe2\x81\xbb\xc2\xb9(", "tanh\xe2\x81\xbb\xc2\xb9(", "log(", "ln(", "log(", "Abs(", "\xe2\x88\x9a(", "\xc2\xb3\xe2\x88\x9a(", "Rnd(", "RanInt#(", "Pol(", "Rec(",
  "f(", "g(", "Arg(", "Conjg(", "ReP(", "ImP(", "Det(", "Trn(", "Ident(", "Dot(", "Angle(", "UnitV(", "Not(", "Neg(", "e^(", "Arg(", "Sum(", "Min(", "Max(", "Mean(", "d/dx(", "\xe2\x88\xab(", "\xce\xa3(", "x\xe2\x88\x9a(" };
const char *fn_name(int id) { return id >= 0 && id < FN_COUNT ? FN_NAMES[id] : "?"; }

/* layout context */
static const tok *T; static int CUR = -1; static lcursor *LC; static int LO = -1, HI = 1 << 30; static bool DIMMING;
static const int FH[3] = { 14, 10, 8 }, FB_[3] = { 11, 8, 6 };
static int child(int s) { return s == 0 ? 1 : 2; }
static int axis(int s) { return s == 0 ? 4 : s == 1 ? 3 : 2; }
static int part(int s) { return lay_full ? s : child(s); }   /* numerator / denominator size */

static int FLAT;   /* >0 while measuring bracket contents: inner brackets need no stretching */
/* measure cache: without it, deeply nested templates take exponential time */
#define MEMO_N 192
static struct { int16_t from, to, w, a, d; uint8_t size, flat; } MEMO[MEMO_N]; static int memo_n;

static int scan(int i, int to, int *close, int *s1, int *s2) {
  int d = 0; *s1 = *s2 = -1; *close = to;
  for (int k = i; k < to; k++) {
    if (TK_IS_OPEN(T[k])) d++;
    else if (T[k] == TK_SLOT && d == 1) { if (*s1 < 0) *s1 = k; else *s2 = k; }
    else if (T[k] == TK_CLOSE) { d--; if (d == 0) { *close = k; return k; } }
  }
  return to; /* unclosed */
}
static int run(int from, int to, int size, int x, int yb, int draw, int *pa, int *pd, int lvl);

static const char *tok_text(tok t, char *buf) {
  if (t >= '0' && t <= 'z' && t < 128) { buf[0] = (char)t; buf[1] = 0; return buf; }
  if (t < 128) { buf[0] = (char)t; buf[1] = 0; return buf; }
  if (t >= TK_VAR0 && t < TK_VAR0 + 9) { buf[0] = "ABCDEFxyz"[t - TK_VAR0]; buf[1] = 0; return buf; }
  if (t >= TK_HEX0 && t < TK_HEX0 + 6) { buf[0] = "ABCDEF"[t - TK_HEX0]; buf[1] = 0; return buf; }
  if (t >= TK_FUNC0 && t < TK_FUNC0 + FN_COUNT) return FN_NAMES[t - TK_FUNC0];
  if (t >= TK_CONST0 && t < TK_CONST0 + 47) return SCONST[t - TK_CONST0].name;
  if (t >= TK_UNIT0 && t < TK_UNIT0 + UNIT_COUNT) return UNITS[t - TK_UNIT0].name;
  if (t >= TK_ENG0 && t < TK_ENG0 + 11) { static const char *e[] = { "m", "\xce\xbc", "n", "p", "f", "k", "M", "G", "T", "P", "E" }; return e[t - TK_ENG0]; }
  if (t >= TK_STAT0 && t < TK_STAT0 + 64) return jy_stat_name(t - TK_STAT0);
  if (t >= TK_MATV0 && t < TK_MATV0 + 8) { static const char *e[] = { "MatA", "MatB", "MatC", "MatD", "MatAns" }; return t - TK_MATV0 < 5 ? e[t - TK_MATV0] : "Mat?"; }
  if (t >= TK_VECV0 && t < TK_VECV0 + 8) { static const char *e[] = { "VctA", "VctB", "VctC", "VctD", "VctAns" }; return t - TK_VECV0 < 5 ? e[t - TK_VECV0] : "Vct?"; }
  switch (t) {
    case TK_ADD: return "+"; case TK_MUL: return "\xc3\x97"; case TK_DIV: return "\xc3\xb7"; case TK_LPAR: return "("; case TK_RPAR: return ")";
    case TK_COMMA: return ","; case TK_PI: return "\xcf\x80"; case TK_E: return "e"; case TK_ANS: return "Ans"; case TK_I: return "i";
    case TK_RAN: return "Ran#"; case TK_EQ: return "="; case TK_COLON: return ":"; case TK_DOLLAR: return "$"; case TK_CARET: return "^";
    case TK_FACT: return "!"; case TK_SQ: return "\xc2\xb2"; case TK_CUBE: return "\xc2\xb3"; case TK_INVX: return "\xe2\x81\xbb\xc2\xb9"; case TK_PCT: return "%";
    case TK_DEGU: return "\xc2\xb0"; case TK_RADU: return "r"; case TK_GRAU: return "g"; case TK_DMSD: return "\xc2\xb0"; case TK_DMSM: return "\xe2\x80\xb2";
    case TK_DMSS: return "\xe2\x80\xb3"; case TK_NPR: return "P"; case TK_NCR: return "C"; case TK_ANGLE: return "\xe2\x88\xa0"; case TK_DOT: return "\xc2\xb7";
    case TK_AND: return " and "; case TK_OR: return " or "; case TK_XOR: return " xor "; case TK_XNOR: return " xnor "; case TK_BD: return "d"; case TK_BH: return "h";
    case TK_BB: return "b"; case TK_BO: return "o"; case TK_EXP10X: return "\xc3\x9710"; case TK_LT: return "<"; case TK_GT: return ">"; case TK_LE: return "\xe2\x89\xa4";
    case TK_GE: return "\xe2\x89\xa5"; case TK_LFRAC: return "\xe2\x8c\x9f"; case TK_SPACE: return " "; case TK_SLOT: return "|"; case TK_CLOSE: return ")";
    case TK_NEG: case TK_SUB: return "-";
  }
  return "?";
}
static int cmax(int a, int b) { return a > b ? a : b; }
static void box_empty(int size, int x, int yb, int draw, int lvl, int *w, int *a, int *d) {
  int bw = size == 0 ? 6 : size == 1 ? 4 : 3, bh = size == 0 ? 9 : size == 1 ? 7 : 5;
  *w = bw + 2; *a = bh; *d = 0;
  if (draw) { gfx_rect(x + 1, yb - bh + 1, bw, bh, lvl); }
}
/* draw one basic token; returns width */
static int basic(tok t, int size, int x, int yb, int draw, int lvl, int *pa, int *pd) {
  const jy_font *f = lay_font(size); char buf[2]; int a = FB_[size], d = FH[size] - FB_[size];
  if (t == TK_SUB || t == TK_NEG) {
    int w = size == 0 ? 7 : size == 1 ? 5 : 4;
    if (draw) { int y = yb - axis(size); gfx_hline(x + 1, x + w - 2, y, lvl); if (size == 0) gfx_hline(x + 1, x + w - 2, y + 1, lvl); }
    *pa = cmax(*pa, a); *pd = cmax(*pd, d); return w;
  }
  if (t == TK_ADD || t == TK_MUL || t == TK_DIV) {
    int w = size == 0 ? 10 : size == 1 ? 8 : 6, a = size == 0 ? 2 : 1, cy = yb - axis(size), cx = x + w / 2, th = size == 0 ? 2 : 1;
    if (draw) {
      if (t == TK_ADD) { for (int k = 0; k < th; k++) { gfx_hline(cx - a - 1, cx + a + 1, cy + k, lvl); gfx_vline(cx + k - (th > 1 ? 0 : 0), cy - a - 1, cy + a + 1 + (th > 1 ? 1 : 0), lvl); } }
      else if (t == TK_MUL) { for (int k = 0; k < th; k++) { gfx_line(cx - a - 1 + k, cy - a - 1, cx + a + 1 + k, cy + a + 1, lvl); gfx_line(cx - a - 1 + k, cy + a + 1, cx + a + 1 + k, cy - a - 1, lvl); } }
      else { for (int k = 0; k < th; k++) gfx_hline(cx - a - 1, cx + a + 1, cy + k, lvl); gfx_fill(cx - (th > 1 ? 0 : 0), cy - a - 2, th, th, lvl); gfx_fill(cx, cy + a + 2 - (th > 1 ? 0 : 0) + (th > 1 ? 1 : 0), th, th, lvl); }
    }
    *pa = cmax(*pa, FB_[size]); *pd = cmax(*pd, FH[size] - FB_[size]); return w;
  }
  const char *s = tok_text(t, buf);
  int w = 0;
  if (t == TK_SQ || t == TK_CUBE || t == TK_INVX || t == TK_RADU || t == TK_GRAU || t == TK_DEGU) {
    /* superscript-like marks */
    int cs = child(size); const jy_font *cf = lay_font(cs); int up = size == 0 ? 5 : 3;
    const char *q = t == TK_SQ ? "2" : t == TK_CUBE ? "3" : t == TK_INVX ? "-1" : t == TK_RADU ? "r" : t == TK_GRAU ? "g" : "\xc2\xb0";
    if (t == TK_DEGU) { cs = size; cf = f; up = 0; q = "\xc2\xb0"; }
    int xx = x; const char *p = q;
    while (*p) { int cp = utf8_next(&p); if (draw) gfx_char(cf, xx, yb - up - cf->base, cp, lvl); xx += cf->w; }
    *pa = cmax(*pa, up + cf->base); return xx - x + (t == TK_DEGU ? 0 : 1);
  }
  const char *p = s;
  while (*p) { int cp = utf8_next(&p); if (draw) gfx_char(f, x + w, yb - f->base, cp, lvl); w += f->w; }
  *pa = cmax(*pa, a); *pd = cmax(*pd, d);
  if (t == TK_LFRAC) { /* ⌟ glyph tight */ }
  return w;
}
static void line_seg(int x0, int y0, int x1, int y1, int lvl) { gfx_line(x0, y0, x1, y1, lvl); }

/* bracket spanning rows top..bot; returns advance width */
static int tall_paren(int x, int top, int bot, int size, int right, int draw, int lvl) {
  int w = size == 0 ? 7 : size == 1 ? 5 : 4, th = size == 0 ? 2 : 1;
  if (!draw) return w;
  for (int k = 0; k < th; k++) {
    int c = right ? w - 2 - k : 1 + k, in = right ? -1 : 1;
    gfx_vline(x + c, top + 3, bot - 3, lvl);
    gfx_vline(x + c + in, top + 1, top + 2, lvl); gfx_vline(x + c + in, bot - 2, bot - 1, lvl);
    gfx_px(x + c + 2 * in, top, lvl); gfx_px(x + c + 2 * in, bot, lvl);
  }
  return w;
}
static void tall_int(int x, int top, int bot, int size, int lvl) {
  if (size == 0) {
    gfx_vline(x + 3, top + 1, bot - 1, lvl); gfx_vline(x + 4, top + 1, bot - 1, lvl);
    gfx_hline(x + 4, x + 6, top, lvl); gfx_px(x + 6, top + 1, lvl);
    gfx_hline(x + 1, x + 3, bot, lvl); gfx_px(x + 1, bot - 1, lvl);
  } else {
    gfx_vline(x + 2, top + 1, bot - 1, lvl);
    gfx_hline(x + 3, x + 4, top, lvl); gfx_px(x + 4, top + 1, lvl);
    gfx_hline(x, x + 1, bot, lvl); gfx_px(x, bot - 1, lvl);
  }
}
static void tall_sum(int x, int top, int w, int h, int size, int lvl) {
  int bot = top + h - 1, mid = top + h / 2, th = size == 0 ? 2 : 1;
  gfx_hline(x, x + w - 1, top, lvl); gfx_hline(x, x + w - 1, bot, lvl);
  gfx_px(x + w - 1, top + 1, lvl); gfx_px(x + w - 1, bot - 1, lvl);
  for (int k = 0; k < th; k++) { gfx_line(x + k, top + 1, x + w / 2 + k, mid, lvl); gfx_line(x + w / 2 + k, mid, x + k, bot - 1, lvl); }
}

static int tpl(int open, int close, int s1, int s2, int size, int x, int yb, int draw, int *pa, int *pd, int lvl) {
  tok tk = T[open]; int cs = child(size); int w = 0;
  int b0 = open + 1;
  int bnd[4] = { b0, s1, s2, close };
  /* helper lambdas via macros */
  #define SLOT(k, X, YB, SZ, DR, A, D, W) do { int from_ = (k) == 0 ? b0 : bnd[k] + 1; int to_ = (k) == 0 ? (s1 >= 0 && (tk == TK_FRAC || tk == TK_MIXED || tk == TK_NROOTO || tk == TK_INTO || tk == TK_SUMO || tk == TK_DDXO || tk == TK_LOGABO) ? s1 : close) : ((k) == 1 ? (s2 >= 0 && (tk == TK_MIXED || tk == TK_INTO || tk == TK_SUMO) ? s2 : close) : close); \
      A = 0; D = 0; W = run(from_, to_, SZ, X, YB, DR, &A, &D, lvl); } while (0)
  int a0, d0, w0, a1, d1, w1, a2, d2, w2;
  switch (tk) {
    case TK_FRAC: {
      SLOT(0, 0, 0, part(size), 0, a0, d0, w0); SLOT(1, 0, 0, part(size), 0, a1, d1, w1);
      int ww = cmax(w0, w1) + 4, ax = axis(size);
      int ynum = yb - ax - 2 - d0, yden = yb - ax + 2 + a1;
      if (draw) { gfx_hline(x, x + ww - 1, yb - ax, lvl); int dummy_a, dummy_d; (void)dummy_a; (void)dummy_d;
        int na = 0, nd = 0; run(b0, s1, part(size), x + (ww - w0) / 2, ynum, 1, &na, &nd, lvl); na = nd = 0; run(s1 + 1, close, part(size), x + (ww - w1) / 2, yden, 1, &na, &nd, lvl); }
      *pa = cmax(*pa, yb - ynum + a0); *pd = cmax(*pd, yden + d1 - yb); return ww;
    }
    case TK_MIXED: {
      int ia = 0, id = 0, iw = run(b0, s1, size, x, yb, draw, &ia, &id, lvl);
      int sub_x = x + iw + 1; int fw, fa = 0, fd = 0;
      /* fraction part: slots 1 and 2 */
      int na = 0, nd = 0, nw = run(s1 + 1, s2, part(size), 0, 0, 0, &na, &nd, lvl);
      int da = 0, dd = 0, dw = run(s2 + 1, close, part(size), 0, 0, 0, &da, &dd, lvl);
      int ww = cmax(nw, dw) + 4, ax = axis(size); fw = ww;
      int ynum = yb - ax - 2 - nd, yden = yb - ax + 2 + da;
      if (draw) { gfx_hline(sub_x, sub_x + ww - 1, yb - ax, lvl); int a_ = 0, d_ = 0; run(s1 + 1, s2, part(size), sub_x + (ww - nw) / 2, ynum, 1, &a_, &d_, lvl); a_ = d_ = 0; run(s2 + 1, close, part(size), sub_x + (ww - dw) / 2, yden, 1, &a_, &d_, lvl); }
      fa = yb - ynum + na; fd = yden + dd - yb;
      *pa = cmax(*pa, cmax(fa, ia)); *pd = cmax(*pd, cmax(fd, id)); return iw + 1 + fw;
    }
    case TK_SQRTO: case TK_NROOTO: {
      int ia = 0, id = 0, iw = 0, ra = 0, rd = 0, rw;
      if (tk == TK_NROOTO) { iw = run(b0, s1, 2, 0, 0, 0, &ia, &id, lvl); rw = run(s1 + 1, close, size, 0, 0, 0, &ra, &rd, lvl); }
      else rw = run(b0, close, size, 0, 0, 0, &ra, &rd, lvl);
      int top = yb - ra - 2, bot = yb + (rd > 0 ? rd : 1), ox = tk == TK_NROOTO ? (iw > 3 ? iw - 3 : 0) : 0;
      if (draw) {
        int ym = top + (bot - top) * 6 / 10;
        if (lay_full && bot - top > 16) { line_seg(x + ox, bot - 6, x + ox + 1, bot - 6, lvl); line_seg(x + ox + 1, bot - 6, x + ox + 4, bot, lvl); gfx_vline(x + ox + 5, top, bot, lvl); }
        else { line_seg(x + ox, ym, x + ox + 2, bot, lvl); line_seg(x + ox + 2, bot, x + ox + 5, top, lvl); }
        gfx_hline(x + ox + 5, x + ox + 6 + rw + 1, top, lvl);
        if (tk == TK_NROOTO) { int a_ = 0, d_ = 0; run(b0, s1, 2, x, top + 1 + 5, 1, &a_, &d_, lvl); run(s1 + 1, close, size, x + ox + 7, yb, 1, &a_, &d_, lvl); }
        else { int a_ = 0, d_ = 0; run(b0, close, size, x + 7, yb, 1, &a_, &d_, lvl); }
      }
      *pa = cmax(*pa, yb - top + 1); *pd = cmax(*pd, bot - yb); return ox + 7 + rw + 2;
    }
    case TK_POWO: { /* standalone exponent (no base) */
      int ea = 0, ed = 0; int ew = run(b0, close, cs, x, yb - (size == 0 ? 6 : 4), draw, &ea, &ed, lvl);
      *pa = cmax(*pa, ea + (size == 0 ? 6 : 4)); return ew + 1;
    }
    case TK_ABSO: {
      int ia = 0, id = 0, iw = run(b0, close, size, x + 3, yb, draw, &ia, &id, lvl);
      if (draw) { gfx_vline(x + 1, yb - ia, yb + id, lvl); gfx_vline(x + iw + 4, yb - ia, yb + id, lvl); }
      *pa = cmax(*pa, ia); *pd = cmax(*pd, id); return iw + 6;
    }
    case TK_LOGABO: {
      const jy_font *f = lay_font(size); int ww = 0; const char *p = "log";
      while (*p) { if (draw) gfx_char(f, x + ww, yb - f->base, *p, lvl); ww++; ww += f->w - 1; p++; }
      int sa = 0, sd = 0, sw = run(b0, s1, 2, x + ww, yb + 3, draw, &sa, &sd, lvl);
      int ba = 0, bd = 0, bw = run(s1 + 1, close, size, x + ww + sw + 1, yb, draw, &ba, &bd, lvl);
      *pa = cmax(*pa, cmax(ba, FB_[size])); *pd = cmax(*pd, cmax(bd, sd + 3)); return ww + sw + 1 + bw;
    }
    case TK_DDXO: {
      const jy_font *f = lay_font(cs); int fw = 2 * f->w + 2, ax = axis(size);
      int ta = f->base, td = f->h - f->base;
      if (draw) { gfx_char(f, x + 1, yb - ax - 2 - td - f->base + 0, 'd', lvl); gfx_hline(x, x + fw - 1, yb - ax, lvl); gfx_char(f, x + 1, yb - ax + 2, 'd', lvl); gfx_char(f, x + 1 + f->w, yb - ax + 2, 'x', lvl); (void)ta; }
      int xx = x + fw + 1; int a_ = 0, d_ = 0, ba = 0, bd = 0, tall = 0;
      if (lay_full) { run(b0, s1, size, 0, 0, 0, &ba, &bd, lvl); tall = ba > FB_[size] + 2 || bd > FH[size] - FB_[size] + 2; }
      xx += tall ? tall_paren(xx, yb - ba, yb + bd - 1, size, 0, draw, lvl) : basic(TK_LPAR, size, xx, yb, draw, lvl, &a_, &d_);
      int ia = 0, id = 0, iw = run(b0, s1, size, xx, yb, draw, &ia, &id, lvl); xx += iw;
      xx += tall ? tall_paren(xx, yb - ba, yb + bd - 1, size, 1, draw, lvl) : basic(TK_RPAR, size, xx, yb, draw, lvl, &a_, &d_);
      if (draw) gfx_vline(xx, yb - ia, yb + id, lvl);
      int sa = 0, sd = 0; int sw = 0;
      { int ww = 0; const char *p = "x="; const jy_font *sf = lay_font(2); while (*p) { if (draw) gfx_char(sf, xx + 2 + ww, yb + 3 - sf->base, *p, lvl); ww += sf->w; p++; } sw = ww; xx += 2 + sw; }
      int aw = run(s1 + 1, close, 2, xx, yb + 3, draw, &sa, &sd, lvl);
      *pa = cmax(*pa, cmax(ia, axis(size) + 2 + (f->h))); *pd = cmax(*pd, cmax(id, sd + 3)); return xx + aw - x + 1;
    }
    case TK_INTO: case TK_SUMO: {
      /* slots: f | lower | upper */
      int la = 0, ld = 0, lw = run(s1 + 1, s2, 2, 0, 0, 0, &la, &ld, lvl);
      int ua = 0, ud = 0, uw = run(s2 + 1, close, 2, 0, 0, 0, &ua, &ud, lvl);
      if (lay_full) {
        const jy_font *sf = lay_font(2), *ff = lay_font(size);
        int ia = 0, id = 0, iw = run(b0, s1, size, 0, 0, 0, &ia, &id, lvl);
        ia = cmax(ia, FB_[size]); id = cmax(id, FH[size] - FB_[size]);
        if (tk == TK_INTO) {
          int sw = size == 0 ? 8 : 6, top = yb - ia - 1, bot = yb + id - 1;
          int need = ua + ud + la + ld + 1, have = bot - top + 1;
          if (need > have) { top -= (need - have + 1) / 2; bot += (need - have) / 2; }
          int xx = x + sw + cmax(uw, lw) + 1;
          if (draw) {
            int a_ = 0, d_ = 0; tall_int(x, top, bot, size, lvl);
            run(s2 + 1, close, 2, x + sw, top + ua, 1, &a_, &d_, lvl);
            a_ = d_ = 0; run(s1 + 1, s2, 2, x + sw - 2, bot - ld + 1, 1, &a_, &d_, lvl);
            a_ = d_ = 0; run(b0, s1, size, xx, yb, 1, &a_, &d_, lvl);
            gfx_char(ff, xx + iw + 1, yb - ff->base, 'd', lvl); gfx_char(ff, xx + iw + 1 + ff->w, yb - ff->base, 'x', lvl);
          }
          *pa = cmax(*pa, cmax(ia, yb - top)); *pd = cmax(*pd, cmax(id, bot - yb + 1)); return xx + iw + 2 * ff->w + 2 - x;
        }
        int h = ia + id; if (h < 13) h = 13; if (h > 23) h = 23;
        int gw = h * 3 / 5; if (gw > 12) gw = 12;
        int symw = cmax(gw, cmax(uw, lw + 2 * sf->w + 1));
        int top = yb + (id - ia) / 2 - h / 2, bot = top + h - 1;
        int yup = top - 1 - ud, ylow = bot + 1 + cmax(la, sf->base);
        if (draw) {
          int a_ = 0, d_ = 0; tall_sum(x + (symw - gw) / 2, top, gw, h, size, lvl);
          run(s2 + 1, close, 2, x + (symw - uw) / 2, yup, 1, &a_, &d_, lvl);
          int ex = x + (symw - lw - 2 * sf->w - 1) / 2;
          gfx_char(sf, ex, ylow - sf->base, 'x', lvl); gfx_char(sf, ex + sf->w, ylow - sf->base, '=', lvl);
          a_ = d_ = 0; run(s1 + 1, s2, 2, ex + 2 * sf->w + 1, ylow, 1, &a_, &d_, lvl);
          a_ = d_ = 0; run(b0, s1, size, x + symw + 2, yb, 1, &a_, &d_, lvl);
        }
        *pa = cmax(*pa, cmax(ia, yb - yup + ua)); *pd = cmax(*pd, cmax(id, ylow + cmax(ld, sf->h - sf->base) - yb)); return symw + 2 + iw;
      }
      const jy_font *f = &jy_fontL; int sw = f->w + 1; int symw = tk == TK_SUMO ? cmax(sw, cmax(lw + 14, uw)) : sw + 1;
      int xx = x;
      if (tk == TK_SUMO) {
        int cx = x + (symw - sw) / 2; int ytop = yb - 14 - 3;
        if (draw) { gfx_char(f, cx, yb - f->base - 2, 0x3A3, lvl);
          int a_ = 0, d_ = 0; run(s2 + 1, close, 2, x + (symw - uw) / 2, ytop + 2, 1, &a_, &d_, lvl);
          const jy_font *sf = lay_font(2); int ex = x + (symw - lw - 14) / 2; if (ex < x) ex = x;
          gfx_char(sf, ex, yb + 11 - sf->base + 1, 'x', lvl); gfx_char(sf, ex + 4, yb + 11 - sf->base + 1, '=', lvl);
          a_ = d_ = 0; run(s1 + 1, s2, 2, ex + 9, yb + 11 + 1, 1, &a_, &d_, lvl); }
        xx += symw + 1;
        int ia = 0, id = 0, iw = run(b0, s1, size, xx, yb, draw, &ia, &id, lvl);
        *pa = cmax(*pa, cmax(ia, 17)); *pd = cmax(*pd, cmax(id, 12)); return xx + iw - x;
      }
      if (draw) { gfx_char(f, x, yb - f->base, 0x222B, lvl); int a_ = 0, d_ = 0; run(s2 + 1, close, 2, x + sw, yb - 8, 1, &a_, &d_, lvl); a_ = d_ = 0; run(s1 + 1, s2, 2, x + sw - 2, yb + 7, 1, &a_, &d_, lvl); }
      xx += sw + cmax(uw, lw) + 1;
      int ia = 0, id = 0, iw = run(b0, s1, size, xx, yb, draw, &ia, &id, lvl); xx += iw;
      { const jy_font *ff = lay_font(size); if (draw) { gfx_char(ff, xx + 1, yb - ff->base, 'd', lvl); gfx_char(ff, xx + 1 + ff->w, yb - ff->base, 'x', lvl); } xx += 2 * ff->w + 2; }
      *pa = cmax(*pa, cmax(ia, 14)); *pd = cmax(*pd, cmax(id, 8)); return xx - x;
    }
    default: break;
  }
  (void)w; (void)a2; (void)d2; (void)w2;
  return 0;
}

/* does this token open a bracket: "(" or a function name ending in "(" */
static int is_bracket(tok t) {
  if (t == TK_LPAR) return 1;
  if (t < TK_FUNC0 || t >= TK_FUNC0 + FN_COUNT) return 0;
  const char *s = FN_NAMES[t - TK_FUNC0]; return s[strlen(s) - 1] == '(';
}
/* other end of the bracket at i, within [from,to); -1 if there is none */
static int partner(int i, int from, int to) {
  int back = T[i] == TK_RPAR, step = back ? -1 : 1, depth = 0, tdepth = 0;
  for (int k = i + step; k >= from && k < to; k += step) {
    tok t = T[k];
    if (back ? t == TK_CLOSE : TK_IS_OPEN(t)) tdepth++;
    else if (back ? TK_IS_OPEN(t) : t == TK_CLOSE) tdepth--;
    else if (tdepth) continue;
    else if (back ? is_bracket(t) : t == TK_RPAR) { if (!depth) return k; depth--; }
    else if (back ? t == TK_RPAR : is_bracket(t)) depth++;
  }
  return -1;
}
/* draw a bracket token stretched to its contents; returns width, or -1 to use the normal glyph */
static int stretched(int i, int from, int to, int size, int x, int yb, int draw, int *pa, int *pd, int lvl) {
  tok t = T[i]; int right = t == TK_RPAR, j = partner(i, from, to);
  if (right && j < 0) return -1;
  int lo = right ? j + 1 : i + 1, hi = right ? i : (j < 0 ? to : j);
  if (lo >= hi) return -1;
  int a = 0, d = 0; FLAT++; run(lo, hi, size, 0, 0, 0, &a, &d, lvl); FLAT--;
  if (a <= FB_[size] + 2 && d <= FH[size] - FB_[size] + 2) return -1;
  int w = 0;
  if (!right && t != TK_LPAR) {   /* function name, then the tall bracket */
    const jy_font *f = lay_font(size); const char *p = FN_NAMES[t - TK_FUNC0];
    while (p[1]) { int cp = utf8_next(&p); if (draw) gfx_char(f, x + w, yb - f->base, cp, lvl); w += f->w; }
  }
  w += tall_paren(x + w, yb - a, yb + d - 1, size, right, draw, lvl);
  *pa = cmax(*pa, a); *pd = cmax(*pd, d); return w;
}
static int run_raw(int from, int to, int size, int x, int yb, int draw, int *pa, int *pd, int lvl) {
  int w = 0; int i = from;
  if (from >= to) {
    int bw, ba, bd; box_empty(size, x, yb, draw && lvl, lvl, &bw, &ba, &bd);
    if (draw && CUR == from && LC && !LC->found) { LC->found = 1; LC->cur_x = x; LC->cur_h = FH[size]; LC->cur_y = yb - FB_[size]; }
    *pa = cmax(*pa, ba); return bw;
  }
  int prev_a = 0;   /* ascent of the previous item, so exponents sit on top of tall bases */
  while (i < to) {
    if (draw && i == CUR && LC && !LC->found) { LC->found = 1; LC->cur_x = x + w; LC->cur_h = FH[size]; LC->cur_y = yb - FB_[size]; }
    int l = (DIMMING && (i < LO || i > HI)) ? 1 : 2; if (lvl == 0) l = 0; if (lvl == 1 && !DIMMING) l = 2;
    int level = draw ? l : 0;
    tok t = T[i];
    int raise = lay_full && prev_a > FB_[size] + 2 ? prev_a - FB_[size] : 0;
    int ia = 0, id = 0;
    if (TK_IS_OPEN(t)) {
      int close, s1, s2; scan(i, to, &close, &s1, &s2);
      int ww;
      /* power template directly after a base: handled as exponent; standalone otherwise */
      if (t == TK_POWO) {
        int cs = child(size); int up = (size == 0 ? 6 : 4) + raise; int ea = 0, ed = 0;
        ww = run(i + 1, close < to ? close : to, cs, x + w, yb - up, draw, &ea, &ed, lvl) + 1;
        ia = ea + up;
      } else ww = tpl(i, close < to ? close : to, s1, s2, size, x + w, yb, draw, &ia, &id, level ? level : lvl);
      w += ww; i = close + 1;
    } else {
      if (t == TK_SLOT || t == TK_CLOSE) { i++; continue; }
      int bw = -1;
      if (lay_full && !FLAT && (t == TK_RPAR || is_bracket(t))) bw = stretched(i, from, to, size, x + w, yb, draw, &ia, &id, level);
      if (bw < 0) {
        int sup = t == TK_SQ || t == TK_CUBE || t == TK_INVX;
        bw = basic(t, size, x + w, yb - (sup ? raise : 0), draw, level, &ia, &id);
        if (sup && raise) ia += raise;
      }
      w += bw; i++;
    }
    *pa = cmax(*pa, ia); *pd = cmax(*pd, id); prev_a = ia;
  }
  if (draw && CUR == to && LC && !LC->found) { LC->found = 1; LC->cur_x = x + w; LC->cur_h = FH[size]; LC->cur_y = yb - FB_[size]; }
  return w;
}
static int run(int from, int to, int size, int x, int yb, int draw, int *pa, int *pd, int lvl) {
  if (draw) return run_raw(from, to, size, x, yb, draw, pa, pd, lvl);
  int flat = FLAT > 0;
  for (int k = 0; k < memo_n; k++) if (MEMO[k].from == from && MEMO[k].to == to && MEMO[k].size == size && MEMO[k].flat == flat) {
    *pa = cmax(*pa, MEMO[k].a); *pd = cmax(*pd, MEMO[k].d); return MEMO[k].w; }
  int a = 0, d = 0, w = run_raw(from, to, size, x, yb, 0, &a, &d, lvl);
  if (memo_n < MEMO_N) { MEMO[memo_n].from = (int16_t)from; MEMO[memo_n].to = (int16_t)to; MEMO[memo_n].size = (uint8_t)size; MEMO[memo_n].flat = (uint8_t)flat;
    MEMO[memo_n].w = (int16_t)w; MEMO[memo_n].a = (int16_t)a; MEMO[memo_n].d = (int16_t)d; memo_n++; }
  *pa = cmax(*pa, a); *pd = cmax(*pd, d); return w;
}
int lay_measure(const tok *t, int n, int size, int *asc, int *desc) {
  T = t; CUR = -1; LC = NULL; DIMMING = false; memo_n = 0; int a = 0, d = 0; int w = run(0, n, size, 0, 0, 0, &a, &d, 1);
  if (asc) *asc = a; if (desc) *desc = d; return w;
}
/* Find innermost template around cursor so the rest can be dimmed */
static void find_cursor_tpl(const tok *t, int n, int cursor) {
  LO = -1; HI = 1 << 30; DIMMING = false;
  int stack[24], sp = 0;
  for (int i = 0; i < n; i++) {
    if (TK_IS_OPEN(t[i])) { if (sp < 24) stack[sp++] = i; }
    else if (t[i] == TK_CLOSE && sp) { int o = stack[--sp]; if (cursor > o && cursor <= i) { LO = o; HI = i; DIMMING = true; } }
  }
  /* innermost wins because inner closes first and we overwrite... keep the smallest range */
  int best = 1 << 30; sp = 0; DIMMING = false;
  for (int i = 0; i < n; i++) {
    if (TK_IS_OPEN(t[i])) { if (sp < 24) stack[sp++] = i; }
    else if (t[i] == TK_CLOSE && sp) { int o = stack[--sp]; if (cursor > o && cursor <= i && i - o < best) { best = i - o; LO = o; HI = i; DIMMING = true; } }
  }
}
int lay_draw(const tok *t, int n, int x, int ybase, int size, int cursor, lcursor *lc, int dim) {
  T = t; memo_n = 0; CUR = cursor; LC = lc; if (lc) lc->found = 0;
  if (cursor >= 0 && dim) find_cursor_tpl(t, n, cursor); else { DIMMING = false; LO = -1; HI = 1 << 30; }
  int a = 0, d = 0; int w = run(0, n, size, x, ybase, 1, &a, &d, 2);
  DIMMING = false; return w;
}
