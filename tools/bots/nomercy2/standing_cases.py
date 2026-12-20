"""Standing strike, block and evade cases from the Grapple hub."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


GRAPPLE = "17d0af14-082f-4844-8a17-a414e2beeea3"
NEUTRAL = "cd15e5c5-7919-4cd8-9e5d-751c31dc12ca"
CORNER = "c79de736-bda2-40e6-b268-1a588cd9f919"
STABLE_P2 = {0x01, 0x2D, 0x31, 0x32}
TAIL_TICKS = 15


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def is_neutral(bot) -> bool:
    return bot.w[0].state == 1 and bot.w[1].state in STABLE_P2


def settle_and_tail(bot, timeout: int = 600):
    wait_until(bot, lambda: is_neutral(bot), timeout,
               "characters did not settle to neutral")
    for _ in range(TAIL_TICKS):
        bot.run(1)
    wait_until(bot, lambda: is_neutral(bot), 300,
               "characters did not stay neutral after the tail")


def weak_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x22, 20, "weak strike did not start")
    settle_and_tail(bot)


def strong_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("B", ticks=12)
    wait_until(bot, lambda: bot.w[0].state == 0x23, 20, "strong strike did not start")
    settle_and_tail(bot)


def block_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.hold_on(1, "R")
    wait_until(bot, lambda: bot.w[0].state == 0x4C, 30, "block did not start")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def evade_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x6B, 20, "evade did not start")
    settle_and_tail(bot)


def timed_counter_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.go_to(-130, 0))
    bot.hold_on(1, "RIGHT")
    bot.run(1)
    p1.press("C Down", ticks=TAP_TICKS)
    bot.hold_on(1, "B")
    for _ in range(12):
        bot.run(1)
    bot.poke(0x159358, [0] * 64)
    bot.hold_on(2, "R")
    wait_until(bot, lambda: bot.w[0].state == 0x65 and bot.w[1].state == 0x64,
               60, "standing timed counter did not happen")


def block_hit_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.hold_on(1, "R")
    for _ in range(20):
        bot.run(1)
    p2.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x4D, 30,
               "block did not absorb the strike")


def kick_catch_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.go_to(-40, 0, tol=10))
    p1.press("B", ticks=TAP_TICKS)
    for _ in range(6):
        bot.run(1)
    p2.press("R", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x6A and bot.w[1].state == 0x69,
               30, "kick catch did not happen")


def corner_strike_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    for _ in range(30):
        bot.run(1)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x2B, 30,
               "corner strike did not start")


CASES = [
    Case("strike-weak", "Weak Strike", GRAPPLE, weak_play,
         tags=["strike", "weak"], goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {f(1, 'health')} < 255"),
    Case("strike-strong", "Strong Strike", GRAPPLE, strong_play,
         tags=["strike", "strong"], goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {f(1, 'health')} < 255"),
    Case("block-hold", "Block", GRAPPLE, block_play,
         tags=["block", "r"], goal=f"{f(0, 'state')} == 0x4C && {f(1, 'state')} == 1"),
    Case("evade-stand", "Standing Evade", GRAPPLE, evade_play,
         tags=["evade", "l"], goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("counter-standing", "Standing Timed Counter", NEUTRAL, timed_counter_play,
         tags=["counter", "timed-r", "running"],
         goal=f"{f(0, 'state')} == 0x65 && {f(1, 'state')} == 0x64"),
    Case("block-hit", "Block Hit", GRAPPLE, block_hit_play,
         tags=["block", "hit"],
         goal=f"{f(0, 'state')} == 0x4D"),
    Case("counter-kick-catch", "Kick Catch", NEUTRAL, kick_catch_play,
         tags=["counter", "kick", "timed-r"],
         goal=f"{f(0, 'state')} == 0x6A && {f(1, 'state')} == 0x69"),
    Case("strike-corner-slump", "Corner Strike (Slumped)", CORNER, corner_strike_play,
         tags=["strike", "corner"],
         goal=f"{f(0, 'state')} == 0x2B"),
]
