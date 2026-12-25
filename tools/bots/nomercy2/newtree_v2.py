#!/usr/bin/env python3
"""Build the v2 category-first exhibition setup tree under its own root.

The v1 and old singles root segments were removed after the replay backup; their remaining
children are not touched.
Every segment gets a 4-frame sync buffer before its setup.
"""
from __future__ import annotations

import argparse
import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import newtree  # noqa: E402
from newtree import A, D, f, standing, in_ring, wait_for  # noqa: E402
from nmbot import Bot, Dj, find_dj, game  # noqa: E402
from nmbot import poke as poke_mod  # noqa: E402
from nmbot.case import edit_draft  # noqa: E402
from refs import headers, resolve  # noqa: E402

PROJECT = Path(__file__).resolve().parents[3] / "games" / "nomercy" / "replays"
BUFFER = 4
# Dazed's timer. The state wakes after ~escape + 25 frames, so 240 is
# about 8.9 seconds; 900 was about 30.8 seconds.
DAZED_ESCAPE = 240


@dataclass
class Node:
    key: str
    title: str
    parent: str | None
    situation: str
    goal: str
    play: object
    optional: bool = False


def add_buffer(bot):
    bot.run_together(bot.player(1).wait_task(BUFFER))


# ---- direct feature categories from the match -----------------------------------------


def ring_neutral(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-70, 0), p2.go_to(70, 0))


def ring_grapple(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-10, 0), p2.go_to(50, 0))


def ring_rear(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-10, 0), p2.go_to(50, 0))
    for name, value in (("state", 0x32), ("step", 0), ("escape", 900), ("facing", b.w[A].facing)):
        poke_mod.field(b, D, name, value)
    b.run_together(p1.wait_task(4))


def ring_dazed(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-10, 0), p2.go_to(50, 0))
    facing_to_p1 = (b.w[A].facing + 2048) & 0xFFF
    for name, value in (("state", 0x32), ("step", 0), ("escape", DAZED_ESCAPE), ("facing", facing_to_p1)):
        poke_mod.field(b, D, name, value)
    b.run_together(p1.wait_task(4))


def ring_down(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-50, 0), p2.go_to(50, 0))
    b.run_together(p1.grapple_move("A", "none"))
    if b.w[D].state != 0x31:
        raise RuntimeError("ring-down: D not knocked down")
    poke_mod.field(b, D, "escape", 900)
    wait_for(b, lambda: p1.wrestler.standing, 120, "A standing")
    b.run_together(p1.go_to(b.w[D].cx - 40, b.w[D].cz, tol=40))
    b.run_together(p1.wait_task(2))


def ring_corner(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-50, 0), p2.go_to(50, 0))
    b.run_together(p1.whip("UP+RIGHT", follow="none"))
    wait_for(b, lambda: b.w[D].state == 0x18 and b.w[D].step == 4, 120, "D slumped in the corner")
    poke_mod.field(b, D, "escape", 900)
    b.run_together(p1.approach_task(60))
    b.run_together(p1.wait_task(2))


def ring_ropes(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(105, 0), p2.go_to(165, 0))


def ring_turnbuckle(b):
    p1, p2 = b.players(1, 2)
    # P1 stands with its back to the top-left turnbuckle; P2 stands a couple
    # feet in front, facing P1.  The P2 step toward P1 gives P2 its facing.
    b.run_together(p1.go_to(-200, 200), p2.go_to(-130, 130))
    b.run_together(p2.go_to(-140, 140))
    poke_mod.field(b, A, "facing", (b.w[D].facing + 2048) & 0xFFF)
    b.run_together(p1.wait_task(2))


def turnbuckle_standing(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.climb("top-left"))


def turnbuckle_downed(b):
    p1, p2 = b.players(1, 2)
    # Poke P2's health so the slam leaves a long down time without poking escape.
    poke_mod.field(b, D, "health", 40)
    b.run_together(p1.grapple_move("A", "up"))
    if b.w[D].state != 0x31:
        raise RuntimeError("turnbuckle-downed: D not knocked down")
    wait_for(b, lambda: b.w[D].state == 0x31 and (b.w[D].action_flags & 0x08) and b.w[D].step >= 2,
             120, "D truly lying on its back")
    b.run_together(p1.climb("top-left"))


def turnbuckle_outside(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p2.go_to(-330, 100, allow="leave_ring"))
    b.run_together(p1.climb("top-left"))


def ring_special(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-10, 0), p2.go_to(50, 0))
    poke_mod.field(b, A, "spirit", 100)
    poke_mod.field(b, A, "meter_flags", 0x02)
    poke_mod.field(b, A, "spirit_timer", 600)
    b.run_together(p1.wait_task(2))


def ring_low_health(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-10, 0), p2.go_to(50, 0))
    poke_mod.field(b, D, "health", 5)
    b.run_together(p1.wait_task(2))


def apron(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(265, 110, place="apron", allow="leave_ring"), p2.go_to(195, 110))


def floor(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(338, -130, allow="leave_ring"),
                   p2.go_to(342, 109, allow="leave_ring"))


def weapon(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(338, -130, allow="leave_ring"),
                   p2.go_to(342, 109, allow="leave_ring"))
    b.run_together(p1.crowd_weapon("right"))
    b.run_together(p1.approach_task(70))
    b.run_together(p1.wait_task(2))


def table(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-40, -432, allow="leave_ring"),
                   p2.go_to(0, -490, allow="leave_ring"))


# ---- setups under categories ----------------------------------------------------------


def front_weak(b):
    newtree.lockup_weak(b)


def front_strong(b):
    newtree.lockup_strong(b)


def rear_lockup(b):
    newtree.lockup_weak(b)


def rear_lockup_strong(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.task(newtree.start_lockup_gen(p1, True)))
    b.run_together(p1.wait_task(2))


def corner_lockup(b):
    newtree.lockup_weak(b)


def corner_lockup_strong(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.task(newtree.start_lockup_gen(p1, True)))
    b.run_together(p1.wait_task(2))


def corner_hang(b):
    newtree.ring_hang(b)


def barricade(b):
    newtree.floor_barricade(b)


def on_table(b):
    newtree.on_table(b)


# ---- tree -----------------------------------------------------------------------------

HUBS = [
    Node("ring-neutral", "Neutral", None,
         "P1 and P2 apart mid-ring; clean neutral ring setup",
         standing(A, D) + " && " + in_ring(A, D) + f" && {f(A, 'opp_distance')} > 90 && {f(A, 'x')} > -120 && {f(D, 'x')} < 120",
         ring_neutral),
    Node("ring-grapple", "Grapple", None,
         "P1 and P2 in reach mid-ring; clean close-ring setup",
         standing(A, D) + " && " + in_ring(A, D) + f" && {f(A, 'opp_distance')} < 75",
         ring_grapple),
    Node("ring-rear", "Rear", None,
         "P1 behind a dazed P2, back to P1, in reach",
         f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x32 && {f(A, 'opp_distance')} < 80",
         ring_rear),
    Node("ring-down", "Down", None,
         "P2 lying mid-ring (held down), P1 standing near",
         f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x31 && " + in_ring(A, D),
         ring_down),
    Node("ring-corner", "Corner", None,
         "P2 slumped in a corner (held there), P1 in reach",
         f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x18 && {f(A, 'opp_distance')} < 80",
         ring_corner),
    Node("ring-ropes", "Ropes", None,
         "P2 at the ropes, P1 in reach",
         standing(A, D) + " && " + in_ring(A, D) + f" && {f(D, 'x')} > 150 && {f(D, 'z')} > -40"
         + f" && {f(D, 'z')} < 40 && {f(A, 'opp_distance')} < 75", ring_ropes),
    Node("ring-turnbuckle", "Turnbuckle", None,
         "P1 standing with its back to the top-left turnbuckle, P2 standing a couple feet in front",
         standing(A, D) + " && " + in_ring(A, D)
         + f" && {f(A, 'x')} < -185 && {f(A, 'z')} > 185"
         + f" && {f(D, 'x')} > {f(A, 'x')} && {f(D, 'z')} < {f(A, 'z')}"
         + f" && {f(A, 'opp_distance')} > 50 && {f(A, 'opp_distance')} < 110",
         ring_turnbuckle),
    Node("turnbuckle-standing", "Opponent Standing", "ring-turnbuckle",
         "P1 perched on the top-left turnbuckle, P2 standing in the ring",
         f"{f(A, 'state')} == 0x0A && {f(A, 'step')} == 3 && {f(D, 'state')} == 1"
         + f" && {f(D, 'location')} == 1", turnbuckle_standing),
    Node("turnbuckle-downed", "Opponent Downed", "ring-turnbuckle",
         "P1 perched on the top-left turnbuckle, P2 lying on its back in the ring",
         f"{f(A, 'state')} == 0x0A && {f(A, 'step')} == 3 && {f(D, 'state')} == 0x31"
         + f" && ({f(D, 'action_flags')} & 8) != 0 && {f(D, 'step')} >= 2"
         + " && (u16(RAM:0x159d72) & 1) == 0", turnbuckle_downed),
    Node("turnbuckle-outside", "Opponent Outside", "ring-turnbuckle",
         "P1 perched on the top-left turnbuckle, P2 standing on the floor outside the ring",
         f"{f(A, 'state')} == 0x0A && {f(A, 'step')} == 3 && {f(D, 'state')} == 1"
         + f" && {f(D, 'location')} == 4", turnbuckle_outside),
    Node("ring-dazed", "Dazed", None,
         "P2 dazed on its feet, P1 in reach",
         f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x32 && {f(A, 'opp_distance')} < 80",
         ring_dazed),
    Node("ring-special", "Special", None,
         "P1 in SPECIAL (spirit full), P2 standing in reach",
         standing(A, D) + f" && ({f(A, 'spirit')} == 100) && {f(A, 'opp_distance')} < 75"
         + f" && ({f(A, 'meter_flags')} & 2) != 0", ring_special),
    Node("ring-low-health", "Low Health", None,
         "P2's health 5, standing in P1's reach",
         standing(A, D) + f" && {f(D, 'health')} <= 5 && {f(A, 'opp_distance')} < 75",
         ring_low_health, optional=True),
    Node("apron", "Apron", None,
         "P1 on the right-hand apron, P2 in the ring, in reach",
         f"{f(A, 'location')} == 2 && {f(D, 'location')} == 1 && {f(A, 'opp_distance')} < 90",
         apron),
    Node("floor", "Floor", None,
         "P1 and P2 both on the right-hand floor, apart",
         standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4", floor),
    Node("weapon", "Weapon", None,
         "P1 holding a crowd weapon, P2 in reach, both on the floor",
         standing(A, D) + f" && ({f(A, 'weapon_flags')} & 1) != 0 && {f(A, 'location')} == 4"
         + f" && {f(D, 'location')} == 4 && {f(A, 'opp_distance')} < 85", weapon),
    Node("table", "Table", None,
         "both standing on the floor just short of the announce table, in reach; D's back to the table",
         standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4"
         + f" && {f(A, 'opp_distance')} < 80"
         + f" && {f(D, 'z')} < -440 && {f(D, 'z')} > -520"
         + f" && {f(A, 'z')} < -380 && {f(A, 'z')} > -480 && {f(A, 'z')} > {f(D, 'z')}"
         + f" && {f(D, 'x')} > -80 && {f(D, 'x')} < 80", table),
    Node("front-lockup-weak", "Front Lock-up Weak", "ring-grapple",
         "front weak lock-up, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x04) == 0 && ({f(A, 'grapple_flags')} & 0x80) == 0"
         + f" && ({f(A, 'grapple_flags')} & 0x100) == 0", front_weak),
    Node("front-lockup-strong", "Front Lock-up Strong", "ring-grapple",
         "front strong lock-up, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x04) != 0 && ({f(A, 'grapple_flags')} & 0x80) == 0"
         + f" && ({f(A, 'grapple_flags')} & 0x100) == 0", front_strong),
    Node("rear-lockup", "Rear Lock-up", "ring-rear",
         "rear lock-up, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x80) != 0", rear_lockup),
    Node("rear-lockup-strong", "Rear Lock-up Strong", "ring-rear",
         "rear strong lock-up, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x80) != 0 && ({f(A, 'grapple_flags')} & 0x04) != 0",
         rear_lockup_strong),
    Node("corner-lockup", "Corner Lock-up", "ring-corner",
         "corner lock-up on a slumped P2, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x100) != 0", corner_lockup),
    Node("corner-lockup-strong", "Corner Lock-up Strong", "ring-corner",
         "strong corner lock-up on a slumped P2, A at step 2",
         f"{f(A, 'state')} == 0x51 && {f(A, 'step')} == 2 && {f(D, 'state')} == 0x52"
         + f" && ({f(A, 'grapple_flags')} & 0x100) != 0 && ({f(A, 'grapple_flags')} & 0x04) != 0",
         corner_lockup_strong),
    Node("corner-hang", "Corner Hang", "corner-lockup",
         "P2 held upside down in the corner, P1 standing in reach",
         f"{f(D, 'state')} == 0x34 && {f(A, 'state')} == 1", corner_hang),
    Node("barricade", "Barricade", "floor",
         "both on the floor, P2's back to the right-hand barricade, P1 in reach",
         standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4 && {f(D, 'x')} > 470"
         + f" && {f(A, 'opp_distance')} < 75", barricade),
    Node("on-table", "On Announce Table", "table",
         "P1 standing on the announce table, P2 on the floor beside it",
         f"{f(A, 'state')} == 1 && ({f(A, 'location')} & 0x60) == 0x60 && {f(D, 'location')} == 4", on_table),
]


def find_child(project: Path, parent: str, title: str, have=None):
    return newtree.find_child(project, parent, title, have)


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
    root = resolve(project, "exhibition-v2")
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
                add_buffer(bot)
                h.play(bot)
                ok = bool(bot.observe({"goal": h.goal})["goal"])
                if not ok:
                    raise RuntimeError("goal not met")
                if bot.frame < 30:
                    raise RuntimeError(f"segment is only {bot.frame} frames; minimum is 30")
                print(f"  goal met at frame {bot.frame}")
                if not save:
                    bot.close(keep=False)
                    continue
                bot.close(keep=True)
                parent_h = next((x for x in have if x.get("id") == parent_id), {})
                poked = bot.poked or "poked" in parent_h.get("tags", "").split()
                tags = ["hub", "cfg-exhibition-v2", *(["poked"] if poked else [])]
                edit_draft(project, bot.draft, h.title, tags,
                           {"nm-situation": h.situation, "nm-goal": h.goal}, bot.events)
                dj.call("save_draft", draft=bot.draft, title=h.title)
                if old:
                    newtree.delete_segment(project, old["id"])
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
