"""Cut a game's match overlay into porting groups, each function beside its No Mercy counterpart.

    py tools/decomp/pair_groups.py OUT_DIR [--game vpw2] [--src nomercy] [--funcs 10] [--bytes 7000]

For a game ported by difference from an earlier one (_re_docs/individual_games/virtual_pro_wrestling_2/
decomp_plan.md). Every overlay function of --game is put in a phase:

  1  paired with a ported --src function, status `likely`
  2  paired with a ported --src function, status `guess` (the pairing itself is to be checked)
  3  read by hand, or named without a ported counterpart (what only this game has, mostly)
  4  unnamed

and the phases are cut into groups of about --funcs functions (--bytes of code at most; a larger
function is a group of its own), phases 1 and 2 by the file the counterpart is in, 3 and 4 by address; files with
fewer than half a group's functions share `misc` groups.
Writes
  OUT_DIR/groups.json           [{id, phase, target, funcs, bytes}]: the short list an orchestrator needs
  OUT_DIR/groups/<id>.json      the group: each function's name, address, status, description, its
                                disassembly and pseudocode files, and its counterpart's name, file and lines
  OUT_DIR/asm/<ADDR>_<name>.s   disassembly (mips_dis.py --game)
  OUT_DIR/pseudo/<ADDR>_<name>.c  Hex-Rays pseudocode from the last IDA export
  OUT_DIR/src/<name>.cpp        the counterpart's C++, cut from src/<src>/ at its `// N64 0x...` tag
Nothing here runs the game.
"""
import argparse
import json
import os
import re
import sqlite3
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit_units  # noqa: E402

TITLES = {"nomercy": "No Mercy"}
PREFIX = {"nomercy": "nm_", "vpw2": "vp_"}
OVERLAY = {"vpw2": (0x800E6AF0, 0x801515F0)}


def counterpart(desc, name, title):
    m = re.search(r"%s (\w+) \(0x" % title, desc) or re.search(r"\((\w+)\), (?:the functions paired|by similarity)", desc)
    return m.group(1) if m else name


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out")
    ap.add_argument("--game", default="vpw2")
    ap.add_argument("--src", default="nomercy")
    ap.add_argument("--funcs", type=int, default=10)
    ap.add_argument("--bytes", type=int, default=7000)
    a = ap.parse_args()
    lo, hi = OVERLAY[a.game]
    dst = sqlite3.connect(os.path.join(REPO, "_tools", "sym", a.game + ".sqlite"))
    src = sqlite3.connect(os.path.join(REPO, "_tools", "sym", a.src + ".sqlite"))
    ported = {n: (ad, port) for n, ad, port in src.execute("select name, addr, port from func where documented=1") if port}
    tags = {}  # source file -> {addr: (start line, end line)}

    def src_lines(path, addr):
        if path not in tags:
            funcs, total = audit_units.tagged(os.path.join(REPO, path))
            tags[path] = {ad: (line, funcs[k + 1][0] - 1 if k + 1 < len(funcs) else total)
                          for k, (line, ad, _) in enumerate(funcs)}
        return tags[path].get(addr)

    for d in ("groups", "asm", "pseudo", "src"):
        os.makedirs(os.path.join(a.out, d), exist_ok=True)
    funcs = []
    for addr, name, size, doc, status, desc in dst.execute(
            "select addr, name, size, documented, status, desc from func where addr>=? and addr<? order by addr", (lo, hi)):
        desc = desc or ""
        f = {"addr": "0x%08X" % addr, "name": name, "size": size, "status": status if doc else "", "desc": desc,
             "asm": "asm/%08X_%s.s" % (addr, name), "pseudo": "pseudo/%08X_%s.c" % (addr, name)}
        read = "Read 20" in desc or "Skimmed 20" in desc
        cp = counterpart(desc, name, TITLES[a.src]) if doc else None
        if cp in ported:
            sa, path = ported[cp]
            lines = src_lines(path, sa)
            f["counterpart"] = {"name": cp, "addr": "0x%08X" % sa, "file": path,
                                "lines": list(lines) if lines else None, "copy": "src/%s.cpp" % cp if lines else None}
            stem = os.path.basename(path)[len(PREFIX[a.src]):-4]
            f["phase"] = 3 if read else (1 if status == "likely" else 2)
            f["target"] = "src/%s/%s%s.cpp" % (a.game, PREFIX[a.game], stem)
            if lines:
                text = open(os.path.join(REPO, path), encoding="utf-8").read().splitlines()[lines[0] - 1:lines[1]]
                with open(os.path.join(a.out, "src", cp + ".cpp"), "w", encoding="utf-8", newline="\n") as o:
                    o.write("\n".join(text) + "\n")
        else:
            f["phase"] = 3 if doc else 4
            f["target"] = "src/%s/%s%s.cpp" % (a.game, PREFIX[a.game], "new" if doc else "unsorted")
        code = dst.execute("select text from code where addr=?", (addr,)).fetchone()
        with open(os.path.join(a.out, f["pseudo"]), "w", encoding="utf-8", newline="\n") as o:
            o.write((code[0] if code else "// no pseudocode\n"))
        funcs.append(f)
    # groups: phases 1 and 2 by target file, 3 and 4 by address
    groups = []
    for phase in (1, 2, 3, 4):
        mine = [f for f in funcs if f["phase"] == phase]
        buckets = {}
        for f in mine:
            buckets.setdefault(f["target"] if phase < 3 else "", []).append(f)
        for target in [t for t, fl in buckets.items() if t and len(fl) < a.funcs // 2]:
            buckets.setdefault("misc", []).extend(buckets.pop(target))  # a few functions of a file: grouped together
        if "misc" in buckets:
            buckets["misc"].sort(key=lambda f: f["addr"])
        for target, fl in sorted(buckets.items()):
            cur, n, k = [], 0, 0

            def flush():
                nonlocal cur, n, k
                if cur:
                    k += 1
                    stem = "misc" if target == "misc" else os.path.basename(target)[len(PREFIX[a.game]):-4] if target else ("new" if phase == 3 else "unsorted")
                    groups.append({"id": "p%d_%s_%02d" % (phase, stem, k), "phase": phase, "funcs": cur})
                cur, n = [], 0
            for f in fl:
                if cur and (len(cur) >= a.funcs or n + f["size"] > a.bytes):
                    flush()
                cur.append(f)
                n += f["size"]
            flush()
    for g in groups:
        g["targets"] = sorted({f["target"] for f in g["funcs"]})
        g["bytes"] = sum(f["size"] for f in g["funcs"])
        with open(os.path.join(a.out, "groups", g["id"] + ".json"), "w", encoding="utf-8", newline="\n") as o:
            json.dump(g, o, indent=1)
    with open(os.path.join(a.out, "groups.json"), "w", encoding="utf-8", newline="\n") as o:
        json.dump([{"id": g["id"], "phase": g["phase"], "targets": g["targets"], "funcs": len(g["funcs"]),
                    "bytes": g["bytes"]} for g in groups], o, indent=1)
    addrs = [f["addr"] for f in funcs]
    for k in range(0, len(addrs), 100):
        subprocess.run([sys.executable, os.path.join(REPO, "tools", "decomp", "mips_dis.py"), "--game", a.game, "--out",
                        os.path.join(a.out, "asm")] + addrs[k:k + 100], check=True, cwd=REPO, stdout=subprocess.DEVNULL)
    have = {x.split("_")[0] for x in os.listdir(os.path.join(a.out, "asm"))}
    missing = [x for x in addrs if x[2:] not in have]
    for phase in (1, 2, 3, 4):
        gs = [g for g in groups if g["phase"] == phase]
        print("phase %d: %3d groups, %3d functions, %6d bytes" % (
            phase, len(gs), sum(len(g["funcs"]) for g in gs), sum(g["bytes"] for g in gs)))
    nocopy = sum(1 for f in funcs if f.get("counterpart") and not f["counterpart"]["copy"])
    print("%d groups, %d functions; %d without asm; %d counterparts whose C++ tag was not found" % (
        len(groups), len(funcs), len(missing), nocopy))


if __name__ == "__main__":
    main()
