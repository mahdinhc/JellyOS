/* Matrix and Vector apps: variable lists, grid editors, calculation screen. */
#include "core.h"
#include <stdio.h>

typedef struct { int isvec, st, sel, cur; grid G; form F; double D[16]; calcscr CS; } mv;
enum { MV_LIST, MV_DIM, MV_EDIT, MV_CALC };
enum { MVM_CALC = 0x56000, MVM_LIST, MVM_DEL, MVM_ADV };
static mv MT, VC;
static const char *const HC[] = { "1", "2", "3", "4" }, *const HV[] = { "Vct" }, *const LD[] = { "Row", "Col" }, *const LV[] = { "Dim" };
static void mv_enter(mv *m, int isvec) { m->isvec = isvec; m->st = MV_LIST; m->sel = 0; cs_init(&m->CS, 0); g_cs = &m->CS; }
static void load_grid(mv *m) {
  int k = m->sel, r, c; if (m->isvec) { r = M.vecn[k]; c = 1; } else { r = M.matr[k]; c = M.matc[k]; }
  for (int i = 0; i < 16; i++) m->D[i] = 0; if (m->isvec) for (int i = 0; i < r; i++) m->D[i] = M.vec[k][i]; else for (int i = 0; i < r * c; i++) m->D[i] = M.mat[k][i];
  grid_init(&m->G, m->D, c, r, r, m->isvec ? HV : HC); m->G.adv = 1; m->G.rows = r;
}
static void store_grid(mv *m) { int k = m->sel; if (m->isvec) { for (int i = 0; i < M.vecn[k]; i++) M.vec[k][i] = m->D[i]; } else for (int i = 0; i < M.matr[k] * M.matc[k]; i++) M.mat[k][i] = m->D[i]; }
static void mv_key(mv *m, int k) {
  g_cs = &m->CS;
  switch (m->st) {
    case MV_LIST:
      if (k == JK_UP && m->sel > 0) m->sel--; else if (k == JK_DOWN && m->sel < 3) m->sel++;
      else if (k == JK_OK) { static const char *const L[2] = { "Row", "Col" }; if (m->isvec) { form_init(&m->F, 1, LV); m->F.val[0] = M.vecdef[m->sel] ? M.vecn[m->sel] : 3; } else { form_init(&m->F, 2, L); m->F.val[0] = M.matdef[m->sel] ? M.matr[m->sel] : 2; m->F.val[1] = M.matdef[m->sel] ? M.matc[m->sel] : 2; } m->F.has[0] = m->F.has[1] = 1; m->st = MV_DIM; }
      else if (k == JK_EXE) { cs_init(&m->CS, 0); g_cs = &m->CS; m->st = MV_CALC; } break;
    case MV_DIM:
      if (k == JK_AC || k == JK_BACK) { m->st = MV_LIST; break; }
      if (form_key(&m->F, k)) { int a = (int)m->F.val[0], b = m->isvec ? 1 : (int)m->F.val[1], s = m->sel;
        if (m->isvec) { if (a < 2 || a > 3) { ui_error(E_RANGE, 0); break; } if (!M.vecdef[s] || M.vecn[s] != a) { for (int i = 0; i < 4; i++) M.vec[s][i] = 0; } M.vecn[s] = (uint8_t)a; M.vecdef[s] = 1; }
        else { if (a < 1 || a > 4 || b < 1 || b > 4) { ui_error(E_RANGE, 0); break; } if (!M.matdef[s] || M.matr[s] != a || M.matc[s] != b) memset(M.mat[s], 0, sizeof M.mat[s]); M.matr[s] = (uint8_t)a; M.matc[s] = (uint8_t)b; M.matdef[s] = 1; }
        load_grid(m); m->st = MV_EDIT; } break;
    case MV_EDIT:
      if ((k == JK_AC && !m->G.in.ed.n) || k == JK_BACK) { store_grid(m); m->st = MV_LIST; break; }
      if (k == JK_OK && !m->G.in.ed.n) { store_grid(m); cs_init(&m->CS, 0); g_cs = &m->CS; m->st = MV_CALC; break; }
      grid_key(&m->G, k); store_grid(m); break;
    case MV_CALC: cs_key(&m->CS, k); break;
  }
}
static void mv_draw(mv *m) {
  switch (m->st) {
    case MV_LIST: for (int i = 0; i < 4; i++) { char b[32]; int y = 8 + i * 14; int def = m->isvec ? M.vecdef[i] : M.matdef[i];
        if (m->isvec) snprintf(b, sizeof b, "Vct%c", 'A' + i); else snprintf(b, sizeof b, "Mat%c", 'A' + i); int x = gfx_text(&jy_fontL, 4, y, b, 2);
        if (def) { if (m->isvec) snprintf(b, sizeof b, "%d", M.vecn[i]); else snprintf(b, sizeof b, "%d\xc3\x97%d", M.matr[i], M.matc[i]); gfx_text_r(&jy_fontL, 184, y, b, 2); } else gfx_text_r(&jy_fontL, 184, y, "None", 2);
        if (i == m->sel) gfx_invert(1, y, 183, 14); } break;
    case MV_DIM: { char b[16]; snprintf(b, sizeof b, "%s%c", m->isvec ? "Vct" : "Mat", 'A' + m->sel); gfx_text(&jy_fontM, 2, 9, b, 2); gfx_hline(0, 191, 19, 1); for (int i = 0; i < m->F.n; i++) { int y = 22 + i * 14; int x = gfx_text(&jy_fontL, 4, y, m->F.label[i], 2); x = gfx_text(&jy_fontL, x + 2, y, "=", 2); if (i == m->F.sel && m->F.in.ed.n) ed_draw(&m->F.in.ed, x + 4, y + 11, 0, 150, 1); else { char v[16]; snprintf(v, sizeof v, "%g", m->F.val[i]); gfx_text_r(&jy_fontL, 184, y, v, 2); } if (i == m->F.sel && !m->F.in.ed.n) gfx_invert(1, y, 183, 14); } } break;
    case MV_EDIT: { char b[16]; snprintf(b, sizeof b, "%s%c", m->isvec ? "Vct" : "Mat", 'A' + m->sel); gfx_text(&jy_fontS, 150, 9, b, 2); grid_draw(&m->G, 8); } break;
    case MV_CALC: cs_draw(&m->CS); break;
  }
}
#define MI(l, t) { l, 0x10000 | (t), 0, 0 }
static const menuitem MAT_CAT[] = { MI("MatA", TK_MATV0), MI("MatB", TK_MATV0 + 1), MI("MatC", TK_MATV0 + 2), MI("MatD", TK_MATV0 + 3), MI("MatAns", TK_MATV0 + 4), MI("Det(", TK_FUNC0 + FN_DET), MI("Trn(", TK_FUNC0 + FN_TRN), MI("Ident(", TK_FUNC0 + FN_IDENT) };
static const menuitem VEC_CAT[] = { MI("VctA", TK_VECV0), MI("VctB", TK_VECV0 + 1), MI("VctC", TK_VECV0 + 2), MI("VctD", TK_VECV0 + 3), MI("VctAns", TK_VECV0 + 4), MI("Dot(", TK_FUNC0 + FN_DOTP), MI("Angle(", TK_FUNC0 + FN_ANGLE), MI("UnitV(", TK_FUNC0 + FN_UNITV), MI("Abs(", TK_FUNC0 + FN_ABS), MI("\xc2\xb7 (dot)", TK_DOT) };
static const menuitem MAT_ALL[] = { { "Matrix", 0, MAT_CAT, 8 } }, VEC_ALL[] = { { "Vector", 0, VEC_CAT, 10 } };
static menuitem TM[4];
static mv *cur(void) { return g_app == APP_MAT ? &MT : &VC; }
static void mat_enter(void) { mv_enter(&MT, 0); } static void vec_enter(void) { mv_enter(&VC, 1); }
static void mat_key(int k) { mv_key(&MT, k); } static void vec_key(int k) { mv_key(&VC, k); }
static void mat_draw(void) { mv_draw(&MT); } static void vec_draw(void) { mv_draw(&VC); }
static void mv_tools(void) { mv *m = cur(); int n = 0; if (m->st == MV_LIST) { TM[n++] = (menuitem){ "Calculate", MVM_CALC, 0, 0 }; TM[n++] = (menuitem){ "Delete All", MVM_DEL, 0, 0 }; } else if (m->st == MV_CALC) TM[n++] = (menuitem){ m->isvec ? "Vector List" : "Matrix List", MVM_LIST, 0, 0 }; if (!m->isvec && (m->st == MV_LIST || m->st == MV_CALC)) TM[n++] = (menuitem){ "RREF, Eigen, LU..", MVM_ADV, 0, 0 };
  if (n) ui_open_tools(TM, n); }
static int mv_menu(int id) { mv *m = cur();
  if (id == MVM_CALC) { cs_init(&m->CS, 0); g_cs = &m->CS; m->st = MV_CALC; } else if (id == MVM_LIST) m->st = MV_LIST;
  else if (id == MVM_ADV) ui_launch(APP_LIN);
  else if (id == MVM_DEL) { if (m->isvec) memset(M.vecdef, 0, sizeof M.vecdef); else memset(M.matdef, 0, sizeof M.matdef); } return 0; }
static void mat_cat(void) { mv *m = &MT; if (m->st == MV_CALC) { g_cs = &m->CS; ui_open_catalog(&m->CS, MAT_ALL, 1); } }
static void vec_cat(void) { mv *m = &VC; if (m->st == MV_CALC) { g_cs = &m->CS; ui_open_catalog(&m->CS, VEC_ALL, 1); } }
const appvt app_mat = { mat_enter, mat_key, mat_draw, mv_menu, mv_tools, mat_cat }, app_vec = { vec_enter, vec_key, vec_draw, mv_menu, mv_tools, vec_cat };
