/* Astronomy pictures. Constellations use catalogue positions; spacecraft are small shaded 3D models.
   Everything is drawn when opened (no cache), so the module costs almost no RAM. */
#include "astro.h"
#include <stdlib.h>
#include <stdio.h>

static unsigned seed; static double AT;            /* animation clock in seconds */
void art_time(double t) { AT = t; }
static int rnd(int n) { seed = seed * 1103515245 + 12345; return (int)((seed >> 16) % (unsigned)n); }
/* ---- camera: the app sets yaw/pitch/zoom for 3D objects (globes, craft). Zoom scales everything about the centre of the
   picture at draw time, so the background stars stay put and nothing turns blocky. ---- */
static double VYAW, VPITCH, ZM = 1;
static double zx(double x) { return 96 + (x - 96) * ZM; }
static double zy(double y) { return 37 + (y - 37) * ZM; }
static void dot(double x, double y) { x = zx(x); y = zy(y); if (x >= 0 && x < 192 && y >= 0 && y < 64) gfx_px((int)lround(x), (int)lround(y), 0); }
static void line(double a, double b, double c, double d) { gfx_line((int)lround(zx(a)), (int)lround(zy(b)), (int)lround(zx(c)), (int)lround(zy(d)), 0); }
void art_view(double yaw, double pitch, double zoom) { VYAW = yaw; VPITCH = pitch; ZM = zoom < .2 ? .2 : zoom; }
static void label(int x, int y, const char *s) { int w = gfx_text_w(&jy_fontS, s); gfx_text(&jy_fontS, (int)lround(zx(x + w / 2.0) - w / 2.0), (int)lround(zy(y + 3) - 3), s, 0); }
int art_is_globe(int w) { return (w <= AP_PLUTO && w != AP_BELT) || (w >= AP_MOON && w <= AP_CERES); }
static void dark(int stars) { gfx_fill(0, 0, 192, 64, 2); seed = 7; if (ZM < 1) stars += (int)((1 - ZM) * 1.6 * stars);                       /* zoomed out: more of the sky shows */
  for (int i = 0; i < stars; i++) { int x = rnd(192), y = 10 + rnd(54); if (i % 6 == 0 && sin(AT * 2.6 + i * 1.7) > .55) continue; gfx_px(x, y, 0); } }
static void lit(int x, int y, double v) {
  static const int BY[16] = {0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
  if (x < 0 || x > 191 || y < 0 || y > 63) return;
  gfx_px(x, y, v * 16 > BY[(y & 3) * 4 + (x & 3)] + .5 ? 0 : 2);
}
/* shaded ball; tex: 0 smooth, 1 bands, 2 craters, 3 sun */
static void ball(int cx, int cy, int r, int tex, double lx, double lz) {
  for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) {
    double nx = (double)x / r, ny = (double)y / r, q = 1 - nx * nx - ny * ny; if (q < 0) continue;
    double nz = sqrt(q), v = nx * lx - ny * .3 + nz * lz; if (v < 0) v = 0;
    if (tex == 1) v *= .72 + .28 * sin(ny * 17 + sin(nx * 5));
    if (tex == 2) { double k = sin(nx * 11) * sin(ny * 9) + sin((nx + ny) * 7); if (k > .9) v *= .45; }
    if (tex == 3) v = .75 + .25 * nz - (rnd(7) == 0 ? .3 : 0);
    lit(cx + x, cy + y, v + .04);
  }
}

/* ---- animated 3D globes: a point on a rotating sphere picks its colour from procedural noise ---- */
static unsigned hsh(int x, int y, int z) { unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^ (unsigned)z * 83492791u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h; }
static double hv(int x, int y, int z) { return (hsh(x, y, z) & 1023) / 1023.0; }
static double vn(double x, double y, double z) {
  int xi = (int)floor(x), yi = (int)floor(y), zi = (int)floor(z); double fx = x - xi, fy = y - yi, fz = z - zi;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
  double a = hv(xi, yi, zi) + (hv(xi + 1, yi, zi) - hv(xi, yi, zi)) * fx, b = hv(xi, yi + 1, zi) + (hv(xi + 1, yi + 1, zi) - hv(xi, yi + 1, zi)) * fx;
  double c = hv(xi, yi, zi + 1) + (hv(xi + 1, yi, zi + 1) - hv(xi, yi, zi + 1)) * fx, d = hv(xi, yi + 1, zi + 1) + (hv(xi + 1, yi + 1, zi + 1) - hv(xi, yi + 1, zi + 1)) * fx;
  return (a + (b - a) * fy) + ((c + (d - c) * fy) - (a + (b - a) * fy)) * fz;
}
static double fbm(double x, double y, double z) { return vn(x, y, z) * .55 + vn(x * 2.1, y * 2.1, z * 2.1) * .3 + vn(x * 4.3, y * 4.3, z * 4.3) * .15; }
static void lit3(int x, int y, double b) {
  static const int BY[16] = {0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
  if (x < 0 || x > 191 || y < 9 || y > 63) return;
  if (b < 0) b = 0; if (b > 1) b = 1;
  double v = b * 2; int lo = (int)v; if (lo > 1) lo = 1; double fr = v - lo;
  gfx_px(x, y, 2 - (lo + (fr * 16 > BY[(y & 3) * 4 + (x & 3)] ? 1 : 0)));
}
enum { G_SUN, G_MERCURY, G_VENUS, G_EARTH, G_MARS, G_JUPITER, G_IO, G_EUROPA, G_GANY, G_SATURN, G_TITAN, G_URANUS, G_NEPTUNE, G_PLUTO, G_MOON, G_LUNAR, G_CALLISTO, G_ENCELADUS, G_TRITON, G_CHARON, G_CERES };
static double crater(double x, double y, double z, double sc) {                /* >0 inside a crater (0..1 from rim to centre) */
  x *= sc; y *= sc; z *= sc; int cx = (int)floor(x), cy = (int)floor(y), cz = (int)floor(z);
  double dx = x - cx - (.25 + .5 * hv(cx, cy, cz)), dy = y - cy - (.25 + .5 * hv(cy, cz, cx)), dz = z - cz - (.25 + .5 * hv(cz, cx, cy));
  double d = sqrt(dx * dx + dy * dy + dz * dz), r = .18 + .17 * hv(cz, cy, cx); return d < r ? 1 - d / r : 0;
}
static double albedo(int body, double qx, double qy, double qz, double nz) {
  double a, lon = atan2(qx, qz), t = AT;
  switch (body) {
  case G_SUN: a = .8 + .2 * fbm(qx * 7 + t * .35, qy * 7, qz * 7 - t * .2); if (fabs(qy) < .55 && fbm(qx * 2.4 + 7, qy * 2.4, qz * 2.4) > .66) a *= .42; return a * (.5 + .5 * nz);
  case G_MERCURY: case G_MOON: a = .5 + .5 * (fbm(qx * 4, qy * 4, qz * 4) - .5); { double c = crater(qx, qy, qz, 4.5); if (c > 0) a = c > .78 ? a + .18 : a * (.55 + .3 * (1 - c)); } return a;
  case G_VENUS: a = .62 + .3 * fbm(qx * 2.5 + 3 * fbm(qx * 1.4 + t * .05, qy * 1.4, qz * 1.4), qy * 2.5, qz * 2.5 + t * .04); return a;
  case G_EARTH: { double h = fbm(qx * 2.3 + 3.1, qy * 2.3 + 1.7, qz * 2.3 + .4);
    a = h > .54 ? .5 + (h - .54) * 1.3 : .17 + .12 * h; if (fabs(qy) > .88) a = .95;
    double c = fbm(qx * 3.2 + t * .07 + 9, qy * 3.2 + 3, qz * 3.2 + t * .04 + 1); if (c > .58) a += (c - .58) * 2.6; return a > 1 ? 1 : a; }
  case G_MARS: a = .42 + .36 * fbm(qx * 3, qy * 3 + 5, qz * 3); if (fbm(qx * 5 + 2, qy * 5, qz * 5) > .62) a -= .16; if (fabs(qy) > .9) a = .95; return a;
  case G_JUPITER: { double w = fbm(qx * 3 + t * .02, qy * 3, qz * 3); a = .55 + .27 * sin(qy * 15 + w * 1.8);
    double dl = lon - .5; dl -= 6.2832 * floor((dl + 3.1416) / 6.2832); double dy = qy + .37; if (dl * dl / .2 + dy * dy / .022 < 1) a = .2 + .15 * (dl * dl / .2 + dy * dy / .022); return a; }
  case G_SATURN: { double w = fbm(qx * 2.5, qy * 2.5, qz * 2.5 + t * .02); return .64 + .2 * sin(qy * 10 + w * 1.4); }
  case G_NEPTUNE: { double w = fbm(qx * 3, qy * 3, qz * 3 + t * .02); a = .4 + .22 * sin(qy * 9 + w * 2); double dl = lon + .4, dy = qy + .3; if (dl * dl / .09 + dy * dy / .03 < 1) a = .15; return a; }
  case G_URANUS: return .66 + .07 * sin(qy * 7) + .05 * fbm(qx * 3, qy * 3, qz * 3);
  case G_IO: a = .66 + .24 * (fbm(qx * 5, qy * 5, qz * 5) - .5); { double c = crater(qx, qy, qz, 3.5); if (c > .45) a = .14 + .1 * c; } return a;
  case G_EUROPA: a = .86 - .14 * fbm(qx * 3, qy * 3, qz * 3); if (fabs(fbm(qx * 6 + 1, qy * 6, qz * 6) - .5) < .028) a = .3; if (fabs(fbm(qx * 4, qy * 4 + 9, qz * 4) - .5) < .02) a = .35; return a;
  case G_GANY: a = fbm(qx * 2.5, qy * 2.5, qz * 2.5) > .55 ? .36 : .66; { double c = crater(qx, qy, qz, 5); if (c > .6) a += .2; } return a;
  case G_TITAN: return .56 + .07 * fbm(qx * 2 + t * .02, qy * 2, qz * 2) + .35 * (1 - nz) * (1 - nz);
  case G_LUNAR: { a = .66 + .12 * (fbm(qx * 4, qy * 4, qz * 4) - .5); double m = fbm(qx * 1.7 + 1, qy * 1.7, qz * 1.7 + 4); if (m > .55) a = .26 + .12 * (m - .55) * 4;     /* dark seas */
      double c = crater(qx, qy, qz, 5); if (c > .72) a += .2; else if (c > 0) a *= .86; return a; }
  case G_CALLISTO: { a = .22 + .16 * fbm(qx * 3, qy * 3, qz * 3); double c = crater(qx, qy, qz, 4.5); if (c > .55) a = .62; else if (c > 0) a += .12; if (crater(qx + 3, qy, qz, 9) > .5) a += .25; return a; }
  case G_ENCELADUS: { a = .9 - .08 * fbm(qx * 3, qy * 3, qz * 3); if (qy < -.5 && sin(qx * 16 + 3 * fbm(qx * 3, qy * 3, qz * 3)) > .84) a = .48; return a; }
  case G_TRITON: { a = .68 + .16 * fbm(qx * 3, qy * 3, qz * 3); if (vn(qx * 8, qy * 8, qz * 8) > .62) a -= .15; if (qy < -.35) a += .12; if (qy < -.3 && fbm(qx * 10, qy * 10, qz * 10) > .64) a = .3; return a; }
  case G_CHARON: { a = .5 + .3 * (fbm(qx * 3, qy * 3, qz * 3) - .5) * 2; double c = crater(qx, qy, qz, 4); if (c > .6) a += .22; else if (c > 0) a *= .85; if (qy > .72) a = .16 + .12 * fbm(qx * 4, qy * 4, qz * 4); return a; }
  case G_CERES: { a = .28 + .2 * fbm(qx * 4, qy * 4, qz * 4); double c = crater(qx, qy, qz, 5.5); if (c > .7) a *= 1.35; else if (c > 0) a *= .85; double dl = lon - .7, dy = qy - .35; if (dl * dl / .012 + dy * dy / .012 < 1) a = .97; return a; }
  case G_PLUTO: { a = .42 + .33 * fbm(qx * 3, qy * 3, qz * 3); double dl = lon - .5, dy = qy - .1; if (dl * dl / .3 + dy * dy / .2 < 1) a = .94; return a; }
  }
  return .5;
}
/* a lit, spinning ball. tilt: axis roll on screen; spin: rotation angle; (lx,ly,lz) light direction */
static void globe(int cx0, int cy0, int r0, int body, double tilt, double spin, double lx, double ly, double lz) {
  int cx = (int)lround(zx(cx0)), cy = (int)lround(zy(cy0)), r = (int)lround(r0 * ZM); if (r < 1) r = 1;
  double ct = cos(tilt), st = sin(tilt), cs = cos(spin + VYAW), ss = sin(spin + VYAW), cpv = cos(VPITCH), spv = sin(VPITCH), n = sqrt(lx * lx + ly * ly + lz * lz); lx /= n; ly /= n; lz /= n;
  for (int y = fmax(-r, 9 - cy); y <= fmin(r, 63 - cy); y++) for (int x = fmax(-r, -cx); x <= fmin(r, 191 - cx); x++) {
    double nx = (double)x / r, ny = (double)y / r, q = 1 - nx * nx - ny * ny; if (q < 0) continue;
    double nz = sqrt(q), px = nx * ct + ny * st, py0 = -nx * st + ny * ct, py = py0 * cpv - nz * spv, nz2 = py0 * spv + nz * cpv, qx = px * cs + nz2 * ss, qz = -px * ss + nz2 * cs;
    double v = nx * lx + ny * ly + nz * lz; if (v < 0) v = 0;
    double a = albedo(body, qx, py, qz, nz), b = body == G_SUN ? a : pow(a * (.16 + 1.0 * v), .68) * 1.05;
    if (body == G_EARTH && nz < .22 && v > .05) b += .3 * (1 - nz / .22);                    /* thin atmosphere */
    lit3(cx + x, cy + y, b + .02);
  }
}
/* Saturn-style rings: ellipse a x b, rolled by rot; front = near half */
static void ring3(double cx, double cy, double a, double b, double rot, int front, int dense) {
  double cr = cos(rot), sr = sin(rot);
  for (int i = 0; i < dense; i++) { double t = i * 6.28319 / dense, s = sin(t); if ((s > 0) != front) continue; double x = a * cos(t), y = b * s; dot(cx + x * cr - y * sr, cy + x * sr + y * cr); }
}
static double frac1(double x) { return x - floor(x); }
static double hr(int i) { return (hsh(i, 17, 5) & 1023) / 1023.0; }              /* stable random 0..1 for particle i */
/* Kepler's equation: eccentric anomaly from mean anomaly */
static double kepler(double M, double e) { double E = M; for (int i = 0; i < 12; i++) E -= (E - e * sin(E) - M) / (1 - e * cos(E)); return E; }
static void star(int x, int y, int s) { double k = .5 + .5 * sin(AT * 3.1 + x * .37 + y * .53); int q = s + (k > .75 ? 1 : 0) - (k < .15 && s > 1 ? 1 : 0); gfx_hline(x - q, x + q, y, 0); gfx_vline(x, y - q, y + q, 0); gfx_fill(x - 1, y - 1, 3, 3, 0); }
static void oval(double cx, double cy, double rx, double ry, double rot, int n) {
  for (int i = 0; i < n; i++) { double t = i * 6.28319 / n, x = rx * cos(t), y = ry * sin(t); dot(cx + x * cos(rot) - y * sin(rot), cy + x * sin(rot) + y * cos(rot)); }
}
static void half_ring(int cx, int cy, double a, double b, int front) {
  for (int i = 0; i < 900; i++) { double t = i * 6.28319 / 900, s = sin(t); if ((s > 0) == front) dot(cx + a * cos(t), cy + b * s); }
}
static double puff_w = 0;                                  /* swirl rate for the next puffs */
static void puff(double cx, double cy, double rx, double ry, int n) {
  for (int i = 0; i < n; i++) { double r = rnd(1000) / 1000.0, t; r *= rnd(1000) / 1000.0 + .4; t = rnd(628) / 100.0 + AT * puff_w / (.25 + r); dot(cx + rx * r * cos(t), cy + ry * r * sin(t)); }
}
static void spiral(double cx, double cy, double R, double flat, double rot, int n, double sp) {
  for (int i = 0; i < n; i++) { double r = rnd(1000) / 1000.0, t = (i & 1) * 3.14159 + r * 8 + (rnd(100) - 50) / 90.0 + AT * sp * (1 + .12 * (1 - r)), x = r * R * cos(t), y = r * R * flat * sin(t);
    dot(cx + x * cos(rot) - y * sin(rot), cy + x * sin(rot) + y * cos(rot)); }
}

/* ---- Solar System ---- */
static void ball_at(double x, double y, int r, int body, double spin) { double sy = VYAW, sp = VPITCH; VYAW = VPITCH = 0; globe((int)lround(x), (int)lround(y), r, body, .2, spin, -.62, -.1, .78); VYAW = sy; VPITCH = sp; }
void art_planet(int which) {
  double t = AT;
  dark(which == AP_MAP ? 25 : 40);
  switch (which) {
    case AP_SUN: globe(96, 37, 18, G_SUN, .1, t * .3, 0, 0, 1);
      for (int i = 0; i < 24; i++) { double a = i * .2618 + t * .05, l = 22 + (i % 3) * 3 + 3 * sin(t * 3 + i * 1.7); line(96 + 20 * cos(a), 37 + 20 * sin(a), 96 + l * cos(a), 37 + l * sin(a)); }
      for (int p = 0; p < 2; p++) { double a0 = 1.2 + p * 3.3 + .25 * sin(t * .3 + p), h = 8 + 4 * sin(t * 1.1 + p * 2), w = .5;       /* prominences */
        for (int k = 0; k <= 20; k++) { double u = k / 20.0, a = a0 + (u - .5) * w, rr = 19 + h * sin(u * 3.1416); dot(96 + rr * cos(a), 37 + rr * sin(a)); } } break;
    case AP_MERCURY: globe(96, 37, 17, G_MERCURY, .1, t * .25, -.65, -.1, .65); break;
    case AP_VENUS: globe(96, 37, 23, G_VENUS, 3.1, -t * .1, -.6, -.1, .75); break;
    case AP_EARTH: { double th = t * .8, mx = 96 + 74 * cos(th), my = 38 + 13 * sin(th); int front = sin(th) > 0;      /* the Moon circles the Earth */
      for (int k = 0; k < 120; k++) { double u = k * .0524; dot(96 + 74 * cos(u), 38 + 13 * sin(u)); }
      if (!front) ball_at(mx, my, 6, G_MOON, th);
      globe(96, 38, 19, G_EARTH, .41, t * 1.4, -.7, -.1, .6);
      if (front) ball_at(mx, my, 6, G_MOON, th);
      { int lx = (int)mx - 8, ly = (int)my + 8; if (ly > 58) ly = (int)my - 15; label(lx, ly, "Moon"); } break; }
    case AP_MARS: globe(96, 37, 24, G_MARS, .44, t * 1.2, -.65, -.1, .65); break;
    case AP_BELT: globe(96, 37, 6, G_SUN, 0, t, 0, 0, 1);
      for (int i = 0; i < 700; i++) { double r = 55 + (hsh(i, 3, 3) & 15), w = .3 * pow(55 / r, 1.5), a = hr(i) * 6.2832 + t * w; dot(96 + r * cos(a), 37 + r * .31 * sin(a)); }
      for (int k = 0; k < 300; k += 3) { double u = k * .021; dot(96 + 32 * cos(u), 37 + 10 * sin(u)); dot(96 + 90 * cos(u), 37 + 26 * sin(u)); }
      { double am = 1.2 * t * pow(32 / 32.0, -1.5) * .45, aj = am * pow(32 / 90.0, 1.5); ball_at(96 + 32 * cos(am + 1), 37 + 10 * sin(am + 1), 3, G_MARS, t * 2); ball_at(96 + 90 * cos(aj + 2), 37 + 26 * sin(aj + 2), 5, G_JUPITER, t * 3); } break;
    case AP_JUPITER: { static const double A[4] = {38, 50, 65, 86}, W[4] = {1.7, .85, .42, .18}; static const char *const NM[4] = {"Io","Eu","Ga","Ca"};
      globe(96, 37, 22, G_JUPITER, .05, t * 2.4, -.5, -.1, .8);
      for (int i = 0; i < 4; i++) { double a = t * W[i] + i * 1.9, x = 96 + A[i] * cos(a), y = 37 + 3 * sin(a); if (sin(a) < 0 && fabs(x - 96) < 22) continue;
        ball_at(x, y, i == 2 ? 2 : 1, G_GANY, 0); if (x > 8 && x < 176) label((int)x - 3, (int)y + 5, NM[i]); } } break;
    case AP_IO: { globe(96, 37, 21, G_IO, .2, t * .9, -.55, -.1, .75); double u = frac1(t * .35);
      for (int i = 0; i < 70; i++) { double h = hr(i), p = u * 1.2 - h * .3; if (p < 0 || p > 1) continue; double ang = -1.0 + (hr(i + 99) - .5) * .5; dot(110 + 4 * (p * 30) * cos(ang) * .35 + (h - .5) * 4, 20 - p * 14 + 14 * p * p); } } break;
    case AP_EUROPA: globe(96, 37, 22, G_EUROPA, .15, t * .8, -.55, -.1, .75); break;
    case AP_GANYMEDE: globe(96, 37, 23, G_GANY, .15, t * .6, -.55, -.1, .75); break;
    case AP_SATURN: { double el = .21 + .09 * sin(t * .35) + VPITCH, k = fabs(sin(el)), rot = -.42; int nf = el >= 0;     /* rings open and close as it nods */
      ring3(96, 37, 52, 52 * k, rot, !nf, 900); ring3(96, 37, 45, 45 * k, rot, !nf, 800); globe(96, 37, 19, G_SATURN, -.42, t * 2.4, -.6, -.1, .7);
      ring3(96, 37, 52, 52 * k, rot, nf, 900); ring3(96, 37, 48, 48 * k, rot, nf, 700); ring3(96, 37, 45, 45 * k, rot, nf, 800); } break;
    case AP_TITAN: globe(96, 37, 20, G_TITAN, .1, t * .7, -.55, -.1, .75); oval(96, 37, 23, 23, 0, 90); oval(96, 37, 26 + sin(t * 1.5), 26 + sin(t * 1.5), 0, 50); break;
    case AP_URANUS: { double w = .1 * sin(t * .5); ring3(96, 37, 8 + w * 8, 27, 0, 0, 500); globe(96, 37, 20, G_URANUS, 1.71, t * 1.5, -.6, -.1, .75); ring3(96, 37, 8 + w * 8, 27, 0, 1, 500); } break;
    case AP_NEPTUNE: globe(96, 37, 23, G_NEPTUNE, .5, t * 1.8, -.6, -.1, .7); break;
    case AP_PLUTO: globe(96, 37, 17, G_PLUTO, .2, t * .5, -.6, -.1, .65); ball_at(96 + 34 * cos(t * .5 + 2), 37 + 8 * sin(t * .5 + 2), 4, G_MOON, t); break;
    case AP_COMET: { const double ea = .7, a = 72, sx = 62, sy = 38, rot = -.12; double M = t * .35, E = kepler(fmod(M, 6.2832), ea), X = -a * (cos(E) - ea), Y = a * sqrt(1 - ea * ea) * sin(E) * .33;
      double px = sx + X * cos(rot) - Y * sin(rot), py = sy + X * sin(rot) + Y * cos(rot), dx = px - sx, dy = py - sy, r = sqrt(dx * dx + dy * dy) + .01, ux = dx / r, uy = dy / r;
      for (int k = 0; k < 160; k++) { double u = k * .03927, x = -a * (cos(u) - ea), y = a * sqrt(1 - ea * ea) * sin(u) * .33; if (k & 1) dot(sx + x * cos(rot) - y * sin(rot), sy + x * sin(rot) + y * cos(rot)); }
      globe((int)sx, (int)sy, 5, G_SUN, 0, t * .5, 0, 0, 1); { double L = 34 * pow(45 / r, 1.2); if (L > 90) L = 90; if (L < 16) L = 16;     /* tails point away from the Sun */
        for (int i = 0; i < 380; i++) { double s0 = frac1(hr(i) + t * .6), sp = (hr(i + 300) - .5) * .22 * s0, d = s0 * L, curve = s0 * s0 * L * .12, nxp = -uy, nyp = ux;
          if (hr(i + 700) > 1 - s0 * .7) continue; dot(px + ux * d + nxp * (sp * L + curve * .5), py + uy * d + nyp * (sp * L + curve * .5)); } }
      gfx_fill((int)px - 1, (int)py - 1, 3, 3, 0); for (int i = 0; i < 12; i++) { double a2 = i * .52 + t * 5; dot(px + 5 * cos(a2), py + 5 * sin(a2)); } } break;
    case AP_MAP: { static const char *const NM[4] = {"Me","V","E","Ma"}; static const int BD[4] = {G_MERCURY, G_VENUS, G_EARTH, G_MARS}; globe(96, 37, 6, G_SUN, 0, t, 0, 0, 1);
      for (int i = 0; i < 4; i++) { double a = 20 + i * 22, b = a * .31, ang = 1 + i * 1.7 + 2.2 * t * pow(20 / a, 1.5);
        for (int k = 0; k < 200; k += 3) { double u = k * .0314; dot(96 + a * cos(u), 37 + b * sin(u)); }
        ball_at(96 + a * cos(ang), 37 + b * sin(ang), 3, BD[i], t * 3); { int lx = (int)(100 + a * cos(ang)); if (lx > 176) lx -= 18; label(lx, (int)(33 + b * sin(ang)), NM[i]); } } break; }
    case AP_ECLIPSE: { double dx = 56 * sin(t * .45), cov; int mx = (int)(96 + dx), my = 35;                  /* the Moon slides across the Sun */
      for (int i = 0; i < 1200; i++) { double a = hr(i) * 6.2832, r = hr(i + 4000); r = 20 + r * hr(i + 8000) * 22 * (1 + .12 * sin(t * 2 + a * 3)); dot(96 + r * cos(a), 37 + r * sin(a)); }
      globe(96, 37, 19, G_SUN, 0, t * .3, 0, 0, 1); for (int y = -20; y <= 20; y++) { double w = 400 - y * y; if (w < 0) continue; int h = (int)sqrt(w); gfx_hline(mx - h, mx + h, my + y, 2); }
      { double d = fabs(dx) / 19.5; cov = d >= 2 ? 0 : d < 1e-6 ? 1 : fmax(0, 1 - d / 2); } if (fabs(fabs(dx) - 18) < 2) for (int i = 0; i < 6; i++) dot(96 + 19 * cos(i * 1.05 + (dx > 0 ? 1.6 : -1.6) + 3.14), 37 + 19 * sin(i * 1.05 + 1.2) * .5);
      { char b[24]; snprintf(b, sizeof b, "%d%% covered", (int)(cov * 100 + .5)); label(2, 12, b); } break; }
    case AP_MOON: globe(96, 37, 22, G_LUNAR, .1, t * .15, -.62, -.1, .75); break;
    case AP_CALLISTO: globe(96, 37, 22, G_CALLISTO, .1, t * .5, -.55, -.1, .75); break;
    case AP_ENCELADUS: { globe(96, 34, 19, G_ENCELADUS, .25, t * 1.2, -.55, -.1, .75);
      for (int i = 0; i < 70; i++) { double s0 = frac1(hr(i) + t * .6), x0 = 96 + (hr(i + 90) - .5) * 7; if (hr(i + 200) > 1 - s0 * .8) continue;       /* ice geysers at the south pole */
        dot(x0 + (hr(i + 300) - .5) * s0 * 16, 53 + s0 * 9); } } break;
    case AP_TRITON: globe(96, 37, 21, G_TRITON, .3, -t * .6, -.6, -.1, .75); break;
    case AP_CHARON: globe(96, 37, 19, G_CHARON, .1, t * .45, -.55, -.1, .75); break;
    case AP_CERES: globe(96, 37, 15, G_CERES, .15, t * 1.5, -.6, -.1, .75); break;
    case AP_FIND_POLARIS: { static const int p[8][2] = {{14,48},{36,42},{54,43},{74,45},{80,59},{108,58},{112,39},{168,15}}; double sw = .32 * sin(t * .5), cw = cos(sw), sn = sin(sw); double X[8], Y[8];
      for (int i = 0; i < 8; i++) { double dx = p[i][0] - 168, dy = p[i][1] - 15; X[i] = 168 + dx * cw - dy * sn; Y[i] = 15 + dx * sn + dy * cw; }
      for (int i = 0; i < 6; i++) line(X[i], Y[i], X[i + 1], Y[i + 1]); line(X[3], Y[3], X[6], Y[6]);                       /* the sky turns about Polaris */
      for (int i = 0; i < 8; i++) star((int)lround(X[i]), (int)lround(Y[i]), 2);
      for (int i = 1; i < 9; i++) { double dx = 112 + i * 6.2 - 168, dy = 39 - i * 2.7 - 15; dot(168 + dx * cw - dy * sn, 15 + dx * sn + dy * cw); }
      label(126, 12, "Polaris"); label(14, 30, "Big Dipper"); break; }
    case AP_FIND_M31: { static const int p[5][2] = {{120,18},{137,35},{152,26},{168,45},{184,30}};
      for (int i = 0; i < 4; i++) line(p[i][0], p[i][1], p[i + 1][0], p[i + 1][1]);
      for (int i = 0; i < 5; i++) star(p[i][0], p[i][1], 2);
      puff_w = .08; puff(52, 42, 12, 4, 120); puff_w = 0; for (int x = 62; x < 130; x += 6) gfx_hline(x, x + 2, 42 - (x - 62) / 6, 0);
      label(44, 50, "M31"); label(124, 10, "Cassiopeia"); break; }
  }
}

/* ---- stars, nebulae and galaxies ---- */
static double smooth(double u) { return u <= 0 ? 0 : u >= 1 ? 1 : u * u * (3 - 2 * u); }
static void tag(int x, int y, const char *s) { int w = gfx_text_w(&jy_fontS, s); gfx_fill(x - 1, y - 1, w + 2, 8, 2); label(x, y, s); }     /* a name on a dark patch, readable over the Milky Way */
/* ---- Shaula (Lambda Scorpii) segment: a glowing blue star with diffraction spikes ---- */
static void glow(int cx, int cy, double R, double peak) {
  for (int y = -(int)R; y <= (int)R; y++) for (int x = -(int)R; x <= (int)R; x++) { double d = sqrt((double)(x * x + y * y)) / R; if (d >= 1) continue; double v = peak * (1 - d) * (1 - d); lit(cx + x, cy + y, v); }
}
static void bright_star(int cx, int cy, double r, double halo, int spike) {
  glow(cx, cy, halo, 1.0);
  for (int y = -(int)r; y <= (int)r; y++) for (int x = -(int)r; x <= (int)r; x++) if (x * x + y * y <= r * r) gfx_px(cx + x, cy + y, 0);
  gfx_hline(cx - spike, cx + spike, cy, 0); gfx_vline(cx, cy - spike, cy + spike, 0);
  gfx_hline(cx - spike / 2, cx + spike / 2, cy - 1, 0); gfx_hline(cx - spike / 2, cx + spike / 2, cy + 1, 0);
  gfx_vline(cx - 1, cy - spike / 2, cy + spike / 2, 0); gfx_vline(cx + 1, cy - spike / 2, cy + spike / 2, 0);
}
/* ---- Shaula in 3D. The view comes from art_view(): yaw turns the scene about the vertical axis, pitch tips it, zoom scales it.
   World axes: x right, y away from the viewer, z up. ---- */
static void view_rot(double x, double y, double z, double yaw, double pit, double *ox, double *oy, double *oz) {
  double x1 = x * cos(yaw) - y * sin(yaw), y1 = x * sin(yaw) + y * cos(yaw);
  *ox = x1; *oy = y1 * cos(pit) - z * sin(pit); *oz = y1 * sin(pit) + z * cos(pit);
}
static void view_unrot(double x, double y, double z, double yaw, double pit, double *ox, double *oy, double *oz) {
  double y1 = y * cos(pit) + z * sin(pit), z1 = -y * sin(pit) + z * cos(pit);
  *ox = x * cos(yaw) + y1 * sin(yaw); *oy = -x * sin(yaw) + y1 * cos(yaw); *oz = z1;
}
static void tag3(int x, int y, const char *s) { int w = gfx_text_w(&jy_fontS, s); if (x + w > 190) x = 190 - w; if (x < 1) x = 1; if (y < 10) y = 10; if (y > 52) y = 52;
  gfx_fill(x - 1, y - 1, w + 2, 8, 2); gfx_text(&jy_fontS, x, y, s, 0); }
static void spot3(int x, int y, int r, double halo, int spike) { if (x < -40 || x > 232 || y < -20 || y > 84) return; bright_star(x, y, r, halo, spike); }

/* the star itself: a turning, slightly flattened ball. Poles run hotter (gravity darkening), the edge is dimmer, the surface boils */
static void star3d(double t) {
  double R = 21 * ZM * (1 + .035 * sin(t * 2.4)), f = .86, yw = VYAW, pit = VPITCH; int cx = 96, cy = 37, h = (int)R + 1;
  glow(cx, cy, R + 13, .5);
  double dx, dy, dz; view_unrot(0, 1, 0, yw, pit, &dx, &dy, &dz);
  for (int py = -h; py <= h; py++) for (int px = -h; px <= h; px++) {
    double ox, oy, oz; view_unrot(px / R, -3, -py / R, yw, pit, &ox, &oy, &oz);
    double A = dx * dx + dy * dy + dz * dz / (f * f), B = ox * dx + oy * dy + oz * dz / (f * f), C = ox * ox + oy * oy + oz * oz / (f * f) - 1, D = B * B - A * C;
    if (D < 0) continue;
    double s = (-B - sqrt(D)) / A, X = ox + s * dx, Y = oy + s * dy, Z = oz + s * dz;
    double nx = X, ny = Y, nz = Z / (f * f), nl = sqrt(nx * nx + ny * ny + nz * nz); nx /= nl; ny /= nl; nz /= nl;
    double nv = -(nx * dx + ny * dy + nz * dz); if (nv < 0) nv = 0;
    double lon = atan2(Y, X) + t * .9, cl = sqrt(1 - nz * nz);
    double nse = fbm(cl * cos(lon) * 3 + 5, cl * sin(lon) * 3 + 5, nz * 3 + t * .15);
    double b = 1.3 * (.2 + .8 * pow(nv, .7)) * (.75 + .25 * fabs(nz)) * (.5 + nse);
    lit3(cx + px, cy + py, b);
  }
  tag3(2, 11, "Shaula Aa"); tag3(2, 40, "flattening"); tag3(2, 47, "exaggerated");
}
/* the system: the close pair and the far companion on tilted orbits (schematic) */
static void orbits3d(double t) {
  double yw = VYAW + .35, pit = VPITCH + .95, K = ZM; double inc1 = .45, inc2 = -.7;
  typedef struct { double sx, sy, dep, r; int kind; } body;
  body B[3]; int n = 0;
  #define PJ(X, Y, Z, SX, SY, DEP) { double a_, b_, c_; view_rot(X, Y, Z, yw, pit, &a_, &b_, &c_); double sc_ = 1 / (1 + b_ * .004); SX = 96 + a_ * sc_ * K; SY = 37 - c_ * sc_ * K * .8; DEP = b_; }
  for (int k = 0; k < 140; k++) { double u = k * .04488, x = 22 * (cos(u) - .26), y = 22 * .966 * sin(u), sx, sy, dp;
    PJ(x, y * cos(inc1), y * sin(inc1), sx, sy, dp); if (sx >= 0 && sx < 192 && sy > 9 && sy < 64) gfx_px((int)lround(sx), (int)lround(sy), 0); }
  for (int k = 0; k < 220; k++) { double u = k * .02856, x = 58 * cos(u), y = 58 * sin(u), sx, sy, dp;
    PJ(x, y * cos(inc2), y * sin(inc2), sx, sy, dp); if (sx >= 0 && sx < 192 && sy > 9 && sy < 64) gfx_px((int)lround(sx), (int)lround(sy), 0); }
  double E = kepler(fmod(t * 1.1, 6.2832), .26), px = 22 * (cos(E) - .26), py = 22 * .966 * sin(E), ph = t * .13 + 1.3;
  { double sx, sy, dp; PJ(-px * .12, -py * .12 * cos(inc1), -py * .12 * sin(inc1), sx, sy, dp); B[n++] = (body){ sx, sy, dp, 4.6, 0 }; }
  { double sx, sy, dp; PJ(px * .88, py * .88 * cos(inc1), py * .88 * sin(inc1), sx, sy, dp); B[n++] = (body){ sx, sy, dp, 2.2, 1 }; }
  { double x = 58 * cos(ph), y = 58 * sin(ph), sx, sy, dp; PJ(x, y * cos(inc2), y * sin(inc2), sx, sy, dp); B[n++] = (body){ sx, sy, dp, 3.2, 2 }; }
  for (int i = 0; i < 3; i++) for (int j = i + 1; j < 3; j++) if (B[j].dep > B[i].dep) { body q = B[i]; B[i] = B[j]; B[j] = q; }          /* far ones first */
  for (int i = 0; i < 3; i++) { double sc = 1 / (1 + B[i].dep * .004) * (K < 1 ? K : (1 + (K - 1) * .5)); int r = (int)lround(B[i].r * sc); if (r < 1) r = 1; if (r > 9) r = 9;
    spot3((int)lround(B[i].sx), (int)lround(B[i].sy), r, 3 + 3 * r, 3 + 3 * r);
    if (B[i].kind == 1) tag3((int)B[i].sx + 5, (int)B[i].sy - 9, "Aa2"); if (B[i].kind == 2) tag3((int)B[i].sx + 5, (int)B[i].sy - 9, "B"); if (B[i].kind == 0) tag3((int)B[i].sx - 22, (int)B[i].sy + 8, "Aa1"); }
  tag3(2, 47, "schematic"); tag3(2, 11, "3 stars");
  #undef PJ
}
/* Shaula and Lesath in space, about 1 ly = 4 px. Turn it to see they only look close together from Earth */
static void eyes3d(double t) {
  double yw = VYAW + .9, pit = VPITCH + .3, K = 4.3 * ZM; (void)t;
  static const double S[3] = { 0, 0, 0 }, L[3] = { 5.6, 5, -2 };
  #define PJ2(X, Y, Z, SX, SY, DEP) { double a_, b_, c_; view_rot((X) - 2.8, (Y) - 2.5, (Z) + 1, yw, pit, &a_, &b_, &c_); SX = 96 + a_ * K; SY = 34 - c_ * K; DEP = b_; }
  double sx0, sy0, d0, sx1, sy1, d1, ex, ey, de;
  PJ2(S[0], S[1], S[2], sx0, sy0, d0); PJ2(L[0], L[1], L[2], sx1, sy1, d1); PJ2(0, -30, 0, ex, ey, de);
  for (int k = 0; k <= 30; k++) { double u = k / 30.0; if (k % 2) continue; gfx_px((int)lround(sx0 + (ex - sx0) * u), (int)lround(sy0 + (ey - sy0) * u), 0); }        /* the way to Earth */
  for (int k = 0; k <= 24; k++) { double u = k / 24.0; if (k % 3 == 2) continue; gfx_px((int)lround(sx0 + (sx1 - sx0) * u), (int)lround(sy0 + (sy1 - sy0) * u), 0); }
  gfx_fill((int)lround(ex) - 1, (int)lround(ey) - 1, 3, 3, 0);
  tag3((int)ex - 6, (int)ey + 4, "to Earth 570 ly");
  int a = d0 > d1, r0 = 5, r1 = 3;
  for (int pass = 0; pass < 2; pass++) { int first = (pass == 0) == (a != 0); if (first) spot3((int)lround(sx0), (int)lround(sy0), r0, 20, 18); else spot3((int)lround(sx1), (int)lround(sy1), r1, 13, 11); }
  tag3((int)lround(sx0) - 38, (int)lround(sy0) + 7, "Shaula"); tag3((int)lround(sx1) + 8, (int)lround(sy1) + 5, "Lesath");
  tag3((int)lround((sx0 + sx1) / 2) - 8, (int)lround((sy0 + sy1) / 2) - 14, "~8 ly");
  #undef PJ2
}
void art_shaula3d(int which) {
  dark(26);
  if (which == AS_STAR) star3d(AT); else if (which == AS_ORBITS) orbits3d(AT); else eyes3d(AT);
}

void art_deep(int which) {
  double t = AT;
  if (which == AD_HR) {                          /* star diagram: brightness against temperature, with the Sun's life as a moving dot */
    gfx_clear(); seed = 9; gfx_vline(12, 10, 54, 2); gfx_hline(12, 188, 54, 2);
    for (int i = 0; i < 170; i++) { double u = rnd(100) / 100.0; int x = rnd(9), y = rnd(7); gfx_px((int)(22 + u * 150 + x - 4), (int)(14 + u * 36 + y - 3), 2); }
    for (int i = 0; i < 40; i++) { int x = rnd(30), y = rnd(10); gfx_px(130 + x, 18 + y, 2); }
    for (int i = 0; i < 25; i++) { int x = rnd(30), y = rnd(7); gfx_px(40 + x, 43 + y, 2); }
    gfx_text(&jy_fontS, 110, 10, "giants", 2); gfx_text(&jy_fontS, 30, 34, "dwarfs", 2); gfx_text(&jy_fontS, 78, 22, "main line", 2);
    gfx_text(&jy_fontS, 14, 56, "hot", 2); gfx_text(&jy_fontS, 100, 56, "cool", 2); gfx_text(&jy_fontS, 2, 10, "L", 2);
    { static const double K[6][2] = {{97,33},{97,33},{146,21},{136,19},{52,45},{52,45}}; static const double T[6] = {0, 2.5, 5, 6, 7.5, 9.5};    /* main line -> red giant -> white dwarf */
      double u = fmod(t, 11); int k = 0; while (k < 4 && u > T[k + 1]) k++; double w = u > T[5] ? 1 : smooth((u - T[k]) / (T[k + 1] - T[k]));
      double x = K[k][0] + (K[k + 1][0] - K[k][0]) * w, y = K[k][1] + (K[k + 1][1] - K[k][1]) * w;
      for (int i = 1; i <= 8; i++) { double v = u - i * .25, ww; if (v < 0) break; int kk = 0; while (kk < 4 && v > T[kk + 1]) kk++; ww = v > T[5] ? 1 : smooth((v - T[kk]) / (T[kk + 1] - T[kk]));
        gfx_px((int)(K[kk][0] + (K[kk + 1][0] - K[kk][0]) * ww), (int)(K[kk][1] + (K[kk + 1][1] - K[kk][1]) * ww), 2); }
      gfx_fill((int)x - 3, (int)y - 3, 7, 7, 0); gfx_fill((int)x - 2, (int)y - 2, 5, 5, 2); gfx_text(&jy_fontS, (int)x + 6 > 160 ? (int)x - 22 : (int)x + 6, (int)y - 4, "Sun", 2); }
    return;
  }
  dark(30);
  switch (which) {
    case AD_PLEIADES: { static const int p[7][3] = {{82,34,3},{98,40,4},{110,28,2},{74,46,2},{90,22,2},{112,44,3},{66,32,2}}; puff_w = .12;
      for (int i = 0; i < 7; i++) { puff(p[i][0], p[i][1], 8, 6, 35); star(p[i][0], p[i][1], p[i][2]); } puff_w = 0; break; }
    case AD_GLOBULAR: puff_w = .55; puff(96, 37, 44, 26, 1500); puff_w = 1.1; puff(96, 37, 14, 11, 700); puff_w = 0; break;
    case AD_ORION_NEB: puff_w = .06; puff(96, 37, 38, 24, 800); puff(86, 33, 22, 12, 500); puff(110, 45, 18, 10, 250); puff_w = 0; star(94, 36, 3); star(101, 40, 2); break;
    case AD_HORSEHEAD: for (int i = 0; i < 1700; i++) { int x = 20 + rnd(152), y = 12 + rnd(50); if (i % 9 == 0 && sin(t * 1.5 + i) > .6) continue; dot(x, y); }
      for (int y = 14; y < 64; y++) { int w = y < 26 ? 8 + (y - 14) : y < 34 ? 26 - (y - 26) : 12 + (y - 34) / 2; gfx_hline(92 - w / 2, 92 + w / 2 + (y < 30 ? 10 : 0), y, 2); } gfx_fill(96, 19, 3, 3, 0); break;
    case AD_PILLARS: { static const int c[3][3] = {{68,18,13},{96,28,11},{122,40,9}}; puff_w = .05; puff(96, 36, 90, 28, 900); puff_w = 0;
      for (int p = 0; p < 3; p++) for (int y = c[p][1]; y < 64; y++) { int w = c[p][2] + (int)(3 * sin(y * .4 + p)) + (y - c[p][1]) / 6;
        gfx_hline(c[p][0] - w / 2, c[p][0] + w / 2, y, 2); dot(c[p][0] - w / 2 - 1, y); dot(c[p][0] + w / 2 + 1, y); } break; }
    case AD_RING: { double k = 1 + .035 * sin(t * 1.4);                                                    /* the shell breathes, the white dwarf flickers */
      for (int i = 0; i < 1100; i++) { double a = rnd(628) / 100.0 + t * .04, r = rnd(100); r = 1 + (r - 50) / 300.0; dot(96 + 30 * k * r * cos(a), 37 + 20 * k * r * sin(a)); }
      if (sin(t * 9) > -.4) dot(96, 37); puff_w = .08; puff(96, 37, 14, 9, 60); puff_w = 0; break; }
    case AD_CRAB: puff_w = .05; puff(96, 37, 38, 22, 450); puff_w = 0; for (int i = 0; i < 14; i++) { double a = i * .45, x = 96, y = 37;
        for (int k = 0; k < 6; k++) { double nx = x + 6 * cos(a), ny = y + 3.6 * sin(a); nx += rnd(5) - 2 + .8 * sin(t * 2 + i + k); ny += rnd(5) - 2 + .8 * cos(t * 2.3 + i * 2 + k); line(x, y, nx, ny); x = nx; y = ny; } }
      if (frac1(t * 1.6) < .18) star(96, 37, 3); else dot(96, 37); break;                                  /* the pulsar at the heart */
    case AD_SUPERNOVA: { double u = frac1(t / 7), R = 4 + 40 * u; int n = (int)(900 * (1 - .7 * u));
      puff(96, 37, R, R * .8, n); for (int i = 0; i < 40; i++) { double a = rnd(628) / 100.0, r = R * (.8 + rnd(40) / 100.0); if (rnd(100) > 100 - (int)(u * 70)) continue; line(96 + r * cos(a), 37 + r * .8 * sin(a), 96 + (r + 9) * cos(a), 37 + (r + 9) * .8 * sin(a)); }
      if (u < .12) for (int r = 0; r < 14 * (1 - u / .12) + 3; r += 2) oval(96, 37, r + 2, r + 2, 0, 40); break; }
    case AD_PULSAR: { double ang = t * 3.2, ax = sin(.5), ay = -cos(.5), phi = .85, cp = cos(phi), sp = sin(phi), vx = -ay, vy = ax;       /* beams sweep around a tilted axis like a lighthouse */
      double dx = ax * cp + vx * sp * 0, bz = sp * cos(ang), bx = ax * cp + (0) + vx * sp * sin(ang), by = ay * cp + vy * sp * sin(ang); (void)dx;
      ball(96, 37, 9, 0, -.5, .8); for (int s = -1; s <= 1; s += 2) { for (int i = -2; i <= 2; i++) line(96, 37, 96 + s * (bx * 46 + i * 1.5), 37 + s * (by * 36 + i)); if (s * bz > .93) for (int r = 3; r < 26; r += 5) oval(96, 37, r, r, 0, 40); }
      oval(96, 37, 26, 8, 0, 120); break; }
    case AD_BLACKHOLE: for (int i = 0; i < 1500; i++) { double r = 20 + rnd(rnd(30) + 1), a = rnd(628) / 100.0 + t * .9 * pow(20 / r, 1.5), x = 96 + r * 1.7 * cos(a), y = 37 + r * .28 * sin(a);
        if ((sin(a) > 0 || fabs(x - 96) > 15) && !(cos(a) < -.2 && i % 3 == 0 && sin(t * 5 + i) > .3)) dot(x, y); }
      for (int i = 0; i < 500; i++) { double a = 3.14159 + rnd(314) / 100.0, r = 16 + rnd(6) + .5 * sin(t * 3 + i); dot(96 + r * cos(a), 37 + r * sin(a)); } ball(96, 37, 13, 0, 0, 0); gfx_hline(60, 132, 41, 0); break;
    case AD_MILKYWAY: for (int i = 0; i < 1600; i++) { double r = rnd(1000) / 1000.0, a = (i & 1) * 3.14159 + r * 7 + t * .14 * (1 + .12 * (1 - r)); a += (rnd(100) - 50) / 130.0 * (1 - r * .5); dot(96 + r * 88 * cos(a), 37 + r * 25 * sin(a)); }
      for (int i = 0; i < 200; i++) { int x = rnd(17), y = rnd(7); dot(88 + x, 34 + y); } break;
    case AD_MW_SIDE: puff_w = .1; puff(96, 37, 92, 6, 1500); puff(96, 37, 20, 14, 700); puff_w = 0; { double sy = 37 + 5 * sin(t * .8);                  /* the Sun bobs through the disk as it orbits */
        gfx_fill(140, (int)sy, 3, 3, 0); line(141, sy - 2, 150, 20); label(146, 11, "Sun"); } break;
    case AD_ANDROMEDA: spiral(96, 37, 52, .34, -.4, 1500, .22); puff_w = .2; puff(96, 37, 12, 6, 350); puff_w = 0; ball(96, 37, 3, 3, 0, 1);
      ball(96 + 30 * cos(t * .6 + 1), 37 + 14 * sin(t * .6 + 1), 2, 0, 0, 1); ball(96 + 40 * cos(t * .35 + 4), 37 + 16 * sin(t * .35 + 4), 1, 0, 0, 1); break;
    case AD_COLLISION: { double ph = t * .35, d = 14 + 36 * (.5 + .5 * cos(ph)), al = t * .22, mx = 97, my = 38, ox = d * .5 * cos(al), oy = d * .27 * sin(al);
      spiral(mx - ox - 6, my - oy, 36, .45, .5, 800, .4); spiral(mx + ox + 6, my + oy, 30, .5, -.6, 600, -.35);
      for (int i = 0; i < 160; i++) { double u = hr(i), x = mx - ox + 2 * ox * u, y = my - oy + 2 * oy * u + 10 * sin(u * 3.1416) * (hr(i + 50) - .5) * (1 + .4 * sin(t * 1.5 + i)); if (hr(i + 90) < .75) dot(x, y); } break; }
    case AD_WHIRLPOOL: for (int i = 0; i < 1500; i++) { double r = rnd(1000) / 1000.0, a = (i & 1) * 3.14159 + r * 7 + t * .2; a += (rnd(60) - 30) / 100.0; dot(80 + r * 48 * cos(a), 38 + r * 25 * sin(a)); }
      puff_w = .15; puff(80, 38, 7, 5, 200); puff(146 + 3 * cos(t * .3), 20 + 2 * sin(t * .3), 13, 9, 300); puff_w = 0; break;
    case AD_SOMBRERO: puff_w = .03; puff(96, 35, 42, 22, 900); puff_w = 0; gfx_hline(30, 162, 40, 2); gfx_hline(36, 156, 41, 2); oval(96, 37, 70, 9, 0, 300); oval(96, 37, 64, 7, 0, 200);
      for (int i = 0; i < 40; i++) { double a = hr(i) * 6.2832 + t * (.5 + hr(i + 5)), r = 56 + 12 * hr(i + 9); if (sin(a) > 0) dot(96 + r * cos(a) * 1.1, 37 + r * .13 * sin(a)); } break;
    case AD_QUASAR: oval(96, 37, 40, 9, -.3, 260); oval(96, 37, 26, 6, -.3, 180); ball(96, 37, 7, 3, 0, 1);
      for (int i = 0; i < 60; i++) { double r = 18 + 24 * hr(i), a = hr(i + 70) * 6.2832 + t * 1.6 * pow(20 / r, 1.5), x = r * cos(a), y = r * .23 * sin(a); dot(96 + x * cos(.3) + y * sin(.3), 37 - x * sin(.3) + y * cos(.3)); }
      for (int s = -1; s < 2; s += 2) { for (int i = 10; i < 56; i++) { int j = rnd(3); dot(96 + s * i * .45 + j - 1, 37 - s * i * .5); }
        for (int k = 0; k < 4; k++) { double u = frac1(t * .45 + k * .25), r = 10 + 46 * u; ball(96 + s * r * .45, 37 - s * r * .5, 2 - (u > .6), 0, 0, 1); } } break;
    case AD_STARSIZES: { static const struct { const char *n; double r; } S[6] = {{"Sun",1},{"Sirius",1.7},{"Arcturus",25},{"Rigel",79},{"Antares",680},{"Betelgeuse",764}};
      double rp[6], tot = 0; for (int i = 0; i < 6; i++) { rp[i] = 2 + 6.2 * log10(S[i].r); tot += 2 * rp[i] + 6; } double x = (192 - tot + 6) / 2;
      int end[2] = {-9, -9};                                                                                            /* names alternate above and below, never overlapping */
      for (int i = 0; i < 6; i++) { x += rp[i]; ball((int)x, 33, (int)rp[i], 0, -.4, .9); int w = gfx_text_w(&jy_fontS, S[i].n), row = i & 1, lx = (int)x - w / 2; if (lx < end[row] + 3) lx = end[row] + 3;
        gfx_text(&jy_fontS, lx, row ? 11 : 56, S[i].n, 0); end[row] = lx + w; x += rp[i] + 6; } break; }
    case AD_BINARY: { double M = t * .55, E = kepler(fmod(M, 6.2832), .45), X = 62 * (cos(E) - .45), Y = 62 * sqrt(1 - .45 * .45) * sin(E) * .62;      /* two stars around their common centre */
      for (int k = 0; k < 120; k++) { double u = k * .0524; double ox = 62 * (cos(u) - .45), oy = 62 * .893 * sin(u) * .62; dot(96 - ox * .33, 37 - oy * .33); dot(96 + ox * .67, 37 + oy * .67); }
      globe((int)lround(96 - X * .33), (int)lround(37 - Y * .33), 11, G_SUN, 0, t * .3, 0, 0, 1); globe((int)lround(96 + X * .67), (int)lround(37 + Y * .67), 5, G_SUN, 0, t * .5, 0, 0, 1);
      dot(96, 37); dot(95, 37); dot(97, 37); dot(96, 36); dot(96, 38); break; }
    case AD_TRANSIT: { double ph = t * .55, px = 54 + 34 * sin(ph), z = cos(ph), d = fabs(px - 54), R = 17, r = 6;                 /* a planet crosses its star: the light dips */
      globe(54, 36, 17, G_SUN, 0, t * .2, 0, 0, 1);
      if (z > 0 || d > R + r) { double fx = px, fy = 36 - 2 * cos(ph + .3);
        for (int y = -6; y <= 6; y++) for (int x = -6; x <= 6; x++) if (x * x + y * y <= 36) { int X = (int)fx + x, Y = (int)fy + y, inside = (X - 54) * (X - 54) + (Y - 36) * (Y - 36) <= 289;
          if (z > 0 || !inside) gfx_px((int)lround(zx(X)), (int)lround(zy(Y)), x * x + y * y > 25 && !inside ? 0 : 2); } }
      gfx_hline(112, 188, 52, 0); gfx_vline(112, 14, 52, 0); label(116, 10, "brightness"); label(150, 55, "time");
      double py0 = -1; for (int k = 0; k <= 70; k++) { double p2 = ph - (70 - k) * .045, x2 = 54 + 34 * sin(p2), z2 = cos(p2), d2 = fabs(x2 - 54), dep = 0;
        if (z2 > 0 && d2 < R + r) dep = d2 <= R - r ? 1 : (R + r - d2) / (2 * r); double yy = 26 + dep * 9;
        if (py0 >= 0) gfx_line(112 + k - 1 + 1, (int)py0, 112 + k + 1, (int)yy, 0); py0 = yy; } gfx_fill(112 + 70, (int)py0 - 1, 3, 3, 0); break; }
    case AD_HELIX: { double k = 1 + .03 * sin(t * 1.3);
      for (int i = 0; i < 1500; i++) { double a = rnd(628) / 100.0 + t * .02, r = 21 + 8 * rnd(1000) / 1000.0; dot(96 + r * 1.35 * k * cos(a), 37 + r * k * sin(a)); }
      for (int i = 0; i < 34; i++) { double a = i * 2.399 + t * .05, r = 14 + (hsh(i, 1, 4) & 255) / 255.0 * 6; line(96 + r * 1.35 * cos(a), 37 + r * sin(a), 96 + (r + 3) * 1.35 * cos(a), 37 + (r + 3) * sin(a)); }
      puff_w = .05; puff(96, 37, 52, 38, 140); puff_w = 0; if (sin(t * 7) > -.5) star(96, 37, 2); else dot(96, 37); break; }
    case AD_TRIANGULUM: spiral(96, 37, 54, .55, .3, 1700, .26); puff_w = .2; puff(96, 37, 10, 6, 300); puff_w = 0; ball(96, 37, 3, 3, 0, 1);
      for (int i = 0; i < 20; i++) { double r = .3 + .65 * hr(i), a = (i & 1) * 3.14159 + r * 8 + t * .26, x = r * 54 * cos(a), y = r * 54 * .55 * sin(a);          /* glowing star-forming knots */
        star((int)lround(96 + x * cos(.3) - y * sin(.3)), (int)lround(37 + x * sin(.3) + y * cos(.3)), i % 5 == 0); } break;
    case AD_LMC: puff_w = .04; puff(100, 38, 62, 26, 1500); puff(80, 40, 40, 17, 700); puff_w = 0;
      for (int i = 0; i < 260; i++) { double u = (rnd(1000) - 500) / 500.0, w = (rnd(100) - 50) / 100.0; dot(96 + u * 44 + w * 3, 40 + u * 7 + w * 5); }                       /* the bar */
      puff_w = .3; puff(58, 24, 9, 6, 300); puff_w = 0; label(46, 12, "Tarantula"); puff(160, 52, 9, 6, 260); label(152, 44, "SMC"); break;
    case AD_CENA: { puff_w = .02; puff(96, 37, 46, 33, 1800); puff_w = 0;
      for (int y = 33; y <= 36; y++) gfx_hline(46, 146, y, 2);                                                                                      /* dust lane */
      for (int s2 = -1; s2 <= 1; s2 += 2) { for (int i = 8; i < 60; i += 2) { double j = (hsh(i, 5, s2 + 2) % 3) - 1; dot(96 + s2 * i * .9 + j * (i / 20), 37 - s2 * i * .35 + j); }
        for (int k = 0; k < 4; k++) { double u = frac1(t * .3 + k * .25), r = 10 + 46 * u; ball((int)lround(96 + s2 * r * .9), (int)lround(37 - s2 * r * .35), 2 - (u > .6), 0, 0, 1); } }
      ball(96, 37, 3, 3, 0, 1); break; }
    case AD_SHAULA: { double pr = 6.2 + .9 * sin(t * 2.4);                                                   /* a Beta Cephei star: it swells and shrinks */
      for (int i = 0; i < 90; i++) { double a = hr(i) * 6.2832, r = 30 + 60 * hr(i + 200); dot(96 + r * cos(a) * 1.4, 37 + r * sin(a) * .7); }
      bright_star(96, 36, pr, 26 + 2 * sin(t * 2.4), 34);
      tag(2, 47, "Lambda Scorpii"); tag(2, 11, "Scorpius"); tag(150, 11, "mag 1.62"); break; }
    case AD_CATSEYES: { for (int i = 0; i < 900; i++) { double u = (rnd(1000) - 500) / 500.0, w = (rnd(200) - 100) / 100.0; dot(96 + u * 92 + w * 3, 40 - u * 12 + w * 9 * (1 - .5 * fabs(u))); }   /* the Milky Way behind */
      bright_star(64, 34, 5.2 + .6 * sin(t * 2.4), 20, 24); bright_star(130, 38, 3.4, 14, 15);
      tag(36, 46, "Shaula"); tag(137, 46, "Lesath");
      gfx_hline(64, 130, 19, 0); gfx_vline(64, 16, 22, 0); gfx_vline(130, 16, 22, 0); tag(70, 10, "about half a degree"); break; }
    case AD_SHAULA3: { double M = t * 1.1, E = kepler(fmod(M, 6.2832), .26), ex = 30 * (cos(E) - .26), ey = 30 * sqrt(1 - .26 * .26) * sin(E) * .55;      /* the close pair: 5.95 day orbit */
      double cx = 66, cy = 34;
      for (int k = 0; k < 90; k++) { double u = k * .0698, ox = 30 * (cos(u) - .26), oy = 30 * .966 * sin(u) * .55; dot(cx - ox * .12, cy - oy * .12); dot(cx + ox * .88, cy + oy * .88); }
      bright_star((int)lround(cx - ex * .12), (int)lround(cy - ey * .12), 6, 17, 16); ball((int)lround(cx + ex * .88), (int)lround(cy + ey * .88), 3, 0, 0, 1);
      double ph = t * .12 + 1.3; for (int k = 0; k < 160; k++) { double u = k * .0393; dot(cx + 58 * cos(u), cy + 22 * sin(u)); }                          /* the wide companion */
      bright_star((int)lround(cx + 58 * cos(ph)), (int)lround(cy + 22 * sin(ph)), 3, 11, 9);
      tag(128, 12, "close pair"); tag(128, 20, "6 day orbit"); tag(128, 32, "companion"); tag(128, 40, "(Shaula B)"); break; }
    case AD_M87: puff_w = .02; puff(84, 42, 44, 34, 2000); puff_w = 0; ball(84, 42, 4, 3, 0, 1);
      for (int i = 6; i < 90; i++) { double j = (hsh(i, 7, 7) % 3) - 1; dot(84 + i * .95 + j * (i / 25.0), 42 - i * .5 + j); }
      for (int k = 0; k < 5; k++) { double u = frac1(t * .4 + k * .2), r = 8 + 80 * u; ball((int)lround(84 + r * .95), (int)lround(42 - r * .5), 2 - (u > .55), 0, 0, 1); }
      label(150, 11, "jet"); break;
  }
}

/* ---- Moon at a given age in days since new moon (northern-hemisphere view) ---- */
void art_moon(double age) {
  double k = cos(age / 29.530588853 * 6.283185);
  dark(0);
  for (int y = -22; y <= 22; y++) { double w = sqrt(484.0 - y * y);
    for (int x = -(int)w; x <= (int)w; x++) { int on = age < 14.765 ? x > k * w : x < -k * w; if (on) gfx_px(36 + x, 36 + y, 0); }
    gfx_px(36 - (int)w, 36 + y, 1); gfx_px(36 + (int)w, 36 + y, 1); }
}

/* ---- relative planet sizes ---- */
void art_sizes(void) {
  static const struct { const char *n; int km, x; } P[] = {{"Me",2440,8},{"V",6052,20},{"E",6371,34},{"Ma",3390,48},{"J",69911,77},{"S",58232,124},{"U",25362,159},{"N",24622,180}};
  dark(0);
  for (int i = 0; i < 8; i++) {
    int r = P[i].km * 21 / 69911; if (r < 1) r = 1;
    if (r > 4) ball(P[i].x, 33, r, 0, -.6, .7);
    else for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r / 2) gfx_px(P[i].x + x, 33 + y, 0);
    label(P[i].x - 3, 56, P[i].n);
  }
}

/* ---- constellations from catalogue positions (RA hours, Dec degrees, magnitude) ---- */
typedef struct { double ra, dec, mag; } Star;
typedef struct { const char *bright; int n; Star s[16]; const char *lines; } Con;   /* lines: pairs of letters, a = star 0 */
static const Con CONS[] = {
 {"Rigel",8,{{5.919,7.41,.5},{5.242,-8.2,.1},{5.419,6.35,1.6},{5.796,-9.67,2.1},{5.679,-1.94,1.8},{5.604,-1.2,1.7},{5.533,-.3,2.2},{5.585,9.93,3.4}},"ahhcaecgefgfedgb"},
 {"Alioth",7,{{11.062,61.75,1.8},{11.031,56.38,2.4},{11.897,53.69,2.4},{12.257,57.03,3.3},{12.9,55.96,1.8},{13.399,54.93,2.2},{13.792,49.31,1.9}},"abbccddadeeffg"},
 {"Polaris",7,{{2.53,89.26,2},{17.537,86.59,4.4},{16.766,82.04,4.2},{15.734,77.79,4.3},{14.845,74.16,2.1},{15.345,71.83,3},{16.292,75.76,4.9}},"abbccddeeffggd"},
 {"Schedar",5,{{.153,59.15,2.3},{.675,56.54,2.2},{.945,60.72,2.5},{1.43,60.24,2.7},{1.907,63.67,3.4}},"abbccdde"},
 {"Deneb",5,{{20.69,45.28,1.25},{20.37,40.26,2.2},{20.77,33.97,2.5},{19.75,45.13,2.9},{19.512,27.96,3.1}},"abbebcbd"},
 {"Vega",5,{{18.616,38.78,0},{18.746,37.6,4.3},{18.908,36.9,4.3},{18.982,32.69,3.2},{18.835,33.36,3.5}},"abbccddeeb"},
 {"Regulus",9,{{10.14,11.97,1.4},{10.122,16.76,3.5},{10.333,19.84,2.1},{10.278,23.42,3.4},{9.879,26.01,3.9},{9.764,23.77,3},{11.235,20.52,2.6},{11.237,15.43,3.3},{11.818,14.57,2.1}},"abbccddeefcgghgiihha"},
 {"Pollux",9,{{7.577,31.89,1.6},{7.755,28.03,1.1},{6.629,16.4,1.9},{6.732,25.13,3},{6.383,22.51,2.9},{6.248,22.51,3.3},{7.335,21.98,3.5},{7.068,20.57,3.8},{7.185,30.25,4.4}},"aiiddeefbgghhcab"},
 {"Aldebaran",8,{{4.599,16.51,.9},{5.438,28.61,1.7},{5.627,21.14,3},{4.478,15.87,3.4},{4.33,15.63,3.7},{4.382,17.54,3.8},{4.477,19.18,3.5},{4.011,12.49,3.4}},"caaddeeffggbeh"},
 {"Sirius",7,{{6.752,-16.72,-1.46},{6.378,-17.96,2},{6.977,-28.97,1.5},{7.14,-26.39,1.8},{7.402,-29.3,2.5},{6.339,-30.06,3},{7.063,-15.63,4.1}},"baaggaaddccfde"},
 {"Antares",15,{{16.091,-19.81,2.6},{16.006,-22.62,2.3},{15.981,-26.11,2.9},{16.49,-26.43,1.1},{16.353,-25.59,2.9},{16.598,-28.22,2.8},{16.836,-34.29,2.3},{16.864,-38.05,3},{16.91,-42.36,3.6},{17.203,-43.24,3.3},{17.622,-43,1.9},{17.793,-40.13,3},{17.708,-39.03,2.4},{17.56,-37.1,1.6},{17.513,-37.3,2.7}},"abbcbeeddffgghhiijjkkllmmnno"},
 {"Acrux",5,{{12.443,-63.1,.8},{12.795,-59.69,1.3},{12.519,-57.11,1.6},{12.252,-58.75,2.8},{12.356,-60.4,3.6}},"acbd"},
 {"Arcturus",7,{{14.261,19.18,-.05},{13.912,18.4,2.7},{14.531,30.37,3.6},{14.535,38.31,3},{15.032,40.39,3.5},{15.258,33.31,3.5},{14.75,27.07,2.4}},"abaggffeeddcca"},
 {"Spica",8,{{13.42,-11.16,1},{12.694,-1.45,2.7},{13.036,10.96,2.8},{13.578,-.6,3.4},{11.845,1.76,3.6},{12.927,3.4,3.4},{14.267,-6,4.1},{14.718,-5.66,3.9}},"cffbbebddadggh"},
 {"Nunki",9,{{18.403,-34.38,1.85},{18.35,-29.83,2.7},{18.466,-25.42,2.8},{18.762,-26.99,3.2},{18.921,-26.3,2.05},{19.116,-27.67,3.3},{19.044,-29.88,2.6},{18.097,-30.42,3},{18.293,-36.76,3.1}},"abbccddeeffggadgbhai"},
 {"Altair",8,{{19.846,8.87,.8},{19.771,10.61,2.7},{19.922,6.41,3.7},{19.425,3.11,3.4},{19.09,13.86,3},{20.188,-.82,3.2},{19.104,-4.88,3.4},{19.875,1.01,3.9}},"baacbeaddgchhf"},
 {"Markab",8,{{23.08,15.21,2.5},{23.063,28.08,2.4},{.14,29.09,2.1},{.22,15.18,2.8},{21.736,9.88,2.4},{22.691,10.83,3.4},{22.717,30.22,2.9},{22.17,6.2,3.5}},"abbccddaaffebgeh"},
 {"Capella",5,{{5.278,46,.1},{5.992,44.95,1.9},{5.995,37.21,2.6},{5.438,28.61,1.65},{4.95,33.17,2.7}},"abbccddeea"},
 {"Procyon",2,{{7.655,5.22,.4},{7.453,8.29,2.9}},"ab"},
 {"Hadar",8,{{14.66,-60.83,0},{14.064,-60.37,.6},{13.665,-53.47,2.3},{13.925,-47.29,2.55},{14.112,-36.37,2.06},{12.692,-48.96,2.2},{13.343,-36.71,2.75},{14.592,-42.16,2.3}},"abbccddecffgdh"}
};


/* named stars, so a constellation can label more than its brightest one: constellation, star letter (a = first), name */
static const struct { unsigned char c; char s; const char *n; } NM[] = {
  {0,'a',"Betelgeuse"},{0,'b',"Rigel"},{0,'c',"Bellatrix"},{0,'d',"Saiph"},{0,'f',"Alnilam"},
  {1,'a',"Dubhe"},{1,'b',"Merak"},{1,'e',"Alioth"},{1,'f',"Mizar"},{1,'g',"Alkaid"},
  {2,'a',"Polaris"},{2,'e',"Kochab"},
  {3,'a',"Caph"},{3,'b',"Schedar"},{3,'d',"Ruchbah"},
  {4,'a',"Deneb"},{4,'b',"Sadr"},{4,'e',"Albireo"},
  {5,'a',"Vega"},{5,'d',"Sulafat"},
  {6,'a',"Regulus"},{6,'c',"Algieba"},{6,'i',"Denebola"},
  {7,'a',"Castor"},{7,'b',"Pollux"},{7,'c',"Alhena"},
  {8,'a',"Aldebaran"},{8,'b',"Elnath"},
  {9,'a',"Sirius"},{9,'b',"Mirzam"},{9,'c',"Adhara"},{9,'d',"Wezen"},
  {10,'d',"Antares"},{10,'n',"Shaula"},{10,'k',"Sargas"},{10,'b',"Dschubba"},{10,'o',"Lesath"},{10,'a',"Graffias"},
  {11,'a',"Acrux"},{11,'b',"Mimosa"},{11,'c',"Gacrux"},
  {12,'a',"Arcturus"},{12,'g',"Izar"},{12,'d',"Seginus"},
  {13,'a',"Spica"},{13,'b',"Porrima"},{13,'c',"Vindemiatrix"},
  {14,'e',"Nunki"},{14,'a',"Kaus Australis"},{14,'g',"Ascella"},
  {15,'a',"Altair"},{15,'b',"Tarazed"},
  {16,'a',"Markab"},{16,'b',"Scheat"},{16,'c',"Alpheratz"},{16,'e',"Enif"},
  {17,'a',"Capella"},{17,'b',"Menkalinan"},{17,'d',"Elnath"},
  {18,'a',"Procyon"},{18,'b',"Gomeisa"},
  {19,'a',"Rigil Kentaurus"},{19,'b',"Hadar"},{19,'e',"Menkent"} };
int con_names(int c, int i, int *star, const char **name) {
  for (unsigned k = 0; k < sizeof NM / sizeof *NM; k++) if (NM[k].c == c && i-- == 0) { *star = NM[k].s - 'a'; *name = NM[k].n; return 1; }
  return 0;
}
int con_count(int c) { return CONS[c].n; }
void con_star(int c, int i, double *ra, double *dec, double *mag) { *ra = CONS[c].s[i].ra; *dec = CONS[c].s[i].dec; *mag = CONS[c].s[i].mag; }
const char *con_lines(int c) { return CONS[c].lines; }
void art_constellation(int ci) {
  const Con *c = &CONS[ci];
  dark(40);
  double v[16][3], m[3] = {0}, X[16], Y[16], x0 = 9, x1 = -9, y0 = 9, y1 = -9;
  for (int i = 0; i < c->n; i++) { double a = c->s[i].ra*.261799, d = c->s[i].dec*.0174533;
    v[i][0] = cos(d)*cos(a); v[i][1] = cos(d)*sin(a); v[i][2] = sin(d); for (int k = 0; k < 3; k++) m[k] += v[i][k]; }
  double ra = atan2(m[1],m[0]), de = atan2(m[2], hypot(m[0],m[1]));
  for (int i = 0; i < c->n; i++) {            /* gnomonic projection: north up, east left */
    double a = c->s[i].ra*.261799 - ra, d = c->s[i].dec*.0174533, q = sin(de)*sin(d) + cos(de)*cos(d)*cos(a);
    X[i] = -cos(d)*sin(a)/q; Y[i] = -(cos(de)*sin(d) - sin(de)*cos(d)*cos(a))/q;
    x0 = fmin(x0,X[i]); x1 = fmax(x1,X[i]); y0 = fmin(y0,Y[i]); y1 = fmax(y1,Y[i]); }
  double k = fmin(130/(x1-x0), 38/(y1-y0));
  for (int i = 0; i < c->n; i++) { X[i] = 96 + (X[i]-(x0+x1)/2)*k; Y[i] = 34 + (Y[i]-(y0+y1)/2)*k; }
  for (const char *l = c->lines; l[0] && l[1]; l += 2) { int a = l[0]-'a', b = l[1]-'a'; double n = hypot(X[b]-X[a], Y[b]-Y[a]);
    for (double t = 5; t < n-4; t += 3) gfx_px(lround(X[a]+(X[b]-X[a])*t/n), lround(Y[a]+(Y[b]-Y[a])*t/n), 0); }
  for (int i = 0; i < c->n; i++) { int x = lround(X[i]), y = lround(Y[i]), r = c->s[i].mag < 1 ? 3 : c->s[i].mag < 2.6 ? 2 : 1;
    for (int a = -r; a <= r; a++) for (int b = -r; b <= r; b++) if (a*a+b*b <= r*r+(r>1)) gfx_px(x+a, y+b, 0);
    if (c->s[i].mag < 1) { gfx_px(x-5,y,0); gfx_px(x+5,y,0); gfx_px(x,y-5,0); gfx_px(x,y+5,0); } }
  /* name every catalogued star that fits, brightest first, and never on top of another name */
  int order[16], nn = 0, st, rx[16], ry[16], rw[16], np = 0; const char *nm, *names[16];
  for (int k = 0; con_names(ci, k, &st, &nm) && nn < 16; k++) { order[nn] = st; names[nn] = nm; nn++; }
  for (int a = 1; a < nn; a++) { int t = order[a]; const char *tn = names[a]; int b = a; while (b && c->s[order[b-1]].mag > c->s[t].mag) { order[b] = order[b-1]; names[b] = names[b-1]; b--; } order[b] = t; names[b] = tn; }
  for (int k = 0; k < nn; k++) { int i = order[k], x = lround(X[i]), y = lround(Y[i]), r = c->s[i].mag < 1 ? 3 : c->s[i].mag < 2.6 ? 2 : 1, w = gfx_text_w(&jy_fontS, names[k]);
    static const int DX[4] = {1, -1, 1, -1}, DY[4] = {-3, -3, 4, 4};                      /* right, left, below right, below left */
    for (int o = 0; o < 4; o++) {
      int lx = DX[o] > 0 ? x + r + 3 : x - r - 3 - w, ly = y + DY[o] - (DY[o] > 0 ? 0 : 1), ok = lx >= 1 && lx + w <= 190 && ly >= 10 && ly <= 56;
      for (int p = 0; p < np && ok; p++) if (lx < rx[p] + rw[p] + 2 && rx[p] < lx + w + 2 && abs(ly - ry[p]) < 8) ok = 0;
      if (ok) { label(lx, ly, names[k]); rx[np] = lx; ry[np] = ly; rw[np] = w; np++; break; } } }
}

/* ---- spacecraft as shaded 3D models ---- */
typedef struct { double p[4][3]; int kind; } Face;            /* kind 0 hull, 1 solar panel */
static Face F[600]; static int nf;
static void quad(const double *a, const double *b, const double *c, const double *d, int kind) {
  if (nf >= 600) return; const double *q[4] = {a,b,c,d}; for (int i = 0; i < 4; i++) memcpy(F[nf].p[i], q[i], 24); F[nf++].kind = kind; }
/* cylinder or cone along axis ax (0 x, 1 y, 2 z) from t0 to t1, centred at c */
static void tube(int ax, double cx, double cy, double cz, double t0, double t1, double r0, double r1, int n) {
  for (int i = 0; i < n; i++) { double p[4][3];
    for (int j = 0; j < 4; j++) { double a = 6.28319*(i + (j==1||j==2))/n, t = j<2 ? t0 : t1, r = j<2 ? r0 : r1;
      double o[3] = {cx,cy,cz}; o[ax] += t; o[(ax+1)%3] += r*cos(a); o[(ax+2)%3] += r*sin(a); memcpy(p[j], o, 24); }
    quad(p[0],p[1],p[2],p[3],0); }
}
static void plate(double x, double y, double z, double ux, double uy, double uz, double vx, double vy, double vz, int kind) {
  double a[3]={x-ux-vx,y-uy-vy,z-uz-vz}, b[3]={x+ux-vx,y+uy-vy,z+uz-vz}, c[3]={x+ux+vx,y+uy+vy,z+uz+vz}, d[3]={x-ux+vx,y-uy+vy,z-uz+vz}; quad(a,b,c,d,kind); }
static void box(double x, double y, double z, double hx, double hy, double hz, int kind) {
  plate(x+hx,y,z, 0,hy,0, 0,0,hz, kind); plate(x-hx,y,z, 0,hy,0, 0,0,hz, kind); plate(x,y+hy,z, hx,0,0, 0,0,hz, kind);
  plate(x,y-hy,z, hx,0,0, 0,0,hz, kind); plate(x,y,z+hz, hx,0,0, 0,hy,0, kind); plate(x,y,z-hz, hx,0,0, 0,hy,0, kind); }
static void strut(double x0,double y0,double z0,double x1,double y1,double z1) { double a[3]={x0,y0,z0}, b[3]={x1,y1,z1}; quad(a,b,b,a,0); }
static void model(int k) {            /* x right, y up, z toward viewer */
  nf = 0;
  if (k == AC_ROCKET) {
    tube(1,0,0,0,-18,12,6,6,14); tube(1,0,0,0,12,24,6,0,14); tube(1,0,0,0,-22,-18,5,3,10);
    for (int s = -1; s < 2; s += 2) { tube(1,s*9,0,0,-18,2,3,3,8); tube(1,s*9,0,0,2,8,3,0,8);
      double a[3]={0,-10,s*6}, b[3]={0,-21,s*14}, c[3]={0,-21,s*6}; quad(a,b,c,c,0); }
    for (int t = -8; t <= 6; t += 14) tube(1,0,0,0,t,t+1.5,6.4,6.4,14);      /* stripes */
    tube(2,0,7,0,5.5,7,2.6,2.6,10);                                             /* window */
    for (int i = -2; i <= 2; i++) strut(i*1.4,-22,0, i*2.6,-32+abs(i)*3,0);     /* flame */
    for (int y = -30; y <= 20; y += 7) { strut(-30,y,0,-22,y+7,0); strut(-22,y,0,-30,y+7,0); }  /* launch tower */
    strut(-30,-30,0,-30,27,0); strut(-22,-30,0,-22,27,0); strut(-22,10,0,-7,10,0); }
  else if (k == AC_LANDER) {
    tube(1,0,0,0,-8,3,13,13,8); tube(1,0,0,0,3,17,9,8,6); tube(1,0,0,0,17,21,4,4,8); tube(1,0,0,0,-14,-8,6,3,10); tube(2,0,10,0,8,11,4,4,8);
    for (int i = 0; i < 4; i++) { double a = .785+i*1.5708, x = cos(a), z = sin(a); strut(11*x,-2,11*z,24*x,-21,24*z); strut(11*x,-8,11*z,24*x,-21,24*z); tube(1,24*x,0,24*z,-22,-21,3,3,8); } }
  else if (k == AC_ISS) {
    plate(0,0,0, 56,0,0, 0,1,0, 0); tube(2,0,-4,0,-20,18,4,4,10); tube(0,0,-4,10,-14,14,3,3,8); tube(2,0,-4,0,18,23,4,2,8);
    for (int s = -1; s < 2; s += 2) for (int j = 0; j < 2; j++) for (int t = -1; t < 2; t += 2) plate(s*(28+j*19),t*13,0, 7,0,0, 0,11,3, 1);
    for (int s = -1; s < 2; s += 2) plate(s*13,-4,-12, 6,0,0, 0,0,8, 0); }
  else if (k == AC_HUBBLE) {
    tube(0,0,0,0,-24,8,10,10,16); tube(0,0,0,0,8,22,12,12,16); tube(0,0,0,0,-30,-24,7,10,12);
    plate(31,11,0, 8,6,0, 0,0,11, 0);
    for (int s = -1; s < 2; s += 2) { strut(-4,0,s*10,-4,0,s*17); plate(-4,0,s*28, 20,0,0, 0,3,11, 1); }
    strut(0,10,0,6,22,0); strut(0,-10,0,6,-22,0); }
  else if (k == AC_JWST) {
    for (int q = -2; q <= 2; q++) for (int r = -2; r <= 2; r++) { if (abs(q+r) > 2 || (!q && !r)) continue;
      double x = q*8.2, y = 9 + (r + q/2.0)*9.4; double h[6][3];
      for (int i = 0; i < 6; i++) { h[i][0] = x+4.8*cos(i*1.0472); h[i][1] = y+4.8*sin(i*1.0472); h[i][2] = 0; }
      quad(h[0],h[1],h[2],h[3],0); quad(h[0],h[3],h[4],h[5],0); }
    double tip[3] = {0,9,22}; for (int i = 0; i < 3; i++) strut(i==0?0:i==1?-17:17, i?-3:32, 0, tip[0],tip[1],tip[2]);
    double a[3]={-44,-18,0}, b[3]={0,-18,18}, c[3]={44,-18,0}, d[3]={0,-18,-18}; quad(a,b,c,d,0); plate(0,-21,0, 30,0,0, 0,0,11, 0); }
  else if (k == AC_VOYAGER) {
    for (int i = 0; i < 16; i++) { double a = i*.3927, b = a+.3927;
      for (int j = 0; j < 3; j++) { double r = j*6, s = r+6, p[4][3] = {{r*cos(a),r*sin(a),r*r*.022},{r*cos(b),r*sin(b),r*r*.022},{s*cos(b),s*sin(b),s*s*.022},{s*cos(a),s*sin(a),s*s*.022}}; quad(p[0],p[1],p[2],p[3],0); } }
    tube(2,0,0,0,-9,-1,8,8,10); strut(0,0,0,0,0,16);
    strut(6,-4,-5,52,-18,-12); strut(6,0,-5,52,-12,-12); for (int i = 1; i < 6; i++) strut(6+i*9,-4-i*2.8,-6-i*1.4, 6+i*9,-i*2.4,-6-i*1.4);
    strut(-6,-3,-5,-30,-14,-8); tube(0,0,-14,-8,-42,-30,3,3,8); strut(-4,6,-5,-28,22,-10); tube(0,0,22,-10,-34,-28,3,3,8); }
  else if (k == AC_SPUTNIK) {
    for (int y = -9; y < 9; y += 3) tube(1,0,0,0,y,y+3,sqrt(81.0-y*y),sqrt(fmax(0,81.0-(y+3)*(y+3))),16);                 /* the polished sphere */
    for (int s = -1; s < 2; s += 2) for (int t = -1; t < 2; t += 2) { strut(-6,s*3,t*3,-44,s*14,t*14); strut(-6,s*3.6,t*2.2,-36,s*10,t*12); }   /* four swept-back antennas */ }
  else if (k == AC_APOLLO) {
    tube(1,0,0,0,-14,10,8,8,16); tube(1,0,0,0,10,24,8,2.5,16); tube(1,0,0,0,-26,-14,6.5,3.2,12); tube(1,0,0,0,24,27,2.5,.8,10);
    tube(1,0,0,0,-9,-7,8.4,8.4,16); tube(1,0,0,0,3,5,8.4,8.4,16);
    strut(8,-5,0,17,-9,0); plate(19,-10,0, 0,4.5,0, 0,0,4.5, 1);                                                       /* high-gain dish */
    for (int i = 0; i < 4; i++) { double a = i*1.5708+.78, x = 8.6*cos(a), z = 8.6*sin(a); box(x,-2,z, .9,2.2,.9, 0); } }
  else if (k == AC_ROVER) {
    box(0,4,0, 16,4.5,9, 0); box(-2,10,0, 11,1.2,7, 1);                                                                /* body and deck */
    strut(10,9,0,10,24,0); box(10,26,0, 3,2,5, 0); strut(10,26,5,14,26,7);                                              /* mast and camera head */
    strut(16,2,6,27,-1,9); strut(27,-1,9,31,-6,7); box(32,-7,6, 2.2,2.2,2.2, 0);                                        /* arm */
    tube(0,-23,6,0,-6,6,2.4,2.4,8);                                                                                     /* power unit */
    for (int i = -1; i <= 1; i++) for (int s = -1; s < 2; s += 2) { double x = i*14; tube(2,x,-4,s*16,-2,2,5,5,10); strut(x,-4,s*16,x*.6,1,s*9); } }
  else if (k == AC_PARKER) {
    tube(1,0,0,0,12,15,17,17,22); tube(1,0,0,0,15,17,15,12,18);                                                           /* heat shield */
    tube(1,0,0,0,-14,12,3.5,9,14); tube(1,0,0,0,-20,-14,1.5,3.5,10);
    plate(-17,-6,0, 8,0,0, 0,0,3.2, 1); plate(17,-6,0, 8,0,0, 0,0,3.2, 1);                                                /* small solar wings */
    strut(4,-10,0,26,-24,0); strut(-4,-10,0,-22,-20,3); tube(1,6,-5,8,-4,0,2,2,8); }
}
static double NR[600][3];
static int same(const double *a, const double *b) { return fabs(a[0]-b[0]) + fabs(a[1]-b[1]) + fabs(a[2]-b[2]) < 1e-6; }
static int feature(int i, int j) {             /* is edge j of face i an outline or a crease? */
  const double *a = F[i].p[j], *b = F[i].p[(j+1)&3]; if (same(a,b)) return 0;
  for (int o = 0; o < nf; o++) if (o != i) for (int e = 0; e < 4; e++) { const double *c = F[o].p[e], *d = F[o].p[(e+1)&3];
    if ((same(a,c) && same(b,d)) || (same(a,d) && same(b,c))) {
      double dot = NR[i][0]*NR[o][0] + NR[i][1]*NR[o][1] + NR[i][2]*NR[o][2];
      return fabs(dot) < .82 || (NR[i][2] > 0) != (NR[o][2] > 0); } }
  return 1;
}
void art_craft(int k, double spin) {
    static struct { double x[4], y[4], z, light; int kind; } S[600]; static int ord[600];
  dark(30);
  model(k); if (!nf) return;
  double tl = .34 + .12 * sin(AT * .6) + VPITCH, ctl = cos(tl), stl = sin(tl);                       /* a gentle nod while it turns */
  double ex = 0, lo = 999, hi = -999, cs = cos(k == AC_ROCKET ? spin : spin - .45), sn = sin(k == AC_ROCKET ? spin : spin - .45);
  for (int i = 0; i < nf; i++) { double q[4][3]; S[i].z = 0; S[i].kind = F[i].kind; ord[i] = i;
    for (int j = 0; j < 4; j++) { double *p = F[i].p[j], x = p[0]*cs + p[2]*sn, z = -p[0]*sn + p[2]*cs;
      q[j][0] = x; q[j][1] = p[1]*ctl - z*stl; q[j][2] = p[1]*stl + z*ctl;
      S[i].x[j] = q[j][0]; S[i].y[j] = -q[j][1]; S[i].z += q[j][2]/4; ex = fmax(ex, fabs(q[j][0])); lo = fmin(lo, -q[j][1]); hi = fmax(hi, -q[j][1]); }
    double u[3], v[3], n[3]; for (int c = 0; c < 3; c++) { u[c] = q[2][c]-q[0][c]; v[c] = q[3][c]-q[1][c]; }
    for (int c = 0; c < 3; c++) n[c] = u[(c+1)%3]*v[(c+2)%3] - u[(c+2)%3]*v[(c+1)%3];
    double l = sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]); for (int c = 0; c < 3; c++) NR[i][c] = l > 1e-9 ? n[c]/l : 0; if (n[2] < 0) l = -l;
    S[i].light = fabs(l) < 1e-9 ? 1 : .25 + .75*fmax(0, (-.55*n[0] + .5*n[1] + .67*n[2])/l); }
  double sc = fmin(94/(ex+1), 52/(hi-lo+1)) * ZM, my = (lo+hi)/2;
  for (int a = 1; a < nf; a++) { int t = ord[a], b = a; while (b && S[ord[b-1]].z > S[t].z) { ord[b] = ord[b-1]; b--; } ord[b] = t; }
  for (int n = 0; n < nf; n++) { int i = ord[n]; int X[4], Y[4];
    for (int j = 0; j < 4; j++) { X[j] = lround(96 + S[i].x[j]*sc); Y[j] = lround(36.5 + (S[i].y[j]-my)*sc); }
    for (int y = 9; y < 64; y++) { double l = 999, r = -999;
      for (int j = 0; j < 4; j++) { int q = (j+1)&3; if (Y[j] != Y[q] && (y-Y[j])*(y-Y[q]) <= 0) { double t = X[j] + (double)(y-Y[j])*(X[q]-X[j])/(Y[q]-Y[j]); l = fmin(l,t); r = fmax(r,t); } }
      for (int x = ceil(l); x <= r; x++) { int on = S[i].kind ? (x%4 && y%4) : S[i].light > .72 && !(x&1) && !(y&1); gfx_px(x, y, on ? 0 : 2); } }
    for (int j = 0; j < 4; j++) if (S[i].kind || feature(i,j)) gfx_line(X[j],Y[j],X[(j+1)&3],Y[(j+1)&3], 0); }
}
