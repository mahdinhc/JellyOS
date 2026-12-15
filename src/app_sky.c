/* Sky Map: which bright stars are above the horizon for a place, date and time (alt-az panorama). */
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
typedef struct { const char *n; double ra, dec; float mag; } star_t;
static const star_t ST[] = {
 {"Sirius",6.752,-16.72,-1.46},{"Canopus",6.399,-52.70,-0.74},{"Arcturus",14.261,19.18,-0.05},{"Vega",18.616,38.78,0.03},{"Capella",5.278,46.00,0.08},{"Rigel",5.242,-8.20,0.13},
 {"Procyon",7.655,5.22,0.34},{"Betelgeuse",5.919,7.41,0.42},{"Altair",19.846,8.87,0.76},{"Aldebaran",4.599,16.51,0.85},{"Antares",16.490,-26.43,1.09},{"Spica",13.420,-11.16,0.97},
 {"Pollux",7.755,28.03,1.14},{"Fomalhaut",22.961,-29.62,1.16},{"Deneb",20.690,45.28,1.25},{"Regulus",10.140,11.97,1.35},{"Polaris",2.530,89.26,1.98},{"Castor",7.577,31.89,1.58},
 {"Bellatrix",5.419,6.35,1.64},{"Alnilam",5.603,-1.20,1.69},{"Alnitak",5.679,-1.94,1.77},{"Mintaka",5.533,-0.30,2.23},{"Saiph",5.796,-9.67,2.07},
 {"Dubhe",11.062,61.75,1.79},{"Merak",11.031,56.38,2.37},{"Phecda",11.897,53.69,2.44},{"Megrez",12.257,57.03,3.31},{"Alioth",12.900,55.96,1.77},{"Mizar",13.399,54.93,2.27},{"Alkaid",13.792,49.31,1.86},
 {"Schedar",0.675,56.54,2.24},{"Caph",0.153,59.15,2.28},{"GamCas",0.945,60.72,2.47},{"Ruchbah",1.430,60.24,2.68},{"Segin",1.907,63.67,3.37},
 {"Acrux",12.443,-63.10,0.77},{"Mimosa",12.795,-59.69,1.25},{"Gacrux",12.519,-57.11,1.63} };
#define NS ((int)(sizeof ST / sizeof ST[0]))
/* constellation segments by star index: Orion (18..22 + Betelgeuse 7, Rigel 5), Big Dipper (23..29), Cassiopeia (30..34) */
static const int SEG[][2] = { {7,20},{20,19},{19,21},{21,18},{18,7},{20,22},{21,5},{22,5},{19,22}, {23,24},{24,25},{25,26},{26,23},{26,27},{27,28},{28,29}, {30,31},{31,32},{32,33},{33,34}, {35,37},{36,37}, {35,36} };
enum { K_FORM, K_MAP };
static form F; static int kst, facing = 180; static const char *const LB[] = { "Lat", "Lon", "Year", "Month", "Day", "Hour UT" };
static double pos[40][3];   /* alt, az, visible */
static void compute(void) {
  double lat = F.val[0] * M_PI / 180, lon = F.val[1]; double y = F.val[2], m = F.val[3], d = F.val[4] + F.val[5] / 24;
  extern double jy_julian_(double, double, double); double jd = jy_julian_(y, m, d); double gmst = fmod(18.697374558 + 24.06570982441908 * (jd - 2451545.0), 24); if (gmst < 0) gmst += 24; double lst = fmod(gmst + lon / 15, 24); if (lst < 0) lst += 24;
  for (int i = 0; i < NS; i++) { double H = (lst - ST[i].ra) * 15 * M_PI / 180, dec = ST[i].dec * M_PI / 180; double sa = sin(lat) * sin(dec) + cos(lat) * cos(dec) * cos(H), alt = asin(sa);
    double az = atan2(-cos(dec) * sin(H), sin(dec) * cos(lat) - cos(dec) * cos(H) * sin(lat)); az = fmod(az * 180 / M_PI + 360, 360); pos[i][0] = alt * 180 / M_PI; pos[i][1] = az; pos[i][2] = alt > 0; }
}
static void sk_enter(void) { g_xtick = NULL; if (!F.n) { form_init(&F, 6, LB); double v[6] = { 40, -74, 2026, 12, 14, 3 }; for (int i = 0; i < 6; i++) { F.val[i] = v[i]; F.has[i] = 1; } kst = K_FORM; } }
static void sk_key(int k) {
  if (kst == K_FORM) { if (form_key(&F, k) == 1) { if (F.val[0] < -90 || F.val[0] > 90 || F.val[3] < 1 || F.val[3] > 12) { ui_error(E_RANGE, 0); return; } compute(); kst = K_MAP; F.sel = 0; } return; }
  if (k == JK_AC || k == JK_BACK) { kst = K_FORM; return; } if (k == JK_LEFT) facing = (facing + 345) % 360; if (k == JK_RIGHT) facing = (facing + 15) % 360;
}
static int sx(double az) { double d = fmod(az - facing + 540, 360) - 180; return 96 + (int)lround(d * 192.0 / 200.0); }
static int sy(double alt) { return 56 - (int)lround(alt * 0.55); }
static void sk_draw(void) {
  g_xtitle = "Sky Map";
  if (kst == K_FORM) { if (F.sel < F.top) F.top = F.sel; if (F.sel >= F.top + 4) F.top = F.sel - 3; for (int r = 0; r < 4; r++) { int i = F.top + r; if (i >= F.n) break; int y = 8 + r * 14; char b[24]; int x = gfx_text(&jy_fontL, 2, y, F.label[i], 2); x = gfx_text(&jy_fontL, x + 2, y, "=", 2);
      if (i == F.sel && F.in.ed.n) ed_draw(&F.in.ed, x + 4, y + 11, 0, 188 - x - 4, 1); else { snprintf(b, sizeof b, "%g", F.val[i]); gfx_text_r(&jy_fontL, 186, y, b, 2); } if (i == F.sel && !F.in.ed.n) gfx_invert(0, y, 188, 14); } return; }
  gfx_clip(0, 8, 191, 63); gfx_hline(0, 191, 56, 2); static const char *C[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
  for (int a = 0; a < 360; a += 45) { int x = sx(a); if (x > 3 && x < 188) { gfx_vline(x, 54, 56, 2); gfx_text(&jy_fontS, x - (a % 90 ? 5 : 2), 57, C[a / 45], 2); } }
  for (int s = 0; s < 23; s++) { int a = SEG[s][0], b = SEG[s][1]; if (!pos[a][2] || !pos[b][2]) continue; int x0 = sx(pos[a][1]), x1 = sx(pos[b][1]); if (abs(x0 - x1) > 90) continue; gfx_line(x0, sy(pos[a][0]), x1, sy(pos[b][0]), 1); }
  for (int i = 0; i < NS; i++) if (pos[i][2]) { int x = sx(pos[i][1]), y = sy(pos[i][0]), r = ST[i].mag < 0.5 ? 2 : ST[i].mag < 1.8 ? 1 : 0; gfx_fill(x - r, y - r, 2 * r + 1, 2 * r + 1, 2); if (ST[i].mag < 0.9) gfx_text(&jy_fontS, x + r + 2, y - 8, ST[i].n, 2); }
  gfx_noclip();
}
const appvt app_sky = { sk_enter, sk_key, sk_draw, NULL, NULL, NULL };
