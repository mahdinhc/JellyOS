/* Token-stream expression editor with natural-display templates. */
#include "core.h"

void ed_clear(editor *e) { e->n = 0; e->cur = 0; e->scroll = 0; }
bool ed_insert(editor *e, tok t) {
  if (e->n >= TK_MAXLEN - 2) return false;
  if (e->ovr && e->cur < e->n && !TK_IS_OPEN(e->t[e->cur]) && e->t[e->cur] != TK_SLOT && e->t[e->cur] != TK_CLOSE) { e->t[e->cur++] = t; return true; }
  memmove(&e->t[e->cur + 1], &e->t[e->cur], (e->n - e->cur) * sizeof(tok)); e->t[e->cur++] = t; e->n++; return true;
}
bool ed_insert_seq(editor *e, const tok *t, int n) { for (int i = 0; i < n; i++) if (!ed_insert(e, t[i])) return false; return true; }
static int tpl_slots(tok t) {
  switch (t) { case TK_MIXED: case TK_INTO: case TK_SUMO: return 3; case TK_FRAC: case TK_NROOTO: case TK_DDXO: case TK_LOGABO: return 2; default: return 1; }
}
bool ed_template(editor *e, tok open, int slots) {
  if (slots <= 0) slots = tpl_slots(open);
  if (e->n + slots + 2 >= TK_MAXLEN) return false;
  /* wrap a preceding number into the first slot of a fraction/power-less template? keep simple: empty template */
  int ins = e->ovr; e->ovr = 0;
  ed_insert(e, open); int c = e->cur;
  for (int i = 1; i < slots; i++) ed_insert(e, TK_SLOT);
  ed_insert(e, TK_CLOSE); e->cur = c; e->ovr = ins; return true;
}
void ed_set_toks(editor *e, const tok *t, int n) { memcpy(e->t, t, n * sizeof(tok)); e->n = n; e->cur = n; e->scroll = 0; }
static int find_close(editor *e, int open) { int d = 0; for (int k = open; k < e->n; k++) { if (TK_IS_OPEN(e->t[k])) d++; else if (e->t[k] == TK_CLOSE && --d == 0) return k; } return e->n - 1; }
static int find_open(editor *e, int close) { int d = 0; for (int k = close; k >= 0; k--) { if (e->t[k] == TK_CLOSE) d++; else if (TK_IS_OPEN(e->t[k]) && --d == 0) return k; } return 0; }
void ed_del(editor *e) {
  if (e->cur <= 0) return;
  tok t = e->t[e->cur - 1];
  if (t == TK_CLOSE || t == TK_SLOT) { e->cur--; return; }
  if (TK_IS_OPEN(t)) {
    int o = e->cur - 1, c = find_close(e, o); bool empty = true;
    for (int k = o + 1; k < c; k++) if (e->t[k] != TK_SLOT) empty = false;
    if (!empty) { e->cur = o; return; }
    memmove(&e->t[o], &e->t[c + 1], (e->n - c - 1) * sizeof(tok)); e->n -= c - o + 1; e->cur = o; return;
  }
  memmove(&e->t[e->cur - 1], &e->t[e->cur], (e->n - e->cur) * sizeof(tok)); e->n--; e->cur--;
}
void ed_left(editor *e) { if (e->cur > 0) e->cur--; }
void ed_right(editor *e) { if (e->cur < e->n) e->cur++; }
void ed_updown(editor *e, int dir) {
  /* innermost template containing cursor: move to previous/next slot */
  int best_o = -1, best_c = -1; int stack[24], sp = 0;
  for (int i = 0; i < e->n; i++) {
    if (TK_IS_OPEN(e->t[i])) { if (sp < 24) stack[sp++] = i; }
    else if (e->t[i] == TK_CLOSE && sp) { int o = stack[--sp]; if (e->cur > o && e->cur <= i && (best_o < 0 || o > best_o)) { best_o = o; best_c = i; } }
  }
  if (best_o < 0) return;
  int starts[5], ns = 0; starts[ns++] = best_o + 1; int d = 0;
  for (int k = best_o; k <= best_c; k++) { if (TK_IS_OPEN(e->t[k])) d++; else if (e->t[k] == TK_CLOSE) d--; else if (e->t[k] == TK_SLOT && d == 1 && ns < 4) starts[ns++] = k + 1; }
  int cur = 0; for (int i = 0; i < ns; i++) if (e->cur >= starts[i]) cur = i;
  int nx = cur + dir; if (nx < 0 || nx >= ns) return;
  e->cur = starts[nx];
}
void ed_metrics(editor *e, int size, int *asc, int *desc, int *w) {
  int a = 0, d = 0; int ww = lay_measure(e->t, e->n, size, &a, &d);
  if (e->n == 0) { const jy_font *f = lay_font(size); a = f->base; d = f->h - f->base; }
  if (a < lay_font(size)->base) a = lay_font(size)->base; if (d < lay_font(size)->h - lay_font(size)->base) d = lay_font(size)->h - lay_font(size)->base;
  if (asc) *asc = a; if (desc) *desc = d; if (w) *w = ww;
}
int jy_ins_blink = 1;
int ed_draw(editor *e, int x, int ybase, int size, int maxw, int active) {
  int asc, desc, w; ed_metrics(e, size, &asc, &desc, &w);
  lcursor lc = { 0, 0, 0, 0 };
  /* first pass to learn the cursor x */
  gfx_clip(x, 0, x + maxw, JY_LCD_H);
  uint8_t keep[JY_LCD_W * JY_LCD_H]; memcpy(keep, FB, sizeof keep);
  lay_draw(e->t, e->n, 0, ybase, size, e->cur, &lc, 0); memcpy(FB, keep, sizeof keep);
  if (lay_full && lc.found) {   /* very tall expressions scroll vertically with the cursor */
    int dy = lc.cur_y + lc.cur_h - JY_LCD_H; if (dy > 0) ybase -= dy; else dy = 0;
    if (lc.cur_y - dy < 8) ybase += 8 - (lc.cur_y - dy);
  }
  int cx = lc.found ? lc.cur_x : w;
  if (cx - e->scroll > maxw - 8) e->scroll = cx - (maxw - 8);
  if (cx - e->scroll < 0) e->scroll = cx;
  if (e->scroll < 0) e->scroll = 0;
  if (w <= maxw - 2) e->scroll = 0;
  lay_draw(e->t, e->n, x - e->scroll, ybase, size, active ? e->cur : -1, &lc, 1);
  if (active && g_blink) {
    int px = x - e->scroll + (lc.found ? lc.cur_x : w);
    int top = lc.found ? lc.cur_y : ybase - asc, h = lc.found ? lc.cur_h : asc + desc;
    if (e->ovr) gfx_hline(px, px + 4, top + h - 2, 2); else gfx_vline(px, top + 1, top + h - 2, 2);
  }
  gfx_noclip();
  if (e->scroll > 0) gfx_tri(x - 1 < 0 ? 0 : x - 1, ybase - 3, 2, 3, 2);
  if (w - e->scroll > maxw) gfx_tri(x + maxw - 4, ybase - 3, 3, 3, 2);
  return w;
}
int gfx_text_r(const jy_font *f, int xr, int y, const char *s, int c) { return gfx_text(f, xr - gfx_text_w(f, s), y, s, c); }
