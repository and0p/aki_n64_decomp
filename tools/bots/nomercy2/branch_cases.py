"""What is left of the match code the moves run: branches the game takes by itself (where the two stand, what one of
them is doing, finisher mode), not moves that differ only by a wrestler's own move list."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, moveset, poke  # noqa: E402
from nmbot.bot import HOLD_TICKS, Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
from singles_cases import (APRON, CORNER, FLOOR, NEUTRAL, chances, f, lockup, slam, st, tap, together, until, wait)  # noqa: E402

CASES: list[Case] = []
TAG = "94c9030e-6a11-43f6-bed2-a85701dd4e3b"


def case(name, title, start, tags, goal, held=None, **kw):
    """`held`: a button the setup ends on, kept down from the first frame."""
    def add(play):
        def run(bot):
            if held:
                bot.hold_on(1, held)
            bot.run(4)
            return play(bot, *(bot.player(p) for p in (1, 2, 3, 4) if bot.w[p - 1].present))
        CASES.append(Case(name, title, start, run, tags=tags.split(), goal=goal, **kw))
        return play
    return add


def special_mode(bot, slot):
    """SPECIAL lit up and called: what the stick does next is the finisher."""
    poke.field(bot, slot, "meter_flags", bot.w[slot].meter_flags | 0x04)


def stick(ticks: int = 3):
    yield Intent(hold=(game.STICK,), ticks=ticks)


def flags(slot: int, bits: int) -> str:
    return f"({f(slot, 'grapple_flags')} & {bits:#x}) == {bits:#x}"


# ---- lock-ups across the ropes and in the corner ----------------------------------------------------------

APRON_SPECIAL_FROM_RING, APRON_SPECIAL_FROM_APRON = 147, 151


def grab(p, strong=True):
    yield from p.approach_gen(70, 200)
    yield from tap("A", ticks=HOLD_TICKS if strong else 2)
    yield from until(p, lambda: p.me.state == 0x51 and p.me.step == 2, 80, "no lock-up")


@case("apron-special", "Apron Finisher From Apron", APRON, "apron lockup strong special finisher stick",
      f"{f(0, 'move_num')} == 151")
def _(bot, p1, p2):
    moveset.give(bot, 0, 151, 4340, 0)
    moveset.specials_b(bot, 0, 0x100)
    special_mode(bot, 0)
    together(bot, (p1, grab(p1), stick()))
    wait(bot, lambda: bot.w[0].move_num == 151, 20, "no finisher")


@case("apron-special-ring", "Apron Finisher From Ring", APRON, "apron lockup strong special finisher stick p2",
      f"{f(1, 'move_num')} == 147")
def _(bot, p1, p2):
    moveset.give(bot, 1, 147, 4290, 0)
    moveset.specials_b(bot, 1, 0x80)
    special_mode(bot, 1)
    together(bot, (p2, grab(p2), stick()))
    wait(bot, lambda: bot.w[1].move_num == 147, 20, "no finisher")


@case("apron-strong", "Apron Strong Move From Apron", APRON, "apron lockup strong a", f"{f(0, 'move_num')} == 150")
def _(bot, p1, p2):
    together(bot, (p1, grab(p1), tap("A")))
    wait(bot, lambda: bot.w[0].move_num == 150, 20, "no move")


@case("apron-strong-ring", "Apron Strong Move From Ring", APRON, "apron lockup strong a p2", f"{f(1, 'move_num')} == 146")
def _(bot, p1, p2):
    together(bot, (p2, grab(p2), tap("A")))
    wait(bot, lambda: bot.w[1].move_num == 146, 20, "no move")


@case("apron-lockup-walk", "Walk Along Ropes In Apron Lock-up", APRON, "apron lockup walk", f"{st(0x51, 0x52)} && {flags(0, 0x400)}")
def _(bot, p1, p2):
    def walk():
        yield Intent(hold=("UP",), ticks=22)
        yield Intent(hold=("DOWN",), ticks=22)
        yield from tap("R")
    together(bot, (p1, grab(p1), walk))


@case("apron-running-grapple", "Running Grapple At Apron", APRON, "apron running grapple p2", f"{f(1, 'move_num')} == 145 && {flags(1, 0x240)}")
def _(bot, p1, p2):
    def go():
        yield from tap("C Down", "RIGHT")
        yield from until(p2, lambda: p2.me.state == 3 and p2.me.step == 2, 40, "no run")
        yield from until(p2, lambda: p2.me.state != 3, 60, "nothing", hold=("A",))
    together(bot, (p2, p2.walk_gen(-20, bot.w[0].z, tol=9), go))
    wait(bot, lambda: bot.w[1].move_num == 145, 60, "no move")


def rear_slump(bot):
    """P2 slumped facing the turnbuckle: the face-down slump, from its own setup step."""
    poke.field(bot, 1, "pose_flags", bot.w[1].pose_flags | 1)
    poke.field(bot, 1, "step", 3)


@case("corner-rear-finisher", "Finisher (Corner, Rear)", CORNER, "corner lockup rear strong special finisher stick", f"{f(0, 'move_num')} == 138")
def _(bot, p1, p2):
    rear_slump(bot)
    special_mode(bot, 0)
    together(bot, (p1, lambda: iter([Intent(ticks=2)]), lockup(p1, strong=True), stick()))
    wait(bot, lambda: bot.w[0].move_num == 138, 20, "no finisher")
