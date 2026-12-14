"""Line up a handler table of one game with the same table of another, keeping the order.

    py tools/sym/align_tables.py --src nomercy --dst vpw2 --src-table 0x80144CF0:211 --dst-table 0x80152130:179
                                 [--out FILE.tsv] [--blind]

The state and AI mode tables grow from game to game by having entries put in, so the entries that
are the same thing stay in the same order. Each destination entry is scored against each source
entry: a pair of handlers that already share a name (carried over by the match_*.py tools) scores
high, a handler named after a different source function scores against, and for the rest the score
is how alike the two functions are (the constants in their pseudocode, the named functions they
call, their sizes). The best order-keeping alignment is then taken (Needleman-Wunsch, free gaps).
Prints, per destination index: the handler, the source index it lines up with, and why
(`name`: the functions share a name; `like`: by similarity, with the score; `-`: nothing).
--blind ignores the shared names, to see how much of them the similarity alone recovers.

--paired is for a destination that keeps its own names (World Tour against Revenge, 2026-12-10): each destination
function goes by the name of the source function it is paired with (from_<src>.toml, or "[Paired with <src title>
NAME (0x...)" in its description, merge_carry.py --resolve), and an unpaired one by no name. --pairs-out writes the
lined-up handlers as merge_carry.py --tables input (name, src, dst, status, basis): `likely` where the two
functions were already paired (`name`), `guess` by similarity only; a handler lined up with two different
source handlers is left out.
"""
import argparse
import glob
import os
import re
import sqlite3
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
from match_consts import consts  # noqa: E402
from games import title as game_title  # noqa: E402

BASE = 0x80000000


def load(game, table):
    addr, n = table.split(":")
    addr, n = int(addr, 0), int(n, 0)
    image = open(glob.glob(os.path.join(REPO, "_local", "ida_" + game, "*.bin"))[0], "rb").read()
    entries = list(struct.unpack_from(">%dI" % n, image, addr - BASE))
    c = sqlite3.connect(os.path.join(REPO, "_local", "sym", game + ".sqlite"))
    names = {a: nm for a, nm, d in c.execute("select addr, name, documented from func") if d}
    sizes = dict(c.execute("select addr, size from func"))
    cs = {a: consts(t) for a, t in c.execute("select addr, text from code")}
    calls, callees = {}, {}
    for a, t in c.execute("select caller, callee from calls"):
        callees.setdefault(a, set()).add(t)
        if t in names:
            calls.setdefault(a, set()).add(names[t])
    # a handler that only calls one function (Revenge has 76 such state handlers) is scored by that function
    eff = {h: next(iter(callees[h])) for h in set(entries) if len(callees.get(h, ())) == 1 and sizes.get(h, 99) <= 0x30}
    return entries, names, sizes, cs, calls, eff


def paired_names(game, src):
    """{dst addr: src name} of the destination functions paired with a source function."""
    c = sqlite3.connect(os.path.join(REPO, "_local", "sym", game + ".sqlite"))
    pat = re.compile(r"\[Paired with %s (\w+) \(0x" % re.escape(game_title(src)))
    out = {}
    for a, n, f, d in c.execute("select addr, name, file, desc from func where documented = 1"):
        m = pat.search(d or "")
        if m:
            out[a] = m.group(1)
        elif f == "from_" + src:
            out[a] = n
    return out


def jac(a, b):
    return len(a & b) / len(a | b) if a | b else 0.0


def align(src, dst, blind=False, floor=0.9):
    """[(dst index, src index or None, basis, score)] for every destination entry."""
    se, sn, ssz, scs, scl, seff = src
    de, dn, dsz, dcs, dcl, deff = dst
    src_names = set(sn.values())

    def score(j, i):
        d, s = de[j], se[i]
        if not d or not s:
            return (0.3, "empty") if not d and not s else (-9, "")
        if not blind:
            if dn.get(d) and dn.get(d) == sn.get(s):
                return 4.0, "name"
            if not dn.get(d) and deff.get(d) and dn.get(deff[d]) and dn.get(deff[d]) in (sn.get(s), sn.get(seff.get(s))):
                return 4.0, "name"  # the function the handler calls has the source handler's name
        d, s = deff.get(d, d), seff.get(s, s)
        if not blind:
            if dn.get(d) and dn.get(d) == sn.get(s):
                return 4.0, "name"
            if dn.get(d) in src_names:  # named after another source function
                return -9, ""
        a, b = ssz.get(s, 0), dsz.get(d, 0)
        r = min(a, b) / max(a, b, 1)
        like = jac(scs.get(s, frozenset()), dcs.get(d, frozenset())) + jac(scl.get(s, set()), dcl.get(d, set())) + 0.5 * r
        return like - floor, "like"

    n, m = len(de), len(se)
    best = [[0.0] * (m + 1) for _ in range(n + 1)]
    for j in range(n - 1, -1, -1):
        for i in range(m - 1, -1, -1):
            best[j][i] = max(best[j + 1][i], best[j][i + 1], best[j + 1][i + 1] + score(j, i)[0])
    out, j, i = [], 0, 0
    while j < n:
        if i < m and best[j][i] == best[j + 1][i + 1] + score(j, i)[0] and score(j, i)[0] > 0:
            sc, why = score(j, i)
            out.append((j, i, why, sc + (floor if why == "like" else 0)))
            j, i = j + 1, i + 1
        elif i < m and best[j][i] == best[j][i + 1]:
            i += 1
        else:
            out.append((j, None, "-", 0.0))
            j += 1
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", required=True)
    ap.add_argument("--dst", required=True)
    ap.add_argument("--src-table", required=True, help="ADDR:COUNT")
    ap.add_argument("--dst-table", required=True, help="ADDR:COUNT")
    ap.add_argument("--out")
    ap.add_argument("--blind", action="store_true")
    ap.add_argument("--floor", type=float, default=0.9, help="similarity below which two entries are not lined up")
    ap.add_argument("--paired", action="store_true", help="name destination functions by their paired source function")
    ap.add_argument("--pairs-out", help="TSV of the lined-up handlers for merge_carry.py --tables")
    a = ap.parse_args()
    src, dst = load(a.src, a.src_table), load(a.dst, a.dst_table)
    if a.paired:
        dst[1].clear()
        dst[1].update(paired_names(a.dst, a.src))
    rows = align(src, dst, a.blind, a.floor)
    lines = ["dst_index\tdst_handler\tdst_name\tsrc_index\tsrc_handler\tsrc_name\tbasis\tscore"]
    for j, i, why, sc in rows:
        d = dst[0][j]
        s = src[0][i] if i is not None else 0
        lines.append("%d\t%08X\t%s\t%s\t%s\t%s\t%s\t%.2f" % (
            j, d, dst[1].get(d, ""), "" if i is None else i, "%08X" % s if s else "", src[1].get(s, ""), why, sc))
    if a.out:
        with open(a.out, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines) + "\n")
    if a.pairs_out:
        got = {}
        for j, i, why, sc in rows:
            if i is None or why not in ("name", "like"):
                continue
            d, s = dst[0][j], src[0][i]
            if not d or not s or not src[1].get(s):
                continue
            got.setdefault(d, {}).setdefault(s, []).append((j, i, why, sc))
        out = []
        for d, m in got.items():
            if len(m) != 1:
                continue
            s, uses = next(iter(m.items()))
            why = "name" if any(u[2] == "name" for u in uses) else "like"
            basis = ", ".join(("%s 0x%02X = %s 0x%02X" % (game_title(a.dst), j, game_title(a.src), i)) for j, i, _, _ in uses)
            basis = ("handlers already paired; " if why == "name" else "similarity %.2f; " % max(u[3] for u in uses)) + basis
            out.append("%s\t0x%08X\t0x%08X\t%s\t%s" % (src[1][s], s, d, "likely" if why == "name" else "guess", basis))
        with open(a.pairs_out, "w", encoding="utf-8", newline="\n") as f:
            f.write("name\tsrc\tdst\tstatus\tbasis\n" + "\n".join(sorted(out)) + "\n")
    else:
        print("\n".join(lines))
    by = {}
    for _, _, why, _ in rows:
        by[why] = by.get(why, 0) + 1
    print("aligned %d entries:" % len(rows), ", ".join("%s %d" % kv for kv in sorted(by.items())), file=sys.stderr)
    if a.blind:
        # how many of the shared-name pairs the similarity alone puts on the same source entry
        se, sn = src[0], src[1]
        de, dn = dst[0], dst[1]
        want = hit = 0
        for j, i, why, _ in rows:
            nm = dn.get(de[j])
            if nm and nm in set(sn.get(x) for x in se):
                want += 1
                hit += i is not None and sn.get(se[i]) == nm
        print("blind check: %d of %d shared-name entries land on their named source entry" % (hit, want), file=sys.stderr)


if __name__ == "__main__":
    main()
