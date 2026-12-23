/* Persistent memory: Ans, variables, settings, f(x)/g(x), matrix & vector stores. */
#include "core.h"

void mem_reset_vars(void) {
  jv_rat(&M.ans, 0, 1);
  memset(M.var, 0, sizeof M.var); memset(M.varq, 0, sizeof M.varq); memset(M.varex, 0, sizeof M.varex);
  for (int i = 0; i < 9; i++) { M.varq[i] = (jq){ 0, 1 }; M.varex[i] = 1; }
  memset(M.mat, 0, sizeof M.mat); memset(M.matdef, 0, sizeof M.matdef); memset(M.vec, 0, sizeof M.vec); memset(M.vecdef, 0, sizeof M.vecdef);
}
void mem_reset_settings(void) {
  uint8_t contrast = M.st.contrast, aoff = M.st.auto_off;
  memset(&M.st, 0, sizeof M.st);
  M.st.io = IO_MM; M.st.angle = ANG_DEG; M.st.fmt = FMT_NORM; M.st.fmt_n = 1; M.st.qr_ver = 11;
  M.st.contrast = contrast ? contrast : 5; M.st.auto_off = aoff;
  M.fxn = M.gxn = 0;
}
void mem_reset_all(void) {
  memset(&M, 0, sizeof M);
  mem_reset_vars(); M.st.contrast = 5; mem_reset_settings(); M.seed = 2463534242u;
}
/* programs and user molecules are saved after the main image; the apps provide these (weak stubs let the core tests link without them) */
__attribute__((weak)) size_t prog_persist_size(void) { return 0; } __attribute__((weak)) void prog_persist_save(void *b) { (void)b; } __attribute__((weak)) void prog_persist_load(const void *b) { (void)b; }
__attribute__((weak)) size_t prot_persist_size(void) { return 0; } __attribute__((weak)) void prot_persist_save(void *b) { (void)b; } __attribute__((weak)) void prot_persist_load(const void *b) { (void)b; }
__attribute__((weak)) size_t mol_persist_size(void) { return 0; } __attribute__((weak)) void mol_persist_save(void *b) { (void)b; } __attribute__((weak)) void mol_persist_load(const void *b) { (void)b; }
size_t jy_persist_size(void) { return sizeof M + 8 + prog_persist_size() + mol_persist_size() + prot_persist_size(); }
void jy_persist_save(void *buf) { memcpy(buf, "JELY0002", 8); memcpy((char *)buf + 8, &M, sizeof M); prog_persist_save((char *)buf + 8 + sizeof M); mol_persist_save((char *)buf + 8 + sizeof M + prog_persist_size()); prot_persist_save((char *)buf + 8 + sizeof M + prog_persist_size() + mol_persist_size()); }
bool jy_persist_load(const void *buf, size_t n) {
  if (n < jy_persist_size() - prot_persist_size() || memcmp(buf, "JELY0002", 8)) return false;
  memcpy(&M, (const char *)buf + 8, sizeof M); prog_persist_load((const char *)buf + 8 + sizeof M); mol_persist_load((const char *)buf + 8 + sizeof M + prog_persist_size()); if (n >= jy_persist_size()) prot_persist_load((const char *)buf + 8 + sizeof M + prog_persist_size() + mol_persist_size()); return true;
}
