/* Equation app (simultaneous, polynomial, solver) and Inequality app. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>

enum { Q_S2 = 0x53000, Q_S3, Q_S4, Q_P2, Q_P3, Q_P4, Q_SOLVER, Q_MENU, I_D2 = 0x54000, I_D3, I_D4, I_GT = 0x54100, I_LT, I_GE, I_LE };
enum { QS_NONE, QS_GRID, QS_FORM, QS_RES, QS_EQIN, QS_VARS };
static int qs, qkind, croots = 1; /* Complex Roots setting (Polynomial) */
enum { Q_CROOT = 0x53100, Q_CROOT_PICK = 0x53110 }; static double QD[4 * 5]; static grid G; static form F; static resview RV;
static const char *const HS[] = { "a", "b", "c", "d", "e" }, *const PL[] = { "a", "b", "c", "d", "e" };
static tok EQ[TK_MAXLEN]; static int eqn, eqpos, nvars, vidx[9]; static const char *const VN = "ABCDEFxyz";
static char vlab[9][4]; static const char *vptr[9];
static menuitem QM[4], QSIM[3], QPOLY[3], QTOP[3];
static void q_menu_open(void) { QSIM[0] = (menuitem){ "2 unknowns", Q_S2, 0, 0 }; QSIM[1] = (menuitem){ "3 unknowns", Q_S3, 0, 0 }; QSIM[2] = (menuitem){ "4 unknowns", Q_S4, 0, 0 }; QPOLY[0] = (menuitem){ "Degree 2", Q_P2, 0, 0 }; QPOLY[1] = (menuitem){ "Degree 3", Q_P3, 0, 0 }; QPOLY[2] = (menuitem){ "Degree 4", Q_P4, 0, 0 };
  QTOP[0] = (menuitem){ "Simul Equation", 0, QSIM, 3 }; QTOP[1] = (menuitem){ "Polynomial", 0, QPOLY, 3 }; QTOP[2] = (menuitem){ "Solver", Q_SOLVER, 0, 0 }; ui_menu_open("Equation", QTOP, 3, 0); }
static void q_enter(void) { qs = QS_NONE; q_menu_open(); }
static void add_nice(const char *l, double x) { jv v; jv_nice(&v, x); rv_add_value(&RV, l, &v); }
static void solve_simul(int n) {
  double A[4][5]; for (int r = 0; r < n; r++) for (int c = 0; c <= n; c++) A[r][c] = QD[r * (n + 1) + c];
  for (int i = 0; i < n; i++) { int p = i; for (int j = i + 1; j < n; j++) if (fabs(A[j][i]) > fabs(A[p][i])) p = j;
    if (fabs(A[p][i]) < 1e-12) { ui_error(E_MATH, 0); return; }
    for (int k = 0; k <= n; k++) { double t = A[i][k]; A[i][k] = A[p][k]; A[p][k] = t; }
    for (int j = 0; j < n; j++) if (j != i) { double m = A[j][i] / A[i][i]; for (int k = i; k <= n; k++) A[j][k] -= m * A[i][k]; } }
  rv_clear(&RV); const char *nm[4] = { "x =", "y =", "z =", "t =" }; for (int i = 0; i < n; i++) add_nice(nm[i], A[i][n] / A[i][i]); qs = QS_RES;
}
static void solve_poly_form(int deg) {
  double c[5]; for (int i = 0; i <= deg; i++) c[i] = F.val[deg - i]; /* a is highest */
  if (c[deg] == 0) { ui_error(E_MATH, 0); return; } rv_clear(&RV);
  if (deg == 2) {
    jv a, b, cc, t1, t2, D, s, num, den; jv_nice(&a, F.val[0]); jv_nice(&b, F.val[1]); jv_nice(&cc, F.val[2]);
    jv_mul(&b, &b, &t1); jv four; jv_rat(&four, 4, 1); jv_mul(&four, &a, &t2); jv_mul(&t2, &cc, &t2); jv_sub(&t1, &t2, &D);
    if (D.x > 1e-14 || (D.x < -1e-14)) {
      if (D.x < 0 && !croots) { ui_message("No Real Roots", ""); return; }
      if (D.x < 0) { double re = -F.val[1] / (2 * F.val[0]), im = sqrt(-D.x) / (2 * fabs(F.val[0])); jv c1, c2; c1.t = c2.t = V_CPLX; c1.ex = c2.ex = EX_NONE; c1.x = c2.x = re; c1.y = im; c2.y = -im; rv_add_value(&RV, "x1 =", &c1); rv_add_value(&RV, "x2 =", &c2); }
      else { jv two; jv_rat(&two, 2, 1); jv_sqrt(&D, &s); jv nb; jv zero; jv_rat(&zero, 0, 1); jv_sub(&zero, &b, &nb); jv_mul(&two, &a, &den);
        jv_add(&nb, &s, &num); jv x1; jv_div(&num, &den, &x1); jv_sub(&nb, &s, &num); jv x2; jv_div(&num, &den, &x2); rv_add_value(&RV, "x1 =", &x1); rv_add_value(&RV, "x2 =", &x2); }
    } else { jv zero, two, nb, den, x1; jv_rat(&zero, 0, 1); jv_rat(&two, 2, 1); jv_sub(&zero, &b, &nb); jv_mul(&two, &a, &den); jv_div(&nb, &den, &x1); rv_add_value(&RV, "x =", &x1); }
    { double a2 = F.val[0], b2 = F.val[1], c2 = F.val[2], xv = -b2 / (2 * a2), yv = c2 - b2 * b2 / (4 * a2); const char *mm = a2 > 0 ? "Min" : "Max"; char lb[16];
      snprintf(lb, sizeof lb, "%s x =", mm); add_nice(lb, xv); snprintf(lb, sizeof lb, "%s y =", mm); add_nice(lb, yv); }
  } else {
    double re[4], im[4]; solve_poly(deg, c, re, im); char lb[16]; int k = 0, nreal = 0;
    for (int i = 0; i < deg; i++) if (im[i] == 0) nreal++;
    if (!croots && !nreal) { ui_message("No Real Roots", ""); return; }
    for (int i = 0; i < deg; i++) if (im[i] == 0) { snprintf(lb, sizeof lb, "x%d =", ++k); add_nice(lb, re[i]); }
    if (deg == 3) { double a3 = F.val[0], b3 = F.val[1], c3 = F.val[2], disc = b3 * b3 - 3 * a3 * c3;
      if (disc > 1e-12) { double sq = sqrt(disc);
        for (int e = 0; e < 2; e++) { double xv = (-b3 + (e ? -sq : sq)) / (3 * a3), yv = ((a3 * xv + b3) * xv + c3) * xv + F.val[3]; int ismin = (6 * a3 * xv + 2 * b3) > 0;
          snprintf(lb, sizeof lb, "Local %s x =", ismin ? "Min" : "Max"); add_nice(lb, xv); snprintf(lb, sizeof lb, "Local %s y =", ismin ? "Min" : "Max"); add_nice(lb, yv); } }
      else rv_add_text(&RV, "No Local Max/Min", ""); }
    if (croots) for (int i = 0; i < deg; i++) if (im[i] != 0) { snprintf(lb, sizeof lb, "x%d =", ++k); jv cv; cv.t = V_CPLX; cv.ex = EX_NONE; cv.x = re[i]; cv.y = im[i]; rv_add_value(&RV, lb, &cv); }
  }
  qs = QS_RES;
}
/* ---- solver ---- */
static void eq_cb(const tok *t, int n) {
  memcpy(EQ, t, n * sizeof(tok)); eqn = n; eqpos = -1; nvars = 0; for (int i = 0; i < n; i++) if (t[i] == TK_EQ && eqpos < 0) eqpos = i;
  for (int i = 0; i < n; i++) if (t[i] >= TK_VAR0 && t[i] < TK_VAR0 + 9) { int v = t[i] - TK_VAR0, seen = 0; for (int k = 0; k < nvars; k++) if (vidx[k] == v) seen = 1; if (!seen && nvars < 9) vidx[nvars++] = v; }
  if (!nvars) { ui_error(E_SYNTAX, 0); return; }
  for (int i = 0; i < nvars; i++) { snprintf(vlab[i], 4, "%c", VN[vidx[i]]); vptr[i] = vlab[i]; }
  form_init(&F, nvars, vptr); for (int i = 0; i < nvars; i++) { F.val[i] = M.var[vidx[i]]; F.has[i] = 1; } qs = QS_VARS;
}
static int lr(double x, int vi, double *out) {
  jv a, b; int ep; double sv = M.var[vi]; uint8_t se = M.varex[vi]; M.var[vi] = x; M.varex[vi] = 0; int e;
  if (eqpos < 0) { e = jy_eval_toks(EQ, eqn, &a, &ep, 0); b.x = 0; }
  else { e = eqpos == 0 ? E_SYNTAX : jy_eval_toks(EQ, eqpos, &a, &ep, 0); if (!e) e = eqpos + 1 >= eqn ? E_SYNTAX : jy_eval_toks(EQ + eqpos + 1, eqn - eqpos - 1, &b, &ep, 0); }
  M.var[vi] = sv; M.varex[vi] = se; if (e || a.t != V_REAL || b.t != V_REAL) return 1; *out = a.x - (eqpos < 0 ? 0 : b.x); return 0;
}
static void do_solve(int fi) {
  int vi = vidx[fi]; for (int i = 0; i < nvars; i++) if (i != fi) { M.var[vidx[i]] = F.val[i]; M.varex[vidx[i]] = 0; }
  double x0 = F.val[fi], best = NAN, bd = 1e300;
  for (double sc = 1; sc <= 1e8 && isnan(best); sc *= 10) {
    int N = 800; double prev = 0, px = 0; int havep = 0;
    for (int i = 0; i <= N; i++) { double x = x0 - sc + 2 * sc * i / N, f; if (lr(x, vi, &f) || !isfinite(f)) { havep = 0; continue; }
      if (havep && (f == 0 || (prev < 0) != (f < 0))) { double lo = px, hi = x, flo = prev; for (int k = 0; k < 200; k++) { double m = 0.5 * (lo + hi), fm; if (lr(m, vi, &fm)) break; if ((flo < 0) == (fm < 0)) { lo = m; flo = fm; } else hi = m; }
        double r = 0.5 * (lo + hi), fr; if (!lr(r, vi, &fr) && fabs(fr) < 1e-6 * (1 + fabs(prev) + fabs(f)) + 1e-9 && fabs(r - x0) < bd) { bd = fabs(r - x0); best = r; } }
      prev = f; px = x; havep = 1; }
  }
  if (isnan(best)) { ui_error(E_MATH, 0); return; }
  double rb = round(best); if (fabs(best - rb) < 1e-10 * (1 + fabs(best))) best = rb;
  F.val[fi] = best; M.var[vi] = best; M.varex[vi] = 0; rv_clear(&RV); char lb[8]; snprintf(lb, sizeof lb, "%c =", VN[vi]); add_nice(lb, best);
  double fr; if (!lr(best, vi, &fr)) { if (fabs(fr) < 1e-9) fr = 0; jv v; jv_real(&v, fr); rv_add_value(&RV, "L\xe2\x88\x92R =", &v); } qs = QS_RES; qkind = Q_SOLVER;
}
static void q_key(int k) {
  switch (qs) {
    case QS_NONE: if (k == JK_OK) q_menu_open(); break;
    case QS_GRID: if (k == JK_OK && !G.in.ed.n) { solve_simul(G.cols - 1); break; } grid_key(&G, k); break;
    case QS_FORM: if (form_key(&F, k)) solve_poly_form(F.n - 1); break;
    case QS_VARS: if (k == JK_OK && !F.in.ed.n) { do_solve(F.sel); break; } if (k == JK_AC && !F.in.ed.n) { ui_input("Equation", EQ, eqn, eq_cb, CF_EQ); break; } form_key(&F, k); break;
    case QS_RES: if (rv_key(&RV, k)) break; if (k == JK_AC || k == JK_BACK || k == JK_OK || k == JK_EXE) qs = qkind == Q_SOLVER ? QS_VARS : qkind <= Q_S4 ? QS_GRID : QS_FORM; break;
  }
}
static void q_draw(void) {
  switch (qs) { case QS_NONE: gfx_text(&jy_fontL, 4, 24, "Equation: [OK]", 2); break; case QS_GRID: grid_draw(&G, 8); break; case QS_FORM: case QS_VARS: form_draw(&F); break; case QS_RES: rv_draw(&RV); break; }
}
static int q_menu(int id) {
  qkind = id;
  if (id == Q_S2 || id == Q_S3 || id == Q_S4) { int n = id == Q_S2 ? 2 : id == Q_S3 ? 3 : 4; for (int i = 0; i < 20; i++) QD[i] = 0; grid_init(&G, QD, n + 1, n, n, HS); G.adv = 1; for (int i = 0; i < n * (n + 1); i++) QD[i] = 0; qs = QS_GRID; return 0; }
  if (id >= Q_P2 && id <= Q_P4) { int d = id - Q_P2 + 2; form_init(&F, d + 1, PL); qs = QS_FORM; return 0; }
  if (id == Q_SOLVER) { ui_menu_close(); ui_input("Equation", EQ, eqn, eq_cb, CF_EQ); return 1; }
  return 0;
}
static void q_tools(void) { int n = 0; QM[n++] = (menuitem){ "Select Type", Q_MENU, 0, 0 }; if (qkind >= Q_P2 && qkind <= Q_P4 && qs != QS_NONE) QM[n++] = (menuitem){ "Complex Roots", Q_CROOT, 0, 0 }; ui_open_tools(QM, n); }
static int q_menu2(int id) { if (id == Q_CROOT) { static const char *const O[] = { "On", "Off" }; ui_list_pick("Complex Roots", O, 2, croots ? 0 : 1, Q_CROOT_PICK); return 1; }
  if (id == Q_CROOT_PICK) { croots = ui_picked() == 0; return 0; }
  if (id == Q_MENU) { ui_menu_close(); q_menu_open(); return 1; } return q_menu(id); }
static void q_catalog(void) { if (qs == QS_EQIN) ui_open_catalog(NULL, NULL, 0); }
const appvt app_eq = { q_enter, q_key, q_draw, q_menu2, q_tools, NULL };

/* ================= Inequality ================= */
enum { IS_NONE, IS_FORM, IS_RES };
static int is, ideg, itype; static form IF; static resview IRV;
static menuitem ID[3], IT[4];
static void i_menu_open(void) { static const char *const L[] = { "ax\xc2\xb2+bx+c", "ax\xc2\xb3+bx\xc2\xb2+cx+d", "ax\xe2\x81\xb4+bx\xc2\xb3+cx\xc2\xb2+dx+e" };
  for (int i = 0; i < 3; i++) ID[i] = (menuitem){ L[i], I_D2 + i, 0, 0 }; ui_menu_open("Inequality", ID, 3, 0); }
static void i_enter(void) { is = IS_NONE; i_menu_open(); }
static double peval(const double *c, int deg, double x) { double r = 0; for (int i = deg; i >= 0; i--) r = r * x + c[i]; return r; }
static void rng_tokens(tok *t, int *n, bool hasl, double lo, bool incl, bool hasu, double up, bool incu) {
  *n = 0; tok tmp[40]; int k;
  if (hasl) { k = fmt_nice(lo, tmp, 40); memcpy(t + *n, tmp, k * sizeof(tok)); *n += k; t[(*n)++] = incl ? TK_LE : TK_LT; }
  t[(*n)++] = TK_VAR0 + 6;
  if (hasu) { t[(*n)++] = incu ? TK_LE : TK_LT; k = fmt_nice(up, tmp, 40); memcpy(t + *n, tmp, k * sizeof(tok)); *n += k; }
}
static void i_solve(void) {
  double c[5], re[4], im[4]; int deg = ideg; for (int i = 0; i <= deg; i++) c[i] = IF.val[deg - i];
  if (c[deg] == 0) { ui_error(E_MATH, 0); return; }
  double r[4]; int k = 0; solve_poly(deg, c, re, im);
  for (int i = 0; i < deg; i++) if (im[i] == 0) { /* clean up */ double rr = round(re[i] * 1e9) / 1e9; r[k++] = rr; }
  for (int i = 1; i < k; i++) { double t = r[i]; int j = i - 1; while (j >= 0 && r[j] > t) { r[j + 1] = r[j]; j--; } r[j + 1] = t; }
  int m = 0; for (int i = 0; i < k; i++) if (m == 0 || fabs(r[i] - r[m - 1]) > 1e-7) r[m++] = r[i]; k = m;
  bool strict = itype == I_GT - I_GT || itype == I_LT - I_GT; bool gt = itype == I_GT - I_GT || itype == I_GE - I_GT;
  /* cells: I0,R0,I1,R1..Ik  => 2k+1 cells */
  int nc = 2 * k + 1; bool ok[9];
  for (int i = 0; i < nc; i++) { double v;
    if (i % 2) { v = 0; ok[i] = !strict; } /* root: poly == 0 */
    else { int j = i / 2; double x = k == 0 ? 0 : j == 0 ? r[0] - 1 : j == k ? r[k - 1] + 1 : 0.5 * (r[j - 1] + r[j]); v = peval(c, deg, x); ok[i] = gt ? v > 0 : v < 0; } }
  rv_clear(&IRV); int rcount = 0; tok t[100]; int n;
  for (int s = 0; s < nc;) { if (!ok[s]) { s++; continue; } int e = s; while (e + 1 < nc && ok[e + 1]) e++;
    bool hasl = s != 0, hasu = e != nc - 1; double lo = 0, up = 0; bool il = false, iu = false;
    if (hasl) { if (s % 2) { lo = r[s / 2]; il = true; } else { lo = r[s / 2 - 1]; il = false; } }
    if (hasu) { if (e % 2) { up = r[e / 2]; iu = true; } else { up = r[e / 2]; iu = false; } }
    if (s == e && s % 2) { n = 0; t[n++] = TK_VAR0 + 6; t[n++] = TK_EQ; tok tmp[40]; int q = fmt_nice(r[s / 2], tmp, 40); memcpy(t + n, tmp, q * sizeof(tok)); n += q; }
    else rng_tokens(t, &n, hasl, lo, il, hasu, up, iu);
    char lb[8]; snprintf(lb, sizeof lb, "%d.", ++rcount); rv_add_toks(&IRV, lb, t, n); s = e + 1; }
  if (!rcount) rv_add_text(&IRV, "", "No Solution");
  else if (rcount == 1 && nc == 1 + 2 * k) { bool all = true; for (int i = 0; i < nc; i++) if (!ok[i]) all = false; if (all) { rv_clear(&IRV); rv_add_text(&IRV, "", "All real numbers"); } }
  is = IS_RES;
}
static void i_key(int k) {
  if (is == IS_NONE) { if (k == JK_OK) i_menu_open(); return; }
  if (is == IS_FORM) { if (form_key(&IF, k)) i_solve(); return; }
  if (rv_key(&IRV, k)) return; if (k == JK_AC || k == JK_BACK || k == JK_OK || k == JK_EXE) is = IS_FORM;
}
static void i_draw(void) {
  if (is == IS_NONE) gfx_text(&jy_fontL, 4, 24, "Inequality: [OK]", 2);
  else if (is == IS_FORM) { form_draw(&IF); } else rv_draw(&IRV);
}
static int i_menu(int id) {
  if (id >= I_D2 && id <= I_D4) { ideg = id - I_D2 + 2; static const char *const L[] = { "ax\xc2\xb2+bx+c", "ax\xc2\xb3+...", "ax\xe2\x81\xb4+..." };
    static const char *const T[4] = { "> 0", "< 0", "\xe2\x89\xa5 0", "\xe2\x89\xa4 0" }; (void)L; char *dummy = 0; (void)dummy;
    static char lab[4][32]; for (int i = 0; i < 4; i++) { snprintf(lab[i], sizeof lab[i], "%s %s", ideg == 2 ? "ax\xc2\xb2+bx+c" : ideg == 3 ? "ax\xc2\xb3+bx\xc2\xb2+cx+d" : "ax\xe2\x81\xb4+...", T[i]); IT[i] = (menuitem){ lab[i], I_GT + i, 0, 0 }; }
    ui_menu_close(); ui_menu_open("Type", IT, 4, 0); return 1; }
  if (id >= I_GT && id <= I_LE) { itype = id - I_GT; form_init(&IF, ideg + 1, PL); is = IS_FORM; return 0; }
  return 0;
}
static void i_tools(void) { static menuitem t[1]; t[0] = (menuitem){ "Select Type", I_D2 + 100, 0, 0 }; ui_open_tools(t, 1); }
static int i_menu2(int id) { if (id == I_D2 + 100) { ui_menu_close(); i_menu_open(); return 1; } return i_menu(id); }
const appvt app_ineq = { i_enter, i_key, i_draw, i_menu2, i_tools, NULL };
