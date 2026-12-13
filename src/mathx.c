/* Numeric helpers: polynomial roots, normal distribution, gamma. */
#include "core.h"

double stat_gamma_ln(double x) {
  static const double c[6] = { 76.18009172947146, -86.50532032941677, 24.01409824083091, -1.231739572450155, 0.1208650973866179e-2, -0.5395239384953e-5 };
  double y = x, tmp = x + 5.5; tmp -= (x + 0.5) * log(tmp); double ser = 1.000000000190015;
  for (int j = 0; j < 6; j++) ser += c[j] / ++y;
  return -tmp + log(2.5066282746310005 * ser / x);
}
double norm_cdf(double z) { return 0.5 * erfc(-z / M_SQRT2); }
double norm_inv(double p) {
  if (p <= 0) return -INFINITY; if (p >= 1) return INFINITY;
  /* Acklam + Newton refinement */
  static const double a[] = { -3.969683028665376e+01, 2.209460984245205e+02, -2.759285104469687e+02, 1.383577518672690e+02, -3.066479806614716e+01, 2.506628277459239e+00 };
  static const double b[] = { -5.447609879822406e+01, 1.615858368580409e+02, -1.556989798598866e+02, 6.680131188771972e+01, -1.328068155288572e+01 };
  static const double c[] = { -7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e+00, -2.549732539343734e+00, 4.374664141464968e+00, 2.938163982698783e+00 };
  static const double d[] = { 7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e+00, 3.754408661907416e+00 };
  double x, q, r;
  if (p < 0.02425) { q = sqrt(-2 * log(p)); x = (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) / ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1); }
  else if (p > 1 - 0.02425) { q = sqrt(-2 * log(1 - p)); x = -(((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) / ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1); }
  else { q = p - 0.5; r = q * q; x = (((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q / (((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1); }
  for (int i = 0; i < 2; i++) { double e = norm_cdf(x) - p; double u = e * 2.5066282746310002 * exp(x * x / 2); x -= u / (1 + x * u / 2); }
  return x;
}
double binom_pmf(int n, double p, int k) {
  if (k < 0 || k > n) return 0; if (p == 0) return k == 0; if (p == 1) return k == n;
  return exp(stat_gamma_ln(n + 1.0) - stat_gamma_ln(k + 1.0) - stat_gamma_ln(n - k + 1.0) + k * log(p) + (n - k) * log(1 - p));
}
/* roots of c[0] + c[1] x + ... + c[deg] x^deg (Durand-Kerner), returns count */
int solve_poly(int deg, const double *c, double *re, double *im) {
  if (deg == 2) {
    double a = c[2], b = c[1], cc = c[0], D = b * b - 4 * a * cc;
    if (D >= 0) { double s = sqrt(D); re[0] = (-b + s) / (2 * a); re[1] = (-b - s) / (2 * a); im[0] = im[1] = 0; }
    else { double s = sqrt(-D); re[0] = re[1] = -b / (2 * a); im[0] = s / (2 * a); im[1] = -s / (2 * a); }
    return 2;
  }
  double ar[5], ai[5], zr[4], zi[4]; double lead = c[deg];
  for (int i = 0; i <= deg; i++) { ar[i] = c[i] / lead; ai[i] = 0; }
  double R = 0; for (int i = 0; i < deg; i++) if (fabs(ar[i]) > R) R = fabs(ar[i]); R = 1 + R;
  for (int i = 0; i < deg; i++) { double ang = 2 * M_PI * i / deg + 0.4; zr[i] = R * 0.5 * cos(ang); zi[i] = R * 0.5 * sin(ang); }
  for (int it = 0; it < 500; it++) {
    double mx = 0;
    for (int i = 0; i < deg; i++) {
      double pr = 1, pi = 0; /* Horner with leading coeff 1 */
      for (int k = deg - 1; k >= 0; k--) { double t = pr * zr[i] - pi * zi[i] + ar[k]; pi = pr * zi[i] + pi * zr[i]; pr = t; }
      double dr = 1, di = 0;
      for (int j = 0; j < deg; j++) if (j != i) { double xr = zr[i] - zr[j], xi = zi[i] - zi[j]; double t = dr * xr - di * xi; di = dr * xi + di * xr; dr = t; }
      double den = dr * dr + di * di; if (den == 0) { zr[i] += 1e-6; continue; }
      double qr = (pr * dr + pi * di) / den, qi = (pi * dr - pr * di) / den;
      zr[i] -= qr; zi[i] -= qi; double m = fabs(qr) + fabs(qi); if (m > mx) mx = m;
    }
    if (mx < 1e-15) break;
  }
  for (int i = 0; i < deg; i++) { re[i] = zr[i]; im[i] = zi[i]; if (fabs(im[i]) < 1e-9 * (1 + fabs(re[i]))) im[i] = 0; }
  return deg;
}
