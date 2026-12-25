"""Cases recorded by record.py. Each play function uses the goal-based interface."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


def lying(slot: int) -> str:
    return f"({f(slot, 'action_flags')} & 8) != 0"


def table_setup(bot):
    p1, p2 = bot.players(1, 2)
    bot.run_together(
        p1.go_to(8, -576, place="table", allow={"leave_ring", "climb"}),
        p2.go_to(68, -436, allow={"leave_ring"}),
    )


def both_walk(bot):
    p1, p2 = bot.players(1, 2)
    bot.run_together(p1.go_to(-90, 0), p2.go_to(90, 0))


def neutral_grapple(bot):
    p1 = bot.player(1)
    bot.run_together(p1.grapple_move("A", "none", approach=60))


CASES = [
    Case(
        "table-setup",
        "Neutral: P1 on the announce table, P2 on the floor beside it",
        "singles/neutral",
        table_setup,
        tags=["movement", "table"],
        goal=f"{f(0, 'state')} == 1 && ({f(0, 'location')} & 0x60) == 0x60 && {f(1, 'location')} == 4",
    ),
    Case(
        "both-walk",
        "Neutral: both walk to their spots at once",
        "singles/neutral",
        both_walk,
        tags=["movement"],
        goal=f"{f(0, 'x')} < -80 && {f(1, 'x')} > 80 && {f(0, 'state')} == 1 && {f(1, 'state')} == 1",
    ),
    Case(
        "neutral-grapple",
        "Neutral: weak A grapple from the middle of the ring",
        "singles/neutral",
        neutral_grapple,
        tags=["grapple"],
        goal=lying(1),
    ),
]
