/* Ratio and Math Box apps. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ---------------- Ratio ---------------- */
enum { RT_X = 0x57000, RT_D };
static int rst, rkind; static form RF; static resview RRV;
static menuitem RM[2];
static void r_menu(void) { RM[0] = (menuitem){ "a:b=X:d", RT_X, 0, 0 }; RM[1] = (menuitem){ "a:b=c:X", RT_D, 0, 0 }; ui_menu_open("Ratio", RM, 2, 0); }
static void r_enter(void) { rst = 0; r_menu(); }
static void r_key(int k) {
  if (rst == 0) { if (k == JK_OK) r_menu(); return; }
  if (rst == 1) { if (form_key(&RF, k)) { double a = RF.val[0], b = RF.val[1], v = RF.val[2], x; if (rkind == RT_X) { if (b == 0) { ui_error(E_MATH, 0); return; } x = a * v / b; } else { if (a == 0) { ui_error(E_MATH, 0); return; } x = b * v / a; }
      jv j; jv_nice(&j, x); rv_clear(&RRV); rv_add_value(&RRV, "X =", &j); rst = 2; } return; }
  if (k == JK_AC || k == JK_BACK || k == JK_OK || k == JK_EXE) rst = 1;
}
static void r_draw(void) { if (rst == 0) gfx_text(&jy_fontL, 4, 24, "Ratio: [OK]", 2); else if (rst == 1) form_draw(&RF); else rv_draw(&RRV); }
static int r_menucb(int id) {
  if (id == RT_X || id == RT_D) { static const char *const A[] = { "a", "b", "d" }, *const B[] = { "a", "b", "c" }; rkind = id; form_init(&RF, 3, id == RT_X ? A : B); rst = 1; return 0; }
  if (id == 0x57100) { ui_menu_close(); r_menu(); return 1; } return 0;
}
static void r_tools(void) { static menuitem t[1]; t[0] = (menuitem){ "Select Type", 0x57100, 0, 0 }; ui_open_tools(t, 1); }
const appvt app_ratio = { r_enter, r_key, r_draw, r_menucb, r_tools, NULL };

/* ---------------- Math Box ---------------- */
/* Dice Roll / Coin Toss as in the manual: parameter screen (Dice|Coins, Attempts 1-250, Same Result),
   Result Type menu (List | Relative Freq [Sum|Difference]), List and Relative Freq result screens. */
enum { MB_DICE = 0x58000, MB_COIN, MB_NSEL = 0x58010, MB_SAME = 0x58020, MB_RTYPE = 0x58030, MB_RSUB = 0x58040 };
enum { S_MENU, S_PARAM, S_RTYPE, S_RSUB, S_LIST, S_FREQ };
static int mst, mk, nobj = 1, natt = 100, same, psel, rsel, rsub, relmode, top, fsel;
static unsigned char R[250][3]; static int ntr;
static menuitem MBM[2];
static void mb_menu(void) { MBM[0] = (menuitem){ "Dice Roll", MB_DICE, 0, 0 }; MBM[1] = (menuitem){ "Coin Toss", MB_COIN, 0, 0 }; ui_menu_open("Math Box", MBM, 2, 0); mst = S_MENU; }
static void mb_enter(void) { mst = S_MENU; mb_menu(); }
static void mb_exec(void) {
  if (same) M.seed = 0x9e3779b9u * (uint32_t)same + 12345u;
  ntr = natt;
  for (int t = 0; t < ntr; t++) for (int i = 0; i < nobj; i++) R[t][i] = (unsigned char)(mk == MB_DICE ? jy_randint(1, 6) : jy_randint(0, 1));
  mst = S_RTYPE; rsel = 0; top = 0; fsel = 0;
}
static int sum_of(int t) { int s = 0; for (int i = 0; i < nobj; i++) s += R[t][i]; return s; }
static int diff_of(int t) { return abs((int)R[t][0] - (int)R[t][1]); }
/* outcome range for the Relative Freq screen */
static void freq_range(int *lo, int *hi) {
  if (mk == MB_DICE) { if (nobj == 1) { *lo = 1; *hi = 6; } else if (nobj == 2 && relmode == 1) { *lo = 0; *hi = 5; } else { *lo = nobj; *hi = 6 * nobj; } }
  else { if (nobj == 1) { *lo = 0; *hi = 1; } else { *lo = 0; *hi = nobj; } }
}
static int freq_of(int v) { int c = 0; for (int t = 0; t < ntr; t++) { int o = mk == MB_DICE ? (nobj == 2 && relmode == 1 ? diff_of(t) : sum_of(t)) : sum_of(t); if (o == v) c++; } return c; }
static void att_cb(const tok *t, int n) { jv v; if (ui_pick_value(t, n, &v) || v.t != V_REAL) { ui_error(E_SYNTAX, 0); return; } double d = v.x; if (d < 1 || d > 250 || d != floor(d)) { ui_error(E_ARG, 0); return; } natt = (int)d; }
static void mb_open_param_pick(void) {
  static const char *const DL[] = { "1 Dice", "2 Dice", "3 Dice" }, *const CL[] = { "1 Coin", "2 Coins", "3 Coins" }, *const SL[] = { "Off", "#1", "#2", "#3" };
  if (psel == 0) ui_list_pick(mk == MB_DICE ? "Dice" : "Coins", mk == MB_DICE ? DL : CL, 3, nobj - 1, MB_NSEL);
  else if (psel == 2) ui_list_pick("Same Result", SL, 4, same, MB_SAME);
}
static void mb_key(int k) {
  switch (mst) {
    case S_MENU: if (k == JK_OK) mb_menu(); break;
    case S_PARAM:
      if (k == JK_UP) psel = (psel + 3) % 4; else if (k == JK_DOWN) psel = (psel + 1) % 4;
      else if (k == JK_BACK || k == JK_AC) { mb_menu(); }
      else if (k == JK_OK || k == JK_EXE) {
        if (psel == 3) mb_exec();
        else if (psel == 1) { tok t[6]; int n = 0; (void)t; (void)n; ui_input("Attempts (1-250)", NULL, 0, att_cb, 0); }
        else mb_open_param_pick();
      }
      break;
    case S_RTYPE: { int n = 2;
      if (k == JK_UP) rsel = (rsel + n - 1) % n; else if (k == JK_DOWN) rsel = (rsel + 1) % n;
      else if (k == JK_AC) mst = S_PARAM;
      else if (k == JK_OK || k == JK_EXE) {
        if (rsel == 0) { mst = S_LIST; top = 0; }
        else if (mk == MB_DICE && nobj == 2) { mst = S_RSUB; rsub = 0; }
        else { relmode = 0; mst = S_FREQ; fsel = 0; top = 0; }
      } break; }
    case S_RSUB:
      if (k == JK_UP || k == JK_DOWN) rsub ^= 1; else if (k == JK_BACK || k == JK_AC) mst = S_RTYPE;
      else if (k == JK_OK || k == JK_EXE) { relmode = rsub; mst = S_FREQ; fsel = 0; top = 0; }
      break;
    case S_LIST:
      if (k == JK_DOWN && top + 4 < ntr) top++; else if (k == JK_UP && top > 0) top--;
      else if (k == JK_BACK || k == JK_AC) mst = S_RTYPE;
      break;
    case S_FREQ: { int lo, hi; freq_range(&lo, &hi); int n = hi - lo + 1;
      if (k == JK_DOWN && fsel + 1 < n) fsel++; else if (k == JK_UP && fsel > 0) fsel--;
      if (fsel < top) top = fsel; if (fsel >= top + 3) top = fsel - 2;
      if (k == JK_BACK || k == JK_AC) mst = S_RTYPE; break; }
  }
}
static const char *coin_ch(int v) { return v ? "H" : "T"; }
static void mb_draw(void) {
  char b[48]; const jy_font *L = &jy_fontL;
  if (mst == S_MENU) { return; }
  if (mst == S_PARAM) {
    static const char *const SL[] = { "Off", "#1", "#2", "#3" };
    const char *lab[4] = { mk == MB_DICE ? "Dice" : "Coins", "Attempts", "Same Result", "Execute" };
    for (int r = 0; r < 4; r++) { int y = 8 + r * 14; gfx_text(L, 3, y, lab[r], 2);
      if (r == 0) snprintf(b, sizeof b, "%d", nobj); else if (r == 1) snprintf(b, sizeof b, "%d", natt); else if (r == 2) snprintf(b, sizeof b, "%s", SL[same]); else b[0] = 0;
      if (b[0]) gfx_text(L, 186 - gfx_text_w(L, b), y, b, 2);
      if (r == psel) gfx_invert(1, y, 187, 14); }
    return;
  }
  if (mst == S_RTYPE || mst == S_RSUB) {
    const char *it[2] = { "List", "Relative Freq" }; const char *sb[2] = { "Sum", "Difference" };
    gfx_text(&jy_fontS, 3, 9, mst == S_RTYPE ? "Result Type" : "Relative Freq", 2);
    for (int r = 0; r < 2; r++) { int y = 20 + r * 14; gfx_text(L, 3, y, mst == S_RTYPE ? it[r] : sb[r], 2); if (r == (mst == S_RTYPE ? rsel : rsub)) gfx_invert(1, y, 187, 14); }
    return;
  }
  if (mst == S_LIST) {
    /* header: No. | A B (C) | Sum / Diff  or  heads count */
    int cols = nobj + ((mk == MB_DICE && nobj == 2) ? 2 : (nobj >= 2 ? 1 : 0)); const char *hd[6]; int c = 0; static const char *AB[3] = { "A", "B", "C" };
    for (int i = 0; i < nobj; i++) hd[c++] = AB[i];
    if (mk == MB_DICE && nobj >= 2) hd[c++] = "Sum"; if (mk == MB_DICE && nobj == 2) hd[c++] = "Diff"; if (mk == MB_COIN && nobj >= 2) hd[c++] = "H";
    cols = c; int cw = (150) / cols;
    for (int i = 0; i < cols; i++) gfx_text(&jy_fontS, 38 + i * cw + cw - 6 - 5 * ((int)strlen(hd[i]) - 1), 9, hd[i], 2);
    gfx_hline(0, 187, 8 + 8, 2);
    for (int r = 0; r < 4; r++) { int t = top + r; if (t >= ntr) break; int y = 18 + r * 11;
      snprintf(b, sizeof b, "%d", t + 1); gfx_text(&jy_fontM, 30 - 5 * (int)strlen(b), y, b, 2);
      c = 0; for (int i = 0; i < nobj; i++) { if (mk == MB_DICE) snprintf(b, sizeof b, "%d", R[t][i]); else snprintf(b, sizeof b, "%s", coin_ch(R[t][i])); gfx_text(&jy_fontM, 38 + c * cw + cw - 11, y, b, 2); c++; }
      if (mk == MB_DICE && nobj >= 2) { snprintf(b, sizeof b, "%d", sum_of(t)); gfx_text(&jy_fontM, 38 + c * cw + cw - 5 * (int)strlen(b) - 6, y, b, 2); c++; }
      if (mk == MB_DICE && nobj == 2) { snprintf(b, sizeof b, "%d", diff_of(t)); gfx_text(&jy_fontM, 38 + c * cw + cw - 11, y, b, 2); c++; }
      if (mk == MB_COIN && nobj >= 2) { snprintf(b, sizeof b, "%d", sum_of(t)); gfx_text(&jy_fontM, 38 + c * cw + cw - 11, y, b, 2); c++; } }
    gfx_vline(34, 8, 63, 2);
    if (top > 0) gfx_tri(184, 17, 0, 3, 2); if (top + 4 < ntr) gfx_tri(184, 59, 1, 3, 2);
    return;
  }
  /* S_FREQ */
  { int lo, hi; freq_range(&lo, &hi); int n = hi - lo + 1;
    const char *h0 = (mk == MB_COIN && nobj == 1) ? "Side" : (mk == MB_COIN ? "Heads" : (nobj == 2 && relmode == 1 ? "Diff" : "Sum"));
    gfx_text(&jy_fontS, 4, 9, h0, 2); gfx_text(&jy_fontS, 70, 9, "Freq", 2); gfx_text(&jy_fontS, 120, 9, "Rel Fr", 2); gfx_hline(0, 187, 17, 2);
    for (int r = 0; r < 3; r++) { int i = top + r; if (i >= n) break; int v = lo + i, y = 19 + r * 12; int f = freq_of(v);
      if (mk == MB_COIN && nobj == 1) snprintf(b, sizeof b, "%s", v ? "H" : "T"); else snprintf(b, sizeof b, "%d", v);
      gfx_text(L, 4, y, b, 2);
      snprintf(b, sizeof b, "%d", f); gfx_text(L, 90 - 7 * (int)strlen(b), y, b, 2);
      snprintf(b, sizeof b, "%.4g", (double)f / ntr); gfx_text(L, 184 - gfx_text_w(L, b), y, b, 2);
      if (i == fsel) gfx_invert(0, y - 1, 188, 12); }
    snprintf(b, sizeof b, "n=%d", ntr); gfx_text(&jy_fontS, 4, 56, b, 2);
    { snprintf(b, sizeof b, "%.6g", (double)freq_of(lo + fsel) / ntr); gfx_text(&jy_fontS, 184 - gfx_text_w(&jy_fontS, b), 56, b, 2); }
    if (top > 0) gfx_tri(184, 18, 0, 3, 2); if (top + 3 < n) gfx_tri(184, 50, 1, 3, 2); }
}
static int mb_menucb(int id) {
  if (id == MB_DICE || id == MB_COIN) { mk = id; nobj = 1; same = 0; psel = 0; mst = S_PARAM; ui_menu_close(); return 1; }
  if (id == MB_NSEL) { nobj = ui_picked() + 1; return 0; }
  if (id == MB_SAME) { same = ui_picked(); return 0; }
  return 0;
}
static void mb_tools(void) { }
const appvt app_mbox = { mb_enter, mb_key, mb_draw, mb_menucb, mb_tools, NULL };
