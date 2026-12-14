"""List functions whose declaration in a game's headers differs from their definition in its .cpp files (a C++
overload, not an error, so the build does not catch it: the callers then bind to a function nobody defines).
Compares parameter types only (names ignored) and the return type.
  py tools/decomp/decl_check.py games/wm2000/src"""
import glob
import re
import sys

d = sys.argv[1].rstrip("/\\")
PROTO = re.compile(r"^(?:static\s+|inline\s+|extern\s+)*([\w\s\*:<>,]+?)\b(\w+)\s*\(([^;{)]*)\)\s*(;|\{)", re.M)


def norm_params(p):
    p = re.sub(r"//.*", "", p).strip()
    if p in ("", "void"):
        return ()
    out = []
    for a in p.split(","):
        a = re.sub(r"\s*=.*$", "", a.strip())
        a = re.sub(r"\b\w+\s*(\[[^\]]*\])?$", lambda m: ("*" if m.group(1) else ""), a) if re.search(r"[\w\]]\s*$", a) and len(a.split()) > 1 or "*" in a and re.search(r"\w$", a) else a
        out.append(re.sub(r"\s+", " ", a.replace(" *", "*").strip()))
    return tuple(out)


decls, defs = {}, {}
for p in glob.glob(d + "/*.h"):
    for ret, name, params, end in PROTO.findall(open(p, encoding="utf-8").read()):
        if end == ";" and name not in ("if", "while", "for", "switch", "return", "sizeof"):
            decls.setdefault(name, set()).add((re.sub(r"\s+", " ", ret.strip()), norm_params(params), p.split("/")[-1].split("\\")[-1]))
for p in glob.glob(d + "/*.cpp"):
    for ret, name, params, end in PROTO.findall(open(p, encoding="utf-8").read()):
        if end == "{" and "static" not in ret and name not in ("if", "while", "for", "switch"):
            defs.setdefault(name, set()).add((re.sub(r"\s+", " ", ret.strip()), norm_params(params), p.split("/")[-1].split("\\")[-1]))
n = 0
for name, ds in sorted(decls.items()):
    if name not in defs:
        continue
    dset = {(r, a) for r, a, _ in defs[name]}
    for r, a, f in ds:
        if (r, a) not in dset:
            n += 1
            print("%s: declared %s %s(%s) in %s; defined as %s" % (name, r, name, ", ".join(a), f,
                  "; ".join("%s(%s)" % (r2, ", ".join(a2)) for r2, a2 in dset)))
print(n, "mismatches")
