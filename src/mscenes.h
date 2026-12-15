/* Small looping math animations that play beside the calculator face. Each fits any box at least 40x20. */
#ifndef JELLY_MSCENES_H
#define JELLY_MSCENES_H
#include <stdint.h>
enum { MS_NONE,
  MS_PI_ROLL, MS_PI_PIE, MS_PI_DIGITS, MS_PI_PARADE, MS_PI_NEEDLE,
  MS_E_GROW, MS_E_COMPOUND, MS_E_DIGITS,
  MS_PHI_SPIRAL, MS_PHI_SEEDS, MS_PHI_FIB,
  MS_ROOT_DIAG, MS_ROOT_SPROUT, MS_ROOT_DIGITS,
  MS_I_ROTATE, MS_EULER,
  MS_SINE, MS_UNIT_CIRCLE, MS_INTEGRAL, MS_TANGENT, MS_STACK, MS_FACTORIAL, MS_LOG, MS_DICE, MS_SLICES,
  MS_COUNT };
extern const char *const MSCENE_NAME[MS_COUNT];
/* root = the number under the root for the ROOT scenes (2, 3, 5 ...); num/den = the fraction for MS_SLICES */
void mscene_draw(int id, int x, int y, int w, int h, uint32_t ms, int root, int num, int den);
#endif
