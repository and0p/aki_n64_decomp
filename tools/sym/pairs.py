"""Cross-game pairings of symbol entries: read them from the prose, write them as a `pair` field.

    py tools/sym/pairs.py [--game G] [--check]

A function paired with another game's carries that pairing in its `desc` ("As No Mercy NAME (0x...),
matched by METHOD", "Matches World Tour NAME (0x...), call-graph score S", "[Paired with Revenge NAME
(0x...) by METHOD, STATUS]", the state / AI-mode table line-up of table_symbols.py, `src_match`). This
script reads those claims and writes them beside the description as a structured field:

    pair = { game = "nomercy", addr = 0x800004D0, method = "constants (score 0.67)", status = "guess" }
    pair = [{ game = "nomercy", ... }, { game = "worldtour", ... }]      # more than one pairing

Two more sources fill in what the prose lost when a description was rewritten by hand:
- the decompilation: a `// <Game>: NAME (0x...)` line in the comment block a `// N64 0x...` tag opens, for
  the game the tree is decompiled from (method "decompiled against it (FILE)", status likely). A line that goes
  on "Not the same function" turns the pairing it contradicts into status "rejected";
- an entry of from_<src>.toml whose desc no longer says how it was matched: the source function of the
  same name (the file holds functions named after their <src> match).

The first pairing found for a (game, addr) wins, in the order above.

`desc` is never changed. Run with no --check it (re)writes the `pair` line of every [[func]] entry from
its prose, so it is safe to run again after merge_carry.py or table_symbols.py rewrite a file (both call
it at the end). --check only reports entries whose `pair` line is missing or differs (exit 1).

Only the entry's own claims are taken: text after "<Game>: " (the source game's quoted description) or
"Before ...: " (the entry's old description) belongs to another entry and is skipped, except a trailing
"[Paired with ...]" note against the game this one is paired by merge_carry.py (World Tour -> Revenge,
Revenge -> No Mercy), which merge_carry.py appends at the very end. Lower-case "as No Mercy's x" is a
comparison, not a pairing, and is not read.
"""
import argparse
import os
import re
import sys
import tomllib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import games  # noqa: E402
import symdb  # noqa: E402

ORDER = ("worldtour", "revenge", "wm2000", "nomercy", "vpw2")  # release order
TITLES = {"World Tour": "worldtour", "Revenge": "revenge", "WrestleMania 2000": "wm2000", "No Mercy": "nomercy",
          "Virtual Pro Wrestling 2": "vpw2", "VPW2": "vpw2"}
T = "(World Tour|Revenge|WrestleMania 2000|No Mercy|Virtual Pro Wrestling 2|VPW2)"
A = r"(0x[0-9A-Fa-f]{1,8})"
STATUSES = ("confirmed", "likely", "guess")
# the game whose "[Paired with ...]" note merge_carry.py appends to this game's own entries
NOTE_SRC = {"worldtour": "revenge", "revenge": "nomercy"}

NESTED = re.compile(r"(?:^|(?<=[\s.)\]]))(?:%s|Before(?: \([^)]*\))?(?: \S+ \([^)]*\))?): " % T)
RE_AS = re.compile(r"\bAs %s(?:'s)? (\w+) \(%s\)(?:, (?:matched|paired) by (.+?))?(?=\.\s|\.$|:|;|$)" % (T, A))
RE_AS_NAME = re.compile(r"\bAs %s(?:'s)? ([a-z]\w*_\w+)\b(?! \()" % T)
RE_MATCHES = re.compile(r"\bMatches %s (\w+) \(%s\), call-graph score ([0-9]+(?:\.[0-9]+)?)" % (T, A))
RE_SAME = re.compile(r"\bSame as %s (\w+) \(%s\)" % (T, A))
RE_NOTE = re.compile(r"\[Paired with %s (\w+) \(%s\) by ([^\]]*), (confirmed|likely|guess)(?:; ([^\]]*))?\]" % (T, A))
NUM = r"(?:0x[0-9A-F]{2}|\d+)"
RE_TABLE = re.compile(r"(%s): %s (%s)(?: (\w+))? \((\w+)\), (?:the functions paired by (.+?)|by similarity ([0-9.]+) in the "
                      r"order-keeping alignment only)(?=; %s: |\.\s|\.$|$)" % (NUM, T, NUM, NUM))


def q(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def fmt_one(p):
    return '{ game = %s, addr = 0x%08X, method = %s, status = %s }' % (q(p["game"]), p["addr"], q(p["method"]), q(p["status"]))


def pair_line(pairs):
    """The TOML line for a list of pairings ("" when there are none)."""
    if not pairs:
        return ""
    if len(pairs) == 1:
        return "pair = " + fmt_one(pairs[0])
    return "pair = [" + ", ".join(fmt_one(p) for p in pairs) + "]"


def toml_value(v):
    """Any value an entry can hold, as TOML (for scripts that copy entries key by key)."""
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, int):
        return "0x%08X" % v if v >= 0x10000 else str(v)
    if isinstance(v, float):
        return repr(v)
    if isinstance(v, str):
        return q(v)
    if isinstance(v, dict):
        return "{ " + ", ".join("%s = %s" % (k, toml_value(x)) for k, x in v.items()) + " }"
    return "[" + ", ".join(toml_value(x) for x in v) + "]"


def pairs_of(e):
    """The `pair` field of an entry as a list (empty when it has none)."""
    p = e.get("pair")
    if p is None:
        return []
    return [p] if isinstance(p, dict) else list(p)


class Names:
    """name -> addr per game (functions and data), loaded once."""

    def __init__(self):
        self.syms = {g: symdb.Symbols(g) for g in ORDER}
        self.func = {g: {e["name"]: e["addr"] for e in s.funcs} for g, s in self.syms.items()}
        self.data = {g: {e["name"]: e["addr"] for e in s.data} for g, s in self.syms.items()}

    def addr(self, game, name, kind="func", hint=0):
        if hint:
            return hint
        return (self.func if kind == "func" else self.data)[game].get(name, 0)


RE_TAG = re.compile(r"^\s*// N64 (0x[0-9A-Fa-f]{8})")
RE_COUNTER = re.compile(r"^\s*// %s: (\w+) \((0x[0-9A-Fa-f]{8})\)(.*)" % T)
OTHER_OVERLAY = re.compile(r"^nm_ovl[a-d]_")  # No Mercy's menu-side overlays share the match overlay's addresses


def decomp_tags(game):
    """addr -> [{file, line, counterparts: [(game, name, addr, rejected)]}] from the `// N64 0x...` tags of
    src/<tree>, with the `// <Game>: NAME (0x...)` lines of the comment block each tag opens. Files of No
    Mercy's other overlays (nm_ovla_*, nm_ovlc_*) are left out: their addresses are not the match overlay's."""
    d = os.path.join(symdb.REPO, games.src_dir(game))
    out = {}
    if not os.path.isdir(d):
        return out
    for fn in sorted(os.listdir(d)):
        if not fn.endswith((".cpp", ".h")) or OTHER_OVERLAY.match(fn):
            continue
        rel = "%s/%s" % (games.src_dir(game), fn)
        cur = None
        with open(os.path.join(d, fn), encoding="utf-8", errors="replace") as f:
            for n, line in enumerate(f, 1):
                m = RE_TAG.match(line)
                if m:
                    cur = dict(file=rel, line=n, counterparts=[])
                    out.setdefault(int(m.group(1), 16), []).append(cur)
                    continue
                if cur is None:
                    continue
                if not line.lstrip().startswith("//"):
                    cur = None
                    continue
                m = RE_COUNTER.match(line)
                if m:
                    rejected = "not the same function" in m.group(4).lower()
                    cur["counterparts"].append((TITLES[m.group(1)], m.group(2), int(m.group(3), 16), rejected))
    return out


def prose_pairs(game, e, names, kind="func", tags=None, file=""):
    """The pairings an entry's own prose (and `src_match`) states, strongest first, one per (game, addr)."""
    desc = e.get("desc", "")
    m = NESTED.search(desc)
    own = desc[:m.start()] if m else desc
    out = []

    def add(title_or_game, name, addr, method, status):
        g = TITLES.get(title_or_game, title_or_game)
        if g == game or g not in ORDER:
            return
        a = names.addr(g, name, kind, int(addr, 16) if isinstance(addr, str) else addr)
        if not a:
            return
        out.append(dict(game=g, addr=a, method=method.strip().rstrip("."), status=status))

    st = e.get("status", "guess")
    for mm in RE_AS.finditer(own):
        add(mm.group(1), mm.group(2), mm.group(3), mm.group(4) or "named in the description", st)
    for mm in RE_AS_NAME.finditer(own):  # "As No Mercy's input_weapon_grab without ...": by name only
        add(mm.group(1), mm.group(2), 0, "named in the description", st)
    for mm in RE_MATCHES.finditer(own):
        add(mm.group(1), mm.group(2), mm.group(3), "call graph (score %s)" % mm.group(4), st)
    for mm in RE_SAME.finditer(own):
        add(mm.group(1), mm.group(2), mm.group(3), "named in the description", st)
    for mm in RE_NOTE.finditer(desc):
        g = TITLES[mm.group(1)]
        trailing = not desc[mm.end():].strip() or desc[mm.end():].lstrip().startswith("[Paired with")
        if mm.start() < len(own) or (trailing and NOTE_SRC.get(game) == g):
            method = mm.group(4) + ("; " + mm.group(6) if mm.group(6) else "")
            add(g, mm.group(2), mm.group(3), method, mm.group(5))
    for mm in RE_TABLE.finditer(own):
        what = "state" if mm.group(1).startswith("0x") else "AI mode"
        hname, by, sim = mm.group(5), mm.group(6), mm.group(7)
        a = int(hname, 16) if hname.startswith("0x") else 0
        if by:
            add(mm.group(2), hname, a, "%s table line-up, the functions paired by %s" % (what, by), st)
        else:
            add(mm.group(2), hname, a, "%s table line-up, similarity %s" % (what, sim), "guess")
    sm = e.get("src_match")
    if sm and game in ("revenge", "wm2000", "vpw2"):  # table_symbols.py: [source name, status, method]; source is No Mercy
        add("nomercy", sm[0], 0, "table line-up, the functions paired by %s" % sm[2], sm[1])
    # the decomp's header names the counterpart it was decompiled against (only the game the tree is decompiled from;
    # other games' lines there are carried over from that game's header)
    rejected = {}
    for t in (tags or {}).get(e["addr"], []) if kind == "func" else []:
        for g, n, a, rej in t["counterparts"]:
            if g != games.derived_from(game):
                continue
            where = "%s:%d" % (t["file"], t["line"])
            if rej:
                rejected[(g, a)] = where
            else:
                add(g, n, a, "decompiled against it (%s)" % t["file"], "likely")
    # an entry of from_<src>.toml whose description was rewritten since: named after the source function
    mm = re.match(r"from_(\w+)$", file)
    if mm and mm.group(1) in ORDER and e["name"] in names.func[mm.group(1)] and kind == "func":
        add(mm.group(1), e["name"], 0, "same name, in %s.toml (the description no longer says how it was matched)" % file, st)
    seen, res = set(), []
    for p in out:
        k = (p["game"], p["addr"])
        if k in seen:
            continue
        seen.add(k)
        if k in rejected:
            p = dict(p, status="rejected", method=p["method"] + "; the decomp says it is not the same function (%s)" % rejected[k].rsplit(":", 1)[0])
        res.append(p)
    return res


def update_files(game, names=None, check=False):
    """(Re)write the `pair` line of every [[func]] entry of a game's symbol files. Returns
    (entries with a pair, files changed, entries whose line differs)."""
    names = names or Names()
    tags = decomp_tags(game)
    d = symdb.symbols_dir(game)
    n_pair, changed, stale = 0, [], []
    for fn in sorted(os.listdir(d)):
        if not fn.endswith(".toml"):
            continue
        path = os.path.join(d, fn)
        with open(path, encoding="utf-8", newline="") as f:
            text = f.read()
        doc = tomllib.loads(text)
        want = {}
        for e in doc.get("func", []):
            want[e["addr"]] = pair_line(prose_pairs(game, e, names, tags=tags, file=fn[:-5]))
        eol = "\r\n" if "\r\n" in text else "\n"
        lines = text.replace("\r\n", "\n").split("\n")  # a file edited by several tools can mix line endings
        out, i = [], 0
        while i < len(lines):
            if lines[i].strip() != "[[func]]":
                out.append(lines[i])
                i += 1
                continue
            j = i + 1
            while j < len(lines) and lines[j].strip() and not lines[j].startswith("[["):
                j += 1
            block = lines[i:j]
            addr = None
            for b in block:
                mm = re.match(r"addr\s*=\s*(0x[0-9A-Fa-f]+|\d+)", b)
                if mm:
                    addr = int(mm.group(1), 0)
            line = want.get(addr, "")
            old = [b for b in block if re.match(r"pair\s*=", b)]
            if (old[0] if old else "") != line:
                stale.append((fn, addr))
            new = [b for b in block if not re.match(r"pair\s*=", b)]
            if line:
                n_pair += 1
                at = next((k + 1 for k, b in enumerate(new) if b.startswith("status =")), None)
                if at is None:
                    at = next((k + 1 for k, b in enumerate(new) if b.startswith("desc =")), len(new))
                new.insert(at, line)
            out += new
            i = j
        new_text = eol.join(out)
        if new_text != text and not check:
            try:
                tomllib.loads(new_text)
            except Exception as ex:
                m = re.search(r"line (\d+)", str(ex))
                ln = int(m.group(1)) if m else 0
                raise SystemExit("%s: %s\n%s" % (fn, ex, "\n".join(new_text.splitlines()[max(0, ln - 3):ln])))
            after = {e["addr"]: e for e in tomllib.loads(new_text).get("func", [])}
            for e in doc.get("func", []):  # nothing but the pair field may change
                a = dict(after[e["addr"]])
                a.pop("pair", None)
                b = dict(e)
                b.pop("pair", None)
                assert a == b, (fn, hex(e["addr"]))
            with open(path, "w", encoding="utf-8", newline="") as f:
                f.write(new_text)
            changed.append(fn)
    return n_pair, changed, stale


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", choices=ORDER, action="append")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    names = Names()
    bad = 0
    for g in a.game or ORDER:
        n, changed, stale = update_files(g, names, a.check)
        if a.check:
            bad += len(stale)
            for fn, addr in stale[:20]:
                print("%s/%s 0x%08X: pair line missing or out of date" % (g, fn, addr or 0))
        print("%s: %d entries with a pair%s" % (g, n, ("; rewrote " + ", ".join(changed)) if changed else ""))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
