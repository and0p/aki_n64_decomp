#!/usr/bin/env python3
"""Group a game's functions into batches for the dynamic annotation pass, by where its replays run them.

    py tools/decomp/dj_batches.py [--game nomercy] [--out DIR] [--max 50] [--min 8] [--core-frac 0.5]

Reads the decomp-dj project in games/<id>/replays/: the segment files (their tree and `hub` tags), the
symbol map (symbols.csv, from gen_dj_symbols.py) and the coverage the local database holds
(.local/cache.db, view v_first_hits, read only; run `dj verify` first). A segment belongs to the group of
its outermost `hub` ancestor (Apron, Corner, Weapon, ...). One with no hub above it (power-on, the menus,
the start of the match) is setup, unless it is tagged `match-start`: then it is a group of its own,
"<title> (match start)". That tag goes on a segment that begins where the match overlay is loaded (split
one there): before that, other overlays run at the match overlay's addresses, and their code would be
taken for the match's. Each function then gets one class:

  group   run in the segments of one group only: batched with that group (split by decomp file past --max)
  shared  run in a few groups: batched by decomp file
  core    run in at least --core-frac of the groups: batched by decomp file
  setup   run only in setup frames (for the match overlay, possibly another overlay's code at its addresses)
  never   not run by any segment

Batches smaller than --min are merged per class (each function keeps its groups). Batches of code that
isn't decompiled come last. Writes to DIR (default _local/annot/<id>/):
  functions.json  every function: address, name, decomp file, class, groups, hubs, where its entry first runs
  batches.json    [{id, class, key, functions: [...]}] for the batched classes, with up to 3 (segment, frame)
                  places per function to collect `calls` evidence from, in different groups where possible
  summary.md      the batches and counts, to review before collecting evidence
Nothing here runs a core.
"""
import argparse
import bisect
import collections
import csv
import glob
import json
import math
import os
import sqlite3
import sys
import tomllib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "sym"))
from games import game_dir, symbols_dir  # noqa: E402

EVIDENCE_PLACES = 3


def read_segments(seg_dir):
    segs = {}
    for path in glob.glob(os.path.join(seg_dir, "*.segment")):
        head, body = {}, False
        first_input = None
        with open(path) as f:
            for line in f:
                line = line.rstrip("\n")
                if not body:
                    if line == "---":
                        body = True
                    elif ": " in line:
                        k, v = line.split(": ", 1)
                        head[k] = v
                    continue
                # The first line that can change what the game does (an input or a [WRITE]; not an
                # [EVENT], which only marks a frame). Before it the segment plays as its parent would.
                parts = line.split(None, 2)
                if len(parts) >= 2 and parts[0].isdigit() and parts[1] != "[EVENT]":
                    first_input = int(parts[0]) if first_input is None else min(first_input, int(parts[0]))
        head["tags"] = head.get("tags", "").split()
        head["frames"] = int(head.get("frames", 0))
        head["first_input"] = first_input if first_input is not None else head["frames"]
        segs[head["id"]] = head
    return segs


def place_segments(segs):
    """For each segment: (group, innermost hub, depth) by its hub ancestors; group None for setup."""
    out = {}
    for sid in segs:
        chain, cur = [], sid
        while cur in segs:
            chain.append(cur)
            cur = segs[cur].get("parent")
        hubs = [s for s in chain if "hub" in segs[s]["tags"]]   # innermost first
        out[sid] = (hubs[-1] if hubs else None, hubs[0] if hubs else None, len(chain) - 1)
    return out


def read_functions(csv_path, sym_dir):
    funcs = []
    with open(csv_path) as f:
        for row in csv.reader(line for line in f if not line.startswith("#")):
            if row[0] == "name":
                continue
            funcs.append({"name": row[0], "offset": int(row[2], 16), "size": int(row[3], 16),
                          "addr": int(row[4], 16)})
    funcs.sort(key=lambda fn: fn["offset"])
    entries = {}
    for path in sorted(glob.glob(os.path.join(sym_dir, "*.toml"))):
        with open(path, "rb") as f:
            for e in tomllib.load(f).get("func", []):
                entries.setdefault(int(e["addr"]), e)
    for fn in funcs:
        e = entries.get(fn["addr"], {})
        section = "ovl_e" if fn["addr"] >= 0x800D9960 else "main"
        fn["file"] = os.path.basename(e["decomp"]) if e.get("decomp") else f"(not decompiled: {section})"
        fn["decompiled"] = e.get("decompiled", "")
        fn["status"] = e.get("status", "")
    return funcs


def read_hits(db_path, funcs):
    """{function index: {segment: first frame its entry ran, or -1}} for every segment that ran any of the
    function, and the segments with coverage."""
    starts = [fn["offset"] for fn in funcs]
    hits = collections.defaultdict(dict)
    db = sqlite3.connect(f"file:{db_path}?mode=ro", uri=True)
    rows = db.execute("SELECT segment_id, rom_offset, frame FROM v_first_hits "
                      "WHERE region = 'RDRAM' AND status = 'clean'")
    for sid, off, frame in rows:
        i = bisect.bisect_right(starts, off) - 1
        if i < 0 or off >= starts[i] + funcs[i]["size"]:
            continue
        h = hits[i].setdefault(sid, -1)
        if off == starts[i]:
            hits[i][sid] = frame if h < 0 else min(h, frame)
    covered = {r[0] for r in db.execute("SELECT DISTINCT segment_id FROM v_first_hits WHERE status = 'clean'")}
    return hits, covered


def even_chunks(items, most):
    """items cut into the fewest chunks of at most `most`, as even in size as they can be."""
    n = max(1, math.ceil(len(items) / most))
    size = math.ceil(len(items) / n)
    return [items[k:k + size] for k in range(0, len(items), size)]


class Coverage:
    """A game's replay project as the batching and the evidence collector read it: the segments and
    their groups, the functions of the symbol map and where each one runs (see the module's docstring)."""

    def __init__(self, game):
        self.proj = os.path.join(ROOT, game_dir(game), "replays")
        self.segs = read_segments(os.path.join(self.proj, "segments"))
        self.place = place_segments(self.segs)
        self.funcs = read_functions(os.path.join(self.proj, "symbols.csv"), os.path.join(ROOT, symbols_dir(game)))
        self.hits, self.covered = read_hits(os.path.join(self.proj, ".local", "cache.db"), self.funcs)

    def title(self, g):
        if g is None:
            return None
        return self.segs[g[6:]]["title"] + " (match start)" if g.startswith("match:") else self.segs[g]["title"]

    def group_of(self, sid):
        """The group a segment belongs to, or None for setup."""
        if self.place[sid][0]:
            return self.place[sid][0]
        return "match:" + sid if "match-start" in self.segs[sid]["tags"] else None

    def same_state(self, sid, frame):
        """(segment, frame) as the earliest place in the tree with the same game state: a frame before a
        segment's first input or write plays as its parent's continuation (inputs held carry over), so it
        is the parent's frame `parent frames + frame`, and so on up, but not out of a `match-start` segment
        into the setup before it. Siblings' early frames meet there."""
        while (frame < self.segs[sid]["first_input"] and self.segs[sid].get("parent") in self.segs
               and "match-start" not in self.segs[sid]["tags"]):
            sid = self.segs[sid]["parent"]
            frame += self.segs[sid]["frames"]
        return sid, frame

    def entry_places(self, i):
        """[(segment, frame, group)]: the match frames where function i's entry first runs, per segment."""
        return [(s, f, self.group_of(s)) for s, f in self.hits.get(i, {}).items() if f >= 0 and self.group_of(s)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", default="nomercy")
    ap.add_argument("--out")
    ap.add_argument("--max", type=int, default=50, help="most functions in a batch")
    ap.add_argument("--min", type=int, default=8, help="smaller batches are merged per class")
    ap.add_argument("--core-frac", type=float, default=0.5, help="share of the groups that makes a function core")
    a = ap.parse_args()

    out_dir = a.out or os.path.join(ROOT, "_local", "annot", a.game)
    cov = Coverage(a.game)
    segs, place, funcs, hits, covered = cov.segs, cov.place, cov.funcs, cov.hits, cov.covered
    title, group_of = cov.title, cov.group_of

    missing = [s for s in segs if s not in covered]
    if missing:
        print(f"warning: {len(missing)} of {len(segs)} segments have no coverage in the database "
              f"(run dj verify, then dj sql 'SELECT 1', which brings the database's segment statuses up to "
              f"date); their code is left out", file=sys.stderr)

    groups_all = sorted({group_of(s) for s in covered if s in segs and group_of(s)}, key=title)
    core_at = max(2, math.ceil(a.core_frac * len(groups_all)))

    records = []
    for i, fn in enumerate(funcs):
        allseen = hits.get(i, {})
        # The segments that ran it in a match; pre-match runs only make it setup.
        seen = {s: f for s, f in allseen.items() if group_of(s)}
        groups = sorted({group_of(s) for s in seen}, key=title)
        hubs = sorted({place[s][1] for s in seen if place[s][1]}, key=title)
        if not allseen:
            cls = "never"
        elif not seen:
            cls = "setup"
        elif len(groups) == 1:
            cls = "group"
        elif len(groups) >= core_at:
            cls = "core"
        else:
            cls = "shared"
        # Where to collect calls from: segments whose frames run the entry, one per group first, the
        # shallowest segment and the earliest frame in each, so the replay to get there is short.
        cands = sorted(((s, f) for s, f in seen.items() if f >= 0),
                       key=lambda sf: (place[sf[0]][2], sf[1], sf[0]))
        places, used = [], set()
        for s, f in cands:
            if group_of(s) not in used:
                used.add(group_of(s))
                places.append((s, f))
        for s, f in cands:
            if len(places) >= EVIDENCE_PLACES:
                break
            if (s, f) not in places:
                places.append((s, f))
        records.append({
            "addr": f"0x{fn['addr']:08X}", "name": fn["name"], "size": fn["size"], "file": fn["file"],
            "decompiled": fn["decompiled"], "status": fn["status"], "class": cls,
            "groups": [title(g) for g in groups], "hubs": [title(h) for h in hubs],
            "segments": len(seen), "entry_runs": bool(cands),
            "evidence": [{"segment": s, "title": segs[s]["title"], "frame": f} for s, f in places[:EVIDENCE_PLACES]],
        })

    # Batches: a group's functions together (by file past --max); shared and core by decomp file.
    buckets = collections.defaultdict(list)
    for r in records:
        if r["class"] == "group":
            buckets[("group", r["groups"][0])].append(r)
        elif r["class"] in ("shared", "core"):
            buckets[(r["class"], r["file"])].append(r)
    batches = []
    small = collections.defaultdict(list)
    for (cls, key), rs in sorted(buckets.items()):
        rs.sort(key=lambda r: r["addr"])
        if len(rs) < a.min:
            small[cls].extend(rs)
            continue
        if cls == "group" and len(rs) > a.max:
            by_file = collections.defaultdict(list)
            for r in rs:
                by_file[r["file"]].append(r)
            parts, cur = [], []
            for f in sorted(by_file, key=lambda f: -len(by_file[f])):
                if cur and len(cur) + len(by_file[f]) > a.max:
                    parts.append(cur)
                    cur = []
                cur = cur + by_file[f]
            parts.append(cur)
        else:
            parts = [rs]
        for part in parts:
            for chunk in even_chunks(part, a.max):
                batches.append({"class": cls, "key": key, "functions": chunk})
    for cls, rs in sorted(small.items()):
        rs.sort(key=lambda r: ((r["groups"][0] if cls == "group" else r["file"]), r["addr"]))
        key = "(small groups)" if cls == "group" else "(small files)"
        for chunk in even_chunks(rs, a.max):
            batches.append({"class": cls, "key": key, "functions": chunk})
    # Code that isn't decompiled (most of it the main segment's libraries) goes last: it is the least in scope.
    order = {"group": 0, "shared": 1, "core": 2}
    batches.sort(key=lambda b: (b["key"].startswith("(not decompiled"), order[b["class"]], b["key"]))
    for n, b in enumerate(batches, 1):
        b["id"] = f"b{n:02d}"
        b["files"] = dict(collections.Counter(r["file"] for r in b["functions"]).most_common())

    os.makedirs(out_dir, exist_ok=True)
    with open(os.path.join(out_dir, "functions.json"), "w") as f:
        json.dump(records, f, indent=1)
    with open(os.path.join(out_dir, "batches.json"), "w") as f:
        json.dump([{"id": b["id"], "class": b["class"], "key": b["key"], "files": b["files"],
                    "functions": b["functions"]} for b in batches], f, indent=1)

    counts = collections.Counter(r["class"] for r in records)
    named = collections.Counter(r["class"] for r in records if not r["name"].startswith("func_"))
    lines = [f"# Annotation batches: {a.game}", "",
             f"{len(funcs)} functions in the symbol map; {len(covered & set(segs))} of {len(segs)} segments have coverage; "
             f"{len(groups_all)} groups; core = run in at least {core_at} groups.", "",
             "| Class | Functions | Named |", "|---|---|---|"]
    lines += [f"| {c} | {counts[c]} | {named[c]} |" for c in ("group", "shared", "core", "setup", "never")]
    lines += ["", "## Batches", "", "| Batch | Class | Key | Functions | Files |", "|---|---|---|---|---|"]
    for b in batches:
        files = ", ".join(f"{k} {v}" for k, v in b["files"].items())
        lines.append(f"| {b['id']} | {b['class']} | {b['key']} | {len(b['functions'])} | {files} |")
    lines += ["", "## Unbatched by decomp file", "", "| File | Setup only | Never run |", "|---|---|---|"]
    per_file = collections.defaultdict(collections.Counter)
    for r in records:
        if r["class"] in ("setup", "never"):
            per_file[r["file"]][r["class"]] += 1
    for f in sorted(per_file, key=lambda f: -sum(per_file[f].values())):
        lines.append(f"| {f} | {per_file[f]['setup']} | {per_file[f]['never']} |")
    with open(os.path.join(out_dir, "summary.md"), "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"{len(batches)} batches; {', '.join(f'{c} {counts[c]}' for c in ('group', 'shared', 'core', 'setup', 'never'))}; "
          f"written to {os.path.relpath(out_dir, ROOT)}")


if __name__ == "__main__":
    main()
