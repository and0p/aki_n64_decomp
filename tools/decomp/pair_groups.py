"""Cut a game's match overlay into decompiling groups, each function beside its No Mercy counterpart.

    py tools/decomp/pair_groups.py OUT_DIR [--game vpw2|revenge|worldtour|wm2000] [--src GAME] [--funcs 10] [--bytes 7000]
                                   [--funcs-file LIST.json [--stem-prefix main_]]

--src defaults to the game the tree is decompiled from (tools/sym/games.py: No Mercy, Revenge for World Tour).

For a game decompiled by difference from an earlier one (games/vpw2/provenance/
decomp_plan.md). Every overlay function of --game (its range and file prefix from tools/sym/games.py) is put in a phase:

  1  paired with a decompiled --src function, status `likely`
  2  paired with a decompiled --src function, status `guess` (the pairing itself is to be checked); a function
     that kept a name from another game is graded by its pairing's status ("[Paired with ...]"), and one whose
     counterpart is found by the same name only (no matcher paired them) is `guess`
  3  read by hand, or named without a decompiled counterpart (what only this game has, mostly)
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
--funcs-file groups an explicit list instead of the overlay range: a JSON list of addresses ("0x80001234" or ints),
or main_closure.py's output ({"funcs": [{addr, boundary, ...}]}, whose boundary entries are left out). Used for the
main segment (_local/wm2000_main/). A function whose description names its No Mercy partner only by address
("same-named No Mercy 0x80000460", the identical-code pairs of the recomp dumps) is paired with the --src function at
that address; a non-boundary entry of main_closure.py's output carrying "nm_pair" (a hand pairing the index lacks) is
paired with that --src function, as a `guess`. Functions without a decompiled counterpart go to <prefix><stem-prefix>new / unsorted (stem prefix
default "main_" with --funcs-file, so wm_main_new.cpp; none for the overlay); paired ones mirror the counterpart's
file (nm_main_pads.cpp -> wm_main_pads.cpp, nm_math.cpp -> wm_math.cpp).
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
sys.path.insert(0, os.path.join(REPO, "tools", "sym"))
import audit_units  # noqa: E402
from games import GAMES, derived_from, src_dir, title as game_title  # noqa: E402


def counterpart(desc, name, title):
    m = re.search(r"%s (\w+) \(0x" % title, desc) or re.search(r"\((\w+)\), (?:the functions paired|by similarity)", desc)
    return m.group(1) if m else name


def pair_status(desc, status, title):
    """The pairing's own status where the description gives one: a function that kept a name from another game
    carries "[Paired with No Mercy NAME (0x...) by METHOD, STATUS...]" (merge_carry.py --resolve)."""
    m = re.search(r"\[Paired with %s \w+ \(0x[0-9A-Fa-f]+\) by [^\]]*?, (likely|guess|confirmed)[;\]]" % re.escape(title), desc)
    return m.group(1) if m else status


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out")
    ap.add_argument("--game", default="vpw2")
    ap.add_argument("--src")
    ap.add_argument("--funcs", type=int, default=10)
    ap.add_argument("--bytes", type=int, default=7000)
    ap.add_argument("--funcs-file", help="group these functions (a JSON list, or main_closure.py output) instead of the overlay")
    ap.add_argument("--stem-prefix", help='file stem prefix for unpaired functions (default "main_" with --funcs-file)')
    a = ap.parse_args()
    only = None
    pair_extra = {}  # addr -> --src name: a pairing main_closure.py adds (NM_PAIR_EXTRA) that the index does not carry
    pair_extra_status = {}  # addr -> the status main_closure.py gives a pairing through an earlier decomp
    if a.funcs_file:
        lst = json.load(open(a.funcs_file, encoding="utf-8"))
        if isinstance(lst, dict):
            pair_extra = {int(e["addr"], 16): e["nm_pair"].split()[0] for e in lst["funcs"]
                          if not e.get("boundary") and e.get("nm_pair")}
            # World Tour: paired through Revenge, graded likely only when both links are
            pair_extra_status = {int(e["addr"], 16): e["nm_pair_status"] for e in lst["funcs"]
                                 if not e.get("boundary") and e.get("nm_pair_status")}
            lst = [e["addr"] for e in lst["funcs"] if not e.get("boundary")]
        only = {int(x, 16) if isinstance(x, str) else int(x) for x in lst}
    sp = a.stem_prefix if a.stem_prefix is not None else ("main_" if only is not None else "")
    a.src = a.src or derived_from(a.game)
    lo, hi = GAMES[a.game]["overlay"]
    PREFIX = {g: c["prefix"] for g, c in GAMES.items() if "prefix" in c}
    title = game_title(a.src)
    dst = sqlite3.connect(os.path.join(REPO, "_local", "sym", a.game + ".sqlite"))
    src = sqlite3.connect(os.path.join(REPO, "_local", "sym", a.src + ".sqlite"))
    decompiled = {n: (ad, decomp) for n, ad, decomp in src.execute("select name, addr, decomp from func where documented=1") if decomp}
    ported_at = {ad: n for n, (ad, decomp) in decompiled.items()}
    tags = {}  # source file -> {addr: (start line, end line)}

    def by_address(c, desc):
        """A counterpart named "<title> NAME (0xADDR)" that --src has since renamed: the decompiled function at ADDR
        under its current name (2026-12-13: VPW2's main-segment descriptions carry No Mercy's older names)."""
        if c in decompiled:
            return c
        m = re.search(r"%s %s \(0x([0-9A-Fa-f]{8})\)" % (re.escape(title), re.escape(c or "")), desc)
        return ported_at.get(int(m.group(1), 16), c) if m else c

    def src_lines(path, addr):
        if path not in tags:
            funcs, total = audit_units.tagged(os.path.join(REPO, path))
            tags[path] = {ad: (line, funcs[k + 1][0] - 1 if k + 1 < len(funcs) else total)
                          for k, (line, ad, _) in enumerate(funcs)}
        return tags[path].get(addr)

    for d in ("groups", "asm", "pseudo", "src"):
        os.makedirs(os.path.join(a.out, d), exist_ok=True)
    funcs = []
    paired_files = []  # (addr, counterpart file) of every function of --game whose description pairs it with a decomp
    if only is not None:
        for ad, nm, ds in dst.execute("select addr, name, desc from func where documented=1 order by addr"):
            c = by_address(counterpart(ds or "", nm, title), ds or "")
            if c in decompiled:
                paired_files.append((ad, decompiled[c][1]))

    def neighbour_file(addr):
        """With --funcs-file: the counterpart file both nearest paired neighbours (by address, same side of the
        overlay start) agree on, else None. No Mercy's main-segment files are contiguous address ranges."""
        before = [p for ad, p in paired_files if ad < addr and (ad < lo) == (addr < lo)]
        after = [p for ad, p in paired_files if ad > addr and (ad < lo) == (addr < lo)]
        return before[-1] if before and after and before[-1] == after[0] else None

    declared_at = {}  # N64 address -> the declaration <prefix>funcs.h already has for it (code in the tree calls it so)
    fh = os.path.join(REPO, src_dir(a.game), PREFIX[a.game] + "funcs.h")
    if os.path.exists(fh):
        for line in open(fh, encoding="utf-8"):
            m = re.search(r"//\s*N64 0x([0-9A-Fa-f]{8})", line)
            if m and "(" in line.split("//")[0]:
                declared_at[int(m.group(1), 16)] = line.split("//")[0].strip()

    if only is not None:
        rows = [r for r in dst.execute("select addr, name, size, documented, status, desc, file from func order by addr")
                if r[0] in only]
        missing_db = only - {r[0] for r in rows}
        if missing_db:
            print("not in the symbol database: " + ", ".join("0x%08X" % x for x in sorted(missing_db)))
    else:
        rows = dst.execute("select addr, name, size, documented, status, desc, file from func where addr>=? and addr<? "
                           "order by addr", (lo, hi)).fetchall()
    for addr, name, size, doc, status, desc, fname in rows:
        desc = desc or ""
        extra = {"declared": declared_at[addr]} if addr in declared_at else {}
        f = {"addr": "0x%08X" % addr, "name": name, "size": size, "status": status if doc else "", "desc": desc,
             "asm": "asm/%08X_%s.s" % (addr, name), "pseudo": "pseudo/%08X_%s.c" % (addr, name)}
        if only is not None:
            f.update(extra)  # the name and signature code already in the tree calls it by: keep them
        read = "Read 20" in desc or "Skimmed 20" in desc
        cp = by_address(counterpart(desc, name, title), desc) if doc else None
        by_addr = re.search(r"same-named %s 0x([0-9A-Fa-f]{8})" % re.escape(title), desc) if doc else None
        if by_addr and int(by_addr.group(1), 16) in ported_at:
            cp = ported_at[int(by_addr.group(1), 16)]  # an identical-code pair named by address only (game_main)
        if addr in pair_extra and pair_extra[addr] in decompiled:
            cp, doc, status = pair_extra[addr], 1, pair_extra_status.get(addr, "guess")  # paired by hand (main_closure.py NM_PAIR_EXTRA) or through Revenge
            by_addr = True
        status = pair_status(desc, status, title)
        same_name_only = cp == name and fname != "from_" + a.src and not by_addr
        if doc and same_name_only and not re.search(r"%s %s \(0x" % (re.escape(title), re.escape(name)), desc):
            status = "guess"  # a counterpart by the same name only: no matcher paired them (2026-12-10)
        f["status"] = status if doc else ""
        if cp in decompiled:
            sa, path = decompiled[cp]
            lines = src_lines(path, sa)
            f["counterpart"] = {"name": cp, "addr": "0x%08X" % sa, "file": path,
                                "lines": list(lines) if lines else None, "copy": "src/%s.cpp" % cp if lines else None}
            stem = os.path.basename(path)[len(PREFIX[a.src]):-4]
            f["phase"] = 3 if read else (1 if status == "likely" else 2)
            f["target"] = "%s/%s%s.cpp" % (src_dir(a.game), PREFIX[a.game], stem)
            if lines:
                text = open(os.path.join(REPO, path), encoding="utf-8").read().splitlines()[lines[0] - 1:lines[1]]
                with open(os.path.join(a.out, "src", cp + ".cpp"), "w", encoding="utf-8", newline="\n") as o:
                    o.write("\n".join(text) + "\n")
        else:
            f["phase"] = 3 if doc else 4
            f["target"] = "%s/%s%s%s.cpp" % (src_dir(a.game), PREFIX[a.game], sp, "new" if doc else "unsorted")
            near = neighbour_file(addr) if only is not None else None
            if near:  # placed by its paired neighbours' file; the decomp agent confirms or names a better one
                f["target"] = "%s/%s%s.cpp" % (src_dir(a.game), PREFIX[a.game], os.path.basename(near)[len(PREFIX[a.src]):-4])
                f["target_from"] = "neighbours"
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
                    stem = (sp + "misc" if target == "misc" else os.path.basename(target)[len(PREFIX[a.game]):-4] if target
                            else sp + ("new" if phase == 3 else "unsorted"))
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
