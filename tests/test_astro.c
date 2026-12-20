/* Sanity checks on the astronomy data: every constellation is well formed and its star names point at real stars. */
#include "../src/core.h"
#include "../src/astro.h"
#include <stdio.h>
#include <string.h>
static int fails, total;
static void C(int ok, const char *what, int a) { total++; if (!ok) { fails++; printf("FAIL  %s (%d)\n", what, a); } }
int main(void) {
  for (int c = 0; c < NCON; c++) {
    int n = con_count(c); const char *ln = con_lines(c);
    C(n >= 2 && n <= 16, "star count 2..16 (the drawing buffers hold 16)", c);
    C(ln && strlen(ln) % 2 == 0 && strlen(ln) >= 2, "line string is whole pairs", c);
    for (int i = 0; ln && ln[i]; i++) C(ln[i] >= 'a' && ln[i] < 'a' + n, "line letter names an existing star", c * 100 + i);
    for (int i = 0; i < n; i++) { double ra, dec, mag; con_star(c, i, &ra, &dec, &mag); C(ra >= 0 && ra < 24 && dec >= -90 && dec <= 90 && mag > -2 && mag < 6, "star position and magnitude sane", c * 100 + i); }
    int st; const char *nm; int k = 0;
    for (; con_names(c, k, &st, &nm); k++) { C(st >= 0 && st < n, "named star exists", c * 100 + k); C(nm && strlen(nm) > 2 && strlen(nm) < 20, "name length", c * 100 + k); }
    C(k >= 1, "every constellation names at least one star", c);
  }
  int st; const char *nm, *want = "Shaula"; int found = 0;
  for (int k = 0; con_names(10, k, &st, &nm); k++) if (!strcmp(nm, want)) found = 1;
  C(found, "Scorpius names Shaula", 10);
  printf("%d/%d astronomy data tests passed\n", total - fails, total);
  return fails != 0;
}
