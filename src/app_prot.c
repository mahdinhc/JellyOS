/* Protein: rotating 3D ribbon / trace / bead views of protein folds. The geometry is generated from ideal
   secondary structure (helix 3.6 residues per turn, 1.5 A rise), not taken from measured PDB coordinates. */
#include "core.h"
#include "browse.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define PI_ 3.14159265358979
#define MAXR 128
#define SUB 4
typedef struct { double p[3], w[3]; char ss; } res_t;            /* CA position, ribbon width direction, H/E/L */
static res_t R_[MAXR]; static int nr;
static const char *const NAME[] = { "Crambin (real)", "Alpha helix", "Beta sheet", "Helix bundle", "Beta barrel", "Coiled coil", "Collagen", "Alpha + beta", "Build my own" };
#define NPROT 8

static void add(double x, double y, double z, double wx, double wy, double wz, char ss) {
  if (nr < MAXR) R_[nr++] = (res_t){ { x, y, z }, { wx, wy, wz }, ss };
}
static void helix(int n, double cx, double cz, int dir, double ph) {   /* axis is vertical */
  for (int i = 0; i < n; i++) { double a = ph + i * 100 * PI_ / 180 * dir, y = dir * (i - (n - 1) / 2.0) * 1.5;
    add(cx + 2.3 * cos(a), y, cz + 2.3 * sin(a) * dir, 0, 1, 0, 'H'); }
}
static void strand(int n, double x, double z, int dir, double twist) {
  for (int i = 0; i < n; i++) { double y = dir * (i - (n - 1) / 2.0) * 3.3, a = y * twist;
    add(x * cos(a) - z * sin(a), y, x * sin(a) + z * cos(a) + (i & 1 ? .4 : -.4), cos(a), 0, sin(a), 'E'); }
}
static void loop_to(double x, double y, double z, double bulge) {      /* arc from the last residue toward a point */
  res_t a = R_[nr - 1];
  for (int i = 1; i <= 3; i++) { double t = i / 4.0;
    add(a.p[0] + (x - a.p[0]) * t, a.p[1] + (y - a.p[1]) * t + bulge * sin(PI_ * t), a.p[2] + (z - a.p[2]) * t, a.w[0], a.w[1], a.w[2], 'L'); }
}
/* crambin, PDB 1CRN: measured CA positions (X-ray, 1.5 A), secondary structure and disulfides from the entry */
static const float CRN[46][3] = { {16.967,12.784,4.338}, {13.856,11.469,6.066}, {13.660,10.707,9.787}, {10.646,8.991,11.408}, {9.448,9.034,15.012}, {8.673,5.314,15.279}, {8.912,2.083,13.258}, {5.145,2.209,12.453}, {5.598,5.767,11.082}, {8.496,4.609,8.837}, {6.500,1.584,7.565}, {3.545,3.935,6.751}, {5.929,6.358,5.055}, {7.331,3.607,2.791}, {3.782,2.599,1.742}, {2.890,6.285,1.126}, {5.895,6.489,-1.213}, {4.933,3.431,-3.326}, {2.792,5.376,-5.797}, {5.366,8.191,-6.018}, {3.767,10.609,-3.513}, {6.143,13.513,-2.696}, {8.114,13.103,0.500}, {6.614,16.317,1.913}, {3.074,14.894,1.756}, {4.180,11.549,3.187}, {5.879,13.502,6.026}, {2.691,15.221,7.194}, {0.715,12.045,6.657}, {2.986,9.994,8.950}, {4.769,12.336,11.360}, {8.140,11.694,9.635}, {10.280,14.760,8.823}, {12.552,15.877,6.036}, {15.930,17.454,6.941}, {18.635,18.861,4.738}, {21.452,16.969,6.513}, {22.019,13.242,7.020}, {21.936,12.911,10.809}, {18.504,12.312,12.298}, {17.924,13.421,15.877}, {17.334,10.956,18.691}, {13.564,11.573,18.836}, {13.257,10.745,15.081}, {15.445,7.667,15.246}, {13.512,5.395,12.878} };
static const char CSEQ[] = "TTCCPSIVARSNFNVCRLPGTPEAICATYTGCIIIPGATCPGDYAN";
static const unsigned char SSB[3][2] = { { 3, 40 }, { 4, 32 }, { 16, 26 } };
static void crambin(void) {
  for (int i = 0; i < 46; i++) { int n = i + 1; char t = (n >= 7 && n <= 19) || (n >= 23 && n <= 30) ? 'H' : n <= 4 || (n >= 32 && n <= 35) ? 'E' : 'L';
    int a = i > 1 ? i - 2 : 0, b = i < 44 ? i + 2 : 45; double w[3];
    for (int k = 0; k < 3; k++) w[k] = t == 'H' ? CRN[b][k] - CRN[a][k] : CRN[a][k] + CRN[b][k] - 2 * CRN[i][k];
    if (t == 'E') for (int k = 0; k < 3; k++) w[k] = CRN[34 - i][k] - CRN[i][k];   /* toward the partner strand: 1-35, 4-32 */
    add(CRN[i][0], CRN[i][1], CRN[i][2], w[0], w[1], w[2], t); }
}
static void align(void) {
  double c[3] = { 0 }, ax[3][3];
  for (int i = 0; i < nr; i++) for (int k = 0; k < 3; k++) c[k] += R_[i].p[k] / nr;
  for (int m = 0; m < 2; m++) { double v[3] = { 1, .7, .4 };
    for (int it = 0; it < 40; it++) { double u[3] = { 0 };
      for (int i = 0; i < nr; i++) { double d = 0; for (int k = 0; k < 3; k++) d += (R_[i].p[k] - c[k]) * v[k];
        for (int k = 0; k < 3; k++) u[k] += d * (R_[i].p[k] - c[k]); }
      if (m) { double d = 0; for (int k = 0; k < 3; k++) d += u[k] * ax[0][k]; for (int k = 0; k < 3; k++) u[k] -= d * ax[0][k]; }
      double n = sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]) + 1e-9; for (int k = 0; k < 3; k++) v[k] = u[k] / n; }
    for (int k = 0; k < 3; k++) ax[m][k] = v[k]; }
  for (int k = 0; k < 3; k++) ax[2][k] = ax[0][(k + 1) % 3] * ax[1][(k + 2) % 3] - ax[0][(k + 2) % 3] * ax[1][(k + 1) % 3];
  for (int i = 0; i < nr; i++) { double p[3], w[3], a[3] = { 0 }, b[3] = { 0 };
    for (int k = 0; k < 3; k++) { p[k] = R_[i].p[k] - c[k]; w[k] = R_[i].w[k]; }
    for (int k = 0; k < 3; k++) { a[k] = p[0] * ax[k][0] + p[1] * ax[k][1] + p[2] * ax[k][2]; b[k] = w[0] * ax[k][0] + w[1] * ax[k][1] + w[2] * ax[k][2]; }
    double P[3] = { a[1], a[0], a[2] }, W[3] = { b[1], b[0], b[2] };
    for (int k = 0; k < 3; k++) { R_[i].p[k] = P[k]; R_[i].w[k] = W[k]; } }
}
/* one saved custom protein: sequence, then shape (H helix, E sheet, L loop) */
static char MY[2][64];
size_t prot_persist_size(void) { return sizeof MY; }
void prot_persist_save(void *b) { memcpy(b, MY, sizeof MY); }
void prot_persist_load(const void *b) { memcpy(MY, b, sizeof MY); MY[0][63] = MY[1][63] = 0; }
static void custom(void) {                      /* a sketch: each H/E run is a straight piece, neighbours run opposite ways */
  int n = (int)strlen(MY[0]), runs = 0, d = 1, i = 0; double x = 0, z = 0; nr = 0;
  while (i < n) {
    char t = MY[1][i]; int m = 1; while (i + m < n && MY[1][i + m] == t) m++;
    if (t == 'H' || t == 'E') {
      double half = (m - 1) / 2.0 * (t == 'H' ? 1.5 : 3.3);
      if (runs) { x += t == 'H' ? 8 : 4.8; z = t == 'H' ? (runs & 2 ? 6 : 0) : z; }
      int join = i - nr;                                               /* loop residues waiting to be placed */
      if (join && nr) { res_t a = R_[nr - 1];
        for (int k = 1; k <= join; k++) { double f = (double)k / (join + 1);
          add(a.p[0] + (x - a.p[0]) * f, a.p[1] + (-d * half - a.p[1]) * f - d * 4 * sin(PI_ * f), a.p[2] + (z - a.p[2]) * f, 0, 0, 1, 'L'); } }
      else for (int k = join; k > 0; k--) add(x - k * 2.0, -d * (half + k), z + (k & 1), 0, 0, 1, 'L');
      if (t == 'H') helix(m, x, z, d, 0); else strand(m, x, z, d, 0);
      d = -d; runs++;
    }
    i += m;
  }
  if (nr < n) { res_t a = nr ? R_[nr - 1] : (res_t){ { 0 }, { 0 }, 'L' };       /* trailing or all-loop residues */
    for (int k = 1; nr < n; k++) add(a.p[0] + 2 * sin(k * 1.3), a.p[1] + k * (nr ? 2.6 : 3), a.p[2] + 2 * cos(k * 1.3), 0, 0, 1, 'L'); }
}
static const char *const INFO[NPROT][4] = {
  { "PDB 1CRN, 46 residues", "Seed protein, Abyssinian kale", "2 helices, 1 small sheet", "3 disulfide bonds (dotted)" },
  { "Secondary structure", "3.6 residues per turn", "Pitch 5.4 A", "H-bond: residue i to i+4" },
  { "Secondary structure", "Strands lie side by side", "H-bonds join the strands", "Drawn here: antiparallel" },
  { "Tertiary motif", "Four helices packed together", "Water-avoiding side inside", "Example: ferritin" },
  { "Sheet closed into a tube", "Common in outer membranes", "Example: porins", "Model has 8 strands" },
  { "Two helices wound together", "Repeats every 7 residues", "Examples: keratin,", "myosin tail" },
  { "Three chains, triple helix", "Glycine every 3rd residue", "Skin, tendon, bone", "Needs vitamin C to form well" },
  { "Mixed fold", "Has both helices and sheet", "Loops connect the parts", "Idealised teaching model" } };
static void build(int id) {
  int k = id - 1; nr = 0;
  if (id == NPROT) { custom(); align(); }
  else if (id == 0) { crambin(); align(); }
  else if (k == 0) helix(22, 0, 0, 1, 0);
  else if (k == 1) for (int s = 0; s < 4; s++) { int d = s & 1 ? -1 : 1; double x = (s - 1.5) * 4.8;
    if (s) loop_to(x, d * -11.5, 0, -d * 2.5); strand(8, x, 0, d, .05); }
  else if (k == 2) for (int s = 0; s < 4; s++) { static const double X[4] = { -5, 5, 5, -5 }, Z[4] = { -5, -5, 5, 5 }; int d = s & 1 ? -1 : 1;
    if (s) loop_to(X[s], -d * 12, Z[s], -d * 3); helix(16, X[s], Z[s], d, s); }
  else if (k == 3) for (int s = 0; s < 8; s++) { int d = s & 1 ? -1 : 1;
    for (int i = 0; i < 9; i++) { double t = d * (i - 4) * 2.9, a = s * PI_ / 4 + t * .065, r = 9 + t * t * .012;
      if (s && !i) loop_to(r * cos(a), t, r * sin(a), -d * 2.5);
      add(r * cos(a), t, r * sin(a), -sin(a), -.35, cos(a), 'E'); } }
  else if (k == 4) for (int s = 0; s < 2; s++) for (int i = 0; i < 36; i++) {
      double y = (i - 17.5) * 1.45, sup = s * PI_ + y * .12, a = i * 100 * PI_ / 180;
      add(4.8 * cos(sup) + 2.2 * cos(a), y, 4.8 * sin(sup) + 2.2 * sin(a), -sin(sup) * .3, 1, cos(sup) * .3, s && !i ? 'B' : 'H'); }
  else if (k == 5) for (int s = 0; s < 3; s++) for (int i = 0; i < 16; i++) {
      double y = (i - 7.5) * 2.9, a = s * 2 * PI_ / 3 + y * .16;
      add(3.6 * cos(a), y + s * .9, 3.6 * sin(a), 0, 1, 0, s && !i ? 'B' : 'L'); }
  else { for (int s = 0; s < 3; s++) { int d = s & 1 ? -1 : 1; if (s) loop_to((s - 1) * 4.8, -d * 9.5, -4, -d * 2); strand(6, (s - 1) * 4.8, -4, d, .04); }
    loop_to(-4, -12, 5, -2); helix(13, -4, 5, -1, 0); loop_to(5, -11, 5, -3); helix(13, 5, 5, 1, 0); }
}

/* ------------------------------------------------ drawing */
typedef struct { double x[4], y[4], z; uint8_t fill, kind; } poly_t;
static poly_t Q[MAXR * SUB]; static int nq;
static double yaw = .5, pitch = .25, zoom = 1; static int spin, style, st, sel, ltop;

static void quad_fill(const poly_t *q) {
  double lo = 1e9, hi = -1e9; for (int i = 0; i < 4; i++) { lo = fmin(lo, q->y[i]); hi = fmax(hi, q->y[i]); }
  for (int y = (int)ceil(lo); y <= (int)floor(hi); y++) { double a = 1e9, b = -1e9;
    for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; if ((q->y[i] - y) * (q->y[j] - y) > 0 || q->y[i] == q->y[j]) continue;
      double x = q->x[i] + (q->x[j] - q->x[i]) * (y - q->y[i]) / (q->y[j] - q->y[i]); a = fmin(a, x); b = fmax(b, x); }
    if (a <= b) gfx_hline((int)lround(a), (int)lround(b), y, q->fill); }
}
static int cmpz(const void *a, const void *b) { double d = ((const poly_t *)a)->z - ((const poly_t *)b)->z; return d < 0 ? -1 : d > 0; }
static void rot(const double *p, double *o) {
  double u = p[0] * cos(yaw) - p[2] * sin(yaw), w = p[0] * sin(yaw) + p[2] * cos(yaw);
  o[0] = u; o[1] = p[1] * cos(pitch) - w * sin(pitch); o[2] = p[1] * sin(pitch) + w * cos(pitch);
}
static double cr(double a, double b, double c, double d, double t) {
  return .5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t);
}
static int lx(double v) { return (int)lround(v); }
static void draw3d(int cx) {
  double c[3] = { 0 }, len = 1, rad = 1;
  for (int i = 0; i < nr; i++) for (int k = 0; k < 3; k++) c[k] += R_[i].p[k] / nr;
  for (int i = 0; i < nr; i++) { len = fmax(len, fabs(R_[i].p[1] - c[1])); rad = fmax(rad, hypot(R_[i].p[0] - c[0], R_[i].p[2] - c[2])); }
  double s = zoom * fmin(86 / (len + 1), 23 / rad); nq = 0;   /* long axis lies across the wide screen */
  for (int i = 0; i + 1 < nr; i++) {
    if (R_[i + 1].ss == 'B') continue;                               /* chain break */
    int a = i && R_[i].ss != 'B' ? i - 1 : i, d = i + 2 < nr && R_[i + 2].ss != 'B' ? i + 2 : i + 1;
    double pv[3] = { 0 }, wv[3] = { 0 };
    for (int j = 0; j <= SUB; j++) {
      double t = (double)j / SUB, p[3], w[3], q[3], v[3];
      for (int k = 0; k < 3; k++) { p[k] = cr(R_[a].p[k], R_[i].p[k], R_[i + 1].p[k], R_[d].p[k], t) - c[k]; w[k] = R_[i].w[k] * (1 - t) + R_[i + 1].w[k] * t; }
      rot(p, q); rot(w, v);
      double half = R_[i].ss == 'H' ? 1.2 : R_[i].ss == 'E' ? 1.4 : .45;
      if (R_[i].ss == 'E' && (i + 2 >= nr || R_[i + 2].ss != 'E')) half = 2.4 * (1 - t) + .2;   /* arrowhead */
      if (style) half = 0;
      double nv = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) + 1e-9;
      for (int k = 0; k < 3; k++) v[k] *= half * s / nv;
      for (int k = 0; k < 3; k++) q[k] *= s;
      { double t0 = q[0]; q[0] = q[1] + cx; q[1] = t0 + 31; t0 = v[0]; v[0] = v[1]; v[1] = t0; }
      if (j) {
        poly_t *o = &Q[nq++];
        o->x[0] = pv[0] - wv[0]; o->y[0] = pv[1] - wv[1]; o->x[1] = pv[0] + wv[0]; o->y[1] = pv[1] + wv[1];
        o->x[2] = q[0] + v[0];   o->y[2] = q[1] + v[1];   o->x[3] = q[0] - v[0];   o->y[3] = q[1] - v[1];
        o->z = (pv[2] + q[2]) * .5; o->kind = (uint8_t)R_[i].ss;
        double face = (q[0] - pv[0]) * v[1] - (q[1] - pv[1]) * v[0];
        o->fill = face > 0 ? 1 : 0;              /* outer face light, inner face grey */
      }
      for (int k = 0; k < 3; k++) { pv[k] = q[k]; wv[k] = v[k]; }
    }
  }
  qsort(Q, (size_t)nq, sizeof *Q, cmpz);
  gfx_clip(0, 8, JY_LCD_W, 56);
  for (int n = 0; n < nq; n++) {
    poly_t *q = &Q[n];
    if (!style && q->kind != 'L' && q->kind != 'B') {
      quad_fill(q);
      gfx_line(lx(q->x[0]), lx(q->y[0]), lx(q->x[3]), lx(q->y[3]), 2);
      gfx_line(lx(q->x[1]), lx(q->y[1]), lx(q->x[2]), lx(q->y[2]), 2);
    } else {
      int x0 = lx((q->x[0] + q->x[1]) / 2), y0 = lx((q->y[0] + q->y[1]) / 2), x1 = lx((q->x[2] + q->x[3]) / 2), y1 = lx((q->y[2] + q->y[3]) / 2), lv = q->z < 0 ? 1 : 2;
      gfx_line(x0, y0, x1, y1, lv);
      if (!style) gfx_line(x0 + 1, y0, x1 + 1, y1, lv);
      if (style == 2 && n % 2 == 0) { int r = q->z < 0 ? 1 : 2; gfx_fill(x1 - r, y1 - r, 2 * r + 1, 2 * r + 1, lv); }
    }
  }
  gfx_noclip();
}

/* ------------------------------------------------ app */
enum { V_3D, V_INFO, V_RES };
static int view, res;
static void spot(const double *at, int r) {                                 /* screen position of residue i, as draw3d places it */
  double c[3] = { 0 }, len = 1, rad = 1, p[3], q[3];
  for (int n = 0; n < nr; n++) for (int k = 0; k < 3; k++) c[k] += R_[n].p[k] / nr;
  for (int n = 0; n < nr; n++) { len = fmax(len, fabs(R_[n].p[1] - c[1])); rad = fmax(rad, hypot(R_[n].p[0] - c[0], R_[n].p[2] - c[2])); }
  double s = zoom * fmin(86 / (len + 1), 22 / (rad + 1));
  for (int k = 0; k < 3; k++) p[k] = at[k] - c[k];
  rot(p, q); int x = lx(q[1] * s + 96), y = lx(q[0] * s + 31);
  if (r) gfx_fill(x - r - 1, y - r - 1, 2 * r + 3, 2 * r + 3, 0);
  gfx_fill(x - r, y - r, 2 * r + 1, 2 * r + 1, 2);
}
static const char *kind(char a) {
  switch (a) { case 'A': case 'V': case 'I': case 'L': case 'M': case 'F': case 'W': case 'P': return "hydrophobic";
    case 'K': case 'R': return "positive"; case 'D': case 'E': return "negative"; case 'G': return "small, flexible"; default: return "polar"; }
}
static const char *aa3(char a) {
  static const char *const T[] = { "Ala", "", "Cys", "Asp", "Glu", "Phe", "Gly", "His", "Ile", "", "Lys", "Leu", "Met", "Asn", "", "Pro", "Gln", "Arg", "Ser", "Thr", "", "Val", "Trp", "", "Tyr" };
  return T[a - 'A'];
}
static ptext PT;
static const char *const AA[] = { "A","R","N","D","C","Q","E","G","H","I","L","K","M","F","P","S","T","W","Y","V" };
static const char *const SS[] = { "H", "E", "L" };
static const char *seq(void) { return sel == NPROT ? MY[0] : CSEQ; }
static void edit(void) { pt_init(&PT, AA, 20, MY[0], 62, 0); st = 2; }
static void open_it(void) { if (sel == NPROT && !MY[0][0]) { edit(); return; } build(sel); st = 1; view = V_3D; res = 0; zoom = 1; yaw = .5; pitch = .25; spin = 1; }
static void tick(uint32_t ms) { if (st == 0 && br_tick(ms)) open_it(); if (st == 1 && spin && view == V_3D) yaw += ms * .0009; }
static void p_enter(void) { g_xtick = tick; st = 0; }
static const char *pname(int i) { return NAME[i]; }
static void p_key(int k) {
  if (st == 0) { if (k == JK_BACK || k == JK_AC) { ui_goto_home(); return; } if (br_key(k, NPROT + 1, &sel)) open_it(); return; }
  if (st == 2) { int r = pt_key(&PT, k);
    if (r < 0) st = 0; else if (r > 0 && PT.n) { snprintf(MY[0], 64, "%s", PT.s); pt_init(&PT, SS, 3, MY[1], PT.n, 0); st = 3; } return; }
  if (st == 3) { int r = pt_key(&PT, k);
    if (r < 0) edit();
    else if (r > 0) { int n = (int)strlen(MY[0]); char def = PT.n ? 'L' : 'H';   /* empty = one helix, short = loops */
      for (int i = 0; i < n; i++) MY[1][i] = i < PT.n ? PT.s[i] : def;
      MY[1][n] = 0; open_it(); }
    return; }
  if (k == JK_BACK || k == JK_AC) { st = 0; return; }
  if (k == JK_OK) { view = (view + 1) % (sel == 0 || sel == NPROT ? 3 : 2); return; }
  if (k == JK_EXE) { spin = !spin; return; }
  if (k == JK_UP) pitch += .2; else if (k == JK_DOWN) pitch -= .2;
  else if (k == JK_LEFT) { if (view == V_RES) res = (res + nr - 1) % nr; else yaw -= .2; }
  else if (k == JK_RIGHT) { if (view == V_RES) res = (res + 1) % nr; else yaw += .2; }
  else if (k == JK_ADD && zoom < 4) zoom *= 1.15; else if (k == JK_SUB && zoom > .4) zoom /= 1.15;
}
static void p_draw(void) {
  static const char *const STY[] = { "Ribbon", "Trace", "Beads" };
  char b[80];
  if (st == 0) { g_xtitle = "Protein 3D"; br_draw(pname, NPROT + 1, sel, &ltop); return; }
  if (st >= 2) { g_xtitle = st == 2 ? "Sequence" : "Shape: H E L"; pt_draw(&PT, 10); return; }
  g_xtitle = sel == NPROT ? "My protein" : NAME[sel];
  if (view == V_INFO && sel == NPROT) { int h = 0, e = 0, w = 0;
    for (int i = 0; i < nr; i++) { h += MY[1][i] == 'H'; e += MY[1][i] == 'E'; w += !strcmp(kind(MY[0][i]), "hydrophobic"); }
    snprintf(b, sizeof b, "%d residues", nr); gfx_text(&jy_fontM, 3, 11, b, 2);
    snprintf(b, sizeof b, "helix %d, sheet %d, loop %d", h, e, nr - h - e); gfx_text(&jy_fontM, 3, 22, b, 2);
    snprintf(b, sizeof b, "hydrophobic: %d%%", nr ? 100 * w / nr : 0); gfx_text(&jy_fontM, 3, 33, b, 2);
    gfx_text(&jy_fontM, 3, 44, "A sketch, not a prediction", 2); return; }
  if (view == V_INFO) { for (int i = 0; i < 4; i++) gfx_text(&jy_fontM, 3, 11 + i * 11, INFO[sel][i], 2); return; }
  if (view == V_RES) { int keep = style; style = 1; draw3d(96); style = keep; spot(R_[res].p, 2);
    snprintf(b, sizeof b, "%s %d: %s", aa3(seq()[res]), res + 1, seq()[res] == 'C' ? "can make S-S bonds" : kind(seq()[res])); gfx_text(&jy_fontS, 2, 56, b, 2); return; }
  draw3d(96);
  if (sel == 0) for (int n = 0; n < 3; n++) {                       /* disulfide bonds, dotted */
    for (int t = 1; t < 6; t++) { double m[3]; const double *x = R_[SSB[n][0] - 1].p, *y = R_[SSB[n][1] - 1].p;
      for (int k = 0; k < 3; k++) m[k] = x[k] + (y[k] - x[k]) * t / 6.0;
      spot(m, 0); } }
  snprintf(b, sizeof b, "%d res", nr);
  gfx_text(&jy_fontS, 2, 56, STY[style], 2); gfx_text_r(&jy_fontS, 190, 56, sel == 0 ? "OK: info" : b, 2);
}
enum { M_STYLE = 0x72000, M_LIST, M_EDIT };
static menuitem MM[3];
static void p_tools(void) { MM[0] = (menuitem){ "Change style", M_STYLE, 0, 0 }; MM[1] = (menuitem){ "Protein list", M_LIST, 0, 0 }; MM[2] = (menuitem){ "Edit my protein", M_EDIT, 0, 0 }; ui_open_tools(MM, sel == NPROT && st == 1 ? 3 : 2); }
static int p_menu(int id) {
  if (id == M_STYLE) { style = (style + 1) % 3; view = V_3D; ui_menu_close(); return 1; }
  if (id == M_EDIT) { edit(); ui_menu_close(); return 1; }
  if (id == M_LIST) { st = 0; ui_menu_close(); return 1; }
  return 0;
}
const appvt app_prot = { p_enter, p_key, p_draw, p_menu, p_tools, NULL };
