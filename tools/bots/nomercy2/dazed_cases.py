"""Scenarios for the v2 Dazed hub (shortened initial daze timer)."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def dazed_start(bot):
    bot.run(4)


def ends_naturally(bot):
    dazed_start(bot)
    wait_until(bot, lambda: bot.w[1].state == 1, 600, "P2 did not wake naturally")


def spun_by_p1(bot):
    p1 = bot.player(1)
    dazed_start(bot)
    for n in range(2):
        p1.press("L", ticks=1)
        wait_until(bot, lambda: bot.w[0].state == 0x97 or bot.w[1].state == 0x98,
                   20, f"spin {n + 1} did not start")
        wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 0x32,
                   80, f"spin {n + 1} did not finish")


def p2_mashes(bot):
    dazed_start(bot)
    buttons = ["A", "B", "L", "R"]
    n = 0
    while bot.w[1].state == 0x32 and bot.w[1].step == 1 and n < 600:
        if n % 2 == 0:
            bot.run(1, press=[bot.btn(buttons[(n // 2) % 4], 2)])
        else:
            bot.run(1)
        n += 1
    bot.release_all()
    wait_until(bot, lambda: bot.w[1].state == 1, 120, "P2 did not get up after mashing")


def hit_weak(bot):
    p1 = bot.player(1)
    dazed_start(bot)
    bot.run_together(p1.strike("weak"))


def hit_strong(bot):
    p1 = bot.player(1)
    dazed_start(bot)
    bot.run_together(p1.strike("strong"))


def counter(bot):
    p1, p2 = bot.players(1, 2)
    dazed_start(bot)
    # P1 runs away, then comes back with a running shoulder block (state 0x07).
    bot.run_together(p1.go_to(-130, 0))
    bot.hold_on(1, "RIGHT")
    bot.run(1)
    p1.press("C Down", ticks=2)
    bot.hold_on(1, "B")
    for _ in range(12):
        bot.run(1)
    # Daze's timed-press chance table is RNG-driven; force the pool roll so
    # the R press reliably turns the dazed defender into the counter states.
    bot.poke(0x159358, [0] * 64)
    bot.hold_on(2, "R")
    wait_until(bot, lambda: (bot.w[1].state == 0x64 and bot.w[0].state == 0x65
                             and bot.w[1].health == 255 and bot.w[0].health == 255), 60,
               "P2 did not counter the running shoulder block")
    bot.release_all()


CASES = [
    Case("dazed-ends-naturally", "Ends Naturally", "exhibition-v2/ring-dazed",
         ends_naturally, tags=["dazed"],
         goal=f"{f(1, 'state')} == 1 && {f(0, 'state')} == 1"),
    Case("dazed-spun-by-p1", "Spun", "exhibition-v2/ring-dazed",
         spun_by_p1, tags=["dazed", "spin"],
         goal=f"{f(1, 'state')} == 0x32 && {f(0, 'state')} == 1"),
    Case("dazed-p2-mashes", "P2 Mashes Out", "exhibition-v2/ring-dazed",
         p2_mashes, tags=["dazed", "mash"],
         goal=f"{f(1, 'state')} == 1 && {f(0, 'state')} == 1"),
    Case("dazed-hit-weak", "Hit While Dazed (Weak)", "exhibition-v2/ring-dazed",
         hit_weak, tags=["dazed", "strike"],
         goal=f"{f(1, 'state')} == 0x2D && {f(1, 'health')} < 255 && {f(0, 'state')} == 1"),
    Case("dazed-hit-strong", "Hit While Dazed (Strong)", "exhibition-v2/ring-dazed",
         hit_strong, tags=["dazed", "strike"],
         goal=f"{f(1, 'state')} == 0x33 && {f(1, 'health')} < 255 && {f(0, 'state')} == 1"),
    Case("dazed-counter", "Counter", "exhibition-v2/ring-dazed",
         counter, tags=["dazed", "counter"],
         goal=f"{f(0, 'state')} == 0x65 && {f(1, 'state')} == 0x64"
         + f" && {f(0, 'health')} == 255 && {f(1, 'health')} == 255"),
]
