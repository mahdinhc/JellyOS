/* Ratio and Math Box apps. */
#include "core.h"
#include <stdio.h>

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
enum { MB_DICE = 0x58000, MB_COIN, MB_N1 = 0x58100, MB_N2, MB_N3, MB_T1 = 0x58200, MB_T10, MB_T100, MB_T1000 };
static int mk, nobj = 1, trials = 1; static long cnt[20]; static int last[3], ran, total;
static menuitem MBM[2], MBT[9];
static void mb_menu(void) { MBM[0] = (menuitem){ "Dice Roll", MB_DICE, 0, 0 }; MBM[1] = (menuitem){ "Coin Toss", MB_COIN, 0, 0 }; ui_menu_open("Math Box", MBM, 2, 0); }
static void mb_enter(void) { mk = 0; mb_menu(); }
static void mb_run(void) {
  if (!mk) return; if (mk == MB_DICE) { for (int t = 0; t < trials; t++) { int s = 0; for (int i = 0; i < nobj; i++) { last[i] = jy_randint(1, 6); s += last[i]; } cnt[s]++; } }
  else { for (int t = 0; t < trials; t++) { int h = 0; for (int i = 0; i < nobj; i++) { last[i] = jy_randint(0, 1); h += last[i]; } cnt[h]++; } }
  total += trials; ran = 1;
}
static void mb_key(int k) { if (!mk) { if (k == JK_OK) mb_menu(); return; } if (k == JK_EXE || k == JK_OK) mb_run(); else if (k == JK_AC) { memset(cnt, 0, sizeof cnt); total = ran = 0; } }
static void die(int x, int y, int v) { gfx_rect(x, y, 16, 16, 2); static const int px[7][9] = { {0}, {4}, {2, 6}, {2, 4, 6}, {0, 2, 6, 8}, {0, 2, 4, 6, 8}, {0, 2, 3, 5, 6, 8} };
  static const int n[7] = { 0, 1, 2, 3, 4, 5, 6 }; for (int i = 0; i < n[v]; i++) { int p = px[v][i], c = p % 3, r = p / 3; gfx_fill(x + 3 + c * 4, y + 3 + r * 4, 3, 3, 2); } }
static void mb_draw(void) {
  if (!mk) { gfx_text(&jy_fontL, 4, 24, "Math Box: [OK]", 2); return; }
  char b[40]; int lo = mk == MB_DICE ? nobj : 0, hi = mk == MB_DICE ? 6 * nobj : nobj; long mx = 1; for (int s = lo; s <= hi; s++) if (cnt[s] > mx) mx = cnt[s];
  if (ran && total <= 3 && trials == 1) { for (int i = 0; i < nobj; i++) { if (mk == MB_DICE) die(6 + i * 22, 10, last[i]); else { gfx_rect(6 + i * 22, 10, 16, 16, 2); gfx_text(&jy_fontL, 10 + i * 22, 11, last[i] ? "H" : "T", 2); } } }
  else if (ran) { snprintf(b, sizeof b, "%d trials", total); gfx_text(&jy_fontS, 4, 9, b, 2); }
  if (!ran) gfx_text(&jy_fontM, 6, 12, "Press EXE to roll", 2);
  int bw = 170 / (hi - lo + 1); if (bw > 12) bw = 12; int x0 = 100;
  for (int s = lo; s <= hi; s++) { int h = (int)(26 * cnt[s] / mx); int x = x0 + (s - lo) * (bw + 1) - (bw > 8 ? 0 : 0); if (x0 + (hi - lo + 1) * (bw + 1) > 190) x -= 0; gfx_fill(x, 42 - h, bw, h, 2); snprintf(b, sizeof b, "%d", mk == MB_COIN ? s : s); if (bw >= 5) gfx_text(&jy_fontS, x, 44, b, 2); snprintf(b, sizeof b, "%ld", cnt[s]); if (bw >= 9) gfx_text(&jy_fontS, x, 53, b, 2); }
  snprintf(b, sizeof b, "%s x%d", mk == MB_DICE ? "Dice" : "Coin", nobj); gfx_text(&jy_fontS, 4, 54, b, 2);
  if (mk == MB_COIN) gfx_text(&jy_fontS, 60, 54, "#H", 2);
}
static int mb_menucb(int id) {
  if (id == MB_DICE || id == MB_COIN) { mk = id; memset(cnt, 0, sizeof cnt); total = ran = 0; nobj = 1; trials = 1; return 0; }
  if (id >= MB_N1 && id <= MB_N3) { nobj = id - MB_N1 + 1; memset(cnt, 0, sizeof cnt); total = ran = 0; return 0; }
  if (id >= MB_T1 && id <= MB_T1000) { static const int T[] = { 1, 10, 100, 1000 }; trials = T[id - MB_T1]; return 0; }
  if (id == 0x58300) { ui_menu_close(); mb_menu(); return 1; }
  return 0;
}
static void mb_tools(void) { int n = 0; MBT[n++] = (menuitem){ "Select Type", 0x58300, 0, 0 }; MBT[n++] = (menuitem){ "1 Object", MB_N1, 0, 0 }; MBT[n++] = (menuitem){ "2 Objects", MB_N2, 0, 0 }; if (mk == MB_DICE) MBT[n++] = (menuitem){ "3 Dice", MB_N3, 0, 0 };
  MBT[n++] = (menuitem){ "1 Trial", MB_T1, 0, 0 }; MBT[n++] = (menuitem){ "10 Trials", MB_T10, 0, 0 }; MBT[n++] = (menuitem){ "100 Trials", MB_T100, 0, 0 }; MBT[n++] = (menuitem){ "1000 Trials", MB_T1000, 0, 0 }; ui_open_tools(MBT, n); }
const appvt app_mbox = { mb_enter, mb_key, mb_draw, mb_menucb, mb_tools, NULL };
