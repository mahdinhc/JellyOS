/* The calculator's face in the Calculate app. It reacts to what you do and never covers text. */
#ifndef JELLY_AVATAR_H
#define JELLY_AVATAR_H
/* include "core.h" first */
void avatar_hide(int error);                     /* call before redrawing a screen */
void avatar_calc(const calcscr *c);              /* call after the Calculate screen is drawn */
void avatar_error(int err);                      /* call after the error screen is drawn */
int  avatar_tick(uint32_t ms);                   /* 1 when a new frame is due */
void avatar_toggle(void);                        /* TOOLS > Avatar on/off */
#endif
