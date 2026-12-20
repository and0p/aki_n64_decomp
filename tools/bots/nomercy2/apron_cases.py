"""Apron lock-up and side-strike cases."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


APRON = "470c87f1-e455-47d6-b077-b4ed9b125e4b"
STABLE_P2 = {0x01, 0x2D, 0x31, 0x32}
TAIL_TICKS = 15


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def settle_and_tail(bot, timeout: int = 600):
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state in STABLE_P2,
               timeout, "characters did not settle to neutral")
    for _ in range(TAIL_TICKS):
        bot.run(1)
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state in STABLE_P2,
               300, "characters did not stay neutral after the tail")


def side_strike_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x1F, 30, "apron side strike did not start")
    settle_and_tail(bot)


def lockup_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x51 and bot.w[1].state == 0x52,
               40, "apron lock-up did not start")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def enter_ring_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.hold_on(1, "LEFT")
    p1.press("C Up", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x6F, 30,
               "apron climb into the ring did not start")
    bot.release_on(1, "LEFT")
    wait_until(bot, lambda: bot.w[0].state == 1, 120,
               "apron climb into the ring did not finish")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def drop_floor_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.hold_on(1, "RIGHT")
    p1.press("C Up", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x6E, 30,
               "apron drop to floor did not start")
    bot.release_on(1, "RIGHT")
    wait_until(bot, lambda: bot.w[0].state == 1, 120,
               "apron drop to floor did not finish")
    for _ in range(TAIL_TICKS):
        bot.run(1)


CASES = [
    Case("apron-side-strike", "Apron Side Strike", APRON, side_strike_play,
         tags=["apron", "strike"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'move_num')} == 218"),
    Case("apron-lockup", "Apron Lock-up", APRON, lockup_play,
         tags=["apron", "lockup"],
         goal=f"{f(0, 'state')} == 0x51 && {f(1, 'state')} == 0x52"),
    Case("apron-enter-ring", "Apron Enter Ring", APRON, enter_ring_play,
         tags=["apron", "enter-ring"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'location')} == 1"),
    Case("apron-drop-floor", "Apron Drop to Floor", APRON, drop_floor_play,
         tags=["apron", "drop-floor"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'location')} == 4"),
]
