"""The tag and ladder setup nodes: everyone walks to their place at the same time.

They are saved as cases so record.py can rebuild them; the scenarios below them are in tag_cases.py and
ladder_cases.py. The exhibition setups are in newtree_v2.py.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, poke  # noqa: E402
from nmbot.bot import TAP_TICKS, Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
from ladder_cases import (LADDER_CARRIED, LADDER_CENTER, LADDER_KNOCK, as_near_as_it_goes,  # noqa: E402
                          get_on_ladder_gen)
from tag_cases import TAG, TAG_IN, f  # noqa: E402

LADDER_CENTER_3WAY = "3089a17c-a01c-470c-9f29-db220fbbc1c8"


def partner_pinned(bot):
    p1, p3 = bot.players(1, 3)
    bot.run(4)
    # Far enough from the ropes for no rope break, near enough to P2's apron for P2 to come in.
    bot.run_together(p1.go_to(-60, -75, tol=12), p3.go_to(0, -40, tol=15))
    poke.field(bot, 0, "health", 40)

    def slam_and_cover():
        yield from p3.grapple_move_gen("A", "none", "weak")
        yield from p3._wait_until_gen(lambda: p3.wrestler.state == 1 and p1.wrestler.state in (0x31, 0x32),
                                      400, "P1 was not slammed")
        yield Intent(press=("L",), ticks=TAP_TICKS)
        yield from p3._wait_until_gen(lambda: p3.wrestler.state == 0x44, 120, "no pin")

    def stay_down():
        yield from p1._wait_until_gen(lambda: p1.wrestler.state in (0x31, 0x32), 600, "P1 not down")
        while p3.wrestler.state != 0x44:
            yield Intent(hold=(game.STICK,), ticks=1)

    bot.run_together(p3.task(slam_and_cover()), p1.task(stay_down()))
    bot.mark("P3 pins P1")
    bot.run(2)


def double_team(bot):
    p1, p2, p3 = bot.players(1, 2, 3)
    bot.run(4)
    bot.run_together(p1.go_to(-50, -20, tol=14), p2.go_to(-50, 60, tol=14), p3.go_to(0, 20, tol=14))


def ladder_rung(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)

    def up():
        yield from get_on_ladder_gen(p1, -75, 60)
        yield Intent(hold=("UP",), ticks=25)

    bot.run_together(p1.task(up()), p2.task(as_near_as_it_goes(p2.go_to_gen(-86, 68, place="ring", tol=8))))


def ladder_corner(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)

    def stand_it_up():
        yield Intent(hold=("RIGHT", "UP"), ticks=30)
        yield Intent(press=("C Left",), ticks=5)
        yield from p1._wait_until_gen(lambda: p1.wrestler.state == 0x8D, 20, "P1 did not set the ladder up")
        yield from p1._wait_until_gen(lambda: p1.wrestler.state == 1, 120, "the setting up did not end")

    bot.run_together(p1.task(stand_it_up()), p2.go_to(0, 0, tol=15))


def ladder_weapon(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)

    def fetch():  # below the ladder
        yield from p1.walk_gen(-60, -100, tol=25)
        yield from p1.go_to_gen(338, -130, place="floor", allow=("leave_ring",))
        yield from p1.crowd_weapon_gen("right")

    def cross():  # above it
        yield from p2.walk_gen(-20, 120, tol=20)
        yield from p2.walk_gen(-100, 10, tol=12)

    bot.run_together(p1.task(fetch()), p2.task(cross()))


def ladder_whip(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)

    def round_the_ladder():
        yield from p1.walk_gen(75, -60, tol=20)
        yield from p1.walk_gen(75, 70, tol=12)

    bot.run_together(p1.task(round_the_ladder()), p2.go_to(135, 135, tol=10))


def ladder_whip_3way(bot):
    p1, p2, p3 = bot.players(1, 2, 3)
    bot.run(4)

    def out_of_the_corner():
        yield from p2.walk_gen(-195, 20, tol=20)
        yield from p2.walk_gen(40, -8, tol=8)

    # Both on the line x - z = 48, which runs into the ladder and not into P3 on its side.
    bot.run_together(p1.go_to(-35, -83, tol=6), p2.task(out_of_the_corner()),
                     p3.task(get_on_ladder_gen(p3, -190, -108)))


def standing(*slots: int) -> str:
    return " && ".join(f"{f(s, 'state')} == 1" for s in slots)


CASES = [
    Case("setup-partner-pinned", "Partner Pinned", TAG, partner_pinned, end="held",
         goal=f"{f(0, 'state')} == 0x45 && {f(2, 'state')} == 0x44 && {f(1, 'location')} == 2"),
    Case("setup-double-team", "Double Team", TAG_IN, double_team, goal=standing(0, 1, 2)),
    Case("setup-ladder-rung", "P1 On Ladder Rung", LADDER_CENTER, ladder_rung,
         goal=f"{f(0, 'state')} == 0xAE && {f(1, 'state')} == 1"),
    Case("setup-ladder-corner", "Ladder Set Up Near Corner", LADDER_CARRIED, ladder_corner,
         goal=f"{f(0, 'state')} == 0x8D"),
    Case("setup-ladder-weapon", "Ladder With Crowd Weapon Setup", LADDER_KNOCK, ladder_weapon,
         goal=f"{f(0, 'location')} == 4 && ({f(0, 'weapon_flags')} & 1) != 0"),
    Case("setup-ladder-whip", "Ladder Whip Setup", LADDER_CENTER, ladder_whip, goal=standing(0, 1)),
    Case("setup-ladder-whip-3way", "Three-Way Ladder Whip Setup", LADDER_CENTER_3WAY, ladder_whip_3way,
         goal=standing(0, 1) + f" && {f(2, 'state')} == 0xAE"),
]
