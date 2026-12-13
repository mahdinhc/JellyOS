/* Micro-benchmarks for the evaluator, formatter and renderer. */
#include "../src/core.h"
#include <stdio.h>
#include <time.h>
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
int main(void) {
  mem_reset_all(); tok in[TK_MAXLEN]; jv v; int ep; const char *ex[] = { "7*8-4*5", "sin(30)*(30+10*3)+sqrt(2)*sqrt(8)", "1/3+1/6+2/7", "(1+sqrt(5))/2*3" };
  for (int k = 0; k < 4; k++) { int n = jy_text_to_toks(ex[k], in, TK_MAXLEN); double t0 = now(); int N = 400000; for (int i = 0; i < N; i++) jy_eval_toks(in, n, &v, &ep, 0); double dt = now() - t0;
    printf("%-42s %7.0f ns/eval  (%.2f M eval/s)\\n", ex[k], dt / N * 1e9, N / dt / 1e6); }
  int n = jy_text_to_toks("int{sin(x)|0|180}", in, TK_MAXLEN); double t0 = now(); for (int i = 0; i < 2000; i++) jy_eval_toks(in, n, &v, &ep, 0); printf("integral sin(x) 0..180 (adaptive G7K15)      %7.1f us/eval\\n", (now() - t0) / 2000 * 1e6);
  n = jy_text_to_toks("sum{x^2|1|1000}", in, TK_MAXLEN); t0 = now(); for (int i = 0; i < 2000; i++) jy_eval_toks(in, n, &v, &ep, 0); printf("sum x^2, x=1..1000                           %7.1f us/eval\\n", (now() - t0) / 2000 * 1e6);
  tok out[160]; jv_real(&v, 3.14159265358979); t0 = now(); for (int i = 0; i < 400000; i++) fmt_value(&v, out, 160, RM_STD); printf("format number (Norm1, 10 digits)             %7.0f ns\\n", (now() - t0) / 400000 * 1e9);
  return 0;
}
