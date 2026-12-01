"""Merge name matches between any two games into _re_docs/symbols/<dst>/from_<src>.toml.

    py tools/sym/merge_carry.py --src nomercy --dst vpw2 GAMES.toml CONSTS.tsv [CALLS.tsv ...]

The general form of merge_matches.py (which is fixed to Revenge -> No Mercy). Inputs are the outputs
of match_games.py (--out FILE.toml), match_consts.py and match_calls.py (--out FILE.tsv), all run
with the same --src / --dst. A pair is dropped when its address or name is claimed by another pair,
is already named in another symbol file of the destination, or when the source name carries a
source address (func_800XXXXX and the like). Prototypes are carried only for identical machine
code, and only when they use basic types. Re-run match_calls.py after each merge (sym.py re-indexes first) until it finds nothing new.
"""
import argparse
import os
import re
import sqlite3
import sys
import tomllib

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(REPO, "tools", "sym"))
import symdb  # noqa: E402

TITLES = {"wcw": "World Tour", "revenge": "Revenge", "wm2000": "WrestleMania 2000", "nomercy": "No Mercy",
          "vpw2": "Virtual Pro Wrestling 2"}
ADDR_NAME = re.compile(r"_8[0-9A-Fa-f]{7}$|^sub_")


def q(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", required=True)
    ap.add_argument("--dst", required=True)
    ap.add_argument("games")
    ap.add_argument("tsv", nargs="*", help="match_consts.py output first, then match_calls.py outputs")
    a = ap.parse_args()
    title = TITLES.get(a.src, a.src)
    out_name = "from_%s.toml" % a.src
    con = sqlite3.connect(os.path.join(REPO, "_tools", "sym", a.src + ".sqlite"))
    sdesc = {n: (ad, d or "", p or "") for ad, n, d, p in con.execute("select addr,name,desc,proto from func where documented=1")}
    sym_dir = symdb.symbols_dir(a.dst)
    own = {}  # read directly: symdb refuses to load while the output file still clashes
    for fn in os.listdir(sym_dir):
        if fn.endswith(".toml") and fn != out_name:
            with open(os.path.join(sym_dir, fn), "rb") as fp:
                own.update((f["addr"], f["name"]) for f in tomllib.load(fp).get("func", []))
    cands = []  # (dst, name, method, status, exact)
    with open(a.games, "rb") as fp:
        for f in tomllib.load(fp).get("func", []):
            cands.append((f["addr"], f["name"], "identical machine code", "likely", True))
    for k, p in enumerate(a.tsv):
        for line in open(p, encoding="utf-8").read().splitlines()[1:]:
            parts = line.split("\t")
            n, d = parts[0], int(parts[2], 16)
            if k == 0:
                sc = float(parts[3])
                x, y = map(int, parts[4].split("/"))
                st = "likely" if sc >= 0.8 and min(x, y) / max(x, y) >= 0.6 else "guess"
                how = "constants (score %.2f)" % sc if sc > 0 else "constants, through paired neighbours"
            else:
                sc = float(parts[-1]) if re.match(r"^[\d.]+$", parts[-1]) else 1.0
                st = "likely" if sc >= 1.0 else "guess"
                how = "call graph (score %.2f)" % sc
            cands.append((d, n, how, st, False))
    cands = [c for c in cands if not ADDR_NAME.search(c[1])]
    by_dst, by_name = {}, {}
    for d, n, *_ in cands:
        by_dst.setdefault(d, set()).add(n)
        by_name.setdefault(n, set()).add(d)
    out, seen, dropped = [], set(), 0
    for d, n, how, st, exact in cands:
        if len(by_dst[d]) > 1 or len(by_name[n]) > 1 or d in own or n in own.values():
            dropped += (d, n) not in seen
            seen.add((d, n))
            continue
        if (d, n) in seen:
            continue
        seen.add((d, n))
        out.append((d, n, how, st, exact))
    out.sort()
    with open(os.path.join(sym_dir, out_name), "w", encoding="utf-8", newline="\n") as f:
        f.write("# %s functions named after their %s match (tools/sym/match_games.py, match_consts.py,\n"
                "# match_calls.py, --src %s --dst %s; merged by merge_carry.py). The first method that found a pair is\n"
                "# named in desc. Everything after \"%s:\" in a desc is the source game's description: its addresses,\n"
                "# offsets and state / mode numbers are %s's. `guess` entries are unchecked; when one is checked,\n"
                "# move it to its subsystem file.\n" % (TITLES.get(a.dst, a.dst), title, a.src, a.dst, title, title))
        for d, n, how, st, exact in out:
            sa, sd, sp = sdesc.get(n, (0, "", ""))
            desc = "As %s %s (0x%08X), matched by %s. %s: %s" % (title, n, sa, how, title, sd)
            f.write('\n[[func]]\naddr = 0x%08X\nname = "%s"\n' % (d, n))
            if exact and sp and not re.search(r"\b[A-Z]\w*", sp):  # struct types may not exist in the destination's types.h
                f.write("proto = %s\n" % q(sp))
            f.write('desc = %s\nstatus = "%s"\nname_basis = ["earlier_game"]\n' % (q(desc), st))
    print("written", len(out), "dropped (conflicts, already named, or address names)", dropped)


if __name__ == "__main__":
    main()
