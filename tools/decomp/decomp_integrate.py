"""Put decompiled groups into a game's source tree.

    py tools/decomp/decomp_integrate.py PORT_DIR GROUP_ID [...] [--game vpw2|revenge|worldtour|wm2000] [--dry]

PORT_DIR is a pair_groups.py folder whose out/ holds, per group, the decomp agent's <id>.cpp (functions
only, each starting with its `// N64 0x...` tag) and <id>.json (declarations, callees, notes). If
<id>.audit.json is there, its findings with exact old / new text are applied first; a finding whose
old text is not found exactly once is reported and skipped.

For each function: the code is appended to its target file (created with the include and namespace
lines if new), unless a function with that N64 address is already in the tree. Its declaration goes
into <prefix>funcs.h under the target file's heading. The group's callees that are not decompiled yet
are declared under "not decompiled yet" (dropped from there once a decomp of them arrives, matched by name or
by the `// N64 0x...` address on the pending line; a pending declaration that differs from the decomp's
is reported, since code already integrated calls it that way). A callee declared in another header of
the tree (<prefix>host.h, <prefix>libultra.h, ...) or marked "boundary": true (the libultra host boundary
of a main-segment decomp, declared in <prefix>libultra.h) is not declared again; a boundary callee missing
from <prefix>libultra.h is reported. A new main-segment file (<prefix>main_*.cpp) also includes
<prefix>libultra.h. Nothing is built or run here.
"""
import argparse
import glob
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(REPO, "tools", "sym"))
from games import GAMES, derived_from, src_dir  # noqa: E402

PREFIX = {g: c["prefix"] for g, c in GAMES.items() if "prefix" in c}
TAG = re.compile(r"^// N64 0x([0-9A-Fa-f]{8})", re.M)
PENDING = "// ---- not decompiled yet: declared as the decompiled code calls them ----"


def decl_name(decl):
    m = re.search(r"(\w+)\s*\(", decl)
    return m.group(1) if m else None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("decomp")
    ap.add_argument("groups", nargs="+")
    ap.add_argument("--game", default="vpw2")
    ap.add_argument("--dry", action="store_true")
    a = ap.parse_args()
    src = os.path.join(REPO, src_dir(a.game))
    origin = derived_from(a.game)
    pre = PREFIX[a.game]
    have = set()
    for p in glob.glob(os.path.join(src, "*.cpp")):
        have.update(int(x, 16) for x in TAG.findall(open(p, encoding="utf-8").read()))
    funcs_h = os.path.join(src, pre + "funcs.h")
    head = open(funcs_h, encoding="utf-8").read()
    close = "}  // namespace %s" % GAMES[a.game]["ns"]
    body, tail = head[:head.rindex(close)], head[head.rindex(close):]
    if PENDING in body:
        body, pending_text = body.split(PENDING)
    else:
        pending_text = ""
    pending = {decl_name(x): x.strip() for x in pending_text.splitlines() if decl_name(x)}
    sections = {}  # heading -> [decl]
    cur = None
    keep = []
    for line in body.splitlines():
        m = re.match(r"// ---- (\S+\.cpp) ----", line)
        if m:
            cur = m.group(1)
            sections[cur] = []
        elif cur and line.strip():
            sections[cur].append(line.strip())
        elif cur is None:
            keep.append(line)
    declared = {decl_name(d) for ds in sections.values() for d in ds}
    other_h = set()  # names declared in the tree's other headers (host hooks, the libultra boundary, ...)
    for h in glob.glob(os.path.join(src, "*.h")):
        if os.path.basename(h) != pre + "funcs.h":
            for x in open(h, encoding="utf-8").read().splitlines():
                if re.match(r"^\s*[A-Za-z_][\w\s\*:<>,]*\(.*\)\s*;", x):
                    other_h.add(decl_name(x))
    libultra_h = os.path.join(src, pre + "libultra.h")
    lib_names = set()
    if os.path.exists(libultra_h):
        lib_names = {decl_name(x) for x in open(libultra_h, encoding="utf-8").read().splitlines() if decl_name(x)}
    missing_boundary = {}
    added = skipped = fixes = 0
    for gid in a.groups:
        text = open(os.path.join(a.decomp, "out", gid + ".cpp"), encoding="utf-8").read()
        notes = json.load(open(os.path.join(a.decomp, "out", gid + ".json"), encoding="utf-8"))
        audit = os.path.join(a.decomp, "out", gid + ".audit.json")
        if os.path.exists(audit):
            for f in json.load(open(audit, encoding="utf-8")).get("functions", []):
                for fd in f.get("findings", []):
                    old, new = fd.get("old"), fd.get("new")
                    if not old or new is None:
                        continue
                    if text.count(old) == 1:
                        text = text.replace(old, new)
                        fixes += 1
                    else:
                        print("%s %s: finding at %s not applied (old text found %d times)" % (
                            gid, f["name"], fd.get("asm"), text.count(old)))
        starts = [m.start() for m in TAG.finditer(text)]
        if starts and text[:starts[0]].strip():  # helpers written above the first tag stay with the first function
            starts[0] = 0
        # Two forms of one function (an RDRAM-address and a host-pointer form) may carry the same tag: keep both.
        pieces = {}
        for s, e in zip(starts, starts[1:] + [len(text)]):
            k = int(TAG.search(text[s:]).group(1), 16)
            pieces[k] = pieces.get(k, "") + ("\n" if k in pieces else "") + text[s:e].rstrip() + "\n"
        for f in notes["functions"]:
            addr = int(f["addr"], 16)
            if addr in have:
                skipped += 1
                continue
            if addr not in pieces:
                print("%s: no code for %s %s" % (gid, f["name"], f["addr"]))
                continue
            target = os.path.join(REPO, f["target"])
            base = os.path.basename(target)
            if not a.dry:
                if not os.path.exists(target):
                    inc = "#include \"%sfuncs.h\"\n" % pre
                    if base.startswith(pre + "main_"):  # a main-segment file calls the libultra boundary
                        inc += "#include \"%slibultra.h\"\n" % pre
                    with open(target, "w", encoding="utf-8", newline="\n") as o:
                        o.write("// %s: see README.md. Decompiled by difference from %s/%s; checked against the\n"
                                "// machine code only.\n%s\nnamespace %s {\n\n%s\n" % (
                                    base, src_dir(origin), base.replace(pre, PREFIX[origin], 1), inc, GAMES[a.game]["ns"], close))
                s = open(target, encoding="utf-8").read()
                i = s.rindex(close)
                with open(target, "w", encoding="utf-8", newline="\n") as o:
                    o.write(s[:i] + pieces[addr] + "\n" + s[i:])
            have.add(addr)
            added += 1
            name = decl_name(f["decl"])
            tag = "N64 0x%08X" % addr
            for k in [k for k, v in pending.items() if k == name or tag in v.upper().replace("N64 0X", "N64 0x")]:
                old = re.sub(r"\s*//.*$", "", pending.pop(k)).strip()
                if re.sub(r"\s+", " ", old) != re.sub(r"\s+", " ", f["decl"].strip()):
                    print("%s %s: declared as `%s` (callers already in the tree call it so); the decomp declares `%s`" % (
                        gid, f["addr"], old, f["decl"].strip()))
            if name not in declared:
                sections.setdefault(base, []).append(f["decl"].strip())
                declared.add(name)
        for c in notes.get("callees", []):
            name = decl_name(c["decl"])
            if name and name.startswith("host_"):  # the host hooks are declared in the host header
                continue
            if c.get("boundary"):  # the libultra boundary: declared in <prefix>libultra.h, never decompiled
                if name and name not in lib_names:
                    missing_boundary[name] = c["decl"].strip() + "  // N64 %s" % c.get("addr", "")
                continue
            if name in other_h:
                continue
            if name and name not in declared and name not in pending:
                pending[name] = c["decl"].strip() + "  // N64 %s" % c["addr"]
    out = "\n".join(keep).rstrip() + "\n"
    for sec in sorted(sections):
        out += "\n// ---- %s ----\n" % sec + "\n".join(sections[sec]) + "\n"
    if pending:
        out += "\n" + PENDING + "\n" + "\n".join(pending[k] for k in sorted(pending)) + "\n"
    if not a.dry:
        with open(funcs_h, "w", encoding="utf-8", newline="\n") as o:
            o.write(out + "\n" + tail)
    print("functions added %d, already in the tree %d, audit fixes applied %d, callees not decompiled yet %d" % (
        added, skipped, fixes, len(pending)))
    if missing_boundary:
        print("boundary callees not declared in %s (add each there, with its stub in %slibultra.cpp):" % (
            os.path.relpath(libultra_h, REPO), pre))
        for k in sorted(missing_boundary):
            print("  " + missing_boundary[k])


if __name__ == "__main__":
    main()
