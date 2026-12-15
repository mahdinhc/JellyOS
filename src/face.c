/* See face.h. Every eye, brow and mouth is a closed outline of FACE_N points, so any shape can morph into any other.
 * Open curves (^ ^, smiles, > <) are outlines that run out and back along the same path (zero area). */
#include "core.h"
#include "face.h"
#include <math.h>

#define PAP 0
#define MID 1
#define INK 2
#define PI_F 3.14159265f
#define TRANS_MS 420

const char *const FACE_NAME[FM_COUNT] = { "Happy", "Joy", "Wink", "Smug", "Love", "Starry", "Shy", "Cat", "Sad", "Crying", "Angry", "Furious",
  "Shock", "Dizzy", "Knocked out", "Sleepy", "Pout", "Panic", "Teasing", "Nervous", "Deadpan", "Fang", "Gloom", "Drool",
  "Pi eyes", "e eyes", "Golden eyes", "Integral eyes", "Nerd", "Cool", "Thinking", "Aha!", "Mind blown", "Confused", "Proud", "Whistle",
  "Yawn", "Nom nom", "Laugh-cry", "Determined", "Relieved", "Surprised", "Focus", "Hypnotised", "Robot", "Mischief", "Dreamy", "Speechless" };

/* eyes, brow, mouth, cheeks, extra (same recipe table as the original concept) */
static const uint8_t MOOD[FM_COUNT][5] = {
  {0,0,0,1,0}, {2,0,1,1,4}, {11,0,0,1,0}, {9,4,9,0,0}, {6,0,0,1,6}, {7,0,1,1,0}, {1,2,6,1,1}, {3,0,2,1,0},
  {1,2,5,0,0}, {3,2,10,0,3}, {0,1,5,0,0}, {0,1,8,0,2}, {10,3,3,0,0}, {5,0,6,1,0}, {8,0,5,0,7}, {3,0,3,0,8},
  {0,1,5,1,0}, {4,0,10,0,1}, {11,0,7,1,0}, {0,2,6,0,1}, {12,4,4,0,0}, {1,3,11,1,0}, {9,2,5,0,5}, {6,0,1,1,8},
  {14,3,12,1,4}, {15,3,0,1,4}, {16,0,0,1,4}, {17,0,9,0,0}, {0,0,12,0,15}, {0,0,9,0,14}, {19,5,4,0,9}, {1,3,1,1,11}, {10,3,10,0,13},
  {18,5,6,0,9}, {2,4,12,1,4}, {3,0,14,1,12}, {3,0,13,0,3}, {2,0,15,1,0}, {2,0,1,1,3}, {0,1,12,0,0},
  {3,3,16,1,0}, {1,3,3,0,10}, {0,2,4,0,0}, {5,0,16,0,0}, {20,4,8,0,0}, {9,2,12,0,0}, {1,0,16,1,6}, {13,4,4,0,0} };

/* ---------- outline builders (face units) ---------- */
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static float ang(int i) { return PI_F + 2 * PI_F * i / FACE_N; }              /* starts left, goes over the top */
static float there_back(int i) { return i <= FACE_N / 2 ? i / (FACE_N / 2.f) : (FACE_N - i) / (FACE_N / 2.f); }
static void ell(floop *l, float cx, float cy, float rx, float ry, int col) {
  l->col = (uint8_t)col; for (int i = 0; i < FACE_N; i++) { l->p[i][0] = cx + rx * cosf(ang(i)); l->p[i][1] = cy + ry * sinf(ang(i)); } }
static void none(floop *l, float x, float y, int col) { ell(l, x, y, 0, 0, col); }
static void curve(floop *l, float x0, float y0, float x1, float y1, float bend, int col) {  /* bend>0 sags down */
  l->col = (uint8_t)col; for (int i = 0; i < FACE_N; i++) { float u = there_back(i), k = 1 - (2 * u - 1) * (2 * u - 1);
    l->p[i][0] = x0 + (x1 - x0) * u; l->p[i][1] = y0 + (y1 - y0) * u + bend * k; } }
static void path(floop *l, const float (*v)[2], int n, int col) {              /* open polyline, out and back */
  l->col = (uint8_t)col; for (int i = 0; i < FACE_N; i++) { float u = there_back(i) * (n - 1); int k = (int)u; if (k > n - 2) k = n - 2; float f = u - k;
    l->p[i][0] = v[k][0] + (v[k+1][0] - v[k][0]) * f; l->p[i][1] = v[k][1] + (v[k+1][1] - v[k][1]) * f; } }
static void radial(floop *l, float cx, float cy, float r, int kind, int col) {
  l->col = (uint8_t)col;
  for (int i = 0; i < FACE_N; i++) {
    float a = ang(i), x = cosf(a), y = sinf(a), k = r;
    if (kind == 0) { float c = cosf(2 * a); k = r * (0.22f + 0.78f * powf(fabsf(c), 6)); }          /* 4-point sparkle */
    else if (kind == 1) { float c = sinf(2 * a); k = r * (0.2f + 0.8f * powf(fabsf(c), 5)); }       /* X */
    else { float t = a - 1.5f * PI_F; float hx = 16 * powf(sinf(t), 3), hy = -(13 * cosf(t) - 5 * cosf(2*t) - 2 * cosf(3*t) - cosf(4*t));
      l->p[i][0] = cx + hx * r / 16; l->p[i][1] = cy + (hy - 1) * r / 15; continue; }
    l->p[i][0] = cx + x * k; l->p[i][1] = cy + y * k;
  }
}
/* circle cut flat above `lid` (half closed eyes, D-shaped mouths) */
static void cut(floop *l, float cx, float cy, float rx, float ry, float lid, int col) {
  ell(l, cx, cy, rx, ry, col); for (int i = 0; i < FACE_N; i++) if (l->p[i][1] < cy + lid) l->p[i][1] = cy + lid; }

static void build_eye(floop e[4], int type, int s, float t, float gx, float gy) {
  float x = s * 8.f, y = 0;
  for (int i = 1; i < 4; i++) none(&e[i], x, y, i == 1 ? MID : PAP);
  if (type == 11) type = s < 0 ? 0 : 4;                                        /* wink */
  x += gx * 1.2f; y += gy * 0.8f;
  switch (type) {
  case 0: ell(&e[0], x, y, 3.2f, 3.4f, INK); ell(&e[2], x - 1 + gx * .4f, y - 1.2f, .9f, 1.2f, PAP); break;
  case 1: ell(&e[0], x, y, 4, 4.3f, INK); ell(&e[1], x, y + 1.4f, 2.6f, 2.2f, MID); ell(&e[2], x - 1.4f + gx * .4f, y - 1.6f, 1.3f, 1.4f, PAP);
    ell(&e[3], x + 1.6f, y + 1.8f, .7f, .7f, PAP); break;
  case 2: { float yy = sinf(t * 9) * .3f; curve(&e[0], s*8.f - 3.4f, 1.2f + yy, s*8.f + 3.4f, 1.2f + yy, -4.2f, INK); } break;
  case 3: curve(&e[0], s*8.f - 3.4f, -.4f, s*8.f + 3.4f, -.4f, 2.6f, INK); break;
  case 4: { float v[3][2] = {{s*8.f + s*3.f, -3}, {s*8.f - s*2.5f, 0}, {s*8.f + s*3.f, 3}}; path(&e[0], (const float (*)[2])v, 3, INK); } break;
  case 5: { float v[25][2]; for (int i = 0; i < 25; i++) { float r = i * .2f, a = i * .52f + t * 7 * s; v[i][0] = s*8.f + r * cosf(a); v[i][1] = r * sinf(a); }
      path(&e[0], (const float (*)[2])v, 25, INK); } break;
  case 6: { float beat = 1 + .14f * powf(fmaxf(0, sinf(t * 7)), 4); radial(&e[0], x, y, 4.2f * beat, 2, INK); ell(&e[2], x - 1.7f, y - 1.4f, .8f, .8f, PAP); } break;
  case 7: { float k = 1 + .15f * sinf(t * 8 + s); radial(&e[0], x, y, 5.2f * k, 0, INK); ell(&e[1], x, y, 1.6f, 1.6f, INK); } break;
  case 8: radial(&e[0], s*8.f, 0, 4.6f, 1, INK); break;
  case 9: cut(&e[0], x, y - .4f, 3.6f, 3.6f, .4f, INK); curve(&e[1], s*8.f - 4.4f, -.6f, s*8.f + 4.4f, -.6f, 0, INK); ell(&e[2], x - 1.2f, y + 1.2f, .6f, .6f, PAP); break;
  case 10: ell(&e[0], x, y, 4.4f, 4.4f, INK); ell(&e[1], x, y, 3, 3, PAP); ell(&e[2], x + .3f * sinf(t * 31), y, 1.1f, 1.1f, INK); break;
  case 12: cut(&e[0], s*8.f, -.2f, 4.2f, 1.6f, 0, INK); break;
  case 13: ell(&e[0], x, y, 1.3f, 1.3f, INK); break;
  case 14: { float v[9][2] = {{-4.2f,-1.6f},{-2.8f,-3},{-1.6f,-3},{-2.8f,3.2f},{-1.6f,-3},{1.8f,-3},{1.8f,2.6f},{1.8f,-3},{4.2f,-3}};
      for (int i = 0; i < 9; i++) v[i][0] += s * 8; path(&e[0], (const float (*)[2])v, 9, INK); } break;
  case 15: { float v[9][2] = {{-3,0},{3.2f,0},{2.4f,-2.6f},{-.4f,-3.4f},{-3,-1.4f},{-3,1.2f},{-1,3.2f},{1.4f,3.2f},{3.2f,1.8f}};
      for (int i = 0; i < 9; i++) v[i][0] += s * 8; path(&e[0], (const float (*)[2])v, 9, INK); } break;
  case 16: ell(&e[0], s*8.f, 0, 3.8f, 3, INK); ell(&e[1], s*8.f, 0, 2.5f, 1.8f, PAP); curve(&e[2], s*8.f + .8f, -4.8f, s*8.f - .8f, 4.8f, 0, INK); break;
  case 17: { float v[9][2] = {{2.6f,-3.8f},{1.2f,-4.6f},{.2f,-3.2f},{0,-1.4f},{0,0},{0,1.4f},{-.2f,3.2f},{-1.2f,4.6f},{-2.6f,3.8f}};
      for (int i = 0; i < 9; i++) v[i][0] += s * 8; path(&e[0], (const float (*)[2])v, 9, INK); } break;
  case 18: ell(&e[0], x, y, s < 0 ? 3.4f : 1.8f, s < 0 ? 3.6f : 1.9f, INK); ell(&e[2], x - .8f, y - .8f, .7f, .8f, PAP); break;
  case 19: if (s < 0) { ell(&e[0], x + .8f, y - .8f, 3, 3.2f, INK); ell(&e[2], x + .2f, y - 1.8f, .9f, 1, PAP); }
      else cut(&e[0], x + .8f, y - .8f, 3.2f, 3.2f, .2f, INK); break;
  case 20: { float k = fmodf(t * 1.4f + (s > 0 ? .5f : 0), 1); ell(&e[0], x, y, 4, 4, INK); ell(&e[1], x, y, 2.6f, 2.6f, PAP);
      ell(&e[2], x, y, .5f + 1.6f * k, .5f + 1.6f * k, INK); } break;
  }
}
static void build_brow(floop *l, int type, int s) {
  float x = s * 8.f, y = -6.5f, o = x + s * 4.f, in = x - s * 3.f;
  switch (type) {
  case 1: curve(l, o, y - 1.8f, in, y + 1.2f, 0, INK); break;
  case 2: curve(l, o, y + .8f, in, y - 1.2f, 0, INK); break;
  case 3: curve(l, x - 3, y - .5f, x + 3, y - .5f, -2.2f, INK); break;
  case 4: curve(l, x - 3, y, x + 3, y, 0, INK); break;
  case 5: if (s < 0) curve(l, x - 3, y + .4f, x + 3, y + .4f, 0, INK); else curve(l, x - 3, y - 1, x + 3, y - 2, -1.6f, INK); break;
  default: none(l, x, y, INK); break;
  }
}
static void build_mouth(floop m[4], int type, float t) {
  for (int i = 0; i < 4; i++) none(&m[i], 0, 7.5f, i == 1 ? MID : i == 2 ? PAP : INK);
  switch (type) {
  case 0: curve(&m[0], -4, 6.8f, 4, 6.8f, 2.6f, INK); break;
  case 1: { float o = 1 + .1f * sinf(t * 9); cut(&m[0], 0, 6, 4.6f, 4.6f * o, 0, INK); cut(&m[1], 0, 8.6f, 2.8f, 1.8f * o, -.4f, MID); } break;
  case 2: { float v[9][2] = {{-4.5f,6},{-3.6f,7.8f},{-2,8.2f},{-.6f,7.2f},{0,6},{.6f,7.2f},{2,8.2f},{3.6f,7.8f},{4.5f,6}}; path(&m[0], (const float (*)[2])v, 9, INK); } break;
  case 3: ell(&m[0], 0, 7.6f, 2.2f, 2.4f, INK); ell(&m[1], 0, 7.6f, 1.1f, 1.3f, PAP); break;
  case 4: curve(&m[0], -3.5f, 7.5f, 3.5f, 7.5f, 0, INK); break;
  case 5: curve(&m[0], -3.8f, 8.6f, 3.8f, 8.6f, -2.6f, INK); break;
  case 6: { float v[7][2]; for (int i = 0; i < 7; i++) { v[i][0] = -6 + 2 * i; v[i][1] = 7.4f + ((i & 1) ? -1 : 1) * .9f * cosf(t * 6); } path(&m[0], (const float (*)[2])v, 7, INK); } break;
  case 7: curve(&m[0], -4, 6.4f, 4, 6.4f, 2.4f, INK); ell(&m[1], 1.4f, 9.2f + .4f * sinf(t * 8), 1.8f, 2.4f, MID); curve(&m[3], 1.4f, 8, 1.4f, 10, 0, INK); break;
  case 8: ell(&m[0], 0, 7.5f, 5.6f, 3.4f, INK); ell(&m[2], 0, 7.5f, 4.4f, 2.2f, PAP); curve(&m[3], -4.6f, 7.5f, 4.6f, 7.5f, 0, INK); break;
  case 9: { float v[3][2] = {{-3.5f,7.8f},{2,7.6f},{4.5f,5.4f}}; path(&m[0], (const float (*)[2])v, 3, INK); } break;
  case 10: { float o = 1 + .12f * sinf(t * 17); ell(&m[0], 0, 8.4f, 4.6f, 3.8f * o, INK); ell(&m[1], 0, 10.2f, 2.6f, 1.6f * o, MID); } break;
  case 11: curve(&m[0], -4, 6.6f, 4, 6.6f, 1.8f, INK); { float v[3][2] = {{.8f,8},{2,10.8f},{3,7.8f}}; path(&m[2], (const float (*)[2])v, 3, INK); } break;
  case 12: cut(&m[0], 0, 6.2f, 6, 4.2f, 0, INK); cut(&m[2], 0, 6.2f, 4.8f, 2.2f, .7f, PAP); break;
  case 13: { float o = powf(fmaxf(0, sinf(t * 1.6f)), .5f); ell(&m[0], 0, 8, 1.5f + 2.6f * o, .8f + 3.6f * o, INK); ell(&m[1], 0, 9.6f, 2 * o, 1.4f * o, MID); } break;
  case 14: ell(&m[0], 3, 7.8f, 1.7f, 1.7f, INK); ell(&m[1], 3, 7.8f, .7f, .7f, PAP); break;
  case 15: { float o = fabsf(sinf(t * 8)); cut(&m[0], 0, 6.8f, 4, .6f + 3.6f * o, 0, INK); cut(&m[1], 0, 8, 2.2f, 1.6f * o, 0, MID); } break;
  case 16: curve(&m[0], -2.2f, 7.2f, 2.2f, 7.2f, 1.3f, INK); break;
  }
}
static void build(fpose *p, int mood, float t, float gx, float gy) {
  const uint8_t *d = MOOD[mood];
  for (int i = 0; i < 2; i++) { int s = i ? 1 : -1; build_eye(p->eye[i], d[0], s, t, gx, gy); build_brow(&p->brow[i], d[1], s); }
  build_mouth(p->mouth, d[2], t);
  p->blush = d[3] == 1; p->hatch = d[3] == 2;
  for (int i = 0; i < FACE_EXTRAS; i++) p->extra[i] = d[4] == i && i;
  p->canblink = d[0] == 0 || d[0] == 1 || d[0] == 9 || d[0] == 10 || d[0] == 11 || d[0] == 13 || d[0] == 18 || d[0] == 19;
}

/* ---------- morphing ---------- */
static float mixf(float a, float b, float k) { return a + (b - a) * k; }
static void mix_loop(floop *o, const floop *a, const floop *b, float k) {
  o->col = k < .5f ? a->col : b->col; for (int i = 0; i < FACE_N; i++) { o->p[i][0] = mixf(a->p[i][0], b->p[i][0], k); o->p[i][1] = mixf(a->p[i][1], b->p[i][1], k); } }
static void mix_pose(fpose *o, const fpose *a, const fpose *b, float k) {
  float c = clampf(k, 0, 1);
  for (int i = 0; i < 2; i++) { for (int j = 0; j < 4; j++) mix_loop(&o->eye[i][j], &a->eye[i][j], &b->eye[i][j], k); mix_loop(&o->brow[i], &a->brow[i], &b->brow[i], k); }
  for (int j = 0; j < 4; j++) mix_loop(&o->mouth[j], &a->mouth[j], &b->mouth[j], k);
  o->blush = mixf(a->blush, b->blush, c); o->hatch = mixf(a->hatch, b->hatch, c); o->canblink = mixf(a->canblink, b->canblink, c);
  for (int i = 0; i < FACE_EXTRAS; i++) o->extra[i] = mixf(a->extra[i], b->extra[i], c);
}

/* ---------- state ---------- */
static uint32_t rnd(face *f, uint32_t n) { f->rng = f->rng * 1103515245u + 12345u; return (f->rng >> 16) % n; }
static void compose(face *f) {
  fpose to; build(&to, f->mood, f->t / 1000.f, f->gx, f->gy);
  if (f->tr >= f->dur) { f->now = to; return; }
  float u = (float)f->tr / f->dur, k = u * u * (3 - 2 * u) + .16f * sinf(PI_F * u) * u * u;   /* smooth, slight overshoot */
  mix_pose(&f->now, &f->from, &to, k);
}
void face_init(face *f, int mood, uint32_t seed) {
  memset(f, 0, sizeof *f); f->mood = mood; f->rng = seed + 1; f->dur = TRANS_MS; f->tr = TRANS_MS; f->next_blink = 1400; f->next_gaze = 900; compose(f); }
void face_set(face *f, int mood) {
  if (mood < 0 || mood >= FM_COUNT || mood == f->mood) return;
  f->from = f->now; f->mood = mood; f->tr = 0; compose(f); }
void face_look(face *f, float x, float y) { f->hold_gaze = 1; f->tgx = clampf(x, -1, 1); f->tgy = clampf(y, -1, 1); }
void face_look_free(face *f) { f->hold_gaze = 0; }
void face_talk(face *f, int on) { f->talking = on; }
void face_tick(face *f, uint32_t ms) {
  f->t += ms; f->tr = f->tr + ms > f->dur ? f->dur : f->tr + ms;
  if (f->t >= f->next_blink) { f->blink_t = f->t; f->next_blink = f->t + (rnd(f, 6) == 0 ? 260 : 1800 + rnd(f, 2600)); }
  if (!f->hold_gaze && f->t >= f->next_gaze) {
    if (rnd(f, 2)) { f->tgx = ((int)rnd(f, 3) - 1); f->tgy = ((int)rnd(f, 3) - 1) * .6f; } else f->tgx = f->tgy = 0;
    f->next_gaze = f->t + 700 + rnd(f, 1800); }
  float a = clampf(ms / 90.f, 0, 1); f->gx = mixf(f->gx, f->tgx, a); f->gy = mixf(f->gy, f->tgy, a);
  compose(f);
}

/* ---------- rendering ---------- */
typedef struct { float cx, cy, sc; } view;
static void dot(int x, int y, int w, int c) { for (int a = 0; a < w; a++) for (int b = 0; b < w; b++) gfx_px(x + a - (w - 1) / 2, y + b - (w - 1) / 2, c); }
static void seg(int x0, int y0, int x1, int y1, int w, int c) {
  int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1, dy = -(y1 > y0 ? y1 - y0 : y0 - y1), sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) { dot(x0, y0, w, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } } }
/* fill (pixel centres inside) then outline. oy/sq: vertical squash around oy for blinking and talking */
static void draw_loop(const view *v, const floop *l, float oy, float sq, int stroke) {
  float X[FACE_N], Y[FACE_N], x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
  for (int i = 0; i < FACE_N; i++) { X[i] = v->cx + l->p[i][0] * v->sc; Y[i] = v->cy + (oy + (l->p[i][1] - oy) * sq) * v->sc;
    x0 = fminf(x0, X[i]); x1 = fmaxf(x1, X[i]); y0 = fminf(y0, Y[i]); y1 = fmaxf(y1, Y[i]); }
  if (x1 - x0 < .7f * v->sc && y1 - y0 < .7f * v->sc) return;
  for (int y = (int)floorf(y0); y <= (int)ceilf(y1); y++) {
    float xs[FACE_N], py = y + .01f; int n = 0;
    for (int i = 0; i < FACE_N; i++) { int j = (i + 1) % FACE_N; if ((Y[i] <= py) != (Y[j] <= py)) {
        float x = X[i] + (py - Y[i]) * (X[j] - X[i]) / (Y[j] - Y[i]); int k = n++; while (k && xs[k-1] > x) { xs[k] = xs[k-1]; k--; } xs[k] = x; } }
    for (int k = 0; k + 1 < n; k += 2) for (int x = (int)ceilf(xs[k]); x <= (int)floorf(xs[k+1]); x++) gfx_px(x, y, l->col);
  }
  if (!stroke) return;
  int w = v->sc >= 1.7f && stroke < 2 ? 2 : 1;
  for (int i = 0; i < FACE_N; i++) { int j = (i + 1) % FACE_N; seg((int)lroundf(X[i]), (int)lroundf(Y[i]), (int)lroundf(X[j]), (int)lroundf(Y[j]), w, l->col); }
}
static const int BAYER[16] = {0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
static void shape(const view *v, float ux, float uy, float r, int kind, int col, float sq) {  /* kind: -1 disc, else radial() */
  floop l; if (r <= .2f) return; if (kind < 0) ell(&l, ux, uy, r, r * sq, col); else radial(&l, ux, uy, r, kind, col); draw_loop(v, &l, uy, 1, 1); }
static void line_u(const view *v, float x0, float y0, float x1, float y1, int c) {
  seg((int)lroundf(v->cx + x0 * v->sc), (int)lroundf(v->cy + y0 * v->sc), (int)lroundf(v->cx + x1 * v->sc), (int)lroundf(v->cy + y1 * v->sc), v->sc >= 1.7f ? 2 : 1, c); }
static void draw_extras(const view *v, const fpose *p, float t) {
  float k;
  if ((k = p->extra[1]) > .05f) { float d = fmodf(t * 1.3f, 1) * 5; shape(v, 15.5f, -6 + d, 1.8f * k, -1, INK, 1); line_u(v, 15.5f, -9.5f + d + 3.5f * (1 - k), 15.5f, -6 + d, INK); }
  if ((k = p->extra[2]) > .05f) { float g = (.8f + .35f * fmaxf(0, sinf(t * 10))) * k, cx = -15, cy = -9;
    for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) { line_u(v, cx + sx*g, cy + sy*g, cx + sx*3*g, cy + sy*g, INK); line_u(v, cx + sx*g, cy + sy*g, cx + sx*g, cy + sy*3*g, INK); } }
  if ((k = p->extra[3]) > .05f) for (int s = -1; s <= 1; s += 2) { float h = 10 * k, x = s * 8.f; line_u(v, x - 1.8f, 3, x - 1.8f, 3 + h, INK); line_u(v, x + 1.8f, 3, x + 1.8f, 3 + h, INK);
      for (float y = fmodf(t * 14, 3); y < h; y += 3) line_u(v, x - .7f, 3 + y, x + .7f, 3 + y, MID); }
  if ((k = p->extra[4]) > .05f) { const float sp[3][2] = {{-14.5f,-7},{15,-9},{14,8}}; for (int i = 0; i < 3; i++) shape(v, sp[i][0], sp[i][1], (1.6f + 1.6f * fabsf(sinf(t * 4 + i * 2))) * k, 0, INK, 1); }
  if ((k = p->extra[5]) > .05f) for (int i = -4; i <= 4; i++) line_u(v, i * 3.f, -12, i * 3.f, -12 + (4 + (i * i * 7 % 5) + sinf(t * 3 + i)) * k * .75f, i & 1 ? MID : INK);
  if ((k = p->extra[6]) > .05f) for (int i = 0; i < 3; i++) { float u = fmodf(t * .55f + i / 3.f, 1); float x = (i == 1 ? -14.f : 13.f + i) + sinf(u * 7 + i), y = 6 - u * 17;
      shape(v, x, y, (1.4f + u * 1.6f) * k, 2, i == 1 ? MID : INK, 1); }
  if ((k = p->extra[7]) > .05f) for (int i = 0; i < 3; i++) { float u = fmodf(t * .6f + i / 3.f, 1), r = (1 + u * 1.8f) * k; floop l; ell(&l, 12 + sinf(u * 8) * 1.5f, 6 - u * 17, r, r, INK);
      for (int j = 0; j < FACE_N; j++) { int q = (j + 1) % FACE_N; line_u(v, l.p[j][0], l.p[j][1], l.p[q][0], l.p[q][1], INK); } }
  if ((k = p->extra[8]) > .05f) { float d = (2.5f + 1.5f * sinf(t * 3)) * k; line_u(v, 3.5f, 9, 3.5f, 9 + d, INK); shape(v, 3.5f, 9.5f + d, 1.1f * k, -1, MID, 1);
    for (int i = 0; i < 2; i++) { float u = fmodf(t * .4f + i / 2.f, 1), z = (1 + u) * k, x = 11 + u * 8, y = -2 - u * 10;
      line_u(v, x, y, x + 2*z, y, INK); line_u(v, x + 2*z, y, x, y + 2*z, INK); line_u(v, x, y + 2*z, x + 2*z, y + 2*z, INK); } }
  if ((k = p->extra[9]) > .05f) { float y = -8 + sinf(t * 4) * .8f, x = 15; const float q[6][2] = {{-2,-1.5f},{0,-3},{2,-1.5f},{2,0},{0,1.2f},{0,2.6f}};
      for (int i = 0; i < 5; i++) line_u(v, x + q[i][0]*k, y + q[i][1]*k, x + q[i+1][0]*k, y + q[i+1][1]*k, INK); shape(v, x, y + 5*k, .8f*k, -1, INK, 1); }
  if ((k = p->extra[10]) > .05f) { float y = -8 - fabsf(sinf(t * 6)); line_u(v, 15, y - 3*k, 15, y + 2*k, INK); shape(v, 15, y + 4.5f*k, .9f*k, -1, INK, 1); }
  if ((k = p->extra[11]) > .05f) { float x = 15, y = -8; shape(v, x, y, 2.6f*k, -1, MID, 1); line_u(v, x - 1.2f*k, y + 3.4f*k, x + 1.2f*k, y + 3.4f*k, INK);
      if (fmodf(t * 2, 1) < .7f) for (int i = 0; i < 5; i++) { float a = PI_F + i * PI_F / 4; line_u(v, x + cosf(a)*3.8f*k, y + sinf(a)*3.8f*k, x + cosf(a)*5.4f*k, y + sinf(a)*5.4f*k, INK); } }
  if ((k = p->extra[12]) > .05f) for (int i = 0; i < 2; i++) { float u = fmodf(t * .5f + i * .5f, 1), x = 12 + u * 6 + sinf(u * 9), y = 4 - u * 14;
      shape(v, x, y, 1.3f*k, -1, INK, .8f); line_u(v, x + 1.2f*k, y, x + 1.2f*k, y - 5*k, INK); line_u(v, x + 1.2f*k, y - 5*k, x + 3*k, y - 3.5f*k, INK); }
  if ((k = p->extra[13]) > .05f) { float g = fmodf(t * 1.6f, 1); for (int i = 0; i < 9; i++) { float a = PI_F + i * PI_F / 8, r = 8 + g * 4;
      line_u(v, cosf(a) * r * 1.5f * k, -3 + sinf(a) * r * k * .8f, cosf(a) * (r + 3) * 1.5f * k, -3 + sinf(a) * (r + 3) * k * .8f, i & 1 ? MID : INK); } }
  if ((k = p->extra[14]) > .05f) { float dy = -(1 - k) * 9; for (int s = -1; s <= 1; s += 2) { floop l; cut(&l, s*8.f, -1 + dy, 5.4f, 4.6f, -1.6f, INK); draw_loop(v, &l, 0, 1, 1);
        line_u(v, s*8 - 3, -1 + dy, s*8 - 1, -1.8f + dy, PAP); line_u(v, s*13, -2 + dy, s*15, -3 + dy, INK); }
      line_u(v, -3, -2.4f + dy, 3, -2.4f + dy, INK); }
  if ((k = p->extra[15]) > .05f) { for (int s = -1; s <= 1; s += 2) { floop l; ell(&l, s*8.f, 0, 5.8f*k, 5.6f*k, INK);
        for (int j = 0; j < FACE_N; j++) { int q = (j + 1) % FACE_N; line_u(v, l.p[j][0], l.p[j][1], l.p[q][0], l.p[q][1], INK); } }
      line_u(v, -2.2f*k, -.6f, 2.2f*k, -.6f, INK); if (fmodf(t * .7f, 1) < .12f) for (int s = -1; s <= 1; s += 2) line_u(v, s*8 - 3.5f, -1.5f, s*8 - 1, -4, PAP); }
}
void face_draw(const face *f, float cx, float cy, float scale) {
  const fpose *p = &f->now; float t = f->t / 1000.f, bx = 0, by = sinf(t * 2.1f) * .35f;   /* breathing */
  if (f->mood == FM_FURIOUS || f->mood == FM_PANIC) bx = ((f->t / 50) & 1) ? .45f : -.45f;
  else if (f->mood == FM_JOY) by = -fabsf(sinf(t * 7)) * .9f;
  else if (f->mood == FM_DIZZY) { bx = sinf(t * 3) * 1.4f; by = cosf(t * 3) * .5f; }
  else if (f->mood == FM_SLEEPY) by = sinf(t * 1.3f) * .9f;
  else if (f->mood == FM_CRYING) by = fabsf(sinf(t * 8)) * .5f;
  view v = { cx + bx * scale, cy + by * scale, scale };
  float blink = 1;
  uint32_t b = f->t - f->blink_t;
  if (f->blink_t && b < 160 && p->canblink > .5f) blink = fabsf((float)b - 80) / 80;
  float tsq = f->talking ? .35f + .65f * fabsf(sinf(t * 13) * sinf(t * 5.3f + 1)) * 1.5f : 1;
  for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 4; j++) draw_loop(&v, &p->eye[i][j], 0, blink, j == 0 && f->mood == FM_DIZZY ? 2 : j < 2 || p->eye[i][j].col == INK);
    draw_loop(&v, &p->brow[i], 0, 1, 1);
  }
  for (int j = 0; j < 4; j++) draw_loop(&v, &p->mouth[j], 7.5f, tsq, j != 2 || p->mouth[j].col == INK);
  for (int s = -1; s <= 1; s += 2) {
    if (p->blush > .05f) for (int y = (int)(v.cy + 3.5f * scale); y <= (int)(v.cy + 6 * scale); y++) for (int x = (int)(v.cx + (s * 12 - 2.8f) * scale); x <= (int)(v.cx + (s * 12 + 2.8f) * scale); x++)
      { float dx = (x - v.cx) / scale - s * 12, dy = (y - v.cy) / scale - 4.8f; if (dx*dx / 8 + dy*dy / 1.8f <= 1 && p->blush * 9 > BAYER[(y & 3) * 4 + (x & 3)]) gfx_px(x, y, MID); }
    if (p->hatch > .05f) for (int i = 0; i < 3; i++) line_u(&v, s * 11 + i - 1, 6, s * 11 + i + 1 * p->hatch, 6 - 3 * p->hatch, INK);
  }
  draw_extras(&v, p, t);
}
