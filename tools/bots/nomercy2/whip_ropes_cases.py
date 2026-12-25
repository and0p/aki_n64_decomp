"""Whip, rope-lock push and running/corner transition cases."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import Intent, game  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


FRONT_WEAK = "b95c8fd5-99db-4ae6-8f52-589643d8bccc"
FRONT_STRONG = "872b9475-9167-4221-8284-72e48ed6b7b9"
APRON = "470c87f1-e455-47d6-b077-b4ed9b125e4b"
NEUTRAL = "cd15e5c5-7919-4cd8-9e5d-751c31dc12ca"


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def settle_tail(bot):
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 400,
               "characters did not settle")
    for _ in range(15):
        bot.run(1)


def whip_strong_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x0B and bot.w[1].state == 0x0C,
               60, "strong whip did not start the runner")
    settle_tail(bot)


def whip_corner_play(bot):
    p1 = bot.player(1)
    bot.run(4)

    def gen():
        yield Intent(hold=("UP", "RIGHT"), press=("C Down",), ticks=TAP_TICKS)

    bot.run_together(p1.task(gen()))
    wait_until(bot, lambda: bot.w[1].state == 0x18 and bot.w[0].state == 1,
               200, "whip to corner did not slump P2")


def whip_reversal_play(button: str, target_state: int, flag: int):
    def play(bot):
        p1, p2 = bot.players(1, 2)
        bot.run(4)
        bot.poke(0x159358, [0] * 64)

        def gen():
            yield Intent(hold=("UP", "RIGHT"), press=("C Down",), ticks=TAP_TICKS)

        bot.run_together(p1.task(gen()))
        for _ in range(55):
            bot.run(1)
        p2.press(button, ticks=TAP_TICKS)
        wait_until(bot, lambda: bot.w[1].state == target_state
                   and (bot.w[1].run_flags & flag) != 0,
                   40, "whip reversal did not reach the corner transition")

    return play


def apron_push_from_apron_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x51 and bot.w[0].step == 2
               and bot.w[1].state == 0x52, 100,
               "apron lock-up did not start")
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x13 and bot.w[1].state == 0x14,
               60, "apron rope push did not start")


def apron_push_from_ring_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(
        p1.go_to(195, 110, tol=20, allow=("enter_ring", "leave_ring")),
        p2.go_to(265, 110, place="apron", allow=("climb", "leave_ring", "enter_ring")),
    )
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x51 and bot.w[0].step == 2
               and bot.w[1].state == 0x52, 100,
               "ring-apron lock-up did not start")
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x11 and bot.w[1].state == 0x12,
               60, "ring-side rope push did not start")


def corner_taunt_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.run_together(p1.go_to(-200, 200, tol=5))
    bot.hold_on(1, "UP")
    bot.hold_on(1, "LEFT")
    bot.hold_on(1, game.STICK)
    wait_until(bot, lambda: bot.w[0].state == 0x1C, 30,
               "corner taunt did not start")


def run_blocked_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.go_to(-150, 0))
    bot.hold_on(2, "R")
    bot.hold_on(1, "RIGHT")
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x05 and bot.w[1].state == 0x4D,
               80, "run into block did not collide")


CASES = [
    Case("whip-strong", "Whip (Strong)", FRONT_STRONG, whip_strong_play,
         tags=["whip", "strong", "lockup"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("whip-to-corner", "Whip to Corner", FRONT_WEAK, whip_corner_play,
         tags=["whip", "corner", "directional"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 0x18"),
    Case("whip-reversal-strike", "Whip Reversal (Corner Strike)", FRONT_WEAK,
         whip_reversal_play("A", 0x1A, 0x800),
         tags=["whip", "reversal", "corner", "a"],
         goal=f"{f(1, 'state')} == 0x1A && ({f(1, 'run_flags')} & 0x800) != 0"),
    Case("whip-reversal-turn", "Whip Reversal (Corner Turn)", FRONT_WEAK,
         whip_reversal_play("B", 0x19, 0x400),
         tags=["whip", "reversal", "corner", "b"],
         goal=f"{f(1, 'state')} == 0x19 && ({f(1, 'run_flags')} & 0x400) != 0"),
    Case("apron-rope-push", "Rope Push (From Apron)", APRON,
         apron_push_from_apron_play, tags=["ropes", "apron", "push"],
         goal=f"{f(0, 'state')} == 0x13 && {f(1, 'state')} == 0x14"),
    Case("ring-rope-push", "Rope Push (From Ring)", APRON,
         apron_push_from_ring_play, tags=["ropes", "apron", "push"],
         goal=f"{f(0, 'state')} == 0x11 && {f(1, 'state')} == 0x12"),
    Case("corner-taunt", "Corner Taunt", NEUTRAL, corner_taunt_play,
         tags=["corner", "taunt", "stick"],
         goal=f"{f(0, 'state')} == 0x1C"),
    Case("run-blocked", "Run Blocked", NEUTRAL, run_blocked_play,
         tags=["running", "block", "collision"],
         goal=f"{f(0, 'state')} == 0x05 && {f(1, 'state')} == 0x4D"),
]
