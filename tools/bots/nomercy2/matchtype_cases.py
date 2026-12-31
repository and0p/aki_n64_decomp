"""Triple threat, handicap and falls count anywhere, with every wrestler played by a pad.

Each match is set up through its own menus segment. In the triple threat P1 faces P2, P2 faces P3 and P3 faces
P1; in the handicap match P1 and P2 are partners (nobody tags) against P3.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, poke  # noqa: E402
from nmbot.bot import Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
from endings_cases import COUNTS_LEFT, beaten, cover, value  # noqa: E402
from singles_cases import f, lockup, slam, st, tap, together, until, wait  # noqa: E402

TRIPLE = "8ff5bf91-cb54-4281-b111-ba12b6ca3a20"      # Exhibition Triple Threat P1vsP2vsP3 (match start)
HANDICAP = "1b3f9bad-92f9-4570-b227-7aa68aebb945"    # Exhibition Handicap P1&P2vsP3 (match start)
HARDCORE = "32646b63-13d9-4c3a-b2d6-e3edb28c2e74"    # Exhibition Falls Count Anywhere P1vsP2 (match start)
TRIPLE_REACH = "triple-v1/in-reach-(triple-threat)"
HANDICAP_REACH = "handicap-v1/in-reach-(handicap)"
HARDCORE_FLOOR = "hardcore-v1/on-the-floor-(falls-count-anywhere)"

CASES: list[Case] = []


def case(name, title, start, tags, goal, **kw):
    def add(play):
        def run(bot):
            bot.run(4)
            return play(bot, *(bot.player(p) for p in (1, 2, 3)))
        CASES.append(Case(name, title, start, run, tags=tags.split(), goal=goal, **kw))
        return play
    return add


def out(p, side: str):
    return p.exit_ring_gen(side, "floor")


def count_out(bot, *pairs):
    """Everyone to their place, then the count moved on to its last number."""
    together(bot, *pairs)
    wait(bot, lambda: 0 < value(bot, COUNTS_LEFT) < 10, 150, "no count")
    bot.poke(COUNTS_LEFT, [1, 0, 0, 0])


def pin(bot, p):
    """P1's or P3's slam and pin on the wrestler it faces, who stays down."""
    poke.field(bot, p.opp.index, "health", 5)
    together(bot, (p, slam(p, "A", "UP")))
    poke.field(bot, p.opp.index, "escape", 900)
    together(bot, (p, cover(p)))


# ---- triple threat --------------------------------------------------------------------------------

@case("triple-reach", "In Reach (Triple Threat)", TRIPLE, "hub cfg-triple-v1", f"{st(1, 1)} && {f(2, 'state')} == 1",
      extra={"nm-situation": "P1 and P2 in reach mid-ring and facing each other, P3 a few steps away"})
def _(bot, p1, p2, p3):
    together(bot, (p1, p1.walk_gen(-35, 0, tol=10)), (p2, tap("C Right"), p2.walk_gen(35, 0, tol=10)), (p3, p3.walk_gen(130, 100, tol=12)))


@case("triple-pin-broken", "Third Man Breaks Up Pin", TRIPLE_REACH, "triple-threat pin break-up", f"{st(0x44, 0x45)} && {f(2, 'state')} == 0x29")
def _(bot, p1, p2, p3):
    poke.field(bot, 1, "health", 5)
    together(bot, (p1, slam(p1, "A", "UP")), (p3, p3.walk_gen(118, 84, tol=10)))
    poke.field(bot, 1, "escape", 900)

    def between():
        return (p1.me.x + p2.me.x) / 2, (p1.me.z + p2.me.z) / 2

    def save():
        yield from until(p3, lambda: p1.me.state == 0x44, 200, "no pin")
        yield from p3._walk_gen(between, 75, 200)
        yield from tap("B")
    together(bot, (p1, cover(p1)), (p3, save()))
    wait(bot, lambda: bot.w[0].state != 0x44, 60, "the pin is not broken")
    poke.field(bot, 1, "escape", 30)


@case("triple-pin", "Pin Wins (Triple Threat)", TRIPLE_REACH, "triple-threat pin match-end", f"{st(0x44, 0x45)}", end="match-over")
def _(bot, p1, p2, p3):
    pin(bot, p1)
    beaten(bot)


@case("triple-one-out", "One Counted Out And Kept Out, Play Goes On", TRIPLE, "triple-threat count-out floor", f"s32(RAM:{COUNTS_LEFT:#x}) == 0 && {f(2, 'location')} == 4")
def _(bot, p1, p2, p3):
    count_out(bot, (p3, out(p3, "right")), (p1, p1.walk_gen(-35, 60, tol=12)), (p2, p2.walk_gen(-35, -60, tol=12)))
    wait(bot, lambda: value(bot, COUNTS_LEFT) == 0, 200, "the count does not end")
    wait(bot, lambda: not bot.w[2].role_flags & 0x10, 20, "P3 is still in the match")

    def try_to_come_in():
        yield from p3.walk_gen(300, 110, tol=20)
        yield Intent(hold=("LEFT",), ticks=16)
        yield from tap("C Up", "LEFT")
        yield Intent(hold=("LEFT",), ticks=20)
        if p3.me.location != 4 or p3.me.state != 1:
            raise RuntimeError("P3 came in after he was counted out")
    together(bot, (p3, try_to_come_in()))


@case("triple-two-out", "Two Counted Out, Last One Wins", TRIPLE, "triple-threat count-out floor match-end", f"s32(RAM:{COUNTS_LEFT:#x}) == 0 && {f(0, 'location')} == 1", end="match-over")
def _(bot, p1, p2, p3):
    count_out(bot, (p3, out(p3, "right")), (p2, out(p2, "left")), (p1, p1.walk_gen(0, 0, tol=12)))
    beaten(bot)


@case("triple-all-out", "All Three Counted Out", TRIPLE, "triple-threat count-out floor draw match-end", f"s32(RAM:{COUNTS_LEFT:#x}) == 0 && {f(0, 'location')} == 4", end="match-over")
def _(bot, p1, p2, p3):
    count_out(bot, (p3, out(p3, "right")), (p2, out(p2, "left")), (p1, out(p1, "top")))
    beaten(bot)


def rope_push(bot, p1, p2, p3, *way):
    """P1 in the ring pushes P2 on the apron along the right-hand ropes; P3 stands at their top end."""
    together(bot, (p2, p2.walk_gen(150, -60, tol=12), p2.exit_ring_gen("right", "apron")), (p1, p1.walk_gen(150, -30, tol=12)),
             (p3, p3.walk_gen(197, 130, tol=8)))
    together(bot, (p1, p1.approach_gen(95, 200), lockup(p1, walk=False), tap("C Down", *way)))
    wait(bot, lambda: bot.w[0].state == 0x11, 60, "no rope push")


@case("triple-rope-push-away", "Rope Push Away From Third Man", TRIPLE, "triple-threat rope-push apron", f"{st(0x11, 0x12)} && {f(2, 'x')} > 190")
def _(bot, p1, p2, p3):
    rope_push(bot, p1, p2, p3)


@case("triple-rope-push-into", "Rope Push Into Third Man", TRIPLE, "triple-threat rope-push apron", f"{st(0x11, 0x12)} && {f(2, 'x')} > 190")
def _(bot, p1, p2, p3):
    rope_push(bot, p1, p2, p3, "UP")


@case("triple-carry-lift-end-hit", "Carrier Struck As The Lift Ends, Carried Man Hangs In The Air", TRIPLE_REACH,
      "BUG triple-threat lockup rear carry strike third-man", f"{f(0, 'state')} == 0x22 && {f(1, 'state')} == 0x82 && {f(1, 'step')} == 2")
def _(bot, p1, p2, p3):
    """The game's own bug. On the one tick between the lift's end and the carrier being marked as holding (the 75th
    after 0x81 starts) an ordinary strike lands on the carrier, and nothing tells the carried man. P1's strike at
    him does nothing, and he walks away; once P2's time is out his escape move plays on P1 across the ring."""
    poke.field(bot, 1, "health", 31)        # so that the lift works

    def carry():
        yield from lockup(p1)
        yield from p1._go_behind_gen()
        yield from tap("C Up")
        yield from until(p1, lambda: p1.me.state == 0x2D or p1.me.step == 2 and p1.me.action_flags & 0x40, 120, "no lift")
        if p1.me.state != 0x2D:
            raise RuntimeError("the strike missed the tick")
        yield from until(p1, lambda: p1.me.state == 1, 120, "P1 stays down")
        yield from tap("C Right")           # from P3, who hit him, back to P2
        yield from until(p1, lambda: p1.me.opponent == 1, 10, "P1 does not turn to P2")
        yield from tap("B")
        yield from until(p1, lambda: p1.me.state == 1, 60, "the strike goes on")
        yield from p1.walk_gen(-60, 40, tol=12)

    def strike():
        yield from p3.walk_gen(125, -40, tol=8)
        yield from until(p3, lambda: p1.me.state == 0x81, 120, "no carry")
        yield Intent(ticks=62)              # 62 or 63: it lands 12 to 13 ticks later
        yield from tap("B")
    together(bot, (p1, carry), (p3, strike))
    if bot.w[1].state != 0x82 or bot.w[1].health != 31:
        raise RuntimeError(f"P2 is not left hanging: {bot.w[1].state:#x}, health {bot.w[1].health}")
    before = bot.w[0].health
    wait(bot, lambda: bot.w[0].state == 0x60 and bot.w[1].state == 0x5F, 200, "no escape move")
    wait(bot, lambda: bot.w[0].health < before, 120, "the escape move does no damage")

# ---- handicap ---------------------------------------------------------------------------------------

@case("handicap-reach", "In Reach (Handicap)", HANDICAP, "hub cfg-handicap-v1", f"{st(1, 1)} && {f(2, 'state')} == 1",
      extra={"nm-situation": "P3 mid-ring in reach of P1, P2 beside P1"})
def _(bot, p1, p2, p3):
    together(bot, (p1, p1.walk_gen(-50, 0, tol=10)), (p2, p2.walk_gen(-50, -75, tol=10)), (p3, p3.walk_gen(20, 0, tol=10)))


@case("handicap-team-pin", "Team Pins Lone Man", HANDICAP_REACH, "handicap pin match-end", f"{f(0, 'state')} == 0x44 && {f(2, 'state')} == 0x45", end="match-over")
def _(bot, p1, p2, p3):
    pin(bot, p1)
    beaten(bot)


@case("handicap-lone-pin", "Lone Man Pins One Of The Team", HANDICAP_REACH, "handicap pin match-end", f"{f(2, 'state')} == 0x44 && {f(0, 'state')} == 0x45", end="match-over")
def _(bot, p1, p2, p3):
    pin(bot, p3)
    beaten(bot)


@case("handicap-runner", "Both Grab A Runner", HANDICAP, "handicap double-team run grapple", f"({f(0, 'grapple_flags')} & 0x1000) != 0 && ({f(1, 'grapple_flags')} & 0x1000) != 0 && {f(0, 'move_num')} == 96")
def _(bot, p1, p2, p3):
    def in_place(p):
        return p.me.state == 1 and abs(p.me.x + 85) < 14 and abs(abs(p.me.z) - 35) < 14

    def run_in():
        yield from p3.walk_gen(185, 0, tol=8)
        yield from until(p3, lambda: in_place(p1) and in_place(p2), 200, "the team is not in place")
        yield Intent(ticks=8)
        yield from tap("C Down", "LEFT")

    def grab(p, z):
        yield from p.walk_gen(-85, z, tol=9)
        yield from until(p, lambda: p3.me.state == 3 and p3.me.x < 85, 300, "no runner")
        yield from tap("A")
    together(bot, (p3, run_in()), (p1, grab(p1, -35)), (p2, grab(p2, 35)))
    wait(bot, lambda: bot.w[0].grapple_flags & 0x1000, 40, "no double-team grab")


@case("handicap-partner-out", "One Partner Out, Lone Man Wins", HANDICAP, "handicap count-out floor match-end", f"s32(RAM:{COUNTS_LEFT:#x}) == 0 && {f(0, 'location')} == 4 && {f(1, 'location')} == 1", end="match-over")
def _(bot, p1, p2, p3):
    count_out(bot, (p1, out(p1, "bottom")), (p2, p2.walk_gen(-60, 0, tol=12)), (p3, p3.walk_gen(60, 0, tol=12)))
    beaten(bot)


@case("handicap-both-sides-out", "One From Each Side Counted Out", HANDICAP, "handicap count-out floor draw match-end", f"s32(RAM:{COUNTS_LEFT:#x}) == 0 && {f(0, 'location')} == 4 && {f(2, 'location')} == 4", end="match-over")
def _(bot, p1, p2, p3):
    count_out(bot, (p1, out(p1, "bottom")), (p2, p2.walk_gen(0, 0, tol=12)), (p3, out(p3, "right")))
    beaten(bot)


@case("handicap-lone-out", "Lone Man Counted Out", HANDICAP, "handicap count-out floor match-end", f"s32(RAM:{COUNTS_LEFT:#x}) == 0 && {f(2, 'location')} == 4", end="match-over")
def _(bot, p1, p2, p3):
    count_out(bot, (p3, out(p3, "right")), (p1, p1.walk_gen(40, 40, tol=12)), (p2, p2.walk_gen(40, -40, tol=12)))
    beaten(bot)


# ---- falls count anywhere -----------------------------------------------------------------------------

@case("hardcore-floor", "On The Floor (Falls Count Anywhere)", HARDCORE, "hub cfg-hardcore-v1", f"{st(1, 1)} && {f(0, 'location')} == 4 && {f(1, 'location')} == 4",
      extra={"nm-situation": "both on the floor in reach, on the right-hand side"})
def _(bot, p1, p2, _3):
    together(bot, (p1, p1.walk_gen(150, -40, tol=14), out(p1, "right"), p1.walk_gen(330, -35, tol=12)), (p2, p2.walk_gen(150, 40, tol=14), out(p2, "right"), p2.walk_gen(330, 35, tol=12)))


@case("hardcore-floor-pin", "Pin On The Floor", HARDCORE_FLOOR, "falls-anywhere floor pin match-end", f"{st(0x44, 0x45)} && {f(0, 'location')} == 4", end="match-over")
def _(bot, p1, p2, _3):
    pin(bot, p1)
    beaten(bot)


@case("hardcore-floor-submission", "Submission On The Floor", HARDCORE_FLOOR, "falls-anywhere floor hold submission match-end", f"{st(0x48, 0x49)} && {f(0, 'location')} == 4", end="match-over")
def _(bot, p1, p2, _3):
    together(bot, (p1, slam(p1, "A", "UP")))
    for limb in range(5):
        poke.raw(bot, 1, 0x2C4 + 4 * limb, "f32", 1.0)
    poke.field(bot, 1, "spirit", 40)
    poke.field(bot, 1, "escape", 900)

    def stay():
        yield from until(p2, lambda: p2.me.state == 0x49, 400, "no hold")
        yield from until(p2, lambda: p2.me.state != 0x49, 400, "no give-up", hold=(game.STICK,))
    together(bot, (p1, p1.walk_gen(430, 40, tol=22), p1.walk_gen(430, 200, tol=22), p1.walk_gen(370, 225, tol=32), tap("A"), until(p1, lambda: p1.me.state == 0x48, 300, "no hold")), (p2, stay()))
    beaten(bot)
