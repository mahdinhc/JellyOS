/* Program: six programs of up to 60 statements each, kept in the saved memory image.
   Statements: A=expr, A=Int(expr), INPUT, PRINT, TEXT "..", CLS, PAUSE, PLOT x,y, CLRG, FOR/NEXT (with STEP), WHILE/WEND,
   IF/ELSE/END IF (conditions are expr REL expr), Lbl/Goto/Gosub/Return, END. Variables are A-F, x, y, z (shared with Calculate).
   Run, step through, check syntax, watch variables, edit any line, copy/paste/move lines, rename, load examples. */
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

enum { O_LET, O_INT, O_INPUT, O_PRINT, O_TEXT, O_CLS, O_PAUSE, O_PLOT, O_CLRG, O_FOR, O_NEXT, O_WHILE, O_WEND, O_IF, O_ELSE, O_IFEND, O_LBL, O_GOTO, O_GOSUB, O_RETURN, O_END, O_NOPS };
enum { R_EQ, R_NE, R_LT, R_GT, R_LE, R_GE };
#define NPROG 6
#define MAXS 60
#define ELEN 24
typedef struct { uint8_t op, var, rel, n1, n2, n3; int8_t tgt; char txt[13]; tok e1[ELEN], e2[ELEN], e3[ELEN]; } stmt;
static stmt P[NPROG][MAXS]; static uint8_t pn[NPROG]; static char PNAME[NPROG][13];
static int cp, sel, top, st, inited;                /* st: 0 list, 1 edit, 2 run, 3 text entry, 4 variables */
enum { ST_LIST, ST_EDIT, ST_RUN, ST_TEXT, ST_VARS };
static const char VN[] = "ABCDEFxyz";
static const char *const RELN[6] = { "=", "\xe2\x89\xa0", "<", ">", "\xe2\x89\xa4", "\xe2\x89\xa5" };
static const char *const OPN[O_NOPS] = { "A = expr", "A = Int(expr)", "INPUT", "PRINT", "TEXT", "CLS", "PAUSE", "PLOT x,y", "ClrG", "FOR", "NEXT", "WHILE", "WEND", "IF", "ELSE", "END IF", "Lbl", "Goto", "Gosub", "Return", "END" };
static int isvar(tok t) { return t >= TK_VAR0 && t < TK_VAR0 + 9; }

/* ------------------------------------------------ persistence */
size_t prog_persist_size(void) { return sizeof P + sizeof pn + sizeof PNAME; }
void prog_persist_save(void *b) { char *c = b; memcpy(c, P, sizeof P); c += sizeof P; memcpy(c, pn, sizeof pn); c += sizeof pn; memcpy(c, PNAME, sizeof PNAME); }
void prog_persist_load(const void *b) { const char *c = b; memcpy(P, c, sizeof P); c += sizeof P; memcpy(pn, c, sizeof pn); c += sizeof pn; memcpy(PNAME, c, sizeof PNAME); inited = 1; for (int i = 0; i < NPROG; i++) if (pn[i] > MAXS) pn[i] = 0; }

/* ------------------------------------------------ building statements from text (examples) */
static void setn(tok *d, uint8_t *n, const char *s) { *n = s ? (uint8_t)jy_text_to_toks(s, d, ELEN) : 0; }
static void mk(int p, int op, int var, const char *a, const char *b, const char *c, int rel, int tgt, const char *txt) {
  if (pn[p] >= MAXS) return; stmt *s = &P[p][pn[p]++]; memset(s, 0, sizeof *s); s->op = (uint8_t)op; s->var = (uint8_t)var; s->rel = (uint8_t)rel; s->tgt = (int8_t)tgt;
  setn(s->e1, &s->n1, a); setn(s->e2, &s->n2, b); setn(s->e3, &s->n3, c); if (txt) snprintf(s->txt, sizeof s->txt, "%s", txt);
}
enum { X_FIB, X_FACT, X_PRIME, X_QUAD, X_SQ, X_GCD, X_PLOT, X_COUNT };
static const char *const XNAME[X_COUNT] = { "Fibonacci", "Factorial", "Prime test", "Quadratic", "Squares table", "GCD (Euclid)", "Plot a sine (deg)" };
static void load_example(int p, int ex) {
  pn[p] = 0; snprintf(PNAME[p], sizeof PNAME[p], "%.12s", XNAME[ex]);
  switch (ex) {
    case X_FIB: mk(p, O_LET, 0, "0", 0, 0, 0, 0, 0); mk(p, O_LET, 1, "1", 0, 0, 0, 0, 0); mk(p, O_FOR, 2, "1", "10", 0, 0, 0, 0); mk(p, O_PRINT, 0, "A", 0, 0, 0, 0, 0); mk(p, O_LET, 3, "A+B", 0, 0, 0, 0, 0);
      mk(p, O_LET, 0, "B", 0, 0, 0, 0, 0); mk(p, O_LET, 1, "D", 0, 0, 0, 0, 0); mk(p, O_NEXT, 0, 0, 0, 0, 0, 0, 0); break;
    case X_FACT: mk(p, O_INPUT, 0, 0, 0, 0, 0, 0, 0); mk(p, O_LET, 1, "1", 0, 0, 0, 0, 0); mk(p, O_FOR, 2, "1", "A", 0, 0, 0, 0); mk(p, O_LET, 1, "B*C", 0, 0, 0, 0, 0); mk(p, O_NEXT, 0, 0, 0, 0, 0, 0, 0); mk(p, O_PRINT, 0, "B", 0, 0, 0, 0, 0); break;
    case X_PRIME: mk(p, O_INPUT, 0, 0, 0, 0, 0, 0, 0); mk(p, O_LET, 1, "2", 0, 0, 0, 0, 0); mk(p, O_LET, 2, "1", 0, 0, 0, 0, 0); mk(p, O_WHILE, 0, "B*B", "A", 0, R_LE, 0, 0);
      mk(p, O_INT, 3, "A/B", 0, 0, 0, 0, 0); mk(p, O_IF, 0, "A", "D*B", 0, R_EQ, 0, 0); mk(p, O_LET, 2, "0", 0, 0, 0, 0, 0); mk(p, O_IFEND, 0, 0, 0, 0, 0, 0, 0); mk(p, O_LET, 1, "B+1", 0, 0, 0, 0, 0); mk(p, O_WEND, 0, 0, 0, 0, 0, 0, 0);
      mk(p, O_IF, 2, "C", "1", 0, R_EQ, 0, 0); mk(p, O_TEXT, 0, 0, 0, 0, 0, 0, "prime"); mk(p, O_ELSE, 0, 0, 0, 0, 0, 0, 0); mk(p, O_TEXT, 0, 0, 0, 0, 0, 0, "not prime"); mk(p, O_IFEND, 0, 0, 0, 0, 0, 0, 0); break;
    case X_QUAD: mk(p, O_INPUT, 0, 0, 0, 0, 0, 0, 0); mk(p, O_INPUT, 1, 0, 0, 0, 0, 0, 0); mk(p, O_INPUT, 2, 0, 0, 0, 0, 0, 0); mk(p, O_LET, 3, "B^2-4*A*C", 0, 0, 0, 0, 0); mk(p, O_IF, 0, "D", "0", 0, R_LT, 0, 0);
      mk(p, O_TEXT, 0, 0, 0, 0, 0, 0, "no real roots"); mk(p, O_ELSE, 0, 0, 0, 0, 0, 0, 0); mk(p, O_LET, 4, "(-B+sqrt(D))/(2*A)", 0, 0, 0, 0, 0); mk(p, O_LET, 5, "(-B-sqrt(D))/(2*A)", 0, 0, 0, 0, 0);
      mk(p, O_PRINT, 0, "E", 0, 0, 0, 0, 0); mk(p, O_PRINT, 0, "F", 0, 0, 0, 0, 0); mk(p, O_IFEND, 0, 0, 0, 0, 0, 0, 0); break;
    case X_SQ: mk(p, O_FOR, 0, "1", "12", 0, 0, 0, 0); mk(p, O_PRINT, 0, "A^2", 0, 0, 0, 0, 0); mk(p, O_NEXT, 0, 0, 0, 0, 0, 0, 0); break;
    case X_GCD: mk(p, O_INPUT, 0, 0, 0, 0, 0, 0, 0); mk(p, O_INPUT, 1, 0, 0, 0, 0, 0, 0); mk(p, O_WHILE, 0, "B", "0", 0, R_NE, 0, 0); mk(p, O_INT, 2, "A/B", 0, 0, 0, 0, 0); mk(p, O_LET, 3, "A-B*C", 0, 0, 0, 0, 0);
      mk(p, O_LET, 0, "B", 0, 0, 0, 0, 0); mk(p, O_LET, 1, "D", 0, 0, 0, 0, 0); mk(p, O_WEND, 0, 0, 0, 0, 0, 0, 0); mk(p, O_PRINT, 0, "A", 0, 0, 0, 0, 0); break;
    case X_PLOT: mk(p, O_CLRG, 0, 0, 0, 0, 0, 0, 0); mk(p, O_FOR, 0, "0", "191", 0, 0, 0, 0); mk(p, O_PLOT, 0, "A", "23+20*sin(A*3.75)", 0, 0, 0, 0); mk(p, O_NEXT, 0, 0, 0, 0, 0, 0, 0); mk(p, O_TEXT, 0, 0, 0, 0, 0, 0, "sine wave"); break;
  }
}
static void init_progs(void) {
  if (inited) return; inited = 1; memset(P, 0, sizeof P);
  load_example(0, X_FIB); load_example(1, X_FACT); load_example(2, X_PRIME); load_example(3, X_QUAD); load_example(4, X_SQ); snprintf(PNAME[5], sizeof PNAME[5], "Free");
}

/* ------------------------------------------------ drawing a statement */
static int draw_expr(const tok *t, int n, int x, int ybase) {
  if (!n) { return gfx_text(&jy_fontM, x, ybase - 8, "?", 2); }
  int w = lay_draw(t, n, x, ybase, 1, -1, NULL, 0); return x + w;
}
static int draw_txt(int x, int y, const char *s) { return gfx_text(&jy_fontM, x, y, s, 2); }
static int draw_stmt(const stmt *s, int x, int y) {        /* y = top of a 14 px row; returns end x */
  int yt = y + 2, yb = y + 10; char b[24]; int e;
  switch (s->op) {
    case O_LET: b[0] = VN[s->var]; b[1] = 0; x = draw_txt(x, yt, b); x = draw_txt(x, yt, " = "); return draw_expr(s->e1, s->n1, x, yb);
    case O_INT: b[0] = VN[s->var]; b[1] = 0; x = draw_txt(x, yt, b); x = draw_txt(x, yt, " = Int("); x = draw_expr(s->e1, s->n1, x, yb); return draw_txt(x, yt, ")");
    case O_INPUT: snprintf(b, sizeof b, "INPUT %c", VN[s->var]); return draw_txt(x, yt, b);
    case O_PRINT: x = draw_txt(x, yt, "PRINT "); return draw_expr(s->e1, s->n1, x, yb);
    case O_TEXT: snprintf(b, sizeof b, "TEXT \"%s\"", s->txt); return draw_txt(x, yt, b);
    case O_CLS: return draw_txt(x, yt, "CLS"); case O_PAUSE: return draw_txt(x, yt, "PAUSE"); case O_CLRG: return draw_txt(x, yt, "ClrG");
    case O_PLOT: x = draw_txt(x, yt, "PLOT "); x = draw_expr(s->e1, s->n1, x, yb); x = draw_txt(x, yt, ","); return draw_expr(s->e2, s->n2, x, yb);
    case O_FOR: snprintf(b, sizeof b, "FOR %c=", VN[s->var]); x = draw_txt(x, yt, b); x = draw_expr(s->e1, s->n1, x, yb); x = draw_txt(x, yt, " TO "); x = draw_expr(s->e2, s->n2, x, yb);
      if (s->n3) { x = draw_txt(x, yt, " STEP "); x = draw_expr(s->e3, s->n3, x, yb); } return x;
    case O_NEXT: return draw_txt(x, yt, "NEXT"); case O_WEND: return draw_txt(x, yt, "WEND"); case O_ELSE: return draw_txt(x, yt, "ELSE"); case O_IFEND: return draw_txt(x, yt, "END IF");
    case O_WHILE: case O_IF: x = draw_txt(x, yt, s->op == O_IF ? "IF " : "WHILE "); x = draw_expr(s->e1, s->n1, x, yb); x = draw_txt(x, yt, " "); x = draw_txt(x, yt, RELN[s->rel]); x = draw_txt(x, yt, " "); e = draw_expr(s->e2, s->n2, x, yb); return e;
    case O_LBL: snprintf(b, sizeof b, "Lbl %d", s->tgt); return draw_txt(x, yt, b); case O_GOTO: snprintf(b, sizeof b, "Goto %d", s->tgt); return draw_txt(x, yt, b);
    case O_GOSUB: snprintf(b, sizeof b, "Gosub %d", s->tgt); return draw_txt(x, yt, b); case O_RETURN: return draw_txt(x, yt, "Return"); default: return draw_txt(x, yt, "END");
  }
}
static int indent_of(int p, int i) {                       /* block depth of line i, for indentation */
  int d = 0; for (int k = 0; k < i; k++) { int o = P[p][k].op; if (o == O_FOR || o == O_WHILE || o == O_IF) d++; else if (o == O_NEXT || o == O_WEND || o == O_IFEND) d--; }
  int o = P[p][i].op; if (o == O_NEXT || o == O_WEND || o == O_IFEND || o == O_ELSE) d--; return d < 0 ? 0 : d > 6 ? 6 : d;
}

/* ------------------------------------------------ interpreter */
static int ev(const tok *t, int n, double *x) { jv v; int ep; if (!n) return E_SYNTAX; int e = jy_eval_toks(t, n, &v, &ep, 0); if (e) return e; if (v.t != V_REAL) return E_MATH; *x = v.x; return 0; }
#define NOUT 24
static char OUT[NOUT][40]; static int nout, oscroll; static uint8_t GBUF[48][24]; static int gview, gused;
static int pc, steps, fsp, gsp, run_mode, paused, awaiting, finished, errline; static int match[MAXS], lblpc[10];
static struct { int pc; double end, step; } FS[8]; static int GS[8];
static void outl(const char *s) { if (nout < NOUT) snprintf(OUT[nout++], 40, "%.39s", s); else { memmove(OUT[0], OUT[1], (NOUT - 1) * 40); snprintf(OUT[NOUT - 1], 40, "%.39s", s); } oscroll = 0; }
static void fmt_num(double x, char *buf, int cap) { jv v; memset(&v, 0, sizeof v); v.t = V_REAL; v.ex = EX_NONE; v.x = x; ui_value_to_str(&v, buf, cap); }
/* matches blocks and labels; returns 0 or the 1-based line of the first problem, with a message in *why */
static int prepare(int p, const char **why) {
  int stk[MAXS], kind[MAXS], sp = 0; int N = pn[p]; for (int i = 0; i < 10; i++) lblpc[i] = -1; for (int i = 0; i < MAXS; i++) match[i] = -1;
  for (int i = 0; i < N; i++) { stmt *s = &P[p][i]; int o = s->op;
    if (o == O_FOR || o == O_WHILE || o == O_IF) { if (sp >= MAXS) { *why = "Blocks too deep"; return i + 1; } stk[sp] = i; kind[sp++] = o; }
    else if (o == O_NEXT) { if (!sp || kind[sp - 1] != O_FOR) { *why = "NEXT without FOR"; return i + 1; } match[i] = stk[sp - 1]; match[stk[sp - 1]] = i; sp--; }
    else if (o == O_WEND) { if (!sp || kind[sp - 1] != O_WHILE) { *why = "WEND without WHILE"; return i + 1; } match[i] = stk[sp - 1]; match[stk[sp - 1]] = i; sp--; }
    else if (o == O_ELSE) { if (!sp || kind[sp - 1] != O_IF || match[stk[sp - 1]] >= 0) { *why = "ELSE without IF"; return i + 1; } match[stk[sp - 1]] = i; match[i] = -2; stk[sp - 1] = stk[sp - 1]; kind[sp - 1] = O_IF; }
    else if (o == O_IFEND) { if (!sp || kind[sp - 1] != O_IF) { *why = "END IF without IF"; return i + 1; } int f = stk[sp - 1]; if (match[f] >= 0) match[match[f]] = i; else match[f] = i; sp--; }
    else if (o == O_LBL) { if (s->tgt < 0 || s->tgt > 9) { *why = "Label must be 0-9"; return i + 1; } if (lblpc[s->tgt] >= 0) { *why = "Label used twice"; return i + 1; } lblpc[s->tgt] = i; } }
  if (sp) { int o = kind[sp - 1]; *why = o == O_FOR ? "FOR without NEXT" : o == O_WHILE ? "WHILE without WEND" : "IF without END IF"; return stk[sp - 1] + 1; }
  for (int i = 0; i < N; i++) if ((P[p][i].op == O_GOTO || P[p][i].op == O_GOSUB) && (P[p][i].tgt < 0 || P[p][i].tgt > 9 || lblpc[(int)P[p][i].tgt] < 0)) { *why = "Label not found"; return i + 1; }
  return 0;
}
static int cond(const stmt *s, int *res) { double a, b; int e; if ((e = ev(s->e1, s->n1, &a)) || (e = ev(s->e2, s->n2, &b))) return e; double eps = 1e-12 * (1 + fabs(a) + fabs(b));
  switch (s->rel) { case R_EQ: *res = fabs(a - b) <= eps; break; case R_NE: *res = fabs(a - b) > eps; break; case R_LT: *res = a < b - eps; break; case R_GT: *res = a > b + eps; break; case R_LE: *res = a <= b + eps; break; default: *res = a >= b - eps; } return 0; }
static void run_loop(void);
static void pin_cb(const tok *t, int n) { double x; int e = ev(t, n, &x); if (e) { ui_error(e, 0); awaiting = 0; st = ST_EDIT; sel = pc; return; } stmt *s = &P[cp][pc]; M.var[s->var] = x; M.varex[s->var] = 0; awaiting = 0; pc++; if (!run_mode) run_loop(); }
static void finish(void) { finished = 1; outl("-- done --"); }
static int exec_one(void) {                                  /* returns 0 continue, 1 stop (input/pause/finished), 2 error */
  stmt *s = &P[cp][pc]; double a, b, c; int e = 0, r; char buf[40];
  switch (s->op) {
    case O_LET: if ((e = ev(s->e1, s->n1, &a))) break; M.var[s->var] = a; M.varex[s->var] = 0; pc++; break;
    case O_INT: if ((e = ev(s->e1, s->n1, &a))) break; M.var[s->var] = floor(a + 1e-12 * fabs(a)); M.varex[s->var] = 0; pc++; break;
    case O_INPUT: { static char l[16]; snprintf(l, sizeof l, "%c = ?", VN[s->var]); awaiting = 1; ui_input(l, NULL, 0, pin_cb, 0); return 1; }
    case O_PRINT: if ((e = ev(s->e1, s->n1, &a))) break; fmt_num(a, buf, sizeof buf); if (s->n1 == 1 && isvar(s->e1[0])) { char b2[40]; snprintf(b2, sizeof b2, "%c = %s", VN[s->e1[0] - TK_VAR0], buf); outl(b2); } else outl(buf); pc++; break;
    case O_TEXT: outl(s->txt); pc++; break;
    case O_CLS: nout = 0; oscroll = 0; pc++; break;
    case O_PAUSE: pc++; paused = 1; return 1;
    case O_PLOT: if ((e = ev(s->e1, s->n1, &a)) || (e = ev(s->e2, s->n2, &b))) break; { int x = (int)lround(a), y = (int)lround(b); if (x >= 0 && x < 192 && y >= 0 && y < 48) { GBUF[47 - y][x >> 3] |= (uint8_t)(0x80 >> (x & 7)); gused = 1; gview = 1; } } pc++; break;
    case O_CLRG: memset(GBUF, 0, sizeof GBUF); gused = 0; pc++; break;
    case O_FOR: if ((e = ev(s->e1, s->n1, &a)) || (e = ev(s->e2, s->n2, &b))) break; c = 1; if (s->n3 && (e = ev(s->e3, s->n3, &c))) break; if (c == 0) { e = E_ARG; break; }
      M.var[s->var] = a; M.varex[s->var] = 0;
      if (c > 0 ? a > b : a < b) pc = match[pc] + 1; else { if (fsp >= 8) { e = E_STACK; break; } FS[fsp].pc = pc; FS[fsp].end = b; FS[fsp].step = c; fsp++; pc++; } break;
    case O_NEXT: if (!fsp) { e = E_STACK; break; } { stmt *f = &P[cp][FS[fsp - 1].pc]; M.var[f->var] += FS[fsp - 1].step; M.varex[f->var] = 0;
        if (FS[fsp - 1].step > 0 ? M.var[f->var] <= FS[fsp - 1].end + 1e-12 : M.var[f->var] >= FS[fsp - 1].end - 1e-12) pc = FS[fsp - 1].pc + 1; else { fsp--; pc++; } } break;
    case O_WHILE: if ((e = cond(s, &r))) break; pc = r ? pc + 1 : match[pc] + 1; break;
    case O_WEND: pc = match[pc]; break;
    case O_IF: if ((e = cond(s, &r))) break; pc = r ? pc + 1 : match[pc] + 1; break;
    case O_ELSE: { int k = pc + 1, d = 1; while (k < pn[cp] && d) { if (P[cp][k].op == O_IF) d++; else if (P[cp][k].op == O_IFEND) d--; k++; } pc = k; break; }
    case O_IFEND: case O_LBL: pc++; break;
    case O_GOTO: pc = lblpc[(int)s->tgt]; break;
    case O_GOSUB: if (gsp >= 8) { e = E_STACK; break; } GS[gsp++] = pc + 1; pc = lblpc[(int)s->tgt]; break;
    case O_RETURN: if (!gsp) { finish(); return 1; } pc = GS[--gsp]; break;
    default: pc = pn[cp]; break;
  }
  if (e) { errline = pc; ui_error(e, 0); st = ST_EDIT; sel = pc < pn[cp] ? pc : pn[cp] - 1; if (sel < 0) sel = 0; return 2; }
  return 0;
}
static void run_loop(void) {
  for (;;) {
    if (pc >= pn[cp]) { finish(); return; }
    if (++steps > 400000) { ui_error(E_TIME, 0); st = ST_EDIT; sel = pc < pn[cp] ? pc : 0; return; }
    int r = exec_one(); if (r) return;
    if (run_mode) return;                                   /* single step */
  }
}
static void run_start(int mode) {
  const char *why = ""; if (!pn[cp]) { ui_error(E_NDEF, 0); return; }
  int bad = prepare(cp, &why); if (bad) { static char m2[28]; snprintf(m2, sizeof m2, "Line %d", bad); ui_message(why, m2); sel = bad - 1; return; }
  nout = 0; oscroll = 0; pc = 0; steps = 0; fsp = gsp = 0; paused = awaiting = finished = 0; run_mode = mode; gview = 0; gused = 0; memset(GBUF, 0, sizeof GBUF); st = ST_RUN; if (!mode) run_loop();
}

/* ------------------------------------------------ editing statements */
enum { K_VAR, K_E1, K_E2, K_E3, K_REL, K_LBL, K_TXT, K_END };
static const uint8_t PRM[O_NOPS][5] = { { K_VAR, K_E1, K_END }, { K_VAR, K_E1, K_END }, { K_VAR, K_END }, { K_E1, K_END }, { K_TXT, K_END }, { K_END }, { K_END }, { K_E1, K_E2, K_END }, { K_END },
  { K_VAR, K_E1, K_E2, K_E3, K_END }, { K_END }, { K_E1, K_REL, K_E2, K_END }, { K_END }, { K_E1, K_REL, K_E2, K_END }, { K_END }, { K_END }, { K_LBL, K_END }, { K_LBL, K_END }, { K_LBL, K_END }, { K_END }, { K_END } };
static stmt pend; static int pstep, editing = -1; static int text_mode;        /* text_mode 0: TEXT statement, 1: rename */
static ptext PT; static stmt clip; static int has_clip;
static const char *const PALT[] = { "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", " ", ":", ".", "?", "!", "=", "+", "-", "a", "e", "i", "o", "u" };
enum { PI_RUN = 0x60000, PI_STEP, PI_CHECK, PI_VARS, PI_EDIT, PI_DEL, PI_COPY, PI_PASTE, PI_UP, PI_DOWN, PI_CLR, PI_RENAME, PI_EXAMPLE, PI_EXDO, PI_NEWLIST, PI_INS = 0x60100, PI_RELPICK = 0x60200, PI_EXPICK = 0x60210 };
static void commit(void) {
  if (editing >= 0) { P[cp][editing] = pend; editing = -1; return; }
  if (pn[cp] >= MAXS) { ui_error(E_MEM, 0); return; }
  int at = pn[cp] ? sel + 1 : 0; if (at > pn[cp]) at = pn[cp]; memmove(&P[cp][at + 1], &P[cp][at], (size_t)(pn[cp] - at) * sizeof(stmt)); P[cp][at] = pend; pn[cp]++; sel = at;
}
static void ask(void);
static void step_cb(const tok *t, int n) {
  int k = PRM[pend.op][pstep];
  if (k == K_VAR) { if (n != 1 || !isvar(t[0])) { ui_error(E_SYNTAX, 0); return; } pend.var = (uint8_t)(t[0] - TK_VAR0); }
  else if (k == K_LBL) { double x; if (ev(t, n, &x) || x < 0 || x > 9) { ui_error(E_ARG, 0); return; } pend.tgt = (int8_t)x; }
  else { if (n > ELEN) { ui_error(E_MEM, 0); return; } tok *d = k == K_E1 ? pend.e1 : k == K_E2 ? pend.e2 : pend.e3; uint8_t *c = k == K_E1 ? &pend.n1 : k == K_E2 ? &pend.n2 : &pend.n3; if (!n && k != K_E3) { ui_error(E_SYNTAX, 0); return; } memcpy(d, t, (size_t)n * sizeof(tok)); *c = (uint8_t)n; }
  pstep++; ask();
}
static void ask(void) {                                       /* next prompt of the statement being built, or commit */
  int k = PRM[pend.op][pstep]; const tok *init = NULL; int n = 0; const char *title = "";
  switch (k) {
    case K_END: commit(); return;
    case K_REL: ui_list_pick("Relation", RELN, 6, pend.rel, PI_RELPICK); return;
    case K_TXT: text_mode = 0; pt_init(&PT, PALT, 39, pend.txt, 12, 1); st = ST_TEXT; return;
    case K_VAR: title = pend.op == O_FOR ? "loop variable" : pend.op == O_INPUT ? "INPUT variable" : "variable (A-F,x,y,z)"; break;
    case K_LBL: title = "label (0-9)"; break;
    case K_E1: init = pend.e1; n = pend.n1; title = pend.op == O_LET || pend.op == O_INT ? "value =" : pend.op == O_FOR ? "from =" : pend.op == O_PRINT ? "PRINT" : pend.op == O_PLOT ? "x (0-191)" : "left side"; break;
    case K_E2: init = pend.e2; n = pend.n2; title = pend.op == O_FOR ? "to =" : pend.op == O_PLOT ? "y (0-47)" : "right side"; break;
    case K_E3: init = pend.e3; n = pend.n3; title = "step (empty = 1)"; break;
  }
  ui_input(title, init, n, step_cb, 0);
}
static void begin_stmt(int op, int at_edit) {
  if (at_edit >= 0) { pend = P[cp][at_edit]; editing = at_edit; } else { memset(&pend, 0, sizeof pend); pend.op = (uint8_t)op; editing = -1; pend.rel = R_EQ; }
  pstep = 0; ask();
}
static void text_done(void) {
  if (text_mode == 0) { snprintf(pend.txt, sizeof pend.txt, "%.12s", PT.s); st = ST_EDIT; pstep++; ask(); }
  else { snprintf(PNAME[cp], sizeof PNAME[cp], "%.12s", PT.s); st = ST_LIST; }
}

/* ------------------------------------------------ menus */
static menuitem TOP[16], INSV[3], INSO[6], INSL[7], INSJ[5]; static const char *XN[X_COUNT]; static int ex_pick;
static void p_tools(void) {
  if (st == ST_LIST) { static menuitem LM[3]; LM[0] = (menuitem){ "Rename", PI_RENAME, 0, 0 }; LM[1] = (menuitem){ "Load example", PI_EXAMPLE, 0, 0 }; LM[2] = (menuitem){ "Clear program", PI_CLR, 0, 0 }; ui_open_tools(LM, 3); return; }
  if (st == ST_RUN) { static menuitem RM[3]; RM[0] = (menuitem){ "Variables", PI_VARS, 0, 0 }; RM[1] = (menuitem){ "Run again", PI_RUN, 0, 0 }; RM[2] = (menuitem){ "Step through", PI_STEP, 0, 0 }; ui_open_tools(RM, 3); return; }
  static const int V[] = { O_LET, O_INT, O_INPUT }, O[] = { O_PRINT, O_TEXT, O_CLS, O_PAUSE, O_PLOT, O_CLRG }, L[] = { O_FOR, O_NEXT, O_WHILE, O_WEND, O_IF, O_ELSE, O_IFEND }, J[] = { O_LBL, O_GOTO, O_GOSUB, O_RETURN, O_END };
  for (int i = 0; i < 3; i++) INSV[i] = (menuitem){ OPN[V[i]], PI_INS + V[i], 0, 0 }; for (int i = 0; i < 6; i++) INSO[i] = (menuitem){ OPN[O[i]], PI_INS + O[i], 0, 0 };
  for (int i = 0; i < 7; i++) INSL[i] = (menuitem){ OPN[L[i]], PI_INS + L[i], 0, 0 }; for (int i = 0; i < 5; i++) INSJ[i] = (menuitem){ OPN[J[i]], PI_INS + J[i], 0, 0 };
  static menuitem INS[4]; INS[0] = (menuitem){ "Variables / input", 0, INSV, 3 }; INS[1] = (menuitem){ "Output / graphics", 0, INSO, 6 }; INS[2] = (menuitem){ "Loops / conditions", 0, INSL, 7 }; INS[3] = (menuitem){ "Labels / jumps", 0, INSJ, 5 };
  int n = 0; TOP[n++] = (menuitem){ "Run", PI_RUN, 0, 0 }; TOP[n++] = (menuitem){ "Step through", PI_STEP, 0, 0 }; TOP[n++] = (menuitem){ "Check syntax", PI_CHECK, 0, 0 }; TOP[n++] = (menuitem){ "Insert line", 0, INS, 4 };
  TOP[n++] = (menuitem){ "Edit line", PI_EDIT, 0, 0 }; TOP[n++] = (menuitem){ "Delete line", PI_DEL, 0, 0 }; TOP[n++] = (menuitem){ "Copy line", PI_COPY, 0, 0 }; TOP[n++] = (menuitem){ "Paste line", PI_PASTE, 0, 0 };
  TOP[n++] = (menuitem){ "Move line up", PI_UP, 0, 0 }; TOP[n++] = (menuitem){ "Move line down", PI_DOWN, 0, 0 }; TOP[n++] = (menuitem){ "Variables", PI_VARS, 0, 0 }; TOP[n++] = (menuitem){ "Rename", PI_RENAME, 0, 0 }; TOP[n++] = (menuitem){ "Clear program", PI_CLR, 0, 0 };
  ui_open_tools(TOP, n);
}
static int p_menu(int id) {
  if (id >= PI_INS && id < PI_INS + O_NOPS) { ui_menu_close(); st = ST_EDIT; begin_stmt(id - PI_INS, -1); return 1; }
  switch (id) {
    case PI_RELPICK: pend.rel = (uint8_t)ui_picked(); pstep++; ui_menu_close(); ask(); return 1;
    case PI_EXPICK: ex_pick = ui_picked(); ui_menu_close(); if (pn[cp]) ui_confirm("Replace program?", PI_EXDO); else { load_example(cp, ex_pick); } return 1;
    case PI_EXDO: load_example(cp, ex_pick); return 0;
    case PI_RUN: ui_menu_close(); if (st == ST_LIST) st = ST_EDIT; run_start(0); return 1;
    case PI_STEP: ui_menu_close(); if (st == ST_LIST) st = ST_EDIT; run_start(1); return 1;
    case PI_CHECK: { const char *why = ""; int bad = prepare(cp, &why); ui_menu_close(); if (bad) { static char m2[28]; snprintf(m2, sizeof m2, "Line %d", bad); ui_message(why, m2); sel = bad - 1; } else ui_message("No problems found", ""); return 1; }
    case PI_VARS: ui_menu_close(); st = ST_VARS; return 1;
    case PI_EDIT: ui_menu_close(); if (pn[cp] && sel < pn[cp]) begin_stmt(0, sel); return 1;
    case PI_DEL: if (pn[cp] && sel < pn[cp]) { memmove(&P[cp][sel], &P[cp][sel + 1], (size_t)(pn[cp] - sel - 1) * sizeof(stmt)); pn[cp]--; if (sel >= pn[cp] && sel) sel--; } return 0;
    case PI_COPY: if (pn[cp]) { clip = P[cp][sel]; has_clip = 1; } return 0;
    case PI_PASTE: if (has_clip && pn[cp] < MAXS) { int at = pn[cp] ? sel + 1 : 0; memmove(&P[cp][at + 1], &P[cp][at], (size_t)(pn[cp] - at) * sizeof(stmt)); P[cp][at] = clip; pn[cp]++; sel = at; } return 0;
    case PI_UP: if (sel > 0 && sel < pn[cp]) { stmt t = P[cp][sel]; P[cp][sel] = P[cp][sel - 1]; P[cp][sel - 1] = t; sel--; } return 0;
    case PI_DOWN: if (sel + 1 < pn[cp]) { stmt t = P[cp][sel]; P[cp][sel] = P[cp][sel + 1]; P[cp][sel + 1] = t; sel++; } return 0;
    case PI_CLR: pn[cp] = 0; sel = 0; return 0;
    case PI_RENAME: ui_menu_close(); text_mode = 1; pt_init(&PT, PALT, 39, PNAME[cp], 12, 1); st = ST_TEXT; return 1;
    case PI_EXAMPLE: for (int i = 0; i < X_COUNT; i++) XN[i] = XNAME[i]; ui_list_pick("Examples", XN, X_COUNT, 0, PI_EXPICK); return 1;
  }
  return 0;
}

/* ------------------------------------------------ screens */
static void p_enter(void) { g_xtick = NULL; init_progs(); if (st != ST_LIST) { st = ST_LIST; awaiting = 0; } }
static void p_key(int k) {
  if (st == ST_TEXT) { int r = pt_key(&PT, k); if (r == 1) text_done(); else if (r == -1) st = text_mode ? ST_LIST : ST_EDIT; return; }
  if (st == ST_VARS) { if (k == JK_BACK || k == JK_AC || k == JK_OK || k == JK_EXE) st = ST_RUN + (finished || awaiting || paused || run_mode ? 0 : 0); if (st == ST_RUN && !nout && pc == 0) st = ST_EDIT; return; }
  if (st == ST_LIST) {
    if (k == JK_UP) cp = (cp + NPROG - 1) % NPROG; else if (k == JK_DOWN) cp = (cp + 1) % NPROG; else if (k == JK_OK) { st = ST_EDIT; sel = 0; top = 0; } else if (k == JK_EXE) run_start(0); else if (k >= JK_1 && k <= JK_6) cp = k - JK_1;
    return; }
  if (st == ST_RUN) {
    if (k == JK_BACK || k == JK_AC) { st = ST_EDIT; awaiting = 0; sel = pc < pn[cp] ? pc : pn[cp] ? pn[cp] - 1 : 0; return; }
    if (k == JK_OK && gused) { gview = !gview; return; }
    if (k == JK_UP && oscroll < nout - 5) oscroll++; else if (k == JK_DOWN && oscroll > 0) oscroll--;
    if (k == JK_EXE) { if (finished) run_start(run_mode); else if (paused) { paused = 0; run_loop(); } else if (run_mode && !awaiting) run_loop(); }
    return; }
  if (k == JK_UP && sel > 0) sel--; else if (k == JK_DOWN && sel + 1 < pn[cp]) sel++; else if (k == JK_EXE) run_start(0);
  else if (k == JK_OK) { if (pn[cp]) begin_stmt(0, sel); } else if (k == JK_AC || k == JK_BACK) { st = ST_LIST; return; }
  if (sel < top) top = sel; if (sel >= top + 4) top = sel - 3;
}
static void p_draw(void) {
  char b[64];
  if (st == ST_TEXT) { g_xtitle = text_mode ? "Rename" : "TEXT"; pt_draw(&PT, 10); return; }
  g_xtitle = st == ST_RUN ? (finished ? "Done" : run_mode ? "Step" : "Run") : "Program";
  if (st == ST_LIST) { for (int r = 0; r < 4; r++) { int i = cp < 3 ? r : cp - 3 + r; if (cp >= 4 && i >= NPROG) break; i = (cp < 4 ? r : cp - 3 + r); if (i >= NPROG) break; int y = 8 + r * 14;
      snprintf(b, sizeof b, "%d %s", i + 1, PNAME[i]); gfx_text(&jy_fontL, 3, y, b, 2); snprintf(b, sizeof b, "%d", pn[i]); gfx_text_r(&jy_fontL, 186, y, b, 2); if (i == cp) gfx_invert(0, y, 188, 14); }
    return; }
  if (st == ST_VARS) { for (int i = 0; i < 9; i++) { int x = 3 + (i % 3) * 63, y = 9 + (i / 3) * 14; char v[24]; fmt_num(M.var[i], v, sizeof v); v[9] = 0; snprintf(b, sizeof b, "%c=%s", VN[i], v); gfx_text(&jy_fontM, x, y + 2, b, 2); }
    gfx_text(&jy_fontS, 2, 57, "EXE/BACK: return", 2); return; }
  if (st == ST_RUN) {
    if (gview && gused) { for (int y = 0; y < 48; y++) for (int x = 0; x < 192; x++) if (GBUF[y][x >> 3] & (0x80 >> (x & 7))) gfx_px(x, 8 + y, 2); }
    else for (int r = 0; r < 5; r++) { int j = nout - 5 - oscroll + r; if (j < 0 || j >= nout) continue; gfx_text(&jy_fontM, 3, 9 + r * 10, OUT[j], 2); }
    gfx_hline(0, 191, 56, 1);
    if (awaiting) gfx_text(&jy_fontS, 2, 57, "waiting for input", 2);
    else if (finished) gfx_text(&jy_fontS, 2, 57, gused ? "EXE:again  BACK:edit  OK:graph/text" : "EXE:again  BACK:edit  TOOLS:vars", 2);
    else if (paused) gfx_text(&jy_fontS, 2, 57, "paused: EXE to continue", 2);
    else if (run_mode && pc < pn[cp]) { snprintf(b, sizeof b, "%d:", pc + 1); gfx_text(&jy_fontS, 2, 57, b, 2); gfx_clip(14, 56, 192, 64); draw_stmt(&P[cp][pc], 14, 52); gfx_noclip(); }
    return; }
  if (!pn[cp]) { gfx_text(&jy_fontM, 4, 16, "Empty program", 2); gfx_text(&jy_fontM, 4, 30, "TOOLS: Insert line", 2); return; }
  for (int r = 0; r < 4; r++) { int i = top + r; if (i >= pn[cp]) break; int y = 8 + r * 14; snprintf(b, sizeof b, "%2d", i + 1); gfx_text(&jy_fontS, 1, y + 4, b, 2);
    gfx_clip(13, y, 186, y + 14); draw_stmt(&P[cp][i], 14 + indent_of(cp, i) * 6, y); gfx_noclip(); if (i == sel) gfx_invert(0, y, 188, 14); }
  if (pn[cp] > 4) { int bh = 56 * 4 / pn[cp]; if (bh < 3) bh = 3; int by = 8 + (56 - bh) * top / (pn[cp] - 4); gfx_fill(190, 8, 1, 56, 1); gfx_fill(189, by, 3, bh, 2); }
}
const appvt app_prog = { p_enter, p_key, p_draw, p_menu, p_tools, NULL };
