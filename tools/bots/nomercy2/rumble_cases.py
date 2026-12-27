"""The Royal Rumble: over the top, pinned, the next one in, and the last one standing.

All four slots are played, and a newcomer is played by the pad of the slot he takes, so no CPU is involved. As
the match starts P1 faces P4 and P2 faces P3, so those are the pairs.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import poke  # noqa: E402
from nmbot.bot import HOLD_TICKS, Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
from endings_cases import beaten, cover  # noqa: E402
from singles_cases import chances, f, slam, tap, together, until, wait  # noqa: E402

RUMBLE = "ae1ecad8-6ca6-4c2d-a05e-cffbd2b30f00"      # Royal Rumble P1vP2vP3vP4 (match start)
ENTRANT_NEXT = 0x159214       # s32: the next entrant (4), up to the count (8)
OUT = 0x01                    # end_flags +0x94

CASES: list[Case] = []


def case(name, title, start, tags, goal, **kw):
    def add(play):
        def run(bot):
            bot.run(4)
            return play(bot, *(bot.player(p) for p in (1, 2, 3, 4)))
        CASES.append(Case(name, title, start, run, tags=tags.split(), goal=goal, **kw))
        return play
    return add


def over_the_top(p, victim):
    """The other knocked over the ropes behind him by a strong strike (these rules allow no throw or whip out)."""
    def lined_up():
        dx, dz = abs(victim.me.x - p.me.x), abs(victim.me.z - p.me.z)
        return victim.me.state == 1 and max(abs(victim.me.x), abs(victim.me.z)) > 178 and min(dx, dz) < 9 and max(dx, dz) < 80
    yield from until(p, lined_up, 200, "not at the ropes")
    yield Intent(ticks=6)
    chances(p.bot)
    yield from tap("B", ticks=HOLD_TICKS)
    yield from until(p, lambda: victim.me.state == 0x70, 80, "not over the ropes")


@case("rumble-over", "Thrown Over The Top (Next Entrant)", RUMBLE, "rumble over-the-top elimination entrant", f"{f(3, 'state')} == 0xa3", newcomers=True)
def _(bot, p1, p2, p3, p4):
    together(bot, (p1, p1.walk_gen(125, 0, tol=8), over_the_top(p1, p4)), (p4, p4.walk_gen(192, 0, tol=8)),
             (p2, p2.walk_gen(-170, -80, tol=12)), (p3, p3.walk_gen(-170, 80, tol=12)))
    wait(bot, lambda: bot.w[3].state == 0xA3, 600, "no next entrant")
    wait(bot, lambda: bot.w[3].state == 1, 900, "the entrant is not in")


@case("rumble-pin", "Pinned (Next Entrant)", RUMBLE, "rumble pin elimination entrant", f"{f(3, 'state')} == 0xa3", newcomers=True)
def _(bot, p1, p2, p3, p4):
    together(bot, (p1, p1.walk_gen(-60, 0, tol=12)), (p4, p4.walk_gen(10, 0, tol=12)),
             (p2, p2.walk_gen(-170, -80, tol=12)), (p3, p3.walk_gen(-170, 80, tol=12)))
    poke.field(bot, 3, "health", 5)
    together(bot, (p1, slam(p1, "A", "UP")))
    poke.field(bot, 3, "escape", 900)
    together(bot, (p1, cover(p1)))
    wait(bot, lambda: bot.w[3].state == 0xA3, 1200, "no next entrant")
    wait(bot, lambda: bot.w[3].state == 1, 900, "the entrant is not in")


@case("rumble-two-out", "Two Thrown Out At Once", RUMBLE, "hub cfg-rumble-v1", f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {f(3, 'location')} == 4 && {f(2, 'location')} == 4",
      extra={"nm-situation": "no entrants left: P3 and P4 out on the floor, P1 and P2 the last two in the ring"})
def _(bot, p1, p2, p3, p4):
    bot.poke(ENTRANT_NEXT, [8, 0, 0, 0])
    together(bot, (p1, p1.walk_gen(125, -60, tol=8), over_the_top(p1, p4)), (p4, p4.walk_gen(192, -60, tol=8)),
             (p2, p2.walk_gen(-60, 125, tol=8), over_the_top(p2, p3)), (p3, p3.walk_gen(-60, 192, tol=8)))
    wait(bot, lambda: all(bot.w[s].state == 1 for s in range(4)), 900, "not settled")


@case("rumble-last", "Last One Standing", "rumble-v1/two-thrown-out-at-once", "rumble over-the-top elimination match-end", f"{f(1, 'location')} == 4", end="match-over")
def _(bot, p1, p2, p3, p4):
    together(bot, (p1, tap("C Right"), p1.walk_gen(-60, 125, tol=8), over_the_top(p1, p2)), (p2, p2.walk_gen(-60, 192, tol=8)))
    beaten(bot)
