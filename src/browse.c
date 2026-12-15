#include "browse.h"
#include <stdio.h>

void br_draw(br_name name, int n, int sel, int *top) {
  if (sel < *top) *top = sel;
  if (sel >= *top + 4) *top = sel - 3;
  if (*top > n - 4) *top = n > 4 ? n - 4 : 0;
  for (int r = 0; r < 4 && *top + r < n; r++) {
    int i = *top + r, y = 8 + r * 14;
    char num[8] = "";
    if (i < 9) snprintf(num, sizeof num, "%d:", i + 1);
    gfx_text(&jy_fontL, 3, y, num, 2);
    gfx_text(&jy_fontL, 23, y, name(i), 2);
    if (i == sel) gfx_invert(1, y, 183, 14);
  }
  if (n > 4) { int h = 56 * 4 / n, y = 8 + (56 - h) * *top / (n - 4); gfx_fill(189, 8, 1, 56, 1); gfx_fill(188, y, 3, h, 2); }
}

int br_key(int key, int n, int *sel) {
  static const int DIGIT[9] = { JK_1, JK_2, JK_3, JK_4, JK_5, JK_6, JK_7, JK_8, JK_9 };
  if (key == JK_UP) *sel = (*sel + n - 1) % n;
  else if (key == JK_DOWN) *sel = (*sel + 1) % n;
  else if (key == JK_OK || key == JK_EXE) return 1;
  else for (int i = 0; i < 9 && i < n; i++) if (key == DIGIT[i]) { *sel = i; return 1; }
  return 0;
}
