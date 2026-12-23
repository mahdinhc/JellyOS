/* JellyOS UI shell: status bar, HOME screen, menus, SETTINGS, CATALOG, FORMAT, variables, errors. */
#include "core.h"
#include "avatar.h"
#include <stdio.h>
#include <stdlib.h>

bool g_shift, g_alpha, g_powered = true, g_dirty = true;
int g_app = APP_CALC, g_screen = SC_HOME, g_blink = 1, g_overlay = 0;
uint32_t g_idle_ms = 0;
const char *g_xtitle; int g_fullscreen; int g_exam;
int (*jy_host_battery)(void); void (*jy_host_flush)(void); int (*jy_host_usb)(int op); void (*jy_host_backlight)(int percent); void (*g_xtick)(uint32_t ms);
static uint32_t blink_ms = 0;
const char *const APP_NAME[APP_COUNT] = { "Calculate", "Statistics", "Distribution", "Spreadsheet", "Table", "Equation", "Inequality",
  "Complex", "Base-N", "Matrix", "Vector", "Ratio", "Math Box", "Graph", "Graph 3D", "Calculus", "Number", "Hyp. Test",
  "Logic", "Molecules", "Astronomy", "Patterns", "Theories", "Protein", "Program", "System", "Lin Algebra" };
const appvt *APPS[APP_COUNT] = { &app_calc, &app_stat, &app_dist, &app_sheet, &app_table, &app_eq, &app_ineq, &app_cplx, &app_base, &app_mat, &app_vec, &app_ratio, &app_mbox,
  &app_graph, &app_g3d, &app_cal, &app_num, &app_tst, &app_logic, &app_mol, &app_ast, &app_patt, &app_theo, &app_prot, &app_prog, &app_sys, &app_lin };
enum { OV_NONE, OV_MENU, OV_ERROR, OV_CONTRAST, OV_GETSTARTED, OV_QR, OV_INPUT, OV_MSG, OV_CONFIRM };
static int home_sel = 0;

/* ------------------------------------------------ menus */
#define MAXD 6
typedef struct { const char *title; const menuitem *items; int n; int sel, top; int radio; const char *const *labels; int rsel; int cb; } mstate;
static mstate MS[MAXD]; static int md = 0;
static int g_picked;
int ui_picked(void) { return g_picked; }
bool ui_menu_active(void) { return md > 0; }
static void push_menu(const char *title, const menuitem *it, int n) { if (md >= MAXD) return; mstate *m = &MS[md++]; memset(m, 0, sizeof *m); m->title = title; m->items = it; m->n = n; g_overlay = OV_MENU; }
void ui_menu_open(const char *title, const menuitem *it, int n, int cb) { md = 0; (void)cb; push_menu(title, it, n); }
void ui_menu_close(void) { md = 0; if (g_overlay == OV_MENU) g_overlay = OV_NONE; }
void ui_list_pick(const char *title, const char *const *labels, int n, int sel, int cb) {
  if (md >= MAXD) return; mstate *m = &MS[md++]; memset(m, 0, sizeof *m); m->title = title; m->radio = 1; m->labels = labels; m->n = n; m->rsel = sel; m->sel = sel; m->cb = cb; m->top = sel > 3 ? sel - 3 : 0; g_overlay = OV_MENU;
}
void ui_open_tools(const menuitem *it, int n) { ui_menu_open("TOOLS", it, n, 0); }

/* ------------------------------------------------ settings tables */
enum { ID_INS = 0x10000, ID_SET = 0x30000, R_IO = 0x40000, R_ANGLE, R_NUMFMT, R_ENG, R_FRAC, R_CPLX, R_DEC, R_SEP, R_AUTOOFF, R_FONT, R_DISP, R_QR, R_AVATAR, R_FIXDIG, R_SCIDIG, R_NORM,
  ID_CONTRAST = 0x41000, ID_RESET_SET, ID_RESET_VAR, ID_RESET_ALL, ID_YES_SET, ID_YES_VAR, ID_YES_ALL, ID_NO, ID_GETSTARTED,
  ID_FMT = 0x42000, ID_VAR_STORE = 0x43000, ID_VAR_RECALL = 0x43100, ID_VAR_EDIT = 0x43200, ID_UNDO = 0x44000, ID_DEFF, ID_DEFG, ID_INSF, ID_INSG };
static const char *const L_IO[] = { "MathI/MathO", "MathI/DecimalO", "LineI/LineO", "LineI/DecimalO" };
static const char *const L_ANG[] = { "Degree", "Radian", "Gradian" };
static const char *const L_FMT[] = { "Fix", "Sci", "Norm" };
static const char *const L_OO[] = { "On", "Off" };
static const char *const L_FRC[] = { "Mixed Fraction", "Improp Fraction" };
static const char *const L_CPX[] = { "a+bi", "r\xe2\x88\xa0\xce\xb8" };
static const char *const L_DEC[] = { "Dot", "Comma" };
static const char *const L_AUTO[] = { "10 Min.", "60 Min." };
static const char *const L_FONT[] = { "Normal Font", "Small Font" };
static const char *const L_DISP[] = { "Full", "Compact" };
static const char *const L_QR[] = { "Version 3", "Version 11" };
static const char *const L_DIG[] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" };
static const char *const L_NORM[] = { "Norm 1", "Norm 2" };
static const char *const L_AVT[] = { "Off", "On" };
static const menuitem CALC_SET[] = { { "Input/Output", R_IO, 0, 0 }, { "Angle Unit", R_ANGLE, 0, 0 }, { "Number Format", R_NUMFMT, 0, 0 }, { "Engineer Symbol", R_ENG, 0, 0 },
  { "Fraction Result", R_FRAC, 0, 0 }, { "Complex Result", R_CPLX, 0, 0 }, { "Decimal Mark", R_DEC, 0, 0 }, { "Digit Separator", R_SEP, 0, 0 }, { "Display Mode", R_DISP, 0, 0 } };
static const menuitem SYS_SET[] = { { "Contrast", ID_CONTRAST, 0, 0 }, { "Auto Power Off", R_AUTOOFF, 0, 0 }, { "MultiLine Font", R_FONT, 0, 0 }, { "QR Code", R_QR, 0, 0 }, { "Avatar", R_AVATAR, 0, 0 } };
static const menuitem YESNO_S[] = { { "Yes", ID_YES_SET, 0, 0 }, { "No", ID_NO, 0, 0 } };
static const menuitem YESNO_V[] = { { "Yes", ID_YES_VAR, 0, 0 }, { "No", ID_NO, 0, 0 } };
static const menuitem YESNO_A[] = { { "Yes", ID_YES_ALL, 0, 0 }, { "No", ID_NO, 0, 0 } };
static const menuitem RESET_M[] = { { "Settings & Data", 0, YESNO_S, 2 }, { "Variable Memory", 0, YESNO_V, 2 }, { "Initialize All", 0, YESNO_A, 2 } };
static const menuitem SETTINGS_M[] = { { "Calc Settings", 0, CALC_SET, 9 }, { "System Settings", 0, SYS_SET, 5 }, { "Reset", 0, RESET_M, 3 }, { "Get Started", ID_GETSTARTED, 0, 0 } };
void ui_open_settings(void) { ui_menu_open("SETTINGS", SETTINGS_M, 4, 0); }

static void open_radio(int id) {
  jy_settings *s = &M.st;
  switch (id) {
    case R_IO: ui_list_pick("Input/Output", L_IO, 4, s->io, R_IO); break;
    case R_ANGLE: ui_list_pick("Angle Unit", L_ANG, 3, s->angle, R_ANGLE); break;
    case R_NUMFMT: ui_list_pick("Number Format", L_FMT, 3, s->fmt == FMT_FIX ? 0 : s->fmt == FMT_SCI ? 1 : 2, R_NUMFMT); break;
    case R_ENG: ui_list_pick("Engineer Symbol", L_OO, 2, s->eng_sym ? 0 : 1, R_ENG); break;
    case R_FRAC: ui_list_pick("Fraction Result", L_FRC, 2, s->frac_mixed ? 0 : 1, R_FRAC); break;
    case R_CPLX: ui_list_pick("Complex Result", L_CPX, 2, s->cplx_polar, R_CPLX); break;
    case R_DEC: ui_list_pick("Decimal Mark", L_DEC, 2, s->dec_comma, R_DEC); break;
    case R_SEP: ui_list_pick("Digit Separator", L_OO, 2, s->dig_sep ? 0 : 1, R_SEP); break;
    case R_AUTOOFF: ui_list_pick("Auto Power Off", L_AUTO, 2, s->auto_off, R_AUTOOFF); break;
    case R_FONT: ui_list_pick("MultiLine Font", L_FONT, 2, s->ml_small, R_FONT); break;
    case R_DISP: ui_list_pick("Display Mode", L_DISP, 2, s->compact, R_DISP); break;
    case R_QR: ui_list_pick("QR Code", L_QR, 2, s->qr_ver == 3 ? 0 : 1, R_QR); break;
    case R_AVATAR: ui_list_pick("Avatar", L_AVT, 2, s->avatar ? 1 : 0, R_AVATAR); break;
  }
}
static void radio_apply(int cb, int i) {
  jy_settings *s = &M.st;
  switch (cb) {
    case R_IO: { int was_math = s->io < IO_LL; s->io = (uint8_t)i; if (was_math != (i < IO_LL)) { M.fxn = M.gxn = 0; } if (g_cs) cs_init(g_cs, g_cs->flags); APPS[g_app]->enter(); break; }
    case R_ANGLE: s->angle = (uint8_t)i; break;
    case R_NUMFMT: if (i == 0) ui_list_pick("Fix 0~9", L_DIG, 10, s->fmt == FMT_FIX ? s->fmt_n : 0, R_FIXDIG); else if (i == 1) ui_list_pick("Sci 1~10", L_DIG + 1, 10, s->fmt == FMT_SCI ? s->fmt_n - 1 : 0, R_SCIDIG); else ui_list_pick("Norm 1~2", L_NORM, 2, s->fmt == FMT_NORM ? s->fmt_n - 1 : 0, R_NORM); break;
    case R_FIXDIG: s->fmt = FMT_FIX; s->fmt_n = (uint8_t)i; break;
    case R_SCIDIG: s->fmt = FMT_SCI; s->fmt_n = (uint8_t)(i + 1); break;
    case R_NORM: s->fmt = FMT_NORM; s->fmt_n = (uint8_t)(i + 1); break;
    case R_ENG: s->eng_sym = i == 0; break; case R_FRAC: s->frac_mixed = i == 0; break; case R_CPLX: s->cplx_polar = (uint8_t)i; break;
    case R_DEC: s->dec_comma = (uint8_t)i; break; case R_SEP: s->dig_sep = i == 0; break; case R_AUTOOFF: s->auto_off = (uint8_t)i; break;
    case R_FONT: s->ml_small = (uint8_t)i; break; case R_DISP: s->compact = (uint8_t)i; break; case R_QR: s->qr_ver = i == 0 ? 3 : 11; break;
    case R_AVATAR: s->avatar = (uint8_t)(i == 1); break;
    default: if (cb >= 0x53000 && APPS[g_app]->menu) APPS[g_app]->menu(cb); break;
  }
}

/* ------------------------------------------------ CATALOG */
#define TKI(l, t) { l, ID_INS | (t), 0, 0 }
#define SUBM(l, arr) { l, 0, arr, (int)(sizeof(arr) / sizeof((arr)[0])) }
static const menuitem CAT_FA[] = { TKI("Derivative(d/dx)", TK_DDXO), TKI("Integration(\xe2\x88\xab)", TK_INTO), TKI("Summation(\xce\xa3)", TK_SUMO), TKI("Logarithm(log\xe2\x82\x90b)", TK_LOGABO), TKI("Logarithm(log)", TK_FUNC0 + FN_LOG), TKI("Natural Logarithm", TK_FUNC0 + FN_LN) };
static const menuitem CAT_PR[] = { TKI("%", TK_PCT), TKI("Factorial(!)", TK_FACT), TKI("Permutation(P)", TK_NPR), TKI("Combination(C)", TK_NCR), TKI("Random Number", TK_RAN), TKI("Random Integer", TK_FUNC0 + FN_RANINT) };
static const menuitem CAT_NC[] = { TKI("Absolute Value", TK_ABSO), TKI("Round Off", TK_FUNC0 + FN_RND) };
static const menuitem CAT_AN[] = { TKI("Degrees", TK_DEGU), TKI("Radians", TK_RADU), TKI("Gradians", TK_GRAU), TKI("Rect to Polar", TK_FUNC0 + FN_POL), TKI("Polar to Rect", TK_FUNC0 + FN_REC), TKI("Degs Mins Secs", TK_DMSD) };
static const menuitem CAT_HT[] = { TKI("sinh", TK_FUNC0 + FN_SINH), TKI("cosh", TK_FUNC0 + FN_COSH), TKI("tanh", TK_FUNC0 + FN_TANH), TKI("sinh\xe2\x81\xbb\xc2\xb9", TK_FUNC0 + FN_ASINH), TKI("cosh\xe2\x81\xbb\xc2\xb9", TK_FUNC0 + FN_ACOSH), TKI("tanh\xe2\x81\xbb\xc2\xb9", TK_FUNC0 + FN_ATANH),
  TKI("sin", TK_FUNC0 + FN_SIN), TKI("cos", TK_FUNC0 + FN_COS), TKI("tan", TK_FUNC0 + FN_TAN), TKI("sin\xe2\x81\xbb\xc2\xb9", TK_FUNC0 + FN_ASIN), TKI("cos\xe2\x81\xbb\xc2\xb9", TK_FUNC0 + FN_ACOS), TKI("tan\xe2\x81\xbb\xc2\xb9", TK_FUNC0 + FN_ATAN) };
static const menuitem CAT_ES[] = { TKI("Milli(m)", TK_ENG0), TKI("Micro(\xce\xbc)", TK_ENG0 + 1), TKI("Nano(n)", TK_ENG0 + 2), TKI("Pico(p)", TK_ENG0 + 3), TKI("Femto(f)", TK_ENG0 + 4), TKI("Kilo(k)", TK_ENG0 + 5),
  TKI("Mega(M)", TK_ENG0 + 6), TKI("Giga(G)", TK_ENG0 + 7), TKI("Tera(T)", TK_ENG0 + 8), TKI("Peta(P)", TK_ENG0 + 9), TKI("Exa(E)", TK_ENG0 + 10) };
static menuitem SC_POOL[6][18]; static menuitem SC_CATS[6]; static menuitem UN_POOL[9][12]; static menuitem UN_CATS[9];
static const char *const SC_NAMES[6] = { "Universal", "Electromagnetic", "Atomic&Nuclear", "Physico-Chem", "Adopted Values", "Other" };
static const int SC_RANGE[7] = { 0, 9, 16, 33, 42, 46, 47 };
static const char *const UN_NAMES[9] = { "Length", "Area", "Volume", "Mass", "Velocity", "Pressure", "Energy", "Power", "Temperature" };
static const menuitem CAT_OT[] = { TKI("Ans", TK_ANS), TKI("\xcf\x80", TK_PI), TKI("e", TK_E), TKI("\xe2\x88\x9a(", TK_FUNC0 + FN_SQRT), TKI("\xcb\xa3\xe2\x88\x9a(", TK_FUNC0 + FN_CBRT), TKI("^(", TK_CARET), TKI("(-)", TK_NEG), TKI(",", TK_COMMA), TKI("(", TK_LPAR), TKI(")", TK_RPAR), TKI("x\xe2\x81\xbb\xc2\xb9", TK_INVX), TKI("x\xc2\xb2", TK_SQ) };
static menuitem CATALOG_ROOT[16]; static int cat_n;
static void build_tables(void) {
  static int done; if (done) return; done = 1;
  for (int c = 0; c < 6; c++) { int n = 0; for (int i = SC_RANGE[c]; i < SC_RANGE[c + 1]; i++, n++) SC_POOL[c][n] = (menuitem){ SCONST[i].name, ID_INS | (TK_CONST0 + i), 0, 0 }; SC_CATS[c] = (menuitem){ SC_NAMES[c], 0, SC_POOL[c], n }; }
  for (int c = 0; c < 9; c++) { int n = 0; for (int i = 0; i < UNIT_COUNT; i++) if (UNITS[i].cat == c) UN_POOL[c][n++] = (menuitem){ UNITS[i].name, ID_INS | (TK_UNIT0 + i), 0, 0 }; UN_CATS[c] = (menuitem){ UN_NAMES[c], 0, UN_POOL[c], n }; }
}
void ui_open_catalog(calcscr *cs, const menuitem *extra, int nextra) {
  build_tables(); g_cs = cs; int n = 0;
  for (int i = 0; i < nextra && n < 6; i++) CATALOG_ROOT[n++] = extra[i];
  CATALOG_ROOT[n++] = (menuitem)SUBM("Func Analysis", CAT_FA); CATALOG_ROOT[n++] = (menuitem)SUBM("Probability", CAT_PR); CATALOG_ROOT[n++] = (menuitem)SUBM("Numeric Calc", CAT_NC);
  CATALOG_ROOT[n++] = (menuitem)SUBM("Angle/Coord/Sexa", CAT_AN); CATALOG_ROOT[n++] = (menuitem)SUBM("Hyperbolic/Trig", CAT_HT); CATALOG_ROOT[n++] = (menuitem)SUBM("Engineer Symbol", CAT_ES);
  CATALOG_ROOT[n++] = (menuitem){ "Sci Constants", 0, SC_CATS, 6 }; CATALOG_ROOT[n++] = (menuitem){ "Unit Conversions", 0, UN_CATS, 9 }; CATALOG_ROOT[n++] = (menuitem)SUBM("Other", CAT_OT);
  cat_n = n; ui_menu_open("CATALOG", CATALOG_ROOT, n, 0);
}
/* ------------------------------------------------ FORMAT */
static menuitem FMT_ITEMS[9]; static int fmt_n; static calcscr *fmt_cs;
void ui_open_format(calcscr *cs) {
  if (!cs->shown || cs->res.t == V_MAT || cs->res.t == V_VEC || (cs->flags & CF_BASEN)) return;
  static const struct { const char *l; int m; } F[] = { { "Standard", RM_STD }, { "Decimal", RM_DEC }, { "Prime Factor", RM_PRIME }, { "Rectangular Coord", RM_RECT }, { "Polar Coord", RM_POLAR },
    { "Improper Fraction", RM_IMPROP }, { "Mixed Fraction", RM_MIXED }, { "ENG Notation", RM_ENG }, { "Sexagesimal", RM_SEXA } };
  fmt_n = 0; fmt_cs = cs;
  for (int i = 0; i < 9; i++) {
    int m = F[i].m; bool ok = val_can_convert(&cs->res, m);
    if (m == RM_STD) ok = cs->res.t == V_REAL && cs->res.ex != EX_NONE && (cs->res.ex == EX_PI || cs->res.q.n != 0 || cs->res.r.d != 1) && cs->resmode != RM_STD;
    if (m == RM_DEC) ok = cs->res.t == V_REAL && cs->res.ex != EX_NONE && !(cs->res.ex == EX_ALG && cs->res.q.n == 0 && cs->res.r.d == 1);
    if (m == RM_RECT || m == RM_POLAR) ok = cs->res.t == V_CPLX;
    if ((m == RM_IMPROP || m == RM_MIXED) && cs->res.t == V_REAL) { ok = val_can_convert(&cs->res, m); }
    if (m == RM_PRIME) ok = cs->res.t == V_REAL && val_can_convert(&cs->res, m);
    if (m == RM_ENG || m == RM_SEXA) ok = cs->res.t == V_REAL;
    if (ok) FMT_ITEMS[fmt_n++] = (menuitem){ F[i].l, ID_FMT + m, 0, 0 };
  }
  if (fmt_n) ui_menu_open("FORMAT", FMT_ITEMS, fmt_n, 0);
}
/* ------------------------------------------------ variable list */
static menuitem VAR_ITEMS[9]; static char VAR_LBL[9][28]; static int var_sel;
static menuitem VAR_ACT[3];
void ui_value_to_str(const jv *v, char *out, int cap) {
  tok t[40]; jy_settings sv = M.st; M.st.fmt = FMT_NORM; M.st.fmt_n = 1; M.st.dig_sep = 0; M.st.eng_sym = 0;
  int n = fmt_value(v, t, 40, RM_DEC); M.st = sv; int k = 0;
  for (int i = 0; i < n && k < cap - 8; i++) { tok c = t[i]; if (c == TK_SUB) out[k++] = '-'; else if (c < 128) out[k++] = (char)c; else if (c == TK_MUL) { out[k++] = 'x'; } else if (c == TK_POWO) { out[k++] = '^'; } }
  out[k] = 0;
}
void ui_open_vars(void) {
  static const char *nm = "ABCDEFxyz";
  for (int i = 0; i < 9; i++) {
    jv v; if (M.varex[i]) jv_rat(&v, M.varq[i].n, M.varq[i].d); else jv_real(&v, M.var[i]); char b[24]; ui_value_to_str(&v, b, 24);
    snprintf(VAR_LBL[i], sizeof VAR_LBL[i], "%c=%s", nm[i], b); VAR_ITEMS[i] = (menuitem){ VAR_LBL[i], 0, VAR_ACT, 3 };
  }
  VAR_ACT[0] = (menuitem){ "Store", ID_VAR_STORE, 0, 0 }; VAR_ACT[1] = (menuitem){ "Recall", ID_VAR_RECALL, 0, 0 }; VAR_ACT[2] = (menuitem){ "Edit", ID_VAR_EDIT, 0, 0 };
  ui_menu_open("Variables", VAR_ITEMS, 9, 0);
}
static void store_var(int i, const jv *v) { if (v->t != V_REAL) return; M.var[i] = v->x; if (v->ex == EX_ALG && v->q.n == 0) { M.varq[i] = v->r; M.varex[i] = 1; } else M.varex[i] = 0; }
static int edit_var;
static void edit_var_cb(const tok *t, int n) { jv v; int ep; if (jy_eval_toks(t, n, &v, &ep, 0)) { ui_error(E_SYNTAX, ep); return; } store_var(edit_var, &v); }

/* ------------------------------------------------ generic input prompt (own calcscr) */
static calcscr in_cs; static input_cb in_cb; static const char *in_title; static calcscr *in_saved;
void ui_input(const char *title, const tok *init, int n, input_cb cb, int flags) {
  cs_init(&in_cs, flags); if (init) ed_set_toks(&in_cs.ed, init, n); in_cb = cb; in_title = title; in_saved = g_cs; g_cs = &in_cs; g_overlay = OV_INPUT; md = 0;
}
int ui_pick_value(const tok *t, int n, jv *out) { int ep; return jy_eval_toks(t, n, out, &ep, 0); }

/* ------------------------------------------------ errors, messages, confirm */
static int err_code, err_pos; static const char *msg1, *msg2; static int confirm_id;
void ui_error(int err, int pos) { err_code = err; err_pos = pos; g_overlay = OV_ERROR; md = 0; }
void ui_message(const char *l1, const char *l2) { msg1 = l1; msg2 = l2; g_overlay = OV_MSG; }
void ui_confirm(const char *m, int id) { msg1 = m; confirm_id = id; g_overlay = OV_CONFIRM; }

/* ------------------------------------------------ status bar */
/* 3x5 glyphs for the boxed status indicators (rows, MSB = left of 3 columns) */
static const uint8_t MG[][5] = {
  /* D */ {6,5,5,5,6}, /* R */ {6,5,6,5,5}, /* G */ {3,4,5,5,3}, /* S */ {3,4,2,1,6}, /* A */ {2,5,7,5,5},
};
/* boxed indicator: filled 5x7 box with knocked-out letter (inv) or 1px outlined box with letter */
static int st_box(int x, int g, int inv) {
  gfx_fill(x, 0, 5, 7, inv ? 2 : 0);
  if (!inv) gfx_rect(x, 0, 5, 7, 2);
  for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (MG[g][j] & (4 >> i)) gfx_px(x + 1 + i, 1 + j, inv ? 0 : 2);
  return x + 7;
}
/* "Math" indicator: radical sign + dotted box, 11x7 */
static int st_math(int x) {
  static const char *R[7] = { "....#######", "....#......", "....#.#.#.#", "#...#......", ".#..#.#.#.#", "..#.#......", "...##.#.#.#" };
  for (int j = 0; j < 7; j++) for (int i = 0; i < 11; i++) if (R[j][i] == '#') gfx_px(x + i, j, 2);
  return x + 13;
}
/* battery (low) and solar glyphs, 11x7 */
static int st_batt(int x) {
  gfx_rect(x, 1, 9, 5, 2); gfx_fill(x + 9, 2, 2, 3, 2); gfx_fill(x + 2, 3, 2, 1, 2); return x + 13;
}
void ui_status(void) {
  if (g_fullscreen && g_screen == SC_APP) return;
  const jy_font *f = &jy_fontS; int x = 1;
  gfx_fill(0, 0, JY_LCD_W, 8, 0);
  if (g_shift) x = st_box(x, 3, 1);
  if (g_alpha) x = st_box(x, 4, 1);
  if (g_screen == SC_APP) {
    if (M.st.io < IO_LL) x = st_math(x);
    x = st_box(x, M.st.angle == ANG_DEG ? 0 : M.st.angle == ANG_RAD ? 1 : 2, 0);
    if (M.st.fmt == FMT_FIX) { gfx_text(f, x, 0, "FIX", 2); x += 18; } else if (M.st.fmt == FMT_SCI) { gfx_text(f, x, 0, "SCI", 2); x += 18; }
    if (M.st.eng_sym) { gfx_text(f, x, 0, "E", 2); x += 8; }
    if (g_app == APP_CPLX || g_app == APP_CALC) { if (M.st.cplx_polar) gfx_text(f, x, 0, "\xe2\x88\xa0", 2); else gfx_text(f, x, 0, "i", 2); x += 8; }
    if (g_app == APP_BASE) { extern int jy_base_mode; static const char *BN[4] = { "Dec", "Hex", "Bin", "Oct" }; gfx_text(f, x, 0, BN[jy_base_mode & 3], 2); x += 18; }
    if (g_cs && g_cs->nh && g_overlay == 0 && (g_app == APP_CALC || g_app == APP_CPLX || g_app == APP_BASE || g_app == APP_MAT || g_app == APP_VEC)) {
      if (g_cs->shown && g_cs->hview + 1 < g_cs->nh) gfx_tri(JY_LCD_W - 12, 2, 0, 3, 2);
      if (g_cs->shown && g_cs->hview > 0) gfx_tri(JY_LCD_W - 6, 2, 1, 3, 2);
      else if (!g_cs->shown) gfx_tri(JY_LCD_W - 12, 2, 0, 3, 2);
    }
  }
  (void)st_batt;
  if (g_screen == SC_HOME && g_overlay == OV_NONE) {
    const char *grp = home_sel < APP_GRAPH ? "Core maths" : home_sel < APP_MOL ? "Advanced maths" : home_sel < APP_PROG ? "Science & art" : "Tools";
    gfx_text_r(f, JY_LCD_W - 1, 0, grp, 2);
  }
  if (g_exam) { gfx_text(f, 100, 0, "EXAM", 2); }
  if (g_xtitle && g_screen == SC_APP) { int w = gfx_text_w(f, g_xtitle); gfx_fill(JY_LCD_W - w - 3, 0, w + 3, 8, 0); gfx_text(f, JY_LCD_W - w - 1, 0, g_xtitle, 2); }
  gfx_hline(0, JY_LCD_W - 1, 7, 0);
}
/* ------------------------------------------------ HOME */
static void art(int x, int y, const char *const *r, int n, int c) {
  for (int j = 0; j < n; j++) for (int i = 0; r[j][i]; i++) if (r[j][i] == '#') gfx_px(x + i, y + j, c); else if (r[j][i] == 'o') gfx_px(x + i, y + j, 1);
}
static void ring(int cx, int cy, int r, int c) {
  for (int a = 0; a < 64; a++) { double t = a * 3.14159265 / 32; gfx_px(cx + (int)lround(r * cos(t)), cy + (int)lround(r * sin(t)), c); }
}
static void ring_(int cx, int cy, int r) { for (int a = 0; a < 64; a++) { double t = a * 3.14159265 / 32; gfx_px(cx + (int)lround(r * cos(t)), cy + (int)lround(r * sin(t)), 2); } }
static void icon(int k, int x, int y) { /* 24x16 pictograms, original artwork */
  static const char *PL[] = { "..#..", "..#..", "#####", "..#..", "..#.." };
  static const char *TM[] = { "#...#", ".#.#.", "..#..", ".#.#.", "#...#" };
  static const char *DV[] = { "..#..", ".....", "#####", ".....", "..#.." };
  static const char *EQ[] = { ".....", "#####", ".....", "#####", "....." };
  static const char *TX[] = { "#.#", ".#.", ".#.", "#.#" };
  static const char *TF[] = { ".##", "#..", "###", "#.." };
  static const char *RAD[] = { "....#########", "....#", "#...#", ".#..#", "..#.#", "...##" };
  (void)RAD;
  const jy_font *S = &jy_fontS;
  switch (k) {
    case APP_CALC: art(x + 3, y + 1, PL, 5, 2); art(x + 16, y + 1, TM, 5, 2); art(x + 3, y + 10, DV, 5, 2); art(x + 16, y + 10, EQ, 5, 2); break;
    case APP_STAT: { static const int H[5] = { 5, 9, 14, 8, 4 };
      for (int i = 0; i < 5; i++) { gfx_fill(x + 2 + i * 4, y + 14 - H[i] + 1, 3, H[i], 2); gfx_fill(x + 3 + i * 4, y + 15 - H[i] + 1, 1, H[i] - 1, 1); }
      gfx_hline(x, x + 23, y + 15, 2); break; }
    case APP_DIST: { int prev = -1;
      for (int i = 0; i < 23; i++) { double u = (i - 11) / 4.2; int h = (int)lround(13 * exp(-u * u / 2)); int yy = y + 14 - h;
        gfx_px(x + 1 + i, yy, 2); if (prev >= 0) gfx_vline(x + 1 + i, prev, yy, 2); prev = yy; }
      gfx_hline(x, x + 23, y + 15, 2); gfx_vline(x + 12, y + 3, y + 14, 1); break; }
    case APP_SHEET: gfx_fill(x + 1, y, 22, 4, 1); gfx_fill(x + 1, y, 5, 16, 1); gfx_rect(x + 1, y, 22, 16, 2);
      gfx_hline(x + 1, x + 22, y + 4, 2); gfx_hline(x + 1, x + 22, y + 8, 2); gfx_hline(x + 1, x + 22, y + 12, 2);
      gfx_vline(x + 6, y, y + 15, 2); gfx_vline(x + 12, y, y + 15, 2); gfx_vline(x + 17, y, y + 15, 2); break;
    case APP_TABLE: gfx_fill(x + 1, y, 22, 5, 1); gfx_rect(x + 1, y, 22, 16, 2); gfx_vline(x + 12, y, y + 15, 2);
      gfx_hline(x + 1, x + 22, y + 5, 2); gfx_hline(x + 1, x + 22, y + 10, 2); art(x + 5, y + 1, TX, 4, 2); art(x + 16, y + 1, TF, 4, 2);
      gfx_hline(x + 4, x + 8, y + 7, 1); gfx_hline(x + 15, x + 19, y + 7, 1); gfx_hline(x + 4, x + 8, y + 12, 1); gfx_hline(x + 15, x + 19, y + 12, 1); break;
    case APP_EQ: gfx_text(S, x + 2, y + 1, "XY=0", 2); gfx_hline(x + 1, x + 22, y + 10, 2); gfx_hline(x + 1, x + 22, y + 12, 2); break;
    case APP_INEQ: gfx_text(S, x + 2, y + 1, "XY>0", 2); gfx_hline(x + 1, x + 22, y + 10, 2); gfx_hline(x + 1, x + 22, y + 12, 2); break;
    case APP_CPLX: gfx_fill(x + 1, y + 2, 10, 12, 2); gfx_char(S, x + 3, y + 4, 'i', 0); gfx_rect(x + 13, y + 2, 10, 12, 2); gfx_char(S, x + 15, y + 4, 0x2220, 2); break;
    case APP_BASE: gfx_text(S, x + 3, y, "2", 2); gfx_text(S, x + 13, y, "8", 2); gfx_text(S, x + 1, y + 9, "10", 2); gfx_text(S, x + 13, y + 9, "16", 2);
      gfx_hline(x + 1, x + 22, y + 8, 1); break;
    case APP_MAT: gfx_vline(x + 3, y, y + 15, 2); gfx_vline(x + 20, y, y + 15, 2);
      gfx_hline(x + 3, x + 6, y, 2); gfx_hline(x + 3, x + 6, y + 15, 2); gfx_hline(x + 17, x + 20, y, 2); gfx_hline(x + 17, x + 20, y + 15, 2);
      for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) gfx_fill(x + 7 + j * 6, y + 3 + i * 6, 4, 4, 2); break;
    case APP_VEC: gfx_vline(x + 2, y, y + 15, 1); gfx_hline(x + 2, x + 23, y + 15, 1);
      gfx_line(x + 3, y + 14, x + 19, y + 3, 2); gfx_line(x + 3, y + 13, x + 19, y + 2, 2);
      gfx_line(x + 20, y + 1, x + 13, y + 2, 2); gfx_line(x + 20, y + 1, x + 18, y + 8, 2); gfx_line(x + 13, y + 2, x + 18, y + 8, 2); gfx_fill(x + 17, y + 2, 2, 3, 2); break;
    case APP_RATIO: gfx_rect(x + 1, y + 4, 8, 8, 2); gfx_fill(x + 11, y + 5, 2, 2, 2); gfx_fill(x + 11, y + 9, 2, 2, 2); gfx_rect(x + 15, y + 4, 8, 8, 2); gfx_fill(x + 17, y + 6, 4, 4, 1); break;
    case APP_NUM: gfx_text(S, x + 1, y, "17 mod", 2); gfx_text(S, x + 1, y + 9, "5=2", 2); gfx_text(S, x + 15, y + 9, "gcd", 2); gfx_hline(x + 1, x + 22, y + 8, 1); break;
    case APP_LOGIC: { /* AND gate: two inputs, flat back, round front, output */
      gfx_vline(x + 7, y + 2, y + 13, 2); gfx_hline(x + 7, x + 12, y + 2, 2); gfx_hline(x + 7, x + 12, y + 13, 2);
      for (int a = -90; a <= 90; a += 12) { double t = a * 3.14159265 / 180; gfx_px(x + 12 + (int)lround(5.5 * cos(t)), y + 7 + (int)lround(5.5 * sin(t) + 0.5), 2); }
      gfx_hline(x + 1, x + 7, y + 5, 2); gfx_hline(x + 1, x + 7, y + 10, 2); gfx_hline(x + 18, x + 23, y + 8, 2); break; }
    case APP_PROT: for (int i = 0; i < 17; i++) { int px = x + 4 + i, py = y + 8 + (int)lround(4 * sin(i * .9)); gfx_line(px, py - 1, px, py + 2, 2); } break;
    case APP_MOL: { /* benzene ring with a double bond and two atoms */
      static const int HX[6][2] = { {8,2},{14,5},{14,11},{8,14},{2,11},{2,5} };
      for (int i = 0; i < 6; i++) gfx_line(x + HX[i][0], y + HX[i][1], x + HX[(i + 1) % 6][0], y + HX[(i + 1) % 6][1], 2);
      gfx_line(x + 8, y + 5, x + 11, y + 7, 2); gfx_line(x + 11, y + 10, x + 8, y + 11, 2);
      gfx_line(x + 14, y + 5, x + 19, y + 3, 2); gfx_line(x + 14, y + 11, x + 19, y + 13, 2);
      gfx_fill(x + 18, y + 1, 5, 5, 2); gfx_rect(x + 18, y + 11, 5, 5, 2); break; }
    case APP_TST: { int prev = -1; for (int i = 0; i < 23; i++) { double u2 = (i - 11) / 4.2; int h = (int)lround(13 * exp(-u2 * u2 / 2)); int yy = y + 14 - h; gfx_px(x + 1 + i, yy, 2); if (prev >= 0) gfx_vline(x + 1 + i, prev, yy, 2); prev = yy;
        if (i >= 18) gfx_vline(x + 1 + i, yy, y + 14, 2); } gfx_hline(x, x + 23, y + 15, 2); break; }
    case APP_CAL: gfx_text(&jy_fontL, x + 1, y + 1, "\xe2\x88\xab", 2); gfx_text(S, x + 9, y, "b", 2); gfx_text(S, x + 9, y + 10, "a", 2); gfx_text(S, x + 15, y + 5, "dx", 2); break;
    case APP_GRAPH: gfx_vline(x + 2, y, y + 15, 2); gfx_hline(x, x + 23, y + 8, 2); { int py2 = -1; for (int i = 3; i < 24; i++) { int yy = y + 8 - (int)lround(6 * sin((i - 3) * 0.55)); gfx_px(x + i, yy, 2); if (py2 >= 0) gfx_vline(x + i, py2, yy, 2); py2 = yy; } } break;
    case APP_G3D: gfx_line(x + 2, y + 4, x + 13, y + 1, 2); gfx_line(x + 13, y + 1, x + 21, y + 5, 2); gfx_line(x + 21, y + 5, x + 10, y + 9, 2); gfx_line(x + 10, y + 9, x + 2, y + 4, 2);
      gfx_line(x + 2, y + 4, x + 2, y + 11, 2); gfx_line(x + 10, y + 9, x + 10, y + 15, 2); gfx_line(x + 21, y + 5, x + 21, y + 11, 2); gfx_line(x + 2, y + 11, x + 10, y + 15, 2); gfx_line(x + 10, y + 15, x + 21, y + 11, 2); break;
    case APP_PATT: { /* mini Mandelbrot */ for (int j = 0; j < 16; j++) for (int i = 0; i < 24; i++) { double cr = -2.1 + i * 0.125, ci = -1.0 + j * 0.125, a = 0, b = 0; int k = 0; for (; k < 14 && a * a + b * b < 4; k++) { double t2 = a * a - b * b + cr; b = 2 * a * b + ci; a = t2; } if (k == 14) gfx_px(x + i, y + j, 2); else if (k > 4 && (k & 1)) gfx_px(x + i, y + j, 1); } break; }
    case APP_THEO: /* light cone of spacetime: two crossing lines, a dotted worldline and the "now" plane */
      gfx_line(x + 3, y + 1, x + 21, y + 15, 2); gfx_line(x + 3, y + 2, x + 20, y + 15, 2); gfx_line(x + 21, y + 1, x + 3, y + 15, 2); gfx_line(x + 21, y + 2, x + 4, y + 15, 2);
      gfx_hline(x + 1, x + 22, y + 8, 1); for (int i = 0; i < 16; i += 2) gfx_px(x + 12, y + i, 2); gfx_fill(x + 11, y + 7, 3, 3, 2); break;
    case APP_AST: ring_(x + 9, y + 9, 5); gfx_fill(x + 7, y + 7, 5, 5, 2); gfx_hline(x + 1, x + 22, y + 13, 1); gfx_px(x + 19, y + 3, 2); gfx_px(x + 3, y + 4, 2); gfx_px(x + 21, y + 9, 2); gfx_line(x + 15, y + 6, x + 22, y + 1, 2); break;
    case APP_SYS: gfx_rect(x + 3, y + 3, 18, 11, 2); gfx_fill(x + 9, y + 14, 6, 1, 2); gfx_hline(x + 6, x + 17, y + 15, 2); gfx_fill(x + 5, y + 5, 8, 7, 1); gfx_hline(x + 7, x + 12, y + 8, 2); gfx_px(x + 17, y + 7, 2); gfx_px(x + 17, y + 10, 2); break;
    case APP_PROG: gfx_text(S, x + 1, y, "FOR", 2); gfx_text(S, x + 5, y + 8, "A=A+1", 2); gfx_text(S, x + 1, y + 16 - 7, "", 2); gfx_hline(x + 2, x + 22, y + 15, 1); gfx_vline(x + 1, y + 1, y + 14, 1); break;
    case APP_MBOX: gfx_rect(x + 1, y + 1, 12, 12, 2); gfx_rect(x + 2, y + 2, 10, 10, 1);
      gfx_fill(x + 4, y + 4, 2, 2, 2); gfx_fill(x + 7, y + 7, 2, 2, 2); gfx_fill(x + 9, y + 3, 2, 2, 2); gfx_fill(x + 3, y + 9, 2, 2, 2);
      ring(x + 18, y + 10, 5, 2); ring(x + 18, y + 10, 3, 1); gfx_fill(x + 17, y + 9, 2, 2, 2); break;
  }
}
static void home_draw(void) {
  static int home_top = 0;
  int row0 = home_sel / 3;
  int total_rows = (APP_HOME + 2) / 3;
  int max_top = total_rows > 2 ? total_rows - 2 : 0;
  if (row0 < home_top) home_top = row0;
  if (row0 >= home_top + 2) home_top = row0 - 1;
  if (home_top > max_top) home_top = max_top;
  if (home_top < 0) home_top = 0;
  int top = home_top;
  for (int r = 0; r < 2; r++) for (int c = 0; c < 3; c++) {
    int k = (top + r) * 3 + c; if (k >= APP_HOME) continue;
    int x = 6 + c * 62, y = 11 + r * 27;
    icon(k, x + 16, y);
    const char *nm = APP_NAME[k]; int w = gfx_text_w(&jy_fontS, nm); gfx_text(&jy_fontS, x + 28 - w / 2, y + 18, nm, 2);
    if (k == home_sel) gfx_invert(x + 2, y - 2, 56, 28);
  }
  if (top > 0) gfx_tri(JY_LCD_W - 8, 10, 0, 3, 2);
  if (top < max_top) gfx_tri(JY_LCD_W - 8, 58, 1, 3, 2);
}
void ui_goto_home(void) { g_screen = SC_HOME; md = 0; g_overlay = OV_NONE; g_cs = NULL; }
void ui_launch(int app) { if (g_exam && app >= APP_GRAPH && app != APP_SYS) { ui_message("Exam mode", "App is locked"); return; } g_app = app; g_screen = SC_APP; g_cs = NULL; g_overlay = OV_NONE; md = 0; g_xtick = NULL; g_xtitle = NULL; APPS[app]->enter(); }

/* ------------------------------------------------ menu drawing & keys */
void ui_menu_draw(void) {
  mstate *m = &MS[md - 1]; int rows = 4, n = m->n;
  if (m->sel < m->top) m->top = m->sel; if (m->sel >= m->top + rows) m->top = m->sel - rows + 1;
  for (int r = 0; r < rows; r++) {
    int i = m->top + r; if (i >= n) break; int y = 8 + r * 14;
    const char *lbl = m->radio ? m->labels[i] : m->items[i].label;
    int x = 3; if (m->radio) { gfx_text(&jy_fontL, x, y, i == m->rsel ? "\xe2\x97\x8f" : "\xe2\x97\x8b", 2); x += 9; }
    gfx_text(&jy_fontL, x, y, lbl, 2);
    if (!m->radio && m->items[i].sub) gfx_text(&jy_fontL, 180 - 3, y, "\xe2\x96\xb6", 2);
    if (i == m->sel) gfx_invert(1, y, 183, 14);
  }
  if (n > rows) { int bh = 56 * rows / n; int by = 8 + (56 - bh) * m->top / (n - rows); gfx_fill(189, 8, 1, 56, 1); gfx_fill(188, by, 3, bh, 2); }
}
static void do_insert(int t) {
  if (!g_cs) return;
  if (g_cs->shown) { ed_clear(&g_cs->ed); g_cs->shown = 0; }
  if (t == TK_DMSD) { ed_insert(&g_cs->ed, TK_DMSD); return; }
  if (M.st.io >= IO_LL && TK_IS_OPEN(t)) {
    int f = t == TK_DDXO ? FN_DDXL : t == TK_INTO ? FN_INTL : t == TK_SUMO ? FN_SUML : t == TK_NROOTO ? FN_NRTL : t == TK_ABSO ? FN_ABS : t == TK_LOGABO ? FN_LOG : t == TK_SQRTO ? FN_SQRT : -1;
    if (f >= 0) { ed_insert(&g_cs->ed, (tok)(TK_FUNC0 + f)); return; }
  }
  if (TK_IS_OPEN(t)) ed_template(&g_cs->ed, (tok)t, 0); else ed_insert(&g_cs->ed, (tok)t);
}
static int menu_action(int id);
bool ui_menu_key(int key) {
  mstate *m = &MS[md - 1];
  switch (key) {
    case JK_UP: m->sel = (m->sel + m->n - 1) % m->n; return true;
    case JK_DOWN: m->sel = (m->sel + 1) % m->n; return true;
    case JK_BACK: md--; if (!md) g_overlay = OV_NONE; return true;
    case JK_AC: md = 0; g_overlay = OV_NONE; return true;
    case JK_OK: case JK_EXE: case JK_RIGHT: {
      if (m->radio) { if (key == JK_RIGHT) return true; int cb = m->cb, i = m->sel; m->rsel = i; md--; g_picked = i; radio_apply(cb, i); if (!md) g_overlay = OV_NONE; return true; }
      const menuitem *it = &m->items[m->sel];
      if (it->sub) { if (md == 1 && m->title && !strcmp(m->title, "Variables")) var_sel = m->sel; push_menu(it->label, it->sub, it->nsub); return true; }
      if (key == JK_RIGHT) return true;
      if (it->id) { int id = it->id; int keep = menu_action(id); if (!keep) ui_menu_close(); }
      return true; }
    case JK_LEFT: return true;
    default: return true;
  }
}
static int menu_action(int id) {
  if (id & ID_INS && id < ID_SET && id >= ID_INS) { int t = id & 0xFFFF; do_insert(t); return 0; }
  if (id >= R_IO && id <= R_AVATAR) { open_radio(id); return 1; }
  if (id >= ID_FMT && id < ID_FMT + 20 && fmt_cs) {
    int m = id - ID_FMT; calcscr *c = fmt_cs;
    if (m == RM_ENG) { c->eng_mode = 1; jy_eng_shift = 0; c->resmode = RM_ENG; c->rn = fmt_value(&c->res, c->rt, 160, RM_ENG); return 0; }
    c->resmode = m;
    if (c->res.t == V_CPLX) { int sv = M.st.cplx_polar; M.st.cplx_polar = m == RM_POLAR; c->rn = fmt_value(&c->res, c->rt, 160, m); M.st.cplx_polar = (uint8_t)sv; }
    else c->rn = fmt_value(&c->res, c->rt, 160, m);
    c->rscroll = 0; return 0;
  }
  if (id >= ID_VAR_STORE && id < ID_VAR_STORE + 0x300) {
    int vi = var_sel; int act = id & ~0xFF;
    if (act == ID_VAR_STORE) { calcscr *c = g_cs ? g_cs : NULL; if (c && c->shown) store_var(vi, &c->res); else if (c && !c->shown && c->ed.n) { jv v; int ep; if (!jy_eval_toks(c->ed.t, c->ed.n, &v, &ep, c->flags)) store_var(vi, &v); } else store_var(vi, &M.ans); }
    else if (act == ID_VAR_RECALL) { if (g_cs) { if (g_cs->shown) { ed_clear(&g_cs->ed); g_cs->shown = 0; } ed_insert(&g_cs->ed, TK_VAR0 + vi); } }
    else { edit_var = vi; ui_input("Edit", NULL, 0, edit_var_cb, 0); }
    return 0;
  }
  switch (id) {
    case ID_CONTRAST: g_overlay = OV_CONTRAST; md = 0; return 1;
    case ID_GETSTARTED: g_overlay = OV_GETSTARTED; md = 0; return 1;
    case ID_NO: md = 0; g_overlay = OV_NONE; return 1;
    case ID_YES_SET: mem_reset_settings(); g_cs = NULL; ui_goto_home(); return 1;
    case ID_YES_VAR: mem_reset_vars(); ui_menu_close(); return 1;
    case ID_YES_ALL: { double *dummy = 0; (void)dummy; uint8_t c = M.st.contrast, a = M.st.auto_off; mem_reset_all(); M.st.contrast = c; M.st.auto_off = a; ui_goto_home(); return 1; }
    case ID_UNDO: if (g_cs && g_cs->hasundo) { editor t = g_cs->ed; g_cs->ed = g_cs->undo; g_cs->undo = t; g_cs->shown = 0; } return 0;
    case ID_DEFF: case ID_DEFG: return 0;
  }
  return APPS[g_app]->menu ? APPS[g_app]->menu(id) : 0;
}
/* ------------------------------------------------ rendering */
void ui_render(void) {
  gfx_clear(); g_xtitle = NULL; g_fullscreen = 0; avatar_hide(g_overlay == OV_ERROR);
  if (g_screen == SC_HOME && g_overlay != OV_MENU && g_overlay != OV_GETSTARTED && g_overlay != OV_QR && g_overlay != OV_ERROR) home_draw();
  else if (g_screen == SC_APP && g_overlay != OV_MENU && g_overlay != OV_GETSTARTED && g_overlay != OV_QR) APPS[g_app]->draw();
  switch (g_overlay) {
    case OV_MENU: if (md) ui_menu_draw(); break;
    case OV_ERROR: { gfx_fill(0, 8, JY_LCD_W, 56, 0); gfx_text(&jy_fontL, 4, 9, jy_err_name[err_code], 2); gfx_text(&jy_fontM, 4, 28, "[\xe2\x97\x80][\xe2\x96\xb6]:Goto", 2); gfx_text(&jy_fontM, 4, 40, "[AC]:Cancel", 2); if (g_screen == SC_APP && g_app == APP_CALC) avatar_error(err_code); if (g_egg) gfx_text(&jy_fontS, 4, 55, g_egg, 2); break; }
    case OV_CONTRAST: { gfx_fill(0, 8, JY_LCD_W, 56, 0); for (int i = 0; i < 5; i++) { gfx_rect(40 + i * 22, 20, 22, 14, 2); if (i < M.st.contrast / 2 + 1) gfx_fill(41 + i * 22, 21, 20, 12, i < 3 ? 1 : 2); }
      gfx_text(&jy_fontL, 4, 8, "Contrast", 2); gfx_text(&jy_fontL, 4, 44, "Light", 2); gfx_text(&jy_fontL, 130, 44, "Dark", 2); gfx_text(&jy_fontM, 4, 54, "[\xe2\x97\x80]", 2); gfx_text(&jy_fontM, 168, 54, "[\xe2\x96\xb6]", 2); break; }
    case OV_GETSTARTED: { extern uint8_t QR_MOD[61][61]; extern int QR_SIZE; extern int qr_encode(const uint8_t *, int, int);
      gfx_fill(0, 8, JY_LCD_W, 56, 0); const char *pl = "JellyOS " JY_VERSION " ID:JELLY-0000-4A7C-9D21-0001"; int sz = qr_encode((const uint8_t *)pl, (int)strlen(pl), 3);
      if (sz > 0) for (int y = 0; y < sz; y++) for (int x = 0; x < sz; x++) if (QR_MOD[y][x]) gfx_fill(6 + x * 2, 3 + y * 2, 2, 2, 2);
      gfx_text(&jy_fontM, 76, 10, "Get Started", 2); gfx_text(&jy_fontS, 76, 26, "JellyOS " JY_VERSION, 2); gfx_text(&jy_fontS, 76, 38, "Calculator ID:", 2); gfx_text(&jy_fontS, 76, 47, "JELLY-0000-4A7C", 2); gfx_text(&jy_fontS, 76, 55, "-9D21-0001", 2); break; }
    case OV_QR: ui_show_qr(); break;
    case OV_INPUT: { gfx_fill(0, 8, JY_LCD_W, 56, 0); gfx_text(&jy_fontM, 2, 9, in_title, 2); gfx_hline(0, JY_LCD_W - 1, 20, 1); int a, d, w; lay_mode_begin(M.st.io < IO_LL, M.st.compact);
      ed_metrics(&in_cs.ed, 0, &a, &d, &w); int sz = lay_full && a + d > 42 ? 1 : 0; if (sz) ed_metrics(&in_cs.ed, sz, &a, &d, &w);
      ed_draw(&in_cs.ed, 2, 22 + a + (lay_full && a + d > 38 ? 0 : 4), sz, 186, 1); lay_full = 0; break; }
    case OV_MSG: gfx_fill(0, 8, JY_LCD_W, 56, 0); if (msg1) gfx_text(&jy_fontL, 4, 14, msg1, 2); if (msg2) gfx_text(&jy_fontL, 4, 30, msg2, 2); break;
    case OV_CONFIRM: gfx_fill(0, 8, JY_LCD_W, 56, 0); gfx_text(&jy_fontL, 4, 14, msg1, 2); gfx_text(&jy_fontL, 4, 40, "[OK]:Yes   [AC]:No", 2); break;
  }
  ui_status();
}
/* ------------------------------------------------ key routing */
static bool in_prompt_active(void) { return g_overlay == OV_INPUT; }
void ui_key(int key) {
  if (!g_powered) { if (key == JK_ON || key == JK_AC) { g_powered = true; ui_init(); } return; }
  g_idle_ms = 0; g_dirty = true;
  if (key == JK_SHIFT) { g_shift = !g_shift; g_alpha = false; return; }
  if (key == JK_ALPHA) { g_alpha = !g_alpha; g_shift = false; return; }
  if (key == JK_ON) return;
  bool sh = g_shift; g_shift = false; bool al = g_alpha;
  if (sh && key == JK_AC) { g_powered = false; return; }
  if (sh && key == JK_HOME) { if (g_overlay == OV_NONE || g_overlay == OV_MENU) { md = 0; g_overlay = OV_QR; } return; }
  g_shift = sh; g_alpha = al;
  switch (g_overlay) {
    case OV_ERROR:
      if (key == JK_LEFT || key == JK_RIGHT) { g_overlay = OV_NONE; if (g_cs) { g_cs->shown = 0; g_cs->ed.cur = err_pos < g_cs->ed.n ? err_pos : g_cs->ed.n; } }
      else if (key == JK_AC) { g_overlay = OV_NONE; if (g_cs) { ed_clear(&g_cs->ed); g_cs->shown = 0; } if (in_prompt_active()) {} }
      else if (key == JK_HOME) { ui_goto_home(); }
      g_shift = g_alpha = false; return;
    case OV_CONTRAST:
      if (key == JK_LEFT && M.st.contrast > 1) M.st.contrast--; else if (key == JK_RIGHT && M.st.contrast < 9) M.st.contrast++;
      else if (key == JK_AC || key == JK_BACK || key == JK_OK) g_overlay = OV_NONE; g_shift = g_alpha = false; return;
    case OV_GETSTARTED: case OV_QR: case OV_MSG:
      if (key == JK_AC || key == JK_BACK || key == JK_OK || key == JK_EXE) g_overlay = OV_NONE; else if (key == JK_HOME) ui_goto_home(); g_shift = g_alpha = false; return;
    case OV_CONFIRM: if (key == JK_OK || key == JK_EXE) { g_overlay = OV_NONE; menu_action(confirm_id); } else if (key == JK_AC || key == JK_BACK) g_overlay = OV_NONE; g_shift = g_alpha = false; return;
    case OV_MENU:
      if (key == JK_HOME) { ui_goto_home(); g_shift = g_alpha = false; return; }
      if (key == JK_SETTINGS || key == JK_CATALOG || key == JK_TOOLS) { md = 0; g_overlay = OV_NONE; break; }
      ui_menu_key(key); g_shift = g_alpha = false; return;
    case OV_INPUT:
      if (key == JK_EXE || key == JK_OK) { input_cb cb = in_cb; tok t[TK_MAXLEN]; int n = in_cs.ed.n; memcpy(t, in_cs.ed.t, n * sizeof(tok)); g_overlay = OV_NONE; g_cs = in_saved; g_shift = g_alpha = false; if (cb) cb(t, n); return; }
      if (key == JK_AC && in_cs.ed.n == 0) { g_overlay = OV_NONE; g_cs = in_saved; g_shift = g_alpha = false; return; }
      if (key == JK_BACK) { g_overlay = OV_NONE; g_cs = in_saved; g_shift = g_alpha = false; return; }
      if (key == JK_CATALOG) { ui_open_catalog(&in_cs, NULL, 0); g_shift = g_alpha = false; return; }
      if (key == JK_HOME) { ui_goto_home(); g_shift = g_alpha = false; return; }
      cs_key(&in_cs, key); g_shift = g_alpha = false; return;
  }
  /* global keys */
  if (key == JK_HOME) { ui_goto_home(); g_shift = g_alpha = false; return; }
  if (key == JK_SETTINGS) { if (g_screen == SC_HOME) g_overlay = OV_GETSTARTED; else ui_open_settings(); g_shift = g_alpha = false; return; }
  if (g_screen == SC_HOME) {
    switch (key) {
      case JK_LEFT: if (home_sel > 0) home_sel--; break; case JK_RIGHT: if (home_sel < APP_HOME - 1) home_sel++; break;
      case JK_UP: if (home_sel >= 3) home_sel -= 3; break; case JK_DOWN: if (home_sel + 3 < APP_HOME) home_sel += 3; else home_sel = APP_HOME - 1; break;
      case JK_OK: case JK_EXE: ui_launch(home_sel); break;
    }
    g_shift = g_alpha = false; return;
  }
  if (key == JK_CATALOG) { if (APPS[g_app]->catalog) APPS[g_app]->catalog(); g_shift = g_alpha = false; return; }
  if (key == JK_TOOLS) { if (APPS[g_app]->tools) APPS[g_app]->tools(); g_shift = g_alpha = false; return; }
  APPS[g_app]->key(key);
  g_shift = g_alpha = false;
}
void ui_init(void) {
  g_shift = g_alpha = false; g_overlay = OV_NONE; md = 0; g_screen = SC_HOME; g_cs = NULL; g_powered = true;
  jy_eng_shift = 0;
}
/* ------------------------------------------------ public API */
void jy_init(void) { static bool first = true; if (first) { mem_reset_all(); first = false; } ui_init(); g_dirty = true; }
void jy_key(int key) { ui_key(key); ui_render(); }
void jy_tick(uint32_t ms) {
  blink_ms += ms; g_idle_ms += ms;
  if (g_powered && avatar_tick(ms) && (g_overlay == OV_NONE || g_overlay == OV_ERROR) && !(g_xtick && g_screen == SC_APP)) { ui_render(); g_dirty = true; }
  if (g_xtick && g_screen == SC_APP && g_powered) { g_xtick(ms); ui_render(); g_dirty = true; }
  if (blink_ms >= 500) { blink_ms = 0; g_blink = !g_blink; if (g_powered && (g_overlay == OV_NONE || g_overlay == OV_INPUT)) { ui_render(); g_dirty = true; } }
  uint32_t lim = M.st.auto_off ? 3600000u : 600000u; if (g_powered && g_idle_ms > lim) g_powered = false;
}
const uint8_t *jy_framebuffer(void) { if (!g_powered) { static uint8_t blank[JY_LCD_W * JY_LCD_H]; return blank; } return FB; }
bool jy_powered(void) { return g_powered; }
bool jy_take_dirty(void) { bool d = g_dirty; g_dirty = false; return d; }
int jy_contrast(void) { return M.st.contrast ? M.st.contrast : 5; }
void jy_lcd_ascii(char *out, size_t cap) {
  size_t k = 0; for (int y = 0; y < JY_LCD_H && k + JY_LCD_W + 2 < cap; y++) { for (int x = 0; x < JY_LCD_W; x++) out[k++] = FB[y * JY_LCD_W + x] == 2 ? '#' : FB[y * JY_LCD_W + x] == 1 ? '+' : '.'; out[k++] = '\n'; } out[k] = 0;
}
