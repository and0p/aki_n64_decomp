#!/usr/bin/env python3
"""Checks the saved segments against the rules in nmbot/rules.py.

    python3 audit.py                      the files alone (seconds)
    python3 audit.py --play               also replays every segment and checks what happens (minutes)
    python3 audit.py --play fa6e40a8 ...  only these (id or prefix)

The files: start buffer, minimum length, wrestlers walking one after the other, the `poked` tag, tags, a
repeated nm-case, two segments with the same parent and inputs, a hub without children.
Played: nm-goal at the end, nm-proof at some moment before, a settled ending (segments without children),
nobody new in the match.
Nothing is saved.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, rules  # noqa: E402
from nmbot.dj import Dj, find_dj  # noqa: E402
from record import DEFAULT_PROJECT  # noqa: E402

CHUNK = 6
JOBS = 2      # games at once: each takes about 700 MB


def load(project: Path) -> dict[str, dict]:
    out = {}
    for p in sorted((project / "segments").glob("*.segment")):
        head, _, body = p.read_text().partition("\n---")
        h: dict = {}
        for line in head.splitlines()[1:]:
            k, _, v = line.partition(": ")
            h.setdefault(k, v)
        h["frames"] = int(h["frames"])
        h["body"] = [ln for ln in body.splitlines() if ln.strip() and not ln.startswith("#")]
        out[h["id"]] = h
    return out


def in_match(tree: dict, id_: str) -> bool:
    """Below a match-start segment."""
    p = tree[id_].get("parent")
    while p in tree:
        if "match-start" in tree[p].get("tags", "").split():
            return True
        p = tree[p].get("parent")
    return False


def file_problems(tree: dict) -> dict[str, list[str]]:
    out = defaultdict(list)
    parents = {h.get("parent") for h in tree.values()}
    names, same = defaultdict(list), defaultdict(list)
    for i, h in tree.items():
        if not in_match(tree, i):
            continue
        tags = h.get("tags", "").split()
        out[i] += rules.body_problems(h["body"], h["frames"], rules.held_at_end(tree[h["parent"]]["body"]))
        turns = rules.turns(h["body"], h["frames"])
        if turns:
            out[i].append(turns)
        writes = any("[WRITE]" in ln for ln in h["body"])
        if writes != ("poked" in tags):
            out[i].append("has [WRITE] lines but no poked tag" if writes else "tagged poked without a [WRITE]")
        if not {"hub", "gameplay"} & set(tags):
            out[i].append("no hub or gameplay tag")
        if "hub" in tags and i not in parents:
            out[i].append("a hub without children")
        if "nm-case" in h:
            names[h["nm-case"]].append(i)
        same[h["parent"], tuple(ln for ln in h["body"] if "[EVENT]" not in ln)].append(i)
    for label, groups in (("nm-case also on", names), ("same parent and inputs as", same)):
        for ids in groups.values():
            for i in ids if len(ids) > 1 else ():
                out[i].append(f"{label} " + ", ".join(o[:8] for o in ids if o != i))
    return {i: p for i, p in out.items() if p}


def play(dj, h: dict, leaf: bool) -> list[str]:
    s = dj.call("open_session", **{"from": h["parent"], "title": "audit"})["session"]
    try:
        watch = {f"{k}.{n}": game.field_expr(k, n) for k in range(4) for n in ("state", "roster_id")}
        watch["over"] = rules.MATCH_OVER
        for k in ("nm-goal", "nm-proof"):
            if k in h:
                watch[k] = h[k]
        by = defaultdict(list)
        for line in h["body"]:
            if "[EVENT]" not in line:
                frame, rest = line.split(None, 1)
                by[int(frame) // CHUNK].append(f"{int(frame) % CHUNK} {rest}")
        v = dj.call("values", session=s, watch=watch)["values"]
        there = {k for k in range(4) if v[f"{k}.roster_id"] >= 0}
        since, proof, frame = None, False, 0
        while frame < h["frames"]:
            n = min(CHUNK, h["frames"] - frame)
            v = dj.call("play_text", session=s, text="\n".join(by[frame // CHUNK]), frames=n, watch=watch)["values"]
            frame += n
            proof = proof or bool(v.get("nm-proof"))
            rest = bool(v["over"]) or all(v[f"{k}.state"] in rules.RESTING for k in there)
            since = (frame if since is None else since) if rest else None
        out = []
        if "nm-goal" in h and not v["nm-goal"]:
            out.append("nm-goal does not hold at the end")
        if "nm-proof" in h and not proof:
            out.append("nm-proof never held")
        if leaf and (since is None or frame - since < rules.SETTLED_FRAMES - 2 * CHUNK):
            out.append("does not end settled: " + " ".join(f"P{k + 1}={v[f'{k}.state']:#x}" for k in sorted(there)))
        new = {k for k in range(4) if v[f"{k}.roster_id"] >= 0} - there
        if new and "run-in" not in h.get("tags", "").split():
            out.append("a run-in: " + ", ".join(f"P{k + 1}" for k in sorted(new)))
        return out
    finally:
        dj.call("close_session", session=s, keep=False)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("ids", nargs="*")
    ap.add_argument("--project", default=str(DEFAULT_PROJECT))
    ap.add_argument("--play", action="store_true")
    ap.add_argument("--worker", action="store_true", help=argparse.SUPPRESS)
    a = ap.parse_args()
    tree = load(Path(a.project))
    ids = [i for i in tree if in_match(tree, i) and (not a.ids or any(i.startswith(p) for p in a.ids))]
    parents = {h.get("parent") for h in tree.values()}
    if a.worker:
        with Dj(find_dj(), a.project) as dj:
            for i in ids:
                try:
                    found = play(dj, tree[i], i not in parents)
                except Exception as e:
                    found = [f"{type(e).__name__}: {e}"]
                print(json.dumps([i, found]), flush=True)
        return 0
    problems = defaultdict(list, {i: list(p) for i, p in file_problems(tree).items() if i in ids})
    if a.play:
        ids.sort(key=lambda i: -tree[i]["frames"])
        jobs = [subprocess.Popen([sys.executable, __file__, "--worker", "--project", a.project, *ids[k::JOBS]],
                                 stdout=subprocess.PIPE, text=True) for k in range(min(JOBS, len(ids)))]
        played = 0
        for job in jobs:
            for line in job.communicate()[0].splitlines():
                i, found = json.loads(line)
                problems[i] += found
                played += 1
        if played != len(ids):
            raise SystemExit(f"only {played} of {len(ids)} segments were played")
    for i in ids:
        for p in problems[i]:
            print(f"{i[:8]} {tree[i]['title']}: {p}")
    bad = sum(1 for i in ids if problems[i])
    print(f"{len(ids)} segments, {bad} with problems")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
