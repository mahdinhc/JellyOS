#include "browse.h"
#include <stdio.h>

void br_draw(br_name name, int n, int sel, int *top) {
  if (sel < *top) *top = sel;
  if (sel >= *top + 4) *top = sel - 3;
  if (*top > n - 4) *top = n > 4 ? n - 4 : 0;
  for (int r = 0; r < 4 && *top + r < n; r++) {
    int i = *top + r, y = 8 + r * 14;
    char num[8]; snprintf(num, sizeof num, "%d:", i + 1);
    gfx_text(&jy_fontL, 3, y, num, 2);
    gfx_text(&jy_fontL, 23, y, name(i), 2);
    if (i == sel) gfx_invert(1, y, 183, 14);
  }
  if (n > 4) { int h = 56 * 4 / n, y = 8 + (56 - h) * *top / (n - 4); gfx_fill(189, 8, 1, 56, 1); gfx_fill(188, y, 3, h, 2); }
}

/* Up/Down move, OK/EXE opens. A digit jumps to that row; with 10 or more rows a second digit picks 10, 11, 12...
   (the first digit highlights its row, so OK still opens it). */
static int pend, pend_ms;
int br_key(int key, int n, int *sel) {
  static const int DIGIT[10] = { JK_0, JK_1, JK_2, JK_3, JK_4, JK_5, JK_6, JK_7, JK_8, JK_9 };
  int first = pend; pend = 0; pend_ms = 0;
  if (key == JK_UP) *sel = (*sel + n - 1) % n;
  else if (key == JK_DOWN) *sel = (*sel + 1) % n;
  else if (key == JK_OK || key == JK_EXE) return 1;
  else for (int d = 0; d < 10; d++) if (key == DIGIT[d]) {
    if (first && first * 10 + d >= 1 && first * 10 + d <= n) { *sel = first * 10 + d - 1; return 1; }
    if (d >= 1 && d <= n) {
      *sel = d - 1;
      if (d * 10 <= n) { pend = d; pend_ms = 0; return 0; }                  /* could be the start of 10..n: wait for the next digit */
      return 1;
    }
  }
  return 0;
}

/* Call from the app's tick. A lone first digit (such as 1 in a list of 20) opens its row after a short pause,
   like a phone keypad; returns 1 when that happens, and the highlighted row is the one to open. */
int br_tick(unsigned ms) {
  if (!pend) return 0;
  pend_ms += (int)ms;
  if (pend_ms < 900) return 0;
  pend = 0; pend_ms = 0; return 1;
}
