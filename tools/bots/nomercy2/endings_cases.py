"""How a match ends when nobody is pinned: the TKO, the count-out and the clock; and Ironman, where a fall
scores and play goes on.

The TKO needs health below 25 and a passed roll, so its setup lowers P2's health and each case sets the random
pool. The counts and the clock are moved on by a write once they have been seen to run.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, poke, rules  # noqa: E402
from nmbot.bot import HOLD_TICKS, Intent, OrderFailed  # noqa: E402
from nmbot.case import Case  # noqa: E402
from singles_cases import chances, f, lockup, slam, st, tap, together, until, wait, wr  # noqa: E402

TKO = "ac21500b-b6e1-41a7-8224-e059258760a8"         # Exhibition TKO & Count-Out P1vsP2 (match start)
IRONMAN = "f0113a63-66a1-4349-904e-2ca5c34154d2"     # Ironman P1vsP2 (match start)

COUNTS_LEFT = 0x16B594        # s32: counts left before a count-out
CLOCK = 0x16B930            # s32[2]: minutes, seconds
FALLS = 0x159218              # s32[4]: falls won

NEARLY = "tko-v1/in-reach-(nearly-beaten)"

REACH = "ironman-v1/in-reach-(ironman)"

CASES: list[Case] = []


def case(name, title, start, tags, goal, **kw):
    def add(play):
        def run(bot):
            bot.run(4)
            return play(bot, bot.player(1), bot.player(2))
        CASES.append(Case(name, title, start, run, tags=tags.split(), goal=goal, **kw))
        return play
    return add


def value(bot, addr: int, kind: str = "s32") -> int:
    return bot.observe({"_v": f"{kind}(RAM:{addr:#x})"})["_v"]


def beaten(bot):
    wait(bot, lambda: bot.observe({"_o": rules.MATCH_OVER})["_o"], 900, "the match is not over")


def tap_on(p, done, ticks: int, *buttons: str):
    """Taps the buttons in turn, two ticks each, until `done`."""
    start, i = p.bot.tick, 0
    while not done():
        if p.bot.tick - start > ticks:
            raise RuntimeError(f"P{p.port} still tapping after {ticks} ticks")
        yield Intent(hold=(buttons[i % len(buttons)],), ticks=1)
        yield Intent(ticks=1)
        i += 1


def as_far_as_it_goes(gen):
    """The order, whose own idea of where it ends is a little too strict here."""
    try:
        yield from gen
    except OrderFailed:
        pass


def cover(p, near: float = 100):
    """Down over the other for the pin, who then stays down for it."""
    yield from as_far_as_it_goes(p.approach_gen(near, 200))
    yield from tap("L")
    yield from until(p, lambda: p.opp.state == 0x45, 80, "no pin")
    poke.field(p.bot, p.opp.index, "escape", 900)


def tko_class(bot, slot: int, move: int, level: int = 5):
    """Makes one of the wrestler's moves able to knock out (record +0x0A), as other wrestlers' are."""
    poke.write_value(bot, 0xAA090 + 19728 * slot + 36 * move + 10, "s8", level)


# ---- the TKO --------------------------------------------------------------------------------------

@case("tko-low-health", "In Reach (Nearly Beaten)", TKO, "hub cfg-tko-v1 low-health", st(1, 1),
      extra={"nm-situation": "both standing in reach mid-ring, TKO on, P2's health under 10"})
def _(bot, p1, p2):
    poke.field(bot, 1, "health", 5)
    together(bot, (p1, p1.walk_gen(-35, 0, tol=10)), (p2, p2.walk_gen(35, 0, tol=10)))


def knock_out(bot, *steps, hold=False):
    """P1's strong strike, made one that knocks out."""
    tko_class(bot, 0, 186)
    poke.field(bot, 1, "health", 5)
    chances(bot)
    together(bot, (bot.player(1), *steps, tap("B", ticks=HOLD_TICKS)))
    wait(bot, lambda: bot.w[1].state == 0x2E, 120, "no TKO stagger")


@case("tko-strike", "TKO From A Strike", NEARLY, "tko strike strong match-end", st(None, 0x2E), end="match-over")
def _(bot, p1, p2):
    knock_out(bot)
    beaten(bot)


@case("tko-stays-in", "Gets Up From TKO Stagger", NEARLY, "tko strike strong mash", f"{st(None, 0x2E)} && {f(1, 'step')} == 7")
def _(bot, p1, p2):
    knock_out(bot)
    together(bot, (p2, until(p2, lambda: p2.me.step == 5, 300, "no count"), tap_on(p2, lambda: p2.me.step != 5, 100, "A", "B")))
    wait(bot, lambda: bot.w[1].state == 1, 300, "P2 does not stand")


@case("tko-finisher", "TKO From Finisher", NEARLY, "tko special finisher stick match-end", f"{st(None, 0x2E)} && {f(0, 'move_num')} == 70", end="match-over")
def _(bot, p1, p2):
    poke.field(bot, 0, "meter_flags", (bot.w[0].meter_flags & ~3) | 4)
    poke.raw(bot, 0, 0xB0, "s16", 900)
    together(bot, (p1, lockup(p1, strong=True)))
    poke.field(bot, 1, "health", 5)
    chances(bot)
    together(bot, (p1, lambda: iter([Intent(hold=(game.STICK,), ticks=3)])))
    wait(bot, lambda: bot.w[1].state == 0x2E, 500, "no TKO stagger")
    beaten(bot)


@case("tko-corner", "TKO In The Corner", TKO, "tko corner strike strong match-end", st(None, 0x2E), end="match-over")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(120, 120, tol=14)), (p2, p2.wait_task(30).gen))
    together(bot, (p1, lockup(p1), tap("C Down", "UP", "RIGHT")))
    wait(bot, lambda: bot.w[1].state == 0x18, 200, "not slumped in the corner")
    knock_out(bot, p1.approach_gen(70, 200))
    beaten(bot)


@case("tko-outside", "TKO Outside Does Not Count", TKO, "tko floor strike strong", st(None, 0x2E))
def _(bot, p1, p2):
    together(bot, (p1, p1.exit_ring_gen("right", "floor")), (p2, p2.exit_ring_gen("right", "floor")))
    together(bot, (p1, p1.approach_gen(70, 200)))
    knock_out(bot)


# ---- the count-out --------------------------------------------------------------------------------

@case("countout-loser", "Counted Out", TKO, "count-out floor match-end", f"{wr(0, 0, 's32')} == 0 && s32(RAM:{COUNTS_LEFT:#x}) == 1", end="match-over")
def _(bot, p1, p2):
    together(bot, (p2, p2.exit_ring_gen("right", "floor")), (p1, p1.walk_gen(150, 100, tol=14)))
    wait(bot, lambda: value(bot, COUNTS_LEFT) == 9, 150, "no count")
    bot.poke(COUNTS_LEFT, [2, 0, 0, 0])
    beaten(bot)


@case("countout-both", "Both Counted Out", TKO, "count-out floor draw match-end", f"s32(RAM:{COUNTS_LEFT:#x}) == 1", end="match-over")
def _(bot, p1, p2):
    together(bot, (p2, p2.exit_ring_gen("right", "floor")), (p1, p1.exit_ring_gen("left", "floor")))
    wait(bot, lambda: value(bot, COUNTS_LEFT) == 9, 150, "no count")
    bot.poke(COUNTS_LEFT, [2, 0, 0, 0])
    beaten(bot)


@case("countout-beaten", "Beats The Count", TKO, "count-out floor climb", f"{st(1, 0x6F)}")
def _(bot, p1, p2):
    together(bot, (p2, p2.exit_ring_gen("right", "floor"),
                   until(p2, lambda: value(bot, COUNTS_LEFT) == 8, 250, "no count"), p2.enter_ring_gen("right")),
             (p1, p1.walk_gen(0, 0, tol=14)))


@case("time-limit-draw", "Time Limit Draw", TKO, "time-limit draw match-end", "s32(RAM:0x16b930) == 4", end="match-over")
def _(bot, p1, p2):
    poke.write_value(bot, CLOCK, "s32", 4)
    poke.write_value(bot, CLOCK + 4, "s32", 55)
    together(bot, (p1, p1.walk_gen(-35, 0, tol=12)), (p2, p2.walk_gen(35, 0, tol=12)))
    beaten(bot)


# ---- Ironman: a fall scores and play goes on ------------------------------------------------------

def scored(slot: int) -> str:
    return f"s32(RAM:{FALLS + 4 * slot:#x}) == 1"


@case("ironman-low-health", "In Reach (Ironman)", IRONMAN, "hub cfg-ironman-v1 low-health", st(1, 1),
      extra={"nm-situation": "both standing in reach mid-ring, falls counted, P2's health under 10"})
def _(bot, p1, p2):
    poke.field(bot, 1, "health", 5)
    together(bot, (p1, p1.walk_gen(-35, 0, tol=10)), (p2, p2.walk_gen(35, 0, tol=10)))


@case("ironman-pin", "Pin Scores A Fall", REACH, "ironman pin fall", scored(0))
def _(bot, p1, p2):
    together(bot, (p1, slam(p1, "A", "UP")))
    poke.field(bot, 1, "escape", 900)
    together(bot, (p1, cover(p1)))
    wait(bot, lambda: value(bot, FALLS) == 1, 400, "no fall")


@case("ironman-tko", "TKO Scores A Fall", REACH, "ironman tko strike strong fall", scored(0))
def _(bot, p1, p2):
    knock_out(bot)
    wait(bot, lambda: value(bot, FALLS) == 1, 400, "no fall")


@case("ironman-count-out", "Count-Out Scores A Fall", IRONMAN, "ironman count-out floor fall", scored(0))
def _(bot, p1, p2):
    together(bot, (p2, p2.exit_ring_gen("right", "floor")), (p1, p1.walk_gen(0, 0, tol=14)))
    wait(bot, lambda: value(bot, COUNTS_LEFT) == 9, 150, "no count")
    bot.poke(COUNTS_LEFT, [1, 0, 0, 0])
    wait(bot, lambda: value(bot, FALLS) == 1, 300, "no fall")
    # The count starts again, so P2 comes back in.
    together(bot, (p2, p2.enter_ring_gen("right")))


@case("ironman-dq", "Disqualification Scores A Fall", IRONMAN, "ironman dq weapon floor fall", scored(1))
def _(bot, p1, p2):
    together(bot, (p1, p1.exit_ring_gen("right", "floor"), p1.crowd_weapon_gen("right"), as_far_as_it_goes(p1.enter_ring_gen("right"))),
             (p2, p2.walk_gen(60, 0, tol=14)))
    together(bot, (p1, p1.approach_gen(80, 300), tap("B")))
    wait(bot, lambda: value(bot, FALLS + 4) == 1, 200, "no disqualification")


def run_out(bot, *pairs):
    """The clock to its last five seconds."""
    poke.write_value(bot, CLOCK, "s32", 59)
    poke.write_value(bot, CLOCK + 4, "s32", 55)
    together(bot, *pairs)
    beaten(bot)


@case("ironman-lead", "Time Runs Out With A Lead", "ironman-v1/pin-scores-a-fall", "ironman time-limit match-end", f"{scored(0)} && s32(RAM:{CLOCK:#x}) == 59", end="match-over")
def _(bot, p1, p2):
    run_out(bot, (p1, p1.walk_gen(-120, 0, tol=14)), (p2, p2.walk_gen(60, 0, tol=14)))


@case("ironman-level", "Time Runs Out Level", IRONMAN, "ironman time-limit draw match-end", f"s32(RAM:{CLOCK:#x}) == 59", end="match-over")
def _(bot, p1, p2):
    run_out(bot, (p1, p1.walk_gen(-60, 0, tol=14)), (p2, p2.walk_gen(60, 0, tol=14)))
