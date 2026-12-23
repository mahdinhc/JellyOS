/* JellyOS internal definitions shared by all modules. */
#ifndef JY_CORE_H
#define JY_CORE_H
#include "../include/jelly.h"
#include <math.h>
#include <string.h>

typedef int64_t i64;
typedef uint16_t tok;

/* ===================== tokens ===================== */
enum {
  TK_END = 0,                         /* '0'..'9' and '.' use their ASCII codes */
  TK_ADD = 0x100, TK_SUB, TK_MUL, TK_DIV, TK_NEG, TK_LPAR, TK_RPAR, TK_COMMA,
  TK_PI, TK_E, TK_ANS, TK_I, TK_RAN, TK_EQ, TK_COLON, TK_DOLLAR, TK_CARET,
  TK_FACT, TK_SQ, TK_CUBE, TK_INVX, TK_PCT, TK_DEGU, TK_RADU, TK_GRAU,
  TK_DMSD, TK_DMSM, TK_DMSS, TK_NPR, TK_NCR, TK_ANGLE, TK_DOT, TK_AND, TK_OR,
  TK_XOR, TK_XNOR, TK_BD, TK_BH, TK_BB, TK_BO, TK_EXP10X,
  TK_FRAC, TK_MIXED, TK_SQRTO, TK_NROOTO, TK_POWO, TK_ABSO, TK_INTO, TK_SUMO,
  TK_DDXO, TK_LOGABO, TK_SLOT, TK_CLOSE, TK_LT, TK_GT, TK_LE, TK_GE, TK_LFRAC, TK_SPACE,
  TK_VAR0 = 0x140,      /* A B C D E F x y z */
  TK_HEX0 = 0x150,      /* A..F as base-n digits */
  TK_FUNC0 = 0x160,     /* +fn id */
  TK_CONST0 = 0x200,    /* 47 scientific constants */
  TK_UNIT0 = 0x240,     /* unit conversion commands */
  TK_ENG0 = 0x280,      /* m u n p f k M G T P E */
  TK_STAT0 = 0x2A0,     /* statistics variables */
  TK_MATV0 = 0x2E0,     /* MatA..MatD, MatAns */
  TK_VECV0 = 0x2F0      /* VctA..VctD, VctAns */
};
#define TK_MAXLEN 120
#define TK_IS_OPEN(t) ((t) >= TK_FRAC && (t) <= TK_LOGABO)

/* function ids */
enum { FN_SIN, FN_COS, FN_TAN, FN_ASIN, FN_ACOS, FN_ATAN, FN_SINH, FN_COSH, FN_TANH,
  FN_ASINH, FN_ACOSH, FN_ATANH, FN_LOG, FN_LN, FN_LOGAB, FN_ABS, FN_SQRT, FN_CBRT,
  FN_RND, FN_RANINT, FN_POL, FN_REC, FN_F, FN_G, FN_ARG, FN_CONJ, FN_REP, FN_IMP,
  FN_DET, FN_TRN, FN_IDENT, FN_DOTP, FN_ANGLE, FN_UNITV, FN_NOT, FN_NEGB, FN_EXP,
  FN_ARGU, FN_SSUM, FN_SMIN, FN_SMAX, FN_SMEAN, FN_DDXL, FN_INTL, FN_SUML, FN_NRTL, FN_COUNT };

/* ===================== errors ===================== */
enum { E_OK = 0, E_SYNTAX, E_MATH, E_STACK, E_ARG, E_DIM, E_VAR, E_RANGE, E_CIRC, E_MEM, E_NDEF, E_TIME };
extern const char *const jy_err_name[];

/* ===================== values ===================== */
typedef struct { i64 n, d; } jq;               /* exact rational, d > 0 */
enum { V_REAL, V_CPLX, V_MAT, V_VEC };
enum { EX_NONE, EX_ALG, EX_PI };
typedef struct {
  uint8_t t, ex, rows, cols;
  jq r, q;        /* EX_ALG:  r + q*sqrt(s)    EX_PI: r*pi */
  i64 s;
  double x, y;    /* real part / imaginary part */
  double m[16];   /* matrix 4x4 or vector (1x? stored in m with rows/cols) */
} jv;

/* ===================== settings & memory ===================== */
typedef struct {
  uint8_t io, angle, fmt, fmt_n, eng_sym, frac_mixed, cplx_polar,
          dec_comma, dig_sep, ml_small, qr_ver, auto_off, contrast, compact, avatar;
} jy_settings;
enum { IO_MM, IO_MD, IO_LL, IO_LD };
enum { FMT_NORM, FMT_FIX, FMT_SCI };
enum { ANG_DEG, ANG_RAD, ANG_GRA };

typedef struct {
  jy_settings st;
  jv ans;
  double var[9];            /* A B C D E F x y z  */
  jq varq[9]; uint8_t varex[9];
  tok fx[TK_MAXLEN], gx[TK_MAXLEN]; uint8_t fxn, gxn;
  double mat[5][16]; uint8_t matr[5], matc[5]; uint8_t matdef[5];
  double vec[5][4];  uint8_t vecn[5];  uint8_t vecdef[5];
  uint32_t seed;
} jy_mem;
extern jy_mem M;

/* ===================== AST ===================== */
enum { N_CONST, N_VAR, N_ANS, N_PI, N_E, N_I, N_RAN, N_BIN, N_UN, N_POST, N_FN, N_TPL,
       N_CONSTK, N_UNITK, N_ENGK, N_STAT, N_MATV, N_VECV, N_STATPOST, N_CELL, N_RANGE };
typedef struct { uint8_t op, exact; uint16_t sub; int16_t a[4]; uint16_t pos; union { double x; struct { i64 qn, qd; }; }; } node;
#define AST_MAX 192
typedef struct { node n[AST_MAX]; int cnt, root; int err, errpos; } ast;

/* ===================== evaluator API ===================== */
int  jy_compile(const tok *t, int n, ast *a, int flags);   /* returns E_OK or error; a->errpos */
int  jy_eval(const ast *a, jv *out);                        /* returns E_OK or error */
int  jy_eval_toks(const tok *t, int n, jv *out, int *errpos, int flags);
int  jy_text_to_toks(const char *s, tok *out, int max);      /* ASCII helper for tests / catalog */
enum { CF_COMPLEX = 1, CF_BASEN = 2, CF_CELLS = 4, CF_EQ = 16 };
extern int jy_eval_depth;
extern int jy_flags_active;
extern int (*jy_stat_hook)(int idx, const jv *arg, jv *out);   /* statistic variable provider */
extern int (*jy_cell_hook)(int col, int row, jv *out);         /* spreadsheet cell reader */
extern int jy_base_mode;       /* 0 dec 1 hex 2 bin 3 oct (Base-N input default) */
extern int jy_calc_flags;

/* value helpers (num.c) */
void   jv_real(jv *v, double x);
void   jv_rat(jv *v, i64 n, i64 d);
bool   jv_is_exact(const jv *v);
int    jv_add(const jv *a, const jv *b, jv *o);
int    jv_sub(const jv *a, const jv *b, jv *o);
int    jv_mul(const jv *a, const jv *b, jv *o);
int    jv_div(const jv *a, const jv *b, jv *o);
int    jv_pow(const jv *a, const jv *b, jv *o);
int    jv_sqrt(const jv *a, jv *o);
jq     jq_make(i64 n, i64 d);
i64    gcd64(i64 a, i64 b);
bool   double_to_frac(double x, i64 *n, i64 *d, int maxden);
double angle_to_rad(double a);
double rad_to_angle(double r);

/* formatting (num.c) */
enum { RM_STD, RM_DEC, RM_IMPROP, RM_MIXED, RM_ENG, RM_SEXA, RM_PRIME, RM_RECT, RM_POLAR };
int  fmt_double(double x, tok *out, int max, int mode);           /* display number as tokens */
int  fmt_value(const jv *v, tok *out, int max, int mode);         /* full result as tokens */
int  fmt_int_text(i64 v, char *buf, int base, int bits);
int  fmt_prime(i64 n, tok *out, int max);
bool val_can_convert(const jv *v, int mode);
extern int jy_eng_shift;
void str_to_toks(const char *s, tok *out, int *n);

/* ===================== gfx ===================== */
extern uint8_t FB[JY_LCD_W * JY_LCD_H];
void gfx_clear(void);
void gfx_px(int x, int y, int c);
void gfx_hline(int x0, int x1, int y, int c);
void gfx_vline(int x, int y0, int y1, int c);
void gfx_rect(int x, int y, int w, int h, int c);
void gfx_fill(int x, int y, int w, int h, int c);
void gfx_invert(int x, int y, int w, int h);
int  gfx_text(const jy_font *f, int x, int y, const char *utf8, int c);   /* returns end x */
int  gfx_text_w(const jy_font *f, const char *utf8);
int  gfx_char(const jy_font *f, int x, int y, uint32_t cp, int c);
void gfx_line(int x0, int y0, int x1, int y1, int c);
void gfx_clip(int x0, int y0, int x1, int y1);
void gfx_noclip(void);
void gfx_tri(int x, int y, int dir, int sz, int c);   /* dir 0 up 1 down 2 left 3 right */
int  utf8_next(const char **s);

/* ===================== layout ===================== */
typedef struct { int w, asc, desc; } lbox;
typedef struct { int cur_x, cur_y, cur_h, found; } lcursor;
/* Draw token range; returns width. If draw==0 only measures. size 0=L 1=M 2=S */
int  lay_draw(const tok *t, int n, int x, int ybase, int size, int cursor, lcursor *lc, int dim);
int  lay_measure(const tok *t, int n, int size, int *asc, int *desc);
extern int lay_full;       /* set while drawing a screen in Full display mode */
static inline void lay_mode_begin(int math_input, int compact) { lay_full = math_input && !compact; }
extern int jy_line_mode;   /* 1 when LineI/LineO style linear rendering is requested */
const jy_font *lay_font(int size);
const char *fn_name(int id);
const char *jy_stat_name(int idx);

/* ===================== UI ===================== */
enum { SC_HOME, SC_APP };
/* HOME order, grouped by subject. Apps from APP_HOME on have no HOME tile (opened from inside another app). */
enum { APP_CALC, APP_STAT, APP_DIST, APP_SHEET, APP_TABLE, APP_EQ, APP_INEQ, APP_CPLX, APP_BASE, APP_MAT, APP_VEC, APP_RATIO, APP_MBOX,
       APP_GRAPH, APP_G3D, APP_CAL, APP_NUM, APP_TST, APP_LOGIC,
       APP_MOL, APP_AST, APP_PATT, APP_THEO, APP_PROT,
       APP_PROG, APP_SYS,
       APP_HOME, APP_LIN = APP_HOME, APP_COUNT };
extern const char *const APP_NAME[];

typedef struct menuitem { const char *label; int id; const struct menuitem *sub; int nsub; } menuitem;
typedef struct { const char *title; const menuitem *items; int n; int sel, top; } menu_t;

extern bool g_shift, g_alpha, g_powered, g_dirty;
extern int  g_app, g_screen, g_blink;
extern int  g_enter_msg;
extern uint32_t g_idle_ms;

typedef struct editor {
  tok t[TK_MAXLEN]; int n, cur; int ovr; int scroll;
} editor;
void ed_clear(editor *e);
bool ed_insert(editor *e, tok t);
bool ed_insert_seq(editor *e, const tok *t, int n);
bool ed_template(editor *e, tok open, int slots);
void ed_del(editor *e);
void ed_left(editor *e);
void ed_right(editor *e);
void ed_updown(editor *e, int dir);
void ed_set_toks(editor *e, const tok *t, int n);
int  ed_draw(editor *e, int x, int ybase, int size, int maxw, int active);
void ed_metrics(editor *e, int size, int *asc, int *desc, int *w);
int  gfx_text_r(const jy_font *f, int xr, int y, const char *s, int c);
void ed_insert_key_tok(editor *e, tok t);
extern int jy_ins_blink;
int  ed_key(editor *e, int key, bool shift, bool alpha);     /* returns 1 if consumed */

/* Calculation screen shared by Calculate / Complex / Base-N / Matrix / Vector / Stat calc */
typedef struct {
  editor ed;
  struct { tok in[TK_MAXLEN]; uint8_t inn; jv val; uint8_t ok; } hist[8];
  int nh, hview;                 /* history count, viewed index (-1 = input) */
  int shown;                      /* 0 editing, 1 result shown */
  jv res; int resmode; int err; int errpos;
  tok rt[160]; int rn; int rscroll; int eng_mode; int flags;
  editor undo; int hasundo;
} calcscr;

void ui_init(void);
typedef void (*input_cb)(const tok *t, int n);
void ui_input(const char *title, const tok *init, int n, input_cb cb, int flags);
void ui_value_to_str(const jv *v, char *out, int cap);
int  ui_pick_value(const tok *t, int n, jv *out);
void ui_key(int key);
void ui_render(void);
void ui_status(void);
void ui_menu_open(const char *title, const menuitem *it, int n, int cb);
void ui_error(int err, int pos);
void ui_message(const char *l1, const char *l2);
void ui_goto_home(void);
void ui_launch(int app);

/* per-app interface */
typedef struct {
  void (*enter)(void); void (*key)(int key); void (*draw)(void);
  int  (*menu)(int id);      /* handles menu action ids */
  void (*tools)(void); void (*catalog)(void);
} appvt;
extern const appvt *APPS[APP_COUNT];
extern int  g_menu_cb;
extern const appvt app_calc, app_stat, app_dist, app_sheet, app_table, app_eq, app_ineq, app_cplx,
                    app_base, app_mat, app_vec, app_ratio, app_mbox, app_num, app_logic, app_mol, app_tst, app_cal, app_graph, app_g3d, app_lin, app_ast, app_patt, app_theo, app_prot, app_sys, app_prog;
extern const char *g_egg;                  /* Easter-egg hint shown under a result */
extern int g_fullscreen, g_exam;                    /* scene apps hide the status bar */
double xfev(const tok *t, int n, double x, double y, double z);   /* evaluate tokens with x,y,z set, in radians */
extern const char *g_xtitle;               /* title shown right-aligned in the status bar by extra apps */
extern void (*g_xtick)(uint32_t ms);       /* optional per-tick hook for stopwatch / animations */

/* menu result routing */
void ui_open_settings(void);
void ui_open_catalog(calcscr *cs, const menuitem *extra, int nextra);
void ui_open_format(calcscr *cs);
void ui_open_vars(void);
void ui_open_tools(const menuitem *it, int n);
void ui_list_pick(const char *title, const char *const *labels, int n, int sel, int cb);
int  ui_picked(void);
extern int g_overlay;
void ui_confirm(const char *msg, int id);
void ui_show_qr(void);        /* last choice from list picker */
bool ui_menu_active(void);
void ui_menu_draw(void);
bool ui_menu_key(int key);
void ui_menu_close(void);

/* calcscr helpers */
void cs_init(calcscr *c, int flags);
void cs_key(calcscr *c, int key);          /* generic key handling (digits, functions, EXE) */
void cs_draw(calcscr *c);
void cs_exec(calcscr *c);
void cs_insert_toks(calcscr *c, const tok *t, int n);
int  cs_shifted_key(calcscr *c, int key);
extern calcscr *g_cs;                       /* active calc screen for catalog insertion */

/* constants / units tables */
typedef struct { const char *name; double val; const char *label; } sconst;
extern const sconst SCONST[47];
typedef struct { const char *name; double mul, add; int cat; int inv; } unitconv;
extern const unitconv UNITS[];
extern const int UNIT_COUNT;

/* utilities */
double jy_rand(void);
int    jy_randint(int a, int b);
void   mem_reset_vars(void);
void   mem_reset_settings(void);
void   mem_reset_all(void);

/* numeric helpers shared by apps */
int  solve_poly(int deg, const double *c, double *re, double *im);   /* returns root count */
double norm_cdf(double z);
double norm_inv(double p);
double binom_pmf(int n, double p, int k);
double stat_gamma_ln(double x);

/* ===================== shared app widgets ===================== */
typedef struct {
  double *v; int cols, rows, maxrows; int cr, cc, top;
  const char *const *hdr; calcscr in; int typing; int cw; int adv;
} grid;
void grid_init(grid *g, double *v, int cols, int maxrows, int rows, const char *const *hdr);
bool grid_key(grid *g, int key);          /* returns true if key consumed */
void grid_draw(grid *g, int y0);
void grid_insert_row(grid *g);
void grid_delete_row(grid *g);
void grid_clear(grid *g);
void fmt_cell(double v, char *buf, int cap);
/* result list screen */
typedef struct { char label[24]; double val; int has; char text[28]; } rline;
void list_draw(const rline *l, int n, int top, int sel);
void jv_nice(jv *o, double x);              /* real with fraction / surd recognition for display */
int  fmt_nice(double x, tok *out, int max);
void draw_toks_right(const tok *t, int n, int xr, int ybase, int size);
void draw_toks_at(const tok *t, int n, int x, int ybase, int size);

/* form widget: labelled numeric fields */
typedef struct { const char *label[10]; double val[10]; int has[10]; int n, sel, top; calcscr in; } form;
void form_init(form *f, int n, const char *const *labels);
int  form_key(form *f, int key);   /* 1 = last field committed with EXE, 0 otherwise */
void form_draw(form *f);
void form_draw_dec(form *f);
/* single-result screen with ▲▼ paging */
typedef struct { char label[16]; tok t[56]; int n; } tline;
typedef struct { tline l[12]; int n, sel; } resview;
void rv_clear(resview *r);
void rv_add_value(resview *r, const char *label, const jv *v);
void rv_add_text(resview *r, const char *label, const char *text);
void rv_add_toks(resview *r, const char *label, const tok *t, int n);
void rv_draw(resview *r);
bool rv_key(resview *r, int key);
/* palette text entry: choose symbols from a strip (used by Logic, Molecules, Program for text) */
typedef struct { char s[64]; int n, sel, maxn; const char *const *pal; int np; int digits; } ptext;
void pt_init(ptext *p, const char *const *pal, int np, const char *init, int maxn, int digits);
int  pt_key(ptext *p, int key);        /* 1 accepted (EXE), -1 cancelled (BACK), 0 otherwise */
void pt_draw(ptext *p, int y0);        /* text (2 lines) from y0, palette strip at the bottom */
/* program persistence (app_prog.c) and user molecules (app_mol.c) are saved after the main memory image */
size_t prog_persist_size(void); void prog_persist_save(void *b); void prog_persist_load(const void *b);
size_t prot_persist_size(void);  void prot_persist_save(void *b);  void prot_persist_load(const void *b);
size_t mol_persist_size(void);  void mol_persist_save(void *b);  void mol_persist_load(const void *b);
#endif
