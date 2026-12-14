"""Write a game's states.toml and ai.toml from its handler tables lined up with an earlier-analysed game's.

    py tools/sym/table_symbols.py --game vpw2 [--md FILE.md]

Runs align_tables.py's alignment for the state table and the AI mode table (CONFIG below), then
names every handler under the game's own numbers: `state_XX_<suffix>` / `ai_mode_N_<suffix>`, where
XX / N is the first entry that uses the handler and the suffix is the source game's handler name
without its number. A handler nothing lines up with gets the bare number. The description says
which entries use the handler, which source entry each lines up with, and on what basis:

- `name`: the two functions were already paired by the match_*.py tools (status as that pairing's),
- `like`: by similarity inside the order-keeping alignment only (status `guess`).

The source function is named in brackets in the description, which is what match_calls.py reads as
a seed. Run merge_carry.py again afterwards so from_<src>.toml gives these handlers up. --md also
writes a per-entry table for the docs.

Handlers that have been read from the game's own code are listed by hand in the game's
handlers_read.toml (CONFIG `read`); what it says replaces the line-up for those handlers.
"""
import argparse
import os
import re
import sys
import tomllib

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import align_tables  # noqa: E402
import pairs  # noqa: E402
import symdb  # noqa: E402

CONFIG = {
    "vpw2": dict(
        src="nomercy", title="Virtual Pro Wrestling 2", src_title="No Mercy",
        states=("0x80152130:179", "0x80144CF0:211"), modes=("0x80152E20:136", "0x80145A10:145"),
        read="_re_docs/individual_games/virtual_pro_wrestling_2/handlers_read.toml",
        ctx="WrestlerCtx",
    ),
    # Revenge's handlers take no argument (they read g_cur_wrestler); their World Tour line-up, which named
    # them before, is kept in the description from `earlier`.
    "revenge": dict(
        src="nomercy", title="Revenge", src_title="No Mercy",
        states=("0x800E2FF0:146", "0x80144CF0:211"), modes=("0x800E3660:62", "0x80145A10:145"),
        read=None, ctx=None, floor=0.7,  # two games apart: align_tables.py --blind recovers 15 of 19 at 0.7, 11 at 0.9
        earlier=("_re_docs/individual_games/wcw_revenge/handlers_wt.toml", "World Tour"),
    ),
    # WrestleMania 2000's handlers take no argument either (they read the context globals at 0x801588F0 that
    # wrestler_update fills); No Mercy is the next game, so the tables are one game apart, as VPW2's.
    "wm2000": dict(
        src="nomercy", title="WrestleMania 2000", src_title="No Mercy",
        states=("0x8014CD00:189", "0x80144CF0:211"), modes=("0x8014D960:125", "0x80145A10:145"),
        read=None, ctx=None, floor=0.7,  # set from align_tables.py --blind (decomp_plan.md)
    ),
}


def q(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def enum_names(game, fn, key):
    p = os.path.join(symdb.symbols_dir(game), fn)
    if not os.path.exists(p):
        return {}
    with open(p, "rb") as f:
        return {int(k, 0): v for k, v in tomllib.load(f).get(key, {}).items()}


def carried(game, src):
    """{addr: (name, status, method)} from from_<src>.toml, whether or not it still lists the handlers."""
    p = os.path.join(symdb.symbols_dir(game), "from_%s.toml" % src)
    out = {}
    if os.path.exists(p):
        with open(p, "rb") as f:
            for e in tomllib.load(f).get("func", []):
                m = re.search(r"matched by (.+?)\. ", e.get("desc", ""))
                out[e["addr"]] = (e["name"], e.get("status", "guess"), m.group(1) if m else "")
    return out


def read_notes(cfg, kind):
    """{first entry: note} from the game's handlers_read.toml: handlers read from this game's own code."""
    if not cfg.get("read"):
        return {}
    p = os.path.join(REPO, cfg["read"])
    if not os.path.exists(p):
        return {}
    with open(p, "rb") as f:
        return {int(k, 0): v for k, v in tomllib.load(f).get(kind, {}).items()}


def build(game, kind, cfg, prior):
    """Returns (toml text, rows for the docs table)."""
    notes = read_notes(cfg, kind)
    earlier = {}  # handler -> (game, entry) from the file of an earlier naming (cfg "earlier")
    if cfg.get("earlier"):
        with open(os.path.join(REPO, cfg["earlier"][0]), "rb") as f:
            earlier = {e["addr"]: (cfg["earlier"][1], e) for e in tomllib.load(f).get(kind, [])}
    src = cfg["src"]
    dst_t, src_t = cfg["states" if kind == "state" else "modes"]
    S, D = align_tables.load(src, src_t), align_tables.load(game, dst_t)
    # the handlers go by their carried-over names here, not by the names an earlier run of this script gave them
    for h in D[0]:
        D[1].pop(h, None)
    for a, (nm, _, _) in prior.items():
        D[1][a] = nm
    rows = align_tables.align(S, D, floor=cfg.get("floor", 0.9))
    se, sn = S[0], S[1]
    de = D[0]
    names = enum_names(src, "state_enum.toml" if kind == "state" else "ai_mode_enum.toml", "states" if kind == "state" else "modes")
    num = (lambda i: "0x%02X" % i) if kind == "state" else (lambda i: "%d" % i)
    pre = re.compile(r"^state_[0-9A-Fa-f]{2}_?" if kind == "state" else r"^ai_mode_\d+_?")
    by_handler = {}
    for j, i, why, sc in rows:
        by_handler.setdefault(de[j], []).append((j, i, why, sc))
    out, table = [], []
    used = set()
    for h, uses in sorted(by_handler.items(), key=lambda kv: kv[1][0][0]):
        if not h:
            continue
        j0 = uses[0][0]
        # the suffix: the first use that lines up with a named source handler, else an earlier carried-over name
        suffix, status, basis = "", "guess", []
        for j, i, why, sc in uses:
            if i is not None and sn.get(se[i]):
                suffix = pre.sub("", sn[se[i]])
                break
        pr = prior.get(h) or prior.get(D[5].get(h))  # or the function a one-call handler calls
        if pr and not any(why == "name" for _, _, why, _ in uses):
            suffix = pre.sub("", pr[0]) if pre.match(pr[0]) else pr[0]
        if any(why == "name" for _, _, why, _ in uses) and pr:
            status = pr[1]
        if not suffix and earlier.get(h):  # nothing of the source lines up: the earlier name's suffix
            suffix = pre.sub("", earlier[h][1]["name"]) if pre.match(earlier[h][1]["name"]) else ""
        note = notes.get(j0)
        if note:
            suffix, status = note["suffix"], note["status"]
        base = ("state_%02X" % j0) if kind == "state" else ("ai_mode_%d" % j0)
        name = base + ("_" + suffix if suffix else "")
        while name in used:
            name += "_b"
        used.add(name)
        parts = []
        for j, i, why, sc in uses:
            if i is None:
                parts.append("%s: no %s entry lines up" % (num(j), cfg["src_title"]))
                continue
            s = se[i]
            what = "%s %s%s" % (cfg["src_title"], num(i), " " + names[i] if i in names else "")
            if why == "name":
                parts.append("%s: %s (%s), the functions paired by %s" % (num(j), what, sn.get(s, "0x%08X" % s), pr[2] if pr else "name"))
            else:
                parts.append("%s: %s (%s), by similarity %.2f in the order-keeping alignment only" % (num(j), what, sn.get(s, "0x%08X" % s), sc))
        desc = "Handler of %s %s %s. %s." % (
            cfg["title"], "state" if kind == "state" else "AI mode", ", ".join(num(j) for j, *_ in uses), "; ".join(parts))
        if pr and not any(why == "name" for _, _, why, _ in uses):
            desc += " The function itself was paired with %s's %s by %s, which the table order does not agree with." % (cfg["src_title"], pr[0], pr[2])
        desc += " Unchecked: not read from this game's code."
        old = earlier.get(h)
        if old:
            desc += " Before (named from %s, %s, %s): %s" % (old[0], old[1]["from"], old[1].get("status", ""), old[1]["desc"])
        nsrc = []
        if note:  # read from this game's code: the note replaces the line-up
            nsrc = note.get("src", [])
            nsrc = nsrc if isinstance(nsrc, list) else [nsrc]
            desc = "Handler of %s %s %s. %s" % (
                cfg["title"], "state" if kind == "state" else "AI mode", ", ".join(num(j) for j, *_ in uses), note["note"])
        out.append('\n[[func]]\naddr = 0x%08X\nname = "%s"\ndesc = %s\nstatus = "%s"\nname_basis = [%s]\n' % (
            h, name, q(desc), status, '"code", "earlier_game"' if nsrc else '"code"' if note else '"earlier_game"'))
        if kind == "state" and cfg.get("ctx"):  # every state handler is called with the context
            out.append('proto = "void %s(struct %s *ctx)"\n' % (name, cfg["ctx"]))
        if pr:  # kept so a later run still knows the pairing once from_<src>.toml has given the handler up
            out.append("src_match = [%s, %s, %s]\n" % (q(pr[0]), q(pr[1]), q(pr[2])))
        for k, (j, i, why, sc) in enumerate(uses):
            if note:
                i, why = (nsrc[k] if k < len(nsrc) else None), "read"
            table.append((j, name, i, names.get(i, "") if i is not None else "", why, sc, status if why in ("name", "read") else ("guess" if why == "like" else "")))
    table.sort()
    return "".join(out), table, rows


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", required=True, choices=sorted(CONFIG))
    ap.add_argument("--md")
    a = ap.parse_args()
    cfg = CONFIG[a.game]
    sym_dir = symdb.symbols_dir(a.game)
    prior = carried(a.game, cfg["src"])
    # handlers an earlier run took over keep their pairing: read it back from this script's own output
    for fn in ("states.toml", "ai.toml"):
        p = os.path.join(sym_dir, fn)
        if os.path.exists(p):
            with open(p, "rb") as f:
                for e in tomllib.load(f).get("func", []):
                    if e.get("src_match"):
                        prior.setdefault(e["addr"], tuple(e["src_match"]))
    md = []
    for kind, fn in (("state", "states.toml"), ("mode", "ai.toml")):
        text, table, rows = build(a.game, kind, cfg, prior)
        t = cfg["states" if kind == "state" else "modes"][0].split(":")
        head = ("# %s %s handlers, from %s (%s, %s entries), lined up with %s's table by\n"
                "# tools/sym/table_symbols.py. Numbers are this game's own. A suffix after the number is the %s\n"
                "# handler's name: unchecked, and `guess` where only the order-keeping alignment supports it.\n" % (
                    cfg["title"], "action-state" if kind == "state" else "CPU AI mode",
                    "g_state_handlers" if kind == "state" else "g_ai_modes", t[0], t[1], cfg["src_title"], cfg["src_title"]))
        with open(os.path.join(sym_dir, fn), "w", encoding="utf-8", newline="\n") as f:
            f.write(head + text)
        n = text.count("[[func]]")
        by = {}
        for _, _, why, _ in rows:
            by[why] = by.get(why, 0) + 1
        print("%s: %d handlers; entries: %s" % (fn, n, ", ".join("%s %d" % kv for kv in sorted(by.items()))))
        num = (lambda i: "0x%02X" % i) if kind == "state" else (lambda i: "%d" % i)
        md.append("\n## %s\n\n| %s | Handler | %s | Basis |\n|---|---|---|---|\n" % (
            "States" if kind == "state" else "AI modes", "State" if kind == "state" else "Mode", cfg["src_title"]))
        for j, name, i, en, why, sc, st in table:
            md.append("| %s | `%s` | %s | %s |\n" % (
                num(j), name, "" if i is None else ("%s %s" % (num(i), en)).strip(),
                {"name": "functions paired (%s)" % st, "like": "alignment, %.2f" % sc, "read": "read from code (%s)" % st, "-": "", "empty": "empty"}.get(why, why)))
    if a.md:
        with open(a.md, "w", encoding="utf-8", newline="\n") as f:
            f.write("".join(md))
    pairs.update_files(a.game)  # the structured `pair` field, from the descriptions just written


if __name__ == "__main__":
    main()
