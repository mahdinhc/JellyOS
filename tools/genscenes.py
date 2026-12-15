#!/usr/bin/env python3
"""Ports the scene code of the ideas archive (code/05..08) into src/scenes.c: one function per scene + a table.
   usage: genscenes.py <ideas/code dir> > src/scenes.c   (games / chem / bio files are not used)"""
import re, sys, os
src = sys.argv[1]
FILES = [("05_crazy.c", "fractal"), ("06_math_wonders.c", "wonder"), ("07_cosmos.c", "wonder")]
ONLY = {"07_cosmos.c": ("12_tree_3d", "13_flower_3d")}   # the space scenes are drawn by the Astronomy app

def items(text):
    """split a C statement list into top-level items (';' or '}' at depth 0)."""
    out, cur, par, br, i, n = [], "", 0, 0, 0, len(text)
    instr = None
    while i < n:
        ch = text[i]; cur += ch
        if instr:
            if ch == "\\": cur += text[i + 1]; i += 1
            elif ch == instr: instr = None
        elif ch in "\"'": instr = ch
        elif ch == "(": par += 1
        elif ch == ")": par -= 1
        elif ch == "{": br += 1
        elif ch == "}":
            br -= 1
            if br == 0 and par == 0: out.append(cur); cur = ""
        elif ch == ";" and par == 0 and br == 0: out.append(cur); cur = ""
        i += 1
    if cur.strip(): out.append(cur)
    return out

common_done = False; helpers = []; seen = set(); scenes = []; header = ""
for fn, group in FILES:
    t = open(os.path.join(src, fn), encoding="utf-8").read()
    mi = t.index("int main(void)"); pre, body = t[:mi], t[mi:]
    body = body[body.index("{") + 1: body.rindex("return 0;")]
    if not common_done:
        header = pre[: pre.index("static double par(")]   # includes, glyphs, T/S/TR/SR/frame/save/kv/sel/io/brk/mat/bar
        common_done = True
    rest = pre[pre.index("static double par("):] if "static double par(" in pre else ""
    for it in items(rest):
        key = re.sub(r"\s+", " ", it.strip())[:70]
        if key and key not in seen and "static void graph(" not in key: seen.add(key); helpers.append(it)
    sc = ""
    for it in items(body):
        sc += it
        if "save();" in it:
            if fn not in ONLY or any(n in sc for n in ONLY[fn]): scenes.append((sc, group))
            sc = ""

out = [header.replace("#include \"core.h\"", "#include \"core.h\"\n#include \"scenes.h\""), "static void save(void) {}\n"] + helpers
out[0] = out[0].replace("static void save(void){char p[99];sprintf(p,\"out/%s.pgm\",cur);FILE*f=fopen(p,\"wb\");fprintf(f,\"P5 192 64 255\\n\");fwrite(FB,1,sizeof FB,f);fclose(f);}", "")
tab = []; k = 0
for text, group in scenes:
    names = re.findall(r'"(\d\d_[a-z_0-9]+)"', text)
    loop = re.search(r"for\(int (\w)=0;\1<2;\1\+\+\)\{", text) and "?" in text
    variants = []
    if loop:
        v = re.search(r"for\(int (\w)=0;\1<2;\1\+\+\)\{", text).group(1)
        t2 = text.replace(f"for(int {v}=0;{v}<2;{v}++){{", f"for(int {v}=var;{v}<var+1;{v}++){{")
        variants = [(names[1], t2, 0), (names[0], t2, 1)] if len(names) >= 2 else [(names[0], t2, 0)]
    else:
        variants = [(names[0] if names else "scene_%d" % k, text, 0)]
    for name, body, var in variants:
        body = body.replace("save();", "").replace("char t[24];", "")
        out.append("static void SC_%d(int var) { char t[40]; (void)t; (void)var; %s }" % (k, body))
        tab.append((name, group, k, var)); k += 1
out.append("const scene_t SCENES[] = {")
for name, group, k, var in tab: out.append('  { "%s", "%s", SC_%d, %d },' % (name, group, k, var))
out.append("};\nconst int NSCENES = %d;" % len(tab))
print("\n".join(out))
