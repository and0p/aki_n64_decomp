"""Cases from the 1v2v3v4 tag match: tag mechanics and double-team grapples."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, poke  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


TAG = "94c9030e-6a11-43f6-bed2-a85701dd4e3b"
TAG_IN = "8bb35303-ec04-4e1b-9491-566fb9663e41"
TAG_ILLEGAL = "80ab2af6-8ee9-46b4-bd06-3e96ed7571f0"
DOUBLE_TEAM = "cbd33d8f-8661-4be6-bf03-4c745b744831"
NO_TAG = "1c49c697-a674-4bdc-a9ab-161afd676edc"
TAIL_TICKS = 30


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def tag_in_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("C Up+DOWN", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 0x94 and p2.wrestler.state == 0x93,
               30, "the tag exchange did not start")
    wait_until(bot, lambda: p2.wrestler.state == 1
               and (p2.wrestler.role_flags & 0x10) != 0, 120,
               "P2 did not become the legal man")
    bot.run_together(p2.task(p2.enter_ring_gen()))
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and p1.wrestler.location == 1 and p2.wrestler.location == 1
               and (p1.wrestler.role_flags & 0x10) == 0
               and (p2.wrestler.role_flags & 0x10) != 0, 200,
               "P2 did not enter the ring with the legal role")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def illegal_man_play(bot):
    p1, p2 = bot.players(1, 2)
    wait_until(bot, lambda: p1.wrestler.state == 0x92, 180,
               "the illegal man was not sent back")
    # Let the 0x92 walker reach the apron and stop being the illegal man in the ring.
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and p1.wrestler.location == 2 and p2.wrestler.location == 1
               and (p1.wrestler.role_flags & 0x10) == 0
               and (p2.wrestler.role_flags & 0x10) != 0, 600,
               "the illegal man did not settle back on the apron")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def illegal_stay_play(bot):
    p1, p2, p3, p4 = bot.players(1, 2, 3, 4)
    # Stage a real pin on the legal partner: the illegal man in the ring is allowed
    # to stay while his partner is in a hold.
    poke.field(bot, 1, "x", 0)
    poke.field(bot, 1, "z", 0)
    poke.field(bot, 1, "health", 20)
    poke.field(bot, 1, "spirit", 0)
    poke.field(bot, 1, "state", 0x31)
    poke.field(bot, 1, "step", 0)
    poke.field(bot, 2, "x", 50)
    poke.field(bot, 2, "z", 0)
    bot.run(2)
    p3.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: p3.wrestler.state == 0x44 and p2.wrestler.state == 0x45,
               80, "the pin did not start")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def apron_save_play(bot):
    p1, p2, p3, p4 = bot.players(1, 2, 3, 4)
    # P1 is waiting on the apron; stage a pin on P2 so P1 has a partner to save.
    poke.field(bot, 1, "x", -80)
    poke.field(bot, 1, "z", -80)
    poke.field(bot, 1, "health", 20)
    poke.field(bot, 1, "spirit", 0)
    poke.field(bot, 1, "state", 0x31)
    poke.field(bot, 1, "step", 0)
    poke.raw(bot, 1, 0x10C, "s32", 1024)
    poke.field(bot, 2, "x", -130)
    poke.field(bot, 2, "z", -80)
    poke.raw(bot, 2, 0x10C, "s32", 1024)
    bot.run(2)
    p1.press("C Up+RIGHT", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 0x95, 40,
               "P1 did not enter the apron waiting state")
    p3.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: p3.wrestler.state == 0x44 and p2.wrestler.state == 0x45
               and (p2.wrestler.action_flags & 0x80) != 0, 100,
               "the pin did not start while P1 waited")
    bot.run(2)
    p1.press("C Up", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 1, 20,
               "P1 did not leave the waiting state to save the partner")
    bot.run_together(p1.task(p1.enter_ring_gen()))
    wait_until(bot, lambda: p1.wrestler.state == 1 and p1.wrestler.location == 1
               and p3.wrestler.state == 0x44 and p2.wrestler.state == 0x45, 120,
               "P1 did not enter the ring while the partner was held")
    # Step up to the pinner and break the pin up; P1 must actually hit the pinner.
    p1.hold("UP")
    bot.run(6)
    p1.release("UP")
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state in (0x29, 0x2A)
               and (bot.observe({"v": "u16(RAM:0x15a0dc)"})["v"] & 0x10) != 0,
               80, "P1's break-up did not reach the pinner")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p1.wrestler.location == 1
               and p2.wrestler.state == 1 and p3.wrestler.state == 1, 500,
               "the partner save did not settle with both wrestlers standing")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def illegal_floor_play(bot):
    p1, p2 = bot.players(1, 2)
    p1.press("C Up+LEFT", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.location == 4, 100,
               "P1 did not drop to the floor")
    wait_until(bot, lambda: p1.wrestler.state == 0x92, 260,
               "P1 did not start the floor illegal-man return")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p1.wrestler.location == 2
               and p2.wrestler.state == 1 and p2.wrestler.location == 1
               and (p1.wrestler.role_flags & 0x10) == 0
               and (p2.wrestler.role_flags & 0x10) != 0, 400,
               "P1 did not climb back to the apron")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def corner_tag_in_play(bot):
    p1, p2 = bot.players(1, 2)
    # P1 is the illegal man in the ring; P2 is legal. P1 climbs to the corner
    # and takes the tag in from the perch (the at_step2 exchange).
    bot.run_together(p1.climb())
    bot.run_together(p2.go_to(-200, -200, tol=12, max_ticks=200))
    p1.press("C Up", ticks=TAP_TICKS)
    wait_until(bot, lambda: (p1.wrestler.role_flags & 0x10) != 0
               and (p2.wrestler.role_flags & 0x10) == 0, 120,
               "P1 did not take the tag in from the corner")
    wait_until(bot, lambda: p1.wrestler.state == 0x0A and p2.wrestler.state == 1,
               120, "the corner tag-in did not settle")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def tag_back_play(bot):
    p1, p2 = bot.players(1, 2)
    # P1 is on the apron, P2 is the legal man in the ring.
    bot.run_together(p2.go_to(-190, -170, tol=15))
    p1.press("C Up", ticks=TAP_TICKS)
    wait_until(bot, lambda: (p1.wrestler.role_flags & 0x10) != 0
               and (p2.wrestler.role_flags & 0x10) == 0, 120,
               "P1 did not tag P2 back")
    bot.run_together(p1.task(p1.enter_ring_gen()))
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and p1.wrestler.location == 1 and p2.wrestler.location == 2
               and (p1.wrestler.role_flags & 0x10) != 0
               and (p2.wrestler.role_flags & 0x10) == 0, 600,
               "the tag back did not settle with P1 legal in the ring and P2 on the apron")
    for _ in range(TAIL_TICKS):
        bot.run(1)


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
    Case("tag-in", "Tag In", TAG, tag_in_play,
         tags=["tag", "tag-match", "tag-in"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(0, 'location')} == 1 && {f(1, 'location')} == 1"
              + f" && ({f(0, 'role_flags')} & 0x10) == 0"
              + f" && ({f(1, 'role_flags')} & 0x10) != 0"),

    Case("tag-illegal-man", "Illegal Man Return", TAG_IN, illegal_man_play,
         tags=["tag", "tag-match", "illegal-man"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(0, 'location')} == 2 && {f(1, 'location')} == 1"
              + f" && ({f(0, 'role_flags')} & 0x10) == 0"
              + f" && ({f(1, 'role_flags')} & 0x10) != 0"),

    Case("tag-illegal-stay", "Illegal Man Stays While Partner Held", TAG_IN, illegal_stay_play,
         tags=["tag", "tag-match", "illegal-man", "hold"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'location')} == 1"
              + f" && ({f(0, 'role_flags')} & 0x10) == 0"
              + f" && {f(1, 'state')} == 0x45 && {f(2, 'state')} == 0x44"),
    Case("tag-illegal-floor", "Illegal Man Returns From Floor", TAG_ILLEGAL, illegal_floor_play,
         tags=["tag", "tag-match", "illegal-man", "floor"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(0, 'location')} == 2 && {f(1, 'location')} == 1"
              + f" && ({f(0, 'role_flags')} & 0x10) == 0"
              + f" && ({f(1, 'role_flags')} & 0x10) != 0"),
    Case("tag-apron-save", "Apron Partner Saves", TAG_ILLEGAL, apron_save_play,
         tags=["tag", "tag-match", "apron", "hold"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'location')} == 1"
              + f" && {f(1, 'state')} == 1 && {f(2, 'state')} == 1"
              + f" && ({f(0, 'role_flags')} & 0x10) == 0"),
    Case("tag-corner-in", "Partner Tags In From Corner", TAG_IN, corner_tag_in_play,
         tags=["tag", "tag-match", "corner", "tag-in"],
         goal=f"{f(0, 'state')} == 0x0A && {f(1, 'state')} == 1"
              + f" && ({f(0, 'role_flags')} & 0x10) != 0"
              + f" && ({f(1, 'role_flags')} & 0x10) == 0"),
    Case("tag-back", "Tag Back In", TAG_ILLEGAL, tag_back_play,
         tags=["tag", "tag-match", "tag-back"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(0, 'location')} == 1 && {f(1, 'location')} == 2"
              + f" && ({f(0, 'role_flags')} & 0x10) != 0"
              + f" && ({f(1, 'role_flags')} & 0x10) == 0"),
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
