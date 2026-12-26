"""Self-run and rope-rebound cases for the v2 tree.

Every running case starts the run inside the segment. Running attacks first
walk P1 back a little so the run has room to reach its input window.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import Intent, game  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


DIRECTIONS = {
    "none": [],
    "left": ["LEFT"],
    "right": ["RIGHT"],
    "up": ["UP"],
    "down": ["DOWN"],
    "up-left": ["UP", "LEFT"],
    "down-left": ["DOWN", "LEFT"],
    "up-right": ["UP", "RIGHT"],
    "down-right": ["DOWN", "RIGHT"],
}
# A run up or down the screen never ends by itself: it rebounds from rope to rope.
ROPE_DIRECTIONS = {"up", "down"}
STABLE_P2 = {0x01, 0x2D, 0x31, 0x32}
TAIL_TICKS = 15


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


def run_task(player, dirs):
    def gen():
        yield Intent(hold=tuple(dirs), press=("C Down",), ticks=TAP_TICKS)
    return player.task(gen())


def run_direction_play(direction: str):
    dirs = DIRECTIONS[direction]
    terminal = 0x04 if direction in ROPE_DIRECTIONS else 0x30

    def play(bot):
        p1 = bot.player(1)
        bot.run(4)
        bot.run_together(run_task(p1, dirs))
        wait_until(bot, lambda: bot.w[0].state == 0x03, 30,
                   f"run {direction} did not start")
        wait_until(bot, lambda: bot.w[0].state == terminal, 200,
                   f"run {direction} did not reach {terminal:#x}")
        if direction in ROPE_DIRECTIONS:
            # It would run from rope to rope for ever; a D-pad press stops a run.
            wait_until(bot, lambda: bot.w[0].state == 0x03 and bot.w[0].step == 2, 60,
                       f"run {direction} did not rebound")
            p1.press("LEFT", ticks=TAP_TICKS)
        settle_and_tail(bot)

    return play


def rope_rebound_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.run_together(run_task(p1, ["LEFT"]))
    wait_until(bot, lambda: bot.w[0].state == 0x04, 100,
               "run did not hit the ropes")
    wait_until(bot, lambda: bot.w[0].state == 0x03, 100,
               "rebound did not relaunch")
    settle_and_tail(bot)


def running_strike_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.go_to(-150, 0))
    bot.hold_on(1, "RIGHT")
    bot.hold_on(1, "B")
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x07, 80,
               "running shoulder block did not start")
    bot.release_on(1, "B")
    wait_until(bot, lambda: bot.w[0].state == 1, 160,
               "running shoulder block did not settle")
    settle_and_tail(bot)


def running_grapple_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.go_to(-150, 0))
    bot.hold_on(1, "RIGHT")
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x03, 30,
               "run did not start")
    bot.hold_on(1, "A")
    wait_until(bot, lambda: bot.w[0].state == 0x50, 80,
               "running grapple attempt did not start")
    bot.release_on(1, "A")
    wait_until(bot, lambda: bot.w[0].state == 1, 300,
               "running grapple did not settle")
    settle_and_tail(bot)


def running_dodge_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.go_to(-150, 0))
    bot.hold_on(1, "RIGHT")
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x03, 30,
               "run did not start")
    bot.hold_on(1, "L")
    wait_until(bot, lambda: bot.w[0].state == 0x03 and bot.w[0].step == 4, 40,
               "running dodge did not start")
    bot.release_on(1, "L")
    wait_until(bot, lambda: bot.w[0].state == 1, 160,
               "running dodge did not settle")
    settle_and_tail(bot)


def running_down_strike_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.go_to(-150, 0))
    bot.hold_on(1, "RIGHT")
    bot.hold_on(1, "B")
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x62, 80,
               "running ground attack did not start")
    bot.release_on(1, "B")
    wait_until(bot, lambda: bot.w[0].state == 1, 200,
               "running ground attack did not settle")
    settle_and_tail(bot)


def leapfrog_down_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x9E, 60,
               "runner hop-over did not start")
    wait_until(bot, lambda: bot.w[0].state == 1, 200,
               "runner hop-over did not settle")
    settle_and_tail(bot)


def two_runners_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(run_task(p1, ["RIGHT"]), run_task(p2, ["LEFT"]))
    wait_until(bot, lambda: bot.w[0].state == 0x05 and bot.w[1].state == 0x05, 60,
               "runners did not collide")
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 200,
               "two runners did not settle")
    settle_and_tail(bot)


CASES: list[Case] = []

for direction in DIRECTIONS:
    terminal = 0x04 if direction in ROPE_DIRECTIONS else 0x30
    goal = (f"{f(0, 'state')} == 0x04 && {f(1, 'state')} == 1"
            if direction in ROPE_DIRECTIONS
            else f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1")
    CASES.append(Case(
        f"run-direction-{direction}",
        f"Run Direction ({direction.upper() if direction != 'none' else 'none'})",
        "exhibition-v2/neutral",
        run_direction_play(direction),
        tags=["running", "direction", direction],
        goal=goal,
    ))

CASES.extend([
    Case("run-rope-rebound", "Rope Rebound", "exhibition-v2/ring-ropes",
         rope_rebound_play, tags=["running", "rope", "rebound"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("run-strike", "Running Strike", "exhibition-v2/neutral",
         running_strike_play, tags=["running", "strike", "shoulder-block"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'health')} < 255"),
    Case("run-grapple", "Running Grapple", "exhibition-v2/neutral",
         running_grapple_play, tags=["running", "grapple"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'health')} < 255"),
    Case("run-dodge", "Running Dodge", "exhibition-v2/neutral",
         running_dodge_play, tags=["running", "dodge", "l"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("run-down-strike", "Running Down Strike", "exhibition-v2/down",
         running_down_strike_play, tags=["running", "strike", "down"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'health')} < 255"),
    Case("run-leapfrog-down", "Leapfrog (Downed)", "exhibition-v2/down",
         leapfrog_down_play, tags=["running", "leapfrog", "down"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 0x31"),
    Case("run-two-runners", "Two Runners", "exhibition-v2/neutral",
         two_runners_play, tags=["running", "collision"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
])
