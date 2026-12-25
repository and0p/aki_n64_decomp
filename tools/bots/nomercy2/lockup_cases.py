"""Lock-up input cases for the v2 tree.

The matrix cases press one move input from an existing lock-up hub and let the
chosen move settle. Some strong/corner moves chain into a hold/pin, so those
cases accept either the table move number or its chained move number.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import Intent, game, poke  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


MOVE_STATES = {0x55, 0x56, 0x59, 0x5A, 0x5D, 0x5E, 0x5F, 0x60}
STABLE_P2 = {0x01, 0x2D, 0x31, 0x32}
TAIL_TICKS = 15
# The v2 root is currently being restructured; its Rear Lock-up segment id is stable.
REAR_LOCKUP = "6092da38-f078-44a7-8599-17afc1ea03a7"
DIRS = {
    "none": [],
    "left": ["LEFT"],
    "right": ["RIGHT"],
    "up": ["UP"],
    "down": ["DOWN"],
    "direction": ["LEFT"],
}


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def is_neutral(bot) -> bool:
    return bot.w[0].state == 1 and bot.w[1].state in STABLE_P2


def settle_and_tail(bot, timeout: int = 900):
    wait_until(bot, lambda: is_neutral(bot), timeout,
               "characters did not settle to neutral")
    for _ in range(TAIL_TICKS):
        bot.run(1)
    wait_until(bot, lambda: is_neutral(bot), 400,
               "characters did not stay neutral after the tail")


def move_case_play(button: str, direction: str):
    def play(bot):
        p1 = bot.player(1)
        bot.run(4)
        dirs = DIRS[direction]

        def gen():
            yield Intent(hold=tuple(dirs), press=(button,), ticks=TAP_TICKS)

        bot.run_together(p1.task(gen()))
        wait_until(bot, lambda: bot.w[0].state in MOVE_STATES, 250,
                   f"move {button}/{direction} did not start")
        wait_until(bot, lambda: bot.w[0].state not in MOVE_STATES, 400,
                   f"move {button}/{direction} did not settle")
        settle_and_tail(bot)
    return play


def chain_goal(expected: int, chained: int | None = None) -> str:
    expr = f"{f(0, 'move_num')} == {expected}"
    if chained is not None:
        expr = f"({expr} || {f(0, 'move_num')} == {chained})"
    return expr


def switch_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: (bot.w[0].grapple_flags & 0x80) != 0, 60,
               "lock-up did not switch to rear")


def release_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("R", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 60,
               "lock-up did not release")
    settle_and_tail(bot)


def whip_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x0B and bot.w[1].state == 0x0C, 60,
               "whip did not start the runner")
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 200,
               "whip did not finish")
    settle_and_tail(bot)


def rear_lift_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x7F and bot.w[1].state == 0x80, 60,
               "rear hold did not start")
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 200,
               "rear hold did not finish")
    settle_and_tail(bot)


def rear_carry_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("C Up", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x81 and bot.w[1].state == 0x82, 60,
               "rear carry did not start")
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 200,
               "rear carry did not finish")
    settle_and_tail(bot)


def rear_carry_success_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    # Lower P2's health to move the carry table into its higher-chance band.
    poke.field(bot, 1, "health", 31)
    bot.run(8)
    p1.press("C Up", ticks=TAP_TICKS)
    wait_until(bot, lambda: (bot.w[0].state == 0x81 and bot.w[0].step == 2
                             and bot.w[1].state == 0x82), 150,
               "rear carry did not succeed")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def rear_hold_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    # The rear hold's escape timer is health-dependent; make P2 weak enough
    # that the hold is not escaped immediately.
    poke.field(bot, 1, "health", 31)
    bot.run(8)
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: (bot.w[0].state == 0x7F and bot.w[0].step == 2
                             and bot.w[1].state == 0x80), 60,
               "rear hold did not start")
    for _ in range(TAIL_TICKS):
        bot.run(1)


CASES: list[Case] = []

# Front lock-up: A/B x directions, weak and strong.
FRONT = {
    ("weak", "A"): {"none": 1, "left": 2, "right": 2, "up": 3, "down": 4},
    ("weak", "B"): {"none": 5, "left": 10, "right": 10, "up": 15, "down": 20},
    ("strong", "A"): {"none": 25, "left": 30, "right": 30, "up": 35, "down": 40},
    ("strong", "B"): {"none": 45, "left": 50, "right": 50, "up": 55, "down": 60},
}
FRONT_CHAIN = {
    25: 296,
    40: 297,
    55: 299,
}
for (strength, button), by_dir in FRONT.items():
    start = f"exhibition-v2/front-lockup-{strength}"
    for direction, expected in by_dir.items():
        title = f"{strength.capitalize()} {button} ({direction})"
        CASES.append(Case(
            f"lockup-front-{strength}-{button.lower()}-{direction}",
            title, start, move_case_play(button, direction),
            tags=["lockup", "move", strength],
            goal=chain_goal(expected, FRONT_CHAIN.get(expected)),
        ))

# Rear lock-up: no d-pad vs any d-pad, weak and strong.
REAR = {
    ("weak", "A"): {"none": 73, "direction": 74},
    ("weak", "B"): {"none": 75, "direction": 76},
    ("strong", "A"): {"none": 77, "direction": 78},
    ("strong", "B"): {"none": 79, "direction": 80},
}
REAR_CHAIN = {77: 301, 78: 302}
for (strength, button), by_dir in REAR.items():
    suffix = "-strong" if strength == "strong" else ""
    start = f"exhibition-v2/rear-lockup{suffix}"
    for direction, expected in by_dir.items():
        title = f"Rear {strength.capitalize()} {button} ({direction})"
        CASES.append(Case(
            f"lockup-rear-{strength}-{button.lower()}-{direction}",
            title, start, move_case_play(button, direction),
            tags=["lockup", "move", "rear", strength],
            goal=chain_goal(expected, REAR_CHAIN.get(expected)),
        ))

# Corner lock-up: front weak/strong A/B.
CORNER = {
    ("weak", "A"): 108,
    ("weak", "B"): 113,
    ("strong", "A"): 118,
    ("strong", "B"): 123,
}
CORNER_CHAIN = {108: 304, 113: 306, 118: 308}
for (strength, button), expected in CORNER.items():
    suffix = "-strong" if strength == "strong" else ""
    start = f"exhibition-v2/corner-lockup{suffix}"
    title = f"Corner Front {strength.capitalize()} {button}"
    CASES.append(Case(
        f"lockup-corner-{strength}-{button.lower()}",
        title, start, move_case_play(button, "none"),
        tags=["lockup", "move", "corner", strength],
        goal=chain_goal(expected, CORNER_CHAIN.get(expected)),
    ))

CASES.extend([
    Case("lockup-switch-weak", "Switch (Weak)", "exhibition-v2/front-lockup-weak",
         switch_play, tags=["lockup", "switch", "weak"],
         goal=f"{f(0, 'state')} == 0x51 && ({f(0, 'grapple_flags')} & 0x80) != 0"),
    Case("lockup-switch-strong", "Switch (Strong)", "exhibition-v2/front-lockup-strong",
         switch_play, tags=["lockup", "switch", "strong"],
         goal=f"{f(0, 'state')} == 0x51 && ({f(0, 'grapple_flags')} & 0x80) != 0"),
    Case("lockup-release", "Release", "exhibition-v2/front-lockup-weak",
         release_play, tags=["lockup", "release"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("lockup-whip-weak", "Whip (Weak)", "exhibition-v2/front-lockup-weak",
         whip_play, tags=["lockup", "whip", "weak"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("lockup-rear-lift", "Rear Hold (P2 Escapes)", "exhibition-v2/rear-lockup",
         rear_lift_play, tags=["lockup", "hold", "escape", "rear"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("lockup-rear-carry", "Rear Carry (Fails)", "exhibition-v2/rear-lockup",
         rear_carry_play, tags=["lockup", "carry", "fail", "rear"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("lockup-rear-carry-succeeds", "Rear Carry (Succeeds)", REAR_LOCKUP,
         rear_carry_success_play, tags=["lockup", "carry", "rear"],
         goal=f"{f(0, 'state')} == 0x81 && {f(0, 'step')} == 2 && {f(1, 'state')} == 0x82"),
    Case("lockup-rear-hold", "Rear Hold (Held)", REAR_LOCKUP,
         rear_hold_play, tags=["lockup", "hold", "rear"],
         goal=f"{f(0, 'state')} == 0x7F && {f(0, 'step')} == 2 && {f(1, 'state')} == 0x80"
              + f" && {f(1, 'escape')} > 0"),
])
