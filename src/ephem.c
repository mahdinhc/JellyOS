/* Low-precision positions of the Sun, Moon and the five naked-eye planets (about 0.1 to 0.5 degrees, years 1900-2100).
   Orbital elements and the Moon's main perturbations after P. Schlyter's "How to compute planetary positions". */
#include "astro.h"
#include <math.h>
#define R2D (180.0 / M_PI)
#define D2R (M_PI / 180.0)
static double rev(double x) { x = fmod(x, 360); return x < 0 ? x + 360 : x; }
static void kepler(double M, double e, double *xv, double *yv, double *r, double *v, double a) {
  double E = M + e * sin(M) * (1 + e * cos(M));
  for (int i = 0; i < 30; i++) { double dE = (E - e * sin(E) - M) / (1 - e * cos(E)); E -= dE; if (fabs(dE) < 1e-12) break; }
  *xv = a * (cos(E) - e); *yv = a * sqrt(1 - e * e) * sin(E); *v = atan2(*yv, *xv); *r = hypot(*xv, *yv);
}
static const char *const NAMES[EB_COUNT] = { "Sun", "Moon", "Mercury", "Venus", "Mars", "Jupiter", "Saturn" };
const char *ephem_name(int b) { return NAMES[b]; }
/* equatorial position of body b (EB_*) at Julian date jd: RA in hours, Dec in degrees, distance in AU (Moon: Earth radii) */
void ephem_body(int b, double jd, double *ra_h, double *dec_deg, double *dist) {
  double d = jd - 2451543.5, ecl = (23.4393 - 3.563e-7 * d) * D2R;
  /* the Sun as seen from Earth */
  double ws = 282.9404 + 4.70935e-5 * d, es = 0.016709 - 1.151e-9 * d, Ms = rev(356.0470 + 0.9856002585 * d), xv, yv, r, v;
  kepler(Ms * D2R, es, &xv, &yv, &r, &v, 1.0);
  double ls = v + ws * D2R, xs = r * cos(ls), ys = r * sin(ls), x, y, z;
  if (b == EB_SUN) { x = xs; y = ys; z = 0; *dist = r; }
  else if (b == EB_MOON) {
    double N = rev(125.1228 - 0.0529538083 * d), w = rev(318.0634 + 0.1643573223 * d), e = 0.0549, M = rev(115.3654 + 13.0649929509 * d);
    kepler(M * D2R, e, &xv, &yv, &r, &v, 60.2666); double vw = v + w * D2R, n = N * D2R, i = 5.1454 * D2R;
    double xh = r * (cos(n) * cos(vw) - sin(n) * sin(vw) * cos(i)), yh = r * (sin(n) * cos(vw) + cos(n) * sin(vw) * cos(i)), zh = r * sin(vw) * sin(i);
    double lon = atan2(yh, xh) * R2D, lat = atan2(zh, hypot(xh, yh)) * R2D;
    double Ls = rev(ws + Ms), Lm = rev(N + w + M), D = (Lm - Ls) * D2R, F = (Lm - N) * D2R, Mm = M * D2R, MS = Ms * D2R;
    lon += -1.274 * sin(Mm - 2 * D) + 0.658 * sin(2 * D) - 0.186 * sin(MS) - 0.059 * sin(2 * Mm - 2 * D) - 0.057 * sin(Mm - 2 * D + MS) + 0.053 * sin(Mm + 2 * D)
         + 0.046 * sin(2 * D - MS) + 0.041 * sin(Mm - MS) - 0.035 * sin(D) - 0.031 * sin(Mm + MS) - 0.015 * sin(2 * F - 2 * D) + 0.011 * sin(Mm - 4 * D);
    lat += -0.173 * sin(F - 2 * D) - 0.055 * sin(Mm - F - 2 * D) - 0.046 * sin(Mm + F - 2 * D) + 0.033 * sin(F + 2 * D) + 0.017 * sin(2 * Mm + F);
    r += -0.58 * cos(Mm - 2 * D) - 0.46 * cos(2 * D);
    x = r * cos(lat * D2R) * cos(lon * D2R); y = r * cos(lat * D2R) * sin(lon * D2R); z = r * sin(lat * D2R); *dist = r;
  } else {
    static const double EL[5][12] = {      /* N0 N1 i0 i1 w0 w1 a e0 e1 M0 M1 */
      { 48.3313, 3.24587e-5, 7.0047, 5.00e-8, 29.1241, 1.01444e-5, 0.387098, 0.205635, 5.59e-10, 168.6562, 4.0923344368, 0 },
      { 76.6799, 2.46590e-5, 3.3946, 2.75e-8, 54.8910, 1.38374e-5, 0.723330, 0.006773, -1.302e-9, 48.0052, 1.6021302244, 0 },
      { 49.5574, 2.11081e-5, 1.8497, -1.78e-8, 286.5016, 2.92961e-5, 1.523688, 0.093405, 2.516e-9, 18.6021, 0.5240207766, 0 },
      { 100.4542, 2.76854e-5, 1.3030, -1.557e-7, 273.8777, 1.64505e-5, 5.20256, 0.048498, 4.469e-9, 19.8950, 0.0830853001, 0 },
      { 113.6634, 2.38980e-5, 2.4886, -1.081e-7, 339.3939, 2.97661e-5, 9.55475, 0.055546, -9.499e-9, 316.9670, 0.0334442282, 0 } };
    const double *p = EL[b - EB_MERCURY];
    double n = (p[0] + p[1] * d) * D2R, i = (p[2] + p[3] * d) * D2R, w = (p[4] + p[5] * d) * D2R, e = p[7] + p[8] * d, M = rev(p[9] + p[10] * d) * D2R;
    kepler(M, e, &xv, &yv, &r, &v, p[6]); double vw = v + w;
    double xh = r * (cos(n) * cos(vw) - sin(n) * sin(vw) * cos(i)), yh = r * (sin(n) * cos(vw) + cos(n) * sin(vw) * cos(i)), zh = r * sin(vw) * sin(i);
    x = xh + xs; y = yh + ys; z = zh; *dist = sqrt(x * x + y * y + z * z);
  }
  double ye = y * cos(ecl) - z * sin(ecl), ze = y * sin(ecl) + z * cos(ecl);
  double ra = atan2(ye, x) * R2D / 15; if (ra < 0) ra += 24;
  *ra_h = ra; *dec_deg = atan2(ze, hypot(x, ye)) * R2D;
}
