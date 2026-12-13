/* Distribution app: Normal PD/CD, Inverse Normal, Binomial PD/CD, Poisson PD/CD. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>

enum { D_BPD = 0x51000, D_BCD, D_NPD, D_NCD, D_INV, D_PPD, D_PCD, D_LIST, D_VAR };
enum { DS_NONE, DS_LIST, DS_FORM, DS_RES };
static int ds, dk, listmode; static form F; static double LX[46]; static grid GL; static resview RV;
static const char *const HX[] = { "x" };
static menuitem DM[7], DM2[2];
static void open_menu(void) { static const struct { const char *l; int id; } T[] = { { "Binomial PD", D_BPD }, { "Binomial CD", D_BCD }, { "Normal PD", D_NPD }, { "Normal CD", D_NCD }, { "Inverse Normal", D_INV }, { "Poisson PD", D_PPD }, { "Poisson CD", D_PCD } };
  for (int i = 0; i < 7; i++) DM[i] = (menuitem){ T[i].l, T[i].id, 0, 0 }; ui_menu_open("Distribution", DM, 7, 0); }
static void d_enter(void) { ds = DS_NONE; open_menu(); }
static double pois(int k, double l) { if (k < 0) return 0; return exp(-l + k * log(l) - stat_gamma_ln(k + 1.0)); }
static double calc1(double x) { /* discrete pmf/cdf for list or variable mode */
  double A = F.val[F.n - 2], B = F.val[F.n - 1]; int xi = (int)x; double s = 0;
  switch (dk) {
    case D_BPD: return binom_pmf((int)A, B, xi); case D_BCD: for (int k = 0; k <= xi; k++) s += binom_pmf((int)A, B, k); return s > 1 ? 1 : s;
    case D_PPD: return pois(xi, F.val[F.n - 1]); default: for (int k = 0; k <= xi; k++) s += pois(k, F.val[F.n - 1]); return s > 1 ? 1 : s; }
}
static void add_real(const char *l, double v) { jv j; jv_real(&j, v); rv_add_value(&RV, l, &j); }
static void run(void) {
  rv_clear(&RV); int e = 0;
  if (dk == D_NPD) { double x = F.val[0], s = F.val[1], m = F.val[2]; if (s <= 0) e = E_MATH; else add_real("p =", exp(-(x - m) * (x - m) / (2 * s * s)) / (s * sqrt(2 * M_PI))); }
  else if (dk == D_NCD) { double lo = F.val[0], up = F.val[1], s = F.val[2], m = F.val[3]; if (s <= 0 || lo > up) e = E_MATH; else { add_real("p =", norm_cdf((up - m) / s) - norm_cdf((lo - m) / s)); add_real("z:Low =", (lo - m) / s); add_real("z:Up =", (up - m) / s); } }
  else if (dk == D_INV) { double p = F.val[0], s = F.val[1], m = F.val[2]; if (p <= 0 || p >= 1 || s <= 0) e = E_MATH; else add_real("xInv =", m + s * norm_inv(p)); }
  else if (listmode) {
    for (int r = 0; r < GL.rows && RV.n < 12; r++) { char b[24]; snprintf(b, sizeof b, "x=%g P=", LX[r]); add_real(b, calc1(LX[r])); }
    if (!GL.rows) e = E_ARG;
  } else {
    double x = F.val[0]; int dp = dk == D_BPD || dk == D_BCD; if (x < 0 || x != floor(x)) e = E_MATH;
    if (dp && (F.val[1] != floor(F.val[1]) || F.val[1] < 0 || F.val[2] < 0 || F.val[2] > 1)) e = E_MATH; if (!dp && F.val[1] <= 0) e = E_MATH;
    if (!e) add_real("p =", calc1(x));
  }
  if (e) { ui_error(e, 0); return; } ds = DS_RES;
}
static void to_form(void) {
  static const char *const LN[] = { "x", "\xcf\x83", "\xce\xbc" }, *const LC[] = { "Lower", "Upper", "\xcf\x83", "\xce\xbc" }, *const LI[] = { "Area", "\xcf\x83", "\xce\xbc" };
  static const char *const LB[] = { "x", "N", "p" }, *const LBL[] = { "N", "p" }, *const LP[] = { "x", "\xce\xbb" }, *const LPL[] = { "\xce\xbb" };
  if (dk == D_NPD) form_init(&F, 3, LN); else if (dk == D_NCD) form_init(&F, 4, LC); else if (dk == D_INV) form_init(&F, 3, LI);
  else if (dk == D_BPD || dk == D_BCD) { if (listmode) form_init(&F, 2, LBL); else form_init(&F, 3, LB); }
  else { if (listmode) form_init(&F, 1, LPL); else form_init(&F, 2, LP); }
  if (dk == D_NPD || dk == D_NCD || dk == D_INV) { F.val[F.n - 2] = 1; F.val[F.n - 1] = 0; } ds = DS_FORM;
}
static void d_key(int k) {
  if (ds == DS_NONE) { if (k == JK_OK || k == JK_EXE) open_menu(); return; }
  if (ds == DS_LIST) { if (k == JK_OK && !GL.in.ed.n) { to_form(); return; } grid_key(&GL, k); return; }
  if (ds == DS_FORM) { if (form_key(&F, k)) run(); else if (k == JK_AC && !F.in.ed.n) { } return; }
  if (ds == DS_RES) { if (rv_key(&RV, k)) return; if (k == JK_AC || k == JK_BACK || k == JK_OK || k == JK_EXE) { ds = (listmode ? DS_LIST : DS_FORM); } }
}
static void d_draw(void) {
  if (ds == DS_NONE) gfx_text(&jy_fontL, 4, 24, "Distribution: [OK]", 2); else if (ds == DS_LIST) grid_draw(&GL, 8); else if (ds == DS_FORM) form_draw(&F); else rv_draw(&RV);
}
static int d_menu(int id) {
  if (id >= D_BPD && id <= D_PCD) { dk = id; if (id == D_NPD || id == D_NCD || id == D_INV) { listmode = 0; to_form(); return 0; } DM2[0] = (menuitem){ "List", D_LIST, 0, 0 }; DM2[1] = (menuitem){ "Variable", D_VAR, 0, 0 }; ui_menu_close(); ui_menu_open("Data", DM2, 2, 0); return 1; }
  if (id == D_LIST) { listmode = 1; for (int i = 0; i < 46; i++) LX[i] = NAN; grid_init(&GL, LX, 1, 45, 0, HX); ds = DS_LIST; return 0; }
  if (id == D_VAR) { listmode = 0; to_form(); return 0; }
  return 0;
}
static const menuitem DT[] = { { "Select Type", D_BPD, 0, 0 } };
static void d_tools(void) { static menuitem t[1]; t[0] = (menuitem){ "Select Type", 0x51100, 0, 0 }; ui_open_tools(t, 1); }
static int d_menu2(int id) { if (id == 0x51100) { ui_menu_close(); open_menu(); return 1; } return d_menu(id); }
const appvt app_dist = { d_enter, d_key, d_draw, d_menu2, d_tools, NULL };
