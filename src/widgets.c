/* Form + result-view widgets. */
#include "core.h"
#include <stdio.h>

void form_init(form *f, int n, const char *const *labels) {
  f->n = n; f->sel = f->top = 0; cs_init(&f->in, 0);
  for (int i = 0; i < n; i++) { f->label[i] = labels[i]; f->val[i] = 0; f->has[i] = 0; }
}
static void commit(form *f) {
  jv v; int ep;
  if (!f->in.ed.n) return;
  if (jy_eval_toks(f->in.ed.t, f->in.ed.n, &v, &ep, 0) || v.t != V_REAL) { ui_error(E_SYNTAX, ep); return; }
  f->val[f->sel] = v.x; f->has[f->sel] = 1; ed_clear(&f->in.ed); f->in.shown = 0;
}
int form_key(form *f, int key) {
  switch (key) {
    case JK_UP: if (f->in.ed.n) commit(f); if (f->sel > 0) f->sel--; return 0;
    case JK_DOWN: if (f->in.ed.n) commit(f); if (f->sel + 1 < f->n) f->sel++; return 0;
    case JK_EXE: case JK_OK: {
      if (f->in.ed.n) { int e = 0; jv v; int ep; e = jy_eval_toks(f->in.ed.t, f->in.ed.n, &v, &ep, 0); if (e || v.t != V_REAL) { ui_error(e ? e : E_SYNTAX, ep); return 0; } f->val[f->sel] = v.x; f->has[f->sel] = 1; ed_clear(&f->in.ed); }
      if (f->sel + 1 < f->n) { f->sel++; return 0; } return 1; }
    case JK_AC: ed_clear(&f->in.ed); return 0;
    default: break;
  }
  f->in.shown = 0; if (key == JK_LEFT || key == JK_RIGHT) { if (f->in.ed.n) cs_key(&f->in, key); return 0; }
  g_cs = &f->in; cs_key(&f->in, key); return 0;
}
void form_draw(form *f) {
  if (f->sel < f->top) f->top = f->sel; if (f->sel >= f->top + 4) f->top = f->sel - 3;
  for (int r = 0; r < 4; r++) {
    int i = f->top + r; if (i >= f->n) break; int y = 8 + r * 14;
    int x = gfx_text(&jy_fontL, 2, y, f->label[i], 2); x = gfx_text(&jy_fontL, x + 2, y, "=", 2);
    if (i == f->sel && f->in.ed.n) { ed_draw(&f->in.ed, x + 4, y + 11, 0, 188 - x - 4, 1); }
    else { tok t[48]; jv v; jv_nice(&v, f->val[i]); if (!f->has[i] && f->val[i] == 0) { gfx_text_r(&jy_fontL, 186, y, "0", 2); } else { int k = fmt_value(&v, t, 48, RM_STD); draw_toks_right(t, k, 186, y + 11, 0); } }
    if (i == f->sel && !f->in.ed.n) gfx_invert(0, y, 188, 14);
  }
}
void rv_clear(resview *r) { r->n = 0; r->sel = 0; }
void rv_add_value(resview *r, const char *label, const jv *v) {
  if (r->n >= 12) return; tline *l = &r->l[r->n++]; snprintf(l->label, sizeof l->label, "%s", label); l->n = fmt_value(v, l->t, 56, RM_STD); if (l->n > 56) l->n = 56;
}
void rv_add_text(resview *r, const char *label, const char *text) {
  if (r->n >= 12) return; tline *l = &r->l[r->n++]; snprintf(l->label, sizeof l->label, "%s", label); l->n = 0;
  for (const char *p = text; *p && l->n < 55;) { int c = utf8_next(&p); l->t[l->n++] = c == '-' ? TK_SUB : c == '<' ? TK_LT : c == '>' ? TK_GT : (tok)c; }
}
void rv_draw(resview *r) {
  if (!r->n) return; tline *l = &r->l[r->sel];
  gfx_text(&jy_fontL, 2, 9, l->label, 2);
  int a, d, w = lay_measure(l->t, l->n, 0, &a, &d); int size = 0; if (w > 184) size = 1;
  w = lay_measure(l->t, l->n, size, &a, &d);
  lay_draw(l->t, l->n, 188 - w, 63 - d - 3, size, -1, NULL, 0);
  if (r->n > 1) { char b[12]; snprintf(b, sizeof b, "%d/%d", r->sel + 1, r->n); gfx_text_r(&jy_fontS, 150, 10, b, 2); }
  if (r->sel > 0) gfx_tri(180, 10, 0, 3, 2); if (r->sel + 1 < r->n) gfx_tri(180, 20, 1, 3, 2);
}
bool rv_key(resview *r, int key) {
  if (key == JK_UP && r->sel > 0) { r->sel--; return true; } if (key == JK_DOWN && r->sel + 1 < r->n) { r->sel++; return true; } return false;
}

void rv_add_toks(resview *r, const char *label, const tok *t, int n) {
  if (r->n >= 12) return; tline *l = &r->l[r->n++]; snprintf(l->label, sizeof l->label, "%s", label); l->n = n > 56 ? 56 : n; memcpy(l->t, t, l->n * sizeof(tok));
}
/* like form_draw, but shows values as plain decimals */
void form_draw_dec(form *f) {
  if (f->sel < f->top) f->top = f->sel; if (f->sel >= f->top + 4) f->top = f->sel - 3;
  for (int r = 0; r < 4; r++) { int i = f->top + r; if (i >= f->n) break; int y = 8 + r * 14;
    int x = gfx_text(&jy_fontL, 2, y, f->label[i], 2); x = gfx_text(&jy_fontL, x + 2, y, "=", 2);
    if (i == f->sel && f->in.ed.n) ed_draw(&f->in.ed, x + 4, y + 11, 0, 188 - x - 4, 1);
    else { char b[32]; snprintf(b, sizeof b, "%.10g", f->val[i]); gfx_text_r(&jy_fontL, 186, y, b, 2); }
    if (i == f->sel && !f->in.ed.n) gfx_invert(0, y, 188, 14); }
}
