/* jelly-emu: native Windows (Win32) GUI front-end for JellyOS.
 * Uses a custom PaintBox child control for the LCD display and native Win32 BUTTON controls for all keys.
 * Persistent memory is stored in %USERPROFILE%\.jellyos.sav.
 */
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emu.h"

#define MAX_LCD_SCALE 3
#define LCD_MAX_W     (JY_LCD_W * MAX_LCD_SCALE)
#define LCD_MAX_H     (JY_LCD_H * MAX_LCD_SCALE)

#define WIN_CW      300
#define WIN_CH      460
#define ID_BTN_BASE 1000
#define ID_PAINTBOX 2000
#define TIMER_ID    1
#define TIMER_MS    50

enum {
  MODE_CALC = 0,
  MODE_LCD2,
  MODE_LCD3,
  MODE_COUNT
};

enum {
  IDM_MODE_CALC = 3001,
  IDM_MODE_LCD2,
  IDM_MODE_LCD3,
  IDM_MODE_CYCLE,
  IDM_CENTER_WIN,
  IDM_HELP_KEYS
};

typedef struct {
  int key;
  const wchar_t *label;
  const wchar_t *sh;
  const wchar_t *al;
  const wchar_t *tip;
  int x, y, w, h;
} WinKey;

static HWND g_hwnd_main;
static HWND g_hwnd_paintbox;
static HWND g_hwnd_tip;
static HMENU g_hmenu_view;
static HWND g_calc_ctrls[80];
static int g_num_calc_ctrls;
static int g_win_mode = MODE_CALC;
static HFONT g_font_ui;
static HFONT g_font_top;
static HFONT g_font_brand;
static HFONT g_font_sub;
static WinKey g_keys[JK_COUNT];
static uint32_t g_lcd_buf[LCD_MAX_W * LCD_MAX_H];

static int g_queue[512], g_qh, g_qt;
static DWORD g_last_queue_ms;

static void persist_path(char *out, size_t cap) {
  DWORD n = GetEnvironmentVariableA("USERPROFILE", out, (DWORD)cap);
  if (n == 0 || n >= cap - 16) snprintf(out, cap, ".jellyos.sav");
  else snprintf(out + n, cap - n, "\\.jellyos.sav");
}

static void load_state(void) {
  char p[MAX_PATH];
  persist_path(p, sizeof p);
  FILE *f = fopen(p, "rb");
  if (!f) return;
  size_t n = jy_persist_size();
  void *b = malloc(n);
  if (b && fread(b, 1, n, f) == n) jy_persist_load(b, n);
  free(b);
  fclose(f);
}

static int win32_battery(void) {
  SYSTEM_POWER_STATUS sps;
  if (GetSystemPowerStatus(&sps) && sps.BatteryLifePercent <= 100) {
    return (int)sps.BatteryLifePercent;
  }
  return -1;
}

static void save_state(void) {
  char p[MAX_PATH];
  persist_path(p, sizeof p);
  FILE *f = fopen(p, "wb");
  if (!f) return;
  size_t n = jy_persist_size();
  void *b = malloc(n);
  if (b) {
    jy_persist_save(b);
    fwrite(b, 1, n, f);
  }
  free(b);
  fclose(f);
}

static void trigger_key(int k) {
  if (k == JK_NONE) return;
  if (k == JK_ON && !jy_powered()) {
    jy_init();
    jy_key(JK_NONE);
  } else {
    jy_key(k);
  }
  if (jy_take_dirty() && g_hwnd_paintbox) {
    InvalidateRect(g_hwnd_paintbox, NULL, FALSE);
  }
}

static void trigger_combo(int mod_key, int key) {
  trigger_key(mod_key);
  trigger_key(key);
}

static int map_vkey(WPARAM vk) {
  switch (vk) {
    case VK_RETURN: return JK_EXE;
    case VK_BACK:   return JK_DEL;
    case VK_ESCAPE: return JK_AC;
    case VK_DELETE: return JK_AC;
    case VK_UP:     return JK_UP;
    case VK_DOWN:   return JK_DOWN;
    case VK_LEFT:   return JK_LEFT;
    case VK_RIGHT:  return JK_RIGHT;
    case VK_HOME:   return JK_HOME;
    case VK_SPACE:  return JK_OK;
    case VK_TAB:    return JK_ALPHA;
    case VK_F1:     return JK_SHIFT;
    case VK_F2:     return JK_ALPHA;
    case VK_F3:     return JK_HOME;
    case VK_F4:     return JK_CATALOG;
    case VK_F5:     return JK_TOOLS;
    case VK_F6:     return JK_SETTINGS;
    case VK_F7:     return JK_BACK;
    case VK_F8:     return JK_ON;
    default:        return JK_NONE;
  }
}

static bool handle_char(wchar_t ch) {
  switch (ch) {
    case L's': trigger_key(JK_SIN);    return true;
    case L'c': trigger_key(JK_COS);    return true;
    case L't': trigger_key(JK_TAN);    return true;
    case L'r': trigger_key(JK_SQRT);   return true;
    case L'f': trigger_key(JK_FRAC);   return true;
    case L'q': trigger_key(JK_SQR);    return true;
    case L'^':
    case L'p': trigger_key(JK_POW);    return true;
    case L'l': trigger_key(JK_LOG);    return true;
    case L'n': trigger_key(JK_LN);     return true;
    case L'v': trigger_key(JK_STO);    return true;
    case L'e': trigger_key(JK_EXP10);  return true;
    case L'a': trigger_key(JK_ANS);    return true;
    case L'i': trigger_key(JK_INV);    return true;
    case L'g': trigger_key(JK_ENG);    return true;
    case L'm': trigger_key(JK_FORMAT); return true;
    case L'_':
    case L'~': trigger_key(JK_NEG);    return true;
    case L'd': trigger_key(JK_DMS);    return true;
    case L'b': trigger_key(JK_BACK);   return true;
    case L'h': trigger_key(JK_HOME);   return true;
    case L'o': trigger_key(JK_OK);     return true;
    case L'S': trigger_key(JK_SHIFT);  return true;
    case L'A': trigger_key(JK_ALPHA);  return true;
    case L',': trigger_combo(JK_SHIFT, JK_RPAR);  return true;
    case L'!': trigger_combo(JK_SHIFT, JK_INV);   return true;
    case L'|': trigger_combo(JK_SHIFT, JK_LPAR);  return true;
    case L'P': trigger_combo(JK_SHIFT, JK_EXP10); return true;
    case L'E': trigger_combo(JK_SHIFT, JK_ANS);   return true;
    case L'R': trigger_combo(JK_SHIFT, JK_SQRT);  return true;
    case L'Q': trigger_combo(JK_SHIFT, JK_SQR);   return true;
    case L'y': trigger_combo(JK_ALPHA, JK_RPAR);  return true;
    case L'z': trigger_combo(JK_ALPHA, JK_LPAR);  return true;
    default:
      if (ch > 0 && ch < 128) {
        int k = emu_key_by_char((int)ch);
        if (k != JK_NONE) { trigger_key(k); return true; }
      }
      return false;
  }
}

static LRESULT CALLBACK PaintBoxProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
    case WM_ERASEBKGND:
      return 1;
    case WM_LBUTTONDOWN:
      SetFocus(g_hwnd_main);
      return 0;
    case WM_PAINT: {
      PAINTSTRUCT ps;
      HDC hdc = BeginPaint(hwnd, &ps);
      /* Calculator mode shows the LCD in a 252x84 box (1.31x). Draw it at its real size and let Windows enlarge it with
         nearest-neighbour (COLORONCOLOR): every pixel survives. Shrinking a 2x copy with HALFTONE blurred single-pixel dots away. */
      int sc = (g_win_mode == MODE_LCD3) ? 3 : (g_win_mode == MODE_LCD2) ? 2 : 1;
      int lw = JY_LCD_W * sc;
      int lh = JY_LCD_H * sc;
      emu_draw_lcd_only(g_lcd_buf, sc);

      BITMAPINFO bmi;
      ZeroMemory(&bmi, sizeof bmi);
      bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
      bmi.bmiHeader.biWidth = lw;
      bmi.bmiHeader.biHeight = -lh; /* top-down 32-bit RGB */
      bmi.bmiHeader.biPlanes = 1;
      bmi.bmiHeader.biBitCount = 32;
      bmi.bmiHeader.biCompression = BI_RGB;

      RECT rc;
      GetClientRect(hwnd, &rc);
      SetStretchBltMode(hdc, COLORONCOLOR);
      SetBrushOrgEx(hdc, 0, 0, NULL);
      StretchDIBits(
        hdc,
        0, 0, rc.right - rc.left, rc.bottom - rc.top,
        0, 0, lw, lh,
        g_lcd_buf, &bmi, DIB_RGB_COLORS, SRCCOPY
      );
      EndPaint(hwnd, &ps);
      return 0;
    }
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void track_calc_ctrl(HWND h) {
  if (h && g_num_calc_ctrls < (int)(sizeof g_calc_ctrls / sizeof g_calc_ctrls[0])) {
    g_calc_ctrls[g_num_calc_ctrls++] = h;
  }
}

static void add_button(HWND parent, const WinKey *wk) {
  if (wk->key > 0 && wk->key < JK_COUNT) g_keys[wk->key] = *wk;
  HWND btn = CreateWindowExW(
    0, L"BUTTON", L"",
    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
    wk->x, wk->y, wk->w, wk->h,
    parent, (HMENU)(UINT_PTR)(ID_BTN_BASE + wk->key),
    GetModuleHandleW(NULL), NULL
  );
  SendMessageW(btn, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
  track_calc_ctrl(btn);

  if (wk->tip && g_hwnd_tip) {
    TOOLINFOW ti;
    ZeroMemory(&ti, sizeof ti);
    ti.cbSize = sizeof ti;
    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    ti.hwnd = parent;
    ti.uId = (UINT_PTR)btn;
    ti.lpszText = (LPWSTR)wk->tip;
    SendMessageW(g_hwnd_tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
  }
}

static void build_controls(HWND hwnd) {
  HINSTANCE hInst = GetModuleHandleW(NULL);

  g_font_ui = CreateFontW(-11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
  g_font_top = CreateFontW(-8, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
  g_font_brand = CreateFontW(-12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
  g_font_sub = CreateFontW(-10, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

  /* Brand header */
  HWND lbl_brand = CreateWindowExW(0, L"STATIC", L"JellyOS",
    WS_CHILD | WS_VISIBLE | SS_LEFT, 8, 4, 60, 14, hwnd, NULL, hInst, NULL);
  SendMessageW(lbl_brand, WM_SETFONT, (WPARAM)g_font_brand, TRUE);
  track_calc_ctrl(lbl_brand);

  HWND lbl_sub = CreateWindowExW(0, L"STATIC", L"SCIENTIFIC",
    WS_CHILD | WS_VISIBLE | SS_RIGHT, 140, 5, 152, 14, hwnd, NULL, hInst, NULL);
  SendMessageW(lbl_sub, WM_SETFONT, (WPARAM)g_font_sub, TRUE);
  track_calc_ctrl(lbl_sub);

  /* PaintBox for LCD display (252x84 inner = 3:1 aspect ratio) */
  int cxEdge = GetSystemMetrics(SM_CXEDGE);
  int cyEdge = GetSystemMetrics(SM_CYEDGE);
  int pb_w = 252 + 2 * cxEdge;
  int pb_h = 84 + 2 * cyEdge;
  int pb_x = (WIN_CW - pb_w) / 2;
  g_hwnd_paintbox = CreateWindowExW(
    WS_EX_CLIENTEDGE, L"JellyPaintBox", NULL,
    WS_CHILD | WS_VISIBLE,
    pb_x, 20, pb_w, pb_h,
    hwnd, (HMENU)(UINT_PTR)ID_PAINTBOX, hInst, NULL
  );

  /* Native tooltip control for full names and SHIFT/ALPHA secondary labels */
  g_hwnd_tip = CreateWindowExW(
    WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
    WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
    CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
    hwnd, NULL, hInst, NULL
  );

  /* Header row (6 buttons across 284px: 6*44 + 5*4 = 284) */
  const WinKey hdr[] = {
    { JK_SHIFT,    L"SHF",  NULL,   NULL, L"SHIFT (F1 / S)",               8 + 0 * 48, 112, 44, 22 },
    { JK_ALPHA,    L"ALP",  NULL,   NULL, L"ALPHA (F2 / Tab / A)",         8 + 1 * 48, 112, 44, 22 },
    { JK_HOME,     L"HOME", L"QR",  NULL, L"HOME | SHIFT: QR (F3 / Home / h)", 8 + 2 * 48, 112, 44, 22 },
    { JK_CATALOG,  L"CAT",  NULL,   NULL, L"CATALOG (F4)",          8 + 3 * 48, 112, 44, 22 },
    { JK_TOOLS,    L"TOOL", NULL,   NULL, L"TOOLS (F5)",            8 + 4 * 48, 112, 44, 22 },
    { JK_SETTINGS, L"SET",  NULL,   NULL, L"SETTINGS (F6)",         8 + 5 * 48, 112, 44, 22 },
  };
  for (size_t i = 0; i < sizeof hdr / sizeof hdr[0]; i++) add_button(hwnd, &hdr[i]);

  /* Navigation cluster + BACK / ON */
  const WinKey nav[] = {
    { JK_BACK,  L"BACK",   NULL,   NULL, L"Back (F7 / b)",       8,   138, 58, 22 },
    { JK_ON,    L"ON",     L"OFF", NULL, L"SHIFT: OFF | (F8)",   234, 138, 58, 22 },
    { JK_UP,    L"\x25B2", NULL,   NULL, L"Up",                  129, 138, 42, 20 },
    { JK_LEFT,  L"\x25C0", NULL,   NULL, L"Left",                84,  160, 42, 20 },
    { JK_OK,    L"OK",     NULL,   NULL, L"OK (Space)",          129, 160, 42, 20 },
    { JK_RIGHT, L"\x25B6", NULL,   NULL, L"Right",               174, 160, 42, 20 },
    { JK_DOWN,  L"\x25BC", NULL,   NULL, L"Down",                129, 182, 42, 20 },
  };
  for (size_t i = 0; i < sizeof nav / sizeof nav[0]; i++) add_button(hwnd, &nav[i]);

  /* Scientific function rows (3 rows x 5 across 282px: 5*54 + 4*3 = 282) */
  const struct { int key; const wchar_t *lab, *sh, *al, *tip; } fn[] = {
    { JK_FRAC, L"\x25AA/\x25AA",       L"a b/c",           NULL, L"SHIFT: Mixed fraction | (f)" },
    { JK_SQRT, L"\x221A\x25AA",        L"\x00B3\x221A",    NULL, L"SHIFT: \x00B3\x221A (R) | (r)" },
    { JK_SQR,  L"x\x00B2",             L"x\x00B3",         NULL, L"SHIFT: x\x00B3 (Q) | (q)" },
    { JK_POW,  L"x^\x25AA",            L"\x25AA\x221A",    NULL, L"SHIFT: \x25AA\x221A | (^ or p)" },
    { JK_LOG,  L"log",                 L"10^x",            NULL, L"SHIFT: 10^x | (l)" },
    { JK_LN,   L"ln",                  L"e^x",             NULL, L"SHIFT: e^x | (n)" },
    { JK_NEG,  L"(-)",                 L"\x2220",          L"A", L"SHIFT: \x2220 | ALPHA: A | (~ or _)" },
    { JK_DMS,  L"\x00B0\x2032\x2033",  NULL,               L"B", L"ALPHA: B | (d)" },
    { JK_INV,  L"x\x207B\x00B9",       L"x!",              L"C", L"SHIFT: x! (!) | ALPHA: C | (i)" },
    { JK_SIN,  L"sin",                 L"sin\x207B\x00B9", L"D", L"SHIFT: sin\x207B\x00B9 | ALPHA: D | (s)" },
    { JK_COS,  L"cos",                 L"cos\x207B\x00B9", L"E", L"SHIFT: cos\x207B\x00B9 | ALPHA: E | (c)" },
    { JK_TAN,  L"tan",                 L"tan\x207B\x00B9", L"F", L"SHIFT: tan\x207B\x00B9 | ALPHA: F | (t)" },
    { JK_LPAR, L"(",                   L"|\x25AA|",        L"z", L"SHIFT: |\x25AA| (|) | ALPHA: z (z)" },
    { JK_RPAR, L")",                   L",",               L"y", L"SHIFT: , (,) | ALPHA: y (y)" },
    { JK_VARX, L"x",                   NULL,               NULL, L"Variable x" },
  };
  for (int i = 0; i < 15; i++) {
    WinKey wk = { fn[i].key, fn[i].lab, fn[i].sh, fn[i].al, fn[i].tip, 9 + (i % 5) * 57, 206 + (i / 5) * 26, 54, 23 };
    add_button(hwnd, &wk);
  }

  /* STO / ENG / FORMAT row */
  const WinKey mem[] = {
    { JK_STO,    L"STO", NULL, NULL, L"Store variable (v)", 9,   285, 111, 22 },
    { JK_ENG,    L"ENG", NULL, NULL, L"Engineering (g)",    123, 285, 111, 22 },
    { JK_FORMAT, L"FMT", NULL, NULL, L"FORMAT menu (m)",    237, 285, 54,  22 },
  };
  for (size_t i = 0; i < sizeof mem / sizeof mem[0]; i++) add_button(hwnd, &mem[i]);

  /* Number pad (4 rows x 5) */
  const struct { int key; const wchar_t *lab, *sh, *al, *tip; } num[] = {
    { JK_7,     L"7",          NULL,      NULL, NULL },
    { JK_8,     L"8",          NULL,      NULL, NULL },
    { JK_9,     L"9",          NULL,      NULL, NULL },
    { JK_DEL,   L"DEL",        L"INS",    NULL, L"SHIFT: INS | (Backspace)" },
    { JK_AC,    L"AC",         L"OFF",    NULL, L"SHIFT: OFF | (Esc / Delete)" },
    { JK_4,     L"4",          NULL,      NULL, NULL },
    { JK_5,     L"5",          NULL,      NULL, NULL },
    { JK_6,     L"6",          NULL,      NULL, NULL },
    { JK_MUL,   L"\x00D7",     NULL,      NULL, L"Multiply (*)" },
    { JK_DIV,   L"\x00F7",     NULL,      NULL, L"Divide (/)" },
    { JK_1,     L"1",          NULL,      NULL, NULL },
    { JK_2,     L"2",          NULL,      NULL, NULL },
    { JK_3,     L"3",          NULL,      NULL, NULL },
    { JK_ADD,   L"+",          NULL,      NULL, NULL },
    { JK_SUB,   L"-",          NULL,      NULL, NULL },
    { JK_0,     L"0",          NULL,      NULL, NULL },
    { JK_DOT,   L".",          L"Ran#",   NULL, L"SHIFT: Ran#" },
    { JK_EXP10, L"10^x",       L"\x03C0", NULL, L"\x00D7" L"10^x | SHIFT: \x03C0 (P) | (e)" },
    { JK_ANS,   L"Ans",        L"e",      NULL, L"SHIFT: e (E) | (a)" },
    { JK_EXE,   L"EXE",        L"\x2248", NULL, L"SHIFT: \x2248 | (Enter / =)" },
  };
  for (int i = 0; i < 20; i++) {
    WinKey wk = { num[i].key, num[i].lab, num[i].sh, num[i].al, num[i].tip, 9 + (i % 5) * 57, 312 + (i / 5) * 36, 54, 32 };
    add_button(hwnd, &wk);
  }
}

static LRESULT draw_button_labels(LPNMCUSTOMDRAW nmcd) {
  int id = (int)nmcd->hdr.idFrom - ID_BTN_BASE;
  if (id <= 0 || id >= JK_COUNT || !g_keys[id].label) return CDRF_DODEFAULT;
  if (nmcd->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYPOSTPAINT;
  if (nmcd->dwDrawStage != CDDS_POSTPAINT) return CDRF_DODEFAULT;

  const WinKey *wk = &g_keys[id];
  HDC hdc = nmcd->hdc;
  RECT rc = nmcd->rc;
  if (nmcd->uItemState & CDIS_SELECTED) OffsetRect(&rc, 1, 1);

  int old_bk = SetBkMode(hdc, TRANSPARENT);
  HFONT old_font = (HFONT)GetCurrentObject(hdc, OBJ_FONT);

  int has_top = (wk->sh != NULL || wk->al != NULL);
  if (has_top) {
    RECT rcTop = rc;
    rcTop.left += 3;
    rcTop.right -= 3;
    rcTop.top += 1;
    SelectObject(hdc, g_font_top);
    if (wk->sh) {
      SetTextColor(hdc, RGB(175, 110, 0));
      DrawTextW(hdc, wk->sh, -1, &rcTop, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    }
    if (wk->al) {
      SetTextColor(hdc, RGB(195, 40, 40));
      DrawTextW(hdc, wk->al, -1, &rcTop, DT_RIGHT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    }
  }

  RECT rcMain = rc;
  if (has_top) rcMain.top += 8;
  SelectObject(hdc, g_font_ui);
  SetTextColor(hdc, GetSysColor(COLOR_BTNTEXT));
  DrawTextW(hdc, wk->label, -1, &rcMain, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

  SelectObject(hdc, old_font);
  SetBkMode(hdc, old_bk);
  return CDRF_DODEFAULT;
}

static void get_work_area(HWND hwnd, RECT *wa) {
  HMONITOR mon = hwnd ? MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST) : NULL;
  if (mon) {
    MONITORINFO mi;
    mi.cbSize = sizeof mi;
    if (GetMonitorInfoW(mon, &mi)) { *wa = mi.rcWork; return; }
  }
  SystemParametersInfoW(SPI_GETWORKAREA, 0, wa, 0);
}

static void center_window(HWND hwnd) {
  RECT rc, wa;
  GetWindowRect(hwnd, &rc);
  get_work_area(hwnd, &wa);
  int w = rc.right - rc.left;
  int h = rc.bottom - rc.top;
  int x = wa.left + ((wa.right - wa.left) - w) / 2;
  int y = wa.top + ((wa.bottom - wa.top) - h) / 2;
  if (x < wa.left) x = wa.left;
  if (y < wa.top) y = wa.top;
  SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

static void apply_window_mode(HWND hwnd, int mode, bool center) {
  if (mode < 0 || mode >= MODE_COUNT) mode = MODE_CALC;
  g_win_mode = mode;

  int show_cmd = (mode == MODE_CALC) ? SW_SHOW : SW_HIDE;
  for (int i = 0; i < g_num_calc_ctrls; i++) {
    ShowWindow(g_calc_ctrls[i], show_cmd);
  }

  int cxEdge = GetSystemMetrics(SM_CXEDGE);
  int cyEdge = GetSystemMetrics(SM_CYEDGE);
  int cw, ch, pb_x, pb_y, pb_w, pb_h;

  if (mode == MODE_CALC) {
    cw = WIN_CW;
    ch = WIN_CH;
    pb_w = 252 + 2 * cxEdge;
    pb_h = 84 + 2 * cyEdge;
    pb_x = (cw - pb_w) / 2;
    pb_y = 20;
  } else {
    int sc = (mode == MODE_LCD3) ? 3 : 2;
    int pad = (mode == MODE_LCD3) ? 8 : 6;
    pb_w = JY_LCD_W * sc + 2 * cxEdge;
    pb_h = JY_LCD_H * sc + 2 * cyEdge;
    pb_x = pad;
    pb_y = pad;
    cw = pb_w + 2 * pad;
    ch = pb_h + 2 * pad;
  }

  if (g_hwnd_paintbox) {
    MoveWindow(g_hwnd_paintbox, pb_x, pb_y, pb_w, pb_h, TRUE);
    InvalidateRect(g_hwnd_paintbox, NULL, FALSE);
  }

  DWORD style = (DWORD)GetWindowLongPtrW(hwnd, GWL_STYLE);
  RECT rc = { 0, 0, cw, ch };
  AdjustWindowRectEx(&rc, style, GetMenu(hwnd) != NULL, 0);
  int nw = rc.right - rc.left;
  int nh = rc.bottom - rc.top;

  RECT cur, wa;
  GetWindowRect(hwnd, &cur);
  get_work_area(hwnd, &wa);

  int nx, ny;
  if (center) {
    nx = wa.left + ((wa.right - wa.left) - nw) / 2;
    ny = wa.top + ((wa.bottom - wa.top) - nh) / 2;
  } else {
    int cx = (cur.left + cur.right) / 2;
    int cy = (cur.top + cur.bottom) / 2;
    nx = cx - nw / 2;
    ny = cy - nh / 2;
  }
  if (nx + nw > wa.right) nx = wa.right - nw;
  if (ny + nh > wa.bottom) ny = wa.bottom - nh;
  if (nx < wa.left) nx = wa.left;
  if (ny < wa.top) ny = wa.top;

  SetWindowPos(hwnd, NULL, nx, ny, nw, nh, SWP_NOZORDER | SWP_NOACTIVATE);
  if (g_hmenu_view) {
    CheckMenuRadioItem(g_hmenu_view, IDM_MODE_CALC, IDM_MODE_LCD3, IDM_MODE_CALC + mode, MF_BYCOMMAND);
  }
  InvalidateRect(hwnd, NULL, TRUE);
}

static void show_shortcuts(HWND hwnd) {
  const wchar_t *msg =
    L"Window & View:\n"
    L"  Ctrl+1 / Ctrl+2 / Ctrl+3 : Full Calc / Screen 2x / Screen 3x\n"
    L"  F9 : Cycle Window Mode\n"
    L"  Ctrl+L : Center Window\n"
    L"  F12 / Ctrl+H : This Help\n\n"
    L"Navigation & System:\n"
    L"  Arrows / Space : D-Pad / OK\n"
    L"  Enter or = : EXE\n"
    L"  Backspace : DEL   |   Esc or Delete : AC\n"
    L"  Home or h : HOME  |   b : BACK\n"
    L"  F1..F8 : SHIFT, ALPHA, HOME, CATALOG, TOOLS, SETTINGS, BACK, ON\n"
    L"  Tab : ALPHA       |   S / A : SHIFT / ALPHA\n\n"
    L"Math & Scientific:\n"
    L"  0-9, ., +, -, *, /, (, ), ^ : Standard input\n"
    L"  s / c / t : sin / cos / tan\n"
    L"  r / R : sqrt / cbrt   |   q / Q : x\x00B2 / x\x00B3\n"
    L"  f : fraction          |   p : power (x^)\n"
    L"  l / n : log / ln      |   i / ! : x\x207B\x00B9 / x!\n"
    L"  e / P : \x00D7" L"10^x / \x03C0   |   a / E : Ans / e\n"
    L"  ~ or _ : (-) negate   |   | : |x| abs   |   , : comma\n"
    L"  x / y / z : variables |   v : STO   |   g : ENG   |   m : FORMAT";
  MessageBoxW(hwnd, msg, L"JellyOS Keyboard Shortcuts", MB_OK | MB_ICONINFORMATION);
}

static HMENU create_app_menu(void) {
  HMENU bar = CreateMenu();
  g_hmenu_view = CreatePopupMenu();
  AppendMenuW(g_hmenu_view, MF_STRING, IDM_MODE_CALC, L"&Calculator (Full)\tCtrl+1");
  AppendMenuW(g_hmenu_view, MF_STRING, IDM_MODE_LCD2, L"Screen Only (&2x)\tCtrl+2");
  AppendMenuW(g_hmenu_view, MF_STRING, IDM_MODE_LCD3, L"Screen Only (&3x)\tCtrl+3");
  AppendMenuW(g_hmenu_view, MF_STRING, IDM_MODE_CYCLE, L"Cycle &Mode\tF9");
  AppendMenuW(g_hmenu_view, MF_SEPARATOR, 0, NULL);
  AppendMenuW(g_hmenu_view, MF_STRING, IDM_CENTER_WIN, L"Center &Window\tCtrl+L");
  CheckMenuRadioItem(g_hmenu_view, IDM_MODE_CALC, IDM_MODE_LCD3, IDM_MODE_CALC, MF_BYCOMMAND);

  HMENU help = CreatePopupMenu();
  AppendMenuW(help, MF_STRING, IDM_HELP_KEYS, L"&Keyboard Shortcuts...\tF12");

  AppendMenuW(bar, MF_POPUP, (UINT_PTR)g_hmenu_view, L"&View");
  AppendMenuW(bar, MF_POPUP, (UINT_PTR)help, L"&Help");
  return bar;
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
    case WM_CREATE:
      build_controls(hwnd);
      SetTimer(hwnd, TIMER_ID, TIMER_MS, NULL);
      return 0;

    case WM_NOTIFY: {
      LPNMHDR hdr = (LPNMHDR)lParam;
      if (hdr && hdr->code == NM_CUSTOMDRAW) {
        return draw_button_labels((LPNMCUSTOMDRAW)lParam);
      }
      break;
    }

    case WM_COMMAND: {
      int id = LOWORD(wParam);
      if (HIWORD(wParam) == BN_CLICKED && id >= ID_BTN_BASE && id < ID_BTN_BASE + JK_COUNT) {
        trigger_key(id - ID_BTN_BASE);
        SetFocus(hwnd);
        return 0;
      }
      switch (id) {
        case IDM_MODE_CALC:  apply_window_mode(hwnd, MODE_CALC, false); return 0;
        case IDM_MODE_LCD2:  apply_window_mode(hwnd, MODE_LCD2, false); return 0;
        case IDM_MODE_LCD3:  apply_window_mode(hwnd, MODE_LCD3, false); return 0;
        case IDM_MODE_CYCLE: apply_window_mode(hwnd, (g_win_mode + 1) % MODE_COUNT, false); return 0;
        case IDM_CENTER_WIN: center_window(hwnd); return 0;
        case IDM_HELP_KEYS:  show_shortcuts(hwnd); return 0;
      }
      break;
    }

    case WM_CONTEXTMENU: {
      POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
      if (pt.x == -1 && pt.y == -1) {
        RECT rc;
        GetWindowRect(hwnd, &rc);
        pt.x = (rc.left + rc.right) / 2;
        pt.y = (rc.top + rc.bottom) / 2;
      }
      TrackPopupMenu(g_hmenu_view, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
      return 0;
    }

    case WM_KEYDOWN: {
      bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
      if (ctrl) {
        if (wParam == '1') { apply_window_mode(hwnd, MODE_CALC, false); return 0; }
        if (wParam == '2') { apply_window_mode(hwnd, MODE_LCD2, false); return 0; }
        if (wParam == '3') { apply_window_mode(hwnd, MODE_LCD3, false); return 0; }
        if (wParam == 'L') { center_window(hwnd); return 0; }
        if (wParam == 'H' || wParam == VK_OEM_2) { show_shortcuts(hwnd); return 0; }
      }
      if (wParam == VK_F9) { apply_window_mode(hwnd, (g_win_mode + 1) % MODE_COUNT, false); return 0; }
      if (wParam == VK_F12) { show_shortcuts(hwnd); return 0; }

      int k = map_vkey(wParam);
      if (k) {
        trigger_key(k);
        return 0;
      }
      break;
    }

    case WM_CHAR:
      if (handle_char((wchar_t)wParam)) return 0;
      break;

    case WM_TIMER:
      if (wParam == TIMER_ID) {
        jy_tick(TIMER_MS);
        if (g_qh < g_qt) {
          DWORD now = GetTickCount();
          if (now - g_last_queue_ms >= 160) {
            g_last_queue_ms = now;
            trigger_key(g_queue[g_qh++]);
          }
        }
        if (jy_take_dirty() && g_hwnd_paintbox) {
          InvalidateRect(g_hwnd_paintbox, NULL, FALSE);
        }
      }
      return 0;

    case WM_DESTROY:
      KillTimer(hwnd, TIMER_ID);
      save_state();
      if (g_font_brand) DeleteObject(g_font_brand);
      if (g_font_sub) DeleteObject(g_font_sub);
      if (g_font_top) DeleteObject(g_font_top);
      if (g_font_ui && g_font_ui != GetStockObject(DEFAULT_GUI_FONT)) DeleteObject(g_font_ui);
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void parse_args(void) {
  for (int i = 1; i < __argc; i++) {
    if (!strcmp(__argv[i], "--keys") && i + 1 < __argc) {
      char *copy = _strdup(__argv[++i]);
      if (copy) {
        for (char *tk = strtok(copy, " "); tk && g_qt < 500; tk = strtok(NULL, " ")) {
          int k = emu_key_by_name(tk);
          if (k) g_queue[g_qt++] = k;
        }
        free(copy);
      }
    } else if (!strcmp(__argv[i], "--type") && i + 1 < __argc) {
      for (const char *c = __argv[++i]; *c && g_qt < 500; c++) {
        int k = emu_key_by_char(*c);
        if (k) g_queue[g_qt++] = k;
      }
    }
  }
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmdLine, int nCmdShow) {
  (void)hPrev; (void)lpCmdLine;
  parse_args();

  INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES };
  InitCommonControlsEx(&icc);

  jy_host_battery = win32_battery;
  jy_host_flush = save_state;
  load_state();
  jy_init();
  jy_key(JK_NONE);

  WNDCLASSEXW pbc;
  ZeroMemory(&pbc, sizeof pbc);
  pbc.cbSize = sizeof pbc;
  pbc.lpfnWndProc = PaintBoxProc;
  pbc.hInstance = hInst;
  pbc.hCursor = LoadCursorW(NULL, IDC_ARROW);
  pbc.lpszClassName = L"JellyPaintBox";
  RegisterClassExW(&pbc);

  WNDCLASSEXW wc;
  ZeroMemory(&wc, sizeof wc);
  wc.cbSize = sizeof wc;
  wc.lpfnWndProc = MainWndProc;
  wc.hInstance = hInst;
  wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
  wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
  wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
  wc.lpszClassName = L"JellyEmuWindow";
  RegisterClassExW(&wc);

  HMENU hMenu = create_app_menu();
  DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  RECT rc = { 0, 0, WIN_CW, WIN_CH };
  AdjustWindowRectEx(&rc, style, TRUE, 0);

  g_hwnd_main = CreateWindowExW(
    0, L"JellyEmuWindow", L"JellyOS Calculator Emulator",
    style, 0, 0,
    rc.right - rc.left, rc.bottom - rc.top,
    NULL, hMenu, hInst, NULL
  );
  if (!g_hwnd_main) return 1;

  center_window(g_hwnd_main);
  ShowWindow(g_hwnd_main, nCmdShow);
  UpdateWindow(g_hwnd_main);
  SetFocus(g_hwnd_main);

  MSG msg;
  while (GetMessageW(&msg, NULL, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  return (int)msg.wParam;
}
