/* Live animated anime expressions for the 192x64 LCD. 24 moods, smooth morphing between any two,
 * blinking, gaze, talking and per-mood idle motion. No heap; needs only gfx_px() and libm. */
#ifndef JELLY_FACE_H
#define JELLY_FACE_H
#include <stdint.h>

enum { FM_HAPPY, FM_JOY, FM_WINK, FM_SMUG, FM_LOVE, FM_STARRY, FM_SHY, FM_CAT, FM_SAD, FM_CRYING, FM_ANGRY, FM_FURIOUS,
       FM_SHOCK, FM_DIZZY, FM_KO, FM_SLEEPY, FM_POUT, FM_PANIC, FM_TEASING, FM_NERVOUS, FM_DEADPAN, FM_FANG, FM_GLOOM, FM_DROOL,
       FM_PIEYES, FM_EEYES, FM_PHIEYES, FM_INTEGRAL, FM_NERD, FM_COOL, FM_THINK, FM_AHA, FM_MINDBLOWN, FM_CONFUSED, FM_PROUD, FM_WHISTLE,
       FM_YAWN, FM_NOM, FM_LOL, FM_DETERMINED, FM_RELIEVED, FM_SURPRISED, FM_FOCUS, FM_HYPNO, FM_ROBOT, FM_MISCHIEF, FM_DREAMY, FM_SPEECHLESS, FM_COUNT };
extern const char *const FACE_NAME[FM_COUNT];

#define FACE_N 32                                  /* points per outline */
#define FACE_EXTRAS 16
typedef struct { float p[FACE_N][2]; uint8_t col; } floop;
typedef struct {
  floop eye[2][4], brow[2], mouth[4];
  float blush, hatch, extra[FACE_EXTRAS], canblink;
} fpose;

typedef struct {
  int mood;
  uint32_t t;                  /* ms since start */
  uint32_t tr, dur;            /* transition progress and length */
  uint32_t next_blink, blink_t, next_gaze, rng;
  float gx, gy, tgx, tgy;      /* gaze now / target */
  int talking, hold_gaze;
  fpose from, now;
} face;

void face_init(face *f, int mood, uint32_t seed);
void face_set(face *f, int mood);                  /* morph to another mood */
void face_look(face *f, float x, float y);         /* -1..1; hold the gaze there */
void face_look_free(face *f);                      /* eyes wander again */
void face_talk(face *f, int on);
void face_tick(face *f, uint32_t ms);
/* (cx,cy) = point between the eyes; scale = pixels per face unit (0.8 corner avatar, 2 full screen) */
void face_draw(const face *f, float cx, float cy, float scale);
#endif
