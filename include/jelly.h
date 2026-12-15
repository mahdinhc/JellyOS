/*
 * JellyOS - an open-source, small, fast scientific calculator operating system.
 * Public HAL interface. A host (real LCD/keypad firmware, or the emulator in emu/)
 * only needs these calls. The OS core is plain C11, no heap, libm only.
 *
 * License: MIT
 */
#ifndef JELLY_H
#define JELLY_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define JY_VERSION "1.0"
#define JY_LCD_W 192
#define JY_LCD_H 64

/* Pixel levels in the framebuffer. */
enum { JY_PX_OFF = 0, JY_PX_DIM = 1, JY_PX_ON = 2 };

/* Physical keys (what the keypad scanner reports). */
enum jy_key {
  JK_NONE = 0,
  JK_0, JK_1, JK_2, JK_3, JK_4, JK_5, JK_6, JK_7, JK_8, JK_9,
  JK_DOT, JK_EXP10, JK_ANS, JK_EXE,
  JK_ADD, JK_SUB, JK_MUL, JK_DIV, JK_DEL, JK_AC,
  JK_SHIFT, JK_ALPHA, JK_HOME, JK_CATALOG, JK_TOOLS, JK_SETTINGS, JK_BACK, JK_OK,
  JK_UP, JK_DOWN, JK_LEFT, JK_RIGHT, JK_ON,
  JK_FRAC, JK_SQRT, JK_SQR, JK_POW, JK_LOG, JK_LN, JK_NEG, JK_DMS, JK_INV,
  JK_SIN, JK_COS, JK_TAN, JK_STO, JK_FORMAT, JK_LPAR, JK_RPAR, JK_ENG, JK_VARX,
  JK_COUNT
};

void           jy_init(void);                 /* power-on reset (keeps persistent memory) */
void           jy_key(int key);               /* feed one complete key press            */
void           jy_tick(uint32_t ms);          /* advance time: cursor blink, auto-off   */
const uint8_t *jy_framebuffer(void);          /* JY_LCD_W*JY_LCD_H bytes, row major     */
bool           jy_powered(void);              /* false while the calculator is "off"    */
bool           jy_take_dirty(void);
int            jy_contrast(void);             /* 1 (light) .. 9 (dark) */           /* true if the LCD changed since last call*/

/* Persistent memory (Ans, variables, settings, f(x)/g(x), matrices ...). */
/* optional host callbacks used by the System app (all may stay NULL) */
extern int  (*jy_host_battery)(void);          /* charge in percent, -1 if unknown */
extern void (*jy_host_flush)(void);            /* write persistent memory to flash now */
extern int  (*jy_host_usb)(int op);            /* 0 back up, 1 restore, 2 numpad mode; returns 0 on success */
extern void (*jy_host_backlight)(int percent);
size_t         jy_persist_size(void);
void           jy_persist_save(void *buf);
bool           jy_persist_load(const void *buf, size_t n);

/* Debug helper used by tests: dump LCD as text (width*height chars). */
void           jy_lcd_ascii(char *out, size_t cap);

typedef struct { uint16_t n; const uint16_t *cp; const uint16_t *rows; uint8_t w, h, base; } jy_font;
extern const jy_font jy_fontL, jy_fontM, jy_fontS;

#endif
