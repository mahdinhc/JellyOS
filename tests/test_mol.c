/* Checks for the Molecules and Logic apps (they are included directly so their internals can be tested). */
#include "../src/app_mol.c"
static int fails, total;
static void C(int ok, const char *what, int a) { total++; if (!ok) { fails++; printf("FAIL  %s (%d)\n", what, a); } }
int main(void) {
  /* molecules */
  int which = -1, bad = mol_library_check(&which); C(bad == 0, "every library molecule parses", which);
  C(parse("C(C") == 1 && parse("C1CC") == 1 && parse("Xx") == 1 && parse("") == 1, "bad SMILES rejected", 0);
  parse("CC(=O)Oc1ccccc1C(=O)O"); double m; const char *f = formula(&m); C(!strcmp(f, "C9H8O4") && fabs(m - 180.157) < 0.05, "aspirin formula and mass", 0);
  parse("O"); f = formula(&m); C(!strcmp(f, "H2O") && fabs(m - 18.015) < 0.01, "water", 0);
  parse("c1ccccc1"); layout(); double e = 0; for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) if (B[i][j]) e = fmax(e, fabs(dist3(i, j) - blen(i, j)));
  C(e < 0.15, "benzene bond lengths close to target", (int)(e * 100));
  parse("FS(F)(F)(F)(F)F"); C(na == 7, "SF6 atoms", na);
  printf("%d/%d Molecules tests passed\n", total - fails, total); return fails != 0;
}
