"""Cases from the 1v2v3v4 tag match: tag mechanics and double-team grapples."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.bot import TAP_TICKS, Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


TAG = "94c9030e-6a11-43f6-bed2-a85701dd4e3b"
TAG_IN = "8bb35303-ec04-4e1b-9491-566fb9663e41"
TAG_ILLEGAL = "80ab2af6-8ee9-46b4-bd06-3e96ed7571f0"
DOUBLE_TEAM = "cbd33d8f-8661-4be6-bf03-4c745b744831"
PINNED = "838162ea-2764-4e8f-b956-ae1f2cfdca7d"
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


def enter_while_pinned(bot, p2):
    """P2, the illegal man, comes in from the apron while P3 is pinning P1."""
    bot.run_together(p2.task(p2.enter_ring_gen()))
    if bot.w[2].state != 0x44:
        raise RuntimeError("the pin was over before P2 was in the ring")


def illegal_stay_play(bot):
    p2 = bot.player(2)
    bot.run(4)
    enter_while_pinned(bot, p2)
    bot.mark("P2 stays inside while P1 is held")
    bot.run(20)
    if p2.wrestler.location != 1:
        raise RuntimeError("P2 did not stay in the ring")
    wait_until(bot, lambda: bot.w[2].state != 0x44, 400, "the pin did not end")
    bot.mark("P1 kicks out")
    wait_until(bot, lambda: p2.wrestler.location == 2 and p2.wrestler.state == 1, 600,
               "P2 was not sent back to the apron")


def apron_save_play(bot):
    p1, p2, p3 = bot.players(1, 2, 3)
    bot.run(4)
    p1.hold(game.STICK)  # stays down: the stick keeps the kick-out from happening
    enter_while_pinned(bot, p2)

    def save():
        yield from p2._walk_gen(lambda: ((p1.wrestler.x + p3.wrestler.x) / 2,
                                         (p1.wrestler.z + p3.wrestler.z) / 2), 75, 300)
        yield Intent(press=("B",), ticks=TAP_TICKS)

    bot.run_together(p2.task(save()))
    wait_until(bot, lambda: p2.wrestler.state == 0x29, 10, "P2 did not start the break-up")
    wait_until(bot, lambda: p3.wrestler.state != 0x44, 60, "the pin was not broken")
    p1.release(game.STICK)
    bot.mark("P2 breaks the pin")


def corner_tag_in_play(bot):
    p1, p2 = bot.players(1, 2)
    # P1 is the illegal man in the ring; P2 is legal. P1 climbs the corner while P2 walks over,
    # and takes the tag in from the perch (the at_step2 exchange).
    bot.run(4)
    bot.run_together(p1.climb("bottom-left"), p2.go_to(-200, -200, tol=12, max_ticks=200))
    wait_until(bot, lambda: p1.wrestler.state == 0x0A, 100, "P1 did not perch")
    p1.press("C Up", ticks=TAP_TICKS)
    wait_until(bot, lambda: (p1.wrestler.role_flags & 0x10) != 0
               and (p2.wrestler.role_flags & 0x10) == 0, 120,
               "P1 did not take the tag in from the corner")


def tag_back_play(bot):
    p1, p2 = bot.players(1, 2)
    # P1 is on the apron, P2 is the legal man in the ring.
    bot.run(4)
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
    p1.hold("A")
    p2.hold("A")
    bot.run(2)
    p1.release("A")
    p2.release("A")
    wait_until(bot, lambda: p1.wrestler.state == 0x83 and p2.wrestler.state == 0x84
               and bot.w[2].state == 0x85, 60,
               "the double-team grapple did not start")
    bot.mark("Double-team lock-up")
    p1.press("A", ticks=TAP_TICKS)


def no_tag_play(bot):
    bot.run(4)
    for _ in range(15):
        bot.run(1)


def together(bot, *pairs):
    """pairs of (player, step, step, ...): each player's steps run in order, the players at once."""
    def chain(steps):
        for s in steps:
            yield from s
    bot.run_together(*(p.task(chain(steps)) for p, *steps in pairs))


def tap(button: str, *dirs: str):
    yield Intent(hold=dirs, press=(button,), ticks=TAP_TICKS)


def reach_play(bot):
    """P2 asks for the tag from his apron corner while P1 and P3 meet in the middle."""
    p1, p2, p3 = bot.players(1, 2, 3)
    bot.run(4)
    into = game.dpad_for_side({"right": "left", "left": "right", "top": "bottom", "bottom": "top"}[
        game.nearest_side(p2.me.x, p2.me.z)])

    def reach():
        while p1.me.opp_distance and abs(p1.me.z - p2.me.z) < 190:       # nearer, it would be a tag
            yield Intent(ticks=1)
        yield from tap("C Up", *into)
    together(bot, (p1, p1.walk_gen(-40, -20, tol=12)), (p3, p3.walk_gen(40, 20, tol=12)), (p2, reach()))
    wait_until(bot, lambda: p2.me.state == 0x95, 20, "P2 does not reach for the tag")
    wait_until(bot, lambda: p2.me.state == 1, 300, "P2 does not stop reaching")


def corner_pounce_play(bot):
    """P2 climbs his corner from the apron and balances on it, then squats ready to pounce."""
    p1, p2, p3 = bot.players(1, 2, 3)
    bot.run(4)
    corner = game.nearest_corner(p2.me.x, p2.me.z)
    x, z = game.corner_point(corner)
    d = game.dpad_toward(x - p2.me.x, z - p2.me.z)

    def climb():
        yield Intent(hold=tuple(d), press=("C Down",), ticks=TAP_TICKS)
        for _ in range(90):
            if p2.me.state == 0x0A and p2.me.step == 3:
                break
            yield Intent(hold=("C Down",), ticks=1)
        yield Intent(hold=("C Down",), ticks=10)
        yield Intent(hold=("C Down",), press=("L",), ticks=TAP_TICKS)
    together(bot, (p2, climb()), (p1, p1.walk_gen(-40, -20, tol=12)), (p3, p3.walk_gen(40, 20, tol=12)))
    wait_until(bot, lambda: p2.me.state == 0x95, 20, "P2 does not taunt on the corner")
    wait_until(bot, lambda: p2.me.state == 0x0A, 300, "P2 does not squat")


def both_floor_play(bot):
    """Both partners drop to the floor and are walked back to their own corners."""
    p2, p4 = bot.players(2, 4)
    bot.run(4)
    together(bot, (p2, p2._apron_to_floor_gen()), (p4, p4._apron_to_floor_gen()))
    wait_until(bot, lambda: p4.me.state == 0x92 and p4.me.location == 4, 400, "P4 is not walked back")
    wait_until(bot, lambda: all(p.me.state == 1 and p.me.location == 2 for p in (p2, p4)), 600, "not back on the aprons")


CASES = [
    Case("tag-both-floor", "Both Partners Return From Floor", TAG, both_floor_play, tags=["tag", "floor", "apron", "illegal"], goal=f"{f(3, 'state')} == 0x92 && {f(3, 'location')} == 4"),
    Case("tag-reach", "Partner Reaches For The Tag", TAG, reach_play, tags=["tag", "apron", "reach"], goal=f"{f(1, 'state')} == 0x95"),
    Case("tag-corner-pounce", "Partner Balances On The Corner", TAG, corner_pounce_play, tags=["tag", "apron", "corner", "taunt"], goal=f"{f(1, 'state')} == 0x95"),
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

    Case("tag-illegal-stay", "Illegal Man Stays While Partner Held", PINNED, illegal_stay_play,
         tags=["tag", "tag-match", "illegal-man", "hold"],
         goal=f"{f(0, 'state')} == 0x45 && {f(2, 'state')} == 0x44"
              + f" && {f(1, 'state')} == 1 && {f(1, 'location')} == 1"
              + f" && ({f(1, 'role_flags')} & 0x10) == 0"),
    Case("tag-apron-save", "Apron Partner Saves", PINNED, apron_save_play,
         tags=["tag", "tag-match", "apron", "hold"],
         goal=f"{f(1, 'state')} == 0x29 && {f(0, 'state')} == 0x45 && {f(2, 'state')} == 0x44"),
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
