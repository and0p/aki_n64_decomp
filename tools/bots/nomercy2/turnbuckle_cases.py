"""Turnbuckle scenarios under the v2 standing/downed/outside bases."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, poke  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def perched_start(bot):
    # The base segment ends holding A to keep P1 on the turnbuckle.
    bot.hold_on(1, "A")
    bot.run(4)


def release_a(bot):
    bot.release_on(1, "A")


def climb_down(bot):
    p1 = bot.player(1)
    perched_start(bot)
    p1.press("R")
    release_a(bot)
    bot.run(1)
    wait_until(bot, lambda: bot.w[0].state == 1, 300, "P1 did not get back down")


def landing_standing(bot):
    perched_start(bot)
    release_a(bot)
    wait_until(bot, lambda: (bot.w[0].state == 1 and bot.w[1].state == 0x31
                             and bot.w[1].health < 255), 300,
               "P1 did not land on the standing opponent")


def miss_standing(bot):
    p2 = bot.player(2)
    perched_start(bot)
    bot.run_together(p2.go_to(0, 0))
    release_a(bot)
    wait_until(bot, lambda: bot.w[0].state == 1, 300, "P1 did not finish the missed dive")


def blocked(bot):
    perched_start(bot)
    release_a(bot)
    bot.run(24)
    bot.hold_on(2, "R")
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 0x4C, 120,
               "P2 did not block/counter the dive")


def hold_to_stay(bot):
    perched_start(bot)
    bot.hold_on(1, "B")
    release_a(bot)
    bot.run(60)


def taunt(bot):
    perched_start(bot)
    bot.hold_on(1, "B")
    release_a(bot)
    bot.run(10)
    bot.hold_on(1, game.STICK)
    wait_until(bot, lambda: bot.w[0].state == 0x0A and bot.w[0].step == 6, 30,
               "P1 did not taunt from the turnbuckle")
    bot.release_on(1, game.STICK)
    wait_until(bot, lambda: bot.w[0].step == 3, 200, "the taunt did not end")
    # Climb down at once: P1 only stays up so long before the dive goes off by itself.
    bot.release_on(1, "B")
    bot.player(1).press("R", ticks=TAP_TICKS)


def landing_downed(bot):
    perched_start(bot)
    release_a(bot)
    wait_until(bot, lambda: (bot.w[0].state == 1 and bot.w[1].health < 34), 300,
               "P1 did not land on the downed opponent")


def miss_downed(bot):
    perched_start(bot)
    # Keep P1 perched while P2's down timer runs close enough to expiry that P2
    # gets up during P1's committed downed-target dive.
    bot.run(40)
    if bot.w[1].state != 0x31:
        raise RuntimeError("P2 got up before the dive started")
    release_a(bot)
    wait_until(bot, lambda: (bot.w[0].state == 0x31 and bot.w[0].health == 255
                             and bot.w[1].health == 34), 240,
               "P1 did not crash and end up down")


def landing_outside(bot):
    perched_start(bot)
    release_a(bot)
    wait_until(bot, lambda: (bot.w[0].state == 1 and bot.w[1].health < 255), 300,
               "P1 did not land on the opponent outside")


def miss_outside(bot):
    p2 = bot.player(2)
    perched_start(bot)
    bot.run_together(p2.go_to(-480, 100))
    release_a(bot)
    wait_until(bot, lambda: bot.w[0].state == 1, 300,
               "P1 did not finish the missed dive outside")


def p2_special_dive(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    # P1 vacates the corner; P2 takes it and P1 ends up in front.
    bot.run_together(p1.go_to(-100, 100))
    bot.run_together(p2.go_to(-200, 200))
    bot.run_together(p1.go_to(-140, 140))
    poke.field(bot, 1, "facing", (bot.w[0].facing + 2048) & 0xFFF)
    bot.run_together(p2.wait_task(2))
    # Poke P2 to SPECIAL, then taunt with the stick to enter finisher mode.
    poke.field(bot, 1, "spirit", 100)
    poke.field(bot, 1, "meter_flags", 0x02)
    poke.field(bot, 1, "spirit_timer", 600)
    bot.hold_on(2, game.STICK)
    wait_until(bot, lambda: (bot.w[1].meter_flags & 4) != 0, 30,
               "P2 did not enter finisher mode")
    bot.release_on(2, game.STICK)
    wait_until(bot, lambda: bot.w[1].state == 1, 300, "P2 did not finish the taunt")
    bot.run_together(p2.climb("top-left"))
    if not (bot.w[1].meter_flags & 4):
        raise RuntimeError("P2 left finisher mode before the climb")
    bot.release_on(2, "A")
    # Confirm the finisher dive (257) and then wait for it to land.
    saw_dive = []
    for _ in range(10):
        bot.run(1)
        if bot.w[1].state in (0x79, 0x7A, 0x7B, 0x7C, 0x7D):
            saw_dive.append(bot.w[1].move_num)
            break
    if saw_dive != [257]:
        raise RuntimeError(f"P2 did not take the 257 special dive: {saw_dive}")
    wait_until(bot, lambda: (bot.w[1].state == 1 and bot.w[0].state == 0x31
                             and bot.w[0].health < 255), 400,
               "P2's special dive did not land on P1")


CASES = [
    Case("turnbuckle-stand-climb-down", "Climb Back Down", "exhibition-v2/turnbuckle-standing",
         climb_down, tags=["turnbuckle", "standing"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("turnbuckle-stand-landing", "Landing Attack (Standing)",
         "exhibition-v2/turnbuckle-standing", landing_standing,
         tags=["turnbuckle", "standing", "aerial"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 0x31 && {f(1, 'health')} < 255"),
    Case("turnbuckle-stand-miss", "Missing Attack (Standing)",
         "exhibition-v2/turnbuckle-standing", miss_standing,
         tags=["turnbuckle", "standing", "aerial"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {f(1, 'health')} == 255"),
    Case("turnbuckle-stand-block", "Block/Counter", "exhibition-v2/turnbuckle-standing",
         blocked, tags=["turnbuckle", "standing", "aerial"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 0x4C && {f(1, 'health')} == 255"),
    Case("turnbuckle-stand-stay", "Hold to Stay", "exhibition-v2/turnbuckle-standing",
         hold_to_stay, tags=["turnbuckle", "standing"],
         goal=f"{f(0, 'state')} == 0x0A && {f(0, 'step')} == 3 && {f(1, 'state')} == 1"),
    Case("turnbuckle-stand-taunt", "Taunt (from Stay)", "exhibition-v2/turnbuckle-standing",
         taunt, tags=["turnbuckle", "standing", "taunt"],
         goal=f"{f(0, 'state')} == 0x0A && {f(0, 'step')} == 6"),
    Case("turnbuckle-downed-landing", "Landing Attack (Downed)",
         "exhibition-v2/turnbuckle-downed", landing_downed,
         tags=["turnbuckle", "downed", "aerial"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'health')} < 34"),
    Case("turnbuckle-downed-miss", "Missing Attack (Downed, Gets Up)",
         "exhibition-v2/turnbuckle-downed", miss_downed,
         tags=["turnbuckle", "downed", "aerial", "self-down"],
         goal=f"{f(0, 'state')} == 0x31 && {f(0, 'health')} == 255"
         + f" && {f(1, 'health')} == 34"),
    Case("turnbuckle-outside-landing", "Landing Attack (Outside)",
         "exhibition-v2/turnbuckle-outside", landing_outside,
         tags=["turnbuckle", "outside", "aerial"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'health')} < 255"),
    Case("turnbuckle-outside-miss", "Missing Attack (Outside)",
         "exhibition-v2/turnbuckle-outside", miss_outside,
         tags=["turnbuckle", "outside", "aerial"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {f(1, 'health')} == 255"
         + f" && {f(1, 'location')} == 4"),
    Case("turnbuckle-p2-special-dive", "P2 Special Dive",
         "exhibition-v2/ring-turnbuckle", p2_special_dive,
         tags=["turnbuckle", "special", "aerial", "p2"],
         goal=f"{f(0, 'state')} == 0x31 && {f(0, 'health')} < 255"
         + f" && {f(1, 'state')} == 1 && {f(1, 'health')} == 255"),
]
