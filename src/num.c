/* Exact rational / surd / pi arithmetic and number formatting. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>

#define QMAX 1000000000000000LL
int jy_eng_shift = 0;

i64 gcd64(i64 a, i64 b) { if (a < 0) a = -a; if (b < 0) b = -b; while (b) { i64 t = a % b; a = b; b = t; } return a; }
jq jq_make(i64 n, i64 d) {
  if (d < 0) { n = -n; d = -d; }
  i64 g = gcd64(n, d); if (g > 1) { n /= g; d /= g; }
  jq q = { n, d }; return q;
}
static bool q_ok(jq q) { return q.n <= QMAX && q.n >= -QMAX && q.d <= QMAX && q.d > 0; }
static bool q_add(jq a, jq b, jq *o) {
  i64 g = gcd64(a.d, b.d), ad = a.d / g, bd = b.d / g, x, y, n, d;
  if (__builtin_mul_overflow(a.n, bd, &x) || __builtin_mul_overflow(b.n, ad, &y) ||
      __builtin_add_overflow(x, y, &n) || __builtin_mul_overflow(a.d, bd, &d)) return false;
  *o = jq_make(n, d); return q_ok(*o);
}
static bool q_mul(jq a, jq b, jq *o) {
  i64 g1 = gcd64(a.n, b.d), g2 = gcd64(b.n, a.d); if (!g1) g1 = 1; if (!g2) g2 = 1;
  i64 n, d;
  if (__builtin_mul_overflow(a.n / g1, b.n / g2, &n) || __builtin_mul_overflow(a.d / g2, b.d / g1, &d)) return false;
  *o = jq_make(n, d); return q_ok(*o);
}
static bool q_div(jq a, jq b, jq *o) { if (!b.n) return false; return q_mul(a, jq_make(b.d, b.n), o); }
static double q_d(jq q) { return (double)q.n / (double)q.d; }

void jv_real(jv *v, double x) { v->t = V_REAL; v->ex = EX_NONE; v->rows = v->cols = 0; v->x = x; v->y = 0; }
static void set_alg(jv *o, jq r, jq q, i64 s) {
  o->t = V_REAL; o->ex = EX_ALG; o->rows = o->cols = 0; o->r = r; o->y = 0;
  if (q.n == 0) { o->q = (jq){ 0, 1 }; o->s = 0; o->x = q_d(r); }
  else { o->q = q; o->s = s; o->x = q_d(r) + q_d(q) * sqrt((double)s); }
}
static void set_pi(jv *o, jq r) {
  o->t = V_REAL; o->ex = EX_PI; o->rows = o->cols = 0; o->r = r; o->q = (jq){ 0, 1 }; o->s = 0; o->y = 0;
  o->x = q_d(r) * M_PI;
}
void jv_rat(jv *v, i64 n, i64 d) { set_alg(v, jq_make(n, d), (jq){ 0, 1 }, 0); }
bool jv_is_exact(const jv *v) { return v->ex != EX_NONE; }
static bool is_rat(const jv *v) { return v->ex == EX_ALG && v->q.n == 0; }
static bool is_zero(const jv *v) { return v->ex == EX_ALG && v->q.n == 0 && v->r.n == 0; }
static int range_chk(jv *o) { return (!isfinite(o->x) || fabs(o->x) >= 1e100) ? E_MATH : E_OK; }

int jv_add(const jv *a, const jv *b, jv *o) {
  double x = a->x + b->x;
  if (a->ex && b->ex) {
    if (a->ex == EX_ALG && b->ex == EX_ALG) {
      jq r, q = { 0, 1 }; i64 s = 0;
      if (!q_add(a->r, b->r, &r)) goto inexact;
      if (a->q.n && b->q.n) { if (a->s != b->s || !q_add(a->q, b->q, &q)) goto inexact; s = a->s; }
      else if (a->q.n) { q = a->q; s = a->s; } else if (b->q.n) { q = b->q; s = b->s; }
      set_alg(o, r, q, s); return range_chk(o);
    }
    if (a->ex == EX_PI && b->ex == EX_PI) { jq r; if (!q_add(a->r, b->r, &r)) goto inexact; set_pi(o, r); return range_chk(o); }
    if (is_zero(a)) { *o = *b; return E_OK; }
    if (is_zero(b)) { *o = *a; return E_OK; }
  }
inexact:
  jv_real(o, x); return range_chk(o);
}
int jv_sub(const jv *a, const jv *b, jv *o) {
  jv nb = *b; nb.x = -b->x;
  if (b->ex) { nb.r.n = -b->r.n; nb.q.n = -b->q.n; }
  return jv_add(a, &nb, o);
}
int jv_mul(const jv *a, const jv *b, jv *o) {
  double x = a->x * b->x;
  if (a->ex && b->ex) {
    if (is_zero(a) || is_zero(b)) { jv_rat(o, 0, 1); return E_OK; }
    if (a->ex == EX_ALG && b->ex == EX_ALG) {
      jq r, q = { 0, 1 }, t1, t2; i64 s = 0;
      if (a->q.n && b->q.n) {
        if (a->s != b->s) goto inexact;
        jq qq, ss = { a->s, 1 };
        if (!q_mul(a->q, b->q, &qq) || !q_mul(qq, ss, &t1) || !q_mul(a->r, b->r, &t2) || !q_add(t1, t2, &r)) goto inexact;
        jq u1, u2;
        if (!q_mul(a->r, b->q, &u1) || !q_mul(b->r, a->q, &u2) || !q_add(u1, u2, &q)) goto inexact;
        s = a->s;
      } else if (a->q.n || b->q.n) {
        const jv *p = a->q.n ? a : b, *rr = a->q.n ? b : a;
        if (!q_mul(p->r, rr->r, &r) || !q_mul(p->q, rr->r, &q)) goto inexact;
        s = p->s;
      } else if (!q_mul(a->r, b->r, &r)) goto inexact;
      set_alg(o, r, q, s); return range_chk(o);
    }
    if ((a->ex == EX_PI && is_rat(b)) || (b->ex == EX_PI && is_rat(a))) {
      const jv *p = a->ex == EX_PI ? a : b, *rr = a->ex == EX_PI ? b : a; jq r;
      if (!q_mul(p->r, rr->r, &r)) goto inexact; set_pi(o, r); return range_chk(o);
    }
  }
inexact:
  jv_real(o, x); return range_chk(o);
}
int jv_div(const jv *a, const jv *b, jv *o) {
  if (b->x == 0 && (b->ex == EX_NONE || is_zero(b))) return E_MATH;
  double x = a->x / b->x;
  if (a->ex && b->ex) {
    if (a->ex == EX_ALG && b->ex == EX_ALG) {
      jq r, q = { 0, 1 }; i64 s = 0;
      if (b->q.n == 0) {
        if (!q_div(a->r, b->r, &r)) goto inexact;
        if (a->q.n) { if (!q_div(a->q, b->r, &q)) goto inexact; s = a->s; }
        set_alg(o, r, q, s); return range_chk(o);
      }
      /* (p+q√s)/(a+b√s) = (p+q√s)(a-b√s)/(a^2-b^2 s) */
      if (a->q.n && a->s != b->s) goto inexact;
      jq conj = { b->r.n, b->r.d }, bq = { -b->q.n, b->q.d }, a2, b2, bs, den;
      jv cj; set_alg(&cj, conj, bq, b->s);
      jq ss = { b->s, 1 };
      if (!q_mul(b->r, b->r, &a2) || !q_mul(b->q, b->q, &b2) || !q_mul(b2, ss, &bs)) goto inexact;
      jq nbs = { -bs.n, bs.d };
      if (!q_add(a2, nbs, &den) || den.n == 0) goto inexact;
      jv num; if (jv_mul(a, &cj, &num) || num.ex != EX_ALG) goto inexact;
      if (!q_div(num.r, den, &r)) goto inexact;
      if (num.q.n) { if (!q_div(num.q, den, &q)) goto inexact; s = num.s; }
      set_alg(o, r, q, s); return range_chk(o);
    }
    if (a->ex == EX_PI && is_rat(b)) { jq r; if (!q_div(a->r, b->r, &r)) goto inexact; set_pi(o, r); return range_chk(o); }
    if (a->ex == EX_PI && b->ex == EX_PI) { jq r; if (!q_div(a->r, b->r, &r)) goto inexact; set_alg(o, r, (jq){ 0, 1 }, 0); return range_chk(o); }
  }
inexact:
  jv_real(o, x); return range_chk(o);
}
static void sqrt_simplify(i64 m, i64 *out, i64 *rad) {
  i64 o = 1, rd = 1, r = m;
  for (i64 p = 2; p * p <= r; p++) {
    int c = 0; while (r % p == 0) { r /= p; c++; }
    for (int i = 0; i < c / 2; i++) o *= p;
    if (c & 1) rd *= p;
  }
  if (r > 1) rd *= r;
  *out = o; *rad = rd;
}
int jv_sqrt(const jv *a, jv *o) {
  if (a->x < 0) return E_MATH;
  if (is_rat(a) && a->r.n >= 0) {
    i64 m;
    if (!__builtin_mul_overflow(a->r.n, a->r.d, &m) && m <= 1000000000000LL) {
      i64 out, rad; sqrt_simplify(m, &out, &rad);
      jq q = jq_make(out, a->r.d);
      if (rad == 1) { set_alg(o, q, (jq){ 0, 1 }, 0); return E_OK; }
      set_alg(o, (jq){ 0, 1 }, q, rad); return E_OK;
    }
  }
  jv_real(o, sqrt(a->x)); return E_OK;
}
static bool as_int(const jv *b, i64 *n) { if (is_rat(b) && b->r.d == 1) { *n = b->r.n; return true; } return false; }
int jv_pow(const jv *a, const jv *b, jv *o) {
  i64 n;
  if (a->x == 0 && b->x <= 0) return E_MATH;
  if (as_int(b, &n) && a->ex == EX_ALG && n >= -64 && n <= 64) {
    jv acc; jv_rat(&acc, 1, 1); jv base = *a; i64 e = n < 0 ? -n : n; int err = 0;
    while (e) { if (e & 1) err |= jv_mul(&acc, &base, &acc); e >>= 1; if (e) err |= jv_mul(&base, &base, &base); }
    if (err) return err;
    if (n < 0) { jv one; jv_rat(&one, 1, 1); return jv_div(&one, &acc, o); }
    *o = acc; return E_OK;
  }
  if (is_rat(b) && b->r.d == 2 && is_rat(a) && a->r.n > 0) {
    jv s; int e = jv_sqrt(a, &s); if (e) return e;
    jv ex; jv_rat(&ex, b->r.n, 1); return jv_pow(&s, &ex, o);
  }
  if (a->x < 0 && b->x != floor(b->x)) return E_MATH;
  double x = pow(a->x, b->x);
  jv_real(o, x); return range_chk(o);
}
bool double_to_frac(double x, i64 *n, i64 *d, int maxden) {
  double ax = fabs(x); if (ax > 1e9) return false;
  i64 h0 = 0, h1 = 1, k0 = 1, k1 = 0; double f = ax;
  for (int i = 0; i < 24; i++) {
    double fl = floor(f); if (fl > 1e9) return false; i64 a = (i64)fl;
    if ((double)a * (double)h1 + (double)h0 > 9e15 || (double)a * (double)k1 + (double)k0 > 9e15) return false;
    i64 h2 = a * h1 + h0, k2 = a * k1 + k0;
    if (k2 > maxden) return false;
    h0 = h1; h1 = h2; k0 = k1; k1 = k2;
    if (fabs(ax - (double)h1 / (double)k1) <= 1e-11 * (ax > 1 ? ax : 1)) { *n = x < 0 ? -h1 : h1; *d = k1; return true; }
    double fr = f - fl; if (fr < 1e-14) break; f = 1.0 / fr;
  }
  return false;
}
double angle_to_rad(double a) {
  switch (M.st.angle) { case ANG_DEG: return a * M_PI / 180.0; case ANG_GRA: return a * M_PI / 200.0; default: return a; }
}
double rad_to_angle(double r) {
  switch (M.st.angle) { case ANG_DEG: return r * 180.0 / M_PI; case ANG_GRA: return r * 200.0 / M_PI; default: return r; }
}

/* ===================== formatting ===================== */
static int emit(tok *out, int n, int max, tok t) { if (n < max) out[n] = t; return n + 1; }
static int emit_str(tok *out, int n, int max, const char *s) {
  for (; *s; s++) n = emit(out, n, max, *s == '-' ? TK_SUB : (tok)(unsigned char)*s);
  return n;
}
void str_to_toks(const char *s, tok *out, int *n) { int k = 0; k = emit_str(out, k, TK_MAXLEN, s); *n = k; }

static int emit_exp(tok *out, int n, int max, int e) {
  char b[12]; snprintf(b, sizeof b, "%d", e);
  n = emit(out, n, max, TK_MUL); n = emit(out, n, max, '1'); n = emit(out, n, max, '0');
  n = emit(out, n, max, TK_POWO); n = emit_str(out, n, max, b); return emit(out, n, max, TK_CLOSE);
}
static int emit_sep(tok *out, int n, int max, const char *intp, int dec_comma, int sep) {
  int len = (int)strlen(intp);
  for (int i = 0; i < len; i++) {
    n = emit(out, n, max, (tok)intp[i]);
    int rem = len - 1 - i;
    if (sep && rem > 0 && rem % 3 == 0) n = emit(out, n, max, dec_comma ? '.' : ',');
  }
  return n;
}
static const char ENGSYM_E[] = { 'm', 'u', 'n', 'p', 'f', 'k', 'M', 'G', 'T', 'P', 'E' };
static const int ENGSYM_X[] = { -3, -6, -9, -12, -15, 3, 6, 9, 12, 15, 18 };

/* produce mantissa digits & exponent for 10 sig digits */
static void sci10(double ax, char *dig, int *e10, int nd) {
  char b[48]; snprintf(b, sizeof b, "%.*e", nd - 1, ax);
  int k = 0; char *p = b; while (*p && *p != 'e') { if (*p != '.') dig[k++] = *p; p++; }
  dig[k] = 0; *e10 = atoi(p + 1);
}
int fmt_double(double x, tok *out, int max, int mode) {
  jy_settings *s = &M.st; int n = 0; int dc = s->dec_comma, sep = s->dig_sep;
  char dig[32]; int e10;
  bool neg = x < 0; double ax = fabs(x);
  if (mode == RM_SEXA) {
    double tot = ax * 3600.0; double d = floor(tot / 3600.0 + 1e-9); double rem = tot - d * 3600.0;
    double m = floor(rem / 60.0 + 1e-9); double sec = rem - m * 60.0; if (sec < 0) sec = 0;
    if (sec > 59.9999995) { sec = 0; m += 1; } if (m >= 60) { m -= 60; d += 1; }
    char b[32]; if (neg) n = emit(out, n, max, TK_SUB);
    snprintf(b, sizeof b, "%.0f", d); n = emit_str(out, n, max, b); n = emit(out, n, max, TK_DMSD);
    snprintf(b, sizeof b, "%.0f", m); n = emit_str(out, n, max, b); n = emit(out, n, max, TK_DMSM);
    snprintf(b, sizeof b, "%.6f", sec); char *q = b + strlen(b) - 1; while (*q == '0') *q-- = 0; if (*q == '.') *q = 0;
    n = emit_str(out, n, max, b); n = emit(out, n, max, TK_DMSS); return n;
  }
  if (neg && ax < 1e-99) neg = false;
  if (ax == 0 || ax < 1e-99) {
    if (s->fmt == FMT_FIX && mode != RM_ENG) {
      n = emit(out, n, max, '0'); if (s->fmt_n) { n = emit(out, n, max, dc ? ',' : '.'); for (int i = 0; i < s->fmt_n; i++) n = emit(out, n, max, '0'); }
    } else if (s->fmt == FMT_SCI && mode != RM_ENG) {
      n = emit(out, n, max, '0'); if (s->fmt_n > 1) { n = emit(out, n, max, dc ? ',' : '.'); for (int i = 1; i < s->fmt_n; i++) n = emit(out, n, max, '0'); }
      n = emit_exp(out, n, max, 0);
    } else n = emit(out, n, max, '0');
    return n;
  }
  if (neg) n = emit(out, n, max, TK_SUB);
  if (mode == RM_ENG) {
    sci10(ax, dig, &e10, 10);
    int e3 = (e10 >= 0 ? e10 / 3 : -((-e10 + 2) / 3)) * 3 + jy_eng_shift * 3;
    double mant = ax / pow(10.0, e3);
    char b[48]; snprintf(b, sizeof b, "%.10g", mant);
    if (strchr(b, 'e')) { snprintf(b, sizeof b, "%.9f", mant); }
    char *dot = strchr(b, '.'); if (dot) { char *q = b + strlen(b) - 1; while (*q == '0') *q-- = 0; if (*q == '.') *q = 0; }
    for (char *p = b; *p; p++) n = emit(out, n, max, *p == '.' && dc ? ',' : (tok)*p);
    return emit_exp(out, n, max, e3);
  }
  bool useexp = false; char plain[64] = { 0 };
  if (s->fmt == FMT_FIX) {
    if (ax >= 1e10) { sci10(ax, dig, &e10, 10); useexp = true; }
    else {
      snprintf(plain, sizeof plain, "%.*f", s->fmt_n, ax);
      char *dot = strchr(plain, '.'); int intlen = dot ? (int)(dot - plain) : (int)strlen(plain);
      char ib[32]; memcpy(ib, plain, intlen); ib[intlen] = 0;
      bool allz = true; for (char *p = plain; *p; p++) if (*p != '0' && *p != '.') allz = false;
      if (allz && neg) { n = 0; }
      n = emit_sep(out, n, max, ib, dc, sep);
      if (dot) { n = emit(out, n, max, dc ? ',' : '.'); for (char *p = dot + 1; *p; p++) n = emit(out, n, max, (tok)*p); }
      return n;
    }
  } else if (s->fmt == FMT_SCI) {
    sci10(ax, dig, &e10, s->fmt_n); useexp = true;
  } else {
    sci10(ax, dig, &e10, 10);
    int lo = s->fmt_n == 2 ? -9 : -2;
    useexp = (e10 < lo || e10 >= 10);
    int len = (int)strlen(dig); while (len > 1 && dig[len - 1] == '0') dig[--len] = 0;
  }
  int len = (int)strlen(dig);
  if (!useexp) {
    char ib[40] = { 0 }; char fb[40] = { 0 };
    if (e10 >= 0) { for (int i = 0; i <= e10; i++) ib[i] = i < len ? dig[i] : '0'; ib[e10 + 1] = 0; if (len > e10 + 1) strcpy(fb, dig + e10 + 1); }
    else { ib[0] = '0'; for (int i = 0; i < -e10 - 1; i++) fb[i] = '0'; strcpy(fb + (-e10 - 1), dig); }
    n = emit_sep(out, n, max, ib, dc, sep);
    if (fb[0]) { n = emit(out, n, max, dc ? ',' : '.'); n = emit_str(out, n, max, fb); }
    return n;
  }
  /* exponential: honour engineering symbols */
  if (s->eng_sym) {
    int e3 = (e10 >= 0 ? e10 / 3 : -((-e10 + 2) / 3)) * 3;
    for (int i = 0; i < 11; i++) if (ENGSYM_X[i] == e3) {
      char b[48]; snprintf(b, sizeof b, "%.10g", ax / pow(10.0, e3));
      if (!strchr(b, 'e')) { for (char *p = b; *p; p++) n = emit(out, n, max, *p == '.' && dc ? ',' : (tok)*p); return emit(out, n, max, TK_ENG0 + i); }
    }
  }
  n = emit(out, n, max, dig[0]);
  if (len > 1) { n = emit(out, n, max, dc ? ',' : '.'); for (int i = 1; i < len; i++) n = emit(out, n, max, (tok)dig[i]); }
  return emit_exp(out, n, max, e10);
}

static int ndig(i64 v) { if (v < 0) v = -v; int n = 1; while (v >= 10) { v /= 10; n++; } return n; }
static int emit_i64(tok *out, int n, int max, i64 v) {
  char b[24]; snprintf(b, sizeof b, "%lld", (long long)(v < 0 ? -v : v));
  return emit_sep(out, n, max, b, M.st.dec_comma, M.st.dig_sep);
}
static int emit_frac(tok *out, int n, int max, i64 num, i64 den, bool mixed, bool linear) {
  if (mixed) {
    i64 ip = num / den, rn = num % den;
    if (linear) { n = emit_i64(out, n, max, ip); n = emit(out, n, max, TK_LFRAC); n = emit_i64(out, n, max, rn); n = emit(out, n, max, TK_LFRAC); return emit_i64(out, n, max, den); }
    n = emit(out, n, max, TK_MIXED); n = emit_i64(out, n, max, ip); n = emit(out, n, max, TK_SLOT);
    n = emit_i64(out, n, max, rn); n = emit(out, n, max, TK_SLOT); n = emit_i64(out, n, max, den); return emit(out, n, max, TK_CLOSE);
  }
  if (linear) { n = emit_i64(out, n, max, num); n = emit(out, n, max, TK_LFRAC); return emit_i64(out, n, max, den); }
  n = emit(out, n, max, TK_FRAC); n = emit_i64(out, n, max, num); n = emit(out, n, max, TK_SLOT);
  n = emit_i64(out, n, max, den); return emit(out, n, max, TK_CLOSE);
}
/* format rational exactly if digit budget allows. returns -1 if not representable */
static int fmt_rational(i64 nn, i64 dd, tok *out, int max, bool mixed, bool linear) {
  int n = 0; bool neg = nn < 0; i64 an = neg ? -nn : nn;
  if (dd == 1) { if (ndig(an) > 10) return -1; if (neg) n = emit(out, n, max, TK_SUB); return emit_i64(out, n, max, an); }
  bool mx = mixed && an > dd;
  int digits = mx ? ndig(an / dd) + ndig(an % dd) + ndig(dd) + 2 : ndig(an) + ndig(dd) + 1;
  if (digits > 10) return -1;
  if (neg) n = emit(out, n, max, TK_SUB);
  return emit_frac(out, n, max, an, dd, mx, linear);
}
static i64 lcm_safe(i64 a, i64 b) { i64 g = gcd64(a, b), r; if (__builtin_mul_overflow(a / g, b, &r)) return -1; return r; }

int fmt_value(const jv *v, tok *out, int max, int mode) {
  jy_settings *s = &M.st; int n = 0; bool linear = s->io == IO_LL;
  if (v->t == V_CPLX) {
    double re = v->x, im = v->y;
    if (s->cplx_polar) {
      double r = hypot(re, im), th = atan2(im, re);
      n = fmt_double(r, out, max, RM_DEC); n = emit(out, n, max, TK_ANGLE);
      return n + fmt_double(rad_to_angle(th), out + (n < max ? n : max), max - (n < max ? n : max), RM_DEC);
    }
    bool zr = fabs(re) < 1e-300, zi = fabs(im) < 1e-300;
    if (zi) return fmt_double(re, out, max, RM_DEC);
    if (!zr) { n = fmt_double(re, out, max, RM_DEC); n = emit(out, n, max, im < 0 ? TK_SUB : TK_ADD); }
    else if (im < 0) n = emit(out, n, max, TK_SUB);
    if (fabs(fabs(im) - 1) > 1e-15) n += fmt_double(fabs(im), out + (n < max ? n : max), max - (n < max ? n : max), RM_DEC);
    return emit(out, n, max, TK_I);
  }
  if (mode == RM_SEXA) return fmt_double(v->x, out, max, RM_SEXA);
  if (mode == RM_ENG) return fmt_double(v->x, out, max, RM_ENG);
  if (mode == RM_PRIME) { i64 iv = (i64)llround(v->x); return fmt_prime(iv, out, max); }
  bool want_exact = (mode == RM_STD && (s->io == IO_MM || s->io == IO_LL)) || mode == RM_IMPROP || mode == RM_MIXED;
  if (mode == RM_STD && (s->io == IO_MD || s->io == IO_LD)) want_exact = false;
  if (mode == RM_DEC) want_exact = false;
  if (mode == RM_STD && s->io != IO_MM && s->io != IO_LL) want_exact = false;
  bool mixed = mode == RM_MIXED ? true : (mode == RM_IMPROP ? false : s->frac_mixed);
  if (want_exact && v->ex) {
    if (v->ex == EX_ALG && v->q.n == 0) { int r = fmt_rational(v->r.n, v->r.d, out, max, mixed, linear); if (r >= 0) return r; }
    else if (!linear && v->ex == EX_PI && s->io == IO_MM) {
      i64 an = v->r.n < 0 ? -v->r.n : v->r.n;
      if (an < 1000 && v->r.d < 1000) {
        if (v->r.n < 0) n = emit(out, n, max, TK_SUB);
        if (v->r.d == 1) { if (an != 1) n = emit_i64(out, n, max, an); return emit(out, n, max, TK_PI); }
        n = emit(out, n, max, TK_FRAC); if (an != 1) n = emit_i64(out, n, max, an);
        n = emit(out, n, max, TK_PI); n = emit(out, n, max, TK_SLOT); n = emit_i64(out, n, max, v->r.d); return emit(out, n, max, TK_CLOSE);
      }
    } else if (!linear && v->ex == EX_ALG && s->io == IO_MM) {
      i64 C = lcm_safe(v->r.d, v->q.d);
      if (C > 0 && C < 100) {
        i64 D = v->r.n * (C / v->r.d), A = v->q.n * (C / v->q.d);
        i64 g = gcd64(gcd64(D, A), C); if (g > 1) { D /= g; A /= g; C /= g; }
        i64 aA = A < 0 ? -A : A; i64 aD = D < 0 ? -D : D;
        if (aA < 100 && aD < 100 && v->s < 1000) {
          if (D == 0) {
            if (A < 0) n = emit(out, n, max, TK_SUB);
            if (C != 1) n = emit(out, n, max, TK_FRAC);
            if (aA != 1) n = emit_i64(out, n, max, aA);
            n = emit(out, n, max, TK_SQRTO); n = emit_i64(out, n, max, v->s); n = emit(out, n, max, TK_CLOSE);
            if (C != 1) { n = emit(out, n, max, TK_SLOT); n = emit_i64(out, n, max, C); n = emit(out, n, max, TK_CLOSE); }
            return n;
          }
          if (C != 1) n = emit(out, n, max, TK_FRAC);
          if (D < 0) n = emit(out, n, max, TK_SUB);
          n = emit_i64(out, n, max, aD); n = emit(out, n, max, A < 0 ? TK_SUB : TK_ADD);
          if (aA != 1) n = emit_i64(out, n, max, aA);
          n = emit(out, n, max, TK_SQRTO); n = emit_i64(out, n, max, v->s); n = emit(out, n, max, TK_CLOSE);
          if (C != 1) { n = emit(out, n, max, TK_SLOT); n = emit_i64(out, n, max, C); n = emit(out, n, max, TK_CLOSE); }
          return n;
        }
      }
    }
  }
  /* decimals that happen to be fractions (mode forced) */
  if ((mode == RM_IMPROP || mode == RM_MIXED) && !v->ex) {
    i64 a, b; if (double_to_frac(v->x, &a, &b, 100000)) { int r = fmt_rational(a, b, out, max, mixed, linear); if (r >= 0) return r; }
  }
  if (v->ex == EX_ALG && v->q.n == 0 && mode == RM_STD && !want_exact) {
    /* decimal output of exact rational */
  }
  return fmt_double(v->x, out, max, RM_DEC);
}
bool val_can_convert(const jv *v, int mode) {
  if (v->t == V_CPLX) return mode == RM_RECT || mode == RM_POLAR;
  if (v->t != V_REAL) return false;
  switch (mode) {
    case RM_STD: return v->ex && v->ex != EX_NONE;
    case RM_DEC: return true;
    case RM_PRIME: return v->x > 1 && v->x < 1e10 && v->x == floor(v->x);
    case RM_IMPROP: case RM_MIXED: { if (v->ex == EX_ALG && v->q.n == 0 && v->r.d != 1) return true; i64 a, b; return !v->ex && double_to_frac(v->x, &a, &b, 100000) && b != 1; }
    case RM_ENG: case RM_SEXA: return true;
  }
  return false;
}
int fmt_prime(i64 nv, tok *out, int max) {
  int n = 0;
  if (nv < 2 || nv > 9999999999LL) return fmt_double((double)nv, out, max, RM_DEC);
  bool first = true; i64 r = nv;
  for (i64 p = 2; p <= 1008 && p * p <= r; p++) {
    int c = 0; while (r % p == 0) { r /= p; c++; }
    if (!c) continue;
    if (!first) n = emit(out, n, max, TK_MUL); first = false;
    n = emit_i64(out, n, max, p);
    if (c > 1) { n = emit(out, n, max, TK_POWO); char b[8]; snprintf(b, sizeof b, "%d", c); n = emit_str(out, n, max, b); n = emit(out, n, max, TK_CLOSE); }
  }
  if (r > 1) {
    if (!first) n = emit(out, n, max, TK_MUL);
    if (r >= 1018081) { n = emit(out, n, max, TK_LPAR); n = emit_i64(out, n, max, r); n = emit(out, n, max, TK_RPAR); }
    else n = emit_i64(out, n, max, r);
  }
  return n;
}
/* Base-N integer text (two's complement 32-bit; sign shown via bits) */
int fmt_int_text(i64 v, char *buf, int base, int bits) {
  uint64_t u = (uint64_t)v & (bits == 64 ? ~0ULL : ((1ULL << bits) - 1));
  const char *dg = "0123456789ABCDEF"; char tmp[72]; int k = 0;
  if (u == 0) tmp[k++] = '0';
  while (u) { tmp[k++] = dg[u % base]; u /= base; }
  int n = 0; while (k) buf[n++] = tmp[--k]; buf[n] = 0; return n;
}
