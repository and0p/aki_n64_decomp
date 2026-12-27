"""Flying moves the two of the exhibition match do not have, or only have one kind of: off the apron, the ropes, the
turnbuckle and at a man on a partner's shoulders. The moves are written into RAM (nmbot/moveset.py)."""
from __future__ import annotations

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import moveset, poke  # noqa: E402
from nmbot.bot import Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
from move_cases import case  # noqa: E402
import move_cases  # noqa: E402
from singles_cases import (APRON, FLOOR, NEUTRAL, chances, f, slam, st, tap, together, until, wait)  # noqa: E402

CASES: list[Case] = []
TAG = "94c9030e-6a11-43f6-bed2-a85701dd4e3b"

# has_move_a bits and the animations given (each the first of its list that shows something of its own)
FROM_APRON_STANDING, FROM_APRON_DOWNED, FROM_APRON_CARRIED = 0x20000, 0x40000, 0x400000
SPRINGBOARD, SLINGSHOT, RUNNING_FLYING = 0x1000, 0x2000, 0x80000
AT_CARRIED = 0x100000


def case(name, title, start, tags, goal, **kw):          # noqa: F811
    before = len(move_cases.CASES)
    deco = move_cases.case(name, title, start, tags, goal, **kw)

    def add(play):
        deco(play)
        CASES.append(move_cases.CASES.pop(before))
        return play
    return add


def give(bot, slot, move, anim, special=0):
    moveset.give(bot, slot, move, anim, 0)
    moveset.specials(bot, slot, special)


def finisher_mode(bot, slot, special):
    moveset.specials_b(bot, slot, special)
    poke.field(bot, slot, "meter_flags", bot.w[slot].meter_flags | 0x04)


def lie(bot, slot, ticks=420):
    """Keeps a man who is down there long enough to be reached."""
    poke.field(bot, slot, "escape", ticks)


def slam_down(p1, p2):
    yield from slam(p1, "A")
    yield from until(p1, lambda: p2.me.state == 0x31 and p2.me.step == 3, 60, "not lying")
    lie(p1.bot, p2.slot)


# ---- off the apron into the ring -----------------------------------------------------------------

@case("apron-spring-standing", "Springboard From Apron At Standing", APRON, "apron aerial springboard", f"{st(0x77)} && {f(0, 'move_num')} == 273")
def _(bot, p1, p2):
    give(bot, 0, 273, 12860, FROM_APRON_STANDING)
    chances(bot, False)
    together(bot, (p2, p2.walk_gen(120, bot.w[0].z, tol=9)))
    together(bot, (p1, tap("A", "LEFT")))
    wait(bot, lambda: bot.w[0].state == 0x77, 10, "no springboard")


SPRING_HIT = 20        # ticks (of two frames) from the start of the flight to just before it lands


def timed_r(p, other, state, ticks):
    """R at the moment the other's flight reaches him."""
    yield from until(p, lambda: other.me.state == state, 60, "no flight")
    yield Intent(ticks=ticks)
    yield Intent(hold=("R",), ticks=5)


@case("apron-spring-finisher", "Springboard From Apron (Special)", APRON, "apron aerial springboard special", f"{st(0x77)} && {f(0, 'move_num')} == 275")
def _(bot, p1, p2):
    give(bot, 0, 275, 12870)
    finisher_mode(bot, 0, 0x800)
    chances(bot, False)
    together(bot, (p2, p2.walk_gen(120, bot.w[0].z, tol=9)))
    together(bot, (p1, tap("A", "LEFT")))
    wait(bot, lambda: bot.w[0].state == 0x77, 10, "no springboard")


@case("apron-spring-caught", "Springboard From Apron Caught", APRON, "apron aerial springboard counter timed-r", f"{st(None, 0x4C)}")
def _(bot, p1, p2):
    give(bot, 0, 273, 12860, FROM_APRON_STANDING)
    together(bot, (p2, p2.walk_gen(120, bot.w[0].z, tol=9)))
    chances(bot)
    together(bot, (p1, tap("A", "LEFT")), (p2, timed_r(p2, p1, 0x77, SPRING_HIT)))
    wait(bot, lambda: bot.w[1].state == 0x4C, 10, "not caught")


@case("apron-spring-downed", "Springboard From Apron At Downed", NEUTRAL, "apron aerial springboard downed", f"{st(0x77)} && {f(0, 'move_num')} == 274")
def _(bot, p1, p2):
    give(bot, 0, 274, 12900, FROM_APRON_DOWNED)
    chances(bot, False)
    def go():
        yield from slam_down(p1, p2)
        yield from p1.exit_ring_gen("right", "apron")
        yield from p1.walk_gen(265, p2.me.z, tol=9)
        yield from tap("A", "LEFT")
    together(bot, (p1, go))
    wait(bot, lambda: bot.w[0].state == 0x77, 10, "no springboard")


# ---- off the ropes -----------------------------------------------------------------------------

@case("ropes-springboard-out", "Springboard Out At One Outside", FLOOR, "ropes aerial springboard floor", f"{st(0x72)} && {f(0, 'move_num')} == 268")
def _(bot, p1, p2):
    give(bot, 0, 268, 12670, SPRINGBOARD)
    chances(bot, False)
    together(bot, (p1, p1.enter_ring_gen("right"), p1.walk_gen(190, -60, tol=12)), (p2, p2.walk_gen(360, -60, tol=12)))
    together(bot, (p1, until(p1, lambda: p1.me.walls & 0xF00, 40, "no ropes", hold=("RIGHT",)), tap("A")))
    wait(bot, lambda: bot.w[0].state == 0x72, 10, "no springboard")


@case("ropes-slingshot-downed", "Slingshot Off Ropes At Downed", NEUTRAL, "ropes aerial downed", st(0x73))
def _(bot, p1, p2):
    give(bot, 0, 269, 12710, SLINGSHOT)
    def go():
        yield from slam_down(p1, p2)
        z = max(-120, min(120, p2.me.z))
        yield from p1.walk_gen(195, z, tol=9)
        yield from until(p1, lambda: p1.me.walls & 0xF00, 40, "no ropes", hold=("RIGHT",))
        yield from tap("A", "RIGHT")
    together(bot, (p1, go))
    wait(bot, lambda: bot.w[0].state == 0x73, 10, "no slingshot")


@case("run-flying", "Running Flying Move Off Ropes", NEUTRAL, "running ropes aerial", st(0x78))
def _(bot, p1, p2):
    give(bot, 0, 278, 12920, RUNNING_FLYING)
    chances(bot, False)
    def go():
        yield from p1.walk_gen(20, 0, tol=12)
        yield from tap("C Down", "RIGHT")
        yield from until(p1, lambda: p1.me.state == 3 and p1.me.step == 2, 40, "no run")
        yield from until(p1, lambda: p1.me.x >= 131, 60, "not at the ropes")
        yield from tap("A")
        yield from until(p1, lambda: p1.me.state == 0x78, 10, "no flying move")
    together(bot, (p1, go), (p2, p2.walk_gen(-110, 0, tol=12)))


# ---- off the turnbuckle ------------------------------------------------------------------------

PERCHED_AT_DOWNED = "exhibition-v2/turnbuckle-downed"


@case("perch-special-downed", "Special Dive At Downed", PERCHED_AT_DOWNED, "turnbuckle aerial downed special", f"{f(0, 'move_num')} == 262", held="A")
def _(bot, p1, p2):
    give(bot, 0, 262, 12410)
    finisher_mode(bot, 0, 0x400)
    lie(bot, 1)
    bot.release_on(1, "A")
    wait(bot, lambda: bot.w[0].move_num == 262 and bot.w[0].state in (0x7B, 0x7C), 30, "no dive")


@case("perch-dive-pin", "Dive At Downed Into Pin", PERCHED_AT_DOWNED, "turnbuckle aerial downed pin", st(0x44, 0x45), held="A", end="match-over")
def _(bot, p1, p2):
    moveset.give(bot, 0, 261, 12320)
    lie(bot, 1, 100)
    # The landing pins only a man it falls straight across.
    aim = int(math.atan2(p2.me.x - p1.me.x, p2.me.z - p1.me.z) / math.tau * 4096)
    poke.field(bot, 1, "facing", (aim + 1024) & 0xFFF)
    bot.release_on(1, "A")
    wait(bot, lambda: bot.w[0].state == 0x44, 200, "no pin")


# ---- at a man on the partner's shoulders ------------------------------------------------------------

def carried(bot, p1, p2, p3, dive, ready=()):
    """P1 lifts P3 onto his shoulders from behind while P2 gets ready on the apron, then dives at him."""
    poke.field(bot, 2, "health", 25)
    chances(bot)

    def carry():
        yield from p1.approach_gen(62, 300)
        yield from tap("A")
        yield from until(p1, lambda: p1.me.state == 0x51 and p1.me.step == 2, 80, "no lock-up")
        yield from p1._go_behind_gen()
        yield from tap("C Up")
        yield from until(p1, lambda: p1.me.state == 0x81 and p1.me.step == 2, 90, "he was not lifted")

    def fly():
        yield from until(p2, lambda: p1.me.state == 0x81 and p1.me.step == 2, 700, "nobody carried")
        for s in dive:
            yield from s
    together(bot, (p1, p1.walk_gen(-150, -110, tol=14)), (p3, p3.walk_gen(-60, -110, tol=14)), *([(p2, *ready)] if ready else []))
    together(bot, (p1, carry), (p2, fly))


@case("carried-dive-apron", "Partner Flies At Carried Man From Apron", TAG, "tag double-team aerial carried apron",
      f"{f(1, 'state')} == 0x77 && {f(1, 'move_num')} == 281")
def _(bot, p1, p2):
    give(bot, 1, 281, 12880, FROM_APRON_CARRIED)
    carried(bot, p1, p2, bot.player(3), [tap("A", "UP")], ready=[p2.walk_gen(-60, -265, tol=12)])
    wait(bot, lambda: bot.w[1].state == 0x77, 10, "no dive")


@case("carried-dive-corner", "Partner Dives At Carried Man From Turnbuckle", TAG,
      "tag double-team aerial carried turnbuckle", f"{f(1, 'move_num')} == 279")
def _(bot, p1, p2):
    moveset.specials(bot, 1, AT_CARRIED)
    carried(bot, p1, p2, bot.player(3), [tap("C Down", "LEFT"),
            until(p2, lambda: p2.me.state == 0x0A and p2.me.step == 3, 120, "not up", hold=("A",))])
    wait(bot, lambda: bot.w[1].move_num == 279, 20, "no dive")
