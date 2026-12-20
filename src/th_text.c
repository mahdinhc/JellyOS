/* Theories: fact-line text with symbol fallbacks (shares the glyph bitmaps used inside the pictures). */
#include "th_lib.h"

int th_overflow;
void th_text(int x, int y, const char *s) {
  const jy_font *f = TW(F, s) <= 184 ? F : s_;
  if (f != F) y += 1;                 /* small font sits one row lower to keep the same baseline */
  TC = 2; run(f, x, y, s, 1);
}
int th_text_fits(const char *s) { return TW(s_, s) <= 184; }
