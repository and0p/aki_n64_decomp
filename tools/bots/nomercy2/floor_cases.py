"""Floor grapple case."""
from __future__ import annotations
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from nmbot import game
from nmbot.bot import TAP_TICKS
from nmbot.case import Case

def f(slot, name): return game.field_expr(slot, name)
FLOOR = "4b3ca0de-e5e5-4b87-a2bf-67e12ea8f909"

def wait_until(bot, pred, ticks, what):
    for _ in range(ticks):
        if pred(): return
        bot.run(1)
    raise RuntimeError(what)

def play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.run_together(p1.go_to(337, 60))
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x51 and bot.w[1].state == 0x52, 80,
               "floor grapple did not start")
    for _ in range(15): bot.run(1)


def climb_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.run_together(p1.go_to(265, 104, place="apron",
                              allow=("climb", "leave_ring", "enter_ring")))


CASES = [Case("floor-grapple", "Floor Grapple", FLOOR, play,
              tags=["floor", "grapple"],
              goal=f"{f(0,'state')} == 0x51 && {f(1,'state')} == 0x52"),
         Case("floor-to-apron", "Floor to Apron", FLOOR, climb_play,
              tags=["floor", "apron", "climb"],
              goal=f"{f(0,'state')} == 1 && {f(0,'location')} == 2"
                   + f" && {f(1,'state')} == 1 && {f(1,'location')} == 4")]
