/* Linear Algebra (matrices up to 6x6: det, inverse, rank, RREF, eigen, LU, QR) and a 3-index tensor (up to 3x3x3). */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define LN 6
typedef struct { int r, c; double a[LN * LN]; } mat6;
static mat6 LM[4]; static int ldef[4]; static double TT[27]; static int td[3] = { 2, 2, 2 }, tdef, tslice;
enum { S_LIST, S_DIM, S_EDIT, S_RES };
static int st, sel, ltop, linked[4]; static double D[36]; static form F; static grid G;
typedef struct { char lab[28]; int r, c; double v[36]; char txt[44]; } page;
static page RP[12]; static int rn, rpg, rrow;
static const char *const HC[] = { "1", "2", "3", "4", "5", "6" }, *const LD2[] = { "Row", "Col" }, *const LD3[] = { "d1", "d2", "d3" };

/* ---- numeric helpers ---- */
static double clean(double x) { if (fabs(x) < 1e-11) return 0; double r = round(x); return fabs(x - r) < 1e-9 ? r : x; }
static page *newpage(const char *lab) { page *p = &RP[rn < 12 ? rn++ : 11]; memset(p, 0, sizeof *p); snprintf(p->lab, sizeof p->lab, "%s", lab); return p; }
static void addm(const char *lab, const double *v, int r, int c) { page *p = newpage(lab); p->r = r; p->c = c; for (int i = 0; i < r * c; i++) p->v[i] = clean(v[i]); }
static void addt(const char *lab, const char *t) { page *p = newpage(lab); snprintf(p->txt, sizeof p->txt, "%s", t); }
static void addn(const char *lab, double x) { char b[44]; snprintf(b, sizeof b, "%.10g", clean(x)); addt(lab, b); }
static int rref(double *a, int r, int c, int *piv, double tol) {   /* in place, returns rank; piv[row] = pivot column */
  int rank = 0; for (int col = 0; col < c && rank < r; col++) { int p = rank; for (int i = rank + 1; i < r; i++) if (fabs(a[i * c + col]) > fabs(a[p * c + col])) p = i;
    if (fabs(a[p * c + col]) <= tol) continue; for (int j = 0; j < c; j++) { double t = a[p * c + j]; a[p * c + j] = a[rank * c + j]; a[rank * c + j] = t; }
    double d = a[rank * c + col]; for (int j = 0; j < c; j++) a[rank * c + j] /= d;
    for (int i = 0; i < r; i++) if (i != rank) { double f = a[i * c + col]; if (f != 0) for (int j = 0; j < c; j++) a[i * c + j] -= f * a[rank * c + j]; }
    if (piv) piv[rank] = col; rank++; }
  return rank; }
static int det_of(const mat6 *m, double *out) { int n = m->r; double a[36]; memcpy(a, m->a, sizeof a); double d = 1;
  for (int c = 0; c < n; c++) { int p = c; for (int i = c + 1; i < n; i++) if (fabs(a[i * n + c]) > fabs(a[p * n + c])) p = i; if (fabs(a[p * n + c]) < 1e-14) { *out = 0; return 0; }
    if (p != c) { for (int j = 0; j < n; j++) { double t = a[p * n + j]; a[p * n + j] = a[c * n + j]; a[c * n + j] = t; } d = -d; } d *= a[c * n + c];
    for (int i = c + 1; i < n; i++) { double f = a[i * n + c] / a[c * n + c]; for (int j = c; j < n; j++) a[i * n + j] -= f * a[c * n + j]; } }
  *out = d; return 1; }
static void matmul(const double *a, const double *b, double *o, int n, int k, int m) { for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) { double s = 0; for (int t = 0; t < k; t++) s += a[i * k + t] * b[t * m + j]; o[i * m + j] = s; } }
/* eigenvalues: characteristic polynomial (Faddeev-LeVerrier) + Durand-Kerner */
static int eigvals(const mat6 *m, double *re, double *im) {
  int n = m->r; double A[36], Mk[36], AM[36], c[8]; memcpy(A, m->a, sizeof A); c[n] = 1; memset(Mk, 0, sizeof Mk); for (int i = 0; i < n; i++) Mk[i * n + i] = 1;
  for (int k = 1; k <= n; k++) { if (k > 1) { double T[36]; matmul(A, Mk, T, n, n, n); for (int i = 0; i < n; i++) T[i * n + i] += c[n - k + 1]; memcpy(Mk, T, sizeof T); }
    matmul(A, Mk, AM, n, n, n); double tr = 0; for (int i = 0; i < n; i++) tr += AM[i * n + i]; c[n - k] = -tr / k; }
  double rad = 0; for (int i = 0; i < n; i++) { double v = fabs(c[i]); if (v > rad) rad = v; } rad = 1 + rad;
  double zr[6], zi[6]; for (int i = 0; i < n; i++) { double a = 2 * M_PI * i / n + 0.4; zr[i] = rad * 0.5 * cos(a); zi[i] = rad * 0.5 * sin(a); }
  for (int it = 0; it < 800; it++) { double mv = 0; for (int i = 0; i < n; i++) { double pr = 1, pi = 0, hr, hi; /* p(z) via Horner */ pr = c[n]; pi = 0;
      for (int k = n - 1; k >= 0; k--) { hr = pr * zr[i] - pi * zi[i] + c[k]; hi = pr * zi[i] + pi * zr[i]; pr = hr; pi = hi; }
      double dr = 1, di = 0; for (int j = 0; j < n; j++) if (j != i) { double ar = zr[i] - zr[j], ai = zi[i] - zi[j]; double t = dr * ar - di * ai; di = dr * ai + di * ar; dr = t; }
      double den = dr * dr + di * di; if (den < 1e-300) den = 1e-300; double qr = (pr * dr + pi * di) / den, qi = (pi * dr - pr * di) / den; zr[i] -= qr; zi[i] -= qi; double mm = fabs(qr) + fabs(qi); if (mm > mv) mv = mm; }
    if (mv < 1e-14) break; }
  for (int i = 0; i < n; i++) { re[i] = clean(zr[i]); im[i] = fabs(zi[i]) < 1e-7 * (1 + fabs(zr[i])) ? 0 : zi[i]; }
  for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (re[j] > re[i] + 1e-9) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
  return n; }
static void op_eigen(const mat6 *m) {
  if (m->r != m->c) { ui_error(E_DIM, 0); return; } int n = m->r; double re[6], im[6]; eigvals(m, re, im); char b[48], l[28];
  for (int i = 0; i < n; i++) { snprintf(l, sizeof l, "lambda%d", i + 1); if (im[i] == 0) snprintf(b, sizeof b, "%.8g", clean(re[i])); else snprintf(b, sizeof b, "%.6g%+.6gi", re[i], im[i]); addt(l, b);
    if (im[i] != 0) continue; int dup = 0; for (int j = 0; j < i; j++) if (fabs(re[j] - re[i]) < 1e-7 && im[j] == 0) dup = 1; if (dup) continue;
    double a[36]; for (int r = 0; r < n; r++) for (int c = 0; c < n; c++) a[r * n + c] = m->a[r * n + c] - (r == c ? re[i] : 0); int piv[6]; double sc = 0; for (int k = 0; k < n * n; k++) if (fabs(a[k]) > sc) sc = fabs(a[k]);
    int rank = rref(a, n, n, piv, 1e-6 * (sc > 0 ? sc : 1)); int isp[6] = { 0 }; for (int r = 0; r < rank; r++) isp[piv[r]] = 1; int vn = 0;
    for (int f = 0; f < n && vn < 3; f++) if (!isp[f]) { double v[6] = { 0 }; v[f] = 1; for (int r = 0; r < rank; r++) v[piv[r]] = -a[r * n + f]; int fz = 0; while (fz < n - 1 && fabs(v[fz]) < 1e-12) fz++; double sc2 = v[fz] != 0 ? v[fz] : 1; for (int k = 0; k < n; k++) v[k] /= sc2; int len = 0; b[0] = 0; len += snprintf(b + len, sizeof b - len, "(");
        for (int k = 0; k < n; k++) len += snprintf(b + len, sizeof b - len, k ? ", %.4g" : "%.4g", clean(v[k])); snprintf(b + len, sizeof b - len, ")"); snprintf(l, sizeof l, "vector%d", i + 1); addt(l, b); vn++; } }
}
static void op_lu(const mat6 *m) {
  if (m->r != m->c) { ui_error(E_DIM, 0); return; } int n = m->r; double a[36], L[36] = { 0 }, P[36] = { 0 }; int perm[6]; memcpy(a, m->a, sizeof a); for (int i = 0; i < n; i++) perm[i] = i; int swapped = 0;
  for (int c = 0; c < n; c++) { int p = c; if (fabs(a[c * n + c]) < 1e-12) { for (int i = c + 1; i < n; i++) if (fabs(a[i * n + c]) > fabs(a[p * n + c])) p = i; }
    if (fabs(a[p * n + c]) < 1e-12) { ui_error(E_MATH, 0); return; }
    if (p != c) { swapped = 1; for (int j = 0; j < n; j++) { double t = a[p * n + j]; a[p * n + j] = a[c * n + j]; a[c * n + j] = t; t = L[p * n + j]; L[p * n + j] = L[c * n + j]; L[c * n + j] = t; } int t = perm[p]; perm[p] = perm[c]; perm[c] = t; }
    for (int i = c + 1; i < n; i++) { double f = a[i * n + c] / a[c * n + c]; L[i * n + c] = f; for (int j = c; j < n; j++) a[i * n + j] -= f * a[c * n + j]; } }
  for (int i = 0; i < n; i++) L[i * n + i] = 1; for (int i = 0; i < n; i++) P[i * n + perm[i]] = 1;
  addm("L", L, n, n); addm("U", a, n, n); if (swapped) addm("P (PA=LU)", P, n, n); }
static void op_qr(const mat6 *m) {
  int r = m->r, c = m->c; if (r < c) { ui_error(E_DIM, 0); return; } double Q[36] = { 0 }, R[36] = { 0 };
  for (int j = 0; j < c; j++) { double v[6]; for (int i = 0; i < r; i++) v[i] = m->a[i * c + j];
    for (int k = 0; k < j; k++) { double d = 0; for (int i = 0; i < r; i++) d += Q[i * c + k] * v[i]; R[k * c + j] = d; for (int i = 0; i < r; i++) v[i] -= d * Q[i * c + k]; }
    double nr = 0; for (int i = 0; i < r; i++) nr += v[i] * v[i]; nr = sqrt(nr); if (nr < 1e-12) { ui_error(E_MATH, 0); return; } R[j * c + j] = nr; for (int i = 0; i < r; i++) Q[i * c + j] = v[i] / nr; }
  addm("Q", Q, r, c); addm("R", R, c, c); }
static void do_op(int id, const mat6 *m);
enum { L_DET = 0x5d000, L_INV, L_TRN, L_RANK, L_TR, L_RREF, L_EIG, L_LU, L_QR, L_ADD, L_SUB, L_MUL, L_DIM, L_C12, L_C13, L_C23, L_PERM, L_OUT2, L_OUT3, L_SLICE, L_SHOW, L_PICK };
static void do_op(int id, const mat6 *m) {
  int r = m->r, c = m->c; double o[36];
  switch (id) {
    case L_DET: { if (r != c) { ui_error(E_DIM, 0); return; } double d; det_of(m, &d); addn("det =", d); break; }
    case L_TR: { if (r != c) { ui_error(E_DIM, 0); return; } double t = 0; for (int i = 0; i < r; i++) t += m->a[i * c + i]; addn("trace =", t); break; }
    case L_TRN: for (int i = 0; i < r; i++) for (int j = 0; j < c; j++) o[j * r + i] = m->a[i * c + j]; addm("transpose", o, c, r); break;
    case L_RANK: { double a[36]; memcpy(a, m->a, sizeof a); addn("rank =", rref(a, r, c, NULL, 1e-9)); break; }
    case L_RREF: { double a[36]; memcpy(a, m->a, sizeof a); int rk = rref(a, r, c, NULL, 1e-9); addm("RREF", a, r, c); addn("rank =", rk); break; }
    case L_INV: { if (r != c) { ui_error(E_DIM, 0); return; } double a[72]; int n = r; for (int i = 0; i < n; i++) for (int j = 0; j < 2 * n; j++) a[i * 2 * n + j] = j < n ? m->a[i * n + j] : (j - n == i);
      int piv[6]; int rk = rref(a, n, 2 * n, piv, 1e-11); int ok = rk == n; for (int i = 0; ok && i < n; i++) if (piv[i] != i) ok = 0; if (!ok) { ui_error(E_MATH, 0); return; }
      for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) o[i * n + j] = a[i * 2 * n + n + j]; addm("inverse", o, n, n); break; }
    case L_EIG: op_eigen(m); break; case L_LU: op_lu(m); break; case L_QR: op_qr(m); break;
  }
}
static int sel_is_t(void) { return sel == 4; }
static void show_tensor(const char *name) { for (int k = 0; k < td[2]; k++) { double s[9]; for (int i = 0; i < td[0]; i++) for (int j = 0; j < td[1]; j++) s[i * td[1] + j] = TT[(i * td[1] + j) * td[2] + k]; char l[28]; snprintf(l, sizeof l, "%s[:,:,%d]", name, k + 1); addm(l, s, td[0], td[1]); } }
static void t_contract(int a, int b) {
  if (td[a] != td[b]) { ui_error(E_DIM, 0); return; } int rest = 3 - a - b; /* indices 0..2: a<b, rest is the surviving index */ int n = td[rest]; double o[3] = { 0 };
  for (int s = 0; s < n; s++) for (int t = 0; t < td[a]; t++) { int idx[3]; idx[a] = t; idx[b] = t; idx[rest] = s; o[s] += TT[(idx[0] * td[1] + idx[1]) * td[2] + idx[2]]; } addm("contraction", o, 1, n); }
static void t_permute(int p) {
  static const int PM[6][3] = { { 0, 1, 2 }, { 1, 0, 2 }, { 0, 2, 1 }, { 2, 1, 0 }, { 1, 2, 0 }, { 2, 0, 1 } }; const int *q = PM[p]; int nd[3] = { td[q[0]], td[q[1]], td[q[2]] }; double N[27];
  for (int i = 0; i < td[0]; i++) for (int j = 0; j < td[1]; j++) for (int k = 0; k < td[2]; k++) { int o[3] = { i, j, k }; N[(o[q[0]] * nd[1] + o[q[1]]) * nd[2] + o[q[2]]] = TT[(i * td[1] + j) * td[2] + k]; }
  memcpy(TT, N, sizeof N); memcpy(td, nd, sizeof td); tslice = 0; show_tensor("T"); }
static void t_outer(int three) {
  if (!M.vecdef[0] || !M.vecdef[1] || (three && !M.vecdef[2])) { ui_error(E_NDEF, 0); return; } int a = M.vecn[0], b = M.vecn[1];
  if (!three) { double o[9]; for (int i = 0; i < a; i++) for (int j = 0; j < b; j++) o[i * b + j] = M.vec[0][i] * M.vec[1][j]; addm("VctA x VctB", o, a, b); return; }
  int c = M.vecn[2]; td[0] = a; td[1] = b; td[2] = c; tdef = 1; for (int i = 0; i < a; i++) for (int j = 0; j < b; j++) for (int k = 0; k < c; k++) TT[(i * b + j) * c + k] = M.vec[0][i] * M.vec[1][j] * M.vec[2][k]; show_tensor("T"); }
static void load_edit(void) {
  memset(D, 0, sizeof D);
  if (sel_is_t()) { for (int i = 0; i < td[0]; i++) for (int j = 0; j < td[1]; j++) D[i * td[1] + j] = TT[(i * td[1] + j) * td[2] + tslice]; grid_init(&G, D, td[1], td[0], td[0], HC); }
  else { mat6 *m = &LM[sel]; memcpy(D, m->a, sizeof D); grid_init(&G, D, m->c, m->r, m->r, HC); } G.adv = 1; G.rows = sel_is_t() ? td[0] : LM[sel].r; }
static void share(int i) { if (LM[i].r <= 4 && LM[i].c <= 4) { M.matr[i] = (uint8_t)LM[i].r; M.matc[i] = (uint8_t)LM[i].c; M.matdef[i] = 1; linked[i] = 1; for (int k = 0; k < LM[i].r * LM[i].c; k++) M.mat[i][k] = LM[i].a[k]; } else if (linked[i]) { M.matdef[i] = 0; linked[i] = 0; } }
static void store_edit(void) {
  if (sel_is_t()) { for (int i = 0; i < td[0]; i++) for (int j = 0; j < td[1]; j++) TT[(i * td[1] + j) * td[2] + tslice] = D[i * td[1] + j]; } else { memcpy(LM[sel].a, D, sizeof D); share(sel); } }
static int lin_menu(int id) {
  if (id == L_PICK) { t_permute(ui_picked()); st = S_RES; rpg = 0; rrow = 0; ui_menu_close(); return 1; }
  if (id < L_DET || id > L_SHOW) return 0; ui_menu_close(); rn = 0; rpg = rrow = 0;
  if (st == S_EDIT) store_edit();
  switch (id) {
    case L_ADD: case L_SUB: case L_MUL: { mat6 *a = &LM[0], *b = &LM[1]; if (!ldef[0] || !ldef[1]) { ui_error(E_NDEF, 0); return 1; } double o[36];
      if (id == L_MUL) { if (a->c != b->r) { ui_error(E_DIM, 0); return 1; } matmul(a->a, b->a, o, a->r, a->c, b->c); addm("A x B", o, a->r, b->c); }
      else { if (a->r != b->r || a->c != b->c) { ui_error(E_DIM, 0); return 1; } for (int i = 0; i < a->r * a->c; i++) o[i] = id == L_ADD ? a->a[i] + b->a[i] : a->a[i] - b->a[i]; addm(id == L_ADD ? "A + B" : "A - B", o, a->r, a->c); } st = S_RES; return 1; }
    case L_C12: if (!tdef) { ui_error(E_NDEF, 0); return 1; } t_contract(0, 1); st = rn ? S_RES : st; return 1;
    case L_C13: if (!tdef) { ui_error(E_NDEF, 0); return 1; } t_contract(0, 2); st = rn ? S_RES : st; return 1;
    case L_C23: if (!tdef) { ui_error(E_NDEF, 0); return 1; } t_contract(1, 2); st = rn ? S_RES : st; return 1;
    case L_PERM: { static const char *P[6] = { "(1,2,3) identity", "(2,1,3) swap 1,2", "(1,3,2) swap 2,3", "(3,2,1) swap 1,3", "(2,3,1) cycle", "(3,1,2) cycle" }; if (!tdef) { ui_error(E_NDEF, 0); return 1; } ui_list_pick("Permute indices", P, 6, 0, L_PICK); return 1; }
    case L_OUT2: t_outer(0); st = rn ? S_RES : st; return 1; case L_OUT3: t_outer(1); st = rn ? S_RES : st; return 1;
    case L_SHOW: if (!tdef) { ui_error(E_NDEF, 0); return 1; } show_tensor("T"); st = S_RES; return 1;
    case L_SLICE: tslice = (tslice + 1) % td[2]; if (st == S_EDIT) load_edit(); return 1;
    case L_DIM: if (sel_is_t()) { form_init(&F, 3, LD3); for (int i = 0; i < 3; i++) { F.val[i] = td[i]; F.has[i] = 1; } } else { form_init(&F, 2, LD2); F.val[0] = LM[sel].r ? LM[sel].r : 2; F.val[1] = LM[sel].c ? LM[sel].c : 2; F.has[0] = F.has[1] = 1; } st = S_DIM; return 1;
    default: { if (sel_is_t()) { ui_error(E_DIM, 0); return 1; } if (!ldef[sel]) { ui_error(E_NDEF, 0); return 1; } do_op(id, &LM[sel]); if (rn) st = S_RES; return 1; }
  }
}
static void lin_tools(void) { static menuitem T[22]; int n = 0;
  if (st == S_LIST || st == S_EDIT || st == S_RES) {
    T[n++] = (menuitem){ "Dimension", L_DIM, 0, 0 };
    if (!sel_is_t()) { static const struct { const char *l; int id; } U[] = { { "Determinant", L_DET }, { "Inverse", L_INV }, { "Transpose", L_TRN }, { "Rank", L_RANK }, { "Trace", L_TR }, { "RREF", L_RREF }, { "Eigen", L_EIG }, { "LU", L_LU }, { "QR", L_QR }, { "A + B", L_ADD }, { "A - B", L_SUB }, { "A x B", L_MUL } };
      for (int i = 0; i < 12; i++) T[n++] = (menuitem){ U[i].l, U[i].id, 0, 0 }; }
    else { static const struct { const char *l; int id; } U[] = { { "Next slice", L_SLICE }, { "Show slices", L_SHOW }, { "Contract 1,2", L_C12 }, { "Contract 1,3", L_C13 }, { "Contract 2,3", L_C23 }, { "Permute", L_PERM }, { "Outer VctA,VctB", L_OUT2 }, { "Outer A,B,C -> T", L_OUT3 } };
      for (int i = 0; i < 8; i++) T[n++] = (menuitem){ U[i].l, U[i].id, 0, 0 }; } }
  ui_open_tools(T, n); }
/* MatA-D are the Matrix app's matrices: load them on entry; store_edit() writes changes back. */
static void lin_enter(void) {
  g_xtick = NULL; st = S_LIST; sel = 0;
  for (int i = 0; i < 4; i++) {
    if (M.matdef[i]) { LM[i].r = M.matr[i]; LM[i].c = M.matc[i]; memset(LM[i].a, 0, sizeof LM[i].a); for (int k = 0; k < LM[i].r * LM[i].c; k++) LM[i].a[k] = M.mat[i][k]; ldef[i] = 1; linked[i] = 1; }
    else if (linked[i]) { ldef[i] = 0; linked[i] = 0; }   /* deleted in Matrix */
  }
  static int seeded;
  if (!seeded) {   /* worked examples so every tool has data; they reach Matrix only once edited */
    seeded = 1; if (!ldef[0]) { LM[0] = (mat6){ 2, 2, { 2, 1, 1, 2 } }; ldef[0] = 1; } if (!ldef[1]) { LM[1] = (mat6){ 2, 2, { 4, 3, 6, 3 } }; ldef[1] = 1; }
    for (int i = 0; i < 8; i++) TT[i] = i + 1; td[0] = td[1] = td[2] = 2; tdef = 1; } }
static void lin_key(int k) {
  switch (st) {
    case S_LIST: if (k == JK_BACK || k == JK_AC) { ui_launch(APP_MAT); break; } if (k == JK_UP && sel > 0) sel--; else if (k == JK_DOWN && sel < 4) sel++; if (sel < ltop) ltop = sel; if (sel > ltop + 3) ltop = sel - 3;
      if (k == JK_OK || k == JK_EXE) { if (sel_is_t() ? tdef : ldef[sel]) { st = S_EDIT; load_edit(); } else lin_menu(L_DIM); } break;
    case S_DIM: if (k == JK_AC || k == JK_BACK) { st = S_LIST; break; }
      if (form_key(&F, k)) { if (sel_is_t()) { int a = (int)F.val[0], b = (int)F.val[1], c = (int)F.val[2]; if (a < 1 || a > 3 || b < 1 || b > 3 || c < 1 || c > 3) { ui_error(E_RANGE, 0); break; } td[0] = a; td[1] = b; td[2] = c; tdef = 1; memset(TT, 0, sizeof TT); tslice = 0; }
        else { int a = (int)F.val[0], b = (int)F.val[1]; if (a < 1 || a > LN || b < 1 || b > LN) { ui_error(E_RANGE, 0); break; } if (!ldef[sel] || LM[sel].r != a || LM[sel].c != b) memset(LM[sel].a, 0, sizeof LM[sel].a); LM[sel].r = a; LM[sel].c = b; ldef[sel] = 1; share(sel); }
        st = S_EDIT; load_edit(); } break;
    case S_EDIT: if ((k == JK_AC && !G.in.ed.n) || k == JK_BACK) { store_edit(); st = S_LIST; break; }
      if (k == JK_ADD && sel_is_t()) { store_edit(); tslice = (tslice + 1) % td[2]; load_edit(); break; }
      grid_key(&G, k); store_edit(); break;
    case S_RES: if (k == JK_AC || k == JK_BACK) { st = S_LIST; break; } if (k == JK_RIGHT && rpg + 1 < rn) { rpg++; rrow = 0; } else if (k == JK_LEFT && rpg > 0) { rpg--; rrow = 0; }
      else if (k == JK_DOWN) { if (RP[rpg].r > 4 && rrow + 4 < RP[rpg].r) rrow++; else if (rpg + 1 < rn) { rpg++; rrow = 0; } } else if (k == JK_UP) { if (rrow > 0) rrow--; else if (rpg > 0) { rpg--; rrow = 0; } } break;
  }
}
static void fmtn(double x, char *b, int cap) { snprintf(b, cap, "%.4g", clean(x)); }
static void lin_draw(void) {
  char b[64]; g_xtitle = "Linear Algebra";
  switch (st) {
    case S_LIST: for (int r = 0; r < 4; r++) { int i = ltop + r; if (i > 4) break; int y = 8 + r * 14; if (i < 4) { snprintf(b, sizeof b, "Mat%c", 'A' + i); gfx_text(&jy_fontL, 3, y, b, 2); if (ldef[i]) snprintf(b, sizeof b, "%d\xc3\x97%d", LM[i].r, LM[i].c); else snprintf(b, sizeof b, "None"); }
        else { gfx_text(&jy_fontL, 3, y, "Tensor T", 2); if (tdef) snprintf(b, sizeof b, "%d\xc3\x97%d\xc3\x97%d", td[0], td[1], td[2]); else snprintf(b, sizeof b, "None"); } gfx_text_r(&jy_fontL, 186, y, b, 2); if (i == sel) gfx_invert(0, y, 188, 14); } break;
    case S_DIM: gfx_text(&jy_fontM, 2, 9, sel_is_t() ? "Tensor T" : "Matrix", 2); gfx_hline(0, 191, 19, 1); for (int i = 0; i < F.n; i++) { int y = 22 + i * 14; int x = gfx_text(&jy_fontL, 4, y, F.label[i], 2); x = gfx_text(&jy_fontL, x + 2, y, "=", 2);
        if (i == F.sel && F.in.ed.n) ed_draw(&F.in.ed, x + 4, y + 11, 0, 188 - x - 4, 1); else { snprintf(b, sizeof b, "%g", F.val[i]); gfx_text_r(&jy_fontL, 186, y, b, 2); } if (i == F.sel && !F.in.ed.n) gfx_invert(0, y, 188, 14); } break;
    case S_EDIT: if (sel_is_t()) { snprintf(b, sizeof b, "T[:,:,%d] +:next", tslice + 1); gfx_text(&jy_fontS, 90, 9, b, 2); } else { snprintf(b, sizeof b, "Mat%c", 'A' + sel); gfx_text(&jy_fontS, 150, 9, b, 2); } grid_draw(&G, 8); break;
    case S_RES: { page *p = &RP[rpg]; snprintf(b, sizeof b, "%s", p->lab); gfx_text(&jy_fontS, 2, 9, b, 2); snprintf(b, sizeof b, "%d/%d", rpg + 1, rn); gfx_text_r(&jy_fontS, 150, 9, b, 2);
      if (p->txt[0]) { gfx_text_r(&jy_fontL, 188, 36, p->txt, 2); break; }
      int cw = p->c > 4 ? 30 : 40, x0 = (192 - p->c * cw) / 2; if (x0 < 6) x0 = 6; int vis = p->r < 4 ? p->r : 4, y0 = 20 + (4 - vis) * 5;
      for (int i = 0; i < vis; i++) for (int j = 0; j < p->c; j++) { fmtn(p->v[(rrow + i) * p->c + j], b, sizeof b); int w = gfx_text_w(&jy_fontM, b); gfx_text(&jy_fontM, x0 + j * cw + cw - 4 - w, y0 + i * 11, b, 2); }
      gfx_vline(x0 - 2, y0 - 2, y0 + vis * 11, 2); gfx_vline(x0 + p->c * cw, y0 - 2, y0 + vis * 11, 2); if (rrow > 0) gfx_tri(184, 22, 0, 3, 2); if (rrow + 4 < p->r) gfx_tri(184, 58, 1, 3, 2); break; }
  }
}
const appvt app_lin = { lin_enter, lin_key, lin_draw, lin_menu, lin_tools, NULL };
