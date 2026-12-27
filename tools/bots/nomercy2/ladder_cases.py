"""Cases for the single ladder match: carrying, setup, swings, climbing, the prize and the top."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import game  # noqa: E402
from nmbot import poke  # noqa: E402
from nmbot.bot import HOLD_TICKS, TAP_TICKS, Intent, OrderFailed  # noqa: E402
from nmbot.case import Case  # noqa: E402


def f(slot: int, name: str) -> str:
    return game.field_expr(slot, name)


WEAPON = "af7426e3-cb79-482e-9cd2-b219cd7682ac"
LADDER_CARRIED = "b1fe3fdf-cc0d-4a29-a12d-0e0112c798c6"
LADDER_CENTER = "88217555-43b2-4cf3-93d6-53bc272faa5e"
BOTH_CLIMB = "cf5328aa-06fd-4d37-8306-cbd0c15c8f51"
LADDER_RUNG = "fa7af1e5-bc62-4fb0-a80a-02044125d06e"
LADDER_KNOCK = "ca48151b-c173-4d2b-8aaf-63a39a941a51"
LADDER_WEAPON = "3e4f18df-0c24-47eb-ae34-9a195952dbcb"
LADDER_CORNER = "af6c2ad5-0990-4c65-9607-b9b5fac022c3"
LADDER_OFF_CENTRE = "e6222500-b4c0-46fb-b667-7f9f01f86e5b"
LADDER_WHIP = "dbf5ebdc-f5a2-40bc-a718-d879f4e896d9"
LADDER_WHIP_3WAY = "9f025b1c-4a4a-45b2-b4b0-efc6821a495a"


def wait_until(bot, predicate, ticks: int, what: str):
    for _ in range(ticks):
        if predicate():
            return
        bot.run(1)
    raise RuntimeError(what)


def p1_held(bot) -> int:
    return bot.observe({"h": "s32(RAM:0x1599cc)"})["h"]


def obj6_holder(bot) -> int:
    return bot.observe({"h": "s32(RAM:0x16b250)"})["h"]


def object_holder(bot, slot: int) -> int:
    addr = 0x16b250 - (6 - slot) * 0xB4
    return bot.observe({"h": f"s32(RAM:{addr:#x})"})["h"]


def ladder_flags(bot) -> int:
    return bot.observe({"f": "u16(RAM:0x16b268)"})["f"]


def get_on_ladder_gen(player, x: float, z: float):
    yield from player.walk_gen(x, z, tol=15)
    yield Intent(press=("C Up",), ticks=5)
    yield from player._wait_until_gen(lambda: player.wrestler.state == 0xAE, 80,
                                      f"P{player.port} did not get on the ladder")


def as_near_as_it_goes(gen):
    """A walk up to someone or something solid: being stopped by it is the arrival."""
    try:
        yield from gen
    except OrderFailed:
        pass


def climb_and_follow(bot):
    """P1 gets on the ladder while P2 walks up to its foot."""
    p1, p2 = bot.players(1, 2)
    bot.run_together(p1.task(get_on_ladder_gen(p1, -75, 60)),
                     p2.task(as_near_as_it_goes(p2.walk_gen(-75, 60, tol=15))))


def reach_prize(bot, player):
    player.hold("UP")
    wait_until(bot, lambda: player.wrestler.state == 0xBD
               and player.wrestler.step == 3, 150,
               f"P{player.port} did not start reaching for the prize")
    player.release("UP")


def ladder_swing_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and p2.wrestler.health < 255 and p1_held(bot) == 6, 180,
               "the ladder swing did not settle")


def ladder_strong_swing_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("B", ticks=HOLD_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and p2.wrestler.health < 255 and p1_held(bot) == 6, 180,
               "the strong ladder swing did not settle")


def hit_holder_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p2.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and obj6_holder(bot) == -1 and (bot.observe({"v": "u8(RAM:0x159a7f)"})["v"] & 1) == 0, 180,
               "the ladder holder did not drop the ladder and settle")


def grab_prize_win_play(bot):
    p1 = bot.player(1)
    bot.run(4)
    reach_prize(bot, p1)
    for _ in range(80):
        bot.run(1, press=["A"])
        bot.run(1)
        if p1.wrestler.state != 0xBD or p1.wrestler.step >= 4:
            break
    wait_until(bot, lambda: (bot.observe({"f": "u8(RAM:0x16b599)"})["f"] & 0x40) != 0
               and p1.wrestler.state == 0x1B and p1.wrestler.step >= 5, 300,
               "the ladder match did not settle into its post-match pose")


def hit_while_grabbing_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    reach_prize(bot, p1)
    p2.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 0xB1, 250,
               "the hit-while-grabbing outcome did not settle")


def top_punch_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 0xB1
               and p2.wrestler.state in (0xB1, 1) and p2.wrestler.health < 255, 250,
               "the top punch outcome did not settle")


def pull_climber_off_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    climb_and_follow(bot)
    p2.press("A", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1, 300,
               "the pulled climber did not settle")


def hit_climber_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    climb_and_follow(bot)
    p2.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 0xAE and p2.wrestler.state == 1, 180,
               "the ladder hit did not settle")



def ladder_down(bot) -> bool:
    flags = ladder_flags(bot)
    return (flags & (0x100 | 0x800 | 0x2000 | 0x4000)) == 0


def ladder_down_goal() -> str:
    return ("(u16(RAM:0x16b268) & 0x100) == 0"
            " && (u16(RAM:0x16b268) & 0x800) == 0"
            " && (u16(RAM:0x16b268) & 0x4000) == 0")


def climb_down_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.hold("DOWN")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 0xB1,
               260, "P1 did not climb down and get off the ladder")
    p1.release("DOWN")


def jump_off_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.hold("DOWN")
    p1.press("C Up", ticks=5)
    p1.release("DOWN")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 0xB1,
               80, "P1 did not jump off the ladder and settle")


def top_block_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("B", ticks=2)
    for j in range(180):
        if j == 9:
            p2.hold("R")
        if j == 14:
            p2.release("R")
        bot.run(1)
        if j > 40 and p1.wrestler.state == 0xB1 and p2.wrestler.state == 0xB1 and p1.wrestler.health < 255:
            break
    p2.release("R")


def rung_strike_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("B", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 0xAE and p2.wrestler.state == 1
               and p2.wrestler.health < 255, 180, "the rung strike did not settle")


def thrown_off_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.hold("UP")
    wait_until(bot, lambda: p1.wrestler.state == 0xB1, 300, "P1 did not reach the top")
    p1.release("UP")
    p2.hold("B")
    wait_until(bot, lambda: (ladder_flags(bot) & 0x4000) != 0, 220,
               "the ladder did not start toppling")
    p2.release("B")
    wait_until(bot, lambda: p1.wrestler.state == 0xBC, 180,
               "P1 was not thrown off the toppling ladder")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and ladder_down(bot), 700, "the thrown-off outcome did not settle")


def knock_strike_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    try:
        bot.run_together(p1.go_to(-50, 10, tol=20))
    except Exception:
        pass
    p1.hold("B")
    wait_until(bot, lambda: (ladder_flags(bot) & 0x4000) != 0, 120,
               "the ladder strike did not start the topple")
    p1.release("B")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and ladder_down(bot), 700, "the struck ladder did not settle")


def knock_charge_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.hold("RIGHT")
    p1.hold("C Down")
    p1.hold("B")
    wait_until(bot, lambda: (ladder_flags(bot) & 0x4000) != 0, 100,
               "the charge did not start the topple")
    p1.release_all()
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and ladder_down(bot), 700, "the charged ladder did not settle")


def knock_thrown_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    try:
        bot.run_together(p1.go_to(300, -60, place="floor", allow=("leave_ring",)))
    except Exception:
        pass
    try:
        bot.run_together(p1.go_to(150, 0, place="ring", allow=("enter_ring",)))
    except Exception:
        pass
    try:
        bot.run_together(p1.go_to(100, 10, tol=10))
    except Exception:
        pass
    p1.press("C Left", ticks=3)
    wait_until(bot, lambda: (ladder_flags(bot) & 0x4000) != 0, 180,
               "the thrown object did not start the topple")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and ladder_down(bot), 700, "the thrown-object impact did not settle")


def knock_dive_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.climb("top-right"))
    # Letting go of A at the top is what starts the dive.
    wait_until(bot, lambda: p1.wrestler.state == 0x0A and p1.wrestler.step == 3, 100, "P1 is not up")
    p1.release_all()
    wait_until(bot, lambda: (ladder_flags(bot) & 0x4000) != 0, 180,
               "the dive did not knock the ladder")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and not ladder_flags(bot) & 0x4100, 700, "the dive knock did not settle")


def fail_prize_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    try:
        bot.run_together(p1.go_to(92.5, 35.1, tol=8))
    except Exception:
        pass
    p1.press("C Up", ticks=5)
    wait_until(bot, lambda: p1.wrestler.state == 0xAE, 150,
               "P1 did not get on the off-centre ladder")
    p1.hold("UP")
    wait_until(bot, lambda: p1.wrestler.state == 0xB1, 300,
               "P1 did not reach the top of the off-centre ladder")
    seen = False
    for _ in range(240):
        bot.run(1)
        if p1.wrestler.state == 0xBD:
            seen = True
        if seen and p1.wrestler.state == 0xB1:
            break
    p1.release("UP")


def whip_ladder_play(bot, strong: bool = False):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    if strong:
        bot.run_together(p1.approach_task(55, max_ticks=200))
        p1.press("A", ticks=HOLD_TICKS)
        wait_until(bot, lambda: p1.wrestler.state == 0x51
                   and p2.wrestler.state == 0x52, 120,
                   "P1 did not get a strong lock-up")
    bot.run_together(p1.whip("DOWN+LEFT", follow="none"))
    hit = False
    for _ in range(260):
        bot.run(1)
        if p2.wrestler.health < 255:
            hit = True
            if p2.wrestler.state not in (0x35, 0x2D):
                raise RuntimeError(
                    f"the ladder hit left P2 in {p2.wrestler.state:#x}, not knocked back/down")
            break
    if not hit:
        raise RuntimeError("the whipped P2 did not reach the ladder")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and ladder_down(bot), 500, "the ladder whip did not settle")


def whip_ladder_climber_play(bot, topple: bool):
    p1, p2, p3 = bot.players(1, 2, 3)
    bot.run(4)
    if p3.wrestler.state != 0xAE:
        raise RuntimeError("P3 did not start on the ladder")
    # Pin the ladder-topple branch (cause 8-10, 50% when occupied) by forcing the
    # match RNG pool.  The whip and the impact are otherwise the same.
    bot.poke(0x159358, [0] * 64 if topple else [0xE8, 0x03] * 32)
    bot.run_together(p1.whip("DOWN+LEFT", follow="none"))
    hit = False
    for _ in range(260):
        bot.run(1)
        if p2.wrestler.health < 255:
            hit = True
            if p2.wrestler.state not in (0x35, 0x2D):
                raise RuntimeError(
                    f"the occupied-ladder hit left P2 in {p2.wrestler.state:#x}")
            flags = ladder_flags(bot)
            if topple:
                if not flags & 0x4000:
                    raise RuntimeError("the occupied ladder did not start toppling")
            elif not flags & 0x2000 or flags & 0x4000:
                raise RuntimeError("the occupied ladder did not wobble in place")
            break
    if not hit:
        raise RuntimeError("the whipped P2 did not reach the occupied ladder")
    if topple:
        thrown = False
        for _ in range(600):
            if p3.wrestler.state == 0xBC:
                thrown = True
            if p1.wrestler.state == 1 and p2.wrestler.state == 1 \
                    and p3.wrestler.state == 1 and ladder_down(bot):
                break
            bot.run(1)
        else:
            raise RuntimeError("the fallen ladder did not settle with all three standing")
        if not thrown:
            raise RuntimeError("P3 was not thrown off the falling ladder")
    else:
        wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
                   and p3.wrestler.state == 0xAE
                   and ladder_flags(bot) & 0x100
                   and not ladder_flags(bot) & 0x2000
                   and not ladder_flags(bot) & 0x4000, 300,
                   "the occupied ladder did not stop shaking with P3 on it")


def hit_while_setting_up_play(bot):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    p1.press("C Left", ticks=2)
    start = None
    for _ in range(12):
        if p1.wrestler.state == 0x8D:
            start = bot.frame
            break
        bot.run(1)
    if start is None:
        raise RuntimeError("P1 did not start setting the ladder up")
    # P1 sets the ladder down in front of himself.  Put P2 behind P1 so the
    # weak strike lands on P1 instead of hitting the ladder first.
    poke.field(bot, 1, "x", p1.wrestler.x - 76)
    poke.field(bot, 1, "z", p1.wrestler.z)
    poke.raw(bot, 1, 0x10C, "s32", p1.wrestler.facing)
    while bot.frame < start + 30:
        bot.run(1)
    strike = bot.frame
    p2.press("B", ticks=TAP_TICKS)
    hit = fall = standing = None
    hit_state = None
    for _ in range(140):
        bot.run(1)
        flags = ladder_flags(bot)
        if p1.wrestler.health < 255 and hit is None:
            hit = bot.frame
            hit_state = p1.wrestler.state
        if hit is not None and flags & 0x100 and not flags & 0x4000 and standing is None:
            standing = bot.frame
        if flags & 0x4000 and fall is None:
            fall = bot.frame
        if fall is not None and p1.wrestler.state == 1 and p2.wrestler.state == 1:
            break
    if hit is None:
        raise RuntimeError("P2's strike did not land on P1")
    if not 25 <= strike - start <= 45:
        raise RuntimeError(
            f"the weak strike started {strike - start} frames after the setup began")
    if not 34 <= hit - start <= 78:
        raise RuntimeError(f"the strike landed {hit - start} frames after the setup began")
    if hit_state == 0x8D:
        raise RuntimeError("P1 never left the ladder setup state")
    if standing is None or fall is None:
        raise RuntimeError("the interrupted ladder did not stand and then fall")
    if not 70 <= fall - start <= 90:
        raise RuntimeError(f"the ladder fell {fall - start} frames after the setup began")
    wait_until(bot, lambda: p1.wrestler.state == 1 and p2.wrestler.state == 1
               and ladder_down(bot), 300, "the interrupted ladder setup did not settle")


def object_pair_at_edge_play(bot, weapon_slot: int, z: float = 100):
    p1, p2 = bot.players(1, 2)
    bot.run(4)
    bot.run_together(p1.go_to(300, z, place="floor", allow=("leave_ring",),
                              tol=15, max_ticks=400))
    p1.hold("LEFT")
    p1.press("C Left", ticks=TAP_TICKS)
    wait_until(bot, lambda: p1.wrestler.state == 0x8E, 50,
               "P1 did not start the object-paired move")
    wait_until(bot, lambda: object_holder(bot, weapon_slot) == -1, 50,
               "P1 did not let go of the object")
    p1.release("LEFT")


CASES = [
    Case("ladder-swing", "Ladder Swing", LADDER_CARRIED, ladder_swing_play,
         tags=["ladder", "weapon", "swing", "b"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(1, 'health')} < 255 && s32(RAM:0x1599cc) == 6"),
    Case("ladder-strong-swing", "Ladder Strong Swing", LADDER_CARRIED,
         ladder_strong_swing_play, tags=["ladder", "weapon", "swing", "strong", "b"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(1, 'health')} < 255 && s32(RAM:0x1599cc) == 6"),
    Case("ladder-hit-holder", "Hit Holder Drops Ladder", LADDER_CARRIED, hit_holder_play,
         tags=["ladder", "weapon", "hit", "drop"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + " && s32(RAM:0x16b250) == -1 && (u8(RAM:0x159a7f) & 1) == 0"),
    Case("ladder-win", "Grab Prize (Win)", BOTH_CLIMB, grab_prize_win_play,
         tags=["ladder", "prize", "win"],
         goal=f"{f(0, 'state')} == 0x1B && {f(1, 'state')} == 0xB1"
              + " && (u8(RAM:0x16b599) & 0x40) != 0", end="match-over"),
    Case("ladder-hit-grabbing", "Hit While Grabbing Prize", BOTH_CLIMB,
         hit_while_grabbing_play, tags=["ladder", "prize", "hit", "top"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 0xB1"),
    Case("ladder-top-punch", "Top Punch", BOTH_CLIMB, top_punch_play,
         tags=["ladder", "top", "strike", "b"],
         goal=f"{f(0, 'state')} == 0xB1"
              + f" && ({f(1, 'state')} == 0xB1 || {f(1, 'state')} == 1)"
              + f" && {f(1, 'health')} < 255"),
    Case("ladder-pull-off", "Pull Climber Off", LADDER_CENTER, pull_climber_off_play,
         tags=["ladder", "grapple", "pull-off"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"),
    Case("ladder-hit-climber", "Hit Climber on Ladder", LADDER_CENTER, hit_climber_play,
         tags=["ladder", "climb", "hit"],
         goal=f"{f(0, 'state')} == 0xAE && {f(1, 'state')} == 1"),
    Case("ladder-climb-down", "Climb Down and Get Off Ladder", BOTH_CLIMB, climb_down_play,
         tags=["ladder", "climb", "down", "off"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 0xB1"),
    Case("ladder-jump-off", "Jump Off Ladder", BOTH_CLIMB, jump_off_play,
         tags=["ladder", "jump", "off"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 0xB1"),
    Case("ladder-top-block", "Block Top Punch, Shove and Yank", BOTH_CLIMB, top_block_play,
         tags=["ladder", "top", "block", "counter"],
         goal=f"{f(0, 'state')} == 0xB1 && {f(1, 'state')} == 0xB1 && {f(0, 'health')} < 255"),
    Case("ladder-rung-strike", "Strike From A Rung", LADDER_RUNG, rung_strike_play,
         tags=["ladder", "rung", "strike"],
         goal=f"{f(0, 'state')} == 0xAE && {f(1, 'state')} == 1 && {f(1, 'health')} < 255"),
    Case("ladder-thrown-off", "Thrown Off When Ladder Topples", LADDER_RUNG, thrown_off_play,
         tags=["ladder", "topple", "fall", "thrown-off"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {ladder_down_goal()}"),
    Case("ladder-knock-strike", "Knock Ladder With Strike", LADDER_KNOCK, knock_strike_play,
         tags=["ladder", "knock", "strike"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {ladder_down_goal()}"),
    Case("ladder-knock-charge", "Knock Ladder With Charge", LADDER_KNOCK, knock_charge_play,
         tags=["ladder", "knock", "charge"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {ladder_down_goal()}"),
    Case("ladder-knock-thrown", "Knock Ladder With Thrown Object", LADDER_WEAPON, knock_thrown_play,
         tags=["ladder", "knock", "thrown", "weapon"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1 && {ladder_down_goal()}"),
    Case("ladder-knock-dive", "Knock Ladder With Dive", LADDER_CORNER, knock_dive_play,
         tags=["ladder", "knock", "dive"],
         goal=f"{f(0, 'state')} == 0x79 && (u16(RAM:0x16b268) & 0x4000) != 0"),
    Case("ladder-fail-prize", "Fail Prize Grab", LADDER_OFF_CENTRE, fail_prize_play,
         tags=["ladder", "prize", "fail"],
         goal=f"{f(0, 'state')} == 0xB1 && {f(1, 'state')} == 1"
              + " && (u8(RAM:0x16b599) & 0x40) == 0"
              + " && (u16(RAM:0x159a24) & 0x800) == 0"),
    Case("ladder-whip", "Whip Into Ladder", LADDER_WHIP,
         lambda bot: whip_ladder_play(bot, strong=False),
         tags=["ladder", "whip", "hit"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(1, 'health')} < 255 && {ladder_down_goal()}"),
    Case("ladder-whip-strong", "Strong Whip Into Ladder", LADDER_WHIP,
         lambda bot: whip_ladder_play(bot, strong=True),
         tags=["ladder", "whip", "hit", "strong"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(1, 'health')} < 255 && {ladder_down_goal()}"),
    Case("ladder-whip-climber-falls", "Whip Into Ladder With Climber (Falls)",
         LADDER_WHIP_3WAY, lambda bot: whip_ladder_climber_play(bot, topple=True),
         tags=["ladder", "whip", "hit", "climber", "topple", "fall"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(2, 'state')} == 1 && {f(1, 'health')} < 255"
              + f" && {ladder_down_goal()}"),
    Case("ladder-whip-climber-shakes", "Whip Into Ladder With Climber (Shakes)",
         LADDER_WHIP_3WAY, lambda bot: whip_ladder_climber_play(bot, topple=False),
         tags=["ladder", "whip", "hit", "climber", "topple", "shake"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(2, 'state')} == 0xAE && {f(1, 'health')} < 255"
              + " && (u16(RAM:0x16b268) & 0x100) != 0"
              + " && (u16(RAM:0x16b268) & 0x2000) == 0"
              + " && (u16(RAM:0x16b268) & 0x4000) == 0"),
    Case("ladder-hit-setup", "Hit While Setting Up Ladder", LADDER_CARRIED,
         hit_while_setting_up_play,
         tags=["ladder", "whip", "setup", "hit"],
         goal=f"{f(0, 'state')} == 1 && {f(1, 'state')} == 1"
              + f" && {f(0, 'health')} < 255 && {ladder_down_goal()}"),
    Case("ladder-edge", "Ladder At Ring Edge", LADDER_CARRIED,
         lambda bot: object_pair_at_edge_play(bot, 6),
         tags=["ladder", "edge", "object-paired", "c-left"],
         goal=f"{f(0, 'state')} == 0x8E && s32(RAM:0x16b250) == -1"),
    Case("weapon-edge", "Crowd Weapon At Ring Edge", WEAPON,
         lambda bot: object_pair_at_edge_play(bot, 0, z=-100),
         tags=["weapon", "edge", "object-paired", "c-left"],
         goal=f"{f(0, 'state')} == 0x8E && s32(RAM:0x16ae18) == -1"),
]
