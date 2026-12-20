/* Shared list screen for apps made of categories and items (Astronomy, Patterns). Same look as the OS menus. */
#ifndef BROWSE_H
#define BROWSE_H
#include "core.h"
typedef const char *(*br_name)(int i);
/* Draws rows under the status bar; *top keeps the scroll position. */
void br_draw(br_name name, int n, int sel, int *top);
/* UP/DOWN move; a digit jumps to that row (two digits for rows 10 and up). Returns 1 when an item should be opened. */
int br_key(int key, int n, int *sel);
int br_tick(unsigned ms);   /* 1 when a waiting first digit times out: open the highlighted row */
#endif
