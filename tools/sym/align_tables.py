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
"""
import argparse
import glob
import os
import sqlite3
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
from match_consts import consts  # noqa: E402

BASE = 0x80000000


def load(game, table):
    addr, n = table.split(":")
    addr, n = int(addr, 0), int(n, 0)
    image = open(glob.glob(os.path.join(REPO, "_tools", "ida_" + game, "*.bin"))[0], "rb").read()
    entries = list(struct.unpack_from(">%dI" % n, image, addr - BASE))
    c = sqlite3.connect(os.path.join(REPO, "_tools", "sym", game + ".sqlite"))
    names = {a: nm for a, nm, d in c.execute("select addr, name, documented from func") if d}
    sizes = dict(c.execute("select addr, size from func"))
    cs = {a: consts(t) for a, t in c.execute("select addr, text from code")}
    calls = {}
    for a, t in c.execute("select caller, callee from calls"):
        if t in names:
            calls.setdefault(a, set()).add(names[t])
    return entries, names, sizes, cs, calls


def jac(a, b):
    return len(a & b) / len(a | b) if a | b else 0.0


def align(src, dst, blind=False, floor=0.9):
    """[(dst index, src index or None, basis, score)] for every destination entry."""
    se, sn, ssz, scs, scl = src
    de, dn, dsz, dcs, dcl = dst
    src_names = set(sn.values())

    def score(j, i):
        d, s = de[j], se[i]
        if not d or not s:
            return (0.3, "empty") if not d and not s else (-9, "")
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
    a = ap.parse_args()
    src, dst = load(a.src, a.src_table), load(a.dst, a.dst_table)
    rows = align(src, dst, a.blind)
    lines = ["dst_index\tdst_handler\tdst_name\tsrc_index\tsrc_handler\tsrc_name\tbasis\tscore"]
    for j, i, why, sc in rows:
        d = dst[0][j]
        s = src[0][i] if i is not None else 0
        lines.append("%d\t%08X\t%s\t%s\t%s\t%s\t%s\t%.2f" % (
            j, d, dst[1].get(d, ""), "" if i is None else i, "%08X" % s if s else "", src[1].get(s, ""), why, sc))
    if a.out:
        with open(a.out, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines) + "\n")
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
