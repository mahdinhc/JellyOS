/* jelly-emu: interactive X11 front-end for JellyOS (mouse + keyboard). Persistent memory in ~/.jellyos.sav */
#include "emu.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/select.h>

static uint32_t img[EMU_W * EMU_H];
static int pressed, press_until_ms, SCALE = 1; static int queue[512], qh, qt;
static long now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000L + t.tv_nsec / 1000000L; }
static void load_state(void) {
  char p[512]; snprintf(p, sizeof p, "%s/.jellyos.sav", getenv("HOME") ? getenv("HOME") : "."); FILE *f = fopen(p, "rb"); if (!f) return;
  size_t n = jy_persist_size(); void *b = malloc(n); if (b && fread(b, 1, n, f) == n) jy_persist_load(b, n); free(b); fclose(f);
}
static int emu_battery(void) { return 78; }
static void save_state(void);
static void save_state(void) {
  char p[512]; snprintf(p, sizeof p, "%s/.jellyos.sav", getenv("HOME") ? getenv("HOME") : "."); FILE *f = fopen(p, "wb"); if (!f) return;
  size_t n = jy_persist_size(); void *b = malloc(n); if (b) { jy_persist_save(b); fwrite(b, 1, n, f); } free(b); fclose(f);
}
static int map_key(KeySym ks, const char *buf, int len) {
  switch (ks) {
    case XK_Return: case XK_KP_Enter: return JK_EXE; case XK_BackSpace: return JK_DEL; case XK_Escape: return JK_AC; case XK_Up: return JK_UP; case XK_Down: return JK_DOWN; case XK_Left: return JK_LEFT; case XK_Right: return JK_RIGHT;
    case XK_F1: return JK_SHIFT; case XK_F2: return JK_ALPHA; case XK_F3: return JK_HOME; case XK_F4: return JK_CATALOG; case XK_F5: return JK_TOOLS; case XK_F6: return JK_SETTINGS; case XK_F7: return JK_BACK; case XK_F8: return JK_ON;
    case XK_space: return JK_OK; case XK_Tab: return JK_ALPHA; case XK_Delete: return JK_AC;
  }
  if (len == 1) switch (buf[0]) {
    case 's': return JK_SIN; case 'c': return JK_COS; case 't': return JK_TAN; case 'r': return JK_SQRT; case 'f': return JK_FRAC; case 'q': return JK_SQR; case '^': case 'p': return JK_POW;
    case 'l': return JK_LOG; case 'n': return JK_LN; case 'v': return JK_STO; case 'e': return JK_EXP10; case 'a': return JK_ANS; case 'i': return JK_INV; case 'g': return JK_ENG; case 'm': return JK_FORMAT;
    case '_': case '~': return JK_NEG; case 'd': return JK_DMS; case 'b': return JK_BACK; case 'h': return JK_HOME; case 'S': return JK_SHIFT; case 'A': return JK_ALPHA; case 'o': return JK_OK; case '\r': return JK_EXE;
    case ',': return JK_SHIFT;
    default: return emu_key_by_char(buf[0]);
  }
  return JK_NONE;
}
int main(int argc, char **argv) {
  for (int i = 1; i < argc; i++) { if (!strcmp(argv[i], "--keys") && i + 1 < argc) { char *c = strdup(argv[++i]), *tk = strtok(c, " "); while (tk && qt < 500) { int k = emu_key_by_name(tk); if (k) queue[qt++] = k; tk = strtok(NULL, " "); } }
    else if (!strcmp(argv[i], "--type") && i + 1 < argc) { for (char *c = argv[++i]; *c && qt < 500; c++) { int k = emu_key_by_char(*c); if (k) queue[qt++] = k; } } }
  Display *d = XOpenDisplay(NULL); if (!d) { fprintf(stderr, "cannot open X display\n"); return 1; }
  int sc = DefaultScreen(d); Window w = XCreateSimpleWindow(d, RootWindow(d, sc), 0, 0, EMU_W, EMU_H, 0, 0, 0);
  XStoreName(d, w, "JellyOS Calculator Emulator"); XSelectInput(d, w, ExposureMask | KeyPressMask | ButtonPressMask | ButtonReleaseMask | StructureNotifyMask);
  XSizeHints *sh = XAllocSizeHints(); sh->flags = PMinSize | PMaxSize; sh->min_width = sh->max_width = EMU_W; sh->min_height = sh->max_height = EMU_H; XSetWMNormalHints(d, w, sh);
  Atom wm = XInternAtom(d, "WM_DELETE_WINDOW", False); XSetWMProtocols(d, w, &wm, 1); XMapWindow(d, w);
  GC gc = XCreateGC(d, w, 0, NULL); XImage *xi = XCreateImage(d, DefaultVisual(d, sc), DefaultDepth(d, sc), ZPixmap, 0, (char *)img, EMU_W, EMU_H, 32, 0);
  jy_host_battery = emu_battery; jy_host_flush = save_state; load_state(); jy_init(); jy_key(JK_NONE); long last = now_ms(); int running = 1; (void)SCALE;
  while (running) {
    while (XPending(d)) {
      XEvent e; XNextEvent(d, &e);
      if (e.type == ClientMessage && (Atom)e.xclient.data.l[0] == wm) running = 0;
      else if (e.type == ButtonPress) { int k = emu_hit(e.xbutton.x, e.xbutton.y); if (k) { pressed = k; press_until_ms = 0; if (k == JK_ON && !jy_powered()) { jy_init(); jy_key(JK_NONE); } else jy_key(k); } }
      else if (e.type == ButtonRelease) pressed = 0;
      else if (e.type == KeyPress) { char buf[8]; KeySym ks; int len = XLookupString(&e.xkey, buf, sizeof buf, &ks, NULL); int k = map_key(ks, buf, len); if (k) { pressed = k; press_until_ms = (int)(now_ms() + 120); if (k == JK_ON && !jy_powered()) { jy_init(); jy_key(JK_NONE); } else jy_key(k); } }
    }
    long t = now_ms(); if (t - last >= 50) { jy_tick((uint32_t)(t - last)); last = t; }
    { static long lastq; if (qh < qt && t - lastq > 160) { lastq = t; int k = queue[qh++]; pressed = k; press_until_ms = (int)(t + 100); jy_key(k); } }
    if (pressed && press_until_ms && t > press_until_ms) { pressed = 0; press_until_ms = 0; }
    emu_draw_body(img, pressed, 0, 0);
    XPutImage(d, w, gc, xi, 0, 0, 0, 0, EMU_W, EMU_H); XFlush(d);
    struct timeval tv = { 0, 30000 }; select(0, NULL, NULL, NULL, &tv);
  }
  save_state(); xi->data = NULL; XDestroyImage(xi); XCloseDisplay(d); return 0;
}
