"""The moves that fire an effect sprite (object types 31 and 32): the fireball and the two mists.

No stock wrestler has one: they are choices for a created wrestler. Each case gives one to The Rock by
writing its animation code and record id over one of his moves (one that ends without a hold or pin). The sprite and its mark come with the
animation; the damage and flags stay those of the move it replaces.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import poke  # noqa: E402
from nmbot.case import Case  # noqa: E402
from finisher_cases import CORNER_STRONG, FRONT_STRONG  # noqa: E402
from singles_cases import tap, together, wait  # noqa: E402

A_MOVE_ANIMS = 0x8FA70
A_MOVE_RECORD_IDS = 0x9FF90
A_OBJECTS = 0x16AE10
FIREBALL, FIREBALL_REC = 1440, 265            # front, strong or finisher; object type 31
MIST, MIST_REC = 1730, 300                    # front finisher; object type 32
CORNER_MIST, CORNER_MIST_REC = 4100, 698      # strong or finisher at a slumped opponent; object type 32

CASES: list[Case] = []


def flying(kind: int) -> str:
    return " || ".join(f"s32(RAM:{A_OBJECTS + 180 * i:#x}) == {kind}" for i in range(7))


def give(bot, move: int, code: int, record: int) -> None:
    """Puts an animation code and record id into P1's move `move`."""
    poke.write_value(bot, A_MOVE_ANIMS + 2 * move, "u16", code)
    poke.write_value(bot, A_MOVE_RECORD_IDS + 2 * move, "u16", record)


def effect(name, title, start, tags, move, code, record, kind, keys=("A",), finisher=False):
    def play(bot):
        p1 = bot.player(1)
        bot.run(4)
        give(bot, move, code, record)
        if finisher:
            poke.field(bot, 0, "meter_flags", bot.w[0].meter_flags | 0x04)
            poke.field(bot, 0, "grapple_flags", bot.w[0].grapple_flags | 0x400001)
        together(bot, (p1, tap(*keys)))
        wait(bot, lambda: bot.w[0].move_num == move, 40, "the move did not start")
    CASES.append(Case(name, title, start, play, tags=tags.split(), goal=flying(kind)))


effect("effect-fireball", "Fireball", FRONT_STRONG, "lockup strong effect fireball", 50, FIREBALL, FIREBALL_REC, 31,
       keys=("B", "LEFT"))
effect("effect-mist", "Mist (Finisher)", FRONT_STRONG, "lockup finisher effect mist", 70, MIST, MIST_REC, 32,
       keys=("A+B",), finisher=True)
effect("effect-mist-corner", "Mist (Corner)", CORNER_STRONG, "corner lockup strong effect mist", 123,
       CORNER_MIST, CORNER_MIST_REC, 32, keys=("B",))
