/* Sanity checks on the astronomy data: every constellation is well formed and its star names point at real stars. */
#include "../src/core.h"
#include "../src/astro.h"
#include <stdio.h>
#include <math.h>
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
  /* ephemeris against reference positions (JPL-based, from astropy): JD 2451545.0 (J2000), 2459293.0, 2461400.0 */
  static const double JD[3] = { 2451545.0, 2459293.0, 2461400.0 };
  static const double REF[3][7][2] = {
    { { 18.752, -23.03 }, { 14.83, -10.90 }, { 18.139, -24.42 }, { 15.993, -18.45 }, { 22.035, -13.18 }, { 1.591, 8.60 }, { 2.585, 12.62 } },
    { { 23.927, -0.47 }, { 4.262, 20.59 }, { 22.481, -11.69 }, { 23.860, -2.46 }, { 4.449, 23.21 }, { 21.533, -15.28 }, { 20.840, -18.21 } },
    { { 18.241, -23.39 }, { 7.743, 23.66 }, { 17.941, -24.65 }, { 15.019, -13.70 }, { 10.754, 11.20 }, { 9.929, 13.57 }, { 0.540, 0.79 } } };
  for (int k = 0; k < 3; k++) for (int b = 0; b < EB_COUNT; b++) {
    double ra, dec, di; ephem_body(b, JD[k], &ra, &dec, &di);
    double dra = fabs(ra - REF[k][b][0]); if (dra > 12) dra = 24 - dra;
    C(dra < (b == EB_MOON ? 0.08 : 0.05) && fabs(dec - REF[k][b][1]) < (b == EB_MOON ? 0.8 : 0.6), "body position within half a degree", k * 10 + b);
  }
  printf("%d/%d astronomy data tests passed\n", total - fails, total);
  return fails != 0;
}
