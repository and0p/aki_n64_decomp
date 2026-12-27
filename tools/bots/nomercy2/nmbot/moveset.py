"""Gives a wrestler a move or a trait he does not have, in RAM, so that a case needs no other wrestler.

`give` writes what the game's own moveset_unpack (0x8013CBAC) writes for one move: its animation, its record
from the table of all move records, and the follow-up of a move that chains into a hold, a pin or a carry.
Moves are named by their animation number, the number the move lists (0x800442DC) hold.
"""
from __future__ import annotations

from . import poke

A_MOVE_ANIMS = 0x8FA70
A_MOVE_RECORD_IDS = 0x9FF90
A_MOVE_FOLLOWUP = 0xA5720
A_MOVESETS = 0xAA090
A_ANIM_MOVE_RECORD_IDS = 0x162A90
A_MOVE_RECORDS = 0x16B344
A_ATTRS = 0x9FE78
CHAINS = 0x1E00             # record flags: into a pin, a hold or a carry
FREE_FOLLOWUP = 254         # follow-up numbers are given out from 0; a wrestler has far fewer than this

# WrestlerAttrs.traits (+0x34)
SUPER_HEAVY = 0x1000
ENTRY = 0xF8000
ENTRY_JUMP, ENTRY_OVER_TOP, ENTRY_LEAP_FROG, ENTRY_FLIP_OVER, ENTRY_WOMEN = (0x8000 << i for i in range(5))
RUNNER = 0x700000           # what L does at a whipped runner coming back
LEAP_RUNNER, DROP_UNDER_RUNNER, LEAP_OR_DROP_RUNNER = 0x100000, 0x200000, 0x400000
CLIMB = 0x1800000
PERCH_CLIMB, PERCH_JUMP = 0x800000, 0x1000000


def assign(bot, slot: int, move: int, anim: int, flags: int = 0) -> int:
    """The move's animation and record; returns the record's flags."""
    rec = bot.observe({"r": f"u16(RAM:{A_ANIM_MOVE_RECORD_IDS + 2 * anim:#x})",
                       "b": f"u32(RAM:{A_MOVE_RECORDS:#x})"})
    base = (rec["b"] & 0x7FFFFFFF) + 36 * rec["r"]
    words = bot.observe({str(k): f"u32(RAM:{base + 4 * k:#x})" for k in range(9)})
    poke.write_value(bot, A_MOVE_ANIMS + 1096 * slot + 2 * move, "u16", anim)
    poke.write_value(bot, A_MOVE_RECORD_IDS + 1096 * slot + 2 * move, "u16", rec["r"])
    for k in range(9):
        word = words[str(k)] & 0xFFFFFFFF
        poke.write_value(bot, A_MOVESETS + 19728 * slot + 36 * move + 4 * k, "u32", word | (flags if k == 8 else 0))
    return words["8"] & 0xFFFFFFFF


def give(bot, slot: int, move: int, anim: int, reversals: int = 4) -> None:
    """The move, its reversals (the moves after it; animations come in pairs, attacker and defender) and, for
    one that chains on, its follow-up. The finishers and rear moves have no reversals of their own: pass 0."""
    flags = assign(bot, slot, move, anim)
    for k in range(1, reversals + 1):
        assign(bot, slot, move + k, anim + 2 * k)
    if flags & CHAINS:
        poke.write_value(bot, A_MOVE_FOLLOWUP + 548 * slot + move, "u8", FREE_FOLLOWUP)
        assign(bot, slot, 292 + FREE_FOLLOWUP, anim + 1)


def traits(bot, slot: int, clear: int, put: int) -> None:
    addr = A_ATTRS + 0x40 * slot + 0x34
    now = bot.observe({"t": f"u32(RAM:{addr:#x})"})["t"] & 0xFFFFFFFF
    poke.write_value(bot, addr, "u32", now & ~clear | put)


def specials(bot, slot: int, put: int) -> None:
    """has_move_a (+0x38): the flying moves he may do."""
    addr = A_ATTRS + 0x40 * slot + 0x38
    now = bot.observe({"t": f"u32(RAM:{addr:#x})"})["t"] & 0xFFFFFFFF
    poke.write_value(bot, addr, "u32", now | put)


def specials_b(bot, slot: int, put: int) -> None:
    """has_move_b (+0x3C): the moves he may do only in finisher mode."""
    addr = A_ATTRS + 0x40 * slot + 0x3C
    now = bot.observe({"t": f"u16(RAM:{addr:#x})"})["t"] & 0xFFFF
    poke.write_value(bot, addr, "u16", now | put)
