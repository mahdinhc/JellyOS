#ifndef EMU_H
#define EMU_H
#include <stdint.h>
#include "../include/jelly.h"
#define EMU_W 440
#define EMU_H 706
void emu_draw_body(uint32_t *img, int pressed_key, int shift, int alpha);      /* full calculator picture EMU_W x EMU_H */
void emu_draw_lcd_only(uint32_t *img, int scale);                             /* just the LCD, 192*scale x 64*scale */
int  emu_hit(int x, int y);
int  emu_key_by_name(const char *name);
int  emu_key_by_char(int c);
int  emu_png_write(const char *path, const uint32_t *img, int w, int h);
#endif
