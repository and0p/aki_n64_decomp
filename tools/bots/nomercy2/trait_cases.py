"""What changes with the wrestler: how he gets past a runner, into the ring and up a corner, and what running does.

The traits are written into the attributes of the exhibition match's own two (nmbot/moveset.py).
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import moveset as ms  # noqa: E402
from nmbot.bot import Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
import move_cases  # noqa: E402
from singles_cases import (APRON, FLOOR, IRISH_WHIP, NEUTRAL, chances, f, st, tap, together, until, wait, wr)  # noqa: E402

CASES: list[Case] = []


def case(name, title, start, tags, goal, **kw):
    deco = move_cases.case(name, title, start, tags, goal, **kw)

    def add(play):
        deco(play)
        CASES.append(move_cases.CASES.pop())
        return play
    return add


def anim(slot: int, *ids: int) -> str:
    return "(" + " || ".join(f"{wr(slot, 0xA6, 's16')} == {i}" for i in ids) + ")"


# ---- L at a whipped runner coming back -------------------------------------------------------------

def past_runner(name, title, trait, dirs, tags, leaps):
    @case(name, title, IRISH_WHIP, "whip runner evade l " + tags, f"{st(0x1D)} && {anim(0, 11976 if leaps else 11975)}")
    def _(bot, p1, p2):
        ms.traits(bot, 0, ms.RUNNER, trait)
        wait(bot, lambda: bot.w[1].state == 0x04, 60, "not at the ropes")
        bot.run(8)
        together(bot, (p1, tap("L", *dirs)))
        wait(bot, lambda: bot.w[0].state == 0x1D, 30, "no evade")


past_runner("runner-leapt", "Leap Over Runner", ms.LEAP_RUNNER, (), "leap", True)


@case("runner-no-evade", "L At Runner Without The Trait", IRISH_WHIP, "whip runner evade l", st(0x6B))
def _(bot, p1, p2):
    ms.traits(bot, 0, ms.RUNNER, 0)
    wait(bot, lambda: bot.w[1].state == 0x04, 60, "not at the ropes")
    bot.run(8)
    together(bot, (p1, tap("L")))
    wait(bot, lambda: bot.w[0].state == 0x6B, 30, "no evade")


# ---- in and out of the ring -------------------------------------------------------------------------

def entry(name, title, trait1, trait2, tags, anims):
    """P1 in from the right apron, P2 out over the far ropes (the nearest) and back in."""
    @case(name, title, APRON, "apron enter-ring " + tags, f"{anim(0, anims[0])}")
    def _(bot, p1, p2):
        ms.traits(bot, 0, ms.ENTRY, trait1)
        ms.traits(bot, 1, ms.ENTRY, trait2)
        def out_and_in(p, side):
            yield from p.exit_ring_gen(side, "apron")
            yield Intent(ticks=6)
            yield from p.enter_ring_gen(side)
        together(bot, (p2, out_and_in(p2, "top")), (p1, p1.enter_ring_gen("right")))


entry("entry-jump-over-top", "Jump In, And Over The Top", ms.ENTRY_JUMP, ms.ENTRY_OVER_TOP, "jump over-top", (12123, 12124))
entry("entry-leap-flip", "Leap In, And Flip In", ms.ENTRY_LEAP_FROG, ms.ENTRY_FLIP_OVER, "leap flip", (12125, 12126))
entry("entry-women-plain", "In Through The Ropes (Women, Plain)", ms.ENTRY_WOMEN, 0, "women", (12127, 12122))


@case("entry-over-top-from-floor", "Straight In From The Floor, Over The Top", FLOOR, "floor apron enter-ring over-top", st(0x6F))
def _(bot, p1, p2):
    """C-up held all the way from the floor: onto the apron and on into the ring without stopping."""
    ms.traits(bot, 0, ms.ENTRY, ms.ENTRY_OVER_TOP)
    ms.traits(bot, 1, ms.ENTRY, ms.ENTRY_WOMEN)
    def straight_in(p, x, z):
        yield from p.walk_gen(x, z, tol=14)
        yield from until(p, lambda: p.me.walls & 0xF00, 30, "no apron", hold=("LEFT",))
        yield from until(p, lambda: p.me.in_ring and p.me.state == 1, 200, "not in the ring", hold=("LEFT", "C Up"))
    together(bot, (p1, straight_in(p1, 300, 90)), (p2, straight_in(p2, 300, -90)))


# ---- up a corner -----------------------------------------------------------------------------------

def climb(name, title, trait, dive, tags, up):
    @case(name, title, NEUTRAL, "turnbuckle climb aerial " + tags, f"{st(0x0A)} && {anim(0, up)}")
    def _(bot, p1, p2):
        ms.traits(bot, 0, ms.CLIMB, trait)
        ms.give(bot, 0, 256, dive, 0)
        chances(bot, False)
        together(bot, (p1, p1.climb_gen("top-right")), (p2, p2.walk_gen(90, 90, tol=12)))
        wait(bot, lambda: bot.w[0].state == 1 or bot.w[0].state == 0x31, 200, "still in the air")


# A dive done with the back to the ring has the climb turned the other way round.
climb("climb-jump", "Jump Up The Corner", ms.PERCH_JUMP, 12170, "jump", 12087)
climb("climb-turned", "Climb The Corner Facing Out", ms.PERCH_CLIMB, 12160, "turned", 12084)
climb("climb-jump-turned", "Jump Up The Corner Facing Out", ms.PERCH_JUMP, 12160, "jump turned", 12085)


# ---- running ---------------------------------------------------------------------------------------

def run(p, *dirs):
    yield from tap("C Down", *dirs)
    yield from until(p, lambda: p.me.state == 3 and p.me.step == 2, 40, "no run")


@case("run-up-to-apron", "Run Up To Apron", FLOOR, "running floor apron", st(0x9B))
def _(bot, p1, p2):
    def up():
        yield from p1.walk_gen(430, 60, tol=14)
        yield from run(p1, "LEFT")
        yield from until(p1, lambda: p1.me.state == 0x9B, 80, "not up", hold=("C Up",))
    together(bot, (p1, up), (p2, p2.walk_gen(400, -120, tol=14)))
