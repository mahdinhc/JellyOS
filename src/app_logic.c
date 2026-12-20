/* Logic: Boolean expressions over A-D. Truth table, minimal SOP/POS, K-map with groups, canonical forms,
   gates, 4-bit adder, flip-flop timing and an equivalence check. Ported from the concepts archive (apps/logic). */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ------------------------------------------------ expression parser: ! ' not, & * and, ^ xor, | + or, 0 1 A-D, ( ) */
static const char *lp; static int lbad, lrow, lnv;
static int lor_(void);
static int lis(char c) { while (*lp == ' ') lp++; if (*lp == c) { lp++; return 1; } return 0; }
static int latom(void) {
  int v = 0; while (*lp == ' ') lp++;
  if (lis('!')) return !latom();
  if (lis('(')) { v = lor_(); if (!lis(')')) lbad = 1; }
  else if (*lp >= 'A' && *lp <= 'D') { int k = *lp - 'A'; if (k >= lnv) lbad = 1; else v = (lrow >> (lnv - 1 - k)) & 1; lp++; }
  else if (*lp == '0' || *lp == '1') v = *lp++ - '0';
  else lbad = 1;
  while (lis('\'')) v = !v;
  return v;
}
static int land_(void) { int v = latom(); for (;;) { if (lis('&') || lis('*')) v &= latom(); else break; } return v; }
static int lxor_(void) { int v = land_(); while (lis('^')) v ^= land_(); return v; }
static int lor_(void) { int v = lxor_(); for (;;) { if (lis('|') || lis('+')) v |= lxor_(); else break; } return v; }
static int vars_of(const char *e) { int n = 1; for (; *e; e++) if (*e >= 'A' && *e <= 'D' && *e - 'A' + 1 > n) n = *e - 'A' + 1; return n; }
/* truth table over nv variables as a bit mask (bit r = value in row r, A is the top bit of r); -1 on a syntax error */
static int truth(const char *e, int nv) {
  int t = 0; lbad = 0; lnv = nv;
  if (!*e) return -1;
  for (int r = 0; r < (1 << nv); r++) { lrow = r; lp = e; t |= lor_() << r; while (*lp == ' ') lp++; if (*lp) lbad = 1; }
  return lbad ? -1 : t;
}
/* ------------------------------------------------ minimal sum of products (Quine-McCluskey + exact cover) */
static int pm[81], pv[81], np_, best[10], bn, bl, cur_[10], NV;
static int cover(int m, int v) { int c = 0; for (int r = 0; r < (1 << NV); r++) if ((r & m) == v) c |= 1 << r; return c; }
static void search(int left, int n, int lits) {
  if (!left) { if (n < bn || (n == bn && lits < bl)) { bn = n; bl = lits; memcpy(best, cur_, sizeof cur_); } return; }
  if (n >= bn || n >= 9) return;
  int r = 0; while (!(left >> r & 1)) r++;
  for (int i = 0; i < np_; i++) { int c = cover(pm[i], pv[i]); if (c >> r & 1) { cur_[n] = i; search(left & ~c, n + 1, lits + __builtin_popcount((unsigned)pm[i])); } }
}
static int sop[10][2], nsop, sop_lits;                      /* the chosen terms: mask, value */
static void minimise(int t, int nv) {                       /* fills sop[], nsop */
  NV = nv; int all = (int)((1u << (1 << nv)) - 1); nsop = 0; sop_lits = 0;
  if (t == 0 || t == all) return;
  np_ = 0;
  for (int m = 0; m < (1 << nv); m++) for (int v = 0; v < (1 << nv); v++) {
    if (v & ~m) continue; if (cover(m, v) & ~t) continue;
    int prime = 1; for (int b = 1; b < (1 << nv); b <<= 1) if (m & b) if (!(cover(m & ~b, v & ~b) & ~t)) prime = 0;
    if (prime) { pm[np_] = m; pv[np_] = v; np_++; }
  }
  bn = 10; bl = 999; search(t, 0, 0);
  for (int i = 0; i < bn; i++) { sop[i][0] = pm[best[i]]; sop[i][1] = pv[best[i]]; sop_lits += __builtin_popcount((unsigned)pm[best[i]]); }
  nsop = bn;
}
static void term_str(int m, int v, int nv, char *o, int pos) {  /* product term (or sum clause when pos) */
  char *p = o; for (int k = 0; k < nv; k++) { int b = 1 << (nv - 1 - k); if (m & b) { if (pos && p != o) *p++ = '+'; *p++ = (char)('A' + k); if (pos ? (v & b) : !(v & b)) *p++ = '\''; } } *p = 0;
}
static void sop_string(int t, int nv, char *out, int cap) {
  int all = (int)((1u << (1 << nv)) - 1); if (t == 0) { snprintf(out, cap, "0"); return; } if (t == all) { snprintf(out, cap, "1"); return; }
  minimise(t, nv); char *o = out; *o = 0;
  for (int i = 0; i < nsop; i++) { char b[16]; term_str(sop[i][0], sop[i][1], nv, b, 0); if (strlen(out) + strlen(b) + 4 >= (size_t)cap) break; if (i) strcat(out, " + "); strcat(out, b); }
}
static void pos_string(int t, int nv, char *out, int cap) { /* minimal product of sums, from the complement */
  int all = (int)((1u << (1 << nv)) - 1); if (t == 0) { snprintf(out, cap, "0"); return; } if (t == all) { snprintf(out, cap, "1"); return; }
  minimise(~t & all, nv); out[0] = 0;
  for (int i = 0; i < nsop; i++) { char b[16], c[24]; term_str(sop[i][0], sop[i][1], nv, b, 1); snprintf(c, sizeof c, "(%s)", b); if (strlen(out) + strlen(c) + 1 >= (size_t)cap) break; strcat(out, c); }
}

/* ------------------------------------------------ state */
enum { P_TABLE, P_SIMP, P_KMAP, P_FORMS, P_GATES, P_ADDER, P_TIME, P_CMP, P_COUNT };
static const char *const PAGE[P_COUNT] = { "Truth table", "Simplify", "K-map", "Forms", "Gates", "Adder", "Timing", "Compare" };
static char EF[64] = "A&B | !A&C", EG[64] = "A&B | B&C | A&C";
static int tF, tG, nvF = 3, nvG = 3, nvC = 3, page, ksel, gsel, ga, gb, ad_a = 5, ad_b = 3, ad_c, ad_row, ff, edit_mode, ecur, erow, ed_which = -1, ed_active;
static uint8_t tin[2][16]; static int tin_init;
static ptext PT; static int mode_entry;   /* 1 while the palette editor is open */
static const char *const PAL[] = { "A", "B", "C", "D", "!", "&", "|", "^", "(", ")", "'", "0", "1", "+", "*" };
static const char *const PRESET[] = { "A&B | !A&C", "A^B^C", "A&B | B&C | A&C", "A&B&!C | A&B&C | !A&!B", "(A|B) & !(A&B)", "A^B^C^D", "!(A&B) & (A|B|C)", "A&!B | !A&B | C&D" };
static const char *const PRESET_L[] = { "Mux  A?B:C", "Parity of 3", "Majority of 3", "Simplify demo", "XOR (A|B)&!(AB)", "Parity of 4", "NAND AND OR", "Two pairs" };
enum { L_EDITF = 0x70000, L_EDITG, L_PAGE, L_PRESET, L_PAGEPICK = 0x70100, L_PRESETPICK = 0x70200, L_FF = 0x70300, L_EDITMODE, L_NEWRAND, L_SWAP, L_CLEARIN };
static void recalc(void) {
  int nv = vars_of(EF); int t = truth(EF, nv); if (t >= 0) { tF = t; nvF = nv; }
  nv = vars_of(EG); t = truth(EG, nv); if (t >= 0) { tG = t; nvG = nv; }
}
static void init_tin(void) {
  if (tin_init) return; tin_init = 1;
  static const char *D = "0011110000111100", *J = "0110010010100110", *K = "0001101000011010";
  for (int i = 0; i < 16; i++) { tin[0][i] = (uint8_t)(D[i] - '0'); tin[1][i] = (uint8_t)(K[i] - '0'); } (void)J;
}
static void l_enter(void) { g_xtick = NULL; init_tin(); recalc(); mode_entry = 0; }

/* ------------------------------------------------ drawing helpers */
static void bit_at(int x, int y, const jy_font *f, int b, int inv) { char s[2] = { (char)('0' + b), 0 }; if (inv) { gfx_fill(x - 2, y - 1, f->w + 4, f->h + 1, 2); gfx_text(f, x, y, s, 0); } else gfx_text(f, x, y, s, 2); }
static void title(void) { static char t[24]; snprintf(t, sizeof t, "%s %d/%d", PAGE[page], page + 1, P_COUNT); g_xtitle = t; }
static void expr_line(int y, const char *lbl, const char *e) { char b[48]; snprintf(b, sizeof b, "%s%s", lbl, e); gfx_text(&jy_fontS, 2, y, b, 2); }

static void draw_table(void) {
  expr_line(9, "F = ", EF);
  int nv = nvF, cols = 1 << nv; const jy_font *f = nv == 4 ? &jy_fontS : &jy_fontM; int pitch = nv == 4 ? 8 : 10, y = 19, cw = cols > 8 ? 11 : 22, x0 = 14 + (cols > 8 ? 0 : 6);
  for (int r = 0; r <= nv; r++) {
    char l[2] = { r < nv ? (char)('A' + r) : 'F', 0 }; gfx_text(f, 3, y + r * pitch, l, 2);
    for (int c = 0; c < cols; c++) { int b = r < nv ? (c >> (nv - 1 - r)) & 1 : (tF >> c) & 1; bit_at(x0 + c * cw + (cw - f->w) / 2 - 1, y + r * pitch, f, b, r == nv && b); }
    if (r == nv - 1) gfx_hline(1, 190, y + r * pitch + pitch - 1, 1);
  }
}
static void draw_simp(void) {
  expr_line(9, "F = ", EF); char s[160]; int nv = nvF;
  sop_string(tF, nv, s, sizeof s); gfx_text(&jy_fontS, 2, 21, "SOP", 2); gfx_text(&jy_fontM, 24, 20, s, 2);
  int lits = 0, terms = 0; minimise(tF, nv); lits = sop_lits; terms = nsop; if (tF == 0 || tF == (int)((1u << (1 << nv)) - 1)) lits = terms = 0;
  pos_string(tF, nv, s, sizeof s); gfx_text(&jy_fontS, 2, 35, "POS", 2); gfx_text(&jy_fontM, 24, 34, s, 2);
  char b[48]; snprintf(b, sizeof b, "%d term%s, %d literal%s in SOP", terms, terms == 1 ? "" : "s", lits, lits == 1 ? "" : "s"); gfx_text(&jy_fontS, 2, 50, b, 2);
  gfx_hline(0, 191, 47, 1);
}
static void draw_kmap(void) {
  int nv = nvF, rb = nv >= 4 ? 2 : nv >= 2 ? 1 : 0, cb = nv - rb, R = 1 << rb, C = 1 << cb; static const int G2[4] = { 0, 1, 3, 2 };
  int cw = C == 4 ? 26 : C == 2 ? 30 : 34, rh = 9, x0 = 56, y0 = 18; if (R == 1) rh = 12;
  char h[8]; minimise(tF, nv); int nt = nsop; if (ksel > nt) ksel = 0;
  snprintf(h, sizeof h, "%s", nv == 4 ? "AB\\CD" : nv == 3 ? "A\\BC" : nv == 2 ? "A\\B" : "A");
  gfx_text(&jy_fontS, 4, 9, h, 2);
  for (int c = 0; c < C; c++) { char s[4]; int g = C == 4 ? G2[c] : c; for (int k = 0; k < cb; k++) s[k] = (char)('0' + ((g >> (cb - 1 - k)) & 1)); s[cb] = 0; gfx_text(&jy_fontS, x0 + c * cw + (cw - gfx_text_w(&jy_fontS, s)) / 2, 9, s, 2); }
  for (int r = 0; r < R; r++) {
    char s[4]; int g = R == 4 ? G2[r] : r; for (int k = 0; k < rb; k++) s[k] = (char)('0' + ((g >> (rb - 1 - k)) & 1)); s[rb] = 0; if (rb) gfx_text(&jy_fontS, 40 - gfx_text_w(&jy_fontS, s) / 2 - 6, y0 + r * rh + 1, s, 2);
    for (int c = 0; c < C; c++) {
      int gc = C == 4 ? G2[c] : c, gr = R == 4 ? G2[r] : r, row = (gr << cb) | gc, v = (tF >> row) & 1; int x = x0 + c * cw, y = y0 + r * rh;
      bit_at(x + (cw - 5) / 2, y + (rh - 8) / 2 + 1, &jy_fontS, v, 0); if (v) gfx_invert(x, y, cw, rh);
      if (ksel > 0 && (row & sop[ksel - 1][0]) == sop[ksel - 1][1]) { gfx_rect(x + 2, y + 1, cw - 4, rh - 2, v ? 0 : 2); }
    }
  }
  char b[48];
  if (ksel == 0) snprintf(b, sizeof b, "UP/DOWN: show the %d group%s", nt, nt == 1 ? "" : "s");
  else { char t[16]; term_str(sop[ksel - 1][0], sop[ksel - 1][1], nv, t, 0); snprintf(b, sizeof b, "Group %d/%d  %s", ksel, nt, t[0] ? t : "1"); }
  if (nt == 0) snprintf(b, sizeof b, "F is constant %d", tF ? 1 : 0);
  gfx_hline(0, 191, 56, 1); gfx_text(&jy_fontS, 2, 57, b, 2);
}
static void list_of(int t, int nv, int want, char *o, int cap) {
  int k = 0; o[0] = 0; for (int r = 0; r < (1 << nv); r++) if (((t >> r) & 1) == want) { char b[8]; snprintf(b, sizeof b, "%s%d", k ? "," : "", r); if ((int)strlen(o) + (int)strlen(b) >= cap - 1) break; strcat(o, b); k++; }
}
static void draw_forms(void) {
  char s[96]; int nv = nvF, N = 1 << nv, ones = __builtin_popcount((unsigned)tF);
  expr_line(9, "F = ", EF);
  list_of(tF, nv, 1, s, sizeof s); gfx_text(&jy_fontS, 2, 20, "\xce\xa3m(", 2); gfx_text(&jy_fontS, 22, 20, s, 2); gfx_text(&jy_fontS, 22 + gfx_text_w(&jy_fontS, s), 20, ")", 2);
  list_of(tF, nv, 0, s, sizeof s); gfx_text(&jy_fontS, 2, 31, "M(", 2); gfx_text(&jy_fontS, 12, 31, s, 2); gfx_text(&jy_fontS, 12 + gfx_text_w(&jy_fontS, s), 31, ")", 2);
  snprintf(s, sizeof s, "%d of %d rows are 1", ones, N); gfx_text(&jy_fontS, 2, 43, s, 2);
  gfx_text(&jy_fontM, 2, 52, ones == N ? "Tautology (always 1)" : ones == 0 ? "Contradiction (always 0)" : "Contingent", 2);
}
/* ---- gates ---- */
static void arc_(double cx, double cy, double rx, double ry) { double px = cx, py = cy - ry; for (int i = 1; i <= 24; i++) { double a = -1.5708 + i * 3.14159 / 24, x = cx + rx * cos(a), y = cy + ry * sin(a); gfx_line((int)lround(px), (int)lround(py), (int)lround(x), (int)lround(y), 2); px = x; py = y; } }
static void gate_draw(int x, int y, int kind, int inv) {
  int out;
  if (kind == 0) { gfx_vline(x, y, y + 20, 2); gfx_hline(x, x + 10, y, 2); gfx_hline(x, x + 10, y + 20, 2); arc_(x + 10, y + 10, 10, 10); out = x + 20; }
  else if (kind == 3) { gfx_line(x, y, x, y + 20, 2); gfx_line(x, y, x + 18, y + 10, 2); gfx_line(x, y + 20, x + 18, y + 10, 2); out = x + 18; }
  else { arc_(x, y + 10, 6, 10); arc_(x, y + 10, 22, 10); if (kind == 2) arc_(x - 5, y + 10, 6, 10); out = x + 22; }
  if (inv) { gfx_rect(out + 1, y + 8, 5, 5, 2); out += 5; }
  gfx_hline(out + 1, out + 14, y + 10, 2);
  if (kind == 3) gfx_hline(x - 16, x, y + 10, 2); else { int in = kind ? x + 4 : x; gfx_hline(x - 16, in, y + 5, 2); gfx_hline(x - 16, in, y + 15, 2); }
}
static const struct { const char *nm; int kind, inv; } GT[7] = { { "AND", 0, 0 }, { "OR", 1, 0 }, { "NOT", 3, 1 }, { "NAND", 0, 1 }, { "NOR", 1, 1 }, { "XOR", 2, 0 }, { "XNOR", 2, 1 } };
static int gate_out(int g, int a, int b) { switch (g) { case 0: return a & b; case 1: return a | b; case 2: return !a; case 3: return !(a & b); case 4: return !(a | b); case 5: return a ^ b; default: return !(a ^ b); } }
static void draw_gates(void) {
  int g = gsel, one = g == 2, F = gate_out(g, ga, gb);
  gfx_text(&jy_fontL, 3, 9, GT[g].nm, 2);
  gate_draw(44, 22, GT[g].kind, GT[g].inv);
  char s[8]; snprintf(s, sizeof s, "A=%d", ga); gfx_text(&jy_fontS, 2, one ? 28 : 22, s, 2); if (!one) { snprintf(s, sizeof s, "B=%d", gb); gfx_text(&jy_fontS, 2, 36, s, 2); }
  snprintf(s, sizeof s, "F=%d", F); gfx_text(&jy_fontM, 100, 28, s, 2); if (F) gfx_invert(98, 27, 20, 11);
  if (one) { gfx_text(&jy_fontM, 138, 12, "A  F", 2); for (int i = 0; i < 2; i++) { snprintf(s, sizeof s, "%d  %d", i, gate_out(g, i, 0)); gfx_text(&jy_fontM, 138, 24 + i * 11, s, 2); if (i == ga) gfx_invert(136, 23 + i * 11, 33, 11); } }
  else { gfx_text(&jy_fontM, 134, 11, "A B  F", 2); for (int i = 0; i < 4; i++) { snprintf(s, sizeof s, "%d %d  %d", i >> 1, i & 1, gate_out(g, i >> 1, i & 1)); gfx_text(&jy_fontM, 134, 22 + i * 10, s, 2); if (i == ga * 2 + gb) gfx_invert(132, 21 + i * 10, 45, 10); } }
  gfx_hline(0, 191, 56, 1); gfx_text(&jy_fontS, 2, 57, "UP/DOWN gate   +:A   -:B", 2);
}
/* ---- adder ---- */
static void bits4(int v, char *o) { for (int i = 0; i < 4; i++) o[i] = (char)('0' + ((v >> (3 - i)) & 1)); o[4] = 0; }
static void draw_adder(void) {
  char b[40], x[8]; int sum = ad_a + ad_b + ad_c, S = sum & 15, co = sum >> 4;
  bits4(ad_a, x); snprintf(b, sizeof b, "A    %s  = %d", x, ad_a); gfx_text(&jy_fontM, 4, 9, b, 2);
  bits4(ad_b, x); snprintf(b, sizeof b, "B    %s  = %d", x, ad_b); gfx_text(&jy_fontM, 4, 20, b, 2);
  snprintf(b, sizeof b, "Cin  %d", ad_c); gfx_text(&jy_fontM, 4, 31, b, 2);
  gfx_invert(1, 8 + ad_row * 11, 130, 11);
  gfx_hline(0, 191, 43, 1);
  bits4(S, x); snprintf(b, sizeof b, "Sum  %s  = %d", x, S); gfx_text(&jy_fontM, 4, 45, b, 2);
  int c = ad_c; char cc[8]; for (int i = 0; i < 4; i++) { int bit = 3 - i, a = (ad_a >> bit) & 1, bb = (ad_b >> bit) & 1; (void)a; (void)bb; cc[i] = '0'; } (void)c;
  { int carry = ad_c; char chain[8]; for (int bit = 0; bit < 4; bit++) { int a = (ad_a >> bit) & 1, bb = (ad_b >> bit) & 1; carry = (a & bb) | (carry & (a ^ bb)); chain[3 - bit] = (char)('0' + carry); } chain[4] = 0;
    snprintf(b, sizeof b, "Cout %d", co); gfx_text(&jy_fontM, 4, 56 - 1, b, 2); snprintf(b, sizeof b, "carries %s", chain); gfx_text(&jy_fontS, 68, 57, b, 2); }
  gfx_text(&jy_fontS, 138, 12, "UP/DOWN pick", 2); gfx_text(&jy_fontS, 138, 20, "+/- change", 2);
  snprintf(b, sizeof b, "%d+%d+%d", ad_a, ad_b, ad_c); gfx_text(&jy_fontS, 138, 31, b, 2);
}
/* ---- flip-flop timing ---- */
static const char *const FFN[4] = { "D", "T", "JK", "SR" }; static const char *const FFI[4][2] = { { "D", "" }, { "T", "" }, { "J", "K" }, { "S", "R" } };
static int ff_inputs(void) { return ff >= 2 ? 2 : 1; }
static void ff_sim(int *q, int *bad) {
  int s = 0; for (int i = 0; i < 16; i++) { int a = tin[0][i], b = tin[1][i]; bad[i] = 0;
    switch (ff) { case 0: s = a; break; case 1: s ^= a; break; case 2: s = a && b ? !s : a ? 1 : b ? 0 : s; break; default: if (a && b) bad[i] = 1; else if (a) s = 1; else if (b) s = 0; break; }
    q[i] = s; }
}
static void wave(int x0, int y, const int *v, const int *prev0, int edge) {   /* waveform 8 px high, changes at mid-cycle when edge */
  int last = prev0 ? *prev0 : v[0];
  for (int i = 0; i < 16; i++) { int x = x0 + i * 10, a = edge ? last : v[i], b = v[i], ya = a ? y : y + 8, yb = b ? y : y + 8;
    gfx_hline(x, x + (edge ? 5 : 10), ya, 2); if (edge) { if (a != b) gfx_vline(x + 5, y, y + 8, 2); gfx_hline(x + 5, x + 10, yb, 2); } else if (i && v[i] != v[i - 1]) gfx_vline(x, y, y + 8, 2); last = v[i]; }
}
static void draw_time(void) {
  int q[16], bad[16], clk[16], in0[16], in1[16], z = 0; for (int i = 0; i < 16; i++) { clk[i] = 1; in0[i] = tin[0][i]; in1[i] = tin[1][i]; }
  ff_sim(q, bad); int n = ff_inputs();
  gfx_text(&jy_fontS, 2, 10, "CLK", 2);
  for (int i = 0; i < 16; i++) { int x = 28 + i * 10; gfx_hline(x, x + 4, 18, 2); gfx_vline(x + 5, 10, 18, 2); gfx_hline(x + 5, x + 9, 10, 2); if (i < 15) gfx_vline(x + 10, 10, 18, 2); }
  for (int r = 0; r < n; r++) { gfx_text(&jy_fontS, 2, 24 + r * 12 + 1, FFI[ff][r], 2); wave(28, 24 + r * 12, r ? in1 : in0, NULL, 0); }
  int qy = 24 + n * 12; gfx_text(&jy_fontS, 2, qy + 1, "Q", 2); wave(28, qy, q, &z, 1);
  if (edit_mode) gfx_invert(28 + ecur * 10, 24 + erow * 12 - 1, 10, 10);
  char b[40]; snprintf(b, sizeof b, "%s flip-flop  %s", FFN[ff], edit_mode ? "OK:toggle bit BACK:done" : "OK:edit EXE:random"); gfx_text(&jy_fontS, 2, 57, b, 2);
  for (int i = 0; i < 16; i++) if (bad[i]) gfx_text(&jy_fontS, 28 + i * 10 + 2, qy + 10, "?", 2);
  (void)clk; (void)z;
}
/* ---- compare ---- */
static void draw_cmp(void) {
  expr_line(9, "F = ", EF); expr_line(19, "G = ", EG);
  int nv = nvF > nvG ? nvF : nvG, a = truth(EF, nv), b = truth(EG, nv); if (a < 0 || b < 0) { a = tF; b = tG; }
  int diff = a ^ b, nd = __builtin_popcount((unsigned)diff); char s[64];
  gfx_hline(0, 191, 29, 1);
  gfx_text(&jy_fontL, 3, 32, nd ? "F is not G" : "F = G  (equal)", 2);
  if (nd) { char l[48]; list_of(diff, nv, 1, l, sizeof l); snprintf(s, sizeof s, "differ in %d of %d rows", nd, 1 << nv); gfx_text(&jy_fontS, 2, 47, s, 2); snprintf(s, sizeof s, "rows: %s", l); gfx_text(&jy_fontS, 2, 56, s, 2); }
  else { char o[48]; sop_string(a, nv, o, sizeof o); snprintf(s, sizeof s, "both = %s", o); gfx_text(&jy_fontS, 2, 50, s, 2); }
}
static void l_draw(void) {
  if (mode_entry) { g_xtitle = ed_which ? "Edit G" : "Edit F"; pt_draw(&PT, 10); return; }
  title();
  switch (page) { case P_TABLE: draw_table(); break; case P_SIMP: draw_simp(); break; case P_KMAP: draw_kmap(); break; case P_FORMS: draw_forms(); break; case P_GATES: draw_gates(); break;
    case P_ADDER: draw_adder(); break; case P_TIME: draw_time(); break; case P_CMP: draw_cmp(); break; }
}
/* ------------------------------------------------ keys and menus */
static void open_edit(int which) { ed_which = which; pt_init(&PT, PAL, 15, which ? EG : EF, 60, 0); mode_entry = 1; }
static void finish_edit(void) {
  char *dst = ed_which ? EG : EF; int nv = vars_of(PT.s); int t = truth(PT.s, nv);
  if (t < 0) { ui_message("Bad expression", "use A-D ! & | ^ ( )"); return; }
  snprintf(dst, 64, "%s", PT.s); mode_entry = 0; recalc(); ksel = 0;
}
static void adder_change(int d) { if (ad_row == 0) ad_a = (ad_a + d + 16) & 15; else if (ad_row == 1) ad_b = (ad_b + d + 16) & 15; else ad_c ^= 1; }
static void l_key(int k) {
  if (mode_entry) { int r = pt_key(&PT, k); if (r == 1) finish_edit(); else if (r == -1) mode_entry = 0; return; }
  if (page == P_TIME && edit_mode) {
    if (k == JK_LEFT) ecur = (ecur + 15) % 16; else if (k == JK_RIGHT) ecur = (ecur + 1) % 16; else if (k == JK_UP) erow = erow > 0 ? erow - 1 : ff_inputs() - 1; else if (k == JK_DOWN) erow = erow + 1 < ff_inputs() ? erow + 1 : 0;
    else if (k == JK_OK || k == JK_EXE) tin[erow][ecur] ^= 1; else if (k == JK_BACK || k == JK_AC) edit_mode = 0; return; }
  if (k == JK_LEFT) { page = (page + P_COUNT - 1) % P_COUNT; return; } if (k == JK_RIGHT) { page = (page + 1) % P_COUNT; return; }
  switch (page) {
    case P_TABLE: case P_SIMP: case P_FORMS: if (k == JK_OK || k == JK_EXE) open_edit(0); break;
    case P_KMAP: { minimise(tF, nvF); int nt = nsop; if (k == JK_DOWN) ksel = (ksel + 1) % (nt + 1); else if (k == JK_UP) ksel = (ksel + nt) % (nt + 1); else if (k == JK_OK || k == JK_EXE) open_edit(0); break; }
    case P_GATES: if (k == JK_DOWN) gsel = (gsel + 1) % 7; else if (k == JK_UP) gsel = (gsel + 6) % 7; else if (k == JK_ADD) ga ^= 1; else if (k == JK_SUB) gb ^= 1; break;
    case P_ADDER: if (k == JK_UP) ad_row = (ad_row + 2) % 3; else if (k == JK_DOWN) ad_row = (ad_row + 1) % 3; else if (k == JK_ADD) adder_change(1); else if (k == JK_SUB) adder_change(-1); break;
    case P_TIME: if (k == JK_OK) { edit_mode = 1; ecur = 0; erow = 0; } else if (k == JK_EXE) { for (int r = 0; r < 2; r++) for (int i = 0; i < 16; i++) tin[r][i] = (uint8_t)(jy_rand() < 0.5); } else if (k == JK_UP) ff = (ff + 3) % 4; else if (k == JK_DOWN) ff = (ff + 1) % 4; break;
    case P_CMP: if (k == JK_OK || k == JK_EXE) open_edit(1); break;
  }
}
static menuitem LM[8];
static void l_tools(void) {
  LM[0] = (menuitem){ "Edit F", L_EDITF, 0, 0 }; LM[1] = (menuitem){ "Edit G (compare)", L_EDITG, 0, 0 }; LM[2] = (menuitem){ "Presets", L_PRESET, 0, 0 }; LM[3] = (menuitem){ "Go to page", L_PAGE, 0, 0 };
  LM[4] = (menuitem){ "G := F", L_SWAP, 0, 0 }; ui_open_tools(LM, 5);
}
static int l_menu(int id) {
  switch (id) {
    case L_EDITF: ui_menu_close(); open_edit(0); return 1; case L_EDITG: ui_menu_close(); open_edit(1); return 1;
    case L_PAGE: ui_list_pick("Page", PAGE, P_COUNT, page, L_PAGEPICK); return 1;
    case L_PRESET: ui_list_pick("Preset F", PRESET_L, 8, 0, L_PRESETPICK); return 1;
    case L_SWAP: snprintf(EG, sizeof EG, "%s", EF); recalc(); return 0;
    case L_PAGEPICK: page = ui_picked(); ui_menu_close(); return 1;
    case L_PRESETPICK: snprintf(EF, sizeof EF, "%s", PRESET[ui_picked()]); recalc(); ksel = 0; ui_menu_close(); return 1;
  }
  return 0;
}
const appvt app_logic = { l_enter, l_key, l_draw, l_menu, l_tools, NULL };
