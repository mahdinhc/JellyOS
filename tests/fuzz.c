/* Random key-sequence fuzzer: run under ASan/UBSan to hunt crashes. usage: fuzz [iterations] [seed] [app]
   with an app number (13 Graph, 14 Graph 3D, 18 Logic, 19 Molecules, 23 Program) every home hop re-enters that app. */
#include "../include/jelly.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
  long n = argc > 1 ? atol(argv[1]) : 200000; unsigned seed = argc > 2 ? (unsigned)atoi(argv[2]) : 1; srand(seed);
  int app = argc > 3 ? atoi(argv[3]) : -1; jy_init();
  for (long i = 0; i < n; i++) {
    int k = 1 + rand() % (JK_COUNT - 1);
    if (rand() % 40 == 0) { k = JK_HOME; if (app >= 0) { jy_key(JK_HOME); for (int j = 0; j < 30; j++) jy_key(JK_LEFT); for (int j = 0; j < app; j++) jy_key(JK_RIGHT); jy_key(JK_OK); continue; } }  /* hop between apps often */
    if (rand() % 25 == 0) k = JK_OK;
    if (k == JK_ON) continue;
    jy_key(k); if (rand() % 17 == 0) jy_tick(500);
    if (!jy_powered()) { jy_key(JK_ON); }
  }
  char buf[JY_LCD_W * (JY_LCD_H + 1) + 8]; jy_lcd_ascii(buf, sizeof buf);
  printf("fuzz ok: %ld keys, seed %u\n", n, seed); return 0;
}
