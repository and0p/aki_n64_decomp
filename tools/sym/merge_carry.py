"""Merge name matches between any two games into _re_docs/symbols/<dst>/from_<src>.toml.

    py tools/sym/merge_carry.py --src nomercy --dst vpw2 GAMES.toml CONSTS.tsv [CALLS.tsv ...]
    py tools/sym/merge_carry.py --src nomercy --dst revenge --back-refs --resolve --report R.tsv GAMES.toml ...

The general form of merge_matches.py (which is fixed to Revenge -> No Mercy). Inputs are the outputs
of match_games.py (--out FILE.toml), match_consts.py and match_calls.py (--out FILE.tsv), all run
with the same --src / --dst. A pair is dropped when its address or name is claimed by another pair,
is already named in another symbol file of the destination, or when the source name carries a
source address (func_800XXXXX and the like). Prototypes are carried only for identical machine
code, and only when they use basic types. Re-run match_calls.py after each merge (sym.py re-indexes first) until it finds nothing new.

--back-refs also takes the pairs the source's own descriptions name ("As Revenge heap_alloc
(0x80000854)": an earlier match the other way); a pair found both ways counts as stronger.

--resolve is for a destination that already has names from another game (Revenge's from World Tour).
A pair whose destination is already named elsewhere is not dropped but weighed:

- same name: the entry stays where it is, and its description gets "[Paired with <src> NAME (0x...) by ...]";
- different name: the stronger evidence keeps the name. Strength: identical code 3, a `likely` pair 2, a
  `guess` 1, +0.5 when found both ways; an existing entry by its status (confirmed 3, likely 2, guess 1),
  +0.5 when it was read from this game's own code (any file but from_*.toml and --carried). The pair
  wins ties against names carried from a third game. When the pair wins, the entry moves here under
  the source's name, with `was = "old name"`, `was_file` and the old description after "Before:"; when
  it loses, the existing entry gets the bracketed note with "name kept".
- the source name is already the name of another destination function: the two disagree about which
  function it is; reported, nothing changes.

Entries in --owned files (states.toml, ai.toml: table_symbols.py writes them and keeps the pairing) are
never weighed: a pair on them is dropped, as without --resolve.

--report writes one line per pair whose destination was already named, with what was decided.

For a destination that is the earlier game (World Tour from Revenge, 2026-12-10):

--prior TSV takes the earlier destination -> source match read back by prior_pairs.py (the source was named from
the destination; its descriptions and their git history record which function); like --back-refs, a pair found
both ways counts as stronger. --tables TSV takes the handler-table line-up (align_tables.py --paired --pairs-out).
--annotate FILES: entries whose name is never replaced (World Tour's own states.toml / ai.toml, numbered by its
own tables); a pair on them is weighed and noted but the name stays. A source name with a state or AI-mode
number (state_1E_..., ai_mode_12_...) never replaces an existing name either: the number is the source game's.
"""
import argparse
import os
import re
import sqlite3
import sys
import tomllib

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(REPO, "tools", "sym"))
import pairs  # noqa: E402
import symdb  # noqa: E402
from games import title as game_title  # noqa: E402

ADDR_NAME = re.compile(r"_8[0-9A-Fa-f]{7}$|^sub_")
STRENGTH = {"confirmed": 3.0, "likely": 2.0, "guess": 1.0}
NUMBERED = re.compile(r"^(state_[0-9A-Fa-f]{2}|ai_mode_\d+)(_|$)")


def q(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def blocks(text):
    """(head, [entry text]) split at the [[...]] lines."""
    parts = re.split(r"(?m)^(?=\[\[)", text)
    return parts[0], parts[1:]


def block_addr(b):
    m = re.search(r"(?m)^addr\s*=\s*(0x[0-9A-Fa-f]+)", b)
    return int(m.group(1), 16) if m and b.startswith("[[func]]") else None


class Files:
    """The destination's other symbol files, edited entry by entry (text kept as written)."""

    def __init__(self, sym_dir, skip):
        self.dir, self.text, self.dirty = sym_dir, {}, set()
        for fn in sorted(os.listdir(sym_dir)):
            if fn.endswith(".toml") and fn != skip:
                self.text[fn] = open(os.path.join(sym_dir, fn), encoding="utf-8").read()

    def entries(self):
        out = {}
        for fn, t in self.text.items():
            for f in tomllib.loads(t).get("func", []):
                out[f["addr"]] = dict(f, file=fn)
        return out

    def edit(self, fn, addr, fix):
        """fix(entry text) -> new text, or "" to remove the entry."""
        head, bl = blocks(self.text[fn])
        bl = [fix(b) if block_addr(b) == addr else b for b in bl]
        self.text[fn] = head + "".join(bl)
        self.dirty.add(fn)

    def save(self):
        for fn in sorted(self.dirty):
            tomllib.loads(self.text[fn])
            with open(os.path.join(self.dir, fn), "w", encoding="utf-8", newline="\n") as f:
                f.write(self.text[fn])


def set_desc(b, desc):
    return re.sub(r"(?m)^desc\s*=.*$", lambda _: "desc = " + q(desc), b, count=1)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", required=True)
    ap.add_argument("--dst", required=True)
    ap.add_argument("--back-refs", action="store_true", help="also take the pairs the source's descriptions name")
    ap.add_argument("--resolve", action="store_true", help="weigh pairs against names the destination already has")
    ap.add_argument("--carried", nargs="*", default=[], help="files besides from_*.toml whose names came from another game")
    ap.add_argument("--owned", nargs="*", default=["states.toml", "ai.toml"],
                    help="files whose entries are not weighed or annotated (table_symbols.py writes them)")
    ap.add_argument("--report", help="TSV of the pairs whose destination was already named")
    ap.add_argument("--prior", help="prior_pairs.py output: the earlier destination -> source match")
    ap.add_argument("--tables", help="align_tables.py --pairs-out output: the handler-table line-up")
    ap.add_argument("--annotate", nargs="*", default=[], help="files whose names are weighed and noted but never replaced")
    ap.add_argument("games")
    ap.add_argument("tsv", nargs="*", help="match_consts.py output first, then match_calls.py outputs")
    a = ap.parse_args()
    title, dtitle = game_title(a.src), game_title(a.dst)
    out_name = "from_%s.toml" % a.src
    con = sqlite3.connect(os.path.join(REPO, "_tools", "sym", a.src + ".sqlite"))
    sdesc = {n: (ad, d or "", p or "", st) for ad, n, d, p, st in
             con.execute("select addr,name,desc,proto,status from func where documented=1")}
    sym_dir = symdb.symbols_dir(a.dst)
    files = Files(sym_dir, out_name)  # read directly: symdb refuses to load while the output file still clashes
    own = files.entries()
    own_names = {e["name"]: d for d, e in own.items()}
    prior = {}  # entries an earlier --resolve run took over
    out_path = os.path.join(sym_dir, out_name)
    if os.path.exists(out_path):
        with open(out_path, "rb") as fp:
            prior = {f["addr"]: f for f in tomllib.load(fp).get("func", []) if f.get("was")}
    cands = []  # (dst, name, method, status, exact)
    with open(a.games, "rb") as fp:
        for f in tomllib.load(fp).get("func", []):
            cands.append((f["addr"], f["name"], "identical machine code", "likely", True))
    for k, p in enumerate(a.tsv):
        lines = open(p, encoding="utf-8").read().splitlines()
        for line in lines[1:] if lines and lines[0].startswith("name\t") else lines:
            parts = line.split("\t")
            if len(parts) < 3:
                continue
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
    both = set()

    def read_tsv(path):
        lines = open(path, encoding="utf-8").read().splitlines()
        return [l.split("\t") for l in lines[1:] if l.strip()]

    if a.prior:
        fwd = {(c[0], c[1]) for c in cands}
        for n, _, d, st, basis in read_tsv(a.prior):
            d = int(d, 16)
            if (d, n) in fwd:
                both.add((d, n))
            else:
                cands.append((d, n, "the earlier %s -> %s match (%s)" % (dtitle, title, basis),
                              "likely" if st in ("likely", "confirmed") else "guess", False))
    if a.tables:  # after the others: a line-up on already paired handlers adds nothing new
        for n, _, d, st, basis in read_tsv(a.tables):
            cands.append((int(d, 16), n, "the state / AI-mode table line-up (%s)" % basis, st, False))
    if a.back_refs:
        dfuncs = {ad for (ad,) in sqlite3.connect(os.path.join(REPO, "_tools", "sym", a.dst + ".sqlite")).execute(
            "select addr from func")}
        fwd = {(c[0], c[1]) for c in cands}
        pat = re.compile(r"\b%s (\w+) \((0x8[0-9A-Fa-f]{7})\)" % re.escape(dtitle))
        for n, (_, sd, _, st) in sdesc.items():
            for m in pat.finditer(sd):
                d = int(m.group(2), 16)
                if d in dfuncs:
                    if (d, n) in fwd:
                        both.add((d, n))
                    else:
                        cands.append((d, n, "the earlier %s -> %s match (named in %s's description)" % (dtitle, title, title),
                                      "guess" if st == "guess" else "likely", False))  # the status is of the name, not the pair
    cands = [c for c in cands if not ADDR_NAME.search(c[1])]
    by_dst, by_name = {}, {}
    for d, n, *_ in cands:
        by_dst.setdefault(d, set()).add(n)
        by_name.setdefault(n, set()).add(d)
    out, seen, dropped, report = [], set(), 0, []
    counts = dict(agree=0, renamed=0, kept=0, clash=0)

    def pair_strength(d, n, st, exact):
        return (3.0 if exact else STRENGTH.get(st, 1.0)) + (0.5 if (d, n) in both else 0.0)

    def own_strength(e):
        carried = e["file"].startswith("from_") or e["file"] in a.carried
        return STRENGTH.get(e.get("status"), 1.0) + (0.0 if carried else 0.5), carried

    def method(d, n, how):
        return how + (", and the earlier %s -> %s match" % (dtitle, title) if (d, n) in both else "")

    def note(d, n, how, st, extra):
        sa = sdesc.get(n, (0,))[0]
        return " [Paired with %s %s (0x%08X) by %s, %s%s]" % (title, n, sa, method(d, n, how), st, extra)

    unclean = re.compile(r" \[Paired with %s [^\]]*\]" % re.escape(title))
    for d, n, how, st, exact in cands:
        if (d, n) in seen:
            continue
        seen.add((d, n))
        if len(by_dst[d]) > 1 or len(by_name[n]) > 1:
            dropped += 1
            continue
        e = own.get(d)
        if e and e["file"] in a.owned and e["file"] not in a.annotate:  # written by another script that keeps the pairing itself
            dropped += 1
            continue
        if not a.resolve:
            if e or n in own_names:
                dropped += 1
                continue
            out.append((d, n, how, st, exact, None))
            continue
        if e and e["name"] == n:
            counts["agree"] += 1
            files.edit(e["file"], d, lambda b, e=e: set_desc(b, unclean.sub("", e.get("desc", "")) + note(d, n, how, st, "")))
            report.append((d, e["name"], e["file"], e.get("status", ""), n, method(d, n, how), st, "same name"))
            continue
        if n in own_names and own_names[n] != d:
            counts["clash"] += 1
            o = own[own_names[n]]
            report.append((d, e["name"] if e else "", e["file"] if e else "", e.get("status", "") if e else "", n,
                           method(d, n, how), st, "clash: the name is 0x%08X's (%s, %s)" % (own_names[n], o["file"], o.get("status"))))
            continue
        if not e:
            p = prior.get(d)
            if p and p["name"] == n:  # taken over by an earlier run: keep what it had been
                m = re.search(r" Before: \S+ \([^)]*\): (.*)$", p.get("desc", ""))
                e = dict(name=p["was"], file=p.get("was_file", ""), status=p.get("was_status", ""), desc=m.group(1) if m else "")
                counts["renamed"] += 1
                report.append((d, e["name"], e["file"], e["status"], n, method(d, n, how), st, "renamed (earlier run)"))
            out.append((d, n, how, st, exact, e))
            continue
        ps = pair_strength(d, n, st, exact)
        os_, carried = own_strength(e)
        fixed = e["file"] in a.annotate or NUMBERED.match(n)
        if not fixed and (ps > os_ or (ps == os_ and carried)):
            counts["renamed"] += 1
            out.append((d, n, how, st, exact, e))
            files.edit(e["file"], d, lambda b: "")
            own_names.pop(e["name"], None)
            report.append((d, e["name"], e["file"], e.get("status", ""), n, method(d, n, how), st, "renamed (%.1f over %.1f)" % (ps, os_)))
        else:
            counts["kept"] += 1
            files.edit(e["file"], d, lambda b, e=e: set_desc(b, unclean.sub("", e.get("desc", "")) + note(
                d, n, how, st, "; name kept" + ("" if fixed else ": %.1f against %.1f" % (ps, os_)))))
            report.append((d, e["name"], e["file"], e.get("status", ""), n, method(d, n, how), st,
                           "kept (%s)" % ("never replaced" if fixed else "%.1f against %.1f" % (os_, ps))))
    done = {x[0] for x in out}
    for d, f in prior.items():  # an earlier take-over this run no longer makes: keep it as it was
        if d not in done and d not in own:
            out.append((d, f["name"], None, f.get("status", "guess"), False, f))
            print("kept from the earlier run: 0x%08X %s" % (d, f["name"]))
    out.sort(key=lambda x: x[0])
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("# %s functions named after their %s match (tools/sym/match_games.py, match_consts.py,\n"
                "# match_calls.py, --src %s --dst %s; merged by merge_carry.py). The first method that found a pair is\n"
                "# named in desc. Everything after \"%s:\" in a desc is the source game's description: its addresses,\n"
                "# offsets and state / mode numbers are %s's. `guess` entries are unchecked; when one is checked,\n"
                "# move it to its subsystem file.\n" % (dtitle, title, a.src, a.dst, title, title))
        if a.resolve:
            f.write("# `was` is the name the function had before (from another game; `was_file`), and the text after\n"
                    "# \"Before:\" its description then.\n")
        for d, n, how, st, exact, e in out:
            if how is None:  # carried over unchanged
                old = {k: v for k, v in e.items() if k not in ("addr", "name")}
                f.write('\n[[func]]\naddr = 0x%08X\nname = "%s"\n' % (d, n))
                for k, v in old.items():
                    f.write("%s = %s\n" % (k, pairs.toml_value(v)))  # `pair` holds tables
                continue
            sa, sd, sp, _ = sdesc.get(n, (0, "", "", ""))
            desc = "As %s %s (0x%08X), matched by %s. %s: %s" % (title, n, sa, method(d, n, how), title, sd)
            if e:
                desc += " Before: %s (%s, %s): %s" % (e["name"], e["file"], e.get("status", ""), unclean.sub("", e.get("desc", "")))
            f.write('\n[[func]]\naddr = 0x%08X\nname = "%s"\n' % (d, n))
            if exact and sp and not re.search(r"\b[A-Z]\w*", sp):  # struct types may not exist in the destination's types.h
                f.write("proto = %s\n" % q(sp))
            f.write('desc = %s\nstatus = "%s"\nname_basis = ["earlier_game"]\n' % (q(desc), st))
            if e:
                f.write('was = %s\nwas_file = %s\nwas_status = %s\n' % (q(e["name"]), q(e["file"]), q(e.get("status", ""))))
    files.save()
    pairs.update_files(a.dst)  # the structured `pair` field, from the descriptions just written
    print("written", len(out), "dropped (conflicts, already named, or address names)", dropped)
    if a.resolve:
        print("already named: same name %(agree)d, renamed to the %(src)s name %(renamed)d, name kept %(kept)d, "
              "name belongs to another function %(clash)d" % dict(counts, src=title))
    if a.report:
        with open(a.report, "w", encoding="utf-8", newline="\n") as f:
            f.write("dst\told_name\told_file\told_status\tsrc_name\tmethod\tstatus\tdecision\n")
            for r in sorted(report):
                f.write("0x%08X\t%s\n" % (r[0], "\t".join(map(str, r[1:]))))


if __name__ == "__main__":
    main()
