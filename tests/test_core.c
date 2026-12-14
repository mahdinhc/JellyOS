/* Console tests for the evaluator + formatter (no UI). */
#include "../src/core.h"
#include <stdio.h>
static void toks_to_text(const tok *t, int n, char *o) {
  for (int i = 0; i < n; i++) {
    tok c = t[i];
    if (c < 128) *o++ = (char)c;
    else switch (c) {
      case TK_SUB: *o++ = '-'; break; case TK_ADD: *o++ = '+'; break; case TK_MUL: *o++ = '*'; break;
      case TK_PI: *o++ = 'p'; *o++ = 'i'; break; case TK_FRAC: *o++ = '['; break; case TK_MIXED: *o++ = '['; *o++ = '['; break;
      case TK_SLOT: *o++ = '|'; break; case TK_CLOSE: *o++ = ']'; break; case TK_SQRTO: *o++ = 'V'; *o++ = '['; break;
      case TK_POWO: *o++ = '^'; *o++ = '['; break; case TK_LFRAC: *o++ = '_'; break; case TK_I: *o++ = 'i'; break;
      case TK_ANGLE: *o++ = '<'; break; case TK_DMSD: *o++ = 'd'; break; case TK_DMSM: *o++ = 'm'; break; case TK_DMSS: *o++ = 's'; break;
      case TK_LPAR: *o++ = '('; break; case TK_RPAR: *o++ = ')'; break;
      default: if (c >= TK_ENG0 && c < TK_ENG0 + 11) { *o++ = "munpfkMGTPE"[c - TK_ENG0]; } else *o++ = '?';
    }
  }
  *o = 0;
}
static int fails = 0, total = 0;
static void T(const char *expr, const char *want) {
  tok in[TK_MAXLEN], out[160]; char buf[256]; jv v; int ep;
  int n = jy_text_to_toks(expr, in, TK_MAXLEN);
  int e = jy_eval_toks(in, n, &v, &ep, 0);
  if (e) snprintf(buf, sizeof buf, "%s", jy_err_name[e]);
  else { int k = fmt_value(&v, out, 160, RM_STD); toks_to_text(out, k, buf); }
  total++;
  if (strcmp(buf, want)) { fails++; printf("FAIL  %-28s got %-22s want %s\n", expr, buf, want); }
}
int main(void) {
  mem_reset_all();
  T("7*8-4*5", "36"); T("4*sin(30)*(30+10*3)", "120"); T("1/3+1/6", "[1|2]"); T("3/2", "[3|2]");
  T("sqrt(2)*3", "3V[2]"); T("pi/6", "[pi|6]"); T("sin(45)", "[V[2]|2]"); T("cos(60)", "[1|2]"); T("tan(45)", "1");
  T("2^10", "1024"); T("(5^2)^3", "15625"); T("10-1", "9"); T("1.23*10^3", "1230"); T("6/2(1+2)", "1");
  T("~2^2", "-4"); T("(~2)^2", "4"); T("5!", "120"); T("10 ncr 4", "210"); T("10 npr 4", "5040"); T("sqrt(-4)", "Math ERROR");
  T("1/0", "Math ERROR"); T("0.25+0.5", "[3|4]"); T("sqrt(8)", "2V[2]"); T("sqrt(2)+sqrt(2)", "2V[2]"); T("1/sqrt(2)", "[V[2]|2]");
  T("(1+sqrt(5))/2", "[1+V[5]|2]"); T("log(1000)", "3"); T("ln(1)", "1"[0]=='1'?"0":"0"); T("abs(2-7)", "5"); T("1+", "Syntax ERROR");
  T("sin(30", "[1|2]"); T("100000*100000", "1*10^[10]"); T("123456789*1000", "1.23456789*10^[11]"); T("1/7", "[1|7]");
  T("2.5*2", "5"); T("1000000*10000000", "1*10^[13]"); T("0.001", "[1|1000]"); T("(1+2", "3"); T("sqrt(2)^2", "2");
  T("2sqrt(3)*3sqrt(3)", "18"); T("15%", "[3|20]"); 
  T("sum{x+1|1|5}", "20"); T("ddx{x^2|3}", "6");
  T("A+1", "1"); T("x^2", "0"); T("3ENGk", "3000");
  /* --- extended suite --- */
  T("cos(90)", "0"); T("tan(60)", "V[3]"); T("sin(135)", "[V[2]|2]"); T("sin(210)", "-[1|2]"); T("asin(0.5)", "30"); T("atan(1)", "45"); T("acos(0)", "90");
  T("2^0.5", "V[2]"); T("10/4", "[5|2]"); T("0.1+0.2", "[3|10]"); T("3!+4!", "30"); T("pi*2", "2pi"); T("sqrt(12)", "2V[3]"); T("sqrt(1/4)", "[1|2]");
  T("1+2*3^2", "19"); T("(1+2)*3^2", "27"); T("2^3^2", "512"); T("100/3", "[100|3]"); T("0.3*3", "[9|10]"); T("1/3*3", "1"); T("sqrt(3)*sqrt(3)", "3");
  T("ln(e)", "1"); T("log(0)", "Math ERROR"); T("0^0", "Math ERROR"); T("70!", "Math ERROR"); T("abs(~5)", "5"); T("rnd(1/3)", "0.3333333333");
  T("sqrt(2)+1", "1+V[2]"); T("(1+sqrt(2))*(1-sqrt(2))", "-1"); T("1/(1+sqrt(2))", "-1+V[2]"); T("3+", "Syntax ERROR"); T("2)", "Syntax ERROR");
  T("sum{x^2|1|10}", "385"); T("int{x^2|0|3}", "9"); T("int{sin(x)|0|180}", "114.591559");  T("ddx{x^3|2}", "12"); T("5ncr2", "10");
  T("intl(x^2,0,3)", "9"); T("intl(sin(x),0,180,0.00001)", "114.591559"); T("ddxl(x^3,2)", "12"); T("ddxl(x^3,2,0.001)", "12"); T("suml(x^2,1,10)", "385"); T("nrt(3,27)", "3"); T("intl(x,0)", "Argument ERROR");
  T("MatA+1", "Not Defined"); T("intl(1/x,0,1)", "Time Out"); T("intl(x^2,0,3)", "9"); T("intl(sin(x),0,180)", "114.591559");
  T("sin(90)", "1"); T("cos(0)", "1"); T("asin(1)", "90"); T("log(100)", "2"); T("2^~1", "[1|2]"); T("8^(1/3)", "2"); T("nrt(3,27)", "3");
  T("100/3", "[100|3]"); T("0.5+0.25", "[3|4]"); T("5 npr 2", "20"); T("6 ncr 3", "20"); T("abs(~3)", "3"); T("3!", "6"); T("sqrt(9)", "3");
  T("(1+i)(1-i)", "2"); T("i^2", "-1"); T("sqrt(~1)", "Math ERROR"); T("1/0", "Math ERROR"); T("70!", "Math ERROR"); T("log(0)", "Math ERROR");
  printf("%d/%d passed\n", total - fails, total);
  return fails != 0;
}
