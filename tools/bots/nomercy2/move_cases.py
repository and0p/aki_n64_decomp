"""Moves that go on after the grapple: carried to the ropes or a corner, repeated, countered into another hold.

Neither wrestler of the exhibition match has most of these, so each case writes the move into RAM the way the
game's own moveset loader does (nmbot/moveset.py).
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import moveset, poke  # noqa: E402
from nmbot.bot import Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
from singles_cases import (FRONT, FRONT_STRONG, REAR_LOCKUP, FLOOR, chances, f, lockup, st, tap, together, wait)  # noqa: E402

CASES: list[Case] = []

STRONG_B_SIDE = 50          # the strong front move of B with left or right
FINISHER = 70
CARRY_TO_CORNER, CARRY_TO_ROPES, CARRY_TURNED_TO_ROPES, CARRY_TURNED_TO_CORNER = 820, 960, 970, 1070
CARRY_FINISHER = 2020       # ends with the other slumped in the corner
ROLLING, ROLLING_FINISHER = 1510, 1880      # the hold is kept and the move done again
COUNTERED_FROM_BEHIND = 480                 # its reversal goes on with one of the rear moves at random


def case(name, title, start, tags, goal, held=None, **kw):
    """`held`: a button the setup ends on, kept down from the first frame."""
    def add(play):
        def run(bot):
            if held:
                bot.hold_on(1, held)
            bot.run(4)
            return play(bot, bot.player(1), bot.player(2))
        CASES.append(Case(name, title, start, run, tags=tags.split(), goal=goal, **kw))
        return play
    return add


def reverse(p, button: str = "A"):
    yield Intent(ticks=2)
    yield from tap(button)


def carry(name, title, anim, tags, goal, move=STRONG_B_SIDE, keys=("B", "LEFT"), reversed_=False):
    @case(name, title, FRONT_STRONG, "lockup strong front carry " + tags, goal)
    def _(bot, p1, p2):
        moveset.give(bot, 0, move, anim, 0 if move == FINISHER else 4)
        if move == FINISHER:
            poke.field(bot, 0, "meter_flags", bot.w[0].meter_flags | 0x04)
            poke.field(bot, 0, "grapple_flags", bot.w[0].grapple_flags | 0x400001)
        chances(bot, reversed_)
        if reversed_:
            together(bot, (p1, late(keys)), (p2, reverse(p2)))
            wait(bot, lambda: bot.w[1].state == 0x55, 200, "not reversed")
        else:
            together(bot, (p1, tap(*keys)))
            wait(bot, lambda: bot.w[0].state == 0x59 and bot.w[0].step >= 3, 200, "no carry")
            wait(bot, lambda: bot.w[0].state == 1, 400, "the carry did not end")


def late(keys):
    yield Intent(ticks=8)
    yield from tap(*keys)


carry("carry-corner", "Carried To The Corner", CARRY_TO_CORNER, "corner", st(0x59, 0x5A))
carry("carry-ropes", "Carried To The Ropes", CARRY_TO_ROPES, "ropes", st(0x59, 0x5A))
carry("carry-ropes-turned", "Carried Backward To The Ropes", CARRY_TURNED_TO_ROPES, "ropes", st(0x59, 0x5A))
carry("carry-corner-turned", "Carried Backward To The Corner", CARRY_TURNED_TO_CORNER, "corner", st(0x59, 0x5A))
carry("carry-finisher", "Carried To The Corner (Finisher)", CARRY_FINISHER, "corner finisher", st(None, 0x18),
      move=FINISHER, keys=("A+B",))
carry("carry-reversed", "Carry Reversed", CARRY_TO_CORNER, "corner reversal", st(0x56, 0x55), reversed_=True)


@case("carry-floor", "Unique Move Outside Ring (Replaces Carry)", FLOOR, "floor lockup strong front carry", f"{f(0, 'location')} == 4 && {st(0x55, 0x56)}")
def _(bot, p1, p2):
    """Outside there is no corner to carry to: the game does move 287 on the spot instead."""
    moveset.give(bot, 0, STRONG_B_SIDE, CARRY_TO_CORNER)
    chances(bot, False)
    together(bot, (p1, lockup(p1, True), tap("B", "LEFT")))
    wait(bot, lambda: bot.w[0].state in (0x55, 0x59), 60, "no move")
    wait(bot, lambda: bot.w[0].state == 1, 500, "the move did not end")


def rolling(name, title, anim, move, keys, tags):
    @case(name, title, FRONT_STRONG, "lockup strong front chain " + tags, f"{f(0, 'state')} == 0x5F")
    def _(bot, p1, p2):
        moveset.give(bot, 0, move, anim, 0 if move == FINISHER else 4)
        if move == FINISHER:
            poke.field(bot, 0, "meter_flags", bot.w[0].meter_flags | 0x04)
            poke.field(bot, 0, "grapple_flags", bot.w[0].grapple_flags | 0x400001)
        chances(bot, False)
        together(bot, (p1, tap(*keys)))
        wait(bot, lambda: bot.w[0].state == 0x5F, 500, "not done again")
        wait(bot, lambda: bot.w[0].state == 1, 600, "the move did not end")


rolling("chain-rolling", "Move Repeated Without Letting Go", ROLLING, STRONG_B_SIDE, ("B", "LEFT"), "pin")
rolling("chain-rolling-finisher", "Move Repeated Without Letting Go (Finisher)", ROLLING_FINISHER, FINISHER, ("A+B",), "finisher")


@case("chain-reversal-rear", "Reversal Into A Rear Move", FRONT_STRONG, "lockup strong front reversal chain rear", f"{f(1, 'state')} == 0x5F")
def _(bot, p1, p2):
    moveset.give(bot, 0, STRONG_B_SIDE, COUNTERED_FROM_BEHIND)
    chances(bot)
    together(bot, (p1, late(("B", "LEFT"))), (p2, reverse(p2)))
    wait(bot, lambda: bot.w[1].state == 0x5F, 300, "the reversal did not go on")
    wait(bot, lambda: bot.w[1].state == 1, 500, "the move did not end")


@case("chain-reversal-heavy", "Reversal Into A Rear Move Reversed (Super Heavy)", FRONT_STRONG,
      "lockup strong front reversal chain rear super-heavy", f"{f(0, 'state')} == 0x5F")
def _(bot, p1, p2):
    moveset.give(bot, 0, STRONG_B_SIDE, COUNTERED_FROM_BEHIND)
    moveset.traits(bot, 0, 0, moveset.SUPER_HEAVY)
    chances(bot)
    together(bot, (p1, late(("B", "LEFT"))), (p2, reverse(p2)))
    wait(bot, lambda: bot.w[0].state == 0x5F, 300, "not reversed again")
    wait(bot, lambda: bot.w[0].state == 1, 500, "the move did not end")


def too_heavy(name, title, start, tags, move, reversed_):
    keys = ("B", "LEFT") if start == FRONT_STRONG else ("A",)
    goal = f"{f(0, 'move_num')} == {move} && {st(0x55, 0x56)}" if not reversed_ else f"{f(0, 'move_num')} == {move} && {st(0x56, 0x55)}"

    @case(name, title, start, "lockup super-heavy " + tags, goal)
    def _(bot, p1, p2):
        moveset.traits(bot, 1, 0, moveset.SUPER_HEAVY)
        if start == FRONT_STRONG:       # one of the moves that may not be done to him
            moveset.give(bot, 0, STRONG_B_SIDE, CARRY_TO_ROPES)
        chances(bot, reversed_)
        if reversed_:
            together(bot, (p1, late(keys)), (p2, reverse(p2)))
            wait(bot, lambda: bot.w[1].state == 0x55, 200, "not reversed")
        else:
            together(bot, (p1, tap(*keys)))
            wait(bot, lambda: bot.w[0].move_num == move, 30, "he was lifted")
        wait(bot, lambda: bot.w[0].state in (1, 0x31), 500, "the move did not end")


too_heavy("heavy-front", "Too Heavy To Lift", FRONT_STRONG, "strong front", 159, False)
too_heavy("heavy-rear", "Too Heavy To Lift (Rear)", REAR_LOCKUP, "rear", 161, False)
too_heavy("heavy-front-reversed", "Too Heavy To Lift, Reversed", FRONT_STRONG, "strong front reversal", 159, True)
too_heavy("heavy-rear-reversed", "Too Heavy To Lift, Reversed (Rear)", REAR_LOCKUP, "rear reversal", 161, True)
