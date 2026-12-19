"""Setup pokes for Wrestler fields, in the N64 RAM byte order the project uses."""
from __future__ import annotations

import struct

from . import game

PACK = {"u8": ">B", "s8": ">b", "u16": ">H", "s16": ">h", "u32": ">I", "s32": ">i", "f32": ">f"}


def write_value(bot, game_addr: int, kind: str, value) -> None:
    data = struct.pack(PACK[kind], value)
    for i, b in enumerate(data):
        bot.poke((game_addr + i) ^ 3, [b])


def field(bot, slot: int, name: str, value, kind: str | None = None) -> None:
    """Writes one Wrestler field (for example slot 1's state, escape count or health)."""
    off, k = game.FIELDS[name]
    write_value(bot, game.WRESTLERS + slot * game.WRESTLER_SIZE + off, kind or k, value)


def raw(bot, slot: int, offset: int, kind: str, value) -> None:
    write_value(bot, game.WRESTLERS + slot * game.WRESTLER_SIZE + offset, kind, value)
