#!/usr/bin/env python3
"""Build the new exhibition setup tree under a separate root segment.

The old singles and v1 root segments were removed after the replay backup; their remaining
children are not touched. This script described adding nodes below the v1 root.
"""
from __future__ import annotations

import argparse
import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import Bot, Dj, Intent, find_dj, game  # noqa: E402
from nmbot import poke as poke_mod  # noqa: E402
from nmbot.bot import HOLD_TICKS, TAP_TICKS  # noqa: E402
from nmbot.case import edit_draft  # noqa: E402
from refs import headers, resolve  # noqa: E402

PROJECT = Path(__file__).resolve().parents[3] / "games" / "nomercy" / "replays"
A, D = 0, 1


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


def standing(*slots: int) -> str:
    return " && ".join(f"{f(s, 'state')} == 1" for s in slots)


def in_ring(*slots: int) -> str:
    return " && ".join(f"{f(s, 'location')} == 1" for s in slots)


def wait_for(bot: Bot, cond, ticks: int, what: str) -> None:
    start = bot.tick
    while not cond():
        if bot.tick - start > ticks:
            raise RuntimeError(f"timed out waiting for {what}")
        bot.run_together(bot.player(1).wait_task(5))


@dataclass
class Node:
    key: str
    title: str
    parent: str | None
    situation: str
    goal: str
    play: object
    optional: bool = False


def both_walk_to(bot, p1_target, p2_target, **kw):
    p1, p2 = bot.players(1, 2)
    bot.run_together(p1.go_to(*p1_target, **kw), p2.go_to(*p2_target, **kw))


def start_lockup_gen(p, strong=False):
    yield from p._wait_standing_gen(120)
    if p.wrestler.state != game.ST_LOCKUP_ATTACKER:
        if p._dist_to(p.opp.x, p.opp.z) > 60:
            yield from p._walk_gen(lambda: (p.opp.x, p.opp.z), 60, 300, contact=80)
        yield Intent(press=("A",), ticks=HOLD_TICKS if strong else TAP_TICKS)
        yield from p._wait_until_gen(
            lambda: p.wrestler.state == game.ST_LOCKUP_ATTACKER, 30,
            f"no lock-up ({p.bot.names.label(p.wrestler.state)})", "precondition")
    yield from p._lockup_ready_gen()


def run_gen(p):
    yield from p._wait_standing_gen(120)
    yield Intent(press=("C Down",), ticks=TAP_TICKS)
    yield from p._wait_until_gen(
        lambda: p.wrestler.state == game.ST_RUNNING, 30,
        f"no run ({p.bot.names.label(p.wrestler.state)})", "precondition")


def lockup_button_gen(p, button, opp_state):
    yield from p._lockup_ready_gen()
    yield Intent(press=(button,), ticks=TAP_TICKS)
    yield from p._wait_until_gen(
        lambda: p.opp.state == opp_state, 150,
        f"opponent not in {opp_state:#x} ({p.bot.names.label(p.opp.state)})", "precondition")


def place_at(b, coords):
    """Explicit setup teleport for the arena areas with no walking route."""
    for slot, (x, z) in enumerate(coords):
        for name, value in (("location", 4), ("state", 1), ("step", 0),
                            ("x", float(x)), ("y", 0.0), ("z", float(z)),
                            ("cx", float(x)), ("cy", 0.0), ("cz", float(z))):
            poke_mod.field(b, slot, name, value)
    b.run_together(b.player(1).wait_task(2))


# ---- recipes ---------------------------------------------------------------------------


def neutral(b):
    both_walk_to(b, (-70, 0), (70, 0))


def grapple_range(b):
    both_walk_to(b, (-10, 0), (50, 0))


def rear(b):
    p1, p2 = b.players(1, 2)
    for name, value in (("state", 0x32), ("step", 0), ("escape", 900), ("facing", b.w[A].facing)):
        poke_mod.field(b, D, name, value)
    b.run_together(p1.wait_task(4))


def ring_ropes(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(105, 0), p2.go_to(165, 0))


def ring_dazed(b):
    p1, p2 = b.players(1, 2)
    facing_to_p1 = (b.w[A].facing + 2048) & 0xFFF
    for name, value in (("state", 0x32), ("step", 0), ("escape", 900), ("facing", facing_to_p1)):
        poke_mod.field(b, D, name, value)
    b.run_together(p1.wait_task(4))


def corner(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-50, 0), p2.go_to(50, 0))
    b.run_together(p1.whip("UP+RIGHT", follow="none"))
    wait_for(b, lambda: b.w[D].state == 0x18 and b.w[D].step == 4, 120, "D slumped in the corner")
    poke_mod.field(b, D, "escape", 900)
    b.run_together(p1.approach_task(60))
    b.run_together(p1.wait_task(2))


def opponent_down(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-50, 0), p2.go_to(50, 0))
    b.run_together(p1.grapple_move("A", "none"))
    if b.w[D].state != 0x31:
        raise RuntimeError("opponent-down: D not knocked down")
    poke_mod.field(b, D, "escape", 900)
    wait_for(b, lambda: p1.wrestler.standing, 120, "A standing")
    b.run_together(p1.go_to(b.w[D].cx - 40, b.w[D].cz, tol=40))
    b.run_together(p1.wait_task(2))


def run_p1(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-150, 0), p2.go_to(50, 0))
    b.run_together(p1.task(run_gen(p1)))


def run_p2(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.whip("right", follow="none"))


def lockup_weak(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.task(start_lockup_gen(p1, False)))
    b.run_together(p1.wait_task(2))


def lockup_strong(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.task(start_lockup_gen(p1, True)))
    b.run_together(p1.wait_task(2))


def ring_hang(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.task(lockup_button_gen(p1, "L", 0x34)))
    wait_for(b, lambda: p1.wrestler.standing, 120, "A standing")
    b.run_together(p1.wait_task(2))


def perched(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.climb("top-left"))


def ring_apron(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(195, 110), p2.go_to(265, 110, place="apron", allow="leave_ring"))


def apron_ring(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(265, 110, place="apron", allow="leave_ring"), p2.go_to(195, 110))


def apron_both(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(265, 40, place="apron", allow="leave_ring"), p2.wait_task(1))


def apron_floor(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p2.go_to(342, 109, allow="leave_ring"), p1.wait_task(1))


def floor_apron(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(338, -130, allow="leave_ring"), p2.wait_task(1))


def ring_floor(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p2.go_to(342, 109, allow="leave_ring"), p1.wait_task(1))


def floor_ring(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(338, -130, allow="leave_ring"), p2.wait_task(1))


def floor_both(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(338, -130, allow="leave_ring"), p2.wait_task(1))


def floor_barricade(b):
    both_walk_to(b, (488, 57), (500, 117))


def ramp(b):
    place_at(b, ((200, 1600), (250, 1600)))


def steps(b):
    place_at(b, ((350, 300), (350, 350)))


def near_table(b):
    p1, p2 = b.players(1, 2)
    # Both head south from the bell to the table side.
    b.run_together(p1.go_to(-40, -432, allow="leave_ring"),
                   p2.go_to(0, -490, allow="leave_ring"))


def on_table(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(8, -576, place="table", allow="leave_ring,climb"), p2.wait_task(1))


def weapon(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.crowd_weapon("right"))
    b.run_together(p1.approach_task(70))
    b.run_together(p1.wait_task(2))


def weapon_opponent(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p2.crowd_weapon("right"))
    b.run_together(p1.approach_task(70))
    b.run_together(p1.wait_task(2))


def special(b):
    p1, p2 = b.players(1, 2)
    poke_mod.field(b, A, "spirit", 100)
    poke_mod.field(b, A, "meter_flags", 0x02)
    poke_mod.field(b, A, "spirit_timer", 600)
    b.run_together(p1.wait_task(2))


def low_health(b):
    p1, p2 = b.players(1, 2)
    poke_mod.field(b, D, "health", 5)
    b.run_together(p1.wait_task(2))


# ---- node list -------------------------------------------------------------------------

HUBS = [
    Node("neutral", "Neutral", None,
         "everyone standing mid-ring, apart",
         standing(A, D) + " && " + in_ring(A, D) + f" && {f(A, 'opp_distance')} > 90 && {f(A, 'x')} > -120 && {f(D, 'x')} < 120",
         neutral),
    Node("grapple-range", "Grapple Range", None,
         "A facing D in reach, mid-ring, nothing attempted",
         standing(A, D) + " && " + in_ring(A, D) + f" && {f(A, 'opp_distance')} < 75",
         grapple_range),
    Node("rear", "Behind Opponent", "grapple-range",
         "A behind D in reach (D dazed, its back to A), nothing attempted",
         f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x32 && {f(A, 'opp_distance')} < 80",
         rear),
    Node("ropes", "Opponent at Ropes", "grapple-range",
         "D at the ropes, A in reach",
         standing(A, D) + " && " + in_ring(A, D) + f" && {f(D, 'x')} > 150 && {f(D, 'z')} > -40"
         + f" && {f(D, 'z')} < 40 && {f(A, 'opp_distance')} < 75", ring_ropes,
         optional=True),
    Node("dazed", "Opponent Dazed", "grapple-range",
         "D dazed on its feet, A in reach",
         f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x32 && {f(A, 'opp_distance')} < 80",
         ring_dazed),
    Node("corner", "Opponent in Corner", "grapple-range",
         "D slumped in a corner (held there), A in reach",
         f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x18 && {f(A, 'opp_distance')} < 80",
         corner),
    Node("opponent-down", "Opponent Down", "grapple-range",
         "D lying mid-ring (held down), A standing near",
         f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x31 && " + in_ring(A, D),
         opponent_down),
    Node("run-p1", "P1 Running", "grapple-range",
         "P1 running at P2, both in the ring",
         f"{f(A, 'state')} == 3 && {f(D, 'state')} == 1 && " + in_ring(A, D),
         run_p1),
    Node("lockup-front-weak", "Front Lock-up Weak", "grapple-range",
         "front weak lock-up, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x04) == 0 && ({f(A, 'grapple_flags')} & 0x80) == 0"
         + f" && ({f(A, 'grapple_flags')} & 0x100) == 0", lockup_weak),
    Node("lockup-front-strong", "Front Lock-up Strong", "grapple-range",
         "front strong lock-up, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x04) != 0 && ({f(A, 'grapple_flags')} & 0x80) == 0"
         + f" && ({f(A, 'grapple_flags')} & 0x100) == 0", lockup_strong),
    Node("lockup-rear", "Rear Lock-up", "rear",
         "rear lock-up, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x80) != 0", lockup_weak),
    Node("lockup-corner", "Corner Lock-up", "corner",
         "corner lock-up on a slumped P2, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x100) != 0", lockup_weak),
    Node("hang", "Corner Hang", "lockup-corner",
         "P2 held upside down in the corner, P1 standing in reach",
         f"{f(D, 'state')} == 0x34 && {f(A, 'state')} == 1", ring_hang),
    Node("perched", "On Turnbuckle", "opponent-down",
         "A on the top-left turnbuckle, D down (held down)",
         f"{f(A, 'state')} == 0x0A && {f(A, 'step')} == 3 && {f(D, 'state')} == 0x31",
         perched),
    Node("ring-apron", "Opponent on Apron", "grapple-range",
         "A in the ring, D on the right-hand apron, in reach across the ropes",
         f"{f(A, 'location')} == 1 && {f(D, 'location')} == 2 && {f(A, 'opp_distance')} < 90",
         ring_apron),
    Node("apron-ring", "P1 on Apron", "grapple-range",
         "P1 on the right-hand apron, P2 in the ring, in reach",
         f"{f(A, 'location')} == 2 && {f(D, 'location')} == 1 && {f(A, 'opp_distance')} < 90",
         apron_ring),
    Node("apron-both", "Both on Apron", "ring-apron",
         "both on the right-hand apron",
         f"{f(A, 'location')} == 2 && {f(D, 'location')} == 2 && {f(A, 'opp_distance')} < 100",
         apron_both),
    Node("apron-floor", "Apron over Floor", "apron-both",
         "P1 on the right-hand apron, P2 on the floor below",
         f"{f(A, 'location')} == 2 && {f(D, 'location')} == 4", apron_floor),
    Node("floor-apron", "P1 on Floor, P2 on Apron", "apron-both",
         "P1 on the floor, P2 on the right-hand apron",
         f"{f(A, 'location')} == 4 && {f(D, 'location')} == 2", floor_apron),
    Node("ring-floor", "Opponent on Floor", "ring-apron",
         "P1 in the ring, P2 on the floor beyond the right-hand side",
         f"{f(A, 'location')} == 1 && {f(D, 'location')} == 4", ring_floor),
    Node("floor-both", "Both on Floor", "ring-floor",
         "both on the floor on the right-hand side, apart",
         standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4", floor_both),
    Node("floor-barricade", "Opponent at Barricade", "floor-both",
         "both on the floor, P2's back to the right-hand barricade, P1 in reach",
         standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4 && {f(D, 'x')} > 470"
         + f" && {f(A, 'opp_distance')} < 75", floor_barricade),
    Node("floor-ramp", "On Ramp", "floor-both",
         "both standing on the entrance ramp; poked positions",
         standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4"
         + f" && {f(A, 'z')} > 1520 && {f(D, 'z')} > 1520", ramp),
    Node("steps", "At Ring Steps", "floor-both",
         "P1 at the ring steps, P2 nearby; poked positions",
         standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4"
         + f" && {f(A, 'x')} > 250 && {f(A, 'x')} < 400 && {f(A, 'z')} > 250 && {f(A, 'z')} < 400",
         steps),
    Node("table-near", "Near Announce Table", None,
         "both standing on the floor just short of the announce table, in reach; D's back to the table",
         standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4"
         + f" && {f(A, 'opp_distance')} < 80"
         + f" && {f(D, 'z')} < -440 && {f(D, 'z')} > -520"
         + f" && {f(A, 'z')} < -380 && {f(A, 'z')} > -480 && {f(A, 'z')} > {f(D, 'z')}"
         + f" && {f(D, 'x')} > -80 && {f(D, 'x')} < 80", near_table),
    Node("table-top", "On Announce Table", "table-near",
         "P1 standing on the announce table, P2 on the floor beside it",
         f"{f(A, 'state')} == 1 && ({f(A, 'location')} & 0x60) == 0x60 && {f(D, 'location')} == 4", on_table),
    Node("weapon-p1", "Holding Weapon", "floor-both",
         "P1 holding a crowd weapon, P2 in reach, both on the floor",
         standing(A, D) + f" && ({f(A, 'weapon_flags')} & 1) != 0 && {f(A, 'location')} == 4 && {f(D, 'location')} == 4"
         + f" && {f(A, 'opp_distance')} < 85", weapon),
    Node("weapon-p2", "Opponent Holding Weapon", "floor-both",
         "P2 holding a crowd weapon, P1 in reach, both on the floor",
         standing(A, D) + f" && ({f(D, 'weapon_flags')} & 1) != 0 && {f(A, 'location')} == 4 && {f(D, 'location')} == 4"
         + f" && {f(A, 'opp_distance')} < 85", weapon_opponent),
    Node("special-p1", "Special Ready", "grapple-range",
         "A in SPECIAL (spirit full), D standing in reach",
         standing(A, D) + f" && ({f(A, 'spirit')} == 100) && {f(A, 'opp_distance')} < 75"
         + f" && ({f(A, 'meter_flags')} & 2) != 0", special),
    Node("low-health-p2", "Low Health", "grapple-range",
         "D's health 5, standing in A's reach",
         standing(A, D) + f" && {f(D, 'health')} <= 5 && {f(A, 'opp_distance')} < 75", low_health),
    Node("floor-ring", "P1 on Floor", "apron-ring",
         "P1 on the floor, P2 in the ring",
         f"{f(A, 'location')} == 4 && {f(D, 'location')} == 1", floor_ring),
    Node("run-p2", "Opponent Running", "lockup-front-weak",
         "P2 whipped and running at the ropes, P1 standing",
         f"{f(A, 'state')} == 1 && {f(D, 'state')} == 3 && " + in_ring(A, D),
         run_p2, optional=True),
]


def find_child(project: Path, parent: str, title: str, have=None):
    have = have if have is not None else headers(project)
    for h in have:
        if h.get("parent") == parent and h.get("title") == title and "hub" in h.get("tags", "").split():
            return h
    return None


def parent_id_for(project: Path, root: str, key: str | None, have) -> str | None:
    if key is None:
        return root
    node = next((n for n in HUBS if n.key == key), None)
    if node is None:
        return None
    chain = []
    cur = node
    while cur is not None:
        chain.append(cur)
        cur = next((n for n in HUBS if n.key == cur.parent), None)
    pid = root
    for n in reversed(chain):
        old = find_child(project, pid, n.title, have)
        if old is None:
            return None
        pid = old["id"]
    return pid


def delete_segment(project: Path, id_: str) -> None:
    if any(h.get("parent") == id_ for h in headers(project)):
        raise RuntimeError(f"{id_[:8]} still has child segments")
    p = Path(project) / "segments" / f"{id_}.segment"
    if p.exists():
        p.unlink()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--project", default=str(PROJECT))
    ap.add_argument("--dj", default=None)
    ap.add_argument("--log", default=None)
    ap.add_argument("--only", action="append", default=[])
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--rebuild", action="store_true")
    a = ap.parse_args()
    project = Path(a.project)
    root = resolve(project, "exhibition")
    hubs = [h for h in HUBS if not a.only or h.key in a.only]
    if a.list:
        have = headers(project)
        for h in hubs:
            pid = parent_id_for(project, root, h.parent, have)
            old = find_child(project, pid, h.title, have) if pid else None
            print(("have  " if old else "new   ") + h.title)
        return 0
    save = not a.dry
    with Dj(a.dj or find_dj(), project, allow="save" if save else "draft", log=a.log) as dj:
        bot = Bot(dj)
        failed = 0
        for h in hubs:
            have = headers(project)
            if h.parent is None:
                parent_id = root
            else:
                pnode = next((n for n in HUBS if n.key == h.parent), None)
                if pnode is None:
                    print(f"node: {h.title}\n  FAILED: unknown parent {h.parent}")
                    failed += 1
                    continue
                parent_id = parent_id_for(project, root, h.parent, have)
            if parent_id is None:
                print(f"node: {h.title}\n  FAILED: parent not built")
                failed += 1
                continue
            old = find_child(project, parent_id, h.title, have)
            if old and not a.rebuild and not a.dry:
                print(f"node: {h.title}\n  exists {old['id'][:8]}")
                continue
            if old and a.rebuild and any(x.get("parent") == old["id"] for x in have):
                print(f"node: {h.title}\n  FAILED: child segments exist")
                failed += 1
                continue
            print(f"node: {h.title} (parent {parent_id[:8]})")
            bot.open(parent_id, title=h.title)
            try:
                h.play(bot)
                ok = bool(bot.observe({"goal": h.goal})["goal"])
                if not ok:
                    raise RuntimeError("goal not met")
                print(f"  goal met at frame {bot.frame}")
                if not save:
                    bot.close(keep=False)
                    continue
                bot.close(keep=True)
                parent_h = next((x for x in have if x.get("id") == parent_id), {})
                poked = bot.poked or "poked" in parent_h.get("tags", "").split()
                tags = ["hub", "cfg-exhibition", *(["poked"] if poked else [])]
                edit_draft(project, bot.draft, h.title, tags,
                           {"nm-situation": h.situation, "nm-goal": h.goal}, bot.events)
                dj.call("save_draft", draft=bot.draft, title=h.title)
                if old:
                    delete_segment(project, old["id"])
            except Exception as e:
                try:
                    bot.close(keep=False)
                except Exception:
                    pass
                print(f"  FAILED: {type(e).__name__}: {e}")
                failed += 1
        print("failed: " + str(failed) if failed else "done")
        return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
