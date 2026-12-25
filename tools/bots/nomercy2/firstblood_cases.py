"""First Blood rule: a cutting blow ends the match; a non-cut does not."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot.bot import HOLD_TICKS, TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


FIRSTBLOOD_START = "236afc8e-713a-440b-ab8f-e94559acce5c"
CUT_SETUP = "1a9db08a-7497-4f76-aed6-7678c0b7fe02"
WEAPON_SETUP = "af7426e3-cb79-482e-9cd2-b219cd7682ac"
GUEST_CUT_SETUP = "821cac20-951a-4e0d-b667-dfe8ed770e6e"


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def first_blood_cut_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.poke(0x159358, [0] * 64)
    p1.press("B", ticks=HOLD_TICKS)
    wait_until(bot, lambda: (bot.observe({"f": "u8(RAM:0x16b599)"})["f"] & 0x40) != 0
               and p1.wrestler.state == 0x1B and p2.wrestler.state == 0x31
               and (bot.observe({"v": "u16(RAM:0x159d78)"})["v"] & 0xC0) == 0xC0, 300,
               "First Blood did not end the match cleanly")


def no_cut_hit_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p2.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and p1.wrestler.health < 255
               and (bot.observe({"f": "u8(RAM:0x16b599)"})["f"] & 0x40) == 0, 150,
               "the non-cut hit did not settle without ending the match")


def bloodshed_cut_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.poke(0x159358, [0] * 64)
    p1.press("B", ticks=HOLD_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and (bot.observe({"v": "u8(RAM:0x159ddb)"})["v"] & 0x02) != 0
               and (bot.observe({"f": "u8(RAM:0x16b599)"})["f"] & 0x40) == 0, 300,
               "the ordinary Bloodshed cut did not heal/continue")



def guest_referee_first_blood_play(bot):
    p1 = bot.player(1, slot=0)
    p2 = bot.player(2, slot=1)
    p3 = bot.player(3, slot=2)
    bot.run(4)
    # The guest referee's standing opponent is slot 0; point the referee at the cut victim.
    bot.poke(0x15a048, [1, 0, 0, 0])
    bot.poke(0x159358, [0] * 64)
    p1.press("B", ticks=HOLD_TICKS)
    wait_until(bot, lambda: p2.wrestler.state == 0x31
               and (bot.observe({"v": "u16(RAM:0x159d74)"})["v"] & 0x800) != 0, 400,
               "P2 did not settle into the beaten state after the cut")
    bot.mark("Wait after the cut before the referee's call")
    bot.run(40)
    try:
        bot.run_together(p3.go_to(380, 140, place="floor", allow=("leave_ring",)))
    except Exception:
        pass
    bot.run(20)
    bot.mark("P3 guest referee calls for the bell")
    p3.press("C Left", ticks=4)
    wait_until(bot, lambda: (bot.observe({"f": "u8(RAM:0x16b599)"})["f"] & 0x40) != 0
               and p3.wrestler.state == 0xA9 and p1.wrestler.state == 0x1B
               and p2.wrestler.state == 0x31
               and (bot.observe({"v": "u16(RAM:0x159d7c)"})["v"] & 0x200) != 0, 240,
               "the P3 guest referee's call did not end the match")


CASES = [
    Case("firstblood-cut", "First Blood Cut Ends Match", CUT_SETUP, first_blood_cut_play,
         tags=["firstblood", "blood", "cut", "rng"],
         goal=f"(u16(RAM:0x159d78) & 0xC0) == 0xC0"
              + " && (u8(RAM:0x16b599) & 0x40) != 0"
              + f" && {f(0, 'state')} == 0x1B && {f(1, 'state')} == 0x31"),
    Case("firstblood-no-cut", "First Blood Non-Cut Hit Control", CUT_SETUP, no_cut_hit_play,
         tags=["firstblood", "blood", "control"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(0, 'health')} < 255 && (u8(RAM:0x16b599) & 0x40) == 0"),
    Case("bloodshed-cut-continues", "Bloodshed Cut Continues (No First Blood)",
         WEAPON_SETUP, bloodshed_cut_play,
         tags=["bloodshed", "blood", "cut", "control", "rng"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + " && (u8(RAM:0x159ddb) & 0x02) != 0"
              + " && (u8(RAM:0x16b599) & 0x40) == 0"),
    Case("guestref-firstblood", "Guest Referee First Blood (P3 Ref)",
         GUEST_CUT_SETUP, guest_referee_first_blood_play,
         tags=["firstblood", "blood", "cut", "guest-referee", "referee-call"],
         goal=f"{f(0, 'state')} == 0x1B && {f(1, 'state')} == 0x31 && {f(2, 'state')} == 0xA9"
              + " && (u8(RAM:0x16b599) & 0x40) != 0"
              + " && (u16(RAM:0x159d7c) & 0x200) != 0"
              + " && (u16(RAM:0x159d74) & 0x800) != 0"),
]
