/* Spreadsheet app: 5 columns (A-E) x 45 rows, formulas with relative/absolute refs, fill, copy/paste. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>

#define NR 45
#define NC 5
#define CT 30
typedef struct { tok t[CT]; uint8_t n, isf, has, err, state; double val; } cell;
static cell C[NR][NC]; static int cr, cc, top, lc0; static calcscr IN; static int editing, autocalc = 1, showform;
static int clip_r = -1, clip_c = -1, cut; static int fill_mode; static int grab, gr0, gc0; static int fr0, fc0, fr1, fc1;
enum { S_EDIT = 0x55000, S_COPY, S_CUT, S_FFORM, S_FVAL, S_DELALL, S_AUTO, S_RECALC, S_SHOW, S_EQ, S_COLON, S_DOLLAR, S_MIN, S_MAX, S_MEAN, S_SUM, S_GRAB, S_MEM };
static int cell_get(int col, int row, jv *o);
static int eval_cell(int c, int r) {
  cell *k = &C[r][c]; if (!k->has) { k->val = 0; k->err = 0; k->state = 2; return 0; }
  if (k->state == 2) return k->err; if (k->state == 1) return E_CIRC;
  k->state = 1; jv v; int ep; int e;
  if (k->isf) e = jy_eval_toks(k->t, k->n, &v, &ep, CF_CELLS); else e = jy_eval_toks(k->t, k->n, &v, &ep, 0);
  if (!e && v.t != V_REAL) e = E_MATH;
  k->err = (uint8_t)e; k->val = e ? 0 : v.x; k->state = 2; return e;
}
static int cell_get(int col, int row, jv *o) {
  if (col < 0 || col >= NC || row < 1 || row > NR) return E_ARG; int e = eval_cell(col, row - 1); if (e) return e;
  double v = C[row - 1][col].val; if (v == floor(v) && fabs(v) < 1e12) jv_rat(o, (i64)v, 1); else jv_real(o, v); return E_OK;
}
static void recalc(void) { for (int r = 0; r < NR; r++) for (int c = 0; c < NC; c++) C[r][c].state = 0; for (int r = 0; r < NR; r++) for (int c = 0; c < NC; c++) eval_cell(c, r); }
static void set_cell(int c, int r, const tok *t, int n) {
  cell *k = &C[r][c]; if (n == 0) { k->has = 0; k->n = 0; k->isf = 0; } else { if (n > CT) n = CT; int f = t[0] == TK_EQ; k->isf = (uint8_t)f; k->n = (uint8_t)(n - f); memcpy(k->t, t + f, k->n * sizeof(tok)); k->has = 1; }
  if (autocalc) recalc(); else k->state = 0;
}
static bool shift_refs(const tok *in, int n, int dc, int dr, tok *out, int *on) {
  int o = 0; int i = 0;
  while (i < n) {
    int j = i, cabs = 0, rabs = 0;
    if (in[j] == TK_DOLLAR && j + 1 < n && in[j + 1] >= TK_VAR0 && in[j + 1] < TK_VAR0 + 5) { cabs = 1; j++; }
    if (in[j] >= TK_VAR0 && in[j] < TK_VAR0 + 5) {
      int col = in[j] - TK_VAR0, k = j + 1; if (k < n && in[k] == TK_DOLLAR) { rabs = 1; k++; }
      int row = 0, nd = 0; while (k < n && in[k] >= '0' && in[k] <= '9') { row = row * 10 + in[k] - '0'; k++; nd++; }
      if (nd) { int nc = cabs ? col : col + dc, nr = rabs ? row : row + dr; if (nc < 0 || nc >= NC || nr < 1 || nr > NR) return false;
        if (cabs) out[o++] = TK_DOLLAR; out[o++] = (tok)(TK_VAR0 + nc); if (rabs) out[o++] = TK_DOLLAR; char b[8]; snprintf(b, sizeof b, "%d", nr); for (char *p = b; *p; p++) out[o++] = (tok)*p; i = k; continue; }
    }
    out[o++] = in[i++]; if (o >= CT + 20) return false;
  }
  *on = o; return true;
}
static void paste_to(int r, int c) {
  if (clip_r < 0) return; cell *s = &C[clip_r][clip_c]; cell *d = &C[r][c];
  if (!s->has) { d->has = 0; d->n = 0; }
  else if (!s->isf) { *d = *s; d->state = 0; }
  else { tok t[CT + 24]; int n; if (shift_refs(s->t, s->n, c - clip_c, r - clip_r, t, &n) && n <= CT) { d->isf = 1; d->has = 1; d->n = (uint8_t)n; memcpy(d->t, t, n * sizeof(tok)); d->state = 0; } else { d->has = 1; d->isf = 1; d->n = 1; d->t[0] = TK_DIV; d->state = 0; d->err = E_SYNTAX; } }
  if (autocalc) recalc();
}
#define SHEET_MEM 1700
static int cell_bytes(const cell *k) { return !k->has ? 0 : (k->isf ? (int)k->n + 15 : 14); }
static int mem_used(void) { int u = 0; for (int r = 0; r < NR; r++) for (int c = 0; c < NC; c++) u += cell_bytes(&C[r][c]); return u; }
static void commit(void) {
  { int n = IN.ed.n, isf = n > 0 && IN.ed.t[0] == TK_EQ; int nb = n == 0 ? 0 : (isf ? n - 1 + 15 : 14); if (mem_used() - cell_bytes(&C[cr][cc]) + nb > SHEET_MEM) { ui_error(E_MEM, 0); return; } }
  if (IN.ed.n == 0) { set_cell(cc, cr, NULL, 0); }
  else {
    tok *t = IN.ed.t; int n = IN.ed.n;
    if (t[0] != TK_EQ) { jv v; int ep; int e = jy_eval_toks(t, n, &v, &ep, CF_CELLS); if (e) { ui_error(e, ep); return; } if (v.t != V_REAL) { ui_error(E_MATH, 0); return; } char b[40]; snprintf(b, sizeof b, "%.15g", v.x); tok tt[40]; int k = 0; for (char *p = b; *p; p++) tt[k++] = *p == '-' ? TK_SUB : (*p == 'e' ? 'E' : (tok)*p);
      if (strchr(b, 'e')) { tt[0] = TK_NEG; k = 0; /* fall back to raw tokens */ } if (strchr(b, 'e') || strchr(b, '-')) set_cell(cc, cr, t, n); else set_cell(cc, cr, tt, k); }
    else set_cell(cc, cr, t, n);
  }
  ed_clear(&IN.ed); editing = 0; if (cr + 1 < NR) cr++;
}
static void s_enter(void) { cs_init(&IN, CF_CELLS | CF_EQ); g_cs = &IN; editing = 0; jy_cell_hook = cell_get; cr = cc = top = lc0 = 0; fill_mode = 0; clip_r = -1; }
static void load_edit(void) { cell *k = &C[cr][cc]; ed_clear(&IN.ed); if (k->has) { if (k->isf) ed_insert(&IN.ed, TK_EQ); ed_insert_seq(&IN.ed, k->t, k->n); } editing = 1; }
static void s_key(int k) {
  g_cs = &IN; jy_cell_hook = cell_get;
  if (grab) {
    switch (k) { case JK_UP: if (cr > 0) cr--; break; case JK_DOWN: if (cr + 1 < NR) cr++; break; case JK_LEFT: if (cc > 0) cc--; break; case JK_RIGHT: if (cc + 1 < NC) cc++; break;
      case JK_EXE: case JK_OK: { char b[8]; ed_insert(&IN.ed, (tok)(TK_VAR0 + cc)); snprintf(b, sizeof b, "%d", cr + 1); for (char *q = b; *q; q++) ed_insert(&IN.ed, (tok)*q); cr = gr0; cc = gc0; grab = 0; editing = 1; break; }
      case JK_AC: case JK_BACK: cr = gr0; cc = gc0; grab = 0; editing = 1; break; }
    if (cr < top) top = cr; if (cr >= top + 3) top = cr - 2; if (cc < lc0) lc0 = cc; if (cc >= lc0 + 3) lc0 = cc - 2; return; }
  if (editing) { if (k == JK_EXE || k == JK_OK) { commit(); return; } if (k == JK_AC) { ed_clear(&IN.ed); editing = 0; return; } IN.shown = 0; cs_key(&IN, k); return; }
  switch (k) {
    case JK_UP: if (cr > 0) cr--; break; case JK_DOWN: if (cr + 1 < NR) cr++; break; case JK_LEFT: if (cc > 0) cc--; break; case JK_RIGHT: if (cc + 1 < NC) cc++; break;
    case JK_EXE: case JK_OK: if (clip_r >= 0) { paste_to(cr, cc); if (cut) { C[clip_r][clip_c].has = 0; C[clip_r][clip_c].n = 0; clip_r = -1; if (autocalc) recalc(); } } else load_edit(); break;
    case JK_AC: clip_r = -1; break;
    case JK_DEL: set_cell(cc, cr, NULL, 0); break;
    case JK_FORMAT: load_edit(); ed_clear(&IN.ed); ed_insert(&IN.ed, TK_EQ); break;
    default: if ((k >= JK_0 && k <= JK_9) || k == JK_DOT || k == JK_SUB || k == JK_NEG || k == JK_LPAR || k == JK_ALPHA || k == JK_VARX || g_alpha || k == JK_SIN || k == JK_COS || k == JK_TAN || k == JK_SQRT || k == JK_FRAC || k == JK_LN || k == JK_LOG || k == JK_ADD || k == JK_ANS) { ed_clear(&IN.ed); editing = 1; IN.shown = 0; cs_key(&IN, k); } break;
  }
  if (cr < top) top = cr; if (cr >= top + 3) top = cr - 2; if (cc < lc0) lc0 = cc; if (cc >= lc0 + 3) lc0 = cc - 2;
}
static void s_draw(void) {
  const jy_font *f = &jy_fontM; char b[32];
  for (int j = 0; j < 3; j++) { int c = lc0 + j; if (c >= NC) break; char h[2] = { (char)('A' + c), 0 }; gfx_text(f, 18 + j * 54 + 24, 9, h, 2); }
  gfx_hline(0, 181, 19, 2); gfx_vline(16, 9, 53, 2);
  for (int r = 0; r < 3; r++) { int row = top + r; if (row >= NR) break; int y = 21 + r * 11; snprintf(b, sizeof b, "%d", row + 1); gfx_text_r(f, 15, y, b, 2);
    for (int j = 0; j < 3; j++) { int c = lc0 + j; if (c >= NC) break; cell *k = &C[row][c]; int x = 18 + j * 54;
      if (k->has) { int e = k->isf || 1 ? eval_cell(c, row) : 0; if (e) snprintf(b, sizeof b, "ERROR"); else fmt_cell(k->val, b, sizeof b); b[8] = 0; gfx_text_r(f, x + 52, y, b, 2); }
      if (row == cr && c == cc && !editing) gfx_invert(x, y - 1, 53, 11); } }
  if (grab) gfx_text(&jy_fontS, 120, 54 + 0, "Grab: EXE", 2);
  gfx_hline(0, 191, 54, 1);
  if (editing) ed_draw(&IN.ed, 1, 54 + 9, 1, 188, 1);
  else if (grab) ed_draw(&IN.ed, 1, 54 + 9, 1, 110, 0);
  else { cell *k = &C[cr][cc]; if (k->has) { tok t[CT + 2]; int n = 0; if (k->isf) t[n++] = TK_EQ; memcpy(t + n, k->t, k->n * sizeof(tok)); n += k->n; if (showform || k->isf) lay_draw(t, n, 1, 63, 1, -1, NULL, 0); else { fmt_cell(k->val, b, sizeof b); gfx_text(f, 1, 54, b, 2); } } }
  char pos[8]; snprintf(pos, sizeof pos, "%c%d", 'A' + cc, cr + 1); gfx_text_r(&jy_fontS, 189, 9, pos, 2); if (clip_r >= 0) gfx_text_r(&jy_fontS, 189, 17, cut ? "CUT" : "COPY", 2);
  if (top > 0) gfx_tri(184, 22, 0, 3, 2); if (top + 3 < NR) gfx_tri(184, 46, 1, 3, 2);
}
/* fill range parsing */
static bool parse_range(const tok *t, int n) {
  int vals[4], k = 0, i = 0; int cols[2], rows[2];
  for (int p = 0; p < 2; p++) { if (i < n && t[i] == TK_DOLLAR) i++; if (i >= n || t[i] < TK_VAR0 || t[i] >= TK_VAR0 + 5) return false; cols[p] = t[i++] - TK_VAR0; if (i < n && t[i] == TK_DOLLAR) i++; int r = 0, nd = 0; while (i < n && t[i] >= '0' && t[i] <= '9') { r = r * 10 + t[i++] - '0'; nd++; } if (!nd || r < 1 || r > NR) return false; rows[p] = r - 1; if (p == 0) { if (i >= n || t[i] != TK_COLON) return false; i++; } }
  (void)vals; (void)k; fc0 = cols[0]; fc1 = cols[1]; fr0 = rows[0]; fr1 = rows[1]; if (fc0 > fc1) { int q = fc0; fc0 = fc1; fc1 = q; } if (fr0 > fr1) { int q = fr0; fr0 = fr1; fr1 = q; } return true;
}
static void fill_cb2(const tok *t, int n) {
  if (n == 0) return;
  if (fill_mode == 1) { /* formula: relative to upper-left */
    tok first[CT + 24]; memcpy(first, t, n * sizeof(tok));
    for (int r = fr0; r <= fr1; r++) for (int c = fc0; c <= fc1; c++) { tok o[CT + 24]; int on; if (!shift_refs(first, n, c - fc0, r - fr0, o, &on)) { ui_error(E_RANGE, 0); return; } tok full[CT + 25]; full[0] = TK_EQ; memcpy(full + 1, o, on * sizeof(tok)); int tmpauto = autocalc; autocalc = 0; set_cell(c, r, full, on + 1); autocalc = tmpauto; }
    if (autocalc) recalc();
  } else {
    for (int r = fr0; r <= fr1; r++) for (int c = fc0; c <= fc1; c++) { jv v; int ep; double sx = M.var[6]; int e = jy_eval_toks(t, n, &v, &ep, CF_CELLS); M.var[6] = sx; if (e) { ui_error(e, ep); return; } char b[40]; snprintf(b, sizeof b, "%.15g", v.x); if (strchr(b, 'e')) continue; tok tt[40]; int k = 0; for (char *p = b; *p; p++) tt[k++] = *p == '-' ? TK_SUB : (tok)*p; int ta = autocalc; autocalc = 0; set_cell(c, r, tt, k); autocalc = ta; }
    if (autocalc) recalc();
  }
}
static void fill_cb1(const tok *t, int n) { if (!parse_range(t, n)) { ui_error(E_SYNTAX, 0); return; } ui_input(fill_mode == 1 ? "Form =" : "Value =", NULL, 0, fill_cb2, CF_CELLS | CF_EQ); }
static int s_menu(int id) {
  g_cs = &IN;
  switch (id) {
    case S_GRAB: gr0 = cr; gc0 = cc; grab = 1; editing = 0; return 0;
    case S_EDIT: load_edit(); return 0; case S_COPY: clip_r = cr; clip_c = cc; cut = 0; return 0; case S_CUT: clip_r = cr; clip_c = cc; cut = 1; return 0;
    case S_FFORM: fill_mode = 1; ui_input("Range", NULL, 0, fill_cb1, CF_CELLS | CF_EQ); return 1; case S_FVAL: fill_mode = 2; ui_input("Range", NULL, 0, fill_cb1, CF_CELLS | CF_EQ); return 1;
    case S_DELALL: memset(C, 0, sizeof C); return 0; case S_AUTO: autocalc = !autocalc; if (autocalc) recalc(); return 0; case S_RECALC: recalc(); return 0; case S_MEM: { static char mb[32]; snprintf(mb, sizeof mb, "%d bytes", SHEET_MEM - mem_used()); ui_message("Available Memory", mb); return 1; } case S_SHOW: showform = !showform; return 0;
  }
  return 0;
}
static menuitem ST[12];
static void s_tools(void) { int n = 0; ST[n++] = (menuitem){ "Edit Cell", S_EDIT, 0, 0 }; ST[n++] = (menuitem){ "Copy & Paste", S_COPY, 0, 0 }; ST[n++] = (menuitem){ "Cut & Paste", S_CUT, 0, 0 }; ST[n++] = (menuitem){ "Fill Formula", S_FFORM, 0, 0 };
  ST[n++] = (menuitem){ "Fill Value", S_FVAL, 0, 0 }; ST[n++] = (menuitem){ "Delete All", S_DELALL, 0, 0 }; ST[n++] = (menuitem){ autocalc ? "Auto Calc: On" : "Auto Calc: Off", S_AUTO, 0, 0 };
  ST[n++] = (menuitem){ showform ? "Show Cell: Value" : "Show Cell: Formula", S_SHOW, 0, 0 }; ST[n++] = (menuitem){ "Recalculate", S_RECALC, 0, 0 }; ST[n++] = (menuitem){ "Available Memory", S_MEM, 0, 0 }; ui_open_tools(ST, n); }
#define SS(l, t) { l, 0x10000 | (t), 0, 0 }
static const menuitem SH_CAT[] = { SS("=", TK_EQ), SS(":", TK_COLON), SS("$", TK_DOLLAR), SS("Min(", TK_FUNC0 + FN_SMIN), SS("Max(", TK_FUNC0 + FN_SMAX), SS("Mean(", TK_FUNC0 + FN_SMEAN), SS("Sum(", TK_FUNC0 + FN_SSUM), { "Grab", S_GRAB, 0, 0 } };
static const menuitem SH_ALL[] = { { "Spreadsheet", 0, SH_CAT, 8 } };
static void s_catalog(void) { g_cs = &IN; if (!editing && !grab) { load_edit(); ed_clear(&IN.ed); } ui_open_catalog(&IN, SH_ALL, 1); }
const appvt app_sheet = { s_enter, s_key, s_draw, s_menu, s_tools, s_catalog };
