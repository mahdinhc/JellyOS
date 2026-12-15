/* jelly-shot: scripted headless runner. Reads commands from a script file (or stdin) and writes PNG screenshots.
 *   key <name> ...      press named keys        type <chars>   press digit/operator keys, '=' is EXE
 *   shot <file> [full|lcd|big]                  ascii          dump LCD as text
 *   tick <ms>           advance time            reset          clear persistent memory
 */
#include "emu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t body[EMU_W * EMU_H]; static uint32_t big[192 * 6 * 64 * 6];
static void press(int k) { if (k) jy_key(k); }
static int hb(void) { return 78; }
int main(int argc, char **argv) {
  FILE *in = argc > 1 ? fopen(argv[1], "r") : stdin; if (!in) { perror("script"); return 1; }
  jy_host_battery = hb; jy_init(); jy_key(JK_NONE);
  char line[1024];
  while (fgets(line, sizeof line, in)) {
    char *p = line; while (*p == ' ') p++; size_t L = strlen(p); while (L && (p[L - 1] == '\n' || p[L - 1] == '\r')) p[--L] = 0;
    if (!*p || *p == '#') continue;
    char *cmd = strtok(p, " "); if (!cmd) continue;
    if (!strcmp(cmd, "key")) { char *a; while ((a = strtok(NULL, " "))) { int k = emu_key_by_name(a); if (!k) fprintf(stderr, "unknown key %s\n", a); press(k); } }
    else if (!strcmp(cmd, "type")) { char *s = strtok(NULL, ""); if (s) for (; *s; s++) if (*s != ' ') press(emu_key_by_char(*s)); }
    else if (!strcmp(cmd, "tick")) { char *a = strtok(NULL, " "); jy_tick(a ? atoi(a) : 500); }
    else if (!strcmp(cmd, "reset")) { /* power-cycle with initialize-all through menus is covered by tests; this is a hard reset */ extern void mem_reset_all(void); mem_reset_all(); jy_init(); jy_key(JK_NONE); }
    else if (!strcmp(cmd, "ascii")) { static char buf[200 * 70]; jy_lcd_ascii(buf, sizeof buf); fputs(buf, stdout); }
    else if (!strcmp(cmd, "shot")) {
      char *f = strtok(NULL, " "), *m = strtok(NULL, " "); if (!f) continue;
      if (m && !strcmp(m, "full")) { emu_draw_body(body, 0, 0, 0); emu_png_write(f, body, EMU_W, EMU_H); }
      else { emu_draw_lcd_only(big, 6); emu_png_write(f, big, 192 * 6, 64 * 6); }
    }
  }
  return 0;
}
