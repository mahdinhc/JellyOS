/* Patterns: fractals and maths wonders as full-screen pictures. The scenes come from src/scenes.c (tools/genscenes.py). */
#include "browse.h"
#include "scenes.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static const char *const GROUP[2] = { "fractal", "wonder" }, *const TITLE[2] = { "Fractals", "Maths Wonders" };
static int ids[2][40], count[2], sel[2], g, st, ctop, itop, label_ms, cached = -1;
static uint8_t SB[JY_LCD_W * JY_LCD_H];
enum { P_GROUPS, P_ITEMS, P_VIEW };

static void build(void) {
  static int done; if (done) return; done = 1;
  for (int k = 0; k < 2; k++) for (int i = 0; i < NSCENES; i++) if (!strcmp(SCENES[i].group, GROUP[k]) && count[k] < 40) ids[k][count[k]++] = i;
}
static const char *pretty(int id) {   /* "07_lorenz" -> "Lorenz" */
  static char o[32]; const char *n = SCENES[id].name + 3; int k = 0, up = 1;
  for (; *n && k < 30; n++) { if (*n == '_') { o[k++] = ' '; up = 1; } else { o[k++] = up ? (char)toupper((unsigned char)*n) : *n; up = 0; } }
  o[k] = 0; return o;
}
static const char *group_name(int i) { return TITLE[i]; }
static const char *item_name(int i) { return pretty(ids[g][i]); }
static void show(void) { st = P_VIEW; label_ms = 2500; cached = -1; }
static void tick(uint32_t ms) {
  if (label_ms > 0) label_ms -= (int)ms;
  if (br_tick(ms)) { if (st == P_GROUPS) { st = P_ITEMS; itop = 0; } else if (st == P_ITEMS) show(); }
}
static void enter(void) { build(); g_xtick = tick; st = P_GROUPS; }
static void key(int k) {
  int up = k == JK_BACK || k == JK_AC;
  if (st == P_GROUPS) { if (br_key(k, 2, &g)) { st = P_ITEMS; itop = 0; } }
  else if (st == P_ITEMS) { if (up) st = P_GROUPS; else if (br_key(k, count[g], &sel[g])) show(); }
  else {
    if (up) st = P_ITEMS;
    else if (k == JK_UP || k == JK_LEFT) { sel[g] = (sel[g] + count[g] - 1) % count[g]; show(); }
    else if (k == JK_DOWN || k == JK_RIGHT) { sel[g] = (sel[g] + 1) % count[g]; show(); }
    else if (k == JK_OK || k == JK_EXE) show();
  }
}
static void draw(void) {
  if (st == P_GROUPS) { g_xtitle = "Patterns"; br_draw(group_name, 2, g, &ctop); return; }
  if (st == P_ITEMS) { g_xtitle = TITLE[g]; br_draw(item_name, count[g], sel[g], &itop); return; }
  int id = ids[g][sel[g]];
  g_fullscreen = 1;
  if (cached != id) { gfx_clear(); gfx_noclip(); SCENES[id].fn(SCENES[id].arg); memcpy(SB, FB, sizeof SB); cached = id; }
  memcpy(FB, SB, sizeof SB);
  if (label_ms > 0) { char b[48]; snprintf(b, sizeof b, " %d/%d %s ", sel[g] + 1, count[g], pretty(id)); int w = gfx_text_w(&jy_fontS, b); gfx_fill(0, 57, w + 1, 7, 2); gfx_text(&jy_fontS, 1, 56, b, 0); }
}
const appvt app_patt = { enter, key, draw, NULL, NULL, NULL };
