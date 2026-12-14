#!/usr/bin/env python3
"""Prove a renaming pass changed nothing: compile every .cpp of two copies of a source folder with the
native build's flags (without -g) and compare each object's disassembly.

    py tools/decomp/codegen_diff.py OLD_DIR NEW_DIR OUT_DIR [--names MAP.json [--mask-rip]] [--only nm_x.cpp] [--full]

Copy the folder (games/nomercy/src) before the pass; afterwards run this on the copy and the folder. A name that
stands for the number it replaced compiles to the same code, so any file listed as DIFF has a changed value
(or a different expression type: check each hunk; a ?: of two enum values can reorder registers). Used for
the globals / enums / flag-bits passes (2026-12-09), where it caught one wrong rename.
"""
import concurrent.futures as cf
import os
import re
import subprocess
import sys

OLD, NEW, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
# --names MAP.json ({"old": "new"}): a function-renaming pass; the old tree's symbols are renamed before comparing.
NAMES = {}
if "--names" in sys.argv:
    import json
    NAMES = json.load(open(sys.argv[sys.argv.index("--names") + 1], encoding="utf-8"))
# --mask-rip: ignore RIP-relative displacements (only for a function-renaming pass whose names appear in strings).
MASK_RIP = "--mask-rip" in sys.argv
NAME_RE = re.compile(r"\b(%s)\b" % "|".join(map(re.escape, sorted(NAMES, key=len, reverse=True)))) if NAMES else None
FLAGS = "-O2 -DNDEBUG -std=c++17 -ffp-contract=off -fno-fast-math -w -msse2 -mfpmath=sse -fno-exceptions -fno-rtti".split()
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "sym"))
from games import GAMES  # noqa: E402
LOOSE = tuple(g["prefix"] for g in GAMES.values() if g.get("strict_aliasing") is False)
if any(f.startswith(LOOSE) for f in os.listdir(NEW)):
    FLAGS.append("-fno-strict-aliasing")  # as CMakeLists builds vpw2_decomp / revenge_decomp (tools/sym/games.py)
os.makedirs(OUT, exist_ok=True)


def dis(tree, f, tag):
    obj = os.path.join(OUT, "%s_%s.o" % (tag, f[:-4]))
    r = subprocess.run(["g++", *FLAGS, "-I", tree, "-c", os.path.join(tree, f), "-o", obj], capture_output=True, text=True)
    if r.returncode:
        return None, r.stderr[-800:]
    d = subprocess.run(["objdump", "-d", "--no-show-raw-insn", "-C", obj], capture_output=True, text=True).stdout
    d = "\n".join(l for l in d.splitlines()[3:])  # drop the file-name header
    d = re.sub(r"\.text\$\S+", ".text", d)
    if tag == "old" and NAME_RE:
        d = NAME_RE.sub(lambda m: NAMES[m.group(1)], d)
    if MASK_RIP:  # a renamed function's name in a string literal moves the constants after it, and new
        # callee names can change the order GCC emits functions in: compare each function's code on its own
        d = re.sub(r"-?0x[0-9a-f]+\(%rip\)", "X(%rip)", d)
        d = re.sub(r"\s+# [0-9a-f]+ <[^>]*>", "", d)
        d = re.sub(r"^\s*[0-9a-f]+:", "", d, flags=re.M)
        d = re.sub(r"\b([0-9a-f]+) <([^>+]*)(\+0x[0-9a-f]+)?>", r"<\2\3>", d)
        d = re.sub(r"^[0-9a-f]{16} <", "<", d, flags=re.M)
        blocks = re.split(r"\n(?=<)", d)
        d = "\n".join(sorted(blocks))
    return d, ""


def one(f):
    a, ea = dis(OLD, f, "old")
    b, eb = dis(NEW, f, "new")
    if a is None or b is None:
        return f, "compile error", (ea or eb)
    if a == b:
        return f, "same", ""
    al, bl = a.splitlines(), b.splitlines()
    import difflib
    diff = list(difflib.unified_diff(al, bl, lineterm="", n=2))
    return f, "DIFF", "\n".join(diff if "--full" in sys.argv else diff[:60])


files = sorted(f for f in os.listdir(NEW) if f.endswith(".cpp") and os.path.exists(os.path.join(OLD, f)))
if "--only" in sys.argv:  # --only nm_x.cpp: just that file
    files = [f for f in files if f == sys.argv[sys.argv.index("--only") + 1]]
with cf.ThreadPoolExecutor(12) as ex:
    res = list(ex.map(one, files))
same = [f for f, s, _ in res if s == "same"]
print("files", len(res), "identical", len(same))
for f, s, d in res:
    if s != "same":
        print("==", f, s)
        print(d[:3000] if "--full" not in sys.argv else d)
