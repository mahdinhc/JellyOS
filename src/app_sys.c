/* System app: Stopwatch, Battery, Power, Save, USB, Exam mode, Memory. */
#include "core.h"
#include <stdio.h>
#include <string.h>
enum { Y_MENU, Y_SW, Y_BATT, Y_POWER, Y_SAVE, Y_USB, Y_MEM, Y_CREDITS };
enum { YI_SW = 0x5f000, YI_BATT, YI_POWER, YI_SAVE, YI_USB, YI_EXAM, YI_MEM, YI_USB0, YI_USB1, YI_USB2, YI_EXITPICK, YI_CREDITS };
static int ys, sw_run, nlap, psel, save_ms, usb_msg; static uint32_t sw_ms; static uint32_t laps[6]; static int sleep_min = 10, backlight = 60; static const char *usb_txt = "";
static menuitem YM[9], UM[3];
static void y_open(void) { YM[0] = (menuitem){ "Stopwatch", YI_SW, 0, 0 }; YM[1] = (menuitem){ "Battery", YI_BATT, 0, 0 }; YM[2] = (menuitem){ "Power", YI_POWER, 0, 0 }; YM[3] = (menuitem){ "Save", YI_SAVE, 0, 0 };
  YM[4] = (menuitem){ "USB", YI_USB, 0, 0 }; YM[5] = (menuitem){ g_exam ? "Exam Mode: On" : "Exam Mode: Off", YI_EXAM, 0, 0 }; YM[6] = (menuitem){ "Memory", YI_MEM, 0, 0 }; YM[7] = (menuitem){ "Credits", YI_CREDITS, 0, 0 }; ui_menu_open("System", YM, 8, 0); }
static void tick(uint32_t ms) { if (ys == Y_SW && sw_run) sw_ms += ms; if (ys == Y_SAVE && save_ms < 1500) { save_ms += (int)ms; if (save_ms >= 1500 && jy_host_flush) jy_host_flush(); } }
static void y_enter(void) { g_xtick = tick; if (ys == Y_MENU) y_open(); }
static void code_cb(const tok *t, int n) { jv v; if (ui_pick_value(t, n, &v) || v.t != V_REAL || v.x != 1234) { ui_error(E_ARG, 0); return; } g_exam = 0; ui_message("Exam mode", "Off"); }
static int y_menu(int id) {
  switch (id) {
    case YI_SW: ys = Y_SW; ui_menu_close(); return 1; case YI_BATT: ys = Y_BATT; ui_menu_close(); return 1; case YI_POWER: ys = Y_POWER; psel = 0; ui_menu_close(); return 1;
    case YI_CREDITS: ys = Y_CREDITS; ui_menu_close(); return 1; case YI_SAVE: ys = Y_SAVE; save_ms = 0; ui_menu_close(); return 1; case YI_MEM: ys = Y_MEM; ui_menu_close(); return 1;
    case YI_USB: ys = Y_USB; usb_msg = 0; ui_menu_close(); UM[0] = (menuitem){ "Back up data", YI_USB0, 0, 0 }; UM[1] = (menuitem){ "Restore data", YI_USB1, 0, 0 }; UM[2] = (menuitem){ "Numpad mode", YI_USB2, 0, 0 }; ui_menu_open("USB", UM, 3, 0); return 1;
    case YI_USB0: case YI_USB1: case YI_USB2: { int op = id - YI_USB0; ui_menu_close(); usb_msg = 1; usb_txt = !jy_host_usb ? "USB not connected" : jy_host_usb(op) == 0 ? (op == 0 ? "Backup sent" : op == 1 ? "Data restored" : "Numpad mode on") : "USB error"; return 1; }
    case YI_EXAM: ui_menu_close(); if (!g_exam) { g_exam = 1; ui_message("Exam mode", "On. Apps locked"); } else ui_input("Code to unlock", NULL, 0, code_cb, 0); return 1;
  }
  return 0;
}
static void y_key(int k) {
  switch (ys) {
    case Y_MENU: if (k == JK_OK || k == JK_EXE) y_open(); break;
    case Y_SW: if (k == JK_EXE) sw_run = !sw_run; else if (k == JK_DEL && sw_run && nlap < 6) laps[nlap++] = sw_ms; else if (k == JK_AC && !sw_run) { sw_ms = 0; nlap = 0; } else if (k == JK_BACK) { ys = Y_MENU; y_open(); } break;
    case Y_POWER: if (k == JK_UP || k == JK_DOWN) psel ^= 1;
      else if (k == JK_LEFT || k == JK_RIGHT) { int d = k == JK_RIGHT ? 1 : -1; if (psel == 0) { static const int O[] = { 1, 5, 10, 30, 60 }; int i = 0; for (int j = 0; j < 5; j++) if (O[j] == sleep_min) i = j; i = (i + d + 5) % 5; sleep_min = O[i]; M.st.auto_off = sleep_min >= 60; }
        else { backlight += 10 * d; if (backlight < 0) backlight = 0; if (backlight > 100) backlight = 100; if (jy_host_backlight) jy_host_backlight(backlight); } }
      else if (k == JK_BACK || k == JK_AC) { ys = Y_MENU; y_open(); } break;
    default: if (k == JK_BACK || k == JK_AC || k == JK_OK || k == JK_EXE) { ys = Y_MENU; y_open(); } break;
  }
}
static void fmt_t(uint32_t ms, char *b, int cap) { snprintf(b, cap, "%02u:%02u.%02u", (unsigned)(ms / 60000), (unsigned)(ms / 1000 % 60), (unsigned)(ms / 10 % 100)); }
static void y_draw(void) {
  char b[48]; g_xtitle = "System";
  switch (ys) {
    case Y_SW: fmt_t(sw_ms, b, sizeof b); gfx_text(&jy_fontL, 60, 10, b, 2); gfx_text(&jy_fontS, 4, 28, sw_run ? "EXE:Stop  DEL:Lap" : "EXE:Start  AC:Reset", 2);
      for (int i = 0; i < nlap && i < 3; i++) { int j = nlap - 1 - i; snprintf(b, sizeof b, "Lap %d", j + 1); gfx_text(&jy_fontM, 4, 38 + i * 9, b, 2); fmt_t(laps[j] - (j ? laps[j - 1] : 0), b, sizeof b); gfx_text_r(&jy_fontM, 186, 38 + i * 9, b, 2); } break;
    case Y_BATT: { int p = jy_host_battery ? jy_host_battery() : -1; if (p < 0) { gfx_text(&jy_fontL, 4, 22, "Battery: unknown", 2); break; } snprintf(b, sizeof b, "Charge  %d%%", p); gfx_text(&jy_fontL, 4, 12, b, 2);
      gfx_rect(4, 32, 160, 12, 2); gfx_fill(6, 34, 156 * p / 100, 8, 2); gfx_fill(164, 35, 4, 6, 2); snprintf(b, sizeof b, "About %.1f h left", p * 0.115); gfx_text(&jy_fontM, 4, 50, b, 2); break; }
    case Y_POWER: snprintf(b, sizeof b, "%d min", sleep_min); gfx_text(&jy_fontL, 3, 10, "Auto sleep", 2); gfx_text_r(&jy_fontL, 184, 10, b, 2); snprintf(b, sizeof b, "%d%%", backlight); gfx_text(&jy_fontL, 3, 24, "Backlight", 2); gfx_text_r(&jy_fontL, 184, 24, b, 2);
      gfx_invert(0, 9 + psel * 14, 188, 14); gfx_text(&jy_fontS, 4, 50, "left/right: change", 2); break;
    case Y_SAVE: gfx_text(&jy_fontL, 4, 12, save_ms >= 1500 ? "Saved" : "Saving...", 2); gfx_rect(4, 34, 180, 10, 2); gfx_fill(6, 36, (save_ms > 1500 ? 1500 : save_ms) * 176 / 1500, 6, 2); break;
    case Y_USB: gfx_text(&jy_fontL, 4, 12, "USB", 2); gfx_text(&jy_fontM, 4, 30, usb_msg ? usb_txt : "choose an action", 2); gfx_text(&jy_fontS, 4, 52, jy_host_usb ? "host linked" : "no host linked", 2); break;
    case Y_CREDITS: gfx_text(&jy_fontL, 4, 10, "JellyOS", 2); gfx_text(&jy_fontM, 4, 28, "An LCD calculator OS", 2); gfx_text(&jy_fontM, 4, 40, "Not affiliated with any maker", 2); gfx_text(&jy_fontS, 4, 55, "AC: back", 2); break;
    case Y_MEM: snprintf(b, sizeof b, "Saved data  %u bytes", (unsigned)jy_persist_size()); gfx_text(&jy_fontM, 4, 12, b, 2); snprintf(b, sizeof b, "Variables    %d slots", 9); gfx_text(&jy_fontM, 4, 26, b, 2);
      snprintf(b, sizeof b, "Exam mode    %s", g_exam ? "on" : "off"); gfx_text(&jy_fontM, 4, 40, b, 2); break;
  }
}
static void y_tools(void) { y_open(); }
const appvt app_sys = { y_enter, y_key, y_draw, y_menu, y_tools, NULL };
