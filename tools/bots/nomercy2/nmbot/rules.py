"""The segment rules (setup_tree_v2.md) as checks, used by case.run_case before it saves and by audit.py.

- The first BUFFER frames hold no new input (what the parent still held may stay held).
- A segment is at least MIN_FRAMES long.
- It ends settled: every wrestler in a resting state for SETTLED_FRAMES, unless the case says it ends
  mid-hold (`end="held"`) or with the match (`end="match-over"`).
- No wrestler turns up who was not there at the start (a run-in), unless the case expects it.
- Wrestlers who both have somewhere to go walk at the same time (`turns`: a warning, since some moves have to
  wait for the other wrestler).
"""
from __future__ import annotations

import re

from . import game

BUFFER = 4
MIN_FRAMES = 30
SETTLED_FRAMES = 30
# Standing, lying, dazed, slumped in the corner, hung upside down, perched, apron wait, on a ladder / its top.
RESTING = {0x01, 0x31, 0x32, 0x18, 0x34, 0x0A, 0x95, 0xAE, 0xB1}
MATCH_OVER = "(u8(RAM:0x16b599) & 0x40) != 0"

_INPUT = re.compile(r"(\d+) (P\d (?:JOYPAD|ANALOG) .+) (-?\d+)$")
_WALK = re.compile(r"(\d+) P(\d) (JOYPAD (?:UP|DOWN|LEFT|RIGHT)) (-?\d+)$")


def inputs(body: list[str]) -> list[tuple[int, str, int]]:
    return [(int(m[1]), m[2], int(m[3])) for m in map(_INPUT.match, body) if m]


def held_at_end(body: list[str]) -> set[str]:
    held: dict[str, int] = {}
    for _, name, value in inputs(body):
        held[name] = value
    return {k for k, v in held.items() if v}


def body_problems(body: list[str], frames: int, parent_held: set[str] = frozenset()) -> list[str]:
    out = []
    if frames < MIN_FRAMES:
        out.append(f"only {frames} frames, the minimum is {MIN_FRAMES}")
    early = [f"{f} {n}" for f, n, v in inputs(body) if f < BUFFER and v and n not in parent_held]
    if early:
        out.append(f"new input inside the {BUFFER}-frame buffer: {', '.join(early)}")
    return out


def turns(body: list[str], frames: int, least: int = 24) -> str | None:
    """Ports that each walk for `least` frames or more but one after the other, or None."""
    spans: dict[str, list[tuple[int, int]]] = {}
    on: dict[tuple[str, str], int] = {}
    for m in map(_WALK.match, body):
        if not m:
            continue
        frame, port, name, value = int(m[1]), m[2], m[3], int(m[4])
        if value:
            on.setdefault((port, name), frame)
        elif (port, name) in on:
            spans.setdefault(port, []).append((on.pop((port, name)), frame))
    for (port, _), start in on.items():
        spans.setdefault(port, []).append((start, frames))
    walks = {p: (min(a for a, _ in s), max(b for _, b in s)) for p, s in spans.items()
             if sum(b - a for a, b in s) >= least}
    if len(walks) > 1 and max(a for a, _ in walks.values()) >= min(b for _, b in walks.values()):
        return "walk one after the other: " + ", ".join(f"P{p} {a}-{b}" for p, (a, b) in sorted(walks.items()))
    return None


def end_goal(wrestlers, over: bool = False) -> str:
    """The dj condition that says where everyone ended: state and place, by slot."""
    parts = []
    for slot, w in sorted(wrestlers.items()):
        if w.present:
            parts.append(f"{game.field_expr(slot, 'state')} == {w.state:#x}")
            parts.append(f"{game.field_expr(slot, 'location')} == {w.location}")
    if over:
        parts.append(MATCH_OVER)
    return " && ".join(parts)
