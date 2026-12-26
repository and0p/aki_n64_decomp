"""Ground, cover, pin and pickup cases from the kneeling, prone and supine hubs."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game, poke, rules  # noqa: E402
from nmbot.bot import TAP_TICKS, Intent  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


DOWNED = "b516121a-5df8-43cb-9857-59d29329aa42"
LOW_HEALTH = "5b133c23-5c7b-4d5a-a6d0-44366acd31c0"
SUPINE = "bf423aa8-d94d-45f1-a376-512805f6ace7"
PRONE = "fa6e40a8-1f3f-4fc9-b1db-e0ec0a745af4"
STABLE_P2 = {0x01, 0x2D, 0x31, 0x32}
TAIL_TICKS = 15


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def is_neutral(bot) -> bool:
    return bot.w[0].state == 1 and bot.w[1].state in STABLE_P2


def settle_and_tail(bot, timeout: int = 600):
    wait_until(bot, lambda: is_neutral(bot), timeout,
               "characters did not settle to neutral")
    for _ in range(TAIL_TICKS):
        bot.run(1)
    wait_until(bot, lambda: is_neutral(bot), 300,
               "characters did not stay neutral after the tail")


def cover_pin_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x44 and bot.w[1].state == 0x45,
               80, "cover did not reach the pin pair")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def pin_stay_down_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    bot.hold_on(2, game.STICK)
    p1.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x44 and bot.w[1].state == 0x45,
               80, "cover did not reach the pin pair")
    # The stick has to stay pushed until the three count, or P2 kicks out.
    wait_until(bot, lambda: bool(bot.observe({"over": rules.MATCH_OVER})["over"]), 300,
               "the pin did not reach the three count")


def pin_escape_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("L", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x44 and bot.w[1].state == 0x45,
               80, "cover did not reach the pin pair")
    buttons = ["A", "B", "L", "R"]
    for i in range(120):
        if i % 4 == 0:
            p2.press(buttons[(i // 4) % 4], ticks=TAP_TICKS)
        bot.run(1)
        if bot.w[0].state != 0x44:
            break
    settle_and_tail(bot)


def ground_pickup_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("R", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x38 and bot.w[1].state == 0x39,
               60, "pickup did not start")
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 0x32,
               300, "pickup did not leave P2 dazed")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def ground_grapple_hold_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x48 and bot.w[1].state == 0x49,
               120, "ground hold did not start")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def hold_escape_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x48 and bot.w[1].state == 0x49,
               120, "ground hold did not start")
    buttons = ["A", "B", "L", "R"]
    for i in range(200):
        if i % 4 == 0:
            p2.press(buttons[(i // 4) % 4], ticks=TAP_TICKS)
        bot.run(1)
        if bot.w[0].state != 0x48:
            break
    settle_and_tail(bot)


def hit_while_down_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    for _ in range(15):
        bot.run(1)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[1].state == 0x63, 60,
               "hit-while-down did not start")


def pickup_reversal_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    poke.field(bot, 1, "health", 100)
    poke.field(bot, 1, "spirit", 100)
    bot.run(8)
    bot.poke(0x159358, [0] * 64)
    p1.press("R", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 1, 300,
               "pickup reversal did not finish")
    for _ in range(TAIL_TICKS):
        bot.run(1)


def ground_grapple_pin_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x4A and bot.w[1].state == 0x4B,
               150, "ground grapple did not chain into a pin")


def flip_down_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    for _ in range(30):
        bot.run(1)
    p1.press("C Left", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x36 and bot.w[1].state == 0x37,
               30, "flip downed opponent did not start")


def run_in_play(bot):
    """P2 is nearly out (health 5): the slam takes it to 0, which sends its ally P4 to the ring."""
    p1 = bot.player(1)
    bot.run(4)
    p1.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 0x51 and bot.w[0].step == 2, 80, "no lock-up")
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: bot.w[0].state == 1 and bot.w[1].state == 0x31, 300, "P2 was not slammed")

    def hold():
        yield from p1._walk_gen(lambda: (bot.w[1].x, bot.w[1].z - 80), 12, 60)
        yield Intent(press=("A",), ticks=TAP_TICKS)
        yield from p1._wait_until_gen(lambda: bot.w[0].state == 0x48, 200, "no ground hold")

    bot.run_together(p1.task(hold()))
    wait_until(bot, lambda: bot.w[3].present, 300, "nobody ran in")
    bot.mark("P4 runs in")
    wait_until(bot, lambda: bot.w[0].state != 0x48, 300, "the hold was not broken")
    bot.mark("P4 breaks the hold")


CASES = [
    Case("ground-cover-pin", "Cover Pin (Three Count)", SUPINE, cover_pin_play,
         tags=["ground", "pin"], goal=f"{f(0, 'state')} == 0x44 && {f(1, 'state')} == 0x45",
         end="match-over"),
    Case("ground-pin-stay-down", "Pin Stay Down (Three Count)", DOWNED, pin_stay_down_play,
         tags=["ground", "pin", "stay-down"],
         goal=f"{f(0, 'state')} == 0x44 && {f(1, 'state')} == 0x45 && {f(1, 'escape')} <= 0",
         end="match-over"),
    Case("ground-pin-escape", "Pin Escape", DOWNED, pin_escape_play,
         tags=["ground", "pin", "escape"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {f(1, 'move_num')} == 19"),
    Case("ground-pickup", "Ground Pickup", DOWNED, ground_pickup_play,
         tags=["ground", "pickup"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 0x32"),
    Case("ground-grapple-supine", "Ground Grapple (Supine)", SUPINE, ground_grapple_hold_play,
         tags=["ground", "grapple"],
         goal=f"{f(0, 'state')} == 0x48 && {f(1, 'state')} == 0x49"),
    Case("hold-run-in", "Hold Broken Up By A Run-in", LOW_HEALTH, run_in_play,
         tags=["ground", "hold", "run-in"], newcomers=True,
         goal=f"{f(0, 'state')} == 0x48 && {f(3, 'roster_id')} != -1"),
    Case("ground-grapple-hold", "Ground Grapple (Hold)", PRONE, ground_grapple_hold_play,
         tags=["ground", "grapple"],
         goal=f"{f(0, 'state')} == 0x48 && {f(1, 'state')} == 0x49"),
    Case("hold-escape", "Hold Escape", PRONE, hold_escape_play,
         tags=["ground", "hold", "escape"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {f(1, 'health')} < 255"),
    Case("ground-hit-while-down", "Hit While Down", DOWNED, hit_while_down_play,
         tags=["ground", "strike", "down"],
         goal=f"{f(0, 'state')} == 0x61 && {f(1, 'state')} == 0x63"),
    Case("ground-pickup-reversal", "Pickup Reversal", DOWNED, pickup_reversal_play,
         tags=["ground", "pickup", "reversal"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {f(1, 'move_num')} == 84"),
    Case("ground-grapple-pin", "Ground Grapple (Pin)", DOWNED, ground_grapple_pin_play,
         tags=["ground", "grapple", "pin"],
         goal=f"{f(0, 'state')} == 0x4A && {f(1, 'state')} == 0x4B"),
    Case("ground-flip", "Flip Downed Opponent", DOWNED, flip_down_play,
         tags=["ground", "flip"],
         goal=f"{f(0, 'state')} == 0x36 && {f(1, 'state')} == 0x37"),
]
