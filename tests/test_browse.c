/* Tests for the shared list screen: number shortcuts, including two-digit rows. */
#include "../src/core.h"
#include "../src/browse.h"
#include <stdio.h>
static int fails, total;
static void C(int ok, const char *what) { total++; if (!ok) { fails++; printf("FAIL  %s\n", what); } }
int main(void) {
  int sel = 0, r;
  /* 7 rows: a digit opens that row at once */
  r = br_key(JK_5, 7, &sel); C(r == 1 && sel == 4, "5 of 7 opens row 5");
  r = br_key(JK_9, 7, &sel); C(r == 0 && sel == 4, "9 of 7 does nothing");
  /* 18 rows: 1 waits (could be 10-18), then 3 gives 13 */
  sel = 0; r = br_key(JK_1, 18, &sel); C(r == 0 && sel == 0, "1 of 18 waits and highlights row 1");
  r = br_key(JK_3, 18, &sel); C(r == 1 && sel == 12, "1 then 3 opens row 13");
  sel = 0; br_key(JK_1, 18, &sel); r = br_key(JK_0, 18, &sel); C(r == 1 && sel == 9, "1 then 0 opens row 10");
  sel = 0; br_key(JK_1, 18, &sel); r = br_key(JK_9, 18, &sel); C(r == 1 && sel == 8, "1 then 9 (19 > 18) opens row 9");
  sel = 0; r = br_key(JK_5, 18, &sel); C(r == 1 && sel == 4, "5 of 18 opens at once (50 > 18)");
  /* a pending first digit is forgotten after any other key */
  sel = 0; br_key(JK_1, 18, &sel); br_key(JK_DOWN, 18, &sel); r = br_key(JK_2, 18, &sel); C(r == 1 && sel == 1, "digit after DOWN starts fresh (row 2)");
  /* OK opens the highlighted row; the first digit already highlighted it */
  sel = 0; br_key(JK_1, 18, &sel); r = br_key(JK_OK, 18, &sel); C(r == 1 && sel == 0, "1 then OK opens row 1");
  /* a lone first digit opens its row after a pause; any other key cancels the wait */
  sel = 0; r = br_key(JK_1, 18, &sel); C(r == 0, "1 of 18 waits");
  C(br_tick(500) == 0, "no timeout after 0.5 s"); C(br_tick(500) == 1 && sel == 0, "timeout after 1 s opens row 1");
  C(br_tick(1000) == 0, "the timeout fires once");
  sel = 0; br_key(JK_1, 18, &sel); br_key(JK_DOWN, 18, &sel); C(br_tick(2000) == 0, "another key cancels the wait");
  /* wraparound */
  sel = 0; br_key(JK_UP, 18, &sel); C(sel == 17, "UP wraps to the last row");
  sel = 17; br_key(JK_DOWN, 18, &sel); C(sel == 0, "DOWN wraps to the first row");
  printf("%d/%d list tests passed\n", total - fails, total);
  return fails != 0;
}
