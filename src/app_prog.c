/* Program: three programs of up to 20 statements (LET, FOR/NEXT, IF..GOTO, GOTO, PRINT, INPUT, END) over variables A-F, x, y, z. */
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
enum { O_LET, O_FOR, O_NEXT, O_PRINT, O_IF, O_GOTO, O_INPUT, O_END };
typedef struct { uint8_t op, var, n1, n2; int tgt; tok e1[24], e2[24]; } stmt;
#define MAXS 20
static stmt P[3][MAXS]; static int pn[3], cp, sel, top, st; /* st: 0 list, 1 edit, 2 run */
static char OUT[8][36]; static int nout, ostart;
static const char VN[] = "ABCDEFxyz";
enum { PI_RUN = 0x60000, PI_LET, PI_FOR, PI_NEXT, PI_PRINT, PI_IF, PI_GOTO, PI_INPUT, PI_END, PI_EDIT, PI_DEL, PI_CLR };
static stmt pend; static int pstep, editing = -1;
static int isvar(tok t) { return t >= TK_VAR0 && t < TK_VAR0 + 9; }
static void mk(int p, int op, int var, const char *a, const char *b, int tgt) { stmt *s = &P[p][pn[p]++]; memset(s, 0, sizeof *s); s->op = (uint8_t)op; s->var = (uint8_t)var; s->tgt = tgt; if (a) s->n1 = (uint8_t)jy_text_to_toks(a, s->e1, 24); if (b) s->n2 = (uint8_t)jy_text_to_toks(b, s->e2, 24); }
static void init_samples(void) { if (pn[0] || pn[1]) return;
  mk(0, O_LET, 0, "0", 0, 0); mk(0, O_FOR, 1, "1", "10", 0); mk(0, O_LET, 0, "A+B", 0, 0); mk(0, O_NEXT, 0, 0, 0, 0); mk(0, O_PRINT, 0, "A", 0, 0);
  mk(1, O_INPUT, 0, 0, 0, 0); mk(1, O_LET, 1, "1", 0, 0); mk(1, O_FOR, 2, "1", "A", 0); mk(1, O_LET, 1, "B*C", 0, 0); mk(1, O_NEXT, 0, 0, 0, 0); mk(1, O_PRINT, 0, "B", 0, 0); }
static void tk_txt(const tok *t, int n, char *o, int cap) { int k = 0; for (int i = 0; i < n && k < cap - 3; i++) { tok c = t[i]; const char *s = NULL; char one[2] = { 0, 0 };
    if (c >= '0' && c <= '9') { one[0] = (char)c; s = one; } else if (c == '.') s = "."; else if (isvar(c)) { one[0] = VN[c - TK_VAR0]; s = one; } else if (c == TK_ADD) s = "+"; else if (c == TK_SUB || c == TK_NEG) s = "-"; else if (c == TK_MUL) s = "*"; else if (c == TK_DIV) s = "/";
    else if (c == TK_LPAR) s = "("; else if (c == TK_RPAR) s = ")"; else if (c == TK_CARET) s = "^"; else if (c == TK_PI) s = "pi"; else s = "?"; while (*s && k < cap - 1) o[k++] = *s++; } o[k] = 0; }
static void describe(const stmt *s, char *o, int cap) { char a[32], b[32]; tk_txt(s->e1, s->n1, a, sizeof a); tk_txt(s->e2, s->n2, b, sizeof b);
  switch (s->op) { case O_LET: snprintf(o, cap, "%c = %s", VN[s->var], a); break; case O_FOR: snprintf(o, cap, "FOR %c = %s TO %s", VN[s->var], a, b); break; case O_NEXT: snprintf(o, cap, "NEXT"); break;
    case O_PRINT: snprintf(o, cap, "PRINT %s", a); break; case O_IF: snprintf(o, cap, "IF %s GOTO %d", a, s->tgt); break; case O_GOTO: snprintf(o, cap, "GOTO %d", s->tgt); break; case O_INPUT: snprintf(o, cap, "INPUT %c", VN[s->var]); break; default: snprintf(o, cap, "END"); } }
/* ---- interpreter ---- */
static int ev(const tok *t, int n, double *x) { jv v; int ep; if (!n) return E_SYNTAX; int e = jy_eval_toks(t, n, &v, &ep, 0); if (e) return e; if (v.t != V_REAL) return E_MATH; *x = v.x; return 0; }
static void outl(const char *s) { if (nout < 8) snprintf(OUT[nout++], 36, "%s", s); else { memmove(OUT[0], OUT[1], 7 * 36); snprintf(OUT[7], 36, "%s", s); } }
static int pc, steps, fsp, fstack[4];
static void run_from(void);
static void pin_cb(const tok *t, int n) { double x; int e = ev(t, n, &x); if (e) { ui_error(e, 0); st = 1; return; } stmt *s = &P[cp][pc]; M.var[s->var] = x; M.varex[s->var] = 0; pc++; run_from(); }
static void run_from(void) {
  int N = pn[cp]; double a, b;
  while (pc < N) { stmt *s = &P[cp][pc]; int e = 0; if (++steps > 200000) { ui_error(E_TIME, 0); st = 1; return; }
    switch (s->op) {
      case O_LET: if ((e = ev(s->e1, s->n1, &a))) break; M.var[s->var] = a; M.varex[s->var] = 0; pc++; break;
      case O_FOR: if ((e = ev(s->e1, s->n1, &a))) break; if ((e = ev(s->e2, s->n2, &b))) break; M.var[s->var] = a; M.varex[s->var] = 0;
        if (a > b) { int d = 1, k = pc + 1; while (k < N && d) { if (P[cp][k].op == O_FOR) d++; else if (P[cp][k].op == O_NEXT) d--; k++; } pc = k; } else { if (fsp < 4) fstack[fsp++] = pc; pc++; } break;
      case O_NEXT: if (!fsp) { e = E_STACK; break; } { stmt *f = &P[cp][fstack[fsp - 1]]; if ((e = ev(f->e2, f->n2, &b))) break; M.var[f->var] += 1; if (M.var[f->var] <= b) pc = fstack[fsp - 1] + 1; else { fsp--; pc++; } } break;
      case O_PRINT: { if ((e = ev(s->e1, s->n1, &a))) break; char buf[36]; jv v; memset(&v, 0, sizeof v); v.t = V_REAL; v.ex = EX_NONE; v.x = a; ui_value_to_str(&v, buf, sizeof buf); outl(buf); pc++; break; }
      case O_IF: if ((e = ev(s->e1, s->n1, &a))) break; pc = a != 0 ? s->tgt - 1 : pc + 1; if (pc < 0) pc = N; break;
      case O_GOTO: pc = s->tgt - 1; if (pc < 0) pc = N; break;
      case O_INPUT: { static char l[16]; snprintf(l, sizeof l, "%c = ?", VN[s->var]); ui_input(l, NULL, 0, pin_cb, 0); return; }
      default: pc = N; break; }
    if (e) { ui_error(e, 0); st = 1; return; } }
  outl("-- done --");
}
static void run_start(void) { nout = 0; pc = 0; steps = 0; fsp = 0; st = 2; run_from(); }
/* ---- editing ---- */
static void commit(void) { if (pn[cp] >= MAXS && editing < 0) { ui_error(E_MEM, 0); return; } if (editing >= 0) { P[cp][editing] = pend; editing = -1; } else { int at = pn[cp] ? sel + 1 : 0; if (at > pn[cp]) at = pn[cp]; memmove(&P[cp][at + 1], &P[cp][at], (pn[cp] - at) * sizeof(stmt)); P[cp][at] = pend; pn[cp]++; sel = at; } }
static void step_cb(const tok *t, int n) {
  switch (pend.op) {
    case O_LET: if (pstep == 0) { if (n != 1 || !isvar(t[0])) { ui_error(E_SYNTAX, 0); return; } pend.var = (uint8_t)(t[0] - TK_VAR0); pstep = 1; ui_input("value =", editing >= 0 ? pend.e1 : NULL, editing >= 0 ? pend.n1 : 0, step_cb, 0); } else { memcpy(pend.e1, t, n * sizeof(tok)); pend.n1 = (uint8_t)n; commit(); } break;
    case O_FOR: if (pstep == 0) { if (n != 1 || !isvar(t[0])) { ui_error(E_SYNTAX, 0); return; } pend.var = (uint8_t)(t[0] - TK_VAR0); pstep = 1; ui_input("from =", NULL, 0, step_cb, 0); }
      else if (pstep == 1) { memcpy(pend.e1, t, n * sizeof(tok)); pend.n1 = (uint8_t)n; pstep = 2; ui_input("to =", NULL, 0, step_cb, 0); } else { memcpy(pend.e2, t, n * sizeof(tok)); pend.n2 = (uint8_t)n; commit(); } break;
    case O_PRINT: memcpy(pend.e1, t, n * sizeof(tok)); pend.n1 = (uint8_t)n; commit(); break;
    case O_INPUT: if (n != 1 || !isvar(t[0])) { ui_error(E_SYNTAX, 0); return; } pend.var = (uint8_t)(t[0] - TK_VAR0); commit(); break;
    case O_IF: if (pstep == 0) { memcpy(pend.e1, t, n * sizeof(tok)); pend.n1 = (uint8_t)n; pstep = 1; ui_input("GOTO line =", NULL, 0, step_cb, 0); } else { double x; if (ev(t, n, &x) || x < 1 || x > MAXS) { ui_error(E_ARG, 0); return; } pend.tgt = (int)x; commit(); } break;
    case O_GOTO: { double x; if (ev(t, n, &x) || x < 1 || x > MAXS) { ui_error(E_ARG, 0); return; } pend.tgt = (int)x; commit(); break; }
  }
}
static void begin_stmt(int op) { memset(&pend, 0, sizeof pend); pend.op = (uint8_t)op; pstep = 0; editing = -1;
  switch (op) { case O_LET: ui_input("variable (A-F,x,y,z)", NULL, 0, step_cb, 0); break; case O_FOR: ui_input("loop variable", NULL, 0, step_cb, 0); break; case O_PRINT: ui_input("PRINT", NULL, 0, step_cb, 0); break;
    case O_INPUT: ui_input("INPUT variable", NULL, 0, step_cb, 0); break; case O_IF: ui_input("IF condition", NULL, 0, step_cb, 0); break; case O_GOTO: ui_input("GOTO line =", NULL, 0, step_cb, 0); break;
    default: commit(); } }
static menuitem PM[14];
static int p_menu(int id) {
  if (id < PI_RUN || id > PI_CLR) return 0; ui_menu_close();
  switch (id) { case PI_RUN: if (!pn[cp]) { ui_error(E_NDEF, 0); return 1; } run_start(); return 1; case PI_LET: begin_stmt(O_LET); return 1; case PI_FOR: begin_stmt(O_FOR); return 1; case PI_NEXT: begin_stmt(O_NEXT); return 1; case PI_PRINT: begin_stmt(O_PRINT); return 1;
    case PI_IF: begin_stmt(O_IF); return 1; case PI_GOTO: begin_stmt(O_GOTO); return 1; case PI_INPUT: begin_stmt(O_INPUT); return 1; case PI_END: begin_stmt(O_END); return 1;
    case PI_EDIT: if (pn[cp] && sel < pn[cp]) { stmt s = P[cp][sel]; if (s.op == O_LET) { memset(&pend, 0, sizeof pend); pend = s; editing = sel; pstep = 1; ui_input("value =", s.e1, s.n1, step_cb, 0); } else if (s.op == O_PRINT) { pend = s; editing = sel; ui_input("PRINT", s.e1, s.n1, step_cb, 0); } } return 1;
    case PI_DEL: if (pn[cp] && sel < pn[cp]) { memmove(&P[cp][sel], &P[cp][sel + 1], (pn[cp] - sel - 1) * sizeof(stmt)); pn[cp]--; if (sel >= pn[cp] && sel) sel--; } return 1; case PI_CLR: pn[cp] = 0; sel = 0; return 1; }
  return 1; }
static void p_tools(void) { int n = 0; static const struct { const char *l; int id; } T[] = { { "Run", PI_RUN }, { "Insert A=expr", PI_LET }, { "Insert FOR", PI_FOR }, { "Insert NEXT", PI_NEXT }, { "Insert PRINT", PI_PRINT }, { "Insert IF..GOTO", PI_IF }, { "Insert GOTO", PI_GOTO }, { "Insert INPUT", PI_INPUT }, { "Insert END", PI_END }, { "Edit line", PI_EDIT }, { "Delete line", PI_DEL }, { "Clear program", PI_CLR } };
  for (int i = 0; i < 12; i++) PM[n++] = (menuitem){ T[i].l, T[i].id, 0, 0 }; ui_open_tools(PM, n); }
static void p_enter(void) { g_xtick = NULL; init_samples(); }
static void p_key(int k) {
  if (st == 0) { if (k == JK_UP && cp > 0) cp--; else if (k == JK_DOWN && cp < 2) cp++; else if (k == JK_OK || k == JK_EXE) { st = 1; sel = 0; top = 0; } return; }
  if (st == 2) { if (k == JK_AC || k == JK_BACK || k == JK_OK) st = 1; else if (k == JK_EXE) run_start(); return; }
  if (k == JK_UP && sel > 0) sel--; else if (k == JK_DOWN && sel + 1 < pn[cp]) sel++; else if (k == JK_EXE) { if (pn[cp]) run_start(); } else if (k == JK_AC || k == JK_BACK) { st = 0; return; }
  if (sel < top) top = sel; if (sel >= top + 4) top = sel - 3;
}
static void p_draw(void) {
  char b[64]; g_xtitle = "Program";
  if (st == 0) { for (int i = 0; i < 3; i++) { int y = 8 + i * 14; snprintf(b, sizeof b, "Prog %d", i + 1); gfx_text(&jy_fontL, 3, y, b, 2); snprintf(b, sizeof b, "%d lines", pn[i]); gfx_text_r(&jy_fontL, 186, y, b, 2); if (i == cp) gfx_invert(0, y, 188, 14); } gfx_text(&jy_fontS, 3, 54, "OK: edit   EXE in edit: run", 2); return; }
  if (st == 1) { if (!pn[cp]) gfx_text(&jy_fontM, 4, 20, "Empty. TOOLS: Insert", 2); for (int r = 0; r < 4; r++) { int i = top + r; if (i >= pn[cp]) break; int y = 8 + r * 14; snprintf(b, sizeof b, "%2d", i + 1); gfx_text(&jy_fontM, 2, y + 2, b, 2); describe(&P[cp][i], b, sizeof b); gfx_text(&jy_fontL, 18, y, b, 2); if (i == sel) gfx_invert(0, y, 188, 14); } return; }
  for (int i = 0; i < 4; i++) { int j = nout - 4 + i; if (j < 0 || j >= nout) continue; gfx_text(&jy_fontL, 4, 8 + i * 14, OUT[j], 2); }
}
const appvt app_prog = { p_enter, p_key, p_draw, p_menu, p_tools, NULL };
