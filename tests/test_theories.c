/* Sanity checks on the Theories data: every picture draws something, nothing runs off the screen, every fact line fits. */
#include "../src/theories.h"
#include <stdio.h>
#include <string.h>

int main(void) {
  int total = 0, fails = 0, pics = 0;
#define CHECK(c, ...) do { total++; if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)
  CHECK(th_sets() == TH_SETS, "set count %d", th_sets());
  for (int s = 0; s < th_sets(); s++) {
    CHECK(th_count(s) > 0, "set %s is empty", th_set_name(s));
    for (int i = 0; i < th_count(s); i++) {
      const theory *t = th_get(s, i);
      CHECK(t->name && t->l1 && t->l2 && t->l3 && *t->name, "%s #%d has missing text", th_set_name(s), i + 1);
      CHECK(th_text_fits(t->l1) && th_text_fits(t->l2) && th_text_fits(t->l3), "%s: fact line too wide in '%s'", th_set_name(s), t->name);
      th_overflow = 0; th_art(s, i); pics++;
      int on = 0; for (int p = 0; p < JY_LCD_W * JY_LCD_H; p++) on += FB[p] != 0;
      CHECK(on > 150, "%s: picture '%s' is nearly blank (%d pixels)", th_set_name(s), t->name, on);
      CHECK(th_overflow == 0, "%s: picture '%s' has %d text overflow(s)", th_set_name(s), t->name, th_overflow);
      uint8_t a[sizeof FB]; memcpy(a, FB, sizeof a); th_art(s, i);          /* drawing twice gives the same picture */
      CHECK(!memcmp(a, FB, sizeof a), "%s: picture '%s' is not repeatable", th_set_name(s), t->name);
    }
  }
  printf("%d/%d theories tests passed (%d pictures)\n", total - fails, total, pics);
  return fails != 0;
}
