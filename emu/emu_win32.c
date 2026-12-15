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

#define LCD_SCALE   2
#define LCD_W       (JY_LCD_W * LCD_SCALE)
#define LCD_H       (JY_LCD_H * LCD_SCALE)

#define WIN_CW      300
#define WIN_CH      460
#define ID_BTN_BASE 1000
#define ID_PAINTBOX 2000
#define TIMER_ID    1
#define TIMER_MS    50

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
static HFONT g_font_ui;
static HFONT g_font_top;
static HFONT g_font_brand;
static HFONT g_font_sub;
static WinKey g_keys[JK_COUNT];
static uint32_t g_lcd_buf[LCD_W * LCD_H];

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

static int map_char(wchar_t ch) {
  switch (ch) {
    case L's': return JK_SIN;
    case L'c': return JK_COS;
    case L't': return JK_TAN;
    case L'r': return JK_SQRT;
    case L'f': return JK_FRAC;
    case L'q': return JK_SQR;
    case L'^': case L'p': return JK_POW;
    case L'l': return JK_LOG;
    case L'n': return JK_LN;
    case L'v': return JK_STO;
    case L'e': return JK_EXP10;
    case L'a': return JK_ANS;
    case L'i': return JK_INV;
    case L'g': return JK_ENG;
    case L'm': return JK_FORMAT;
    case L'_': case L'~': return JK_NEG;
    case L'd': return JK_DMS;
    case L'b': return JK_BACK;
    case L'h': return JK_HOME;
    case L'S': return JK_SHIFT;
    case L'A': return JK_ALPHA;
    case L'o': return JK_OK;
    case L',': return JK_SHIFT;
    default:
      if (ch > 0 && ch < 128) return emu_key_by_char((int)ch);
      return JK_NONE;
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
      emu_draw_lcd_only(g_lcd_buf, LCD_SCALE);

      BITMAPINFO bmi;
      ZeroMemory(&bmi, sizeof bmi);
      bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
      bmi.bmiHeader.biWidth = LCD_W;
      bmi.bmiHeader.biHeight = -LCD_H; /* top-down 32-bit RGB */
      bmi.bmiHeader.biPlanes = 1;
      bmi.bmiHeader.biBitCount = 32;
      bmi.bmiHeader.biCompression = BI_RGB;

      RECT rc;
      GetClientRect(hwnd, &rc);
      SetStretchBltMode(hdc, HALFTONE);
      SetBrushOrgEx(hdc, 0, 0, NULL);
      StretchDIBits(
        hdc,
        0, 0, rc.right - rc.left, rc.bottom - rc.top,
        0, 0, LCD_W, LCD_H,
        g_lcd_buf, &bmi, DIB_RGB_COLORS, SRCCOPY
      );
      EndPaint(hwnd, &ps);
      return 0;
    }
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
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

  HWND lbl_sub = CreateWindowExW(0, L"STATIC", L"SCIENTIFIC",
    WS_CHILD | WS_VISIBLE | SS_RIGHT, 140, 5, 152, 14, hwnd, NULL, hInst, NULL);
  SendMessageW(lbl_sub, WM_SETFONT, (WPARAM)g_font_sub, TRUE);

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
    { JK_SHIFT,    L"SHF",  NULL,   NULL, L"SHIFT (F1)",            8 + 0 * 48, 112, 44, 22 },
    { JK_ALPHA,    L"ALP",  NULL,   NULL, L"ALPHA (F2 / Tab)",      8 + 1 * 48, 112, 44, 22 },
    { JK_HOME,     L"HOME", L"QR",  NULL, L"HOME | SHIFT: QR (F3)", 8 + 2 * 48, 112, 44, 22 },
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
    { JK_SQRT, L"\x221A\x25AA",        L"\x00B3\x221A",    NULL, L"SHIFT: \x00B3\x221A | (r)" },
    { JK_SQR,  L"x\x00B2",             L"x\x00B3",         NULL, L"SHIFT: x\x00B3 | (q)" },
    { JK_POW,  L"x^\x25AA",            L"\x25AA\x221A",    NULL, L"SHIFT: \x25AA\x221A | (^ or p)" },
    { JK_LOG,  L"log",                 L"10^x",            NULL, L"SHIFT: 10^x | (l)" },
    { JK_LN,   L"ln",                  L"e^x",             NULL, L"SHIFT: e^x | (n)" },
    { JK_NEG,  L"(-)",                 L"\x2220",          L"A", L"SHIFT: \x2220 | ALPHA: A | (~ or _)" },
    { JK_DMS,  L"\x00B0\x2032\x2033",  NULL,               L"B", L"ALPHA: B | (d)" },
    { JK_INV,  L"x\x207B\x00B9",       L"x!",              L"C", L"SHIFT: x! | ALPHA: C | (i)" },
    { JK_SIN,  L"sin",                 L"sin\x207B\x00B9", L"D", L"SHIFT: sin\x207B\x00B9 | ALPHA: D | (s)" },
    { JK_COS,  L"cos",                 L"cos\x207B\x00B9", L"E", L"SHIFT: cos\x207B\x00B9 | ALPHA: E | (c)" },
    { JK_TAN,  L"tan",                 L"tan\x207B\x00B9", L"F", L"SHIFT: tan\x207B\x00B9 | ALPHA: F | (t)" },
    { JK_LPAR, L"(",                   L"|\x25AA|",        L"z", L"SHIFT: |\x25AA| | ALPHA: z" },
    { JK_RPAR, L")",                   L",",               L"y", L"SHIFT: , | ALPHA: y" },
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
    { JK_EXP10, L"10^x",       L"\x03C0", NULL, L"\x00D7" L"10^x | SHIFT: \x03C0 | (e)" },
    { JK_ANS,   L"Ans",        L"e",      NULL, L"SHIFT: e | (a)" },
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

    case WM_COMMAND:
      if (HIWORD(wParam) == BN_CLICKED) {
        int id = LOWORD(wParam);
        if (id >= ID_BTN_BASE && id < ID_BTN_BASE + JK_COUNT) {
          trigger_key(id - ID_BTN_BASE);
          SetFocus(hwnd);
          return 0;
        }
      }
      break;

    case WM_KEYDOWN: {
      int k = map_vkey(wParam);
      if (k) {
        trigger_key(k);
        return 0;
      }
      break;
    }

    case WM_CHAR: {
      int k = map_char((wchar_t)wParam);
      if (k) {
        trigger_key(k);
        return 0;
      }
      break;
    }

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

  DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  RECT rc = { 0, 0, WIN_CW, WIN_CH };
  AdjustWindowRectEx(&rc, style, FALSE, 0);

  g_hwnd_main = CreateWindowExW(
    0, L"JellyEmuWindow", L"JellyOS Calculator Emulator",
    style, CW_USEDEFAULT, CW_USEDEFAULT,
    rc.right - rc.left, rc.bottom - rc.top,
    NULL, NULL, hInst, NULL
  );
  if (!g_hwnd_main) return 1;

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
