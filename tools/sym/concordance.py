"""The cross-game concordance: one row per "same function" (state, AI mode, global) across the five games.

    py tools/sym/concordance.py            # writes _re_docs/symbols/concordance.json and CONCORDANCE.md
    py tools/sym/concordance.py --check    # exit 1 when the committed files are not what this would write
    py tools/sym/concordance.py --verify   # also checks the ROM layout against the ROMs, IDA images and recomp dumps

Functions: every [[func]] entry of every game's symbol files is a node. Its `pair` field (tools/sym/pairs.py;
read from the prose when an entry has none) links it to another game's function; pairings with status
`rejected` are not followed. The rows are the connected groups, so chains (World Tour -> Revenge -> No Mercy,
WrestleMania 2000 / VPW2 / Revenge -> No Mercy) end up in one row. A row holding two functions of one game
is marked `ambiguous` (two pairings disagree, or one function serves two). A function another game pairs
with but that has no entry of its own appears as sub_<addr>.

Each function carries its segment (main or the match overlay's id), its ROM offset (see SEGMENTS), the
symbol file and status, and where the decompilation ports it (the `// N64 0x...` tags of src/<tree>, file
and line; No Mercy's menu-side overlay files nm_ovla_* / nm_ovlc_* are left out, their addresses being
another overlay's). The row's `system` is the port's file name without the tree prefix (`strike`,
`main_text`), taken from No Mercy's port first, then VPW2, WrestleMania 2000, Revenge, World Tour.

States and AI modes: the line-ups in `_re_docs/individual_games/*/states_and_modes.md` (World Tour beside
Revenge, the others beside No Mercy), chained the same way; names come from each game's state_enum.toml /
ai_mode_enum.toml at the time of the run.

Globals: [[data]] entries linked by their prose ("As No Mercy NAME (0x...), paired by map_fields.py",
"As No Mercy's NAME (0x...):") and by an identical name with the game they were named from (World Tour from
Revenge, the others from No Mercy: the globals files say the name is that game's where the role is the
same), the latter as status `guess`.
"""
import argparse
import hashlib
import json
import os
import re

# a decomp line number in either output: "line": N in the JSON, file.cpp:N in the Markdown
NOLINE = re.compile(r"(\"line\": \d+|(?<=\.cpp):\d+|(?<=\.h):\d+)")
import sys
import tomllib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import games  # noqa: E402
import pairs  # noqa: E402
import symdb  # noqa: E402

REPO = symdb.REPO
OUT_JSON = os.path.join(REPO, "_re_docs", "symbols", "concordance.json")
OUT_MD = os.path.join(REPO, "_re_docs", "symbols", "CONCORDANCE.md")
ORDER = pairs.ORDER          # columns, in release order
HUB = ("nomercy", "vpw2", "wm2000", "revenge", "wcw")  # which game names a row first
SHORT = {"wcw": "WT", "revenge": "RV", "wm2000": "WM", "nomercy": "NM", "vpw2": "VP"}

# Where each game's code sits in the ROM. Main: the ROM header's entry point (word at 0x08) is 0x80000400 in
# all five, and IPL3 copies main there from ROM 0x1000, so ROM = addr - 0x80000400 + 0x1000 up to the end of
# main's text and data (its bss follows and has no ROM bytes). The match overlay: (vram, ROM start, ROM end)
# from the IDA build scripts (tools/ida/<game>_build_idb.py PIECES / SEGS, taken from the recomps' splat
# configs or, for VPW2, the game's own overlay table), ROM = addr - vram + ROM start below vram + (end -
# start); the bss after it has none. --verify checks these against the ROM headers, the IDA images and the
# recomps' symbol dumps.
SEGMENTS = {
    #          main: (rom end)       overlay: (id, vram, rom start, rom end, bss end)
    "wcw": dict(main_rom_end=0x0393F0, ovl=("ovl_b", 0x80090000, 0xA69570, 0xAC2970, 0x800F8AC0),
                rom="WCW vs. nWo - World Tour (USA).z64", sha1="5ad2d8359058c8bb71f08e3d3433b7a50d3bb645"),
    "revenge": dict(main_rom_end=0x03C770, ovl=("ovl_b", 0x80090000, 0x0834A0, 0x0DAC50, 0x800FAFA0),
                    rom="WCW-nWo Revenge (USA).z64", sha1="e1711a2511394b9357b5f1ac8ca5cc17bd674836",
                    recomp="WCWnWoRevengeRecomp"),
    "wm2000": dict(main_rom_end=0x04C0C0, ovl=("ovl_d", 0x800E1B90, 0x0D2720, 0x144AA0, 0x8016F170),
                   rom="WWF WrestleMania 2000 (U) (V1.2).z64", sha1="d7d1fad473fef9b61fe5f8273c975ee7c603a51b",
                   recomp="WWFWrestleMania2000Recomp"),
    "nomercy": dict(main_rom_end=0x057270, ovl=("ovl_e", 0x800D9960, 0x144BE0, 0x1BD150, 0x8016B9F0),
                    rom="WWF No Mercy (USA) (Rev A).z64", sha1="91cee3d096f4a76644d8b35b9aead6448909abd1",
                    recomp="WWFNoMercyRecomp"),
    "vpw2": dict(main_rom_end=0x04BEA0, ovl=("ovl_d", 0x800E6AF0, 0x0E11A0, 0x152DF0, 0x80175B70),
                 rom="Virtual Pro Wrestling 2 - Oudou Keishou (Japan).z64", sha1="82dd25a044689eab57ab362fe10c0da6388c217a"),
}
MAIN_VRAM, MAIN_ROM = 0x80000400, 0x1000
STATUS_RANK = {"confirmed": 3, "likely": 2, "guess": 1}


def place(game, addr):
    """(segment, ROM offset or None) of an address."""
    s = SEGMENTS[game]
    ovl, vram, r0, r1, bss = s["ovl"]
    main_end = MAIN_VRAM + s["main_rom_end"] - MAIN_ROM
    if MAIN_VRAM <= addr < main_end:
        return "main", addr - MAIN_VRAM + MAIN_ROM
    if vram <= addr < bss:
        return ovl, (addr - vram + r0 if addr < vram + (r1 - r0) else None)
    if addr < vram:
        return "main", None  # main's bss
    return "other", None


def hx(a):
    return "0x%08X" % a


class UF:
    def __init__(self):
        self.p = {}

    def find(self, x):
        self.p.setdefault(x, x)
        while self.p[x] != x:
            self.p[x] = self.p[self.p[x]]
            x = self.p[x]
        return x

    def union(self, a, b):
        self.p[self.find(a)] = self.find(b)


def groups(nodes, links):
    uf = UF()
    for n in nodes:
        uf.find(n)
    for l in links:
        uf.union(l["a"], l["b"])
    out = {}
    for n in nodes:
        out.setdefault(uf.find(n), []).append(n)
    return list(out.values())


def weakest(links):
    if not links:
        return ""
    return min((l["status"] for l in links), key=lambda s: STATUS_RANK.get(s, 0))


# ---------------------------------------------------------------- functions and globals

def build_symbols(names):
    tags = {g: pairs.decomp_tags(g) for g in ORDER}
    func_info, data_info = {}, {}
    for g in ORDER:
        for e in names.syms[g].funcs:
            func_info[(g, e["addr"])] = e
        for e in names.syms[g].data:
            data_info[(g, e["addr"])] = e

    def member(g, addr, e, kind):
        seg, rom = place(g, addr)
        m = dict(addr=hx(addr), name=e["name"] if e else "sub_%08X" % addr if kind == "func" else "D_%08X" % addr,
                 symbol_file=(e["file"] + ".toml") if e else "", status=e.get("status", "") if e else "",
                 segment=seg, rom=hx(rom) if rom is not None else None)
        if kind == "func":
            m["decomp"] = [dict(file=t["file"], line=t["line"]) for t in tags[g].get(addr, [])]
            if not m["decomp"] and e and e.get("port"):
                m["decomp"] = [dict(file=e["port"], line=None)]
        return m

    def collect(kind, info):
        links, nodes = [], set(info)
        for (g, addr), e in sorted(info.items(), key=lambda kv: (ORDER.index(kv[0][0]), kv[0][1])):
            if kind == "func":
                ps = pairs.pairs_of(e) if "pair" in e else pairs.prose_pairs(g, e, names, tags=tags[g], file=e["file"])
            else:
                ps = pairs.prose_pairs(g, e, names, kind="data")
            for p in ps:
                if p["status"] == "rejected":
                    continue
                b = (p["game"], p["addr"])
                nodes.add(b)
                links.append(dict(a=(g, addr), b=b, method=p["method"], status=p["status"]))
        if kind == "data":  # same name as in the game the globals were named from
            by_name = {}
            for (g, addr), e in info.items():
                by_name.setdefault((g, e["name"]), addr)
            have = {(l["a"], l["b"]) for l in links} | {(l["b"], l["a"]) for l in links}
            for (g, addr), e in sorted(info.items(), key=lambda kv: (ORDER.index(kv[0][0]), kv[0][1])):
                src = games.ported_from(g) if g != "nomercy" else None
                if not src or re.search(r"[0-9A-Fa-f]{8}", e["name"]):
                    continue
                b = by_name.get((src, e["name"]))
                if b is not None and ((g, addr), (src, b)) not in have:
                    links.append(dict(a=(g, addr), b=(src, b), method="same name", status="guess"))
        # one entry claiming two functions of the same game: follow the best claim only (the port's header,
        # then the stronger status, then a matcher over the table line-up or a bare file name)
        best, unfollowed = {}, []
        for l in links:
            k = (l["a"], l["b"][0])
            if k not in best or link_rank(l) > link_rank(best[k]):
                if k in best:
                    unfollowed.append(best[k])
                best[k] = l
            else:
                unfollowed.append(l)
        links = [l for l in links if best[(l["a"], l["b"][0])] is l]
        rows = []
        for grp in groups(nodes, links):
            members = {}
            for g, addr in sorted(grp, key=lambda n: (ORDER.index(n[0]), n[1])):
                members.setdefault(g, []).append(member(g, addr, info.get((g, addr)), kind))
            gs = set(grp)
            gl = [l for l in links if l["a"] in gs]
            row = dict(games=members, links=[dict(a="%s:%s" % (l["a"][0], hx(l["a"][1])), b="%s:%s" % (l["b"][0], hx(l["b"][1])),
                                                  method=l["method"], status=l["status"]) for l in gl])
            ol = [l for l in unfollowed if l["a"] in gs]
            if ol:
                row["other_claims"] = [dict(a="%s:%s" % (l["a"][0], hx(l["a"][1])), b="%s:%s" % (l["b"][0], hx(l["b"][1])),
                                            method=l["method"], status=l["status"]) for l in ol]
            row["ambiguous"] = any(len(v) > 1 for v in members.values())
            row["status"] = weakest(gl)
            if kind == "func":
                row["system"] = system_of(members)
            rows.append(row)
        rows.sort(key=lambda r: (r.get("system", ""), sort_key(r)))
        return rows

    return collect("func", func_info), collect("data", data_info)


def link_rank(l):
    m = l["method"]
    return (m.startswith("ported against"), STATUS_RANK.get(l["status"], 0),
            not (m.startswith(("same name", "table line-up")) or "table line-up" in m))


def sort_key(row):
    for g in HUB:
        if g in row["games"]:
            return (HUB.index(g), int(row["games"][g][0]["addr"], 16))
    return (9, 0)


def system_of(members):
    for g in HUB:
        for m in members.get(g, []):
            for d in m.get("decomp", []):
                stem = os.path.splitext(os.path.basename(d["file"]))[0]
                return re.sub(r"^(%s)" % "|".join(games.prefixes()), "", stem)
    for g in HUB:
        if g in members:
            seg = members[g][0]["segment"]
            return "(not ported: %s)" % ("main" if seg == "main" else "match overlay" if seg.startswith("ovl") else seg)
    return "(not ported)"


# ---------------------------------------------------------------- states and AI modes

LINEUPS = {  # game -> (doc, the game it is lined up with)
    "wcw": ("wcw_world_tour", "revenge"),
    "revenge": ("wcw_revenge", "nomercy"),
    "wm2000": ("wwf_wrestlemania_2000", "nomercy"),
    "vpw2": ("virtual_pro_wrestling_2", "nomercy"),
}


def enum_names(game, kind):
    fn, key = ("state_enum.toml", "states") if kind == "state" else ("ai_mode_enum.toml", "modes")
    with open(os.path.join(symdb.symbols_dir(game), fn), "rb") as f:
        return {int(k, 0): v for k, v in tomllib.load(f).get(key, {}).items()}


def basis_status(b):
    m = re.search(r"\((confirmed|likely|guess)\)", b)
    if m:
        return m.group(1)
    return "likely" if b.strip() == "paired" else "guess"


def read_lineup(game):
    doc, src = LINEUPS[game]
    path = os.path.join(REPO, "_re_docs", "individual_games", doc, "states_and_modes.md")
    links, handlers = [], {}
    kind = None
    with open(path, encoding="utf-8") as f:
        for line in f:
            if line.startswith("## "):
                kind = "state" if line.startswith("## States") else "mode" if line.startswith("## AI modes") else None
                continue
            if not kind or not re.match(r"\|\s*(0x[0-9A-Fa-f]+|\d+)\s*\|", line):
                continue
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            partner, basis = (cells[3], cells[4]) if len(cells) >= 5 else (cells[2], cells[3])
            i = int(cells[0], 0)
            handlers[(kind, i)] = cells[1].strip("`")
            m = re.match(r"(0x[0-9A-Fa-f]+|\d+)\b", partner)
            if m:
                links.append(dict(a=(game, kind, i), b=(src, kind, int(m.group(1), 0)), method=basis or "line-up",
                                  status=basis_status(basis)))
    return links, handlers, os.path.relpath(path, REPO).replace("\\", "/")


def build_enums():
    out = {}
    all_links, handlers, sources = [], {}, []
    for g in LINEUPS:
        l, h, p = read_lineup(g)
        all_links += l
        handlers.update({(g,) + k: v for k, v in h.items()})
        sources.append(p)
    for kind in ("state", "mode"):
        nodes = set()
        names = {g: enum_names(g, kind) for g in ORDER}
        for g in ORDER:
            nodes |= {(g, kind, i) for i in names[g]}
        links = [l for l in all_links if l["a"][1] == kind]
        for l in links:
            nodes.add(l["a"])
            nodes.add(l["b"])
        rows = []
        for grp in groups(nodes, links):
            members = {}
            for g, _, i in sorted(grp, key=lambda n: (ORDER.index(n[0]), n[2])):
                members.setdefault(g, []).append(dict(
                    index=("0x%02X" % i) if kind == "state" else i, name=names[g].get(i, ""),
                    handler=handlers.get((g, kind, i), "")))
            gs = set(grp)
            gl = [l for l in links if l["a"] in gs]
            rows.append(dict(games=members, ambiguous=any(len(v) > 1 for v in members.values()), status=weakest(gl),
                             links=[dict(a="%s:%s" % (l["a"][0], l["a"][2]), b="%s:%s" % (l["b"][0], l["b"][2]),
                                         method=l["method"], status=l["status"]) for l in gl]))

        def key(r):
            for g in HUB:
                if g in r["games"]:
                    v = r["games"][g][0]["index"]
                    return (HUB.index(g), int(v, 16) if isinstance(v, str) else v)
        rows.sort(key=key)
        out["states" if kind == "state" else "ai_modes"] = rows
    return out, sources


# ---------------------------------------------------------------- output

def counts(rows, nodes_by_game=None):
    c = dict(rows=len(rows), linked_rows=sum(1 for r in rows if len(r["games"]) > 1),
             by_games_linked={str(k): sum(1 for r in rows if len(r["games"]) == k) for k in range(2, 6)},
             ambiguous=sum(1 for r in rows if r["ambiguous"]), per_game={})
    for g in ORDER:
        mine = [r for r in rows if g in r["games"]]
        c["per_game"][g] = dict(total=sum(len(r["games"][g]) for r in mine),
                                linked=sum(len(r["games"][g]) for r in mine if len(r["games"]) > 1))
    st = {}
    for r in rows:
        if len(r["games"]) > 1:
            st[r["status"]] = st.get(r["status"], 0) + 1
    c["linked_by_weakest_status"] = dict(sorted(st.items()))
    return c


def build():
    names = pairs.Names()
    funcs, data = build_symbols(names)
    enums, sources = build_enums()
    doc = dict(
        generated_by="tools/sym/concordance.py (do not edit; run it after changing symbol files, the decompilation or the line-ups)",
        games={g: dict(title=games.title(g), rom=SEGMENTS[g]["rom"], rom_sha1=SEGMENTS[g]["sha1"],
                       main=dict(vram=hx(MAIN_VRAM), rom=hx(MAIN_ROM), rom_end=hx(SEGMENTS[g]["main_rom_end"])),
                       match_overlay=dict(id=SEGMENTS[g]["ovl"][0], vram=hx(SEGMENTS[g]["ovl"][1]), rom=hx(SEGMENTS[g]["ovl"][2]),
                                          rom_end=hx(SEGMENTS[g]["ovl"][3]), bss_end=hx(SEGMENTS[g]["ovl"][4])),
                       decomp="src/%s" % games.src_dir(g)) for g in ORDER},
        lineup_sources=sources,
        counts=dict(functions=counts(funcs), globals=counts(data), states=counts(enums["states"]),
                    ai_modes=counts(enums["ai_modes"])),
        functions=funcs, globals=data, states=enums["states"], ai_modes=enums["ai_modes"],
    )
    return doc


def md_cell(ms, fmt):
    return "<br>".join(fmt(m) for m in ms) if ms else ""


def fcell(m):
    return "`%s` %s" % (m["name"], m["addr"])


def ecell(m):
    return "%s %s" % (m["index"], m["name"])


def count_table(c, what):
    out = ["| | %s |" % " | ".join(games.title(g) for g in ORDER), "|---|" + "---|" * len(ORDER)]
    out.append("| %s in the symbol files | %s |" % (what, " | ".join(str(c["per_game"][g]["total"]) for g in ORDER)))
    out.append("| linked to another game | %s |" % " | ".join(str(c["per_game"][g]["linked"]) for g in ORDER))
    by = c["by_games_linked"]
    out.append("")
    out.append("Rows linking 2 / 3 / 4 / 5 games: %s / %s / %s / %s (%d rows in all, %d of them single-game). "
               "Weakest link in a row: %s. Rows with several entries of one game: %d." % (
                   by["2"], by["3"], by["4"], by["5"], c["rows"], c["rows"] - c["linked_rows"],
                   ", ".join("%s %d" % (k or "none", v) for k, v in c["linked_by_weakest_status"].items()), c["ambiguous"]))
    return out


def write_md(doc):
    L = ["# Cross-game concordance", "",
         "Generated by `py tools/sym/concordance.py` from the symbol files, the decompilation and the state / AI-mode "
         "line-ups; do not edit (CTest `symbols_concordance` fails when it is stale). `concordance.json` beside it has "
         "every row with each game's segment, ROM offset, symbol file, decompilation file and line, and each link's "
         "method and status. The pairings are mostly unchecked (see each game's README); `guess` links are leads.", "",
         "A row is one function (state, AI mode, global) linked across games; `*` after a row's status marks a row "
         "holding two or more entries of one game (a wrapper and its body, one function serving two states, or "
         "pairings that disagree). Only rows linking two or more games are listed; the counts "
         "include the rest.", ""]
    L += ["## Functions", ""] + count_table(doc["counts"]["functions"], "functions") + [""]
    by_sys = {}
    for r in doc["functions"]:
        if len(r["games"]) > 1:
            by_sys.setdefault(r["system"], []).append(r)
    L.append("Systems (the port's file): " + ", ".join("[%s](#%s) %d" % (s, anchor(s), len(v)) for s, v in sorted(by_sys.items())))
    L.append("")
    head = "| %s | Link |" % " | ".join(games.title(g) for g in ORDER)
    for s, rows in sorted(by_sys.items()):
        L += ["### %s" % s, "", head, "|" + "---|" * (len(ORDER) + 1)]
        for r in rows:
            L.append("| %s | %s%s |" % (" | ".join(md_cell(r["games"].get(g, []), fcell) for g in ORDER), r["status"],
                                        "*" if r["ambiguous"] else ""))
        L.append("")
    for key, title, what in (("states", "States", "states"), ("ai_modes", "AI modes", "AI modes")):
        L += ["## %s" % title, "", "From `%s`." % "`, `".join(doc["lineup_sources"]), ""]
        L += count_table(doc["counts"][key], what) + ["", head, "|" + "---|" * (len(ORDER) + 1)]
        for r in doc[key]:
            if len(r["games"]) > 1:
                L.append("| %s | %s%s |" % (" | ".join(md_cell(r["games"].get(g, []), ecell) for g in ORDER), r["status"],
                                            "*" if r["ambiguous"] else ""))
        L.append("")
    L += ["## Globals", ""] + count_table(doc["counts"]["globals"], "globals") + ["", head, "|" + "---|" * (len(ORDER) + 1)]
    for r in sorted(doc["globals"], key=sort_key):
        if len(r["games"]) > 1:
            L.append("| %s | %s%s |" % (" | ".join(md_cell(r["games"].get(g, []), fcell) for g in ORDER), r["status"],
                                        "*" if r["ambiguous"] else ""))
    L += ["", "## ROM offsets", "",
          "Main: the ROM header's entry point (0x80000400) is where IPL3 copies main from ROM 0x1000, so ROM = addr - "
          "0x80000400 + 0x1000 up to the end of main's text and data. The match overlay: ROM = addr - vram + its ROM "
          "start, from the IDA build scripts' layout (the recomps' splat configs; VPW2's own overlay table). bss has no "
          "ROM offset. `py tools/sym/concordance.py --verify` checks this against the ROMs and the recomps' symbol dumps.", "",
          "| Game | ROM | Main ROM | Match overlay | vram | ROM |", "|---|---|---|---|---|---|"]
    for g in ORDER:
        x = doc["games"][g]
        o = x["match_overlay"]
        L.append("| %s | %s | 0x1000-%s | %s | %s | %s-%s |" % (x["title"], x["rom"], x["main"]["rom_end"], o["id"], o["vram"], o["rom"], o["rom_end"]))
    L.append("")
    return "\n".join(L)


def anchor(s):
    return re.sub(r"[^a-z0-9_ -]", "", s.lower()).replace(" ", "-")


def render():
    doc = build()
    parts = []  # one row per line, so a change shows as a changed line
    for k, v in doc.items():
        if isinstance(v, list) and v and isinstance(v[0], dict):
            body = "[\n" + ",\n".join("  " + json.dumps(r, ensure_ascii=False) for r in v) + "\n ]"
        else:
            body = json.dumps(v, indent=1, ensure_ascii=False).replace("\n", "\n ")
        parts.append(" %s: %s" % (json.dumps(k), body))
    js = "{\n" + ",\n".join(parts) + "\n}\n"
    return js, write_md(doc), doc


def verify(doc):
    bad = 0
    for g in ORDER:
        s = SEGMENTS[g]
        if games.GAMES[g]["overlay"][0] != s["ovl"][1]:
            print("%s: games.py overlay start %s != %s" % (g, hx(games.GAMES[g]["overlay"][0]), hx(s["ovl"][1])))
            bad += 1
        rom_path = os.path.join(REPO, "_roms", s["rom"])
        if os.path.exists(rom_path):
            rom = open(rom_path, "rb").read()
            ok = hashlib.sha1(rom).hexdigest() == s["sha1"]
            entry = int.from_bytes(rom[8:12], "big")
            print("%s: ROM %s, header entry point %s" % (g, "sha1 ok" if ok else "SHA1 DIFFERS", hx(entry)))
            bad += (not ok) + (entry != MAIN_VRAM)
            img_path = os.path.join(REPO, "_tools", "ida_" + g, "%s_%s.bin" % (g, s["ovl"][0]))
            if os.path.exists(img_path):  # the IDA build's memory image (main + match overlay from 0x80000000)
                img = open(img_path, "rb").read()
                n = wrong = 0
                for r in doc["functions"]:
                    for m in r["games"].get(g, []):
                        if m["rom"] is None:
                            continue
                        a, o = int(m["addr"], 16) - 0x80000000, int(m["rom"], 16)
                        n += 1
                        wrong += img[a:a + 16] != rom[o:o + 16]
                print("%s: %d functions' first 16 bytes at their ROM offsets compared with the IDA image, %d differ" % (g, n, wrong))
                bad += wrong
        else:
            print("%s: ROM not present (%s)" % (g, s["rom"]))
        if s.get("recomp"):
            path = os.path.join(REPO, "_recomps", s["recomp"], "syms", "dump.toml")
            with open(path, "rb") as f:
                secs = tomllib.load(f).get("section", [])
            n = wrong = 0
            for r in doc["functions"]:
                for m in r["games"].get(g, []):
                    if m["rom"] is None:
                        continue
                    a = int(m["addr"], 16)
                    want = s["ovl"][0] if m["segment"] != "main" else None
                    for sec in secs:
                        name = sec["name"]
                        if (name.startswith(("entry", "main")) if want is None else name == want) and \
                                sec["vram"] <= a < sec["vram"] + sec["size"]:
                            n += 1
                            if sec["rom"] + a - sec["vram"] != int(m["rom"], 16):
                                wrong += 1
                            break
            print("%s: %d function ROM offsets checked against %s's dump, %d differ" % (g, n, s["recomp"], wrong))
            bad += wrong
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="fail when the committed files are stale")
    ap.add_argument("--verify", action="store_true", help="check the ROM layout against the ROMs and recomp dumps")
    a = ap.parse_args()
    js, md, doc = render()
    if a.verify:
        sys.exit(1 if verify(doc) else 0)
    if a.check:
        stale = []
        for path, text in ((OUT_JSON, js), (OUT_MD, md)):
            try:
                with open(path, encoding="utf-8", newline="") as f:
                    # a checkout may have CRLF; decomp line numbers move with every source edit, so they are
                    # not compared (the file and the address are)
                    if NOLINE.sub("", f.read().replace("\r\n", "\n")) != NOLINE.sub("", text):
                        stale.append(path)
            except FileNotFoundError:
                stale.append(path)
        for p in stale:
            print("stale: %s (run py tools/sym/concordance.py)" % os.path.relpath(p, REPO))
        sys.exit(1 if stale else 0)
    for path, text in ((OUT_JSON, js), (OUT_MD, md)):
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    c = doc["counts"]
    for k in ("functions", "states", "ai_modes", "globals"):
        print("%s: %d rows, %d linking 2+ games (%s), %d ambiguous" % (
            k, c[k]["rows"], c[k]["linked_rows"], " / ".join(c[k]["by_games_linked"][str(i)] .__str__() for i in range(2, 6)), c[k]["ambiguous"]))


if __name__ == "__main__":
    main()
