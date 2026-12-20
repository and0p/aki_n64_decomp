"""Weapon downs an opponent, then follows up with a weapon ground attack."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


WEAPON = "af7426e3-cb79-482e-9cd2-b219cd7682ac"


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def downed_followup_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("B", ticks=12)
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 0x31,
               200, "weapon swing did not put P2 down")
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x28 and bot.w[1].state == 0x63,
               60, "weapon ground follow-up did not start")


CASES = [
    Case("weapon-downed-followup", "Weapon Downed Follow-up", WEAPON,
         downed_followup_play, tags=["weapon", "ground", "strike"],
         goal=f"{f(0, 'state')} == 0x28 && {f(1, 'state')} == 0x63"),
]
