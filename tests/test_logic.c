/* Checks for the Molecules and Logic apps (they are included directly so their internals can be tested). */
#include "../src/app_logic.c"
static int fails, total;
static void C(int ok, const char *what, int a) { total++; if (!ok) { fails++; printf("FAIL  %s (%d)\n", what, a); } }
int main(void) {
  /* logic */
  C(truth("A&B", 2) == 0x8, "A&B table", 0); C(truth("A|B", 2) == 0xE, "A|B table", 0); C(truth("A^B", 2) == 0x6, "A^B table", 0);
  C(truth("!A", 1) == 0x1, "!A table", 0); C(truth("A'", 1) == 0x1, "A' table", 0); C(truth("(A+B)*C", 3) == truth("A&C|B&C", 3), "distribution", 0);
  C(truth("A&", 1) == -1, "syntax error detected", 0); C(truth("E", 1) == -1, "unknown variable rejected", 0);
  char s[100]; sop_string(truth("A&B | A&!B", 2), 2, s, sizeof s); C(!strcmp(s, "A"), "A&B|A&!B simplifies to A", 0);
  sop_string(truth("A&B | !A&C | B&C", 3), 3, s, sizeof s); C(strlen(s) == 8, "consensus term dropped", 0);
  for (int n = 1; n <= 4; n++) for (int t = 0; t < 400; t++) { int all = (int)((1u << (1 << n)) - 1), f = (t * 40503 + n * 977) & all; minimise(f, n);
    int cov = 0; for (int i = 0; i < nsop; i++) cov |= cover(sop[i][0], sop[i][1]); if (f != 0 && f != all) C(cov == f, "SOP covers exactly the function", f);
    minimise(~f & all, n); int cv2 = 0; for (int i = 0; i < nsop; i++) cv2 |= cover(sop[i][0], sop[i][1]); if (f != 0 && f != all) C(cv2 == (~f & all), "complement cover exact", f); }
  printf("%d/%d Logic tests passed\n", total - fails, total); return fails != 0;
}
