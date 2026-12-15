/* Calculate, Complex and Base-N apps (all built on the shared calcscr). */
#include "core.h"
#include "avatar.h"
#include <stdio.h>

enum { A_UNDO = 0x44000, A_DEFF, A_DEFG, A_INSF, A_INSG, A_BASE = 0x45000, A_FACE = 0x46000 };
static calcscr CS;
static int def_which;

static void def_cb(const tok *t, int n) {
  if (def_which == 0) { memcpy(M.fx, t, n * sizeof(tok)); M.fxn = (uint8_t)n; } else { memcpy(M.gx, t, n * sizeof(tok)); M.gxn = (uint8_t)n; }
}
static void calc_enter(void) { cs_init(&CS, 0); g_cs = &CS; }
static void calc_key(int k) { g_cs = &CS; cs_key(&CS, k); }
static void calc_draw(void) { cs_draw(&CS); avatar_calc(&CS); }
static const menuitem CALC_TOOLS[] = { { "Undo", A_UNDO, 0, 0 }, { "Define f(x)", A_DEFF, 0, 0 }, { "Define g(x)", A_DEFG, 0, 0 }, { "f(x)", A_INSF, 0, 0 }, { "g(x)", A_INSG, 0, 0 }, { "Avatar on/off", A_FACE, 0, 0 } };
static void calc_tools(void) { g_cs = &CS; ui_open_tools(CALC_TOOLS, 6); }
static void calc_catalog(void) { g_cs = &CS; ui_open_catalog(&CS, NULL, 0); }
static int calc_menu(int id) {
  g_cs = &CS;
  switch (id) {
    case A_FACE: avatar_toggle(); return 0;
    case A_UNDO: if (CS.hasundo) { editor t = CS.ed; CS.ed = CS.undo; CS.undo = t; CS.shown = 0; } return 0;
    case A_DEFF: def_which = 0; ui_input("Define f(x) =", M.fx, M.fxn, def_cb, 0); return 1;
    case A_DEFG: def_which = 1; ui_input("Define g(x) =", M.gx, M.gxn, def_cb, 0); return 1;
    case A_INSF: cs_insert_toks(&CS, (tok[]){ TK_FUNC0 + FN_F }, 1); return 0;
    case A_INSG: cs_insert_toks(&CS, (tok[]){ TK_FUNC0 + FN_G }, 1); return 0;
  }
  return 0;
}
const appvt app_calc = { calc_enter, calc_key, calc_draw, calc_menu, calc_tools, calc_catalog };

/* ---- Complex ---- */
static calcscr CX;
static void cx_enter(void) { cs_init(&CX, CF_COMPLEX); g_cs = &CX; }
static void cx_key(int k) { g_cs = &CX; if (g_alpha == 0 && k == JK_VARX && 0) return; cs_key(&CX, k); }
static void cx_draw(void) { cs_draw(&CX); avatar_calc(&CX); }
static const menuitem CX_CAT[] = {
  { "Arg(", 0x10000 | (TK_FUNC0 + FN_ARG), 0, 0 }, { "Conjg(", 0x10000 | (TK_FUNC0 + FN_CONJ), 0, 0 }, { "ReP(", 0x10000 | (TK_FUNC0 + FN_REP), 0, 0 }, { "ImP(", 0x10000 | (TK_FUNC0 + FN_IMP), 0, 0 }, { "i", 0x10000 | TK_I, 0, 0 }, { "\xe2\x88\xa0", 0x10000 | TK_ANGLE, 0, 0 } };
static void cx_catalog(void) { g_cs = &CX; ui_open_catalog(&CX, CX_CAT, 6); }
static const menuitem CX_TOOLS[] = { { "Undo", A_UNDO, 0, 0 }, { "Define f(x)", A_DEFF, 0, 0 }, { "Define g(x)", A_DEFG, 0, 0 }, { "f(x)", A_INSF, 0, 0 }, { "g(x)", A_INSG, 0, 0 } };
static void cx_tools(void) { g_cs = &CX; ui_open_tools(CX_TOOLS, 5); }
static int cx_menu(int id) {
  g_cs = &CX;
  switch (id) {
    case A_UNDO: if (CX.hasundo) { editor t = CX.ed; CX.ed = CX.undo; CX.undo = t; CX.shown = 0; } return 0;
    case A_DEFF: def_which = 0; ui_input("Define f(x) =", M.fx, M.fxn, def_cb, 0); return 1;
    case A_DEFG: def_which = 1; ui_input("Define g(x) =", M.gx, M.gxn, def_cb, 0); return 1;
    case A_INSF: cs_insert_toks(&CX, (tok[]){ TK_FUNC0 + FN_F }, 1); return 0;
    case A_INSG: cs_insert_toks(&CX, (tok[]){ TK_FUNC0 + FN_G }, 1); return 0;
  }
  return 0;
}
const appvt app_cplx = { cx_enter, cx_key, cx_draw, cx_menu, cx_tools, cx_catalog };

/* ---- Base-N ---- */
static calcscr BN;
static void bn_enter(void) { cs_init(&BN, CF_BASEN); jy_base_mode = 0; g_cs = &BN; }
static void bn_key(int k) {
  g_cs = &BN;
  /* In Base-N only digits valid for the current base may be typed */
  if (k >= JK_0 && k <= JK_9 && !g_shift && !g_alpha) { int d = k - JK_0; int base = jy_base_mode == 1 ? 16 : jy_base_mode == 2 ? 2 : jy_base_mode == 3 ? 8 : 10; if (d >= base) return; }
  cs_key(&BN, k);
}
static void bn_draw(void) { cs_draw(&BN); }
#define BI(l, t) { l, 0x10000 | (t), 0, 0 }
static const menuitem BN_PFX[] = { BI("Decimal(d)", TK_BD), BI("Hexadecimal(h)", TK_BH), BI("Binary(b)", TK_BB), BI("Octal(o)", TK_BO) };
static const menuitem BN_HEX[] = { BI("A", TK_HEX0), BI("B", TK_HEX0 + 1), BI("C", TK_HEX0 + 2), BI("D", TK_HEX0 + 3), BI("E", TK_HEX0 + 4), BI("F", TK_HEX0 + 5) };
static const menuitem BN_LOG[] = { BI("Neg", TK_FUNC0 + FN_NEGB), BI("Not", TK_FUNC0 + FN_NOT), BI("and", TK_AND), BI("or", TK_OR), BI("xor", TK_XOR), BI("xnor", TK_XNOR) };
static const menuitem BN_CAT[] = { { "Base Prefix", 0, BN_PFX, 4 }, { "Hex Value", 0, BN_HEX, 6 }, { "Logic Operation", 0, BN_LOG, 6 } };
static void bn_catalog(void) { g_cs = &BN; ui_menu_open("CATALOG", BN_CAT, 3, 0); }
static const menuitem BN_TOOLS[] = { { "Dec", A_BASE, 0, 0 }, { "Hex", A_BASE + 1, 0, 0 }, { "Bin", A_BASE + 2, 0, 0 }, { "Oct", A_BASE + 3, 0, 0 }, { "Undo", A_UNDO, 0, 0 } };
static void bn_tools(void) { g_cs = &BN; ui_open_tools(BN_TOOLS, 5); }
static int bn_menu(int id) {
  g_cs = &BN;
  if (id >= A_BASE && id < A_BASE + 4) { jy_base_mode = id - A_BASE; if (BN.shown) { BN.shown = 0; } ed_clear(&BN.ed); return 0; }
  if (id == A_UNDO && BN.hasundo) { editor t = BN.ed; BN.ed = BN.undo; BN.undo = t; BN.shown = 0; }
  return 0;
}
const appvt app_base = { bn_enter, bn_key, bn_draw, bn_menu, bn_tools, bn_catalog };
