"""The cage match: up the wall, over the top, and what the one below can do about it.

On the wall the d-pad climbs (up, down, along). C-up at the top or bottom, or 21 ticks of the d-pad against it,
goes on: over the top (two goes of tapping A, B, L or R) or back into the ring. From below the opponent shakes
the wall (C-right), strikes (B) or yanks (A) the climber.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import poke  # noqa: E402
from nmbot.bot import HOLD_TICKS, Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
from singles_cases import chances, f, lockup, st, tap, together, until, wait  # noqa: E402

CAGE = "f4450743-4cb6-4b82-942f-3371cd62c11d"        # Cage Match P1vsP2 (match start)
HUB = "hub cfg-cage-v1"
ON_WALL = 0x400

CASES: list[Case] = []


def case(name, title, start, tags, goal, **kw):
    def add(play):
        def run(bot):
            bot.run(4)
            return play(bot, bot.player(1), bot.player(2))
        CASES.append(Case(name, title, start if start == CAGE else "cage-v1/" + start, run, tags=tags.split(), goal=goal, **kw))
        return play
    return add


# ---- steps on the cage --------------------------------------------------------------------------

def pause(ticks: int):
    yield Intent(ticks=ticks)


def up_the_wall(p, side: str = "LEFT"):
    """From the ropes of `side` onto the wall."""
    yield Intent(hold=(side,), ticks=6)
    yield from tap("C Up", side)
    yield from until(p, lambda: p.me.state == 0x6E, 10, "does not climb")
    yield from until(p, lambda: p.me.state == 1 and p.me.location == ON_WALL, 120, "not on the wall")


def to_the_top(p, y: float = 432):
    yield from until(p, lambda: p.me.y >= y, 200, "not at the top", hold=("UP",))


def straddle(p):
    """Over the edge at the top: C-up, then the first tapping begins."""
    yield Intent(hold=("UP",), ticks=6)
    yield from tap("C Up", "UP")
    yield from until(p, lambda: p.me.state == 0xC4 and p.me.step == 2, 120, "not on top")


def mash(p, done, ticks: int, *buttons: str):
    """Taps the buttons in turn, one a tick, until `done`."""
    start, i = p.bot.tick, 0
    while not done():
        if p.bot.tick - start > ticks:
            raise RuntimeError(f"P{p.port} still tapping after {ticks} ticks")
        yield Intent(hold=(buttons[i % len(buttons)],), ticks=1)
        i += 1


def shake(p, done, ticks: int = 300):
    """C-right at the wall, then tapping."""
    yield Intent(hold=("LEFT",), ticks=6)
    yield from tap("C Right", "LEFT")
    yield from until(p, lambda: p.me.state == 0xC8 and p.me.step == 3, 60, "does not shake the wall")
    yield from mash(p, done, ticks, "A", "B")


# ---- setups ---------------------------------------------------------------------------------------

@case("cage-in-ring", "Cage In Ring", CAGE, HUB, st(1, 1),
      extra={"nm-situation": "both standing in the middle of the ring, in reach, inside the cage"})
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(-35, 0, tol=10)), (p2, p2.walk_gen(35, 0, tol=10)))


@case("cage-on-wall", "On Cage Wall", CAGE, HUB, f"{st(1, 1)} && {f(0, 'location')} == {ON_WALL}",
      extra={"nm-situation": "P1 low on the left cage wall, P2 in the ring below, in reach"})
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(-192, -60, tol=8), up_the_wall(p1)), (p2, p2.walk_gen(-110, -60, tol=10)))


@case("cage-top", "Top Of Cage", "on-cage-wall", HUB, f"{f(0, 'state')} == 0xc4 && {f(0, 'step')} == 2", end="held",
      extra={"nm-situation": "P1 at the top edge of the cage, about to tap over; P2 in the ring below"})
def _(bot, p1, p2):
    together(bot, (p1, to_the_top(p1), straddle(p1)))
    bot.run(4)


@case("cage-hanging", "Hanging Off Cage", "on-cage-wall", HUB, f"{f(0, 'state')} == 0xc6 && {f(0, 'step')} == 1", end="held",
      extra={"nm-situation": "P1 shaken loose, dangling from the cage wall; P2 in the ring below"})
def _(bot, p1, p2):
    chances(bot)
    together(bot, (p2, p2.walk_gen(-190, -30, tol=10), shake(p2, lambda: p1.me.state == 0xC6)))
    wait(bot, lambda: bot.w[0].state == 0xC6 and bot.w[0].step == 1 and bot.w[1].state == 1, 90, "not hanging")
    bot.run(4)


# ---- escaping -------------------------------------------------------------------------------------

def over_the_top(p):
    """The two goes of tapping, then over."""
    yield from mash(p, lambda: p.me.state == 0xC4 and p.me.step < 2, 120, "A", "B")
    yield from until(p, lambda: p.me.step == 2, 120, "no second go")
    yield from mash(p, lambda: p.me.state == 0xC5, 120, "L", "R")
    # Down the outside: the match is over as P1 goes over, the climb down runs on.
    yield from until(p, lambda: p.me.location == 4, 400, "not down on the floor")


@case("cage-escape", "Escape Over The Top", "top-of-cage", "cage climb escape match-end", st(0xC5), end="match-over")
def _(bot, p1, p2):
    together(bot, (p1, over_the_top(p1)))


@case("cage-escape-finisher", "Escape In Finisher Mode", "on-cage-wall", "cage climb escape finisher match-end",
      f"{st(0xC5)} && ({f(0, 'meter_flags')} & 4) != 0", end="match-over")
def _(bot, p1, p2):
    poke.field(bot, 0, "meter_flags", (bot.w[0].meter_flags & ~3) | 4)
    poke.raw(bot, 0, 0xB0, "s16", 900)
    together(bot, (p1, to_the_top(p1), straddle(p1), over_the_top(p1)))


@case("cage-top-back-down", "Back Down From Top", "top-of-cage", "cage climb down", f"{f(0, 'state')} == 0xc4 && {f(0, 'step')} == 3")
def _(bot, p1, p2):
    together(bot, (p1, tap("C Up", "DOWN"), until(p1, lambda: p1.me.state == 1, 120, "not back on the wall")))


@case("cage-top-tired", "Loses Grip At Top", "top-of-cage", "cage climb hang fall", st(0xC6))
def _(bot, p1, p2):
    # P1 is on its second go when its spirit runs out.
    def go():
        yield from mash(p1, lambda: p1.me.state == 0xC4 and p1.me.step < 2, 120, "A", "B")
        yield from until(p1, lambda: p1.me.step == 2, 120, "no second go")
        poke.field(bot, 0, "spirit", 3)
        yield from until(p1, lambda: p1.me.state == 0xC6, 200, "does not slip")
    together(bot, (p1, go))


# ---- on the wall ------------------------------------------------------------------------------------

@case("cage-climb-down", "Climb Back Into Ring", "on-cage-wall", "cage climb down", st(0x6F))
def _(bot, p1, p2):
    together(bot, (p1, until(p1, lambda: p1.me.state == 0x6F, 90, "does not climb down", hold=("DOWN",))),
             (p2, p2.walk_gen(-20, -60, tol=12)))


@case("cage-both-climb", "Both Climb And Move Along", CAGE, "cage climb along",
      f"{st(1, 1)} && {f(0, 'location')} == {ON_WALL} && {f(1, 'location')} == {ON_WALL}")
def _(bot, p1, p2):
    # P1 on the near wall, P2 on the far one: along it both ways.
    def along(p):
        for d in ("LEFT", "RIGHT"):
            yield Intent(hold=(d,), ticks=40)
    together(bot, (p1, p1.walk_gen(-60, -192, tol=10), up_the_wall(p1, "DOWN"), along(p1)),
             (p2, p2.walk_gen(60, 192, tol=10), up_the_wall(p2, "UP"), along(p2)))


@case("cage-both-climb-finisher", "Both Climb In Finisher Mode", CAGE, "cage climb along finisher",
      f"{st(1, 1)} && {f(0, 'location')} == {ON_WALL} && {f(1, 'location')} == {ON_WALL}")
def _(bot, p1, p2):
    # The side walls, both faster in finisher mode: up, along both ways, and back into the ring.
    for slot in (0, 1):
        poke.field(bot, slot, "meter_flags", (bot.w[slot].meter_flags & ~3) | 4)
        poke.raw(bot, slot, 0xB0, "s16", 900)
    def round_trip(p):
        for d, n in (("UP", 20), ("LEFT", 40), ("RIGHT", 40)):
            yield Intent(hold=(d,), ticks=n)
        yield from until(p, lambda: p.me.state == 0x6F, 120, "does not climb down", hold=("DOWN",))
    together(bot, (p1, p1.walk_gen(-192, -60, tol=8), up_the_wall(p1), round_trip(p1)),
             (p2, p2.walk_gen(192, 60, tol=8), up_the_wall(p2, "RIGHT"), round_trip(p2)))


@case("cage-same-wall", "Two On The Same Wall", "on-cage-wall", "cage climb along", f"{f(0, 'location')} == {ON_WALL} && {f(1, 'location')} == {ON_WALL}")
def _(bot, p1, p2):
    # P2 climbs beside P1; they push each other along, then P1 climbs down past it.
    together(bot, (p2, p2.walk_gen(-192, 40, tol=8), up_the_wall(p2)))
    together(bot, (p1, lambda: iter([Intent(hold=("UP",), ticks=60)]), lambda: iter([Intent(hold=("DOWN",), ticks=30)])),
             (p2, lambda: iter([Intent(hold=("LEFT",), ticks=70)])))


@case("cage-dive", "Dive Off Cage", "on-cage-wall", "cage climb aerial", st(0xCF, 0x2D))
def _(bot, p1, p2):
    together(bot, (p1, to_the_top(p1), tap("A")), (p2, p2.walk_gen(-150, -60, tol=10)))


@case("cage-dive-miss", "Dive Off Cage (Miss)", "on-cage-wall", "cage climb aerial miss", st(0xCF))
def _(bot, p1, p2):
    together(bot, (p1, to_the_top(p1, 380), tap("A")), (p2, p2.walk_gen(60, -60, tol=12)))


@case("cage-kick", "Strike From Cage Wall", "on-cage-wall", "cage climb strike", st(0xCC, 0x2D))
def _(bot, p1, p2):
    together(bot, (p2, p2.walk_gen(-168, -57, tol=8)))
    together(bot, (p1, tap("B")))


@case("cage-kick-sides", "Strikes To Either Side", "on-cage-wall", "cage climb strike miss", f"{st(0xCC)} && {f(0, 'move_num')} == 67")
def _(bot, p1, p2):
    # P2 walks by along the ropes, first on one side of P1 and then on the other.
    together(bot, (p2, p2.walk_gen(-115, 40, tol=10)))
    together(bot, (p1, tap("B"), lambda: until(p1, lambda: p1.me.state == 0xCC, 10, "no strike"),
                   lambda: until(p1, lambda: p1.me.state == 1, 60, "strike not over")),
             (p2, pause(20), p2.walk_gen(-110, -150, tol=10)))
    together(bot, (p1, tap("B")))


@case("cage-kick-caught", "Strike From Cage Wall Caught", "on-cage-wall", "cage climb strike counter timed-r", st(0xCE, 0xCD))
def _(bot, p1, p2):
    chances(bot)
    together(bot, (p2, p2.walk_gen(-168, -57, tol=8)))
    together(bot, (p1, tap("B")), (p2, pause(10), tap("R", ticks=HOLD_TICKS)))


# ---- from below ---------------------------------------------------------------------------------------

@case("cage-yank", "Yanked Off Cage", "on-cage-wall", "cage grapple", st(0xCE, 0xCD))
def _(bot, p1, p2):
    together(bot, (p2, p2.walk_gen(-190, -51, tol=10), tap("A")))


@case("cage-strike-climber", "Climber Struck", "on-cage-wall", "cage strike", st(0xCA))
def _(bot, p1, p2):
    chances(bot, False)
    together(bot, (p2, p2.walk_gen(-180, -51, tol=10), tap("B")))


@case("cage-shake-stopped", "Shaking Stopped", "on-cage-wall", "cage shake", f"{f(1, 'state')} == 0xc8 && {f(1, 'step')} == 4")
def _(bot, p1, p2):
    # P1 holds on while P2 shakes, and gives up when P2 does.
    chances(bot, False)
    together(bot, (p2, p2.walk_gen(-190, -30, tol=10), shake(p2, lambda: p2.me.spirit >= 54)))


@case("cage-shake-high", "Shaking At High Climber", "on-cage-wall", "cage climb shake", f"{st(0xC6, 0xC8)} && {f(0, 'y')} > 360")
def _(bot, p1, p2):
    # Out of reach above, the climber is shaken with B as well; it is knocked loose on its way up.
    chances(bot)
    def strike_high():
        yield from until(p2, lambda: p1.me.y > 352, 120, "P1 does not climb", hold=("LEFT",))
        yield from tap("B", "LEFT")
        yield from until(p2, lambda: p2.me.state == 0xC8 and p2.me.step == 3, 60, "does not shake the wall")
        yield from mash(p2, lambda: p1.me.state == 0xC6, 200, "A", "B")
    together(bot, (p1, until(p1, lambda: p1.me.state == 0xC6, 300, "not knocked loose", hold=("UP",))),
             (p2, p2.walk_gen(-190, -51, tol=10), strike_high))


@case("cage-run-at-climber", "Running Jump At Climber", "on-cage-wall", "cage running strike", st(None, 0xCB))
def _(bot, p1, p2):
    chances(bot)
    def go():
        yield from tap("C Down", "LEFT")
        yield from until(p2, lambda: p2.me.state == 3 and p2.me.step == 2 and p2.me.x < -100, 60, "does not run")
        yield from until(p2, lambda: p2.me.state == 0xCB, 20, "no jump", hold=("B",))
    together(bot, (p2, p2.walk_gen(60, -51, tol=12), go))


# ---- hanging ----------------------------------------------------------------------------------------------

@case("cage-hang-recover", "Pulls Back Up", "hanging-off-cage", "cage hang mash", f"{f(0, 'state')} == 0xc6 && {f(0, 'step')} == 2")
def _(bot, p1, p2):
    together(bot, (p1, mash(p1, lambda: p1.me.step == 2, 300, "A", "B")))


@case("cage-hang-shaken-off", "Shaken Off Cage", "hanging-off-cage", "cage hang shake fall", st(0xC7))
def _(bot, p1, p2):
    chances(bot)
    together(bot, (p2, shake(p2, lambda: p1.me.state == 0xC7)))


@case("cage-hang-struck", "Struck While Hanging", "hanging-off-cage", "cage hang strike", st(0xCA))
def _(bot, p1, p2):
    chances(bot, False)
    together(bot, (p2, p2.walk_gen(-180, -51, tol=10), tap("B")))


@case("cage-hang-struck-off", "Struck Off Cage", "hanging-off-cage", "cage hang strike fall", st(0xC7))
def _(bot, p1, p2):
    chances(bot)
    together(bot, (p2, p2.walk_gen(-180, -51, tol=10), tap("B")))


@case("cage-hang-tired", "Loses Grip", "hanging-off-cage", "cage hang fall", st(0xC7))
def _(bot, p1, p2):
    poke.field(bot, 0, "spirit", 2)
    wait(bot, lambda: bot.w[0].state == 0xC7, 200, "does not fall")


# ---- in the ring -------------------------------------------------------------------------------------------

@case("cage-whip", "Whip Into Cage", "cage-in-ring", "cage whip", st(0xC2, 0xC3))
def _(bot, p1, p2):
    together(bot, (p1, lockup(p1), tap("C Right")))
    wait(bot, lambda: bot.w[0].state == 0xC2, 60, "no cage whip")


def reversed_whip(bot, p1, p2, *dirs):
    """P2 taps A in the lock-up, just before P1 whips."""
    chances(bot)
    together(bot, (p1, lockup(p1), pause(8), tap("C Right", *dirs)),
             (p2, until(p2, lambda: p2.me.state == 0x52 and p2.me.step == 2, 120, "no lock-up"), pause(2), tap("A")))


@case("cage-whip-reversed", "Whip Into Cage Reversed", "cage-in-ring", "cage whip reversal", f"{st(0xC2, 0xC3)} && {f(1, 'step')} == 4")
def _(bot, p1, p2):
    reversed_whip(bot, p1, p2)
    wait(bot, lambda: bot.w[1].step == 4, 120, "not reversed")


@case("cage-slam", "Slammed Into Cage", "cage-in-ring", "cage whip slam", f"{f(1, 'state')} == 0x0c && {f(1, 'step')} == 4")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(-180, 0, tol=8)), (p2, p2.walk_gen(-110, 0, tol=10)))
    together(bot, (p1, lockup(p1), tap("C Right", "LEFT")))


@case("cage-slam-reversed", "Slam Into Cage Reversed", "cage-in-ring", "cage whip slam reversal", f"{f(1, 'state')} == 0x0b && {f(1, 'step')} == 6")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(-180, 0, tol=8)), (p2, p2.walk_gen(-110, 0, tol=10)))
    reversed_whip(bot, p1, p2, "LEFT")


@case("cage-run-climb", "Running Climb", "cage-in-ring", "cage running climb", st(0x6E))
def _(bot, p1, p2):
    def go():
        yield from tap("C Down", "LEFT")
        yield from until(p1, lambda: p1.me.state == 0x6E, 90, "does not climb", hold=("C Up", "LEFT"))
    together(bot, (p1, go), (p2, p2.walk_gen(-60, 60, tol=12)))


@case("cage-run-shake", "Running Shake", "cage-in-ring", "cage running shake", st(0xC8))
def _(bot, p1, p2):
    def go():
        yield from tap("C Down", "LEFT")
        yield from until(p1, lambda: p1.me.state == 0xC8, 90, "does not shake", hold=("C Right", "LEFT"))
    together(bot, (p1, go))
