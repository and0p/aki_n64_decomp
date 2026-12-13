"""Read back an earlier cross-game match from a game's symbol files and their git history.

    py tools/sym/prior_pairs.py --game revenge --other wcw --rev a9345e7 --out _tools/wt_carry/prior.tsv

For pairing a game (--other, e.g. World Tour) with a later one (--game, e.g. Revenge) whose functions were
first named from it: every --game function whose description, now or at --rev (the commit that first
recorded the earlier match), names an --other function

  - "World Tour NAME (0x800A7EE4)"                    (match_calls.py / match_consts.py output, from_<other>.toml)
  - "World Tour state 0x09 (...)" / "World Tour mode 12"  (the handler-table line-ups), read through --other's
    state / AI-mode tables (tools/sym/games.py)

plus the handler line-up file `--handlers` (handlers_wt.toml for Revenge), and, as a weaker kind, a --game
function at --rev whose name was then an --other function's name (`same name`: a naming pass that reused
the earlier game's names). The --game function goes by its current name. A --game function that points at
two --other functions, or an --other function claimed twice, is left out.

Output TSV: name (--game's current name), src addr (--game), dst addr (--other), status, basis. Feed it to
merge_carry.py --prior (src = --game, dst = --other).
"""
import argparse
import glob
import os
import re
import sqlite3
import struct
import subprocess
import sys
import tomllib

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import symdb  # noqa: E402
from games import GAMES, title as game_title  # noqa: E402

BASE = 0x80000000


def table(game, key):
    spec = GAMES[game].get(key)
    if not spec:
        return []
    addr, n = spec.split(":")
    image = open(glob.glob(os.path.join(REPO, "_tools", "ida_" + game, "*.bin"))[0], "rb").read()
    return list(struct.unpack_from(">%dI" % int(n, 0), image, int(addr, 0) - BASE))


def entries_at(rev, sym_rel):
    """[(file, entry)] of every [[func]] / [[state]] / [[mode]] in the symbol files at a commit."""
    names = subprocess.run(["git", "ls-tree", "--name-only", rev, sym_rel + "/"], cwd=REPO, capture_output=True,
                           text=True, check=True).stdout.split()
    out = []
    for p in names:
        if not p.endswith(".toml"):
            continue
        t = subprocess.run(["git", "show", "%s:%s" % (rev, p)], cwd=REPO, capture_output=True, check=True).stdout
        d = tomllib.loads(t.decode("utf-8"))
        out += [(os.path.basename(p), e) for k in ("func", "state", "mode") for e in d.get(k, [])]
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", required=True, help="the later game, whose names came from --other")
    ap.add_argument("--other", required=True)
    ap.add_argument("--rev", required=True, help="commit at which the earlier match was first recorded")
    ap.add_argument("--handlers", help="a handler line-up file kept aside (TOML with [[state]] / [[mode]])")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    ot = game_title(a.other)
    g = sqlite3.connect(os.path.join(REPO, "_tools", "sym", a.game + ".sqlite"))
    cur = {ad: n for ad, n in g.execute("select addr, name from func")}
    o = sqlite3.connect(os.path.join(REPO, "_tools", "sym", a.other + ".sqlite"))
    ofuncs = {ad: n for ad, n in o.execute("select addr, name from func")}
    oname = {n: ad for ad, n in ofuncs.items()}
    states, modes = table(a.other, "states"), table(a.other, "modes")
    sym_rel = os.path.relpath(symdb.symbols_dir(a.game), REPO).replace("\\", "/")
    found = {}  # game addr -> {other addr: (status, basis)}

    def add(ga, oa, st, basis):
        if ga in cur and oa in ofuncs:
            found.setdefault(ga, {}).setdefault(oa, (st, basis))

    pat = re.compile(r"\b%s (\w+) \((0x8[0-9A-Fa-f]{7})\)" % re.escape(ot))
    pst = re.compile(r"\b%s state (0x[0-9A-Fa-f]+)" % re.escape(ot))
    pmo = re.compile(r"\b%s mode (\d+)" % re.escape(ot))
    old = entries_at(a.rev, sym_rel)
    now = []
    for p in glob.glob(os.path.join(symdb.symbols_dir(a.game), "*.toml")):
        with open(p, "rb") as f:
            d = tomllib.load(f)
        now += [(os.path.basename(p), e) for e in d.get("func", [])]
    if a.handlers:
        with open(os.path.join(REPO, a.handlers), "rb") as f:
            d = tomllib.load(f)
        now += [("handlers", e) for k in ("state", "mode") for e in d.get(k, [])]
    for when, ents in (("now", now), (a.rev, old)):
        for fn, e in ents:
            desc, st = e.get("desc", ""), e.get("status", "guess")
            ga = e["addr"]
            # only the description's own text: what follows "[Paired with" / "Before" is another pairing's
            for m in pat.finditer(desc):
                oa = int(m.group(2), 16)
                add(ga, oa, st, "%s named %s (%s, %s)" % (ot, m.group(1), fn, when))
            for m in pst.finditer(desc):
                k = int(m.group(1), 16)
                if k < len(states):
                    add(ga, states[k], st, "%s state 0x%02X in the table line-up (%s, %s)" % (ot, k, fn, when))
            for m in pmo.finditer(desc):
                k = int(m.group(1))
                if k < len(modes) and "probably" not in desc:
                    add(ga, modes[k], st, "%s mode %d in the table line-up (%s, %s)" % (ot, k, fn, when))
    same = 0
    for fn, e in old:
        ga = e["addr"]
        if ga not in found and e["name"] in oname and not fn.startswith(("states", "ai")):
            add(ga, oname[e["name"]], "guess", "same name at %s (%s)" % (a.rev, fn))
            same += ga in found
    claims = {}
    for ga, m in found.items():
        for oa in m:
            claims.setdefault(oa, set()).add(ga)
    rows, dropped = [], 0
    for ga, m in sorted(found.items()):
        if len(m) > 1 or len(claims[next(iter(m))]) > 1:
            dropped += 1
            continue
        oa, (st, basis) = next(iter(m.items()))
        rows.append("%s\t0x%08X\t0x%08X\t%s\t%s" % (cur[ga], ga, oa, st if st in ("likely", "confirmed") else "guess", basis))
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("name\tsrc\tdst\tstatus\tbasis\n" + "\n".join(rows) + "\n")
    print("pairs %d (of them by the same name only %d), left out (ambiguous) %d -> %s" % (len(rows), sum(
        1 for r in rows if "\tsame name" in r), dropped, a.out))


if __name__ == "__main__":
    main()
