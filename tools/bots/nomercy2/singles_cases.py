"""One-on-one interactions of the exhibition tree that no earlier case file covers.

Each case starts from an existing setup and carries its own approach. When both wrestlers have somewhere to
go they walk together; the player who waits for something waits inside its own task (`until`).
"""
from __future__ import annotations

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, poke  # noqa: E402
from nmbot.bot import HOLD_TICKS, TAP_TICKS, Intent, OrderFailed  # noqa: E402
from nmbot.case import Case  # noqa: E402

APRON = "470c87f1-e455-47d6-b077-b4ed9b125e4b"
FLOOR = "4b3ca0de-e5e5-4b87-a2bf-67e12ea8f909"
BARRICADE = "61b0ef46"
TABLE = "4f21ab24-4ccd-4a8c-a7af-432c850ae358"
ON_TABLE = "eb3e73a1"
NEUTRAL = "cd15e5c5"
GRAPPLE = "17d0af14"
FRONT = "b95c8fd5"
FRONT_STRONG = "872b9475"
REAR = "c8648f98"
REAR_LOCKUP = "6092da38"
APRON_LOCKUP = "4e8bd59c"
ROPES = "c06203fa"
KNEELING = "b516121a"
PRONE = "fa6e40a8"
SUPINE = "bf423aa8"
CORNER = "c79de736"
WEAPON = "af7426e3-cb79-482e-9cd2-b219cd7682ac"
IRISH_WHIP = "36cb1004-8e5d-48d4-9bab-d19f4ffb2b9e"
PERCHED = "dae5c2b1"
TURNBUCKLE = "48289de4"

CASES: list[Case] = []


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


def st(p1: int | None = None, p2: int | None = None) -> str:
    return " && ".join(f"{f(s, 'state')} == {v:#x}" for s, v in ((0, p1), (1, p2)) if v is not None)


def wr(slot: int, offset: int, kind: str) -> str:
    return f"{kind}(RAM:{game.WRESTLERS + slot * game.WRESTLER_SIZE + offset:#x})"


def case(name, title, start, tags, goal, held: str | None = None, **kw):
    """`held`: a button the setup ends on, kept down from the first frame."""
    def add(play):
        def run(bot):
            if held:
                bot.hold_on(1, held)
            bot.run(4)
            return play(bot, bot.player(1), bot.player(2))
        CASES.append(Case(name, title, start, run, tags=tags.split(), goal=goal, **kw))
        return play
    return add


# ---- steps of a player's task -------------------------------------------------------------

def tap(button: str, *dirs: str, ticks: int = TAP_TICKS):
    yield Intent(hold=dirs, press=tuple(button.split("+")), ticks=ticks)


def until(p, predicate, ticks: int, what: str, hold: tuple = ()):
    start = p.bot.tick
    while not predicate():
        if p.bot.tick - start > ticks:
            raise OrderFailed(f"P{p.port} {what} after {ticks} ticks")
        yield Intent(hold=hold, ticks=1)


def together(bot, *pairs):
    """pairs of (player, step, step, ...): each player's steps run in order, the players at once."""
    def chain(steps):
        for s in steps:
            yield from (s() if callable(s) else s)
    bot.run_together(*(p.task(chain(steps)) for p, *steps in pairs))


def wait(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def chances(bot, pass_: bool = True):
    """The random pool all 0 (every chance roll passes) or all 1000 (every roll fails)."""
    bot.poke(0x159358, [0] * 64 if pass_ else [0xE8, 0x03] * 32)


def lockup(p, strong: bool = False, walk: bool = True):
    if walk:
        yield from p.approach_gen(60, 300)
    yield from tap("A", ticks=HOLD_TICKS if strong else TAP_TICKS)
    yield from until(p, lambda: p.me.state == 0x51 and p.me.step == 2, 60, "no lock-up")


def slam(p, button: str = "A", *dirs: str):
    yield from lockup(p)
    yield from tap(button, *dirs)
    yield from until(p, lambda: p.me.state == 1 and p.opp.state == 0x31, 400, "the slam left nobody down")


# ---- standing: strikes, blocks, evades, taunts ---------------------------------------------

@case("strike-weak-direction", "Weak Strike (Direction)", GRAPPLE, "strike weak direction",
      f"{st(0x22)} && ({f(0, 'move_num')} == 173 || {f(0, 'move_num')} == 175)")
def _(bot, p1, p2):
    together(bot, (p1, tap("B", "RIGHT")))
    wait(bot, lambda: bot.w[0].state == 0x22, 20, "no strike")


@case("strike-strong-direction", "Strong Strike (Direction)", GRAPPLE, "strike strong direction",
      f"{st(0x23)} && {f(0, 'move_num')} == 188")
def _(bot, p1, p2):
    together(bot, (p1, tap("B", "RIGHT", ticks=HOLD_TICKS)))
    wait(bot, lambda: bot.w[0].state == 0x23, 20, "no strike")


@case("strike-lunge", "Strong Strike (A+B Lunge)", GRAPPLE, "strike strong lunge",
      f"{st(0x23)} && {f(0, 'move_num')} == 190")
def _(bot, p1, p2):
    def lunge():
        yield Intent(hold=("B",), ticks=2)
        yield Intent(hold=("A", "B"), ticks=HOLD_TICKS)
    together(bot, (p1, lunge))
    wait(bot, lambda: bot.w[0].state == 0x23, 20, "no strike")


@case("strike-strong-countered", "Strong Strike Countered", GRAPPLE, "strike strong counter timed-r",
      st(0x65, 0x64))
def _(bot, p1, p2):
    chances(bot)
    def counter():
        yield from until(p2, lambda: p1.me.state == 0x23, 40, "no strong strike")
        yield Intent(ticks=10)
        yield from tap("R")
    together(bot, (p1, tap("B", ticks=HOLD_TICKS)), (p2, counter))
    wait(bot, lambda: bot.w[1].state == 0x64, 20, "no counter")


@case("strike-behind", "Strike From Behind", REAR, "strike weak behind",
      f"{st(0x22)} && ({f(1, 'pose_flags')} & 2) != 0")
def _(bot, p1, p2):
    together(bot, (p1, tap("B")))
    wait(bot, lambda: bot.w[0].state == 0x22, 20, "no strike")


@case("dodge-from-behind", "Running Strike Dodged From Behind", REAR, "counter dodge behind timed-r running",
      st(0x07, 0x68))
def _(bot, p1, p2):
    chances(bot)
    d = tuple(game.dpad_toward(p2.me.x - p1.me.x, p2.me.z - p1.me.z))
    def charge():
        yield from p1.walk_gen(p2.me.x - 190 * (1 if "RIGHT" in d else -1), p2.me.z, tol=14)
        yield from tap("C Down", *d)
        yield from until(p1, lambda: p1.me.state == 3 and p1.me.step == 2, 30, "no run")
        yield from until(p1, lambda: p1.me.state == 7, 40, "no running strike", hold=("B",))
    def dodge():
        yield from until(p2, lambda: p1.me.state == 7, 200, "no running strike")
        yield Intent(ticks=8)
        yield from tap("R")
    together(bot, (p1, charge), (p2, dodge))
    wait(bot, lambda: bot.w[1].state == 0x68, 20, "no dodge")


@case("grapple-deflected", "Grapple Deflected", GRAPPLE, "grapple evade l deflect", st(0x6D, 0x6C))
def _(bot, p1, p2):
    def evade():
        yield from until(p2, lambda: p1.me.state == 0x50 and p1.me.step == 4, 20, "no attempt")
        yield Intent(ticks=9)
        yield from tap("L")
    together(bot, (p1, tap("A")), (p2, evade))
    wait(bot, lambda: bot.w[0].state == 0x6D, 20, "not deflected")


@case("grapple-clash", "Both Grapple At Once", GRAPPLE, "grapple clash",
      f"({f(0, 'grapple_flags')} & 0x200000) != 0")
def _(bot, p1, p2):
    # P2's attempt has to be in its first frames when P1's reaches it.
    together(bot, (p1, tap("A")), (p2, p2.wait_task(11).gen, tap("A")))
    wait(bot, lambda: bot.w[0].grapple_flags & 0x200000, 40, "no clash")


@case("taunts", "Taunts In Each Direction", NEUTRAL, "taunt stick direction", st(0x1B, 0x1B))
def _(bot, p1, p2):
    def taunts(p, *stick):
        for name in stick:
            yield from until(p, lambda: p.me.state == 1, 300, "still taunting")
            yield Intent(ticks=2)
            yield Intent(hold=(name,), ticks=3)
            yield from until(p, lambda: p.me.state == 0x1B, 10, f"no taunt {name}")
    together(bot, (p1, lambda: taunts(p1, "ANALOG LEFT Y", "ANALOG LEFT X")),
             (p2, lambda: taunts(p2, "ANALOG LEFT X", "ANALOG LEFT Y")))


# ---- lock-ups --------------------------------------------------------------------------------

@case("lockup-walk", "Walk In Lock-up", FRONT, "lockup walk turn",
      f"{st(0x51, 0x52)} && {wr(0, 0x84, 'u16')} & 2")
def _(bot, p1, p2):
    def walk():
        for d in ("RIGHT", "LEFT", "UP"):
            yield Intent(hold=(d,), ticks=22)
            yield Intent(ticks=3)
        yield from tap("R")
    together(bot, (p1, walk))
    wait(bot, lambda: bot.w[0].state == 1, 60, "not let go")


def reversal(bot, p1, p2, button="A", *dirs):
    chances(bot)
    def reverse():
        yield Intent(ticks=2)
        yield from tap("A")
    def move():
        yield Intent(ticks=8)
        yield from tap(button, *dirs)
    together(bot, (p1, move), (p2, reverse))


@case("lockup-reversal-front", "Front Move Reversed", FRONT, "lockup reversal front",
      f"{st(0x56, 0x55)}")
def _(bot, p1, p2):
    reversal(bot, p1, p2, "B")
    wait(bot, lambda: bot.w[1].state == 0x55, 200, "not reversed")


@case("lockup-reversal-rear", "Rear Move Reversed", REAR_LOCKUP, "lockup reversal rear",
      f"{st(0x56, 0x55)} && {f(1, 'move_num')} == 84")
def _(bot, p1, p2):
    reversal(bot, p1, p2)
    wait(bot, lambda: bot.w[1].state == 0x55, 60, "not reversed")


@case("lockup-reversal-apron", "Apron Move Reversed", APRON_LOCKUP, "apron lockup reversal",
      f"{st(0x56, 0x55)}")
def _(bot, p1, p2):
    reversal(bot, p1, p2)
    wait(bot, lambda: bot.w[1].state == 0x55, 60, "not reversed")


@case("whip-reversed", "Whip Reversed (Whipper Whipped)", FRONT, "whip reversal lockup",
      st(0x0C, 0x0B))
def _(bot, p1, p2):
    chances(bot)
    def reverse():
        yield Intent(ticks=2)
        yield from tap("A")
    def whip():
        yield Intent(ticks=8)
        yield from tap("C Down")
    together(bot, (p1, whip), (p2, reverse))
    wait(bot, lambda: bot.w[1].state == 0x0B, 80, "not reversed")


@case("ropes-throw-out", "Thrown Over The Ropes", ROPES, "ropes shove throw-out", st(0x0D, 0x0E))
def _(bot, p1, p2):
    def turn():
        yield Intent(hold=("UP",), ticks=30)      # until P1's side, not its front, is to the ropes
    together(bot, (p1, lockup(p1), turn, tap("C Up", "RIGHT")))
    wait(bot, lambda: bot.w[0].state == 0x0D, 20, "no throw")


@case("ropes-knocked-over", "Knocked Over The Ropes", ROPES, "strike strong ropes over-ropes", st(None, 0x70))
def _(bot, p1, p2):
    chances(bot)
    together(bot, (p1, tap("B", ticks=HOLD_TICKS)))
    wait(bot, lambda: bot.w[1].state == 0x70, 60, "not over the ropes")


@case("ropes-knocked-into", "Knocked Into The Ropes", ROPES, "strike strong ropes draped", st(None, 0x17))
def _(bot, p1, p2):
    # From a little off the ropes: right against them he goes over the top instead.
    together(bot, (p1, p1.walk_gen(78, 0, tol=8)), (p2, p2.walk_gen(150, 0, tol=8)))
    chances(bot)
    together(bot, (p1, tap("B", ticks=HOLD_TICKS)))
    wait(bot, lambda: bot.w[1].state == 0x17, 60, "not draped over the ropes")


@case("finisher-runner", "Finisher On Returning Runner", IRISH_WHIP, "special finisher irish-whip stick",
      f"{f(0, 'move_num')} == 94 && ({f(0, 'grapple_flags')} & 0x400000) != 0")
def _(bot, p1, p2):
    poke.field(bot, 0, "meter_flags", (bot.w[0].meter_flags & ~3) | 4)
    poke.raw(bot, 0, 0xB0, "s16", 600)
    together(bot, (p1, until(p1, lambda: p2.me.state == 3 and p2.me.x > -80, 120, "P2 did not return"),
                   lambda: iter([Intent(hold=(game.STICK,), ticks=3)])))
    wait(bot, lambda: bot.w[0].move_num == 94, 40, "no finisher")


# ---- the floor and the barricade --------------------------------------------------------------

@case("barricade-slam", "Slammed Into Barricade", BARRICADE, "floor barricade lockup slam",
      f"{st(0x0B, 0x0C)} && {f(1, 'step')} == 4")
def _(bot, p1, p2):
    together(bot, (p1, lockup(p1), tap("C Down", "RIGHT")))
    wait(bot, lambda: bot.w[1].state == 0x0C and bot.w[1].step == 4, 60, "no slam")


@case("barricade-strike", "Knocked Into Barricade", BARRICADE, "floor barricade strike strong",
      f"({f(1, 'state')} == 0x35 || {f(1, 'state')} == 0x2D) && ({wr(1, 0x74, 'u32')} & 0x80000000) == 0 && {f(1, 'x')} > 470")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(440, 85, tol=14)), (p2, p2.walk_gen(500, 85, tol=14)))
    together(bot, (p1, tap("RIGHT"), tap("B", ticks=HOLD_TICKS)))
    wait(bot, lambda: bot.w[1].state in (0x35, 0x2D), 60, "missed")


@case("barricade-whip-ring-side", "Whip From Barricade Into Ring Side", BARRICADE, "floor barricade whip ring-side",
      st(None, 0x15))
def _(bot, p1, p2):
    together(bot, (p1, lockup(p1), tap("C Down", "LEFT")))
    wait(bot, lambda: bot.w[1].state == 0x15, 120, "P2 did not hit the ring side")


@case("floor-whip-barricade", "Whip Into Barricade", FLOOR, "floor barricade whip", st(None, 0x15))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(338, 0, tol=14)), (p2, p2.walk_gen(338, 62, tol=14)))
    together(bot, (p1, lockup(p1), tap("C Down", "RIGHT")))
    wait(bot, lambda: bot.w[1].state == 0x15, 120, "P2 did not hit the barricade")


@case("floor-whip-barricade-stays-up", "Whip Into Barricade (Stays Up)", FLOOR, "floor barricade whip mash",
      st(None, 0x15))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(338, 0, tol=14)), (p2, p2.walk_gen(338, 62, tol=14)))
    chances(bot)
    def mash():
        yield from until(p2, lambda: p2.me.state == 0x15, 200, "P2 did not hit the barricade")
        for _ in range(4):
            yield from tap("A")
            yield Intent(ticks=2)
    together(bot, (p1, lockup(p1), tap("C Down", "RIGHT")), (p2, mash))


@case("floor-whip-ring-post", "Whip Into Ring Post", FLOOR, "floor whip ring-corner", st(None, 0x16))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(375, -255, tol=14)), (p2, p2.walk_gen(435, -255, tol=14)))
    together(bot, (p1, lockup(p1), tap("C Down", "LEFT")))
    wait(bot, lambda: bot.w[1].state in (0x15, 0x16), 120, "P2 hit nothing")


@case("floor-roll-into-ring", "Put Back Into The Ring", FLOOR, "floor lockup shove enter-ring", st(0x0F, 0x10))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(330, 0, tol=14)), (p2, p2.walk_gen(330, 62, tol=14)))
    together(bot, (p1, lockup(p1), tap("C Up", "LEFT")))
    wait(bot, lambda: bot.w[0].state == 0x0F, 20, "not put into the ring")


@case("floor-grapple-apron", "Grapple From Floor To Apron", FLOOR, "floor apron grapple", st(0x9C, 0x9D))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(338, 109, tol=14)), (p2, p2.enter_ring_gen("right", "apron")))
    together(bot, (p1, lambda: p1._walk_gen(lambda: (p2.me.x, p2.me.z), 62, 200), tap("A")))
    wait(bot, lambda: bot.w[0].state == 0x9C, 40, "no grapple")


@case("floor-grapple-ring", "Grapple From Floor Into Ring", FLOOR, "floor ring grapple", st(0x86, 0x87))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(338, 60, tol=14)),
             (p2, p2.enter_ring_gen("right"), p2.walk_gen(196, 60, tol=10)))
    together(bot, (p1, lambda: until(p1, lambda: p1.me.walls & 0xF00, 60, "no wall", hold=("LEFT",)), tap("A", "LEFT")))
    wait(bot, lambda: bot.w[0].state == 0x86, 40, "no grapple")


@case("steps-lift", "Ring Steps Lifted And Swung", FLOOR, "floor steps weapon lift swing",
      f"{st(0x26)} || {st(0x27)}")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(368, 238, tol=10), lambda: tap("UP+LEFT", ticks=6), tap("C Left", "UP", "LEFT")),
             (p2, p2.walk_gen(400, 150, tol=14)))
    wait(bot, lambda: bot.w[0].state == 0x8C, 20, "no lift")
    wait(bot, lambda: bot.w[0].state == 1 and bot.w[0].weapon_flags & 1, 120, "nothing in hand")
    together(bot, (p1, p1.approach_gen(80), tap("B")))
    wait(bot, lambda: bot.w[0].state in (0x26, 0x27), 30, "no swing")


@case("steps-climb", "Up The Ring Steps", FLOOR, "floor apron steps climb", f"{st(0x6F)} && {f(0, 'step')} >= 4")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(440, 250, tol=14), p1.walk_gen(440, 345, tol=14), p1.walk_gen(385, 385, tol=14),
                   lambda: tap("DOWN+LEFT", ticks=8), tap("C Up", "DOWN", "LEFT")))
    wait(bot, lambda: bot.w[0].state == 0x6F, 20, "no climb")


# ---- the apron ---------------------------------------------------------------------------------

@case("apron-steps-down", "Down The Ring Steps", APRON, "apron steps drop-floor", f"{st(0x6E)} && {f(0, 'step')} == 4")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(265, 190, tol=12), tap("C Up", "UP")))
    wait(bot, lambda: bot.w[0].state == 0x6E, 10, "not down the steps")


@case("apron-strike-down", "Strike Down To Floor", FLOOR, "apron floor strike", st(0x20))
def _(bot, p1, p2):
    together(bot, (p1, p1.enter_ring_gen("right", "apron")), (p2, p2.walk_gen(330, -110, tol=14)))
    together(bot, (p1, tap("B", "RIGHT")))
    wait(bot, lambda: bot.w[0].state == 0x20, 20, "no strike")


@case("apron-strike-caught", "Strike Down To Floor Caught", FLOOR, "apron floor strike counter timed-r pull-down",
      f"({f(1, 'state')} == 0x86 || {f(1, 'state')} == 0x9C)")
def _(bot, p1, p2):
    together(bot, (p1, p1.enter_ring_gen("right", "apron")), (p2, p2.walk_gen(330, -110, tol=14)))
    chances(bot)
    def catch():
        yield from until(p2, lambda: p1.me.state == 0x20, 20, "no strike")
        yield Intent(ticks=7)
        yield from tap("R")
    together(bot, (p1, tap("B", "RIGHT")), (p2, catch))
    wait(bot, lambda: bot.w[1].state in (0x86, 0x9C), 20, "not caught")


@case("apron-strike-along", "Strike Along Apron", APRON, "apron strike both-on-apron", st(0x21))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(265, 40, tol=8)), (p2, p2.exit_ring_gen("right", "apron")))
    together(bot, (p1, lambda: p1._walk_gen(lambda: (p2.me.x, p2.me.z), 70, 200), tap("B", "UP")))
    wait(bot, lambda: bot.w[0].state == 0x21, 20, "no strike")


@case("apron-dodge", "Apron Dodge", APRON, "apron evade l", st(0x09))
def _(bot, p1, p2):
    def dodge():
        yield from until(p1, lambda: p2.me.state in (0x22, 0x23), 60, "P2 did not strike")
        yield from tap("L")
    together(bot, (p2, p2.approach_gen(70), tap("B")), (p1, dodge))
    wait(bot, lambda: bot.w[0].state == 0x09, 10, "no dodge")


@case("apron-knocked-off", "Knocked Off Apron", APRON, "apron strike knocked-off", st(0x70))
def _(bot, p1, p2):
    together(bot, (p2, p2.approach_gen(70), tap("B", ticks=HOLD_TICKS)))
    wait(bot, lambda: bot.w[0].state == 0x70, 60, "still on the apron")


@case("apron-jump-down", "Jump From Apron Onto Opponent", FLOOR, "apron floor aerial", st(0x75))
def _(bot, p1, p2):
    together(bot, (p1, p1.enter_ring_gen("right", "apron")), (p2, p2.walk_gen(360, -110, tol=14)))
    together(bot, (p1, tap("A", "RIGHT")))
    wait(bot, lambda: bot.w[0].state == 0x75, 10, "no jump")


@case("apron-running-dive", "P2 Running Dive Off Apron", FLOOR, "apron floor aerial running p2", st(None, 0x76))
def _(bot, p1, p2):
    together(bot, (p2, p2.enter_ring_gen("right", "apron")), (p1, p1.walk_gen(335, -130, tol=14)))
    def dive():
        yield from tap("C Down", "DOWN")
        yield from until(p2, lambda: p2.me.state == 3 and p2.me.step == 2, 40, "no run")
        yield from until(p2, lambda: p2.me.z < p1.me.z + 90, 60, "not there")
        yield from tap("A")
    together(bot, (p2, dive))
    wait(bot, lambda: bot.w[1].state == 0x76, 10, "no dive")


@case("apron-climb-turnbuckle", "Climb Turnbuckle From Apron", APRON, "apron turnbuckle climb aerial",
      f"{st(0x0A)} && {f(0, 'step')} == 3")
def _(bot, p1, p2):
    def climb():
        yield from tap("C Down", "UP")
        yield from until(p1, lambda: p1.me.state == 0x0A, 10, "no climb")
        yield from until(p1, lambda: p1.me.step == 3, 90, "not up", hold=("A",))
    together(bot, (p1, p1.walk_gen(265, 190, tol=12), climb), (p2, p2.walk_gen(110, 100, tol=14)))


# ---- from the ring at one on the floor -----------------------------------------------------------

def p1_back_in(bot, p1, p2, x, z, px, pz):
    together(bot, (p1, p1.enter_ring_gen("right"), p1.walk_gen(x, z, tol=12)), (p2, p2.walk_gen(px, pz, tol=12)))


@case("ropes-taunt-outside", "Taunt On Ropes At One Outside", FLOOR, "ropes taunt floor", st(0x72))
def _(bot, p1, p2):
    p1_back_in(bot, p1, p2, 190, -60, 400, -60)
    together(bot, (p1, lambda: until(p1, lambda: p1.me.walls & 0xF00, 40, "no ropes", hold=("RIGHT",)), tap("A")))
    wait(bot, lambda: bot.w[0].state == 0x72, 10, "no taunt")


def dive_out(bot, p1, *dirs):
    def go():
        yield from tap("C Down", *dirs)
        yield from until(p1, lambda: p1.me.state == 3 and p1.me.step == 2, 40, "no run")
        yield from until(p1, lambda: p1.me.state == 0x71, 60, "no dive", hold=("A",))
    together(bot, (p1, go))


@case("dive-out-at-opponent", "Running Dive Out Of Ring (At Opponent)", FLOOR, "running aerial floor a",
      f"{st(0x71)} && {f(0, 'move_num')} == 265")
def _(bot, p1, p2):
    p1_back_in(bot, p1, p2, -120, 0, 345, 0)
    dive_out(bot, p1)


@case("dive-out-direction", "Running Dive Out Of Ring (Direction)", FLOOR, "running aerial floor a direction",
      f"{st(0x71)} && {f(0, 'move_num')} == 266")
def _(bot, p1, p2):
    p1_back_in(bot, p1, p2, -120, 0, 345, 0)
    dive_out(bot, p1, "RIGHT")


# ---- the announce table ---------------------------------------------------------------------------

@case("table-dive", "Dive Off Table", ON_TABLE, "table aerial floor", st(0xC0))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(20, -545, tol=20), lambda: until(p1, lambda: p1.me.walls & 0xF00, 30, "no edge", hold=("UP",)), tap("A", "UP")),
             (p2, p2.walk_gen(20, -440, tol=14)))
    wait(bot, lambda: bot.w[0].state == 0xC0, 10, "no dive")


@case("table-run-onto", "Run Onto Table", TABLE, "table running climb", st(0x9B))
def _(bot, p1, p2):
    def go():
        yield Intent(hold=("C Down", "DOWN"), ticks=4)
        yield from until(p1, lambda: p1.me.state == 0x9B, 60, "not onto the table", hold=("C Down",))
    together(bot, (p1, p1.walk_gen(-40, -330, tol=12), go), (p2, p2.walk_gen(120, -430, tol=14)))


@case("table-put-on", "Put Onto Table", TABLE, "table lockup shove", st(0x0F, 0x10))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(-40, -480, tol=12)), (p2, p2.walk_gen(22, -480, tol=12)))
    together(bot, (p1, lockup(p1), tap("C Up", "DOWN")))
    wait(bot, lambda: bot.w[0].state == 0x0F, 20, "not put on the table")


# ---- on the mat --------------------------------------------------------------------------------------

def crouch(p2, then=None, *keys):
    """P2 gets up holding R into the ready crouch, then acts."""
    poke.field(p2.bot, 1, "escape", 30)
    yield from until(p2, lambda: p2.me.state == 0x4F, 120, "P2 stays down")
    yield from until(p2, lambda: p2.me.state == 0x4F and p2.me.step == 2, 90, "no crouch", hold=("R",))
    yield Intent(hold=("R",), ticks=4)
    yield Intent(hold=("R", *keys), ticks=3)


@case("getup-strike", "P2 Gets Up Striking", KNEELING, "ground getup strike b", st(None, 0x25))
def _(bot, p1, p2):
    together(bot, (p2, lambda: crouch(p2, None, "B")))
    wait(bot, lambda: bot.w[1].state == 0x25, 10, "no strike")


@case("getup-grapple", "P2 Gets Up Grappling", KNEELING, "ground getup grapple a",
      st(None, 0x50))
def _(bot, p1, p2):
    together(bot, (p2, lambda: crouch(p2, None, "A")))
    wait(bot, lambda: bot.w[1].state == 0x50, 10, "no attempt")


@case("getup-roll", "P2 Gets Up Rolling Back", KNEELING, "ground getup roll l", f"{st(None, 0x4F)} && {f(1, 'step')} == 5")
def _(bot, p1, p2):
    together(bot, (p2, lambda: crouch(p2, None, "L")))
    wait(bot, lambda: bot.w[1].step == 5, 10, "no roll")


@case("leap-over-running", "Run Leaps Over Downed", KNEELING, "ground running leapfrog down", st(0x9F))
def _(bot, p1, p2):
    side = 1 if bot.w[0].x < bot.w[1].x else -1
    d = "RIGHT" if side > 0 else "LEFT"
    z = bot.w[1].z
    def go():
        yield Intent(hold=("C Down", d), ticks=4)
        yield from until(p1, lambda: p1.me.state == 0x9F, 60, "no leap", hold=("C Down",))
    together(bot, (p1, p1.walk_gen(bot.w[1].x - side * 170, z, tol=12), go))


@case("pin-released", "Pin Let Go", SUPINE, "ground pin release r", f"{st(0x44, 0x45)} && ({wr(0, 0x9C, 'u16')} & 1) != 0")
def _(bot, p1, p2):
    together(bot, (p1, tap("L"), lambda: until(p1, lambda: p1.me.state == 0x44 and p1.me.step == 1, 60, "no pin"),
                   p1.wait_task(20).gen, tap("R")))


@case("pin-rope-break", "Pin Broken By Ropes", ROPES, "ground pin rope-break",
      f"{st(0x44, 0x45)} && ({wr(0, 0x9C, 'u16')} & 4) != 0")
def _(bot, p1, p2):
    poke.field(bot, 1, "health", 40)
    together(bot, (p1, slam(p1), p1._walk_gen(lambda: (p2.me.x, p2.me.z), 60, 60, contact=100), tap("L")))
    wait(bot, lambda: bot.w[0].state == 0x44, 60, "no pin")
    wait(bot, lambda: bot.w[0].state != 0x44, 200, "the pin goes on")


def hold_on_mat(p1):
    yield from tap("A")
    yield from until(p1, lambda: p1.me.state == 0x48 and p1.me.step == 1, 120, "no hold")


@case("hold-crawl-ropes", "Crawl To Ropes Breaks Hold", PRONE, "ground hold crawl rope-break",
      f"{st(0x48, 0x49)} && ({wr(0, 0x9C, 'u16')} & 4) != 0")
def _(bot, p1, p2):
    def crawl():
        yield from until(p2, lambda: p2.me.state == 0x49 and p2.me.step == 1, 160, "no hold")
        for _ in range(110):
            if p2.me.state != 0x49:
                return
            yield Intent(press=("C Right",), ticks=1)
            yield Intent(ticks=1)
    together(bot, (p1, hold_on_mat(p1)), (p2, crawl))
    wait(bot, lambda: bot.w[0].state != 0x48, 300, "the hold goes on")


@case("hold-submission", "Hold Submission", PRONE, "ground hold submission", f"{st(0x48, 0x49)} && ({wr(0, 0x9C, 'u16')} & 8) != 0",
      end="match-over")
def _(bot, p1, p2):
    for k in range(5):
        poke.raw(bot, 1, 0x2C4 + 4 * k, "f32", 1.0)
    poke.field(bot, 1, "spirit", 40)
    def stay():
        yield from until(p2, lambda: p2.me.state == 0x49, 160, "no hold")
        yield from until(p2, lambda: p2.me.state != 0x49, 400, "no give-up", hold=(game.STICK,))
    together(bot, (p1, hold_on_mat(p1)), (p2, stay))


@case("ground-drag", "Drag Downed Opponent", SUPINE, "ground drag c-left", f"{st(0x46, 0x47)} && {f(0, 'step')} == 7")
def _(bot, p1, p2):
    def drag():
        yield from tap("C Left", "LEFT")
        yield from until(p1, lambda: p1.me.state == 0x46 and p1.me.step == 7, 90, "no drag", hold=("C Left",))
        yield Intent(hold=("C Left", "LEFT"), ticks=40)
    together(bot, (p1, drag))


def other_end(p1, p2):
    """Walks round P2 to its other end."""
    x, z = 2 * p2.me.x - p1.me.x, 2 * p2.me.z - p1.me.z
    n = math.hypot(x - p1.me.x, z - p1.me.z)
    ux, uz = (z - p1.me.z) / n, -(x - p1.me.x) / n
    side = min((1, -1), key=lambda s: math.hypot(p2.me.x + s * 95 * ux, p2.me.z + s * 95 * uz))
    mx, mz = p2.me.x + side * 115 * ux, p2.me.z + side * 115 * uz
    yield from p1.walk_gen(mx, mz, tol=30)
    yield from p1.walk_gen(x, z, tol=28)


for _name, _title, _hub in (("ground-grapple-prone-other", "Ground Grapple (Prone, Other End)", PRONE),
                            ("ground-grapple-supine-other", "Ground Grapple (Supine, Other End)", SUPINE)):
    @case(_name, _title, _hub, "ground grapple", st(0x46, 0x47))
    def _(bot, p1, p2):
        together(bot, (p1, lambda: other_end(p1, p2), tap("A")))
        wait(bot, lambda: bot.w[0].state == 0x46, 20, "no ground grapple")
        wait(bot, lambda: bot.w[0].state == 1, 900, "never ends")


# ---- weapons -------------------------------------------------------------------------------------------

@case("weapon-pick-up", "Weapon Picked Up Again", WEAPON, "weapon drop pick-up c-left", f"({st(0x8C)}) || ({st(0x91)})")
def _(bot, p1, p2):
    together(bot, (p1, tap("R"), lambda: until(p1, lambda: p1.me.state == 1 and not p1.me.weapon_flags & 1, 60, "still held"),
                   p1.wait_task(20).gen, tap("C Left")))
    wait(bot, lambda: bot.w[0].state in (0x8C, 0x91), 10, "not picked up")
    wait(bot, lambda: bot.w[0].weapon_flags & 1, 90, "empty hands")


@case("weapon-caught", "Thrown Weapon Stopped", WEAPON, "weapon throw counter timed-r", st(None, 0x90))
def _(bot, p1, p2):
    chances(bot)
    def catch():
        yield from until(p2, lambda: p1.me.state == 0x8F, 30, "no throw")
        yield Intent(ticks=12)
        yield from tap("R")
    together(bot, (p1, tap("C Left")), (p2, catch))
    wait(bot, lambda: bot.w[1].state == 0x90, 30, "not stopped")


@case("weapon-holder-grappled", "Holder Grappled Drops Weapon", WEAPON, "weapon grapple drop p2", f"{st(0x52, 0x51)} && ({f(0, 'weapon_flags')} & 1) == 0")
def _(bot, p1, p2):
    together(bot, (p2, lockup(p2), tap("A")))


# ---- corners -------------------------------------------------------------------------------------------------

def back_off_and_run(bot, p1, p2, button):
    w = bot.w[1]
    sx, sz = (1 if w.x > 0 else -1), (1 if w.z > 0 else -1)
    dirs = tuple(game.dpad_toward(sx, sz))
    def go():
        yield from tap("C Down", *dirs)
        yield from until(p1, lambda: p1.me.state == 3 and p1.me.step == 2, 40, "no run")
        yield from until(p1, lambda: p1.me.state != 3, 60, "nothing", hold=(button,))
    together(bot, (p1, p1.walk_gen(w.x - sx * 230, w.z - sz * 230, tol=14), go))


@case("corner-running-grapple", "Running Grapple In Corner", CORNER, "corner running grapple",
      f"{f(0, 'move_num')} == 108 && ({f(0, 'grapple_flags')} & 0x40) != 0")
def _(bot, p1, p2):
    back_off_and_run(bot, p1, p2, "A")
    wait(bot, lambda: bot.w[0].move_num == 108, 60, "no corner move")


@case("corner-running-strike", "Running Strike In Corner", CORNER, "corner running strike", f"{st(0x07)} && {f(1, 'health')} < 255")
def _(bot, p1, p2):
    back_off_and_run(bot, p1, p2, "B")
    wait(bot, lambda: bot.w[0].state == 7, 30, "no strike")


@case("whip-strong-corner", "Strong Whip Into Corner", FRONT_STRONG, "whip strong corner stumble", f"{st(None, 0x18)} && {f(1, 'step')} == 6")
def _(bot, p1, p2):
    together(bot, (p1, tap("C Down", "LEFT", "DOWN")))
    wait(bot, lambda: bot.w[1].state == 0x18, 150, "P2 not in the corner")


for _kind, _b in (("weak", "A"), ("weak", "B"), ("strong", "A"), ("strong", "B")):
    _mv = {("weak", "A"): 130, ("weak", "B"): 132, ("strong", "A"): 134, ("strong", "B"): 136}[_kind, _b]
    def _play(bot, p1, p2, kind=_kind, b=_b):
        # Slumped facing the turnbuckle: the face-down slump, from its own setup step.
        poke.field(bot, 1, "pose_flags", bot.w[1].pose_flags | 1)
        poke.field(bot, 1, "step", 3)
        together(bot, (p1, lambda: iter([Intent(ticks=2)]), lockup(p1, strong=kind == "strong"), tap(b)))
    case(f"corner-rear-{_kind}-{_b.lower()}", f"Corner Rear {_kind.title()} {_b}", CORNER,
         f"corner lockup move rear {_kind}", f"{f(0, 'move_num')} == {_mv}")(_play)


# ---- off the turnbuckle -----------------------------------------------------------------------------------------

@case("perch-grabbed", "Grabbed Off Turnbuckle", PERCHED, "turnbuckle grapple catch p2", st(0x89, 0x88), held="A")
def _(bot, p1, p2):
    def stay():
        yield from until(p1, lambda: p1.me.state != 0x0A, 120, "not grabbed", hold=("A",))
    together(bot, (p1, stay), (p2, p2.approach_gen(85), tap("A")))
    wait(bot, lambda: bot.w[1].state == 0x88, 30, "not caught")


@case("corner-splash-p2", "P2 Dive Off Corner At Downed", NEUTRAL, "turnbuckle aerial downed p2", st(None, 0x74))
def _(bot, p1, p2):
    poke.field(bot, 0, "health", 40)
    def go():
        yield from slam(p2, "A", "UP")
        yield from p2.walk_gen(-198, 198, tol=9)
        yield Intent(hold=("UP", "LEFT"), ticks=4)
        yield from tap("A", "UP", "LEFT")
    together(bot, (p2, go))
    wait(bot, lambda: bot.w[1].state == 0x74, 10, "no dive")
