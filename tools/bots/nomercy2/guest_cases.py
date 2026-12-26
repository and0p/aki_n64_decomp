"""Guest-referee rules: pins, submissions, count-outs and disqualifications."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, poke  # noqa: E402
from nmbot.bot import TAP_TICKS  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


GUEST_PIN_SETUP = "21543f0c-2bd6-4fda-a11c-6b62f424de8a"
GUEST_SUBMISSION_SETUP = "9177de12-1d66-499b-898d-197b42db5ec4"
GUEST_COUNT_OUT_SETUP = "8b6312f0-eded-4aa9-aeb1-03f31f6aef90"
GUEST_DQ_SETUP = "3d4d1800-b916-483b-84a5-a8f75210234e"
TAP = TAP_TICKS
TAIL_TICKS = 15


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def finish_match(bot):
    wait_until(bot, lambda: bot.w[0].state == 0x1B and bot.w[1].state == 0x31
               and bot.w[2].state == 1
               and (bot.observe({"f": "u8(RAM:0x16b599)"})["f"] & 0x40) != 0,
               1200, "the guest referee's decision did not finish the match")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def guest_referee_pin_count_play(bot):
    p1 = bot.player(1, slot=0)
    p2 = bot.player(2, slot=1)
    p3 = bot.player(3, slot=2)
    bot.run(4)
    # A healthy victim kicks out before the guest referee can get through three calls.
    poke.field(bot, 1, "health", 20)
    poke.field(bot, 1, "spirit", 20)
    p1.press("L", ticks=TAP)
    wait_until(bot, lambda: p1.wrestler.state == 0x44
               and p2.wrestler.state == 0x45, 120,
               "P1's cover did not reach the pin pair")
    p3.press("C Left", ticks=TAP)
    wait_until(bot, lambda: p3.wrestler.state == 0xA6, 80,
               "P3 did not start counting the pin")
    calls = 0
    for _ in range(1600):
        if p3.wrestler.state == 0xA6 and p3.wrestler.step == 2:
            p3.press("C Left", ticks=TAP)
            calls += 1
        bot.run(1)
        if p1.wrestler.state == 0x1B and p2.wrestler.state == 0x31:
            break
        if p2.wrestler.state == 1:
            raise RuntimeError("P2 kicked out before the guest referee's third count")
    else:
        raise RuntimeError("the guest referee's pin count did not finish")
    if calls != 3:
        raise RuntimeError(f"the guest referee prompted {calls} times, not three")
    finish_match(bot)


def guest_referee_submission_play(bot):
    p1 = bot.player(1, slot=0)
    p2 = bot.player(2, slot=1)
    p3 = bot.player(3, slot=2)
    bot.run(4)
    p1.press("A", ticks=TAP)
    wait_until(bot, lambda: p1.wrestler.state == 0x48
               and p2.wrestler.state == 0x49, 180,
               "P1's ground grapple did not reach a hold")
    p3.press("C Left", ticks=TAP)
    wait_until(bot, lambda: p3.wrestler.state == 0xA7, 80,
               "P3 did not start watching the hold")
    calls = 0
    for _ in range(1800):
        if p3.wrestler.state == 0xA7 and p3.wrestler.step == 2:
            p3.press("C Left", ticks=TAP)
            calls += 1
        bot.run(1)
        if p1.wrestler.state == 0x1B and p2.wrestler.state == 0x31:
            break
        if p1.wrestler.state == 1 and p2.wrestler.state == 1:
            raise RuntimeError("the hold ended without the guest referee's submission call")
    else:
        raise RuntimeError("the guest referee's submission call did not finish")
    if calls != 3:
        raise RuntimeError(f"the guest referee prompted {calls} times, not three")
    finish_match(bot)


def guest_referee_count_out_play(bot):
    p1 = bot.player(1, slot=0)
    p2 = bot.player(2, slot=1)
    p3 = bot.player(3, slot=2)
    bot.run(4)
    if p3.wrestler.location != 1 or p2.wrestler.location != 4:
        raise RuntimeError("the count-out setup lost the referee or the outside wrestler")
    for _ in range(10):
        wait_until(bot, lambda: p3.wrestler.state == 1, 120,
                   "P3 did not reset between count-out gestures")
        before = bot.observe({"v": "s32(RAM:0x16b594)"})["v"]
        p3.press("C Left", ticks=TAP)
        wait_until(bot, lambda: bot.observe({"v": "s32(RAM:0x16b594)"})["v"] == before - 1,
                   60, "the guest referee's count-out gesture did not advance")
    wait_until(bot, lambda: (bot.observe({"f": "u8(RAM:0x16b599)"})["f"] & 0x40) != 0
               and p1.wrestler.state == 0x1B and p2.wrestler.state == 1
               and p3.wrestler.state == 1, 300,
               "the ten-count did not end the match")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def guest_referee_dq_play(bot):
    p1 = bot.player(1, slot=0)
    p2 = bot.player(2, slot=1)
    p3 = bot.player(3, slot=2)
    bot.run(4)
    p1.press("B", ticks=TAP)
    wait_until(bot, lambda: (bot.observe({"v": "u16(RAM:0x159a1c)"})["v"] & 0x1000) != 0
               and (bot.observe({"v": "u16(RAM:0x159d74)"})["v"] & 0x2000) != 0, 80,
               "the weapon strike did not commit a foul")
    p3.hold("C Left")
    bot.run(4)
    p3.release("C Left")
    wait_until(bot, lambda: p3.wrestler.state == 0xA9
               and (bot.observe({"f": "u8(RAM:0x16b599)"})["f"] & 0x40) != 0, 120,
               "P3's held C-left did not call the disqualification")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p3.wrestler.state == 1, 300,
               "the disqualification call did not settle")
    for _ in range(TAIL_TICKS):
        bot.run(1)


CASES = [
    Case("guestref-pin-count", "Guest Referee Pin Count", GUEST_PIN_SETUP,
         guest_referee_pin_count_play,
         tags=["guest-referee", "rule", "pin", "count", "referee-count"],
         goal=f"{f(0, 'state')} == 0x1B && {f(1, 'state')} == 0x31"
              + f" && {f(2, 'state')} == 1"
              + " && (u8(RAM:0x16b599) & 0x40) != 0"),
    Case("guestref-submission-call", "Guest Referee Submission Call",
         GUEST_SUBMISSION_SETUP, guest_referee_submission_play,
         tags=["guest-referee", "rule", "submission", "hold", "referee-call"],
         goal=f"{f(0, 'state')} == 0x1B && {f(1, 'state')} == 0x31"
              + f" && {f(2, 'state')} == 1"
              + " && (u8(RAM:0x16b599) & 0x40) != 0"),
    Case("guestref-count-out", "Guest Referee Count-Out Ten-Count",
         GUEST_COUNT_OUT_SETUP, guest_referee_count_out_play,
         tags=["guest-referee", "rule", "count-out", "ten-count", "referee-count"],
         goal=f"{f(0, 'state')} == 0x1B && {f(1, 'state')} == 1"
              + f" && {f(2, 'state')} == 1 && {f(1, 'location')} == 4"
              + " && s32(RAM:0x16b594) == 0"
              + " && (u8(RAM:0x16b599) & 0x40) != 0"),
    Case("guestref-dq", "Guest Referee Disqualification",
         GUEST_DQ_SETUP, guest_referee_dq_play,
         tags=["guest-referee", "rule", "dq", "foul", "weapon", "referee-call"],
         goal=f"{f(0, 'state')} == 1 && {f(2, 'state')} == 1"
              + " && (u16(RAM:0x159a24) & 0x1) != 0"
              + " && (u16(RAM:0x159d7c) & 0x4) != 0"
              + " && (u8(RAM:0x16b599) & 0x40) != 0"),
]
