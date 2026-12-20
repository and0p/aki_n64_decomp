"""Table strike case."""
from __future__ import annotations
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from nmbot import game
from nmbot.bot import TAP_TICKS
from nmbot.case import Case

def f(slot, name): return game.field_expr(slot, name)
P1_TABLE = "eb3e73a1-01a2-4c37-a97a-fb08fcaaa3bb"

def wait_until(bot, pred, ticks, what):
    for _ in range(ticks):
        if pred(): return
        bot.run(1)
    raise RuntimeError(what)

def play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0xBF, 30,
               "table strike did not start")
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 120,
               "table strike did not settle")
    for _ in range(15): bot.run(1)


def climb_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.run_together(p1.go_to(8, -576, place="raised", allow=("climb", "leave_ring")))


CASES = [Case("table-strike-floor", "Table Strike to Floor", P1_TABLE, play,
              tags=["table", "strike"],
              goal=f"{f(0,'state')} == 1 && {f(0,'move_num')} == 73"),
         Case("table-climb", "Table Climb", "4f21ab24-4ccd-4a8c-a7af-432c850ae358",
              climb_play, tags=["table", "climb"],
              goal=f"{f(0,'state')} == 1 && ({f(0,'location')} & 0x60) == 0x60"
                   + f" && {f(1,'location')} == 4")]
