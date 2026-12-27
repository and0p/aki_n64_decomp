"""The ring steps as a weapon, weapons handed in and out of the ring, and the dive off the top of the ladder."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import poke  # noqa: E402
from nmbot.bot import HOLD_TICKS, Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
import move_cases  # noqa: E402
from endings_cases import as_far_as_it_goes  # noqa: E402
from ladder_cases import LADDER_RUNG  # noqa: E402
from singles_cases import FLOOR, chances, f, st, tap, together, until, wait  # noqa: E402

CASES: list[Case] = []
STEPS = "be286af3-51e1-47c3-8049-bc907bbfe635"
HOLDING = f"({f(0, 'weapon_flags')} & 1) != 0"


def case(name, title, start, tags, goal, **kw):
    deco = move_cases.case(name, title, start, tags, goal, **kw)

    def add(play):
        deco(play)
        CASES.append(move_cases.CASES.pop())
        return play
    return add


@case("steps-in-hand", "Ring Steps In Hand", FLOOR, "hub floor steps weapon lift", f"{st(1, 1)} && {HOLDING}")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(368, 238, tol=10), lambda: tap("UP+LEFT", ticks=6), tap("C Left", "UP", "LEFT")),
             (p2, p2.walk_gen(400, 150, tol=14)))
    wait(bot, lambda: bot.w[0].state == 0x8C, 20, "no lift")
    wait(bot, lambda: bot.w[0].state == 1 and bot.w[0].weapon_flags & 1, 120, "nothing in hand")
    together(bot, (p1, p1.approach_gen(90)))


@case("steps-swing", "Ring Steps Strong Swing", STEPS, "floor steps weapon swing strong", st(0x27))
def _(bot, p1, p2):
    chances(bot, False)
    together(bot, (p1, tap("B", ticks=HOLD_TICKS)))
    wait(bot, lambda: bot.w[0].state == 0x27, 30, "no swing")


@case("steps-throw", "Ring Steps Thrown", STEPS, "floor steps weapon throw", st(0x8F))
def _(bot, p1, p2):
    chances(bot, False)
    together(bot, (p1, tap("C Left")))
    wait(bot, lambda: bot.w[0].state == 0x8F, 30, "no throw")


@case("steps-swing-blocked", "Ring Steps Taken Away", STEPS, "floor steps weapon counter timed-r", st(0x67, 0x66))
def _(bot, p1, p2):
    chances(bot)
    def take():
        yield from until(p2, lambda: p1.me.state == 0x26, 20, "no swing")
        yield Intent(ticks=TAKE_AT)
        yield from tap("R")
    together(bot, (p1, tap("B")), (p2, take))
    wait(bot, lambda: bot.w[0].state == 0x67, 20, "not taken away")


TAKE_AT = 14


@case("steps-downed", "Ring Steps On Downed", STEPS, "floor steps weapon downed", st(0x28, 0x63))
def _(bot, p1, p2):
    chances(bot)
    poke.field(bot, 1, "health", 40)
    together(bot, (p1, tap("B", ticks=HOLD_TICKS)))
    wait(bot, lambda: bot.w[1].state == 0x31 and bot.w[1].step == 3, 200, "P2 is not down")
    poke.field(bot, 1, "escape", 200)
    wait(bot, lambda: bot.w[0].state == 1, 100, "still swinging")
    together(bot, (p1, as_far_as_it_goes(p1.approach_gen(105, 200)), tap("B")))
    wait(bot, lambda: bot.w[1].state == 0x63, 60, "not hit")


@case("steps-running", "Running Ring Steps Strike", STEPS, "floor steps weapon running strike", st(0x08))
def _(bot, p1, p2):
    chances(bot, False)
    def charge():
        yield from p1.walk_gen(400, -120, tol=14)
        yield from tap("C Down", "UP")
        yield from until(p1, lambda: p1.me.state == 3 and p1.me.step == 2, 40, "no run")
        yield from until(p1, lambda: p1.me.opp_distance < 170, 60, "not there")
        yield from tap("B")
    together(bot, (p1, charge))
    wait(bot, lambda: bot.w[0].state == 0x08, 10, "no strike")


@case("steps-into-ring", "Ring Steps Taken Into Ring", STEPS, "floor steps weapon apron enter-ring swing", f"{f(0, 'location')} == 1 && {f(1, 'location')} == 1 && ({st(0x26)} || {st(0x27)})")
def _(bot, p1, p2):
    """Both get in, P1 with the steps in his hands; an exhibition match has no disqualification to fear."""
    chances(bot, False)
    together(bot, (p1, as_far_as_it_goes(p1.enter_ring_gen("right")), until(p1, lambda: p1.me.in_ring and p1.me.state == 1, 120, "not in")),
             (p2, p2.walk_gen(310, -10, tol=16), p2.enter_ring_gen("right"), p2.walk_gen(60, 60, tol=14)))
    together(bot, (p1, p1.approach_gen(85), tap("B")))
    wait(bot, lambda: bot.w[0].state in (0x26, 0x27), 20, "no swing")


@case("steps-in-and-out", "Ring Steps Put In Ring And Taken Back", STEPS, "floor steps weapon put-in pick-up c-left", st(0x91))
def _(bot, p1, p2):
    def at_ring():
        yield from p1.walk_gen(310, 60, tol=12)
        yield from until(p1, lambda: p1.me.walls & 0xF00, 30, "no ring side", hold=("LEFT",))
        yield from tap("C Left", "LEFT")
        yield from until(p1, lambda: p1.me.state == 0x8E, 10, "not put in")
        yield from until(p1, lambda: p1.me.state == 1, 120, "still at it")
        yield from until(p1, lambda: p1.me.walls & 0xF00, 30, "no ring side", hold=("LEFT",))
        yield from tap("C Left", "LEFT")
        yield from until(p1, lambda: p1.me.state == 0x91, 10, "no pick-up")
    together(bot, (p1, at_ring), (p2, p2.walk_gen(420, 0, tol=14)))
    wait(bot, lambda: bot.w[0].weapon_flags & 1, 90, "empty hands")


# ---- off the top of the ladder ----------------------------------------------------------------------

def ladder_dive(name, title, tags, goal, *walk):
    @case(name, title, LADDER_RUNG, "ladder top aerial " + tags, goal)
    def _(bot, p1, p2):
        chances(bot, False)
        def dive():
            yield from until(p1, lambda: p1.me.state == 0xB1, 200, "not at the top", hold=("UP",))
        together(bot, (p1, dive), (p2, *(w(p2) for w in walk)))
        together(bot, (p1, tap("A")))
        wait(bot, lambda: 0x79 <= bot.w[0].state <= 0x7D, 90, "no dive")


ladder_dive("ladder-dive", "Dive Off Top Of Ladder", "ring", f"{f(0, 'state')} == 0x79", lambda p: p.walk_gen(-140, 120, tol=12))
ladder_dive("ladder-dive-out", "Dive Off Top Of Ladder At One Outside", "floor", f"{f(0, 'state')} == 0x7A",
            lambda p: p.exit_ring_gen("left", "floor"))
