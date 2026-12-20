"""Corner pull, set-up and corner-hang cases."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


CORNER = "c79de736-bda2-40e6-b268-1a588cd9f919"
CORNER_LOCKUP = "4b5527b9-f300-4e2a-a87e-f21ab1edf095"
CORNER_HANG = "ba4588a4-8fef-4adb-bd85-189576e9aa96"
PAD = 30


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def pad_before_action(bot):
    bot.run(4)
    for _ in range(PAD):
        bot.run(1)


def pull_play(bot):
    p1 = bot.player(1)
    pad_before_action(bot)
    p1.press("R", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x3A and bot.w[1].state == 0x3B,
               30, "corner pull did not start")


def set_top_play(bot):
    p1 = bot.player(1)
    pad_before_action(bot)
    p1.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x3C and bot.w[1].state == 0x3D,
               30, "corner set-top did not start")


def hang_flip_play(bot):
    p1 = bot.player(1)
    pad_before_action(bot)
    p1.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x3E and bot.w[1].state == 0x3F,
               30, "corner hang flip did not start")


def hang_strike_play(bot):
    p1 = bot.player(1)
    pad_before_action(bot)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x2C, 30,
               "hang strike did not start")


def hang_yank_play(bot):
    p1 = bot.player(1)
    pad_before_action(bot)
    p1.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x40 and bot.w[1].state == 0x41,
               30, "hang yank did not start")


CASES = [
    Case("corner-pull", "Corner Pull", CORNER, pull_play,
         tags=["corner", "pull"],
         goal=f"{f(0, 'state')} == 0x3A && {f(1, 'state')} == 0x3B"),
    Case("corner-set-top", "Corner Set on Top", CORNER, set_top_play,
         tags=["corner", "set-top"],
         goal=f"{f(0, 'state')} == 0x3C && {f(1, 'state')} == 0x3D"),
    Case("corner-hang-flip", "Corner Hang Flip", CORNER_LOCKUP, hang_flip_play,
         tags=["corner", "hang", "flip"],
         goal=f"{f(0, 'state')} == 0x3E && {f(1, 'state')} == 0x3F"),
    Case("corner-hang-strike", "Hang Strike", CORNER_HANG, hang_strike_play,
         tags=["corner", "hang", "strike"],
         goal=f"{f(0, 'state')} == 0x2C"),
    Case("corner-hang-yank", "Yank Down", CORNER_HANG, hang_yank_play,
         tags=["corner", "hang", "yank"],
         goal=f"{f(0, 'state')} == 0x40 && {f(1, 'state')} == 0x41"),
]
