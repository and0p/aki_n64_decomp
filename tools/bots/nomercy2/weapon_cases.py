"""Weapon swing cases from the Weapon hub."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, poke  # noqa: E402
from nmbot.bot import TAP_TICKS, Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402
from singles_cases import chances, tap, together, until  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


WEAPON = "af7426e3-cb79-482e-9cd2-b219cd7682ac"
STABLE_P2 = {0x01, 0x2D, 0x31, 0x32}
TAIL_TICKS = 15


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def settle_and_tail(bot, timeout: int = 600):
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state in STABLE_P2,
               timeout, "characters did not settle to neutral")
    for _ in range(TAIL_TICKS):
        bot.run(1)
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state in STABLE_P2,
               300, "characters did not stay neutral after the tail")


def light_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x26, 30, "weapon light swing did not start")
    settle_and_tail(bot)


def heavy_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("B", ticks=12)
    wait_until(bot, lambda: bot.w[0].state == 0x27, 30, "weapon heavy swing did not start")
    settle_and_tail(bot)


def throw_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("C Left", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x8F, 30, "weapon throw did not start")
    settle_and_tail(bot)


def drop_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("R", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x8B, 30, "weapon drop did not start")
    settle_and_tail(bot)


def running_strike_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.run_together(p1.go_to(341, -100))
    bot.hold_on(1, "UP")
    bot.hold_on(1, "B")
    p1.press("C Down", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x08, 60,
               "running weapon strike did not start")
    bot.release_on(1, "B")
    bot.release_on(1, "UP")
    settle_and_tail(bot)


def attacker_drop_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x8B, 30,
               "weapon attacker drop did not start")
    settle_and_tail(bot)


def counter_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("B", ticks=TAP_TICKS)
    for _ in range(17):
        bot.run(1)
    p2.press("R", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x67 and bot.w[1].state == 0x66,
               40, "weapon counter did not happen")


def defender_drop_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("B", ticks=TAP_TICKS)
    for _ in range(17):
        bot.run(1)
    p2.press("R", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x67 and bot.w[1].state == 0x66,
               40, "weapon counter did not happen")
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 200,
               "weapon counter did not settle")
    bot.run_together(p1.go_to(bot.w[1].x - 40, bot.w[1].z, tol=30))
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[1].weapon_flags == 0, 60,
               "P2 did not drop the weapon")


# WrestlerAttrs +0x09: a signature weapon's object type + 1, 0 for most of the roster.
SIGNATURE_WEAPON = 0x9FE78 + 9
SIGNATURE_TYPE = 3      # the barbed-wire one


def signature_play(bot):
    """At the barrier P1 swaps the weapon in hand for the signature one, then swings it at P2."""
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    poke.write_value(bot, SIGNATURE_WEAPON, "s8", SIGNATURE_TYPE + 1)

    def fetch():
        yield Intent(hold=("RIGHT",), ticks=45)
        yield from tap("C Left", "RIGHT")
        yield from until(p1, lambda: p1.me.state == 0x8A, 10, "no grab from the crowd")
        chances(bot)      # the signature weapon comes four times in five
        yield from until(p1, lambda: p1.me.state == 1 and p1.me.weapon_flags & 1, 120, "no weapon")
        yield from p1.approach_gen(80)
        yield from tap("B")
    together(bot, (p1, fetch), (p2, p2.walk_gen(400, -40, tol=14)))
    wait_until(bot, lambda: bot.w[0].state == 0x26, 10, "no swing")


CASES = [
    Case("weapon-light-swing", "Weapon Light Swing", WEAPON, light_play,
         tags=["weapon", "swing", "light"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'move_num')} == 107"),
    Case("weapon-heavy-swing", "Weapon Heavy Swing", WEAPON, heavy_play,
         tags=["weapon", "swing", "heavy"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'move_num')} == 108"),
    Case("weapon-signature", "Signature Weapon From Crowd", WEAPON, signature_play,
         tags=["weapon", "signature", "crowd", "swap", "swing"],
         goal=f"{f(0, 'state')} == 0x26 && s32(RAM:0x16AE10) == {SIGNATURE_TYPE}"),
    Case("weapon-throw", "Weapon Throw", WEAPON, throw_play,
         tags=["weapon", "throw"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'weapon_flags')} == 0 && {f(1, 'health')} < 255"),
    Case("weapon-drop", "Weapon Drop", WEAPON, drop_play,
         tags=["weapon", "drop"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'weapon_flags')} == 0 && {f(1, 'health')} == 255"),
    Case("weapon-running-strike", "Weapon Running Strike", WEAPON, running_strike_play,
         tags=["weapon", "running", "strike"],
         goal=f"{f(0, 'state')} == 1 && {f(0, 'move_num')} == 109"),
    Case("weapon-attacker-drop", "Weapon Attacker Drop", WEAPON, attacker_drop_play,
         tags=["weapon", "drop", "attacker"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {f(0, 'weapon_flags')} == 0"),
    Case("weapon-counter", "Weapon Counter", WEAPON, counter_play,
         tags=["weapon", "counter", "timed-r"],
         goal=f"{f(0, 'state')} == 0x67 && {f(1, 'state')} == 0x66"),
    Case("weapon-defender-drop", "Weapon Defender Drop", WEAPON, defender_drop_play,
         tags=["weapon", "drop", "defender"],
         goal=f"{f(0, 'state')} == 0x51 && {f(1, 'state')} == 0x52 && {f(1, 'weapon_flags')} == 0"),
]
