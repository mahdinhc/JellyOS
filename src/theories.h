/* Theories: string theory, time, time travel, Einstein, Euclid, dimensions, quantum, cosmology, physics laws, life and earth, chaos and chance as 192x64 pictures.
   Pictures are drawn on demand by th_art_*() (th_*.c); the lists and facts are in app_theories.c. */
#ifndef THEORIES_H
#define THEORIES_H
#include "core.h"
#define TH_SETS 11
typedef struct { const char *name, *l1, *l2, *l3; } theory;          /* name and three fact lines */
int th_sets(void);                                                   /* number of sets */
const char *th_set_name(int s);
int th_count(int s);                                                 /* theories in set s */
const theory *th_get(int s, int i);
void th_art(int s, int i);                                           /* draws picture i of set s on the screen */
void th_text(int x, int y, const char *s);                           /* fact line: medium font, small if too wide; draws Greek and arrows the font lacks */
int  th_text_fits(const char *s);                                    /* 1 when s fits the screen width in the small font */
extern int th_overflow;                                              /* text that ran off the screen while drawing (tests read this) */
void th_art_string(int i), th_art_time(int i), th_art_travel(int i), th_art_einstein(int i), th_art_euclid(int i), th_art_dims(int i);
void th_art_quantum(int i), th_art_cosmo(int i), th_art_physics(int i), th_art_life(int i), th_art_chaos(int i);
#endif
