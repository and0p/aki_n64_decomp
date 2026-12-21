"""Cases from the 1v2v3v4 tag match: tag mechanics and double-team grapples."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


TAG = "94c9030e-6a11-43f6-bed2-a85701dd4e3b"
DOUBLE_TEAM = "cbd33d8f-8661-4be6-bf03-4c745b744831"
NO_TAG = "039fc571-44bd-4fab-84f4-6daa69ba7993"


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def tag_in_out_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("C Up+DOWN", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 0x94 and p2.wrestler.state == 0x93,
               30, "the tag exchange did not start")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and (p2.wrestler.flags_e9 & 0x10) != 0, 120,
               "the tag did not complete")


def illegal_man_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("C Up+DOWN", ticks=TAP_TICKS)
    wait_until(bot, lambda: p2.wrestler.state == 1
               and (p2.wrestler.flags_e9 & 0x10) != 0, 120,
               "P2 did not become the legal man")
    bot.run_together(p2.task(p2.enter_ring_gen()))
    wait_until(bot, lambda: p1.wrestler.state == 0x92, 180,
               "the illegal man was not sent back")


def apron_waiting_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("C Up+DOWN", ticks=TAP_TICKS)
    wait_until(bot, lambda: p2.wrestler.state == 1
               and (p2.wrestler.flags_e9 & 0x10) != 0, 120,
               "P2 did not become the legal man")
    bot.run_together(p2.task(p2.enter_ring_gen()))
    wait_until(bot, lambda: p1.wrestler.state == 1 and p1.wrestler.location == 2, 300,
               "P1 did not reach the apron")
    p1.press("C Up+RIGHT", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 0x95, 60,
               "P1 did not start waiting on the apron")


def double_team_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.task(p1.enter_ring_gen("left", "ring")))
    bot.run_together(p1.approach_task(60, max_ticks=200))
    p1.press("A", ticks=TAP_TICKS)
    p2.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 0x83 and p2.wrestler.state == 0x84
               and bot.w[2].state == 0x85, 60,
               "the double-team grapple did not start")


def no_tag_play(bot):
    bot.run(4)
    for _ in range(15):
        bot.run(1)


CASES = [
    Case("tag-in-out", "Tag In/Out", TAG, tag_in_out_play,
         tags=["tag", "tag-match", "c-up"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && ({f(1, 'flags_e9')} & 0x10) != 0"
              + f" && ({f(0, 'flags_e9')} & 0x10) == 0"),
    Case("tag-illegal-man", "Illegal Man Return", TAG, illegal_man_play,
         tags=["tag", "tag-match", "illegal-man"],
         goal=f"{f(0, 'state')} == 0x92"),
    Case("tag-apron-waiting", "Apron Partner Waiting", TAG, apron_waiting_play,
         tags=["tag", "tag-match", "apron"],
         goal=f"{f(0, 'state')} == 0x95"),
    Case("tag-double-team", "Double Team Grapple", DOUBLE_TEAM, double_team_play,
         tags=["tag", "tag-match", "double-team", "grapple"],
         goal=f"{f(0, 'state')} == 0x83 && {f(1, 'state')} == 0x84"
              + f" && {f(2, 'state')} == 0x85"),
    Case("tag-no-tag", "Tornado Tag (All Four In Ring)", NO_TAG, no_tag_play,
         tags=["tag", "tag-match", "tornado", "no-tag"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(2, 'state')} == 1 && {f(3, 'state')} == 1"
              + f" && {f(0, 'location')} == 1 && {f(1, 'location')} == 1"
              + f" && {f(2, 'location')} == 1 && {f(3, 'location')} == 1"
              + " && (u32(RAM:0xa9950) & 0x40) != 0"),
]
