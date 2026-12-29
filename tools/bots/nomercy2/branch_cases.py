"""What is left of the match code the moves run: branches the game takes by itself (where the two stand, what one of
them is doing, finisher mode), not moves that differ only by a wrestler's own move list."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, moveset, poke  # noqa: E402
from nmbot.bot import HOLD_TICKS, Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
from move_cases import FRONT_STRONG, ROLLING, STRONG_B_SIDE  # noqa: E402
from endings_cases import cover  # noqa: E402
from singles_cases import (APRON, CORNER, FLOOR, NEUTRAL, PERCHED, back_off_and_run, chances, f, lockup, slam,  # noqa: E402
                           st, tap, together, until, wait)

CASES: list[Case] = []
TAG = "94c9030e-6a11-43f6-bed2-a85701dd4e3b"


def case(name, title, start, tags, goal, held=None, **kw):
    """`held`: a button the setup ends on, kept down from the first frame."""
    def add(play):
        def run(bot):
            if held:
                bot.hold_on(1, held)
            bot.run(4)
            return play(bot, *(bot.player(p) for p in (1, 2, 3, 4) if bot.w[p - 1].present))
        CASES.append(Case(name, title, start, run, tags=tags.split(), goal=goal, **kw))
        return play
    return add


def special_mode(bot, slot):
    """SPECIAL lit up and called: what the stick does next is the finisher."""
    poke.field(bot, slot, "meter_flags", bot.w[slot].meter_flags | 0x04)


def stick(ticks: int = 3):
    yield Intent(hold=(game.STICK,), ticks=ticks)


def flags(slot: int, bits: int) -> str:
    return f"({f(slot, 'grapple_flags')} & {bits:#x}) == {bits:#x}"


# ---- lock-ups across the ropes and in the corner ----------------------------------------------------------


def grab(p, strong=True):
    yield from p.approach_gen(70, 200)
    yield from tap("A", ticks=HOLD_TICKS if strong else 2)
    yield from until(p, lambda: p.me.state == 0x51 and p.me.step == 2, 80, "no lock-up")


@case("apron-special", "Apron Finisher From Apron", APRON, "apron lockup strong special finisher stick",
      f"{f(0, 'move_num')} == 151")
def _(bot, p1, p2):
    moveset.give(bot, 0, 151, 4340, 0)
    moveset.specials_b(bot, 0, 0x100)
    special_mode(bot, 0)
    together(bot, (p1, grab(p1), stick()))
    wait(bot, lambda: bot.w[0].move_num == 151, 20, "no finisher")


@case("apron-strong-ring", "Apron Strong Move From Ring", APRON, "apron lockup strong a p2", f"{f(1, 'move_num')} == 146")
def _(bot, p1, p2):
    together(bot, (p2, grab(p2), tap("A")))
    wait(bot, lambda: bot.w[1].move_num == 146, 20, "no move")


@case("apron-special-ring", "Apron Finisher From Ring", APRON, "apron lockup strong special finisher stick p2",
      f"{f(1, 'move_num')} == 147")
def _(bot, p1, p2):
    moveset.give(bot, 1, 147, 4290, 0)
    moveset.specials_b(bot, 1, 0x80)
    special_mode(bot, 1)
    together(bot, (p2, grab(p2), stick()))
    wait(bot, lambda: bot.w[1].move_num == 147, 20, "no finisher")


@case("apron-strong", "Apron Strong Move From Apron", APRON, "apron lockup strong a", f"{f(0, 'move_num')} == 150")
def _(bot, p1, p2):
    together(bot, (p1, grab(p1), tap("A")))
    wait(bot, lambda: bot.w[0].move_num == 150, 20, "no move")


@case("apron-lockup-walk", "Walk Along Ropes In Apron Lock-up", APRON, "apron lockup walk", f"{st(0x51, 0x52)} && {flags(0, 0x400)}")
def _(bot, p1, p2):
    def walk():
        yield Intent(hold=("UP",), ticks=22)
        yield Intent(hold=("DOWN",), ticks=22)
        yield from tap("R")
    together(bot, (p1, grab(p1), walk))


@case("apron-running-grapple", "Running Grapple At Apron", APRON, "apron running grapple p2", f"{f(1, 'move_num')} == 145 && {flags(1, 0x240)}")
def _(bot, p1, p2):
    def go():
        yield from tap("C Down", "RIGHT")
        yield from until(p2, lambda: p2.me.state == 3 and p2.me.step == 2, 40, "no run")
        yield from until(p2, lambda: p2.me.state != 3, 60, "nothing", hold=("A",))
    together(bot, (p2, p2.walk_gen(-20, bot.w[0].z, tol=9), go))
    wait(bot, lambda: bot.w[1].move_num == 145, 60, "no move")


def rear_slump(bot):
    """P2 slumped facing the turnbuckle: the face-down slump, from its own setup step."""
    poke.field(bot, 1, "pose_flags", bot.w[1].pose_flags | 1)
    poke.field(bot, 1, "step", 3)


@case("corner-rear-finisher", "Finisher (Corner, Rear)", CORNER, "corner lockup rear strong special finisher stick", f"{f(0, 'move_num')} == 138")
def _(bot, p1, p2):
    rear_slump(bot)
    special_mode(bot, 0)
    together(bot, (p1, lambda: iter([Intent(ticks=2)]), lockup(p1, strong=True), stick()))
    wait(bot, lambda: bot.w[0].move_num == 138, 20, "no finisher")


# ---- moves that go on ----------------------------------------------------------------------------------------

@case("chain-strike", "Lock-up Move Ends In A Strike", FRONT_STRONG, "lockup strong front chain strike", f"{st(0x23)} && {f(0, 'move_num')} == 186")
def _(bot, p1, p2):
    moveset.give(bot, 0, STRONG_B_SIDE, 5320)
    chances(bot, False)
    together(bot, (p1, tap("B", "LEFT")))
    wait(bot, lambda: bot.w[0].state == 0x23, 300, "no strike")


@case("chain-heavy", "Rolling Move Turned On Him By A Super Heavy", FRONT_STRONG, "lockup strong front chain super-heavy", st(0x5E, 0x5D))
def _(bot, p1, p2):
    moveset.give(bot, 0, STRONG_B_SIDE, ROLLING)
    moveset.traits(bot, 1, 0x1C00, moveset.SUPER_HEAVY)
    chances(bot, False)
    together(bot, (p1, tap("B", "LEFT")))
    wait(bot, lambda: bot.w[0].state == 0x5E, 500, "the second move is not turned around")


# ---- off the turnbuckle ---------------------------------------------------------------------------------------

TRIPLE = "triple-v1/in-reach-(triple-threat)"
PERCHED_AT_DOWNED = "exhibition-v2/turnbuckle-downed"
DIVE_INTO_PIN = 12320       # flags 0x10 and 0x200: hurts the diver when dodged, pins when it lands across


def lie(bot, slot, ticks=420):
    poke.field(bot, slot, "escape", ticks)


def perch(p, ready=lambda: True):
    """Up the nearest corner; there with A kept down until it is time."""
    yield from p.climb_gen()
    yield from until(p, ready, 200, "it never came", hold=("A",))


def slam_near_corner(bot, p1, p2):
    """P2 on his back in front of the far right corner."""
    yield from slam(p1, "A", "UP")
    lie(bot, 1, 900)


@case("dive-dodged-hurt", "Dive Dodged On The Ground, Diver Hurt", NEUTRAL, "turnbuckle aerial downed dodge miss",
      f"{f(0, 'step')} == 6 && {f(0, 'state')} == 0x7B")
def _(bot, p1, p2):
    moveset.give(bot, 0, 261, DIVE_INTO_PIN, 0)
    together(bot, (p1, p1.walk_gen(-30, -30, tol=10)), (p2, p2.walk_gen(30, 30, tol=10)))
    together(bot, (p1, slam_near_corner(bot, p1, p2), lambda: p1.walk_gen(30, 170, tol=20), lambda: perch(p1)))
    lie(bot, 1, 16)
    wait(bot, lambda: bot.w[0].state == 0x7B and bot.w[0].step == 6, 100, "not dodged")


def triple_near_corner(bot, p1, p2, p3):
    """The same with P3 on the way to the corner, facing P2."""
    together(bot, (p1, p1.walk_gen(-30, -30, tol=10)), (p2, p2.walk_gen(30, 30, tol=10)),
             (p3, tap("C Right"), p3.walk_gen(40, 185, tol=14)))
    together(bot, (p1, slam_near_corner(bot, p1, p2)))


@case("dive-breaks-pin", "Dive Breaks Up Pin", TRIPLE, "triple-threat turnbuckle aerial downed pin break-up",
      f"{f(2, 'state')} == 0x7B && {f(0, 'state')} == 0x44")
def _(bot, p1, p2, p3):
    poke.field(bot, 1, "health", 5)
    triple_near_corner(bot, p1, p2, p3)

    def pin():
        yield Intent(ticks=45)          # so that P3 is up there by the time he is pinned
        yield from cover(p1)
    together(bot, (p1, pin), (p3, perch(p3, lambda: p1.me.state == 0x44)))
    wait(bot, lambda: bot.w[2].state == 0x7B, 30, "no dive")
    wait(bot, lambda: bot.w[0].state != 0x44, 60, "the pin goes on")


@case("dive-outside-downed", "Dive At Downed Outside", FLOOR, "turnbuckle aerial downed floor", f"{f(0, 'move_num')} == 264")
def _(bot, p1, p2):
    moveset.give(bot, 0, 264, 12380, 0)
    moveset.specials(bot, 0, 0x100)

    def up():
        yield from slam(p1, "A")
        lie(bot, 1, 900)
        yield from p1.enter_ring_gen("right")
        yield from perch(p1)
    together(bot, (p1, up))
    wait(bot, lambda: bot.w[0].move_num == 264 and bot.w[0].state in (0x7A, 0x7D), 30, "no dive")


@case("dive-at-apron", "Dive At One On Apron", APRON, "turnbuckle aerial apron p2", f"{f(1, 'move_num')} == 263 && {f(0, 'state')} == 0x70")
def _(bot, p1, p2):
    chances(bot, False)
    together(bot, (p2, p2.walk_gen(150, 150, tol=14), lambda: perch(p2)))
    wait(bot, lambda: bot.w[0].state == 0x70, 100, "missed")


@case("dive-behind-taunt", "Dive Hits Taunting Man From Behind", PERCHED, "turnbuckle aerial taunt behind", f"{f(0, 'state')} == 0x79 && {f(1, 'health')} < 255",
      held="A")
def _(bot, p1, p2):
    chances(bot, False)
    poke.field(bot, 1, "facing", int(p1.me.facing))
    together(bot, (p2, stick()))
    bot.release_on(1, "A")
    wait(bot, lambda: bot.w[1].health < 255, 90, "missed")


@case("apron-run-climb", "Run Along Apron Up Turnbuckle", APRON, "apron running turnbuckle climb", f"{st(0x0A)} && {f(0, 'step')} == 3")
def _(bot, p1, p2):
    def go():
        yield from tap("C Down", "DOWN")
        yield from until(p1, lambda: p1.me.state == 3 and p1.me.step == 2, 40, "no run")
        yield from until(p1, lambda: p1.me.state != 3, 60, "no corner", hold=("C Down",))
        yield from until(p1, lambda: p1.me.step == 3, 90, "not up", hold=("A",))
    together(bot, (p1, go), (p2, p2.walk_gen(110, -100, tol=14)))


@case("run-flying-hit", "Running Flying Move Hits", NEUTRAL, "running ropes aerial hit", f"{st(0x78)} && {f(1, 'health')} < 255")
def _(bot, p1, p2):
    moveset.give(bot, 0, 278, 12920, 0)
    moveset.specials(bot, 0, 0x80000)
    chances(bot, False)

    def go():
        yield from tap("C Down", "RIGHT")
        yield from until(p1, lambda: p1.me.state == 3 and p1.me.step == 2, 40, "no run")
        yield from until(p1, lambda: p1.me.x >= 131, 60, "not at the ropes")
        yield from tap("A")
        yield from until(p1, lambda: p2.me.health < 255, 60, "missed")
    together(bot, (p1, p1.walk_gen(20, 0, tol=12)), (p2, p2.walk_gen(-30, 60, tol=12)))
    together(bot, (p1, go), (p2, until(p2, lambda: p1.me.x > 100, 90, "no run"), p2.walk_gen(60, 0, tol=10)))


# ---- running ----------------------------------------------------------------------------------------------------

@case("run-off-near-ropes", "Run Started With Back To Near Ropes", NEUTRAL, "running ropes rebound start", f"{st(4)} && {f(0, 'step')} >= 5")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(192, 0, tol=8), lambda: p1.walk_gen(183, 0, tol=5), tap("C Down", "RIGHT"),
                   lambda: until(p1, lambda: p1.me.state == 4 and p1.me.step >= 5, 30, "no rebound")))


@case("run-knocks-off-apron", "Runner Off Ropes Knocks Man Off Apron", APRON, "running ropes apron knocked-off p2", f"{f(1, 'state')} == 4 && {f(0, 'state')} == 0x70")
def _(bot, p1, p2):
    def go():
        yield from tap("C Down", "RIGHT")
        yield from until(p2, lambda: p2.me.state == 4, 90, "not at the ropes")
    together(bot, (p2, p2.walk_gen(20, bot.w[0].z, tol=9), go))
    wait(bot, lambda: bot.w[0].state == 0x70, 30, "he stays up")
    together(bot, (p2, until(p2, lambda: p2.me.state == 3, 40, "no run"), tap("RIGHT")))


@case("apron-runners-collide", "Runners Collide On Apron", NEUTRAL, "apron running both-on-apron knocked-off", f"{f(0, 'location')} == 4 && {f(1, 'location')} == 4")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(190, 90, tol=14), lambda: p1.exit_ring_gen("right")), (p2, p2.walk_gen(190, -90, tol=14), lambda: p2.exit_ring_gen("right")))
    together(bot, (p1, tap("C Down", "DOWN")), (p2, tap("C Down", "UP")))
    wait(bot, lambda: bot.w[0].state in (0x2D, 0x70) and bot.w[1].state in (0x2D, 0x70), 60, "no collision")


@case("whip-into-slumped", "Whipped Into Man In Corner", TRIPLE, "triple-threat whip corner third-man", f"{f(2, 'state')} == 5 && {f(1, 'state')} == 0x2D")
def _(bot, p1, p2, p3):
    whip = ("C Down", "RIGHT", "DOWN")
    together(bot, (p1, lockup(p1), tap(*whip), lambda: until(p1, lambda: p2.me.state == 0x18 and p2.me.step == 4, 150, "not in the corner")),
             (p3, lambda: until(p3, lambda: p2.me.state == 3, 150, "no whip"), lambda: p3.walk_gen(75, 20, tol=12)))
    lie(bot, 1, 900)
    together(bot, (p1, tap("C Right"), lambda: lockup(p1), tap(*whip)))
    wait(bot, lambda: bot.w[2].state == 5, 150, "no collision")


# ---- at a man showing off -------------------------------------------------------------------------------------

@case("taunt-punished", "Grappled And Struck While Taunting", NEUTRAL, "taunt strike grapple spirit", f"{st(0x22, 0x1B)}")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(-30, 0, tol=8)), (p2, p2.walk_gen(35, 0, tol=8)))
    together(bot, (p2, stick()), (p1, lambda: iter([Intent(ticks=10)]), tap("B")))
    wait(bot, lambda: bot.w[1].state not in (1, 0x1B), 40, "not hit")
    wait(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 200, "not up")
    together(bot, (p2, stick()), (p1, lambda: iter([Intent(ticks=6)]), p1.approach_gen(60, 60), tap("A")))
    wait(bot, lambda: bot.w[0].state == 0x51, 60, "no lock-up")


# ---- partners -----------------------------------------------------------------------------------------------------

@case("tag-partner-finisher", "Finisher With Partner (A+B+L+R)", TAG, "tag double-team lockup strong finisher", f"{f(0, 'move_num')} == 70 && {st(0x55)}")
def _(bot, p1, p2, p3, p4):
    special_mode(bot, 0)
    together(bot, (p1, lockup(p1, strong=True), tap("A+B+L+R", ticks=4)))
    wait(bot, lambda: bot.w[0].move_num == 70, 30, "no finisher")


# ---- the corner ---------------------------------------------------------------------------------------------------

@case("corner-running-rear", "Running Grapple In Corner (Rear)", CORNER, "corner running grapple rear", f"{f(0, 'move_num')} == 130 && {flags(0, 0x1C0)}")
def _(bot, p1, p2):
    rear_slump(bot)
    lie(bot, 1, 400)
    back_off_and_run(bot, p1, p2, "A")
    wait(bot, lambda: bot.w[0].move_num == 130, 60, "no corner move")


@case("corner-rebound-hits", "Whip Reversal (Corner Strike) Hits", FRONT_STRONG, "whip reversal corner strike hit p2", f"{st(None, 0x1A)} && {f(0, 'health')} < 255")
def _(bot, p1, p2):
    chances(bot)
    together(bot, (p1, tap("C Down", "UP", "RIGHT"), lambda: until(p1, lambda: p1.me.state == 1, 80, "still whipping"),
                   tap("C Down", *game.dpad_toward(-1, -1))),
             (p2, lambda: iter([Intent(ticks=55)]), tap("A")))
    wait(bot, lambda: bot.w[1].state == 0x1A, 60, "no strike")
    wait(bot, lambda: bot.w[0].health < 255, 40, "missed")


@case("apron-grapple-miss", "Grapple From Apron Misses", APRON, "apron grapple whiff", f"{st(0x50)} && {f(0, 'location')} == 2")
def _(bot, p1, p2):
    together(bot, (p2, p2.walk_gen(90, 90, tol=14)), (p1, lambda: iter([Intent(ticks=30)]), tap("A")))
    wait(bot, lambda: bot.w[0].state == 0x50, 20, "no grapple")
