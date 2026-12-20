/* The Calculate face: picks a mood (and sometimes a math animation) from what was typed and what came out,
 * then finds free space for it so it never covers text. */
#include "core.h"
#include "avatar.h"
#include "face.h"
#include "mscenes.h"
#include <math.h>
#include <stdlib.h>

static face F;
static int started, visible, held;
static float px = 96, py = 34, ps = 1.7f, tx = 96, ty = 34, ts = 1.7f;
static uint32_t acc, react, age;                 /* age: ms since this result appeared */

/* ---------- variety ----------
 * The first 24 moods are the everyday ones. The newer ones (FM_PIEYES and up) are a treat: about 1 reaction in NEW_ONE_IN. */
#define NEW_ONE_IN 10
typedef struct { uint8_t mood, w; } pick;        /* w: weight inside its own group (old or new) */
static uint32_t rng = 0x5eed;
static int last_mood = -1;
static uint32_t roll(uint32_t n) { rng = rng * 1103515245u + 12345u; return (rng >> 16) % n; }
static int lucky(void) { return roll(NEW_ONE_IN) == 0; }
static int choose(const pick *p) {
  int rare = lucky();
  for (int pass = 0; pass < 2; pass++, rare = !rare) {
    int sum = 0; for (int i = 0; p[i].w; i++) if ((p[i].mood >= FM_PIEYES) == rare && p[i].mood != last_mood) sum += p[i].w;
    if (!sum) continue;
    int r = (int)roll((uint32_t)sum);
    for (int i = 0; p[i].w; i++) { if ((p[i].mood >= FM_PIEYES) != rare || p[i].mood == last_mood) continue; if ((r -= p[i].w) < 0) return last_mood = p[i].mood; }
  }
  return p[0].mood;
}
#define POOL(n, ...) static const pick n[] = { __VA_ARGS__, {0, 0} }
POOL(P_PI, {FM_DROOL,6}, {FM_LOVE,5}, {FM_STARRY,4}, {FM_JOY,3}, {FM_PIEYES,6}, {FM_NOM,3}, {FM_NERD,1}, {FM_HYPNO,1});
POOL(P_E, {FM_STARRY,6}, {FM_JOY,4}, {FM_HAPPY,3}, {FM_SMUG,2}, {FM_EEYES,6}, {FM_PROUD,2}, {FM_NERD,2}, {FM_DREAMY,1}, {FM_MINDBLOWN,1});
POOL(P_PHI, {FM_LOVE,6}, {FM_SHY,5}, {FM_STARRY,4}, {FM_CAT,2}, {FM_PHIEYES,6}, {FM_DREAMY,3}, {FM_HYPNO,1});
POOL(P_ROOT, {FM_WINK,5}, {FM_HAPPY,4}, {FM_CAT,3}, {FM_SMUG,3}, {FM_FANG,2}, {FM_NERD,4}, {FM_AHA,3}, {FM_THINK,2}, {FM_PROUD,1}, {FM_COOL,1});
POOL(P_CPLX, {FM_DIZZY,5}, {FM_SHOCK,3}, {FM_NERVOUS,3}, {FM_STARRY,2}, {FM_MINDBLOWN,3}, {FM_CONFUSED,3}, {FM_HYPNO,2}, {FM_ROBOT,1});
POOL(P_EULER, {FM_STARRY,5}, {FM_LOVE,3}, {FM_CRYING,2}, {FM_SHOCK,2}, {FM_MINDBLOWN,1});
POOL(P_INTEG, {FM_JOY,5}, {FM_SMUG,4}, {FM_HAPPY,3}, {FM_KO,1}, {FM_SLEEPY,1}, {FM_INTEGRAL,4}, {FM_RELIEVED,3}, {FM_PROUD,2}, {FM_NERD,2}, {FM_LOL,1});
POOL(P_DERIV, {FM_SMUG,5}, {FM_WINK,4}, {FM_HAPPY,3}, {FM_FANG,2}, {FM_FOCUS,3}, {FM_AHA,3}, {FM_COOL,2}, {FM_MISCHIEF,1});
POOL(P_SUM, {FM_HAPPY,5}, {FM_JOY,4}, {FM_CAT,3}, {FM_SLEEPY,2}, {FM_PROUD,3}, {FM_ROBOT,2}, {FM_RELIEVED,2}, {FM_NERD,1});
POOL(P_TRIG, {FM_CAT,5}, {FM_JOY,4}, {FM_WINK,3}, {FM_DIZZY,2}, {FM_HAPPY,3}, {FM_WHISTLE,3}, {FM_COOL,2}, {FM_HYPNO,2}, {FM_NERD,1});
POOL(P_LOG, {FM_SMUG,5}, {FM_HAPPY,4}, {FM_CAT,3}, {FM_DEADPAN,2}, {FM_SLEEPY,1}, {FM_THINK,3}, {FM_NERD,2}, {FM_RELIEVED,1});
POOL(P_FACT, {FM_SHOCK,5}, {FM_PANIC,4}, {FM_STARRY,3}, {FM_JOY,2}, {FM_SURPRISED,3}, {FM_MINDBLOWN,2}, {FM_DETERMINED,1}, {FM_LOL,1});
POOL(P_COMB, {FM_TEASING,5}, {FM_WINK,4}, {FM_STARRY,3}, {FM_FANG,3}, {FM_MISCHIEF,3}, {FM_THINK,1});
POOL(P_POWER, {FM_FANG,4}, {FM_JOY,4}, {FM_STARRY,3}, {FM_ANGRY,2}, {FM_SHOCK,2}, {FM_DETERMINED,3}, {FM_SURPRISED,2}, {FM_AHA,1}, {FM_COOL,1});
POOL(P_FRAC, {FM_CAT,6}, {FM_DROOL,4}, {FM_WINK,3}, {FM_SHY,2}, {FM_HAPPY,3}, {FM_NOM,3}, {FM_RELIEVED,2});
POOL(P_DEC, {FM_CAT,5}, {FM_SMUG,4}, {FM_WINK,3}, {FM_TEASING,2}, {FM_HAPPY,3}, {FM_CONFUSED,1}, {FM_THINK,1});
POOL(P_NEG, {FM_NERVOUS,6}, {FM_SAD,4}, {FM_POUT,3}, {FM_GLOOM,3}, {FM_ANGRY,1}, {FM_MISCHIEF,1});
POOL(P_ZERO, {FM_DEADPAN,7}, {FM_GLOOM,2}, {FM_POUT,2}, {FM_SLEEPY,2}, {FM_KO,1}, {FM_SPEECHLESS,3}, {FM_YAWN,1}, {FM_CONFUSED,1});
POOL(P_HUGE, {FM_SHOCK,7}, {FM_PANIC,4}, {FM_STARRY,2}, {FM_KO,1}, {FM_MINDBLOWN,1});
POOL(P_TINY, {FM_SHY,6}, {FM_NERVOUS,3}, {FM_SAD,2}, {FM_FOCUS,2}, {FM_CONFUSED,1});
POOL(P_ROUND, {FM_JOY,6}, {FM_STARRY,4}, {FM_HAPPY,3}, {FM_SMUG,2}, {FM_PROUD,3}, {FM_COOL,1});
POOL(P_EASY, {FM_SMUG,5}, {FM_TEASING,4}, {FM_DEADPAN,3}, {FM_WINK,2}, {FM_HAPPY,2}, {FM_LOL,2}, {FM_YAWN,2}, {FM_PROUD,1});
POOL(P_INT, {FM_HAPPY,8}, {FM_JOY,5}, {FM_WINK,4}, {FM_CAT,3}, {FM_SMUG,2}, {FM_FANG,1}, {FM_SHY,1}, {FM_PROUD,2}, {FM_WHISTLE,2}, {FM_COOL,1}, {FM_AHA,1});
POOL(P_AGAIN, {FM_POUT,5}, {FM_ANGRY,4}, {FM_DEADPAN,3}, {FM_TEASING,2}, {FM_FURIOUS,1}, {FM_SPEECHLESS,3}, {FM_CONFUSED,2}, {FM_YAWN,1});

/* ---------- what did you calculate? ---------- */
typedef struct { int pi, e, i, integ, deriv, sum, trig, lg, root, fact, comb, power, frac, ran, pct, n; } ctx;
static ctx scan(const editor *ed) {
  ctx c = { 0 }; c.n = ed->n;
  for (int k = 0; k < ed->n; k++) {
    tok t = ed->t[k]; int fn = t >= TK_FUNC0 && t < TK_FUNC0 + FN_COUNT ? t - TK_FUNC0 : -1;
    c.pi |= t == TK_PI; c.e |= t == TK_E || fn == FN_EXP; c.i |= t == TK_I || t == TK_ANGLE;
    c.integ |= t == TK_INTO || fn == FN_INTL; c.deriv |= t == TK_DDXO || fn == FN_DDXL; c.sum |= t == TK_SUMO || fn == FN_SUML;
    c.trig |= fn >= FN_SIN && fn <= FN_ATANH; c.lg |= t == TK_LOGABO || fn == FN_LOG || fn == FN_LN || fn == FN_LOGAB;
    c.root |= t == TK_SQRTO || t == TK_NROOTO || fn == FN_SQRT || fn == FN_CBRT; c.fact |= t == TK_FACT; c.comb |= t == TK_NPR || t == TK_NCR;
    c.power |= t == TK_POWO || t == TK_CARET || t == TK_SQ || t == TK_CUBE; c.frac |= t == TK_FRAC || t == TK_MIXED;
    c.ran |= t == TK_RAN || fn == FN_RANINT; c.pct |= t == TK_PCT;
  }
  return c;
}
static int close_to(double a, double b) { return fabs(a - b) < 1e-9 * (1 + fabs(b)); }
/* x = k*unit for a small fraction k? */
static int multiple_of(double x, double unit) {
  if (x == 0) return 0;
  for (int d = 1; d <= 12; d++) { double n = x / unit * d; if (fabs(n) <= 48 && fabs(n) >= .5 && fabs(n - round(n)) < 1e-10) return 1; }
  return 0;
}

/* scene variants go round in turn, so every one gets seen */
enum { K_NONE, K_PI, K_E, K_PHI, K_ROOT, K_I, K_EULER, K_TRIG, K_INTEG, K_DERIV, K_SUM, K_FACT, K_LOG, K_DICE, K_SLICE, K_COUNT };
static const uint8_t SETS[K_COUNT][6] = {
  {0}, {MS_PI_ROLL, MS_PI_PIE, MS_PI_DIGITS, MS_PI_PARADE, MS_PI_NEEDLE}, {MS_E_GROW, MS_E_COMPOUND, MS_E_DIGITS},
  {MS_PHI_SPIRAL, MS_PHI_SEEDS, MS_PHI_FIB}, {MS_ROOT_DIAG, MS_ROOT_SPROUT, MS_ROOT_DIGITS}, {MS_I_ROTATE}, {MS_EULER},
  {MS_SINE, MS_UNIT_CIRCLE}, {MS_INTEGRAL}, {MS_TANGENT}, {MS_STACK}, {MS_FACTORIAL}, {MS_LOG}, {MS_DICE}, {MS_SLICES} };
static uint8_t turn[K_COUNT];
static int set_len(int k) { int n = 0; while (n < 6 && SETS[k][n]) n++; return n; }

static struct { int mood, kind, first, root, num, den; } R;     /* reaction to the result on screen */
static uint32_t seen, prev_calc;

static void react_to(const calcscr *c, uint32_t calc) {
  const jv *v = &c->res; ctx q = scan(&c->ed); const pick *p = P_INT; int kind = K_NONE;
  double x = v->x, a = fabs(x); R.root = 2; R.num = R.den = 0;
  double phi = 1.6180339887498949;
  if (v->t == V_CPLX) { p = P_CPLX; kind = K_I; }
  else if (v->t != V_REAL) p = P_INT;
  else if (q.e && q.i && q.pi && close_to(x, -1)) { p = P_EULER; kind = K_EULER; }
  else if (x == 0) p = P_ZERO;
  else if ((v->ex == EX_PI && v->r.n) || multiple_of(x, 3.14159265358979323846)) { p = P_PI; kind = K_PI; }
  else if ((v->ex == EX_ALG && v->s == 5 && llabs(v->q.n) == 1 && v->q.d == 2 && llabs(v->r.n) == 1 && v->r.d == 2) || close_to(a, phi) || close_to(a, phi - 1)) { p = P_PHI; kind = K_PHI; }
  else if (close_to(x, 2.71828182845904523536) || (x != floor(x) && (multiple_of(x, 2.71828182845904523536) || q.e))) { p = P_E; kind = K_E; }
  else if (v->ex == EX_ALG && v->q.n && v->s > 1) { p = P_ROOT; kind = K_ROOT; R.root = (int)v->s; }
  else if (q.integ) { p = P_INTEG; kind = K_INTEG; }
  else if (q.deriv) { p = P_DERIV; kind = K_DERIV; }
  else if (q.sum) { p = P_SUM; kind = K_SUM; }
  else if (q.ran) { p = P_COMB; kind = K_DICE; }
  else if (q.fact) { p = P_FACT; kind = K_FACT; }
  else if (q.comb) { p = P_COMB; kind = K_DICE; }
  else if (q.trig) { p = P_TRIG; kind = K_TRIG; }
  else if (q.lg) { p = P_LOG; kind = K_LOG; }
  else if (a >= 1e10) p = P_HUGE;
  else if (a < 1e-6) p = P_TINY;
  else if (x < 0) p = P_NEG;
  else if (q.root) p = P_ROOT;
  else if (v->ex == EX_ALG && !v->q.n && v->r.d >= 2 && v->r.d <= 24 && a < 1) { p = P_FRAC; kind = K_SLICE; R.num = (int)llabs(v->r.n); R.den = (int)v->r.d; }
  else if (x != floor(x)) p = q.frac ? P_FRAC : P_DEC;
  else if (q.power) p = P_POWER;
  else if (a >= 100 && fmod(a, 100) == 0) p = P_ROUND;
  else if (a <= 4 && q.n <= 3) p = P_EASY;

  R.mood = calc == prev_calc && kind == K_NONE ? choose(P_AGAIN) : choose(p);   /* same plain sum twice */
  if (kind == K_FACT) { double f = 1; for (int k = 1; k <= 12; k++) { f *= k; if (f == x) R.num = k; } if (!R.num) R.num = 5; }
  if (v->t == V_REAL && calc != prev_calc) {                        /* a few famous numbers */
    if (x == 42) R.mood = FM_STARRY; else if (x == 7 || x == 143) R.mood = FM_LOVE; else if (x == 666) R.mood = FM_FANG;
    else if (x == 1234 || x == 12345) R.mood = lucky() ? FM_WHISTLE : FM_CAT; else if (x == 404) R.mood = lucky() ? FM_CONFUSED : FM_DIZZY; }
  R.kind = kind; R.first = 0;
  if (kind != K_NONE) R.first = turn[kind]++ % set_len(kind);
  prev_calc = calc; age = 0;
}
static uint32_t hash(const calcscr *c) {
  uint32_t h = 2166136261u; for (int k = 0; k < c->ed.n; k++) h = (h ^ c->ed.t[k]) * 16777619u;
  return (h ^ (uint32_t)(int64_t)(fmod(c->res.x, 1e9) * 1000)) * 16777619u;
}

/* ---------- finding room ---------- */
static int ink(int x0, int y0, int x1, int y1) {
  for (int j = y0 < 8 ? 8 : y0; j < y1 && j < JY_LCD_H; j++) for (int i = x0 < 0 ? 0 : x0; i < x1 && i < JY_LCD_W; i++) if (FB[j * JY_LCD_W + i]) return 1;
  return 0;
}
static int blank(float x, float y, float s) { return !ink((int)(x - 17 * s), (int)(y - 12 * s), (int)(x + 17 * s) + 1, (int)(y + 14 * s) + 1); }
typedef struct { int x, y, w, h; } box;
/* largest empty rectangle at least 22 rows high */
static box largest_gap(void) {
  int up[JY_LCD_W] = { 0 }, best = 0; box b = { 0, 0, 0, 0 };
  for (int y = 8; y < JY_LCD_H; y++) {
    for (int x = 0; x < JY_LCD_W; x++) up[x] = FB[y * JY_LCD_W + x] ? 0 : up[x] + 1;
    for (int x = 0; x < JY_LCD_W; x++) { int h = up[x]; if (h < 22) continue;
      for (int e = x; e < JY_LCD_W && up[e] >= 22; e++) { if (up[e] < h) h = up[e]; int w = e - x + 1, score = (w > 130 ? 130 : w) * (h > 30 ? 30 : h);
        if (score > best || (score == best && y > b.y + b.h - 1)) { best = score; b = (box){ x, y - h + 1, w, h }; } } }
  }
  return b;
}
static box home_spot(void) {                      /* bottom-left if free, else the biggest gap */
  int w = 0; while (w < JY_LCD_W && !ink(w, 40, w + 1, JY_LCD_H)) w++;
  if (w >= 34) return (box){ 0, 40, w, 24 };
  return largest_gap();
}

static void start(void) { if (!started) { face_init(&F, FM_HAPPY, 7); started = 1; } }
void avatar_toggle(void) { M.st.avatar = !M.st.avatar; }
void avatar_hide(int error) { visible = 0; held = error; }
static void draw_face(float x, float y, float s) {
  tx = x; ty = y; ts = s;
  if (!blank(px, py, ps)) { px = tx; py = ty; ps = ts; if (!blank(px, py, ps)) return; }  /* never glide across text */
  visible = 1; gfx_clip(0, 8, JY_LCD_W, JY_LCD_H); face_draw(&F, px, py, ps); gfx_noclip();
}

void avatar_calc(const calcscr *c) {
  if (!M.st.avatar || held || g_exam) return;              /* the error screen has its own face; exam mode has none */
  start();
  int idle = g_idle_ms > 20000, empty = !c->shown && c->ed.n == 0, scene = 0;
  if (c->shown) { uint32_t h = hash(c); if (h != seen) { seen = h; react_to(c, h); } } else seen = 0;
  if (idle) { face_set(&F, FM_SLEEPY); face_talk(&F, 0); face_look(&F, 0, 0); }
  else if (c->shown) {
    face_set(&F, R.mood); face_talk(&F, react < 700);
    if (R.kind) scene = SETS[R.kind][(R.first + age / 7000) % set_len(R.kind)];   /* next variant every 7 s */
    if (scene) face_look(&F, .9f, .2f); else face_look_free(&F);
  } else if (empty) { face_set(&F, g_shift ? FM_WINK : g_alpha ? FM_SMUG : FM_HAPPY); face_look_free(&F); face_talk(&F, 0); }
  else {                                           /* reacting while you type */
    ctx q = scan(&c->ed); tok last = c->ed.cur ? c->ed.t[c->ed.cur - 1] : 0;
    /* one roll per key press, not per frame, so the face does not flicker */
    static uint32_t typed_key; static int treat;
    uint32_t key = (uint32_t)q.n * 65599u + last; if (key != typed_key) { typed_key = key; treat = lucky(); }
    int m = q.integ || q.deriv ? (treat ? FM_FOCUS : FM_SMUG) : last == TK_PI ? FM_DROOL : last == TK_FACT ? (treat ? FM_SURPRISED : FM_SHOCK)
          : last == TK_DIV ? (treat ? FM_THINK : FM_NERVOUS) : q.n > 24 ? (treat ? FM_DETERMINED : FM_PANIC) : q.trig || q.lg ? (treat ? FM_THINK : FM_CAT) : FM_HAPPY;
    face_set(&F, m); face_look(&F, .8f, -1); face_talk(&F, 0);
  }
  if (empty && blank(96, 34, 1.7f)) { draw_face(96, 34, 1.7f); return; }
  box b = home_spot(); if (b.w < 28) return;
  float s = b.w >= 34 ? .9f : .75f, fx = b.x + 17, fy = b.y + 11;
  draw_face(fx, fy, s);
  if (scene && visible && b.w - 42 >= 40 && !ink(b.x + 36, b.y, b.x + b.w - 1, b.y + 23))
    mscene_draw(scene, b.x + 36, b.y, b.w - 42, 23, age, R.root, R.num, R.den);
}

void avatar_error(int err) {
  if (!M.st.avatar || g_exam) return;
  start(); face_talk(&F, 0); face_look_free(&F);
  int m = err == E_MATH ? FM_DIZZY : err == E_SYNTAX ? FM_NERVOUS : err == E_STACK || err == E_MEM ? FM_KO : err == E_TIME ? FM_SLEEPY : FM_CRYING;
  face_set(&F, m);
  tx = 158; ty = 36; ts = 1.7f; px = tx; py = ty; ps = ts; draw_face(tx, ty, ts);
}

int avatar_tick(uint32_t ms) {
  react = g_idle_ms < 700 ? g_idle_ms : 700;
  age += ms;
  if (!M.st.avatar || !started || !visible) return 0;
  acc += ms;
  uint32_t step = F.mood == FM_SLEEPY && F.tr >= F.dur ? 160 : 50;                 /* save power when asleep */
  if (acc < step) return 0;
  float k = acc / 140.f; if (k > 1) k = 1;
  px += (tx - px) * k; py += (ty - py) * k; ps += (ts - ps) * k;
  face_tick(&F, acc); acc = 0;
  return 1;
}
