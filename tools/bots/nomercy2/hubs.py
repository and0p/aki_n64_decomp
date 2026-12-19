#!/usr/bin/env python3
"""Rebuild the singles hubs from the clean match segment with the goal-based bot.

    python3 hubs.py --list
    python3 hubs.py --dry
    python3 hubs.py --rebuild
"""
from __future__ import annotations

import argparse
import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import Bot, Dj, find_dj, game  # noqa: E402
from nmbot import poke as poke_mod  # noqa: E402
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
class Hub:
    name: str  # short name for --only
    title: str
    situation: str
    goal: str
    play: object


def neutral(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-70, 0), p2.go_to(70, 0))


def grapple_range(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-10, 0), p2.go_to(50, 0))


def rear(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-10, 0), p2.go_to(50, 0))
    for name, value in (("state", 0x32), ("step", 0), ("escape", 900), ("facing", b.w[A].facing)):
        poke_mod.field(b, D, name, value)
    b.run_together(p1.wait_task(4))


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


def running(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-50, 0), p2.go_to(50, 0))
    b.run_together(p1.whip("right", follow="none"))


def corner(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-50, 0), p2.go_to(50, 0))
    b.run_together(p1.whip("UP+RIGHT", follow="none"))
    wait_for(b, lambda: b.w[D].state == 0x18 and b.w[D].step == 4, 120, "D slumped in the corner")
    poke_mod.field(b, D, "escape", 900)
    b.run_together(p1.approach_task(60))
    b.run_together(p1.wait_task(2))


def perched(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-150, 150), p2.go_to(-90, 90))
    b.run_together(p1.grapple_move("A", "none"))
    if b.w[D].state != 0x31:
        raise RuntimeError("perched: D not knocked down")
    poke_mod.field(b, D, "escape", 900)
    b.run_together(p1.climb("top-left"))


def ring_apron(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(195, 110), p2.go_to(265, 110, place="apron", allow="leave_ring"))


def apron_apron(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(265, 40, place="apron", allow="leave_ring"),
                   p2.go_to(265, 110, place="apron", allow="leave_ring"))


def ring_floor(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(120, 0), p2.go_to(342, 109, allow="leave_ring"))


def apron_floor(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(265, 54, place="apron", allow="leave_ring"),
                   p2.go_to(342, 109, allow="leave_ring"))


def floor(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(338, -130, allow="leave_ring"),
                   p2.go_to(342, 109, allow="leave_ring"))


def near_table(b):
    p1, p2 = b.players(1, 2)
    # Both stand on the floor just short of the table, D between A and the table.
    b.run_together(p1.go_to(-40, -432, allow="leave_ring"),
                   p2.go_to(0, -490, allow="leave_ring"))


def weapon(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(338, -130, allow="leave_ring"),
                   p2.go_to(342, 109, allow="leave_ring"))
    b.run_together(p1.crowd_weapon("right"))
    b.run_together(p1.approach_task(70))
    b.run_together(p1.wait_task(2))


def floor_feature(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(488, 57, allow="leave_ring"),
                   p2.go_to(500, 117, allow="leave_ring"))


def special(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-10, 0), p2.go_to(50, 0))
    poke_mod.field(b, A, "spirit", 100)
    poke_mod.field(b, A, "flags_ee", 0x02)
    poke_mod.field(b, A, "spirit_timer", 600)
    b.run_together(p1.wait_task(2))


def low_health(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(-10, 0), p2.go_to(50, 0))
    poke_mod.field(b, D, "health", 5)
    b.run_together(p1.wait_task(2))


def cpu(b):
    b.set_cpu((1, 2), True)


def at_ropes(b):
    p1, p2 = b.players(1, 2)
    b.run_together(p1.go_to(105, 0), p2.go_to(165, 0))


HUBS = [
    Hub("neutral", "Neutral", "everyone standing mid-ring, apart",
        standing(A, D) + " && " + in_ring(A, D) + f" && {f(A, 'opp_distance')} > 90 && {f(A, 'x')} > -120 && {f(D, 'x')} < 120", neutral),
    Hub("grapple-range", "Grapple Range", "A facing D in reach, mid-ring, nothing attempted",
        standing(A, D) + " && " + in_ring(A, D) + f" && {f(A, 'opp_distance')} < 75", grapple_range),
    Hub("rear", "Behind Opponent", "A behind D in reach (D dazed, its back to A), nothing attempted",
        f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x32 && {f(A, 'opp_distance')} < 80", rear),
    Hub("opponent-down", "Opponent Down", "D lying mid-ring (held down), A standing near",
        f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x31 && " + in_ring(A, D), opponent_down),
    Hub("running", "Opponent Running", "D whipped and running at the ropes, A standing",
        f"{f(A, 'state')} == 1 && {f(D, 'state')} == 3 && " + in_ring(A, D), running),
    Hub("corner", "Opponent in Corner", "D slumped in a corner (held there), A in reach",
        f"{f(A, 'state')} == 1 && {f(D, 'state')} == 0x18 && {f(A, 'opp_distance')} < 80", corner),
    Hub("perched", "On Turnbuckle", "A on the top-left turnbuckle, D down (held down) near it",
        f"{f(A, 'state')} == 0x0A && {f(A, 'step')} == 3 && {f(D, 'state')} == 0x31", perched),
    Hub("ring-apron", "Opponent on Apron", "A in the ring, D on the right-hand apron, in reach across the ropes",
        f"{f(A, 'location')} == 1 && {f(D, 'location')} == 2 && {f(A, 'opp_distance')} < 90", ring_apron),
    Hub("apron-apron", "Both on Apron", "both on the right-hand apron",
        f"{f(A, 'location')} == 2 && {f(D, 'location')} == 2 && {f(A, 'opp_distance')} < 100", apron_apron),
    Hub("ring-floor", "Opponent on Floor", "A in the ring, D on the floor beyond the right-hand side",
        f"{f(A, 'location')} == 1 && {f(D, 'location')} == 4", ring_floor),
    Hub("apron-floor", "Apron over Floor", "A on the right-hand apron, D on the floor below",
        f"{f(A, 'location')} == 2 && {f(D, 'location')} == 4", apron_floor),
    Hub("floor", "Both on Floor", "both on the floor on the right-hand side, apart",
        standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4", floor),
    Hub("near-table", "Near Announce Table", "both standing on the floor just short of the announce table, in reach; D's back to the table",
        standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4"
        + f" && {f(A, 'opp_distance')} < 80"
        + f" && {f(D, 'z')} < -440 && {f(D, 'z')} > -520"
        + f" && {f(A, 'z')} < -380 && {f(A, 'z')} > -480 && {f(A, 'z')} > {f(D, 'z')}"
        + f" && {f(D, 'x')} > -80 && {f(D, 'x')} < 80", near_table),
    Hub("weapon", "Holding Weapon", "A holding a crowd weapon, D in reach, both on the floor",
        standing(A, D) + f" && ({f(A, 'flags_ef')} & 1) != 0 && {f(A, 'location')} == 4 && {f(D, 'location')} == 4"
        + f" && {f(A, 'opp_distance')} < 85", weapon),
    Hub("floor-feature", "Opponent at Barricade", "both on the floor, D's back to the right-hand barricade, A in reach",
        standing(A, D) + f" && {f(A, 'location')} == 4 && {f(D, 'location')} == 4 && {f(D, 'x')} > 470"
        + f" && {f(A, 'opp_distance')} < 75", floor_feature),
    Hub("special", "Special Ready", "A in SPECIAL (spirit full), D standing in reach",
        standing(A, D) + f" && ({f(A, 'spirit')} == 100) && {f(A, 'opp_distance')} < 75"
        + f" && ({f(A, 'flags_ee')} & 2) != 0", special),
    Hub("low-health", "Low Health", "D's health 5, standing in A's reach",
        standing(A, D) + f" && {f(D, 'health')} <= 5 && {f(A, 'opp_distance')} < 75", low_health),
    Hub("cpu", "CPU vs CPU", "both slots handed to the CPU at the bell",
        f"({f(A, 'flags_e9')} & 8) != 0 && ({f(D, 'flags_e9')} & 8) != 0", cpu),
    Hub("at-ropes", "Opponent at Ropes", "D's back to the ropes, A in reach",
        standing(A, D) + " && " + in_ring(A, D) + f" && {f(D, 'x')} > 150 && {f(D, 'z')} > -40"
        + f" && {f(D, 'z')} < 40 && {f(A, 'opp_distance')} < 75", at_ropes),
]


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
    hubs = [h for h in HUBS if not a.only or h.name in a.only]
    project = Path(a.project)
    match = resolve(project, "singles")
    have = headers(project)
    if a.list:
        for h in hubs:
            old = next((x for x in have if x.get("parent") == match and x.get("title") == h.title and "hub" in x.get("tags", "").split()), None)
            print(("have  " if old else "MISS  ") + h.title)
        return 0
    save = not a.dry
    with Dj(a.dj or find_dj(), project, allow="save" if save else "draft", log=a.log) as dj:
        bot = Bot(dj)
        failed = 0
        for h in hubs:
            have = headers(project)
            old = next((x for x in have if x.get("parent") == match and x.get("title") == h.title and "hub" in x.get("tags", "").split()), None)
            if old and not a.rebuild and not a.dry:
                continue
            if old and a.rebuild and any(x.get("parent") == old["id"] for x in have):
                print(f"hub: {h.title}\n  FAILED: child segments exist")
                failed += 1
                continue
            print(f"hub: {h.title}")
            bot.open(match, title=h.title)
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
                tags = ["hub", "cfg-singles", *(["poked"] if bot.poked else [])]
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
