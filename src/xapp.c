/* JellyOS extra apps built on one form+results engine: Number, Science, Tests, Calculus.
   Each app is a list of tools; a tool has labelled numeric inputs and a run() that fills a result list. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

typedef struct { const char *name; int nin; const char *lab[8]; double def[8]; int (*run)(const double *in, resview *rv); } xtool;
typedef struct { const char *title; const xtool *tl; int n; int defs; } xgroup;
typedef struct { const xgroup *g; int tool, st; form F; resview RV; menuitem MI[20]; } xst;

static void R(resview *rv, const char *l, double x) { jv v; memset(&v, 0, sizeof v); v.t = V_REAL; v.ex = EX_NONE; v.x = x; rv_add_value(rv, l, &v); }   /* plain decimal */
static void Rn(resview *rv, const char *l, double x) { jv v; jv_nice(&v, x); rv_add_value(rv, l, &v); }                                   /* fraction / surd when exact */
static void fmt_plain(double x, char *o, int cap) { snprintf(o, cap, "%.10g", x); }
static void xform_draw(form *f) {
  if (f->sel < f->top) f->top = f->sel; if (f->sel >= f->top + 4) f->top = f->sel - 3;
  for (int r = 0; r < 4; r++) { int i = f->top + r; if (i >= f->n) break; int y = 8 + r * 14;
    int x = gfx_text(&jy_fontL, 2, y, f->label[i], 2); x = gfx_text(&jy_fontL, x + 2, y, "=", 2);
    if (i == f->sel && f->in.ed.n) ed_draw(&f->in.ed, x + 4, y + 11, 0, 188 - x - 4, 1);
    else { char b[32]; fmt_plain(f->val[i], b, sizeof b); gfx_text_r(&jy_fontL, 186, y, b, 2); }
    if (i == f->sel && !f->in.ed.n) gfx_invert(0, y, 188, 14); }
}
static void RT(resview *rv, const char *l, const char *t) { rv_add_text(rv, l, t); }
#define X_E(c) do { int e_ = (c); if (e_) return e_; } while (0)

/* ---- engine ---- */
static int def_which;
static void def_cb(const tok *t, int n) { if (def_which == 0) { memcpy(M.fx, t, n * sizeof(tok)); M.fxn = (uint8_t)n; } else { memcpy(M.gx, t, n * sizeof(tok)); M.gxn = (uint8_t)n; } }
static void xg_menu_open(xst *s) {
  int n = s->g->n; if (n > 18) n = 18;
  for (int i = 0; i < n; i++) s->MI[i] = (menuitem){ s->g->tl[i].name, 0x5a000 + i, 0, 0 };
  if (s->g->defs) { s->MI[n++] = (menuitem){ "Define f(x)", 0x5a100, 0, 0 }; s->MI[n++] = (menuitem){ "Define g(x)", 0x5a101, 0, 0 }; }
  ui_menu_open(s->g->title, s->MI, n, 0);
}
static void xg_select(xst *s, int t) {
  const xtool *tl = &s->g->tl[t]; s->tool = t; s->st = 1;
  form_init(&s->F, tl->nin, tl->lab); for (int i = 0; i < tl->nin; i++) { s->F.val[i] = tl->def[i]; s->F.has[i] = 1; }
  rv_clear(&s->RV);
}
static void xg_enter(xst *s, const xgroup *g) { s->g = g; g_xtick = NULL; if (s->st == 0) xg_menu_open(s); }
static void xg_key(xst *s, int k) {
  if (s->st == 0) { if (k == JK_OK || k == JK_EXE) xg_menu_open(s); return; }
  if (s->st == 2) { if (rv_key(&s->RV, k)) return; if (k == JK_AC || k == JK_BACK || k == JK_OK || k == JK_EXE) s->st = 1; return; }
  if (form_key(&s->F, k) == 1) {
    const xtool *tl = &s->g->tl[s->tool]; rv_clear(&s->RV);
    int e = tl->run(s->F.val, &s->RV); if (e) { ui_error(e, 0); return; }
    s->st = 2; s->F.sel = 0;
  }
}
static void xg_draw(xst *s) {
  if (s->st == 0) { gfx_text(&jy_fontL, 4, 22, "[TOOLS]: choose", 2); return; }
  g_xtitle = s->g->tl[s->tool].name;
  if (s->st == 1) xform_draw(&s->F); else rv_draw(&s->RV);
}
static int xg_menu(xst *s, int id) {
  if (id == 0x5a100) { def_which = 0; ui_input("Define f(x) =", M.fx, M.fxn, def_cb, 0); return 1; }
  if (id == 0x5a101) { def_which = 1; ui_input("Define g(x) =", M.gx, M.gxn, def_cb, 0); return 1; }
 if (id >= 0x5a000 && id < 0x5a020) { ui_menu_close(); xg_select(s, id - 0x5a000); return 1; } return 0; }
static void xg_tools(xst *s) { xg_menu_open(s); }
#define XAPP(NM, GRP) static xst S_##NM; \
  static void NM##_enter(void) { xg_enter(&S_##NM, &GRP); } static void NM##_key(int k) { xg_key(&S_##NM, k); } \
  static void NM##_draw(void) { xg_draw(&S_##NM); } static int NM##_menu(int id) { return xg_menu(&S_##NM, id); } \
  static void NM##_tools(void) { xg_tools(&S_##NM); } \
  const appvt app_##NM = { NM##_enter, NM##_key, NM##_draw, NM##_menu, NM##_tools, NULL };

/* ---- number theory ---- */
typedef unsigned long long u64; typedef __uint128_t u128;
static u64 gcdu(u64 a, u64 b) { while (b) { u64 t = a % b; a = b; b = t; } return a; }
static u64 mulmod(u64 a, u64 b, u64 m) { return (u64)((u128)a * b % m); }
static u64 powmod(u64 a, u64 e, u64 m) { u64 r = 1 % m; a %= m; while (e) { if (e & 1) r = mulmod(r, a, m); a = mulmod(a, a, m); e >>= 1; } return r; }
static int isprime(u64 n) {
  if (n < 2) return 0; static const u64 B[] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37 };
  for (int i = 0; i < 12; i++) { if (n % B[i] == 0) return n == B[i]; }
  u64 d = n - 1; int r = 0; while (!(d & 1)) { d >>= 1; r++; }
  for (int i = 0; i < 12; i++) { u64 x = powmod(B[i], d, n); if (x == 1 || x == n - 1) continue; int c = 0; for (int j = 1; j < r; j++) { x = mulmod(x, x, n); if (x == n - 1) { c = 1; break; } } if (!c) return 0; }
  return 1;
}
static int int_arg(double x, u64 *o) { if (x != floor(x) || x < 0 || x > 9e15) return E_ARG; *o = (u64)x; return 0; }
static int t_gcd(const double *in, resview *rv) { u64 a, b; X_E(int_arg(fabs(in[0]), &a)); X_E(int_arg(fabs(in[1]), &b)); if (in[0] != floor(in[0]) || in[1] != floor(in[1]) || (!a && !b)) return E_ARG;
  u64 g = gcdu(a, b); R(rv, "GCD =", (double)g); R(rv, "LCM =", (double)(g ? (double)(a / g) * (double)b : 0)); return 0; }
static void factor_str(u64 n, char *o, int cap) {
  o[0] = 0; int len = 0; u64 m = n; int first = 1;
  for (u64 p = 2; p <= 10000000ULL && p * p <= m; p += (p == 2 ? 1 : 2)) { int e = 0; while (m % p == 0) { m /= p; e++; }
    if (e) { len += snprintf(o + len, cap - len, e > 1 ? "%s%llu^%d" : "%s%llu", first ? "" : "*", p, e); first = 0; if (len > cap - 20) return; } }
  if (m > 1) { if (m != n && !isprime(m)) snprintf(o + len, cap - len, "%s%llu?", first ? "" : "*", m); else snprintf(o + len, cap - len, "%s%llu", first ? "" : "*", m); }
}
static int t_prime(const double *in, resview *rv) { u64 n; X_E(int_arg(in[0], &n)); if (n < 2) return E_ARG; int p = isprime(n);
  RT(rv, "Prime?", p ? "Yes, prime" : "No, composite"); char b[64]; factor_str(n, b, sizeof b); RT(rv, "Factors", b);
  u64 q = n + 1; while (!isprime(q)) q++; R(rv, "Next prime =", (double)q);
  if (n > 2) { q = n - 1; while (q >= 2 && !isprime(q)) q--; if (q >= 2) R(rv, "Prev prime =", (double)q); } return 0; }
static int t_powmod(const double *in, resview *rv) { u64 a, b, m; X_E(int_arg(in[0], &a)); X_E(int_arg(in[1], &b)); X_E(int_arg(in[2], &m)); if (!m) return E_ARG; R(rv, "a^b mod m =", (double)powmod(a, b, m)); return 0; }
static int t_inv(const double *in, resview *rv) { u64 a, m; X_E(int_arg(in[0], &a)); X_E(int_arg(in[1], &m)); if (m < 2) return E_ARG;
  long long t = 0, nt = 1, r = (long long)m, nr = (long long)(a % m); while (nr) { long long q = r / nr, x = t - q * nt; t = nt; nt = x; x = r - q * nr; r = nr; nr = x; }
  if (r != 1) { RT(rv, "Inverse", "none (not coprime)"); return 0; } if (t < 0) t += (long long)m; R(rv, "a^-1 mod m =", (double)t); return 0; }
static int t_phi(const double *in, resview *rv) { u64 n; X_E(int_arg(in[0], &n)); if (n < 1) return E_ARG; u64 m = n, ph = n;
  for (u64 p = 2; p <= 10000000ULL && p * p <= m; p++) if (m % p == 0) { while (m % p == 0) m /= p; ph -= ph / p; }
  if (m > 1) ph -= ph / m; R(rv, "phi(n) =", (double)ph); return 0; }
static int t_divs(const double *in, resview *rv) { u64 n; X_E(int_arg(in[0], &n)); if (n < 1 || n > 100000000000ULL) return E_ARG; u64 c = 0, s = 0;
  for (u64 d = 1; d * d <= n; d++) if (n % d == 0) { c++; s += d; if (d != n / d) { c++; s += n / d; } } R(rv, "Divisors =", (double)c); R(rv, "Sum =", (double)s); return 0; }
static const xtool NUM_T[] = {
  { "GCD / LCM", 2, { "a", "b" }, { 1071, 462 }, t_gcd }, { "Prime / Factor", 1, { "n" }, { 97 }, t_prime },
  { "Power mod", 3, { "a", "b", "m" }, { 7, 128, 13 }, t_powmod }, { "Inverse mod", 2, { "a", "m" }, { 3, 11 }, t_inv },
  { "Euler phi", 1, { "n" }, { 36 }, t_phi }, { "Divisors", 1, { "n" }, { 360 }, t_divs } };
static const xgroup NUM_G = { "Number", NUM_T, 6, 0 };
XAPP(num, NUM_G)

/* ---- science / engineering / finance ---- */
#define GRAV 9.80665
static int t_ke(const double *in, resview *rv) { R(rv, "E (J) =", 0.5 * in[0] * in[1] * in[1]); R(rv, "p (kg m/s) =", in[0] * in[1]); return 0; }
static int t_pe(const double *in, resview *rv) { R(rv, "E (J) =", in[0] * GRAV * in[1]); return 0; }
static int t_fall(const double *in, resview *rv) { if (in[0] < 0) return E_ARG; double t = sqrt(2 * in[0] / GRAV); R(rv, "t (s) =", t); R(rv, "v (m/s) =", GRAV * t); return 0; }
static int t_proj(const double *in, resview *rv) { double a = in[1] * M_PI / 180, v = in[0]; double t = 2 * v * sin(a) / GRAV;
  R(rv, "Time (s) =", t); R(rv, "Range (m) =", v * v * sin(2 * a) / GRAV); R(rv, "Max height =", v * v * sin(a) * sin(a) / (2 * GRAV)); return 0; }
static int t_ohm(const double *in, resview *rv) { if (in[1] == 0) return E_MATH; R(rv, "R (ohm) =", in[0] / in[1]); R(rv, "P (W) =", in[0] * in[1]); return 0; }
static int t_pend(const double *in, resview *rv) { if (in[0] <= 0) return E_ARG; double T = 2 * M_PI * sqrt(in[0] / GRAV); R(rv, "T (s) =", T); R(rv, "f (Hz) =", 1 / T); return 0; }
static int t_wave(const double *in, resview *rv) { R(rv, "v (m/s) =", in[0] * in[1]); return 0; }
static int t_res2(const double *in, resview *rv) { R(rv, "Series =", in[0] + in[1]); if (in[0] + in[1] == 0) return E_MATH; R(rv, "Parallel =", in[0] * in[1] / (in[0] + in[1])); return 0; }
static int t_rc(const double *in, resview *rv) { double tau = in[0] * in[1]; if (tau <= 0) return E_ARG; R(rv, "tau (s) =", tau); R(rv, "fc (Hz) =", 1 / (2 * M_PI * tau)); R(rv, "t to 99% (s) =", tau * log(100)); return 0; }
static int t_div(const double *in, resview *rv) { if (in[1] + in[2] == 0) return E_MATH; R(rv, "Vout =", in[0] * in[2] / (in[1] + in[2])); R(rv, "I =", in[0] / (in[1] + in[2])); return 0; }
static int t_color(const double *in, resview *rv) {
  static const char *C[] = { "Black", "Brown", "Red", "Orange", "Yellow", "Green", "Blue", "Violet", "Grey", "White" };
  double v = in[0]; if (v < 1 || v > 9.9e10) return E_ARG; int e = (int)floor(log10(v)) - 1; double m = v / pow(10, e); int d = (int)lround(m); if (d >= 100) { d = 10; e++; }
  if (e < -2) return E_ARG; int d1 = d / 10, d2 = d % 10; char b[48]; snprintf(b, sizeof b, "%s", C[d1]); RT(rv, "Band 1", b); snprintf(b, sizeof b, "%s", C[d2]); RT(rv, "Band 2", b);
  RT(rv, "Band 3 (x)", e == -1 ? "Gold" : e == -2 ? "Silver" : C[e > 9 ? 9 : e]); RT(rv, "Band 4", "Gold (5%)"); return 0; }
static int t_loan(const double *in, resview *rv) { double P = in[0], r = in[1] / 1200, n = in[2]; if (n < 1 || P < 0) return E_ARG;
  double pay = r == 0 ? P / n : P * r / (1 - pow(1 + r, -n)); R(rv, "Payment =", round(pay * 100) / 100); R(rv, "Total paid =", round(pay * n * 100) / 100); R(rv, "Interest =", round((pay * n - P) * 100) / 100); return 0; }
static int t_comp(const double *in, resview *rv) { double P = in[0], r = in[1] / 100, y = in[2], k = in[3]; if (k < 1) return E_ARG;
  double T = P * pow(1 + r / k, k * y); R(rv, "Total =", round(T * 100) / 100); R(rv, "Interest =", round((T - P) * 100) / 100); return 0; }
static const xtool SCI_T[] = {
  { "Kinetic Energy", 2, { "m (kg)", "v (m/s)" }, { 2, 3 }, t_ke }, { "Potential Energy", 2, { "m (kg)", "h (m)" }, { 2, 10 }, t_pe },
  { "Free Fall", 1, { "h (m)" }, { 20 }, t_fall }, { "Projectile", 2, { "v0 (m/s)", "angle(deg)" }, { 20, 45 }, t_proj },
  { "Ohm's Law", 2, { "V", "I" }, { 12, 0.5 }, t_ohm }, { "Pendulum", 1, { "L (m)" }, { 1 }, t_pend }, { "Wave", 2, { "f (Hz)", "lambda (m)" }, { 440, 0.78 }, t_wave },
  { "Resistors R1,R2", 2, { "R1", "R2" }, { 100, 220 }, t_res2 }, { "Resistor Color", 1, { "R (ohm)" }, { 4700 }, t_color },
  { "RC Constant", 2, { "R (ohm)", "C (F)" }, { 10000, 0.0001 }, t_rc }, { "Divider", 3, { "Vin", "R1", "R2" }, { 12, 10000, 4700 }, t_div },
  { "Loan", 3, { "Amount", "Rate %/yr", "Months" }, { 10000, 12, 12 }, t_loan }, { "Compound", 4, { "Principal", "Rate %/yr", "Years", "Per year" }, { 1000, 5, 10, 1 }, t_comp } };
static const xgroup SCI_G = { "Science", SCI_T, 13, 0 };
XAPP(sci, SCI_G)

/* ---- special functions + hypothesis tests ---- */
static double betacf(double a, double b, double x) { double qab = a + b, qap = a + 1, qam = a - 1, c = 1, d = 1 - qab * x / qap; if (fabs(d) < 1e-300) d = 1e-300; d = 1 / d; double h = d;
  for (int m = 1; m <= 300; m++) { int m2 = 2 * m; double aa = m * (b - m) * x / ((qam + m2) * (a + m2)); d = 1 + aa * d; if (fabs(d) < 1e-300) d = 1e-300; c = 1 + aa / c; if (fabs(c) < 1e-300) c = 1e-300; d = 1 / d; h *= d * c;
    aa = -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2)); d = 1 + aa * d; if (fabs(d) < 1e-300) d = 1e-300; c = 1 + aa / c; if (fabs(c) < 1e-300) c = 1e-300; d = 1 / d; double del = d * c; h *= del; if (fabs(del - 1) < 1e-15) break; } return h; }
static double ibeta(double a, double b, double x) { if (x <= 0) return 0; if (x >= 1) return 1; double bt = exp(lgamma(a + b) - lgamma(a) - lgamma(b) + a * log(x) + b * log(1 - x));
  return x < (a + 1) / (a + b + 2) ? bt * betacf(a, b, x) / a : 1 - bt * betacf(b, a, 1 - x) / b; }
static double gammp(double a, double x) { if (x <= 0) return 0; if (x < a + 1) { double ap = a, sum = 1 / a, del = sum; for (int n = 0; n < 500; n++) { ap++; del *= x / ap; sum += del; if (fabs(del) < fabs(sum) * 1e-16) break; } return sum * exp(-x + a * log(x) - lgamma(a)); }
  double b = x + 1 - a, c = 1e300, d = 1 / b, h = d; for (int i = 1; i < 500; i++) { double an = -i * (i - a); b += 2; d = an * d + b; if (fabs(d) < 1e-300) d = 1e-300; c = b + an / c; if (fabs(c) < 1e-300) c = 1e-300; d = 1 / d; double del = d * c; h *= del; if (fabs(del - 1) < 1e-16) break; }
  return 1 - exp(-x + a * log(x) - lgamma(a)) * h; }
static double t_cdf(double t, double df) { double x = df / (df + t * t), p = 0.5 * ibeta(df / 2, 0.5, x); return t > 0 ? 1 - p : p; }
static double t_pdf(double t, double df) { return exp(lgamma((df + 1) / 2) - lgamma(df / 2)) / sqrt(df * M_PI) * pow(1 + t * t / df, -(df + 1) / 2); }
static double tinv_(double p, double df) { double lo = -1e3, hi = 1e3; for (int i = 0; i < 200; i++) { double m = 0.5 * (lo + hi); if (t_cdf(m, df) < p) lo = m; else hi = m; } return 0.5 * (lo + hi); }
static int tt_one(const double *in, resview *rv) { double xb = in[0], mu = in[1], s = in[2], n = in[3]; if (s <= 0 || n < 2) return E_ARG; double t = (xb - mu) / (s / sqrt(n)), df = n - 1, p1 = 1 - t_cdf(fabs(t), df);
  R(rv, "t =", t); R(rv, "df =", df); R(rv, "p (2-tail) =", 2 * p1); R(rv, "p (1-tail) =", p1); RT(rv, "alpha=.05", 2 * p1 < 0.05 ? "Reject H0" : "Keep H0"); return 0; }
static int tt_two(const double *in, resview *rv) { double m1 = in[0], s1 = in[1], n1 = in[2], m2 = in[3], s2 = in[4], n2 = in[5]; if (s1 <= 0 || s2 <= 0 || n1 < 2 || n2 < 2) return E_ARG;
  double a = s1 * s1 / n1, b = s2 * s2 / n2, t = (m1 - m2) / sqrt(a + b), df = (a + b) * (a + b) / (a * a / (n1 - 1) + b * b / (n2 - 1)); double p = 2 * (1 - t_cdf(fabs(t), df));
  R(rv, "t =", t); R(rv, "df =", df); R(rv, "p (2-tail) =", p); RT(rv, "alpha=.05", p < 0.05 ? "Reject H0" : "Keep H0"); return 0; }
static int tt_chi(const double *in, resview *rv) { double c2 = 0; int k = 0; for (int i = 0; i < 4; i++) { double o = in[i], e = in[4 + i]; if (e == 0 && o == 0) continue; if (e <= 0) return E_ARG; c2 += (o - e) * (o - e) / e; k++; }
  if (k < 2) return E_ARG; double df = k - 1, p = 1 - gammp(df / 2, c2 / 2); R(rv, "chi2 =", c2); R(rv, "df =", df); R(rv, "p =", p); RT(rv, "alpha=.05", p < 0.05 ? "Reject H0" : "Keep H0"); return 0; }
static int tt_ci(const double *in, resview *rv) { double xb = in[0], s = in[1], n = in[2], lv = in[3] / 100; if (n < 2 || lv <= 0 || lv >= 1 || s < 0) return E_ARG; double tc = tinv_(1 - (1 - lv) / 2, n - 1), mg = tc * s / sqrt(n);
  R(rv, "Mean =", xb); R(rv, "Margin =", mg); R(rv, "Lower =", xb - mg); R(rv, "Upper =", xb + mg); return 0; }
static int tt_tdist(const double *in, resview *rv) { if (in[1] < 1) return E_ARG; R(rv, "PDF =", t_pdf(in[0], in[1])); R(rv, "P(T<x) =", t_cdf(in[0], in[1])); R(rv, "P(T>x) =", 1 - t_cdf(in[0], in[1])); return 0; }
static int tt_tinv(const double *in, resview *rv) { if (in[0] <= 0 || in[0] >= 1 || in[1] < 1) return E_ARG; R(rv, "t =", tinv_(in[0], in[1])); return 0; }
static int tt_chicdf(const double *in, resview *rv) { if (in[1] < 1 || in[0] < 0) return E_ARG; R(rv, "P(X<x) =", gammp(in[1] / 2, in[0] / 2)); R(rv, "P(X>x) =", 1 - gammp(in[1] / 2, in[0] / 2)); return 0; }
static const xtool TST_T[] = {
  { "t-Test 1 Sample", 4, { "mean", "mu0", "s", "n" }, { 5.2, 5, 0.5, 25 }, tt_one }, { "t-Test 2 Sample", 6, { "m1", "s1", "n1", "m2", "s2", "n2" }, { 5.2, 0.5, 25, 5, 0.6, 30 }, tt_two },
  { "Chi2 Fit", 8, { "O1", "O2", "O3", "O4", "E1", "E2", "E3", "E4" }, { 18, 22, 20, 0, 20, 20, 20, 0 }, tt_chi }, { "Confidence Interval", 4, { "mean", "s", "n", "level %" }, { 5.2, 0.5, 25, 95 }, tt_ci },
  { "t Distribution", 2, { "x", "df" }, { 2.228, 10 }, tt_tdist }, { "t Inverse", 2, { "p", "df" }, { 0.975, 10 }, tt_tinv }, { "Chi2 Distribution", 2, { "x", "df" }, { 5.99, 2 }, tt_chicdf } };
static const xgroup TST_G = { "Tests", TST_T, 7, 0 };
XAPP(tst, TST_G)

/* ---- calculus on the user's f(x), g(x) (x, y, z = variables 7..9) ---- */
static double fev(const tok *t, int n, double x, double y, double z) {
  double sx = M.var[6], sy = M.var[7], sz = M.var[8]; uint8_t ex = M.varex[6], ey = M.varex[7], ez = M.varex[8]; jv v; int ep;
  M.var[6] = x; M.var[7] = y; M.var[8] = z; M.varex[6] = M.varex[7] = M.varex[8] = 0;
  int e = n ? jy_eval_toks(t, n, &v, &ep, 0) : E_NDEF; M.var[6] = sx; M.var[7] = sy; M.var[8] = sz; M.varex[6] = ex; M.varex[7] = ey; M.varex[8] = ez;
  return (e || v.t != V_REAL) ? NAN : v.x;
}
double xfev(const tok *t, int n, double x, double y, double z) {   /* radians regardless of the calculator's angle unit */
  uint8_t a = M.st.angle; M.st.angle = ANG_RAD; double v = fev(t, n, x, y, z); M.st.angle = a; return v; }
static double F1(double x) { return fev(M.fx, M.fxn, x, 0, 0); }
static double snap(double x) { if (!isfinite(x)) return x; if (x == 0) return 0;
  for (int q = 1; q <= 720; q++) { double p = round(x * q); if (fabs(x - p / q) < 2e-8 * (1 + fabs(x))) return p / q; }   /* small exact fraction */
  double m = pow(10, floor(log10(fabs(x))) - 9); return round(x / m) * m; }
static int need_f(void) { return M.fxn ? 0 : E_NDEF; }
static int c_limit(const double *in, resview *rv) { X_E(need_f()); double a = in[0], L, Rr;
  if (fabs(a) > 1e90) { double s = a > 0 ? 1 : -1; L = F1(s * 1e6); Rr = F1(s * 1e8); if (!isfinite(L) || !isfinite(Rr)) return E_MATH; if (fabs(L - Rr) < 1e-5 * (1 + fabs(Rr))) { Rn(rv, "Limit =", snap(Rr)); return 0; } RT(rv, "Limit", fabs(Rr) > fabs(L) ? (Rr > 0 ? "+infinity" : "-infinity") : "does not exist"); return 0; }
  double h = 1e-3; double l1 = F1(a - h), l2 = F1(a - h / 2), r1 = F1(a + h), r2 = F1(a + h / 2); L = 2 * l2 - l1; Rr = 2 * r2 - r1;
  if (!isfinite(l1) && !isfinite(r1)) return E_MATH;
  if (isfinite(L) && isfinite(Rr) && fabs(L - Rr) < 1e-4 * (1 + fabs(Rr)) && fabs(r2) < 1e8) { Rn(rv, "Limit =", snap(0.5 * (L + Rr))); return 0; }
  if (isfinite(L)) Rn(rv, "Left =", snap(L)); if (isfinite(Rr)) Rn(rv, "Right =", snap(Rr));
  if (fabs(r2) > 1e8 || fabs(l2) > 1e8) RT(rv, "Limit", (l2 > 0 && r2 > 0) ? "+infinity" : (l2 < 0 && r2 < 0) ? "-infinity" : "does not exist"); else RT(rv, "Limit", "does not exist"); return 0; }
static int c_deriv(const double *in, resview *rv) { X_E(need_f()); double a = in[0], h = 1e-3 * (1 + fabs(a));
  double d1 = (-F1(a + 2 * h) + 8 * F1(a + h) - 8 * F1(a - h) + F1(a - 2 * h)) / (12 * h), d2 = (-F1(a + 2 * h) + 16 * F1(a + h) - 30 * F1(a) + 16 * F1(a - h) - F1(a - 2 * h)) / (12 * h * h);
  if (!isfinite(d1)) return E_MATH; Rn(rv, "f'(a) =", snap(d1)); Rn(rv, "f''(a) =", snap(d2)); return 0; }
static double simpson(double a, double b, double fa, double fm, double fb, double whole, double tol, int dep, int *bad) {
  double m = 0.5 * (a + b), lm = 0.5 * (a + m), rm = 0.5 * (m + b), fl = F1(lm), fr = F1(rm); double l = (m - a) / 6 * (fa + 4 * fl + fm), r = (b - m) / 6 * (fm + 4 * fr + fb);
  if (dep <= 0) { *bad = 1; return l + r; } if (fabs(l + r - whole) <= 15 * tol) return l + r + (l + r - whole) / 15;
  return simpson(a, m, fa, fl, fm, l, tol / 2, dep - 1, bad) + simpson(m, b, fm, fr, fb, r, tol / 2, dep - 1, bad); }
static int c_integ(const double *in, resview *rv) { X_E(need_f()); double a = in[0], b = in[1]; if (a == b) { R(rv, "Integral =", 0); return 0; } double fa = F1(a), fb = F1(b), fm = F1(0.5 * (a + b)); if (!isfinite(fa) || !isfinite(fb) || !isfinite(fm)) return E_MATH;
  int bad = 0; double v = simpson(a, b, fa, fm, fb, (b - a) / 6 * (fa + 4 * fm + fb), 1e-11, 40, &bad); if (bad && !isfinite(v)) return E_TIME; if (!isfinite(v)) return E_MATH; Rn(rv, "Integral =", snap(v)); return 0; }
static int c_taylor(const double *in, resview *rv) { X_E(need_f()); double a = in[0]; int N = 24, K = 8; double r = in[1] > 0 ? in[1] : 0.5; static double c[40], p[12][12]; memset(p, 0, sizeof p);
  p[0][0] = 1; p[1][1] = 1; for (int k = 2; k < K; k++) for (int m = 0; m < k + 1; m++) p[k][m] = (m ? 2 * p[k - 1][m - 1] : 0) - p[k - 2][m];
  for (int k = 0; k < K; k++) { double s = 0; for (int j = 0; j < N; j++) { double th = M_PI * (j + 0.5) / N, f = F1(a + r * cos(th)); if (!isfinite(f)) return E_MATH; s += f * cos(k * th); } c[k] = s * (k ? 2.0 : 1.0) / N; }
  char lb[8]; for (int m = 0; m < 6; m++) { double s = 0; for (int k = m; k < K; k++) s += c[k] * p[k][m]; s /= pow(r, m); snprintf(lb, sizeof lb, "c%d =", m); Rn(rv, lb, snap(s)); } return 0; }
static int c_ode(const double *in, resview *rv) { X_E(need_f()); double x = in[0], y = in[1], x1 = in[2]; int n = (int)in[3]; if (n < 1 || n > 100000) return E_ARG; double h = (x1 - x) / n;
  for (int i = 0; i < n; i++) { double k1 = fev(M.fx, M.fxn, x, y, 0), k2 = fev(M.fx, M.fxn, x + h / 2, y + h / 2 * k1, 0), k3 = fev(M.fx, M.fxn, x + h / 2, y + h / 2 * k2, 0), k4 = fev(M.fx, M.fxn, x + h, y + h * k3, 0);
    y += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4); x += h; if (!isfinite(y)) return E_MATH; } R(rv, "y(end) =", y); R(rv, "Step h =", h); return 0; }
static int c_grad(const double *in, resview *rv) { X_E(need_f()); double h = 1e-5; char lb[8]; const char *nm = "xyz";
  for (int i = 0; i < 3; i++) { double d[3] = { 0, 0, 0 }; d[i] = h; double g = (fev(M.fx, M.fxn, in[0] + d[0], in[1] + d[1], in[2] + d[2]) - fev(M.fx, M.fxn, in[0] - d[0], in[1] - d[1], in[2] - d[2])) / (2 * h);
    if (!isfinite(g)) return E_MATH; snprintf(lb, sizeof lb, "d/d%c =", nm[i]); Rn(rv, lb, snap(g)); } return 0; }
static int c_divcurl(const double *in, resview *rv) { X_E(need_f()); if (!M.gxn) return E_NDEF; double h = 1e-5, x = in[0], y = in[1];
  double fx = (fev(M.fx, M.fxn, x + h, y, 0) - fev(M.fx, M.fxn, x - h, y, 0)) / (2 * h), fy = (fev(M.fx, M.fxn, x, y + h, 0) - fev(M.fx, M.fxn, x, y - h, 0)) / (2 * h);
  double gx = (fev(M.gx, M.gxn, x + h, y, 0) - fev(M.gx, M.gxn, x - h, y, 0)) / (2 * h), gy = (fev(M.gx, M.gxn, x, y + h, 0) - fev(M.gx, M.gxn, x, y - h, 0)) / (2 * h);
  if (!isfinite(fx + fy + gx + gy)) return E_MATH; Rn(rv, "div F =", snap(fx + gy)); Rn(rv, "curl F (z) =", snap(gx - fy)); return 0; }
/* polynomials: coefficients highest power first */
static int c_pmul(const double *in, resview *rv) { double a[3] = { in[0], in[1], in[2] }, b[3] = { in[3], in[4], in[5] }, r[5] = { 0 }; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r[i + j] += a[i] * b[j];
  int lead = 0; while (lead < 4 && r[lead] == 0) lead++; char lb[8]; for (int i = lead; i < 5; i++) { snprintf(lb, sizeof lb, "x^%d", 4 - i); Rn(rv, lb, r[i]); } return 0; }
static int c_pfac(const double *in, resview *rv) { double a = in[0], b = in[1], c = in[2], d = in[3]; if (a == 0 && b == 0 && c == 0) return E_ARG; char out[96] = ""; int len = 0; double co[4] = { a, b, c, d }; int deg = 3; while (deg > 0 && co[3 - deg] == 0) deg--;
  double q[4]; for (int i = 0; i <= deg; i++) q[i] = co[3 - deg + i]; int found = 0;
  for (int pass = 0; pass < 3 && deg >= 1; pass++) { int ok = 0; double top = fabs(q[0]), bot = fabs(q[deg]); if (bot == 0) { len += snprintf(out + len, sizeof out - len, "x"); for (int i = 0; i < deg; i++) q[i] = q[i]; deg--; ok = 1; found++; continue; }
    for (int den = 1; den <= (int)top && den <= 200 && !ok; den++) { if (fmod(top, den)) continue; for (int num = 1; num <= (int)bot && num <= 2000 && !ok; num++) { if (fmod(bot, num)) continue;
        for (int sg = -1; sg <= 1; sg += 2) { double r = sg * (double)num / den, v = 0; for (int i = 0; i <= deg; i++) v = v * r + q[i]; if (fabs(v) < 1e-9) {
            double nq[4]; nq[0] = q[0]; for (int i = 1; i < deg; i++) nq[i] = q[i] + nq[i - 1] * r; for (int i = 0; i < deg; i++) q[i] = nq[i]; deg--; ok = 1; found++;
            if (den == 1) len += snprintf(out + len, sizeof out - len, "(x%+g)", -r); else len += snprintf(out + len, sizeof out - len, "(%dx%+d)", den, -sg * num); break; } } } }
    if (!ok) break; }
  if (deg >= 1) { len += snprintf(out + len, sizeof out - len, "(%g%s)", q[0], deg == 2 ? "x^2+..." : deg == 1 ? "x+..." : "x^3+..."); }
  else if (q[0] != 1 && deg == 0) len += snprintf(out + len, sizeof out - len, "*%g", q[0]);
  RT(rv, "Factored", out); (void)found; return 0; }
static const xtool CAL_T[] = {
  { "Limit x->a", 1, { "a" }, { 0 }, c_limit }, { "Derivative", 1, { "a" }, { 1 }, c_deriv }, { "Integral", 2, { "a", "b" }, { 0, 1 }, c_integ },
  { "Taylor series", 2, { "a", "radius" }, { 0, 0.5 }, c_taylor }, { "ODE y'=f(x,y)", 4, { "x0", "y0", "x end", "steps" }, { 0, 1, 1, 10 }, c_ode },
  { "Gradient f(x,y,z)", 3, { "x", "y", "z" }, { 1, 2, 0 }, c_grad }, { "Div/Curl F=(f,g)", 2, { "x", "y" }, { 1, 1 }, c_divcurl },
  { "Poly multiply", 6, { "a2", "a1", "a0", "b2", "b1", "b0" }, { 0, 1, 1, 0, 1, -2 }, c_pmul }, { "Poly factor", 4, { "a3", "a2", "a1", "a0" }, { 0, 1, -1, -2 }, c_pfac } };
static const xgroup CAL_G = { "Calculus", CAL_T, 9, 1 };
XAPP(cal, CAL_G)

/* ---- astronomy ---- */
static double julian(double y, double m, double d) { if (m <= 2) { y--; m += 12; } double A = floor(y / 100), B = 2 - A + floor(A / 4); return floor(365.25 * (y + 4716)) + floor(30.6001 * (m + 1)) + d + B - 1524.5; }
double jy_julian_(double y, double m, double d) { return julian(y, m, d); }
static int as_moon(const double *in, resview *rv) {
  if (in[1] < 1 || in[1] > 12 || in[2] < 1 || in[2] > 31) return E_ARG; double jd = julian(in[0], in[1], in[2]), P = 29.530588853, age = fmod(jd - 2451550.26, P); if (age < 0) age += P;
  double ill = (1 - cos(2 * M_PI * age / P)) / 2; static const char *N[8] = { "New Moon", "Waxing Crescent", "First Quarter", "Waxing Gibbous", "Full Moon", "Waning Gibbous", "Last Quarter", "Waning Crescent" };
  R(rv, "Age (days) =", round(age * 10) / 10); R(rv, "Lit (%) =", round(ill * 1000) / 10); RT(rv, "Phase", N[(int)floor(age / P * 8 + 0.5) % 8]); R(rv, "Days to new =", round((P - age) * 10) / 10); R(rv, "Julian day =", jd); return 0; }
static int as_light(const double *in, resview *rv) { if (in[0] < 0) return E_ARG; double s = in[0] / 299792.458; R(rv, "Seconds =", s); if (s >= 60) { char b[40]; snprintf(b, sizeof b, "%d min %.0f s", (int)(s / 60), fmod(s, 60)); RT(rv, "= ", b); } R(rv, "Light-years =", in[0] / 9.4607304725808e12); return 0; }
static int as_lightly(const double *in, resview *rv) { if (in[0] < 0) return E_ARG; R(rv, "Years =", in[0]); R(rv, "Distance (km) =", in[0] * 9.4607304725808e12); R(rv, "Distance (AU) =", in[0] * 63241.077); return 0; }
static int as_kepler(const double *in, resview *rv) { double a = in[0], e = in[1], t = in[2]; if (a <= 0 || e < 0 || e >= 1) return E_ARG; double T = pow(a, 1.5), Mm = fmod(2 * M_PI * t / T, 2 * M_PI), E = Mm; for (int i = 0; i < 60; i++) E -= (E - e * sin(E) - Mm) / (1 - e * cos(E));
  double r = a * (1 - e * cos(E)), nu = 2 * atan2(sqrt(1 + e) * sin(E / 2), sqrt(1 - e) * cos(E / 2)); if (nu < 0) nu += 2 * M_PI;
  R(rv, "Period (yr) =", T); R(rv, "Perihelion (AU)=", a * (1 - e)); R(rv, "Aphelion (AU) =", a * (1 + e)); R(rv, "r now (AU) =", r); R(rv, "True anomaly =", nu * 180 / M_PI); R(rv, "Speed (km/s) =", 29.78 * sqrt(2 / r - 1 / a)); return 0; }
static int as_escape(const double *in, resview *rv) { if (in[0] <= 0 || in[1] <= 0) return E_ARG; double G = 6.6743e-11; R(rv, "v escape (m/s) =", sqrt(2 * G * in[0] / in[1])); R(rv, "g (m/s2) =", G * in[0] / (in[1] * in[1])); R(rv, "v orbit (m/s) =", sqrt(G * in[0] / in[1])); return 0; }
static const xtool AST_T[] = {
  { "Moon Phase", 3, { "Year", "Month", "Day" }, { 2026, 12, 14 }, as_moon }, { "Light Travel km", 1, { "km" }, { 149597870.7 }, as_light }, { "Light Travel ly", 1, { "ly" }, { 2500000 }, as_lightly },
  { "Kepler Orbit", 3, { "a (AU)", "e", "t (yr)" }, { 1, 0.0167, 0.25 }, as_kepler }, { "Escape Velocity", 2, { "M (kg)", "R (m)" }, { 5.972e24, 6.371e6 }, as_escape } };
static const xgroup AST_G = { "Astro", AST_T, 5, 0 };
XAPP(ast, AST_G)

/* ---- data tools: DFT of 8 samples, natural cubic spline through 4 points ---- */
static int d_fft(const double *in, resview *rv) { double mag[5], best = 0; int bk = 1; char lb[12];
  for (int k = 0; k < 5; k++) { double re = 0, im = 0; for (int n = 0; n < 8; n++) { re += in[n] * cos(2 * M_PI * k * n / 8); im -= in[n] * sin(2 * M_PI * k * n / 8); } mag[k] = sqrt(re * re + im * im) * (k == 0 || k == 4 ? 1.0 : 2.0) / 8; if (k && mag[k] > best) { best = mag[k]; bk = k; } }
  for (int k = 0; k < 5; k++) { snprintf(lb, sizeof lb, "|X%d| =", k); Rn(rv, lb, snap(mag[k])); } R(rv, "Peak bin =", bk); R(rv, "Cycles/8 samp =", bk); return 0; }
static int d_spline(const double *in, resview *rv) { double y[4] = { in[0], in[1], in[2], in[3] }, x = in[4]; if (x < 0 || x > 3) return E_RANGE;
  double m[4] = { 0 }; /* natural spline second derivatives for unit spacing: solve tridiagonal for m1,m2 */ double r1 = 6 * (y[0] - 2 * y[1] + y[2]), r2 = 6 * (y[1] - 2 * y[2] + y[3]); double det = 4 - 1; m[1] = (4 * r1 - r2) / (15 - 0) * 1.0; m[1] = (r1 * 4 - r2) / 15 * 1.0; m[2] = (4 * r2 - r1) / 15;
  /* exact solution of [[4,1],[1,4]] [m1 m2] = [r1 r2] */ m[1] = (4 * r1 - r2) / 15; m[2] = (4 * r2 - r1) / 15; (void)det;
  int i = (int)floor(x); if (i > 2) i = 2; double t = x - i, a = 1 - t; double v = a * y[i] + t * y[i + 1] + ((a * a * a - a) * m[i] + (t * t * t - t) * m[i + 1]) / 6;
  double d = y[i + 1] - y[i] + (-(3 * a * a - 1) * m[i] + (3 * t * t - 1) * m[i + 1]) / 6; R(rv, "S(x) =", v); R(rv, "S'(x) =", d); return 0; }
static const xtool DAT_T[] = { { "FFT (8 samples)", 8, { "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7" }, { 0, 0.7071, 1, 0.7071, 0, -0.7071, -1, -0.7071 }, d_fft },
  { "Spline (x=0..3)", 5, { "y0", "y1", "y2", "y3", "x*" }, { 0, 1, 4, 9, 1.5 }, d_spline } };
static const xgroup DAT_G = { "Data", DAT_T, 2, 0 };
XAPP(dat, DAT_G)
