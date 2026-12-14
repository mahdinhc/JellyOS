/* Expression compiler (token stream -> AST) and evaluator. Fixed arena, no heap. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>

jy_mem M;
int jy_eval_depth = 0;
int jy_calc_flags = 0;
int (*jy_stat_hook)(int, const jv *, jv *) = NULL;
int (*jy_cell_hook)(int, int, jv *) = NULL;
int jy_base_mode = 0;
const char *const jy_err_name[] = { "", "Syntax ERROR", "Math ERROR", "Stack ERROR", "Argument ERROR",
  "Dimension ERROR", "Variable ERROR", "Range ERROR", "Circular ERROR", "Memory ERROR", "Not Defined", "Time Out" };

/* ---------- random (xorshift32) ---------- */
double jy_rand(void) {
  uint32_t x = M.seed ? M.seed : 2463534242u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; M.seed = x;
  return (double)(x % 1000) / 1000.0;
}
int jy_randint(int a, int b) { if (b < a) { int t = a; a = b; b = t; } uint32_t x = M.seed ? M.seed : 2463534242u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; M.seed = x; return a + (int)(x % (uint32_t)(b - a + 1)); }

/* ---------- compiler ---------- */
typedef struct { const tok *t; int n; int pos, end; ast *a; int err, errpos; int flags; int match[TK_MAXLEN + 1]; int slot1[TK_MAXLEN + 1], slot2[TK_MAXLEN + 1]; int depth; } P;

static int mk(P *p, int op, int sub, int a0, int a1, int a2, int a3) {
  if (p->a->cnt >= AST_MAX) { if (!p->err) { p->err = E_STACK; p->errpos = p->pos; } return 0; }
  node *nd = &p->a->n[p->a->cnt]; memset(nd, 0, sizeof *nd);
  nd->op = op; nd->sub = sub; nd->a[0] = a0; nd->a[1] = a1; nd->a[2] = a2; nd->a[3] = a3; nd->pos = p->pos;
  return p->a->cnt++;
}
static void perr(P *p, int e) { if (!p->err) { p->err = e; p->errpos = p->pos < p->n ? p->pos : p->n; } }
static int peek(P *p) { return p->pos < p->end ? p->t[p->pos] : TK_END; }

static int parse_or(P *p);
static int parse_slot(P *p, int from, int to);

static bool is_digit_tok(int t) { return (t >= '0' && t <= '9') || t == '.'; }
static bool starts_atom(int t) {
  return t == TK_LPAR || is_digit_tok(t) || t == TK_PI || t == TK_E || t == TK_ANS || t == TK_I || t == TK_RAN ||
    (t >= TK_VAR0 && t < TK_VAR0 + 9) || (t >= TK_FUNC0 && t < TK_FUNC0 + FN_COUNT) || (t >= TK_CONST0 && t < TK_CONST0 + 47) ||
    (t >= TK_STAT0 && t < TK_STAT0 + 48) || (t >= TK_MATV0 && t < TK_MATV0 + 8) || (t >= TK_VECV0 && t < TK_VECV0 + 8) ||
    (t >= TK_FRAC && t <= TK_LOGABO) || (t >= TK_HEX0 && t < TK_HEX0 + 6) || t == TK_EXP10X;
}
static int numval(int t, int base) { if (t >= '0' && t <= '9') return t - '0'; if (t >= TK_HEX0 && t < TK_HEX0 + 6) return 10 + t - TK_HEX0; return -1; (void)base; }

static int parse_number(P *p) {
  int base = (p->flags & CF_BASEN) ? (jy_base_mode == 1 ? 16 : jy_base_mode == 2 ? 2 : jy_base_mode == 3 ? 8 : 10) : 10;
  int start = p->pos;
  if (p->flags & CF_BASEN) {
    i64 v = 0; int cnt = 0;
    while (p->pos < p->end && numval(peek(p), base) >= 0) {
      int d = numval(peek(p), base); if (d >= base) { perr(p, E_SYNTAX); return 0; }
      v = v * base + d; p->pos++; cnt++;
    }
    int i = mk(p, N_CONST, 0, 0, 0, 0, 0); p->a->n[i].qn = v; p->a->n[i].qd = 1; p->a->n[i].exact = 1; p->a->n[i].pos = start; return i;
  }
  /* decimal: digits [. digits] [x10^ handled elsewhere] */
  i64 mant = 0; int digits = 0, frac = 0; bool dot = false, ovf = false; double dv = 0;
  while (p->pos < p->end && is_digit_tok(peek(p))) {
    int c = peek(p);
    if (c == '.') { if (dot) { perr(p, E_SYNTAX); return 0; } dot = true; }
    else {
      dv = dv * 10 + (c - '0');
      if (!ovf) { if (digits >= 17 || __builtin_mul_overflow(mant, (i64)10, &mant) || __builtin_add_overflow(mant, (i64)(c - '0'), &mant)) ovf = true; }
      digits++; if (dot) frac++;
    }
    p->pos++;
  }
  if (digits == 0) { perr(p, E_SYNTAX); return 0; }
  int i = mk(p, N_CONST, 0, 0, 0, 0, 0); node *nd = &p->a->n[i]; nd->pos = start;
  if (!ovf && frac <= 15) {
    i64 d = 1; for (int k = 0; k < frac; k++) d *= 10;
    jq q = jq_make(mant, d); nd->qn = q.n; nd->qd = q.d; nd->exact = 1;
  } else { double d = 1; for (int k = 0; k < frac; k++) d *= 10; nd->x = dv / d; }
  return i;
}

/* find end of template: uses match[] */
static int parse_tpl(P *p) {
  int open = p->pos, tk = peek(p), close = p->match[open];
  if (close < 0) { perr(p, E_SYNTAX); return 0; }
  int s1 = p->slot1[open], s2 = p->slot2[open];
  int nslots = tk == TK_MIXED || tk == TK_INTO || tk == TK_SUMO ? 3 : 2;
  if (tk == TK_SQRTO || tk == TK_POWO || tk == TK_ABSO) nslots = 1;
  if (tk == TK_DDXO) nslots = 2;
  int b[4] = { open + 1, 0, 0, close };
  if (nslots == 1) { b[1] = close; }
  else if (nslots == 2) { if (s1 < 0) { p->pos = open; perr(p, E_SYNTAX); return 0; } b[1] = s1; b[2] = close; }
  else { if (s1 < 0 || s2 < 0) { p->pos = open; perr(p, E_SYNTAX); return 0; } b[1] = s1; b[2] = s2; b[3] = close; }
  int ns[3] = { 0, 0, 0 };
  for (int k = 0; k < nslots; k++) {
    int from = k == 0 ? open + 1 : b[k] + 1, to = (k + 1 < nslots) ? b[k + 1] : close;
    ns[k] = parse_slot(p, from, to); if (p->err) return 0;
  }
  p->pos = close + 1;
  static const uint8_t sub[] = { 0 };
  (void)sub;
  return mk(p, N_TPL, tk, ns[0], ns[1], ns[2], 0);
}
static int parse_slot(P *p, int from, int to) {
  int sp = p->pos, se = p->end; p->pos = from; p->end = to;
  int r;
  if (from >= to) { perr(p, E_SYNTAX); r = 0; }
  else { r = parse_or(p); if (!p->err && p->pos < p->end) perr(p, E_SYNTAX); }
  p->pos = sp; p->end = se; return r;
}
static int fn_nargs(int f, int *mn, int *mx) {
  *mn = 1; *mx = 1;
  switch (f) {
    case FN_LOGAB: case FN_POL: case FN_REC: case FN_DOTP: case FN_ANGLE: *mn = *mx = 2; break;
    case FN_LOG: *mn = 1; *mx = 2; break;
    case FN_RANINT: *mn = *mx = 2; break;
    case FN_F: case FN_G: *mn = *mx = 1; break;
    case FN_INTL: *mn = 3; *mx = 4; break; case FN_DDXL: *mn = 2; *mx = 3; break; case FN_SUML: *mn = *mx = 3; break; case FN_NRTL: *mn = *mx = 2; break;
  }
  return 0;
}
static int parse_atom(P *p) {
  int t = peek(p);
  if (p->depth > 40) { perr(p, E_STACK); return 0; }
  if (is_digit_tok(t) || ((p->flags & CF_BASEN) && numval(t, 10) >= 0)) {
    int i = parse_number(p); if (p->err) return 0;
    if (p->flags & CF_BASEN) return i;
    /* sexagesimal d° m' s" */
    if (peek(p) == TK_DMSD) {
      p->pos++; int d = i, m = 0, s = 0;
      if (is_digit_tok(peek(p))) { m = parse_number(p); if (peek(p) == TK_DMSM) p->pos++; else { perr(p, E_SYNTAX); return 0; }
        if (is_digit_tok(peek(p))) { s = parse_number(p); if (peek(p) == TK_DMSS) p->pos++; else { perr(p, E_SYNTAX); return 0; } } }
      int r = mk(p, N_FN, 100, d, m, s, 0); return r; /* sub 100 = sexa */
    }
    return i;
  }
  switch (t) {
    case TK_LPAR: { p->pos++; p->depth++; int r = parse_or(p); p->depth--; if (p->err) return 0;
      if (peek(p) == TK_RPAR) p->pos++; else if (p->pos < p->end) { perr(p, E_SYNTAX); return 0; } return r; }
    case TK_PI: p->pos++; return mk(p, N_PI, 0, 0, 0, 0, 0);
    case TK_E: p->pos++; return mk(p, N_E, 0, 0, 0, 0, 0);
    case TK_ANS: p->pos++; return mk(p, N_ANS, 0, 0, 0, 0, 0);
    case TK_I: p->pos++; return mk(p, N_I, 0, 0, 0, 0, 0);
    case TK_RAN: p->pos++; return mk(p, N_RAN, 0, 0, 0, 0, 0);
    case TK_EXP10X: { p->pos++; int i = mk(p, N_CONST, 0, 0, 0, 0, 0); p->a->n[i].qn = 10; p->a->n[i].qd = 1; p->a->n[i].exact = 1; return i; }
    default: break;
  }
  if (t >= TK_VAR0 && t < TK_VAR0 + 9) {
    int v = t - TK_VAR0; p->pos++;
    if ((p->flags & CF_CELLS) && v < 5 && (is_digit_tok(peek(p)) || peek(p) == TK_DOLLAR)) {
      int absr = 0; if (peek(p) == TK_DOLLAR) { absr = 1; p->pos++; }
      int r = parse_number(p); if (p->err) return 0; return mk(p, N_CELL, absr, v, r, 0, 0);
    }
    return mk(p, N_VAR, v, 0, 0, 0, 0);
  }
  if ((p->flags & CF_CELLS) && t == TK_DOLLAR) {
    p->pos++; int v = peek(p) - TK_VAR0; if (v < 0 || v > 4) { perr(p, E_SYNTAX); return 0; } p->pos++;
    if (peek(p) == TK_DOLLAR) p->pos++;
    int r = parse_number(p); if (p->err) return 0; return mk(p, N_CELL, 2, v, r, 0, 0);
  }
  if (t >= TK_CONST0 && t < TK_CONST0 + 47) { p->pos++; return mk(p, N_CONSTK, t - TK_CONST0, 0, 0, 0, 0); }
  if (t >= TK_STAT0 && t < TK_STAT0 + 48) {
    int idx = t - TK_STAT0; p->pos++;
    if (idx >= 30 && idx <= 32) { int arg = parse_or(p); if (p->err) return 0; if (peek(p) == TK_RPAR) p->pos++; return mk(p, N_STAT, idx, arg, 0, 0, 0); }
    return mk(p, N_STAT, idx, 0, 0, 0, 0); }
  if (t >= TK_MATV0 && t < TK_MATV0 + 8) { p->pos++; return mk(p, N_MATV, t - TK_MATV0, 0, 0, 0, 0); }
  if (t >= TK_VECV0 && t < TK_VECV0 + 8) { p->pos++; return mk(p, N_VECV, t - TK_VECV0, 0, 0, 0, 0); }
  if (TK_IS_OPEN(t)) return parse_tpl(p);
  if (t >= TK_FUNC0 && t < TK_FUNC0 + FN_COUNT) {
    int f = t - TK_FUNC0; p->pos++; p->depth++;
    int args[4] = { 0, 0, 0, 0 }, na = 0, mn, mx; fn_nargs(f, &mn, &mx);
    if (f >= FN_SSUM && f <= FN_SMEAN) {
      int c0 = parse_atom(p); if (p->err) return 0; if (peek(p) != TK_COLON) { perr(p, E_SYNTAX); return 0; } p->pos++;
      int c1 = parse_atom(p); if (p->err) return 0; if (peek(p) == TK_RPAR) p->pos++; p->depth--;
      return mk(p, N_FN, f, c0, c1, 0, 0); }
    if (peek(p) == TK_RPAR && mn > 0) { perr(p, E_SYNTAX); return 0; }
    if (p->pos >= p->end) { perr(p, E_SYNTAX); return 0; }
    for (;;) {
      if (na >= 4) { perr(p, E_ARG); return 0; }
      args[na++] = parse_or(p); if (p->err) return 0;
      if (peek(p) == TK_COMMA) { p->pos++; continue; }
      break;
    }
    if (peek(p) == TK_RPAR) p->pos++; else if (p->pos < p->end) { perr(p, E_SYNTAX); return 0; }
    p->depth--;
    if (na < mn || na > mx) { perr(p, E_ARG); return 0; }
    return mk(p, N_FN, f, args[0], args[1], args[2], args[3]);
  }
  perr(p, E_SYNTAX); return 0;
}
/* postfix: ^, x2, x3, x-1, !, %, degree, eng symbols... */
static int parse_post(P *p) {
  int base = parse_atom(p); if (p->err) return 0;
  for (;;) {
    int t = peek(p);
    if (t == TK_POWO) { int e = parse_tpl(p); if (p->err) return 0; base = mk(p, N_BIN, '^', base, p->a->n[e].a[0], 0, 0); continue; }
    if (t == TK_CARET) {
      p->pos++; int neg = 0; if (peek(p) == TK_NEG) { neg = 1; p->pos++; }
      int e = parse_post(p); if (p->err) return 0; if (neg) e = mk(p, N_UN, '-', e, 0, 0, 0);
      return mk(p, N_BIN, '^', base, e, 0, 0);
    }
    if (t == TK_SQ || t == TK_CUBE || t == TK_INVX || t == TK_FACT || t == TK_PCT || t == TK_DEGU || t == TK_RADU || t == TK_GRAU) {
      p->pos++; base = mk(p, N_POST, t, base, 0, 0, 0); continue;
    }
    if (t >= TK_ENG0 && t < TK_ENG0 + 11) { p->pos++; base = mk(p, N_POST, t, base, 0, 0, 0); continue; }
    break;
  }
  return base;
}
static int parse_neg(P *p) {
  int t = peek(p);
  if (t == TK_NEG || t == TK_SUB) { if (t == TK_SUB && (p->flags & CF_BASEN) == 0 && p->pos != 0 && false) { } p->pos++; int e = parse_neg(p); if (p->err) return 0; return mk(p, N_UN, '-', e, 0, 0, 0); }
  if (t == TK_ADD) { p->pos++; return parse_neg(p); }
  if (t == TK_BD || t == TK_BH || t == TK_BB || t == TK_BO) {
    p->pos++; int save = jy_base_mode; jy_base_mode = t == TK_BH ? 1 : t == TK_BB ? 2 : t == TK_BO ? 3 : 0;
    int e = parse_post(p); jy_base_mode = save; return e;
  }
  return parse_post(p);
}
static int parse_unit(P *p) {
  int v = parse_neg(p); if (p->err) return 0;
  for (;;) {
    int t = peek(p);
    if (t >= TK_UNIT0 && t < TK_UNIT0 + 64) { p->pos++; v = mk(p, N_UNITK, t - TK_UNIT0, v, 0, 0, 0); continue; }
    if (t >= TK_STAT0 + 48 && t < TK_STAT0 + 53) { p->pos++; v = mk(p, N_STATPOST, t - TK_STAT0 - 48, v, 0, 0, 0); continue; }
    break;
  }
  return v;
}
static int parse_imp(P *p) {
  int v = parse_unit(p); if (p->err) return 0;
  while (p->pos < p->end && starts_atom(peek(p)) && !(is_digit_tok(peek(p)) && (p->flags & CF_BASEN))) {
    int r = parse_unit(p); if (p->err) return 0; v = mk(p, N_BIN, 'i', v, r, 0, 0);
  }
  return v;
}
static int parse_perm(P *p) {
  int v = parse_imp(p); if (p->err) return 0;
  for (;;) {
    int t = peek(p);
    if (t == TK_NPR || t == TK_NCR || t == TK_ANGLE) { p->pos++; int r = parse_imp(p); if (p->err) return 0; v = mk(p, N_BIN, t == TK_NPR ? 'P' : t == TK_NCR ? 'C' : 'A', v, r, 0, 0); }
    else break;
  }
  return v;
}
static int parse_dot(P *p) {
  int v = parse_perm(p); if (p->err) return 0;
  while (peek(p) == TK_DOT) { p->pos++; int r = parse_perm(p); if (p->err) return 0; v = mk(p, N_BIN, 'D', v, r, 0, 0); }
  return v;
}
static int parse_mul(P *p) {
  int v = parse_dot(p); if (p->err) return 0;
  for (;;) {
    int t = peek(p);
    if (t == TK_MUL || t == TK_DIV) { p->pos++; int r = parse_dot(p); if (p->err) return 0; v = mk(p, N_BIN, t == TK_MUL ? '*' : '/', v, r, 0, 0); }
    else break;
  }
  return v;
}
static int parse_add(P *p) {
  int v = parse_mul(p); if (p->err) return 0;
  for (;;) {
    int t = peek(p);
    if (t == TK_ADD || t == TK_SUB) { p->pos++; int r = parse_mul(p); if (p->err) return 0; v = mk(p, N_BIN, t == TK_ADD ? '+' : '-', v, r, 0, 0); }
    else break;
  }
  return v;
}
static int parse_and(P *p) {
  int v = parse_add(p); if (p->err) return 0;
  while (peek(p) == TK_AND) { p->pos++; int r = parse_add(p); if (p->err) return 0; v = mk(p, N_BIN, '&', v, r, 0, 0); }
  return v;
}
static int parse_or(P *p) {
  int v = parse_and(p); if (p->err) return 0;
  for (;;) {
    int t = peek(p);
    if (t == TK_OR || t == TK_XOR || t == TK_XNOR) { p->pos++; int r = parse_and(p); if (p->err) return 0; v = mk(p, N_BIN, t == TK_OR ? '|' : t == TK_XOR ? 'x' : 'n', v, r, 0, 0); }
    else break;
  }
  return v;
}
int jy_compile(const tok *t, int n, ast *a, int flags) {
  static P pp; P *p = &pp; memset(&p->match, 0xff, sizeof p->match); memset(&p->slot1, 0xff, sizeof p->slot1); memset(&p->slot2, 0xff, sizeof p->slot2);
  p->t = t; p->n = n; p->pos = 0; p->end = n; p->a = a; p->err = 0; p->errpos = 0; p->flags = flags; p->depth = 0; a->cnt = 0; a->root = 0; a->err = 0;
  mk(p, N_CONST, 0, 0, 0, 0, 0); /* node 0 = dummy zero */
  /* prescan templates */
  int stack[24], sp = 0;
  for (int i = 0; i < n; i++) {
    if (TK_IS_OPEN(t[i])) { if (sp >= 24) { a->err = E_STACK; a->errpos = i; return E_STACK; } stack[sp++] = i; }
    else if (t[i] == TK_SLOT) { if (!sp) { a->err = E_SYNTAX; a->errpos = i; return E_SYNTAX; } int o = stack[sp - 1]; if (p->slot1[o] < 0) p->slot1[o] = i; else p->slot2[o] = i; }
    else if (t[i] == TK_CLOSE) { if (!sp) { a->err = E_SYNTAX; a->errpos = i; return E_SYNTAX; } p->match[stack[--sp]] = i; }
  }
  if (sp) { a->err = E_SYNTAX; a->errpos = stack[sp - 1]; return E_SYNTAX; }
  if (n == 0) { a->err = E_SYNTAX; a->errpos = 0; return E_SYNTAX; }
  int r = parse_or(p);
  if (!p->err && p->pos < n) { p->errpos = p->pos; p->err = E_SYNTAX; }
  a->root = r; a->err = p->err; a->errpos = p->errpos; return p->err;
}

/* ---------- evaluator ---------- */
static int ev(const ast *a, int i, jv *o);
static void jv_cplx(jv *v, double re, double im) { v->t = V_CPLX; v->ex = EX_NONE; v->rows = v->cols = 0; v->x = re; v->y = im; }
static bool iscx(const jv *v) { return v->t == V_CPLX; }
static void tocx(const jv *a, double *re, double *im) { *re = a->x; *im = a->t == V_CPLX ? a->y : 0; }
static void csqrt(double x, double y, double *re, double *im) { double r = hypot(x, y); *re = sqrt((r + x) / 2); *im = sqrt((r - x) / 2); if (y < 0) *im = -*im; }
static int cx_ok(jv *o) { if (fabs(o->x) < 1e-14 * fabs(o->y) && o->x != 0) o->x = 0; if (!isfinite(o->x) || !isfinite(o->y) || fabs(o->x) >= 1e100 || fabs(o->y) >= 1e100) return E_MATH; if (fabs(o->y) < 1e-14 * fabs(o->x) && o->y != 0) o->y = 0; return E_OK; }

static double deg_of(double a) { return M.st.angle == ANG_DEG ? a : M.st.angle == ANG_RAD ? a * 180 / M_PI : a * 0.9; }
/* exact trig tables for multiples of 15 deg using ints: returns 1 if exact */
static int exact_trig(int fn, const jv *a, jv *o) {
  double d;
  if (M.st.angle == ANG_RAD) { if (a->ex != EX_PI) return 0; d = a->r.d ? (double)a->r.n * 180.0 / (double)a->r.d : 0; }
  else { if (!(a->ex == EX_ALG && a->q.n == 0)) return 0; d = (double)a->r.n / (double)a->r.d; if (M.st.angle == ANG_GRA) d *= 0.9; }
  double k = d / 15.0; if (fabs(k - llround(k)) > 1e-9 || fabs(d) > 1e7) return 0;
  long long m = ((llround(d) % 360) + 360) % 360;
  /* sin values table for multiples of 30 and 45 only */
  int s2, c2; /* values sin^2? use direct table with (num/den, sqrt) */
  (void)s2; (void)c2;
  struct { i64 rn, rd, qn, qd, s; } sv, cv;
  #define V(rn,rd,qn,qd,s) (typeof(sv)){rn,rd,qn,qd,s}
  long long q = m % 90; int quad = (int)(m / 90);
  typeof(sv) bs, bc;
  switch (q) {
    case 0: bs = V(0,1,0,1,0); bc = V(1,1,0,1,0); break;
    case 30: bs = V(1,2,0,1,0); bc = V(0,1,1,2,3); break;
    case 45: bs = V(0,1,1,2,2); bc = V(0,1,1,2,2); break;
    case 60: bs = V(0,1,1,2,3); bc = V(1,2,0,1,0); break;
    default: return 0;
  }
  switch (quad) { case 0: sv = bs; cv = bc; break; case 1: sv = bc; cv = bs; cv.rn = -cv.rn; cv.qn = -cv.qn; break;
    case 2: sv = bs; cv = bc; sv.rn = -sv.rn; sv.qn = -sv.qn; cv.rn = -cv.rn; cv.qn = -cv.qn; break;
    default: sv = bc; cv = bs; sv.rn = -sv.rn; sv.qn = -sv.qn; break; }
  typeof(sv) r = fn == FN_SIN ? sv : cv;
  if (fn == FN_TAN) {
    if (cv.rn == 0 && cv.qn == 0) return -1; /* undefined */
    jv sj, cj; sj.t = cj.t = V_REAL;
    jv_rat(&sj, 0, 1); jv_rat(&cj, 0, 1);
    sj.ex = cj.ex = EX_ALG; sj.r = jq_make(sv.rn, sv.rd); sj.q = jq_make(sv.qn, sv.qd); sj.s = sv.s; sj.x = (double)sv.rn / sv.rd + (double)sv.qn / sv.qd * sqrt((double)(sv.s ? sv.s : 1));
    cj.r = jq_make(cv.rn, cv.rd); cj.q = jq_make(cv.qn, cv.qd); cj.s = cv.s; cj.x = (double)cv.rn / cv.rd + (double)cv.qn / cv.qd * sqrt((double)(cv.s ? cv.s : 1));
    if (sj.q.n == 0) sj.s = 0; if (cj.q.n == 0) cj.s = 0;
    return jv_div(&sj, &cj, o) ? 0 : 1;
  }
  jv_rat(o, 0, 1); o->r = jq_make(r.rn, r.rd); o->q = jq_make(r.qn, r.qd); o->s = r.s; if (o->q.n == 0) o->s = 0;
  o->x = (double)r.rn / r.rd + (double)r.qn / r.qd * sqrt((double)(r.s ? r.s : 1));
  return 1;
}
static void ang_result(double rad, const jv *src, jv *o, bool exact_ok, double exact_deg) {
  (void)src;
  if (exact_ok) {
    if (M.st.angle == ANG_RAD) { jq r = jq_make((i64)llround(exact_deg), 180); jv_rat(o, 0, 1); o->ex = EX_PI; o->r = r; o->q = (jq){ 0, 1 }; o->s = 0; o->x = M_PI * (double)r.n / (double)r.d; return; }
    double v = M.st.angle == ANG_DEG ? exact_deg : exact_deg / 0.9; jv_rat(o, llround(v * 1000) , 1000); return;
  }
  jv_real(o, rad_to_angle(rad));
}
static int fn1(int f, const jv *a, jv *o) {
  double x = a->x, r;
  switch (f) {
    case FN_SIN: case FN_COS: case FN_TAN: {
      int e = exact_trig(f, a, o); if (e == 1) return E_OK; if (e == -1) return E_MATH;
      double rad = angle_to_rad(x);
      if (f == FN_TAN) {
        double d = deg_of(x); if (M.st.angle != ANG_RAD && fabs(fmod(d - 90, 180)) < 1e-12) return E_MATH;
        if (M.st.angle == ANG_RAD && fabs(cos(rad)) < 1e-13) return E_MATH;
      }
      r = f == FN_SIN ? sin(rad) : f == FN_COS ? cos(rad) : tan(rad);
      if (M.st.angle != ANG_RAD || fabs(r) < 1e-15) { if (fabs(r) < 1e-14) r = 0; if (fabs(fabs(r) - 1) < 1e-14) r = r < 0 ? -1 : 1; }
      jv_real(o, r); return E_OK;
    }
    case FN_ASIN: case FN_ACOS: {
      if (x < -1 || x > 1) return E_MATH;
      double rad = f == FN_ASIN ? asin(x) : acos(x);
      static const struct { double v; double deg_s, deg_c; } T[] = { {0,0,90},{0.5,30,60},{-0.5,-30,120},{1,90,0},{-1,-90,180} };
      for (int i = 0; i < 5; i++) if (a->ex == EX_ALG && a->q.n == 0 && fabs(a->x - T[i].v) < 1e-15) { ang_result(rad, a, o, true, f == FN_ASIN ? T[i].deg_s : T[i].deg_c); return E_OK; }
      jv_real(o, rad_to_angle(rad)); return E_OK;
    }
    case FN_ATAN: {
      double rad = atan(x);
      if (a->ex == EX_ALG && a->q.n == 0 && (fabs(x) == 1 || x == 0)) { ang_result(rad, a, o, true, x == 0 ? 0 : x > 0 ? 45 : -45); return E_OK; }
      jv_real(o, rad_to_angle(rad)); return E_OK;
    }
    case FN_SINH: jv_real(o, sinh(x)); return E_OK;
    case FN_COSH: jv_real(o, cosh(x)); return E_OK;
    case FN_TANH: jv_real(o, tanh(x)); return E_OK;
    case FN_ASINH: jv_real(o, asinh(x)); return E_OK;
    case FN_ACOSH: if (x < 1) return E_MATH; jv_real(o, acosh(x)); return E_OK;
    case FN_ATANH: if (x <= -1 || x >= 1) return E_MATH; jv_real(o, atanh(x)); return E_OK;
    case FN_LOG: if (x <= 0) return E_MATH;
      if (a->ex == EX_ALG && a->q.n == 0 && a->r.d == 1) { i64 n = a->r.n, k = 0; while (n % 10 == 0 && n > 1) { n /= 10; k++; } if (n == 1) { jv_rat(o, k, 1); return E_OK; } }
      jv_real(o, log10(x)); return E_OK;
    case FN_LN: if (x <= 0) return E_MATH; if (a->ex == EX_ALG && a->q.n == 0 && a->r.n == 1 && a->r.d == 1) { jv_rat(o, 0, 1); return E_OK; } jv_real(o, log(x)); return E_OK;
    case FN_EXP: { if (a->ex == EX_ALG && a->q.n == 0 && a->r.n == 0) { jv_rat(o, 1, 1); return E_OK; } r = exp(x); if (!isfinite(r) || r >= 1e100) return E_MATH; jv_real(o, r); return E_OK; }
    case FN_ABS: *o = *a; o->x = fabs(a->x); if (a->ex) { if (a->r.n < 0 || (a->ex == EX_ALG && a->q.n < 0 && a->x < 0)) { o->r.n = -a->r.n; o->q.n = -a->q.n; } } return E_OK;
    case FN_SQRT: return jv_sqrt(a, o);
    case FN_CBRT: {
      if (a->ex == EX_ALG && a->q.n == 0 && a->r.d == 1) { double c = cbrt((double)a->r.n); i64 ci = llround(c); if (ci * ci * ci == a->r.n) { jv_rat(o, ci, 1); return E_OK; } }
      jv_real(o, cbrt(x)); return E_OK; }
    case FN_RND: {
      if (M.st.fmt == FMT_NORM) { char b[40]; snprintf(b, sizeof b, "%.9e", x); jv_real(o, atof(b)); }
      else if (M.st.fmt == FMT_FIX) { char b[48]; snprintf(b, sizeof b, "%.*f", M.st.fmt_n, x); jv_real(o, atof(b)); }
      else { char b[48]; snprintf(b, sizeof b, "%.*e", M.st.fmt_n - 1, x); jv_real(o, atof(b)); }
      return E_OK; }
    case FN_NOT: { i64 v = (i64)x; jv_rat(o, (i64)(int32_t)(~(int32_t)v), 1); return E_OK; }
    case FN_NEGB: { i64 v = (i64)x; jv_rat(o, (i64)(int32_t)(-(int32_t)v), 1); return E_OK; }
  }
  return E_ARG;
}
static int fact(double x, jv *o) {
  if (x < 0 || x != floor(x) || x > 69) return E_MATH;
  double r = 1; for (int i = 2; i <= (int)x; i++) r *= i;
  if (x <= 20) { i64 v = 1; for (int i = 2; i <= (int)x; i++) v *= i; jv_rat(o, v, 1); } else jv_real(o, r);
  return E_OK;
}
static int nPr(double n, double r, bool comb, jv *o) {
  if (n != floor(n) || r != floor(r) || n < 0 || r < 0 || r > n || n >= 1e10) return E_MATH;
  double res = 1; int ri = (int)r; if (comb && ri > n / 2) ri = (int)(n - r);
  for (int i = 0; i < ri; i++) { res = comb ? res * (n - i) / (i + 1) : res * (n - i); }
  if (!comb) { res = 1; for (int i = 0; i < (int)r; i++) res *= (n - i); }
  if (res >= 1e100) return E_MATH;
  if (fabs(res) < 9e15) jv_rat(o, (i64)llround(res), 1); else jv_real(o, res);
  return E_OK;
}
static const unitconv *unit_get(int i) { return &UNITS[i]; }

static int mat_binop(int op, const jv *a, const jv *b, jv *o);
static int cx_binop(int op, const jv *a, const jv *b, jv *o);

static int binop(int op, const jv *a, const jv *b, jv *o) {
  if (a->t == V_MAT || a->t == V_VEC || b->t == V_MAT || b->t == V_VEC) return mat_binop(op, a, b, o);
  if (iscx(a) || iscx(b)) return cx_binop(op, a, b, o);
  switch (op) {
    case '+': return jv_add(a, b, o);
    case '-': return jv_sub(a, b, o);
    case '*': case 'i': return jv_mul(a, b, o);
    case '/': return jv_div(a, b, o);
    case '^': return jv_pow(a, b, o);
    case 'P': return nPr(a->x, b->x, false, o);
    case 'C': return nPr(a->x, b->x, true, o);
    case 'A': { double rad = angle_to_rad(b->x); jv_cplx(o, a->x * cos(rad), a->x * sin(rad)); return E_OK; }
    case '&': case '|': case 'x': case 'n': {
      int32_t u = (int32_t)(i64)a->x, v = (int32_t)(i64)b->x, r = op == '&' ? (u & v) : op == '|' ? (u | v) : op == 'x' ? (u ^ v) : ~(u ^ v);
      jv_rat(o, (i64)r, 1); return E_OK; }
    case 'D': return E_ARG;
  }
  return E_SYNTAX;
}
static int cx_binop(int op, const jv *a, const jv *b, jv *o) {
  double ar, ai, br, bi; tocx(a, &ar, &ai); tocx(b, &br, &bi);
  switch (op) {
    case '+': jv_cplx(o, ar + br, ai + bi); break;
    case '-': jv_cplx(o, ar - br, ai - bi); break;
    case '*': case 'i': jv_cplx(o, ar * br - ai * bi, ar * bi + ai * br); break;
    case '/': { double d = br * br + bi * bi; if (d == 0) return E_MATH; jv_cplx(o, (ar * br + ai * bi) / d, (ai * br - ar * bi) / d); break; }
    case '^': {
      if (ar == 0 && ai == 0) { if (br == 0 && bi == 0) return E_MATH; jv_cplx(o, 0, 0); break; }
      if (bi == 0 && br == floor(br) && fabs(br) <= 64) {
        double rr = 1, ri = 0, bb_r = ar, bb_i = ai; long e = (long)fabs(br);
        while (e) { if (e & 1) { double t = rr * bb_r - ri * bb_i; ri = rr * bb_i + ri * bb_r; rr = t; } e >>= 1; double t = bb_r * bb_r - bb_i * bb_i; bb_i = 2 * bb_r * bb_i; bb_r = t; }
        if (br < 0) { double d = rr * rr + ri * ri; double t = rr / d; ri = -ri / d; rr = t; }
        jv_cplx(o, rr, ri); break;
      }
      double lr = log(hypot(ar, ai)), th = atan2(ai, ar);
      double er = br * lr - bi * th, ei = bi * lr + br * th; double m = exp(er);
      jv_cplx(o, m * cos(ei), m * sin(ei)); break; }
    case 'A': { double rad = angle_to_rad(br); jv_cplx(o, ar * cos(rad), ar * sin(rad)); break; }
    default: return E_MATH;
  }
  return cx_ok(o);
}
static int mat_binop(int op, const jv *a, const jv *b, jv *o) {
  bool am = a->t == V_MAT || a->t == V_VEC, bm = b->t == V_MAT || b->t == V_VEC;
  if (a->t == V_VEC && b->t == V_VEC) {
    int n = a->cols;
    if (op == 'D') { if (b->cols != n) return E_DIM; double s = 0; for (int i = 0; i < n; i++) s += a->m[i] * b->m[i]; jv_real(o, s); return E_OK; }
    if (op == '+' || op == '-') { if (b->cols != n) return E_DIM; *o = *a; for (int i = 0; i < n; i++) o->m[i] = op == '+' ? a->m[i] + b->m[i] : a->m[i] - b->m[i]; return E_OK; }
    if (op == '*') { if (n != b->cols) return E_DIM; if (n == 3) { *o = *a; o->m[0] = a->m[1] * b->m[2] - a->m[2] * b->m[1]; o->m[1] = a->m[2] * b->m[0] - a->m[0] * b->m[2]; o->m[2] = a->m[0] * b->m[1] - a->m[1] * b->m[0]; return E_OK; }
      if (n == 2) { double z = a->m[0] * b->m[1] - a->m[1] * b->m[0]; *o = *a; o->cols = 3; o->m[0] = o->m[1] = 0; o->m[2] = z; return E_OK; } return E_DIM; }
    return E_DIM;
  }
  if (am && bm) {
    if (a->t != b->t) return E_DIM;
    if (op == '+' || op == '-') { if (a->rows != b->rows || a->cols != b->cols) return E_DIM; *o = *a; for (int i = 0; i < a->rows * a->cols; i++) o->m[i] = op == '+' ? a->m[i] + b->m[i] : a->m[i] - b->m[i]; return E_OK; }
    if (op == '*' || op == 'i') {
      if (a->cols != b->rows) return E_DIM; jv t; t.t = V_MAT; t.ex = 0; t.rows = a->rows; t.cols = b->cols; t.x = t.y = 0;
      for (int i = 0; i < a->rows; i++) for (int j = 0; j < b->cols; j++) { double s = 0; for (int k = 0; k < a->cols; k++) s += a->m[i * a->cols + k] * b->m[k * b->cols + j]; t.m[i * t.cols + j] = s; }
      *o = t; return E_OK; }
    return E_DIM;
  }
  const jv *m = am ? a : b, *s = am ? b : a; int n = m->rows * m->cols; if (m->t == V_VEC) n = m->cols;
  if (s->t == V_CPLX) return E_MATH;
  *o = *m;
  if (op == '*' || op == 'i') { for (int i = 0; i < n; i++) o->m[i] = m->m[i] * s->x; return E_OK; }
  if (op == '/' && am) { if (s->x == 0) return E_MATH; for (int i = 0; i < n; i++) o->m[i] = m->m[i] / s->x; return E_OK; }
  if (op == '^' && am && m->t == V_MAT && s->x == floor(s->x)) {
    if (m->rows != m->cols) return E_DIM; int k = (int)s->x, dim = m->rows;
    jv base = *m, acc = *m; for (int i = 0; i < dim * dim; i++) acc.m[i] = (i / dim == i % dim);
    if (k < 0) return E_MATH; while (k--) { jv t; int e = mat_binop('*', &acc, &base, &t); if (e) return e; acc = t; }
    *o = acc; return E_OK; }
  return E_DIM;
}
static double matdet(const double *a, int n) {
  double m[16]; memcpy(m, a, n * n * sizeof(double)); double det = 1;
  for (int c = 0; c < n; c++) {
    int p = c; for (int r = c + 1; r < n; r++) if (fabs(m[r * n + c]) > fabs(m[p * n + c])) p = r;
    if (fabs(m[p * n + c]) < 1e-300) return 0;
    if (p != c) { for (int k = 0; k < n; k++) { double t = m[c * n + k]; m[c * n + k] = m[p * n + k]; m[p * n + k] = t; } det = -det; }
    det *= m[c * n + c];
    for (int r = c + 1; r < n; r++) { double f = m[r * n + c] / m[c * n + c]; for (int k = c; k < n; k++) m[r * n + k] -= f * m[c * n + k]; }
  }
  return det;
}
static int matinv(const double *a, int n, double *out) {
  double m[16], inv[16]; memcpy(m, a, n * n * sizeof(double));
  for (int i = 0; i < n * n; i++) inv[i] = (i / n == i % n);
  for (int c = 0; c < n; c++) {
    int p = c; for (int r = c + 1; r < n; r++) if (fabs(m[r * n + c]) > fabs(m[p * n + c])) p = r;
    if (fabs(m[p * n + c]) < 1e-13) return E_MATH;
    if (p != c) for (int k = 0; k < n; k++) { double t = m[c * n + k]; m[c * n + k] = m[p * n + k]; m[p * n + k] = t; t = inv[c * n + k]; inv[c * n + k] = inv[p * n + k]; inv[p * n + k] = t; }
    double d = m[c * n + c]; for (int k = 0; k < n; k++) { m[c * n + k] /= d; inv[c * n + k] /= d; }
    for (int r = 0; r < n; r++) if (r != c) { double f = m[r * n + c]; for (int k = 0; k < n; k++) { m[r * n + k] -= f * m[c * n + k]; inv[r * n + k] -= f * inv[c * n + k]; } }
  }
  memcpy(out, inv, n * n * sizeof(double)); return E_OK;
}

static void set_var_x(double v) { M.var[6] = v; M.varex[6] = 0; }
static int eval_numeric_fn(const ast *a, int fi, double x, double *out) {
  jv save; jv_real(&save, M.var[6]); double sx = M.var[6]; uint8_t se = M.varex[6]; jq sq = M.varq[6];
  set_var_x(x); jv r; int e = ev(a, fi, &r);
  M.var[6] = sx; M.varex[6] = se; M.varq[6] = sq; (void)save;
  if (e) return e; if (r.t != V_REAL) return E_MATH; *out = r.x; return E_OK;
}
static double INT_TOL = 1e-11;
static int integrate(const ast *a, int fi, double lo, double hi, double *out) {
  /* adaptive Gauss-Kronrod G7K15 */
  static const double xgk[8] = { 0.991455371120812639206854697526329, 0.949107912342758524526189684047851, 0.864864423359769072789712788640926, 0.741531185599394439863864773280788, 0.586087235467691130294144838258730, 0.405845151377397166906606412076961, 0.207784955007898467600689403773245, 0.000000000000000000000000000000000 };
  static const double wgk[8] = { 0.022935322010529224963732008058970, 0.063092092629978553290700663189204, 0.104790010322250183839876322541518, 0.140653259715525918745189590510238, 0.169004726639267902826583426598550, 0.190350578064785409913256402421014, 0.204432940075298892414161999234649, 0.209482141084727828012999174891714 };
  static const double wg[4] = { 0.129484966168869693270611432679082, 0.279705391489276667901467771423780, 0.381830050505118944950369775488975, 0.417959183673469387755102040816327 };
  struct seg { double a, b, I, err; } st[64]; int ns = 0, conv = 0; double total = 0, lasterr = 0;
  #define GK(A, B, RI, RE) do { double c = 0.5 * ((A) + (B)), h = 0.5 * ((B) - (A)), fc, f1, f2, rk, rg; int e_; \
    if ((e_ = eval_numeric_fn(a, fi, c, &fc))) return e_; rk = fc * wgk[7]; rg = fc * wg[3]; \
    for (int j = 0; j < 7; j++) { double dx = h * xgk[j]; if ((e_ = eval_numeric_fn(a, fi, c - dx, &f1)) || (e_ = eval_numeric_fn(a, fi, c + dx, &f2))) return e_; \
      rk += wgk[j] * (f1 + f2); if (j & 1) rg += wg[j >> 1] * (f1 + f2); } \
    (RI) = rk * h; (RE) = fabs((rk - rg) * h); } while (0)
  if (lo == hi) { *out = 0; return E_OK; }
  double sign = 1; if (lo > hi) { double t = lo; lo = hi; hi = t; sign = -1; }
  /* initial split in 4 */
  for (int i = 0; i < 4; i++) { st[ns].a = lo + (hi - lo) * i / 4; st[ns].b = lo + (hi - lo) * (i + 1) / 4; GK(st[ns].a, st[ns].b, st[ns].I, st[ns].err); ns++; }
  for (int it = 0; it < 28; it++) {
    total = 0; double err = 0; int w = 0; for (int i = 0; i < ns; i++) { total += st[i].I; err += st[i].err; if (st[i].err > st[w].err) w = i; }
    if (err <= INT_TOL * (fabs(total) > 1e-3 ? fabs(total) : 1e-3)) { conv = 1; break; } lasterr = err; if (ns >= 62) break;
    double m = 0.5 * (st[w].a + st[w].b); struct seg l = { st[w].a, m, 0, 0 }, r = { m, st[w].b, 0, 0 };
    GK(l.a, l.b, l.I, l.err); GK(r.a, r.b, r.I, r.err); st[w] = l; st[ns++] = r;
  }
  total = 0; for (int i = 0; i < ns; i++) total += st[i].I;
  *out = sign * total; if (!isfinite(total)) return E_MATH; if (!conv && lasterr > 1e-6 * (fabs(total) > 1e-3 ? fabs(total) : 1e-3)) return E_TIME; return E_OK;
}
static int apply_post(int t, const jv *a, jv *o) {
  switch (t) {
    case TK_SQ: return binop('*', a, a, o);
    case TK_CUBE: { jv t2; int e = binop('*', a, a, &t2); if (e) return e; return binop('*', &t2, a, o); }
    case TK_INVX: {
      if (a->t == V_MAT) { if (a->rows != a->cols) return E_DIM; *o = *a; return matinv(a->m, a->rows, o->m); }
      jv one; jv_rat(&one, 1, 1); return binop('/', &one, a, o); }
    case TK_FACT: return fact(a->x, o);
    case TK_PCT: { jv h; jv_rat(&h, 1, 100); return binop('*', a, &h, o); }
    case TK_DEGU: { if (M.st.angle == ANG_DEG) { *o = *a; return E_OK; } jv_real(o, a->x * (M.st.angle == ANG_RAD ? M_PI / 180 : 10.0 / 9)); return E_OK; }
    case TK_RADU: { if (M.st.angle == ANG_RAD) { *o = *a; return E_OK; } jv_real(o, a->x * (M.st.angle == ANG_DEG ? 180 / M_PI : 200 / M_PI)); return E_OK; }
    case TK_GRAU: { if (M.st.angle == ANG_GRA) { *o = *a; return E_OK; } jv_real(o, a->x * (M.st.angle == ANG_DEG ? 0.9 : M_PI / 200)); return E_OK; }
  }
  if (t >= TK_ENG0 && t < TK_ENG0 + 11) {
    static const int ex[11] = { -3, -6, -9, -12, -15, 3, 6, 9, 12, 15, 18 }; int k = ex[t - TK_ENG0];
    jv f; if (k > 0) { i64 p = 1; for (int i = 0; i < k && i < 18; i++) p *= 10; jv_rat(&f, p, 1); } else { i64 p = 1; for (int i = 0; i < -k; i++) p *= 10; jv_rat(&f, 1, p); }
    return binop('*', a, &f, o);
  }
  return E_SYNTAX;
}
static int ev_call_user(const ast *unused, int which, const jv *arg, jv *o) {
  (void)unused;
  const tok *t = which ? M.gx : M.fx; int n = which ? M.gxn : M.fxn;
  if (n == 0) return E_NDEF;
  if (jy_eval_depth > 3) return E_CIRC;
  static ast ua[4]; ast *ca = &ua[jy_eval_depth]; jy_eval_depth++;
  int e = jy_compile(t, n, ca, jy_flags_active);
  if (!e) {
    double sx = M.var[6]; uint8_t se = M.varex[6]; jq sq = M.varq[6];
    M.var[6] = arg->x; M.varex[6] = arg->ex ? 1 : 0; if (arg->ex == EX_ALG && arg->q.n == 0) M.varq[6] = arg->r; else M.varex[6] = 0;
    e = ev(ca, ca->root, o);
    M.var[6] = sx; M.varex[6] = se; M.varq[6] = sq;
  }
  jy_eval_depth--; return e;
}
int jy_flags_active = 0;

static int evn(const ast *a, const node *nd, jv *o);
static int ev(const ast *a, int i, jv *o) { return evn(a, &a->n[i], o); }
static int evn(const ast *a, const node *nd, jv *o) {
  jv x, y, z; int e;
  switch (nd->op) {
    case N_CONST:
      if (nd->exact) jv_rat(o, nd->qn, nd->qd); else jv_real(o, nd->x);
      if (jy_flags_active & CF_BASEN) { jv_rat(o, nd->qn, 1); }
      return E_OK;
    case N_VAR: {
      int v = nd->sub; if (M.varex[v]) jv_rat(o, M.varq[v].n, M.varq[v].d); else jv_real(o, M.var[v]); return E_OK; }
    case N_ANS: *o = M.ans; return E_OK;
    case N_PI: jv_rat(o, 1, 1); o->ex = EX_PI; o->r = (jq){ 1, 1 }; o->q = (jq){ 0, 1 }; o->s = 0; o->x = M_PI; return E_OK;
    case N_E: jv_real(o, M_E); return E_OK;
    case N_I: jv_cplx(o, 0, 1); return E_OK;
    case N_RAN: jv_rat(o, (i64)llround(jy_rand() * 1000), 1000); return E_OK;
    case N_CONSTK: jv_real(o, SCONST[nd->sub].val); return E_OK;
    case N_MATV: { int k = nd->sub; if (k < 5 && M.matdef[k]) { o->t = V_MAT; o->ex = 0; o->rows = M.matr[k]; o->cols = M.matc[k]; o->x = o->y = 0; memcpy(o->m, M.mat[k], sizeof o->m); return E_OK; } return E_NDEF; }
    case N_VECV: { int k = nd->sub; if (k < 5 && M.vecdef[k]) { o->t = V_VEC; o->ex = 0; o->rows = 1; o->cols = M.vecn[k]; o->x = o->y = 0; memset(o->m, 0, sizeof o->m); memcpy(o->m, M.vec[k], M.vecn[k] * sizeof(double)); return E_OK; } return E_NDEF; }
    case N_STAT: if (!jy_stat_hook) return E_SYNTAX; if (nd->a[0]) { if ((e = ev(a, nd->a[0], &x))) return e; return jy_stat_hook(nd->sub, &x, o); } return jy_stat_hook(nd->sub, NULL, o);
    case N_STATPOST: { if ((e = ev(a, nd->a[0], &x))) return e; if (!jy_stat_hook) return E_SYNTAX; return jy_stat_hook(100 + nd->sub, &x, o); }
    case N_CELL: {
      if (!jy_cell_hook) return E_SYNTAX;
      int col = nd->a[0], row; if ((e = ev(a, nd->a[1], &x))) return e; row = (int)x.x;
      return jy_cell_hook(col, row, o); }
    case N_UN: if ((e = ev(a, nd->a[0], &x))) return e;
      if (x.t == V_MAT || x.t == V_VEC) { *o = x; int n = x.t == V_VEC ? x.cols : x.rows * x.cols; for (int k = 0; k < n; k++) o->m[k] = -x.m[k]; return E_OK; }
      if (x.t == V_CPLX) { jv_cplx(o, -x.x, -x.y); return E_OK; }
      { jv zero; jv_rat(&zero, 0, 1); return jv_sub(&zero, &x, o); }
    case N_BIN: {
      if ((e = ev(a, nd->a[0], &x))) return e; if ((e = ev(a, nd->a[1], &y))) return e;
      if (nd->sub == '^' && x.t == V_REAL && y.t == V_REAL && x.x < 0 && y.x != floor(y.x) && (jy_flags_active & CF_COMPLEX)) { jv_cplx(&x, x.x, 0); }
      /* percent-aware add/sub: handled in post via node form? keep numeric */
      return binop(nd->sub, &x, &y, o); }
    case N_POST: if ((e = ev(a, nd->a[0], &x))) return e;
      if (nd->sub == TK_PCT && x.t == V_REAL) { jv h; jv_rat(&h, 1, 100); return jv_mul(&x, &h, o); }
      return apply_post(nd->sub, &x, o);
    case N_UNITK: {
      if ((e = ev(a, nd->a[0], &x))) return e; const unitconv *u = unit_get(nd->sub);
      jv_real(o, x.x * u->mul + u->add);
      if (u->add == 0 && x.ex == EX_ALG && x.q.n == 0) { /* keep decimals */ }
      return E_OK; }
    case N_TPL: {
      switch (nd->sub) {
        case TK_FRAC: if ((e = ev(a, nd->a[0], &x)) || (e = ev(a, nd->a[1], &y))) return e; return binop('/', &x, &y, o);
        case TK_MIXED: if ((e = ev(a, nd->a[0], &x)) || (e = ev(a, nd->a[1], &y)) || (e = ev(a, nd->a[2], &z))) return e;
          { jv f; if ((e = binop('/', &y, &z, &f))) return e; return binop('+', &x, &f, o); }
        case TK_SQRTO: if ((e = ev(a, nd->a[0], &x))) return e;
          if (x.t == V_CPLX || (x.x < 0 && (jy_flags_active & CF_COMPLEX))) { double a_, b_; csqrt(x.x, x.t == V_CPLX ? x.y : 0, &a_, &b_); jv_cplx(o, a_, b_); return cx_ok(o); }
          return jv_sqrt(&x, o);
        case TK_NROOTO: { if ((e = ev(a, nd->a[0], &x)) || (e = ev(a, nd->a[1], &y))) return e;
          /* a[0] = index, a[1] = radicand */
          if (x.x == 0) return E_MATH; double idx = x.x, v = y.x; double r;
          if (v < 0) { if (idx == floor(idx) && ((long long)idx & 1)) r = -pow(-v, 1.0 / idx); else return E_MATH; } else r = pow(v, 1.0 / idx);
          if (y.ex == EX_ALG && y.q.n == 0 && x.ex == EX_ALG && x.q.n == 0 && x.r.d == 1 && x.r.n >= 2 && x.r.n <= 6) {
            double rr = round(r); if (fabs(rr - r) < 1e-12 * fabs(r)) { double chk = pow(rr, (double)x.r.n); if (fabs(chk - v) < 1e-9 * fabs(v)) { jv_rat(o, (i64)rr, 1); return E_OK; } }
          }
          jv_real(o, r); return E_OK; }
        case TK_POWO: return E_SYNTAX;
        case TK_ABSO: if ((e = ev(a, nd->a[0], &x))) return e; return fn1(FN_ABS, &x, o) ? E_ARG : (x.t == V_CPLX ? (jv_real(o, hypot(x.x, x.y)), E_OK) : E_OK);
        case TK_LOGABO: { if ((e = ev(a, nd->a[0], &x)) || (e = ev(a, nd->a[1], &y))) return e; if (x.x <= 0 || x.x == 1 || y.x <= 0) return E_MATH;
          double r = log(y.x) / log(x.x); double rr = round(r); if (fabs(r - rr) < 1e-12 && fabs(pow(x.x, rr) - y.x) < 1e-9 * y.x) { jv_rat(o, (i64)rr, 1); return E_OK; } jv_real(o, r); return E_OK; }
        case TK_DDXO: { if ((e = ev(a, nd->a[1], &y))) return e; double h = 1e-5 * (fabs(y.x) > 1 ? fabs(y.x) : 1), f1, f2, f3, f4;
          if ((e = eval_numeric_fn(a, nd->a[0], y.x + h, &f1)) || (e = eval_numeric_fn(a, nd->a[0], y.x - h, &f2)) || (e = eval_numeric_fn(a, nd->a[0], y.x + 2 * h, &f3)) || (e = eval_numeric_fn(a, nd->a[0], y.x - 2 * h, &f4))) return e;
          double d = (8 * (f1 - f2) - (f3 - f4)) / (12 * h); double rd = round(d); if (fabs(d - rd) < 1e-7 * (fabs(d) > 1 ? fabs(d) : 1)) d = rd; jv_real(o, d); if (d == rd && fabs(d) < 1e12) jv_rat(o, (i64)rd, 1); return E_OK; }
        case TK_INTO: { double lo, hi; if ((e = ev(a, nd->a[1], &x)) || (e = ev(a, nd->a[2], &y))) return e;
          lo = x.x; hi = y.x; double r; if ((e = integrate(a, nd->a[0], lo, hi, &r))) return e; double rr = round(r);
          if (fabs(r - rr) < 1e-9 * (fabs(r) > 1 ? fabs(r) : 1) && fabs(rr) < 1e12) jv_rat(o, (i64)rr, 1); else jv_real(o, r); return E_OK; }
        case TK_SUMO: { if ((e = ev(a, nd->a[1], &x)) || (e = ev(a, nd->a[2], &y))) return e;
          double lo = x.x, hi = y.x; if (lo != floor(lo) || hi != floor(hi) || lo > hi) return E_ARG; if (hi - lo > 1e7) return E_MATH;
          jv acc; jv_rat(&acc, 0, 1);
          for (double k = lo; k <= hi; k += 1) { jv term; double sx = M.var[6]; uint8_t se = M.varex[6]; jq sq = M.varq[6]; M.var[6] = k; M.varex[6] = 1; M.varq[6] = (jq){ (i64)k, 1 };
            e = ev(a, nd->a[0], &term); M.var[6] = sx; M.varex[6] = se; M.varq[6] = sq; if (e) return e; jv t2; if ((e = binop('+', &acc, &term, &t2))) return e; acc = t2; }
          *o = acc; return E_OK; }
      }
      return E_SYNTAX; }
    case N_FN: {
      int f = nd->sub;
      if (f == FN_INTL || f == FN_DDXL || f == FN_SUML || f == FN_NRTL) {
        node n2 = *nd; n2.op = N_TPL; n2.sub = f == FN_INTL ? TK_INTO : f == FN_DDXL ? TK_DDXO : f == FN_SUML ? TK_SUMO : TK_NROOTO;
        if (f == FN_INTL && nd->a[3]) { jv tv; if ((e = ev(a, nd->a[3], &tv))) return e; double tl = fabs(tv.x); INT_TOL = tl < 1e-14 ? 1e-14 : tl > 1e-2 ? 1e-2 : tl; int r = evn(a, &n2, o); INT_TOL = 1e-11; return r; }
        return evn(a, &n2, o); }
      if (f == 100) { /* sexagesimal d m s */
        if ((e = ev(a, nd->a[0], &x)) || (e = ev(a, nd->a[1], &y)) || (e = ev(a, nd->a[2], &z))) return e;
        jv_real(o, x.x + y.x / 60.0 + z.x / 3600.0); return E_OK; }
      if (f >= FN_SSUM && f <= FN_SMEAN) {
        const node *n0 = &a->n[nd->a[0]], *n1 = &a->n[nd->a[1]]; jv r0, r1;
        if (n0->op != N_CELL || n1->op != N_CELL) return E_SYNTAX;
        if ((e = ev(a, n0->a[1], &r0)) || (e = ev(a, n1->a[1], &r1))) return e;
        int c0 = n0->a[0], c1 = n1->a[0], w0 = (int)r0.x, w1 = (int)r1.x; if (c0 > c1) { int q = c0; c0 = c1; c1 = q; } if (w0 > w1) { int q = w0; w0 = w1; w1 = q; }
        double sum = 0, mn = 1e300, mx = -1e300; int cnt = 0;
        for (int c = c0; c <= c1; c++) for (int r = w0; r <= w1; r++) { jv cv; if ((e = jy_cell_hook ? jy_cell_hook(c, r, &cv) : E_SYNTAX)) return e; sum += cv.x; if (cv.x < mn) mn = cv.x; if (cv.x > mx) mx = cv.x; cnt++; }
        double res = f == FN_SSUM ? sum : f == FN_SMIN ? mn : f == FN_SMAX ? mx : sum / cnt;
        if (res == floor(res) && fabs(res) < 1e12) jv_rat(o, (i64)res, 1); else jv_real(o, res); return E_OK; }
      if (f == FN_RANINT) { if ((e = ev(a, nd->a[0], &x)) || (e = ev(a, nd->a[1], &y))) return e; if (x.x > y.x) return E_ARG; jv_rat(o, jy_randint((int)x.x, (int)y.x), 1); return E_OK; }
      if (f == FN_F || f == FN_G) { if ((e = ev(a, nd->a[0], &x))) return e; return ev_call_user(a, f == FN_G, &x, o); }
      if ((e = ev(a, nd->a[0], &x))) return e;
      if (f == FN_LOGAB || (f == FN_LOG && nd->a[1])) {
        if (f == FN_LOG) { if ((e = ev(a, nd->a[1], &y))) return e; /* log(a, b) = log_a b */
          if (x.x <= 0 || x.x == 1 || y.x <= 0) return E_MATH; double r = log(y.x) / log(x.x), rr = round(r); if (fabs(r - rr) < 1e-12 && fabs(pow(x.x, rr) - y.x) < 1e-9 * y.x) { jv_rat(o, (i64)rr, 1); return E_OK; } jv_real(o, r); return E_OK; }
      }
      if (f == FN_POL || f == FN_REC) {
        if ((e = ev(a, nd->a[1], &y))) return e; double r1, r2;
        if (f == FN_POL) { r1 = hypot(x.x, y.x); r2 = rad_to_angle(atan2(y.x, x.x)); }
        else { double rad = angle_to_rad(y.x); r1 = x.x * cos(rad); r2 = x.x * sin(rad); if (fabs(r1) < 1e-14) r1 = 0; if (fabs(r2) < 1e-14) r2 = 0; }
        M.var[6] = r1; M.varex[6] = 0; M.var[7] = r2; M.varex[7] = 0; jv_real(o, r1); o->t = V_VEC; o->rows = 1; o->cols = 2; o->m[0] = r1; o->m[1] = r2; return E_OK; }
      if (x.t == V_CPLX) {
        switch (f) {
          case FN_ABS: jv_real(o, hypot(x.x, x.y)); return E_OK;
          case FN_ARG: jv_real(o, rad_to_angle(atan2(x.y, x.x))); return E_OK;
          case FN_CONJ: jv_cplx(o, x.x, -x.y); return E_OK;
          case FN_REP: jv_real(o, x.x); return E_OK;
          case FN_IMP: jv_real(o, x.y); return E_OK;
          case FN_SQRT: { double a_, b_; csqrt(x.x, x.y, &a_, &b_); jv_cplx(o, a_, b_); return E_OK; }
          case FN_LN: jv_cplx(o, log(hypot(x.x, x.y)), atan2(x.y, x.x)); return E_OK;
          case FN_EXP: jv_cplx(o, exp(x.x) * cos(x.y), exp(x.x) * sin(x.y)); return E_OK;
          case FN_SIN: jv_cplx(o, sin(x.x) * cosh(x.y), cos(x.x) * sinh(x.y)); return E_OK;
          case FN_COS: jv_cplx(o, cos(x.x) * cosh(x.y), -sin(x.x) * sinh(x.y)); return E_OK;
        }
        return E_MATH;
      }
      if (f == FN_ARG || f == FN_CONJ || f == FN_REP || f == FN_IMP) {
        if (f == FN_ARG) { jv_real(o, x.x >= 0 ? 0 : rad_to_angle(M_PI)); return E_OK; }
        if (f == FN_IMP) { jv_rat(o, 0, 1); return E_OK; } *o = x; return E_OK; }
      if (x.t == V_MAT) {
        if (f == FN_DET) { if (x.rows != x.cols) return E_DIM; jv_real(o, matdet(x.m, x.rows)); double d = o->x, dr = round(d); if (fabs(d - dr) < 1e-9 * (fabs(d) > 1 ? fabs(d) : 1)) jv_rat(o, (i64)dr, 1); return E_OK; }
        if (f == FN_TRN) { *o = x; o->rows = x.cols; o->cols = x.rows; for (int r = 0; r < x.rows; r++) for (int c = 0; c < x.cols; c++) o->m[c * o->cols + r] = x.m[r * x.cols + c]; return E_OK; }
        if (f == FN_ABS) return E_MATH;
      }
      if (x.t == V_VEC) {
        if (f == FN_ABS) { double s = 0; for (int k = 0; k < x.cols; k++) s += x.m[k] * x.m[k]; jv_real(o, sqrt(s)); return E_OK; }
        if (f == FN_UNITV) { double s = 0; for (int k = 0; k < x.cols; k++) s += x.m[k] * x.m[k]; s = sqrt(s); if (s == 0) return E_MATH; *o = x; for (int k = 0; k < x.cols; k++) o->m[k] /= s; return E_OK; }
      }
      if (f == FN_IDENT) { int n = (int)x.x; if (n < 1 || n > 4) return E_ARG; o->t = V_MAT; o->ex = 0; o->rows = o->cols = n; o->x = o->y = 0; memset(o->m, 0, sizeof o->m); for (int k = 0; k < n; k++) o->m[k * n + k] = 1; return E_OK; }
      if (f == FN_DOTP || f == FN_ANGLE) { if ((e = ev(a, nd->a[1], &y))) return e;
        if (x.t != V_VEC || y.t != V_VEC) return E_ARG; if (x.cols != y.cols) return E_DIM; double d = 0, m1 = 0, m2 = 0; for (int k = 0; k < x.cols; k++) { d += x.m[k] * y.m[k]; m1 += x.m[k] * x.m[k]; m2 += y.m[k] * y.m[k]; }
        if (f == FN_DOTP) { jv_real(o, d); return E_OK; } if (m1 == 0 || m2 == 0) return E_MATH; double c = d / sqrt(m1 * m2); if (c > 1) c = 1; if (c < -1) c = -1; jv_real(o, rad_to_angle(acos(c))); return E_OK; }
      if (x.t != V_REAL) return E_ARG;
      return fn1(f, &x, o); }
  }
  return E_SYNTAX;
}
int jy_eval(const ast *a, jv *out) { return ev(a, a->root, out); }
int jy_eval_toks(const tok *t, int n, jv *out, int *errpos, int flags) {
  static ast AS[8]; static int lvl; if (lvl >= 8) return E_STACK; ast *A = &AS[lvl++]; int sv = jy_flags_active; jy_flags_active = flags; int e = jy_compile(t, n, A, flags);
  if (e) { if (errpos) *errpos = A->errpos; lvl--; jy_flags_active = sv; return e; }
  e = jy_eval(A, out); if (errpos) *errpos = 0; lvl--; jy_flags_active = sv; return e;
}

/* ---------- ASCII text -> tokens (tests, constants entry) ---------- */
static const struct { const char *s; tok t; } NAMES[] = {
  { "asinh(", TK_FUNC0 + FN_ASINH }, { "acosh(", TK_FUNC0 + FN_ACOSH }, { "atanh(", TK_FUNC0 + FN_ATANH },
  { "asin(", TK_FUNC0 + FN_ASIN }, { "acos(", TK_FUNC0 + FN_ACOS }, { "atan(", TK_FUNC0 + FN_ATAN },
  { "sinh(", TK_FUNC0 + FN_SINH }, { "cosh(", TK_FUNC0 + FN_COSH }, { "tanh(", TK_FUNC0 + FN_TANH },
  { "sin(", TK_FUNC0 + FN_SIN }, { "cos(", TK_FUNC0 + FN_COS }, { "tan(", TK_FUNC0 + FN_TAN },
  { "log(", TK_FUNC0 + FN_LOG }, { "ln(", TK_FUNC0 + FN_LN }, { "abs(", TK_FUNC0 + FN_ABS }, { "sqrt(", TK_FUNC0 + FN_SQRT },
  { "cbrt(", TK_FUNC0 + FN_CBRT }, { "rnd(", TK_FUNC0 + FN_RND }, { "pol(", TK_FUNC0 + FN_POL }, { "rec(", TK_FUNC0 + FN_REC },
  { "ranint(", TK_FUNC0 + FN_RANINT }, { "det(", TK_FUNC0 + FN_DET }, { "trn(", TK_FUNC0 + FN_TRN }, { "arg(", TK_FUNC0 + FN_ARG },
  { "conj(", TK_FUNC0 + FN_CONJ }, { "rep(", TK_FUNC0 + FN_REP }, { "imp(", TK_FUNC0 + FN_IMP }, { "f(", TK_FUNC0 + FN_F }, { "g(", TK_FUNC0 + FN_G },
  { "exp(", TK_FUNC0 + FN_EXP }, { "intl(", TK_FUNC0 + FN_INTL }, { "ddxl(", TK_FUNC0 + FN_DDXL }, { "suml(", TK_FUNC0 + FN_SUML }, { "nrt(", TK_FUNC0 + FN_NRTL }, { "Sum(", TK_FUNC0 + FN_SSUM },{ "Min(", TK_FUNC0 + FN_SMIN },{ "Max(", TK_FUNC0 + FN_SMAX },{ "Mean(", TK_FUNC0 + FN_SMEAN }, { "pi", TK_PI }, { "Ans", TK_ANS }, { "npr", TK_NPR }, { "ncr", TK_NCR }, { "and", TK_AND }, { "or", TK_OR }, { "xor", TK_XOR },
  { "xnor", TK_XNOR }, { "MatA", TK_MATV0 }, { "MatB", TK_MATV0 + 1 }, { "MatC", TK_MATV0 + 2 }, { "MatD", TK_MATV0 + 3 }, { "MatAns", TK_MATV0 + 4 },
  { "VctA", TK_VECV0 }, { "VctB", TK_VECV0 + 1 }, { "VctC", TK_VECV0 + 2 }, { "VctD", TK_VECV0 + 3 }, { "dot", TK_DOT },
  { "sqr{", TK_SQRTO }, { "frac{", TK_FRAC }, { "pow{", TK_POWO }, { "int{", TK_INTO }, { "sum{", TK_SUMO }, { "ddx{", TK_DDXO }, { "|", TK_SLOT }, { "}", TK_CLOSE },
  { "mix{", TK_MIXED }, { "nrt{", TK_NROOTO }, { "abs{", TK_ABSO }, { "lgb{", TK_LOGABO }, { "ENGk", TK_ENG0 + 5 }, { "ENGM", TK_ENG0 + 6 }, { "ENGm", TK_ENG0 },
  { "i", TK_I }, { "e", TK_E }, { NULL, 0 } };
int jy_text_to_toks(const char *s, tok *out, int max) {
  int n = 0;
  while (*s && n < max) {
    if (*s == ' ') { s++; continue; }
    bool hit = false;
    for (int k = 0; NAMES[k].s; k++) { size_t L = strlen(NAMES[k].s); if (!strncmp(s, NAMES[k].s, L)) { out[n++] = NAMES[k].t; s += L; hit = true; break; } }
    if (hit) continue;
    char c = *s++;
    if ((c >= '0' && c <= '9') || c == '.') out[n++] = c;
    else if (c == '+') out[n++] = TK_ADD; else if (c == '-') out[n++] = TK_SUB; else if (c == '*') out[n++] = TK_MUL; else if (c == '/') out[n++] = TK_DIV;
    else if (c == '~') out[n++] = TK_NEG; else if (c == '(') out[n++] = TK_LPAR; else if (c == ')') out[n++] = TK_RPAR; else if (c == ',') out[n++] = TK_COMMA;
    else if (c == '^') out[n++] = TK_CARET; else if (c == '!') out[n++] = TK_FACT; else if (c == '%') out[n++] = TK_PCT;
    else if (c == '$') out[n++] = TK_DOLLAR; else if (c == ':') out[n++] = TK_COLON; else if (c == '=') out[n++] = TK_EQ;
    else if (c >= 'A' && c <= 'F') out[n++] = TK_VAR0 + (c - 'A'); else if (c == 'x') out[n++] = TK_VAR0 + 6; else if (c == 'y') out[n++] = TK_VAR0 + 7; else if (c == 'z') out[n++] = TK_VAR0 + 8;
    else if (c == '2' + 128) out[n++] = TK_SQ; else return -1;
  }
  return n;
}
