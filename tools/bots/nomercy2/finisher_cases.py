"""Finisher cases from the strong lock-up hubs.

P1 is put into finisher mode with the two flags the lock-up input checks, then
the finisher input starts the appropriate move. The cases let the move settle
and check the move number.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import Intent, game, poke  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


MOVE_STATES = {0x55, 0x56, 0x59, 0x5A, 0x5D, 0x5E, 0x5F, 0x60}
STABLE_P2 = {0x01, 0x2D, 0x31, 0x32}
TAIL_TICKS = 15

FRONT_STRONG = "872b9475-9167-4221-8284-72e48ed6b7b9"
REAR_STRONG = "67ed2516-a958-47fc-a3f3-22b8fb9b9532"
CORNER_STRONG = "364379d8-37b0-4fe1-8c68-275c4fe1fa3b"
FULL_ENERGY = "44afc8d0-2b88-4724-964f-c7f1d9303733"


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def is_neutral(bot) -> bool:
    return bot.w[0].state == 1 and bot.w[1].state in STABLE_P2


def settle_and_tail(bot, timeout: int = 900):
    wait_until(bot, lambda: is_neutral(bot), timeout,
               "characters did not settle to neutral")
    for _ in range(TAIL_TICKS):
        bot.run(1)
    wait_until(bot, lambda: is_neutral(bot), 400,
               "characters did not stay neutral after the tail")


def finisher_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    # state_50 copies meter_flags 0x04 into grapple_flags 0x01 and the lock-up input
    # tests both; set both while the lock-up is already held.
    poke.field(bot, 0, "meter_flags", bot.w[0].meter_flags | 0x04)
    poke.field(bot, 0, "grapple_flags", bot.w[0].grapple_flags | 0x01)
    bot.run(8)
    p1.press("A+B", ticks=4)
    wait_until(bot, lambda: bot.w[0].state in MOVE_STATES, 40,
               "finisher move did not start")
    settle_and_tail(bot)


def taunt_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.run_together(p1.go_to(-200, 200, tol=30))
    bot.hold_on(1, game.STICK)
    wait_until(bot, lambda: (bot.w[0].meter_flags & 4) != 0, 60,
               "P1 did not enter finisher mode")
    bot.release_on(1, game.STICK)
    wait_until(bot, lambda: bot.w[0].state == 1, 200,
               "P1 did not finish the finisher taunt")


CASES = [
    Case("finisher-front", "Finisher (Front)", FRONT_STRONG, finisher_play,
         tags=["special", "finisher", "front"],
         goal=f"{f(0, 'move_num')} == 70"),
    Case("finisher-rear", "Finisher (Rear)", REAR_STRONG, finisher_play,
         tags=["special", "finisher", "rear"],
         goal=f"({f(0, 'move_num')} == 81 || {f(0, 'move_num')} == 299)"),
    Case("finisher-corner", "Finisher (Corner)", CORNER_STRONG, finisher_play,
         tags=["special", "finisher", "corner"],
         goal=f"{f(0, 'move_num')} == 128"),
    Case("finisher-taunt", "Finisher Taunt", FULL_ENERGY, taunt_play,
         tags=["special", "finisher", "taunt"],
         goal=f"{f(0, 'state')} == 1 && ({f(0, 'meter_flags')} & 4) != 0"),
]
