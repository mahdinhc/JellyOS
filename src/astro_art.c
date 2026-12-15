/* Astronomy pictures. Constellations use catalogue positions; spacecraft are small shaded 3D models.
   Everything is drawn when opened (no cache), so the module costs almost no RAM. */
#include "astro.h"
#include <stdlib.h>

static unsigned seed;
static int rnd(int n) { seed = seed * 1103515245 + 12345; return (int)((seed >> 16) % (unsigned)n); }
static void dot(double x, double y) { if (x >= 0 && x < 192 && y >= 0 && y < 64) gfx_px((int)lround(x), (int)lround(y), 0); }
static void line(double a, double b, double c, double d) { gfx_line((int)lround(a), (int)lround(b), (int)lround(c), (int)lround(d), 0); }
static void label(int x, int y, const char *s) { gfx_text(&jy_fontS, x, y, s, 0); }
static void dark(int stars) { gfx_fill(0, 0, 192, 64, 2); seed = 7; for (int i = 0; i < stars; i++) { int x = rnd(192), y = 10 + rnd(54); gfx_px(x, y, 0); } }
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
static void star(int x, int y, int s) { gfx_hline(x - s, x + s, y, 0); gfx_vline(x, y - s, y + s, 0); gfx_fill(x - 1, y - 1, 3, 3, 0); }
static void oval(double cx, double cy, double rx, double ry, double rot, int n) {
  for (int i = 0; i < n; i++) { double t = i * 6.28319 / n, x = rx * cos(t), y = ry * sin(t); dot(cx + x * cos(rot) - y * sin(rot), cy + x * sin(rot) + y * cos(rot)); }
}
static void half_ring(int cx, int cy, double a, double b, int front) {
  for (int i = 0; i < 900; i++) { double t = i * 6.28319 / 900, s = sin(t); if ((s > 0) == front) dot(cx + a * cos(t), cy + b * s); }
}
static void puff(double cx, double cy, double rx, double ry, int n) {
  for (int i = 0; i < n; i++) { double r = rnd(1000) / 1000.0, t; r *= rnd(1000) / 1000.0 + .4; t = rnd(628) / 100.0; dot(cx + rx * r * cos(t), cy + ry * r * sin(t)); }
}
static void spiral(int cx, int cy, double R, double flat, double rot, int n) {
  for (int i = 0; i < n; i++) { double r = rnd(1000) / 1000.0, t = (i & 1) * 3.14159 + r * 8 + (rnd(100) - 50) / 90.0, x = r * R * cos(t), y = r * R * flat * sin(t);
    dot(cx + x * cos(rot) - y * sin(rot), cy + x * sin(rot) + y * cos(rot)); }
}

/* ---- Solar System ---- */
void art_planet(int which) {
  dark(which == AP_MAP ? 25 : 40);
  switch (which) {
    case AP_SUN: ball(96, 37, 18, 3, 0, 1); for (int i = 0; i < 24; i++) { double a = i * .2618; int l = 22 + (i % 3) * 3; line(96 + 20 * cos(a), 37 + 20 * sin(a), 96 + l * cos(a), 37 + l * sin(a)); } break;
    case AP_MERCURY: ball(96, 37, 17, 2, -.65, .65); break;
    case AP_VENUS: ball(96, 37, 23, 1, -.6, .75); break;
    case AP_EARTH: ball(76, 37, 24, 2, -.7, .6); ball(146, 28, 7, 2, -.7, .6); label(136, 40, "Moon"); break;
    case AP_MARS: ball(96, 37, 24, 2, -.65, .65); break;
    case AP_BELT: ball(96, 37, 6, 3, 0, 1); for (int i = 0; i < 700; i++) { double t = rnd(628) / 100.0, r = 55 + rnd(16); dot(96 + r * cos(t), 37 + r * .31 * sin(t)); }
      for (int k = 0; k < 300; k += 3) { double u = k * .021; dot(96 + 32 * cos(u), 37 + 10 * sin(u)); dot(96 + 90 * cos(u), 37 + 26 * sin(u)); }
      ball(124, 42, 3, 0, 0, 1); ball(22, 45, 5, 1, 0, 1); break;
    case AP_JUPITER: ball(96, 37, 26, 1, -.5, .8); break;
    case AP_IO: ball(96, 37, 21, 0, -.55, .75); for (int i = 0; i < 14; i++) { int x = rnd(30), y = rnd(28); oval(82 + x, 24 + y, 2, 2, 0, 10); } puff(118, 17, 9, 6, 120); break;
    case AP_EUROPA: ball(96, 37, 22, 0, -.55, .75); for (int i = 0; i < 9; i++) { double x = 78 + rnd(30), y = 20 + rnd(34); for (int j = 0; j < 18; j++) { gfx_px((int)x, (int)y, 2); x += 1; y += rnd(3) - 1; if (hypot(x - 96, y - 37) > 21) break; } } break;
    case AP_GANYMEDE: ball(96, 37, 23, 0, -.55, .75); for (int i = 0; i < 60; i++) { int x = 80 + rnd(32), y = 20 + rnd(34); if (hypot(x - 96, y - 37) < 21) gfx_fill(x, y, 2, 2, 2); } break;
    case AP_SATURN: half_ring(96, 37, 52, 14, 0); half_ring(96, 37, 45, 12, 0); ball(96, 37, 19, 1, -.6, .7); half_ring(96, 37, 52, 14, 1); half_ring(96, 37, 48, 13, 1); half_ring(96, 37, 45, 12, 1); break;
    case AP_TITAN: ball(96, 37, 20, 0, -.55, .75); oval(96, 37, 23, 23, 0, 90); oval(96, 37, 26, 26, 0, 50); break;
    case AP_URANUS: half_ring(96, 37, 8, 27, 0); ball(96, 37, 20, 0, -.6, .75); half_ring(96, 37, 8, 27, 1); break;
    case AP_NEPTUNE: ball(96, 37, 23, 1, -.6, .7); break;
    case AP_PLUTO: ball(96, 37, 12, 2, -.6, .65); break;
    case AP_COMET: ball(150, 44, 6, 3, 0, 1); for (int i = 0; i < 900; i++) { double r = rnd(1000) / 1000.0, j; r *= r; j = (rnd(100) - 50) * r * .2; dot(148 - r * 130, 43 - r * 28 + j); }
      for (int x = 0; x < 130; x += 2) dot(146 - x, 44 - x * .12); break;
    case AP_MAP: { static const char *const NM[4] = {"Me","V","E","Ma"}; ball(96, 37, 6, 3, 0, 1);
      for (int i = 0; i < 4; i++) { double a = 20 + i * 22, b = a * .31, t = 1 + i * 1.7; for (int k = 0; k < 200; k += 3) { double u = k * .0314; dot(96 + a * cos(u), 37 + b * sin(u)); }
        ball((int)(96 + a * cos(t)), (int)(37 + b * sin(t)), 3, 0, -.3, .9); { int lx = (int)(100 + a * cos(t)); if (lx > 176) lx -= 18; label(lx, (int)(33 + b * sin(t)), NM[i]); } } break; }
    case AP_ECLIPSE: for (int i = 0; i < 1200; i++) { double t = rnd(628) / 100.0, r = rnd(100); r = 20 + r * rnd(100) / 800.0; dot(96 + r * cos(t), 37 + r * sin(t)); }
      for (int y = -19; y <= 19; y++) { int h = (int)sqrt(361 - y * y); gfx_hline(96 - h, 96 + h, 37 + y, 2); } ball(112, 27, 1, 3, 0, 1); break;
    case AP_FIND_POLARIS: { static const int p[8][2] = {{14,48},{36,42},{54,43},{74,45},{80,59},{108,58},{112,39},{168,15}};
      for (int i = 0; i < 6; i++) line(p[i][0], p[i][1], p[i + 1][0], p[i + 1][1]); line(74, 45, 112, 39);
      for (int i = 0; i < 8; i++) star(p[i][0], p[i][1], 2);
      for (int i = 1; i < 9; i++) dot(112 + i * 6.2, 39 - i * 2.7);
      label(126, 12, "Polaris"); label(14, 30, "Big Dipper"); break; }
    case AP_FIND_M31: { static const int p[5][2] = {{120,18},{137,35},{152,26},{168,45},{184,30}};
      for (int i = 0; i < 4; i++) line(p[i][0], p[i][1], p[i + 1][0], p[i + 1][1]);
      for (int i = 0; i < 5; i++) star(p[i][0], p[i][1], 2);
      puff(52, 42, 12, 4, 120); for (int x = 62; x < 130; x += 6) gfx_hline(x, x + 2, 42 - (x - 62) / 6, 0);
      label(44, 50, "M31"); label(124, 10, "Cassiopeia"); break; }
  }
}

/* ---- stars, nebulae and galaxies ---- */
void art_deep(int which) {
  if (which == AD_HR) {                          /* star diagram: brightness against temperature */
    gfx_clear(); seed = 9; gfx_vline(12, 10, 54, 2); gfx_hline(12, 188, 54, 2);
    for (int i = 0; i < 170; i++) { double u = rnd(100) / 100.0; int x = rnd(9), y = rnd(7); gfx_px((int)(22 + u * 150 + x - 4), (int)(14 + u * 36 + y - 3), 2); }
    for (int i = 0; i < 40; i++) { int x = rnd(30), y = rnd(10); gfx_px(130 + x, 18 + y, 2); }
    for (int i = 0; i < 25; i++) { int x = rnd(30), y = rnd(7); gfx_px(40 + x, 43 + y, 2); }
    gfx_text(&jy_fontS, 110, 10, "giants", 2); gfx_text(&jy_fontS, 30, 34, "dwarfs", 2); gfx_text(&jy_fontS, 78, 22, "main line", 2);
    gfx_text(&jy_fontS, 14, 56, "hot", 2); gfx_text(&jy_fontS, 100, 56, "cool", 2); gfx_text(&jy_fontS, 2, 10, "L", 2); return;
  }
  dark(30);
  switch (which) {
    case AD_PLEIADES: { static const int p[7][3] = {{82,34,3},{98,40,4},{110,28,2},{74,46,2},{90,22,2},{112,44,3},{66,32,2}};
      for (int i = 0; i < 7; i++) { puff(p[i][0], p[i][1], 8, 6, 35); star(p[i][0], p[i][1], p[i][2]); } break; }
    case AD_GLOBULAR: puff(96, 37, 44, 26, 1500); puff(96, 37, 14, 11, 700); break;
    case AD_ORION_NEB: puff(96, 37, 38, 24, 800); puff(86, 33, 22, 12, 500); puff(110, 45, 18, 10, 250); star(94, 36, 3); star(101, 40, 2); break;
    case AD_HORSEHEAD: for (int i = 0; i < 1700; i++) { int x = 20 + rnd(152), y = 12 + rnd(50); dot(x, y); }
      for (int y = 14; y < 64; y++) { int w = y < 26 ? 8 + (y - 14) : y < 34 ? 26 - (y - 26) : 12 + (y - 34) / 2; gfx_hline(92 - w / 2, 92 + w / 2 + (y < 30 ? 10 : 0), y, 2); } gfx_fill(96, 19, 3, 3, 0); break;
    case AD_PILLARS: { static const int c[3][3] = {{68,18,13},{96,28,11},{122,40,9}}; puff(96, 36, 90, 28, 900);
      for (int p = 0; p < 3; p++) for (int y = c[p][1]; y < 64; y++) { int w = c[p][2] + (int)(3 * sin(y * .4 + p)) + (y - c[p][1]) / 6;
        gfx_hline(c[p][0] - w / 2, c[p][0] + w / 2, y, 2); dot(c[p][0] - w / 2 - 1, y); dot(c[p][0] + w / 2 + 1, y); } break; }
    case AD_RING: for (int i = 0; i < 1100; i++) { double t = rnd(628) / 100.0, r = rnd(100); r = 1 + (r - 50) / 300.0; dot(96 + 30 * r * cos(t), 37 + 20 * r * sin(t)); } dot(96, 37); puff(96, 37, 14, 9, 60); break;
    case AD_CRAB: puff(96, 37, 38, 22, 450); for (int i = 0; i < 14; i++) { double t = i * .45, x = 96, y = 37;
        for (int k = 0; k < 6; k++) { double nx = x + 6 * cos(t), ny = y + 3.6 * sin(t); nx += rnd(5) - 2; ny += rnd(5) - 2; line(x, y, nx, ny); x = nx; y = ny; } } break;
    case AD_SUPERNOVA: puff(96, 37, 20, 16, 800); for (int i = 0; i < 40; i++) { double a = rnd(628) / 100.0, r = 18 + rnd(14); line(96 + r * cos(a), 37 + r * .8 * sin(a), 96 + (r + 9) * cos(a), 37 + (r + 9) * .8 * sin(a)); } break;
    case AD_PULSAR: ball(96, 37, 9, 0, -.5, .8); for (int i = -3; i <= 3; i++) { line(100, 30, 124 + i * 3, 10 - i); line(92, 44, 68 + i * 3, 64 - i); } half_ring(96, 37, 26, 8, 0); half_ring(96, 37, 26, 8, 1); break;
    case AD_BLACKHOLE: for (int i = 0; i < 1500; i++) { double t = rnd(628) / 100.0, r = 20 + rnd(rnd(30) + 1), x = 96 + r * 1.7 * cos(t), y = 37 + r * .28 * sin(t); if (sin(t) > 0 || fabs(x - 96) > 15) dot(x, y); }
      for (int i = 0; i < 500; i++) { double t = 3.14159 + rnd(314) / 100.0, r = 16 + rnd(6); dot(96 + r * cos(t), 37 + r * sin(t)); } ball(96, 37, 13, 0, 0, 0); gfx_hline(60, 132, 41, 0); break;
    case AD_MILKYWAY: for (int i = 0; i < 1600; i++) { double r = rnd(1000) / 1000.0, t = (i & 1) * 3.14159 + r * 7; t += (rnd(100) - 50) / 130.0 * (1 - r * .5); dot(96 + r * 88 * cos(t), 37 + r * 25 * sin(t)); }
      for (int i = 0; i < 200; i++) { int x = rnd(17), y = rnd(7); dot(88 + x, 34 + y); } break;
    case AD_MW_SIDE: puff(96, 37, 92, 6, 1500); puff(96, 37, 20, 14, 700); gfx_fill(140, 37, 3, 3, 0); line(141, 35, 150, 20); label(146, 11, "Sun"); break;
    case AD_ANDROMEDA: spiral(96, 37, 52, .34, -.4, 1500); puff(96, 37, 12, 6, 350); ball(96, 37, 3, 3, 0, 1); ball(122, 52, 2, 0, 0, 1); ball(64, 20, 1, 0, 0, 1); break;
    case AD_COLLISION: spiral(58, 36, 40, .45, .5, 800); spiral(136, 40, 32, .5, -.6, 600); line(84, 37, 102, 38); line(112, 39, 104, 38); break;
    case AD_WHIRLPOOL: for (int i = 0; i < 1500; i++) { double r = rnd(1000) / 1000.0, t = (i & 1) * 3.14159 + r * 7; t += (rnd(60) - 30) / 100.0; dot(80 + r * 48 * cos(t), 38 + r * 25 * sin(t)); }
      puff(80, 38, 7, 5, 200); puff(146, 20, 13, 9, 300); break;
    case AD_SOMBRERO: puff(96, 35, 42, 22, 900); gfx_hline(30, 162, 40, 2); gfx_hline(36, 156, 41, 2); oval(96, 37, 70, 9, 0, 300); oval(96, 37, 64, 7, 0, 200); break;
    case AD_QUASAR: oval(96, 37, 40, 9, -.3, 260); oval(96, 37, 26, 6, -.3, 180); ball(96, 37, 7, 3, 0, 1);
      for (int s = -1; s < 2; s += 2) for (int i = 10; i < 56; i++) { int j = rnd(3); dot(96 + s * i * .45 + j - 1, 37 - s * i * .5); } break;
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
typedef struct { const char *bright; int n; Star s[14]; const char *lines; } Con;   /* lines: pairs of letters, a = star 0 */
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
 {"Antares",14,{{16.091,-19.81,2.6},{16.006,-22.62,2.3},{15.981,-26.11,2.9},{16.49,-26.43,1.1},{16.353,-25.59,2.9},{16.598,-28.22,2.8},{16.836,-34.29,2.3},{16.864,-38.05,3},{16.91,-42.36,3.6},{17.203,-43.24,3.3},{17.622,-43,1.9},{17.793,-40.13,3},{17.708,-39.03,2.4},{17.56,-37.1,1.6}},"abbcbeeddffgghhiijjkkllmmn"},
 {"Acrux",5,{{12.443,-63.1,.8},{12.795,-59.69,1.3},{12.519,-57.11,1.6},{12.252,-58.75,2.8},{12.356,-60.4,3.6}},"acbd"}};

int con_count(int c) { return CONS[c].n; }
void con_star(int c, int i, double *ra, double *dec, double *mag) { *ra = CONS[c].s[i].ra; *dec = CONS[c].s[i].dec; *mag = CONS[c].s[i].mag; }
const char *con_lines(int c) { return CONS[c].lines; }
void art_constellation(int ci) {
  const Con *c = &CONS[ci];
  dark(40);
  double v[14][3], m[3] = {0}, X[14], Y[14], x0 = 9, x1 = -9, y0 = 9, y1 = -9;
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
  int best = 0;
  for (int i = 0; i < c->n; i++) { int x = lround(X[i]), y = lround(Y[i]), r = c->s[i].mag < 1 ? 3 : c->s[i].mag < 2.6 ? 2 : 1;
    if (c->s[i].mag < c->s[best].mag) best = i;
    for (int a = -r; a <= r; a++) for (int b = -r; b <= r; b++) if (a*a+b*b <= r*r+(r>1)) gfx_px(x+a, y+b, 0);
    
    if (c->s[i].mag < 1) { gfx_px(x-5,y,0); gfx_px(x+5,y,0); gfx_px(x,y-5,0); gfx_px(x,y+5,0); } }
  if (!strcmp(c->bright,"Polaris")) best = 0;
  if (!strcmp(c->bright,"Alioth")) best = 4;
  int w = gfx_text_w(&jy_fontS, c->bright), lx = lround(X[best])+6; if (lx+w > 190) lx = lround(X[best])-6-w;
  int ly = lround(Y[best])-3; if (ly > 56) ly = 56; if (ly < 10) ly = 10;
  gfx_text(&jy_fontS, lx, ly, c->bright, 0);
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
  double ex = 0, lo = 999, hi = -999, cs = cos(k == AC_ROCKET ? spin : spin - .45), sn = sin(k == AC_ROCKET ? spin : spin - .45);
  for (int i = 0; i < nf; i++) { double q[4][3]; S[i].z = 0; S[i].kind = F[i].kind; ord[i] = i;
    for (int j = 0; j < 4; j++) { double *p = F[i].p[j], x = p[0]*cs + p[2]*sn, z = -p[0]*sn + p[2]*cs;
      q[j][0] = x; q[j][1] = p[1]*.94 - z*.34; q[j][2] = p[1]*.34 + z*.94;
      S[i].x[j] = q[j][0]; S[i].y[j] = -q[j][1]; S[i].z += q[j][2]/4; ex = fmax(ex, fabs(q[j][0])); lo = fmin(lo, -q[j][1]); hi = fmax(hi, -q[j][1]); }
    double u[3], v[3], n[3]; for (int c = 0; c < 3; c++) { u[c] = q[2][c]-q[0][c]; v[c] = q[3][c]-q[1][c]; }
    for (int c = 0; c < 3; c++) n[c] = u[(c+1)%3]*v[(c+2)%3] - u[(c+2)%3]*v[(c+1)%3];
    double l = sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]); for (int c = 0; c < 3; c++) NR[i][c] = l > 1e-9 ? n[c]/l : 0; if (n[2] < 0) l = -l;
    S[i].light = fabs(l) < 1e-9 ? 1 : .25 + .75*fmax(0, (-.55*n[0] + .5*n[1] + .67*n[2])/l); }
  double sc = fmin(94/(ex+1), 52/(hi-lo+1)), my = (lo+hi)/2;
  for (int a = 1; a < nf; a++) { int t = ord[a], b = a; while (b && S[ord[b-1]].z > S[t].z) { ord[b] = ord[b-1]; b--; } ord[b] = t; }
  for (int n = 0; n < nf; n++) { int i = ord[n]; int X[4], Y[4];
    for (int j = 0; j < 4; j++) { X[j] = lround(96 + S[i].x[j]*sc); Y[j] = lround(36.5 + (S[i].y[j]-my)*sc); }
    for (int y = 9; y < 64; y++) { double l = 999, r = -999;
      for (int j = 0; j < 4; j++) { int q = (j+1)&3; if (Y[j] != Y[q] && (y-Y[j])*(y-Y[q]) <= 0) { double t = X[j] + (double)(y-Y[j])*(X[q]-X[j])/(Y[q]-Y[j]); l = fmin(l,t); r = fmax(r,t); } }
      for (int x = ceil(l); x <= r; x++) { int on = S[i].kind ? (x%4 && y%4) : S[i].light > .72 && !(x&1) && !(y&1); gfx_px(x, y, on ? 0 : 2); } }
    for (int j = 0; j < 4; j++) if (S[i].kind || feature(i,j)) gfx_line(X[j],Y[j],X[(j+1)&3],Y[(j+1)&3], 0); }
}
