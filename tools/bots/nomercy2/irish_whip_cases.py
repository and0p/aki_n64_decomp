"""Cases from the Irish Whip hub: P1 has whipped P2 directly left."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


IRISH_WHIP = "36cb1004-8e5d-48d4-9bab-d19f4ffb2b9e"


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def step_aside_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.run_together(p1.go_to(68, 100, tol=20))
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 200,
               "P2 did not stop after P1 stepped aside")


def drop_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    wait_until(bot, lambda: bot.w[1].state == 0x04, 60,
               "P2 did not reach the ropes")
    for _ in range(8):
        bot.run(1)
    p1.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x1D and bot.w[1].state == 0x1E,
               80, "P1 did not drop under the returning runner")


def p1_a_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    wait_until(bot, lambda: bot.w[1].state == 0x03 and bot.w[1].x > -80, 120,
               "P2 did not return to P1")
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x5B and bot.w[1].state == 0x5C,
               80, "P1 did not catch the returning runner")


def p1_b_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    wait_until(bot, lambda: bot.w[1].state == 0x03 and bot.w[1].x > -150, 120,
               "P2 did not return into range")
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x24 and bot.w[1].state == 0x2D,
               60, "P1 did not strike the returning runner")


def p2_rope_play(bot):
    p2 = bot.player(2)
    bot.run(4)
    bot.poke(0x159358, [0] * 64)
    wait_until(bot, lambda: bot.w[1].state == 0x04, 60,
               "P2 did not reach the ropes")
    p2.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[1].state == 1, 100,
               "P2 did not stop at the ropes")


def p2_reversal_play(bot):
    p2 = bot.player(2)
    bot.run(4)
    bot.poke(0x159358, [0] * 64)
    wait_until(bot, lambda: bot.w[1].state == 0x04, 60,
               "P2 did not reach the ropes")
    p2.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[1].state == 1
               and (bot.w[1].run_flags & 0x200) != 0, 120,
               "P2 did not reverse the whip at the ropes")


def p2_reversal_strike_play(bot):
    p2 = bot.player(2)
    bot.run(4)
    bot.poke(0x159358, [0] * 64)
    wait_until(bot, lambda: bot.w[1].state == 0x04, 60,
               "P2 did not reach the ropes")
    p2.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[1].state == 0x03 and bot.w[1].step == 2, 80,
               "P2 did not return as a normal runner")
    p2.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[1].state == 0x07, 40,
               "P2 did not start a running strike after reversing")


CASES = [
    Case("irish-whip-step-aside", "P1 Gets Out of the Way", IRISH_WHIP,
         step_aside_play, tags=["irish-whip", "run", "aside"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(1, 'x')} > 100"),
    Case("irish-whip-drop", "P1 Drops (Runner Hop)", IRISH_WHIP, drop_play,
         tags=["irish-whip", "run", "duck", "l", "hop"],
         goal=f"{f(0, 'state')} == 0x1D && {f(1, 'state')} == 0x1E"),
    Case("irish-whip-p1-a", "P1 A (Catch Returning Runner)", IRISH_WHIP,
         p1_a_play, tags=["irish-whip", "run", "catch", "a"],
         goal=f"{f(0, 'state')} == 0x5B && {f(1, 'state')} == 0x5C"),
    Case("irish-whip-p1-b", "P1 B (Strike Returning Runner)", IRISH_WHIP,
         p1_b_play, tags=["irish-whip", "run", "strike", "b"],
         goal=f"{f(0, 'state')} == 0x24 && {f(1, 'state')} == 0x2D"),
    Case("irish-whip-p2-rope", "P2 Grabs Ropes", IRISH_WHIP, p2_rope_play,
         tags=["irish-whip", "run", "rope", "stop", "b"],
         goal=f"{f(1, 'state')} == 1 && {f(1, 'x')} < -150"),
    Case("irish-whip-p2-reversal", "P2 Rope Reversal", IRISH_WHIP,
         p2_reversal_play, tags=["irish-whip", "run", "rope", "reversal", "a"],
         goal=f"{f(1, 'state')} == 1 && ({f(1, 'run_flags')} & 0x200) != 0"),
    Case("irish-whip-p2-reversal-strike", "P2 Rope Reversal (Running Strike)",
         IRISH_WHIP, p2_reversal_strike_play,
         tags=["irish-whip", "run", "rope", "reversal", "a", "strike"],
         goal=f"{f(1, 'state')} == 0x07 && ({f(1, 'run_flags')} & 0x200) != 0"),
]
