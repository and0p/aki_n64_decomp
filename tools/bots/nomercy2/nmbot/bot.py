"""A goal-based bot for WWF No Mercy.

The controller layer is one Player per controller port. A Player task is a generator
yielding Intent(hold, press, ticks) for that port; Bot.run_together steps one task per port
in the same frames. Goals such as go_to() choose the transitions they need (leaving or
entering the ring, climbing a table) from the allowed set and produce the input sequence.
"""
from __future__ import annotations

import math
from dataclasses import dataclass, field

from . import ai, game
from .dj import Dj, DjError
from .game import Wrestler

TAP_TICKS = 2
HOLD_TICKS = 12
WALK_TICKS = 2
FRAMES_PER_TICK_MAX = 4
CONTACT = 80
DPAD = ("UP", "DOWN", "LEFT", "RIGHT")
CPU_UNLOCK_ADDR = 0x16B9CE          # stored byte of A_CPU_TOGGLE_UNLOCK bit 0
CPU_UNLOCK_EXPR = "u16(RAM:0x16B9CC)"


class OrderFailed(Exception):
    def __init__(self, message: str, kind: str = "failed"):
        super().__init__(message)
        self.kind = kind


@dataclass
class Intent:
    hold: tuple[str, ...] = ()
    press: tuple[str, ...] = ()
    ticks: int = 1


@dataclass
class Task:
    player: "Player"
    gen: object
    hold_after: tuple[str, ...] = ()


@dataclass
class Outcome:
    order: str
    ok: bool
    detail: str = ""
    tries: int = 1
    start_frame: int = 0
    end_frame: int = 0
    kind: str = ""
    start_tick: int = 0
    end_tick: int = 0
    data: dict = field(default_factory=dict)

    def as_dict(self, me: dict | None = None, world: dict | None = None) -> dict:
        d = {"order": self.order, "ok": self.ok, "tries": self.tries,
             "frames": [self.start_frame, self.end_frame], "ticks": [self.start_tick, self.end_tick]}
        if self.kind:
            d["error"] = self.kind
        if self.detail:
            d["detail"] = self.detail
        d.update(self.data)
        if me is not None:
            d["me"] = me
        if world is not None:
            d.update(world)
        return d


def _allow_set(allow) -> set[str]:
    if allow is None:
        return set()
    if isinstance(allow, str):
        return {x for x in allow.replace(",", " ").split() if x}
    return set(allow)


class Player:
    """One controller port and its wrestler."""

    def __init__(self, bot: "Bot", port: int, slot: int | None = None):
        self.bot = bot
        self.port = int(port)
        self.slot = self.port - 1 if slot is None else int(slot)
        bot.port_slots[self.port] = self.slot

    @property
    def wrestler(self) -> Wrestler:
        return self.bot.w[self.slot]

    @property
    def me(self) -> Wrestler:
        return self.wrestler

    @property
    def opp(self) -> Wrestler:
        o = self.me.opponent
        return self.bot.w[o if o in self.bot.w else (1 - self.slot if self.slot < 2 else 0)]

    def side_target(self, speed: float | None = None):
        return ai.side_target(self.bot, self.wrestler, self.opp, speed)

    def line_up(self, reach: float = 150.0, speed: float | None = None):
        return ai.line_up(self.bot, self.wrestler, self.opp, reach, speed)

    def situation(self, prev: int = 0, ai_flags: int = 0) -> int:
        return ai.situation(self.wrestler, self.slot, prev, ai_flags)

    def hold(self, *names: str) -> None:
        self.bot.hold_on(self.port, *names)

    def release(self, *names: str) -> None:
        self.bot.release_on(self.port, *names)

    def release_all(self) -> None:
        self.bot.release_port(self.port)

    def set_dpad(self, dirs: list[str]) -> None:
        self.bot.set_dpad_on(self.port, dirs)

    def run(self, ticks: int, press: list[str] | None = None) -> dict:
        return self.bot.run(ticks, press=press, port=self.port)

    def press(self, buttons: str, ticks: int = TAP_TICKS) -> dict:
        return self.run(ticks, press=[b.strip() for b in buttons.split("+")])

    def task(self, gen) -> Task:
        return Task(self, gen)

    def task_hold(self, gen, *names: str) -> Task:
        return Task(self, gen, tuple(names))

    # ---- input/time helpers ------------------------------------------------------------

    def _wait_until_gen(self, predicate, max_ticks: int, what: str, kind: str = "timeout"):
        start = self.bot.tick
        while not predicate():
            if self.bot.tick - start > max_ticks:
                raise OrderFailed(f"P{self.port} {what} after {max_ticks} ticks", kind)
            yield Intent(ticks=1)

    def _wait_standing_gen(self, max_ticks: int = 300):
        yield from self._wait_until_gen(lambda: self.wrestler.standing, max_ticks,
                                        f"not standing ({self.bot.names.label(self.wrestler.state)})", "timeout")

    def _walk_gen(self, target, tol: float, max_ticks: int, contact: float = 0, avoid_walls: bool = False):
        start, best, best_at = self.bot.tick, math.inf, self.bot.tick
        detour = None
        detour_ticks = 0
        while True:
            tx, tz = target()
            w = self.wrestler
            d = math.dist((w.x, w.z), (tx, tz))
            if d <= tol:
                return
            if d < best - 1:
                best, best_at = d, self.bot.tick
            if not detour_ticks and self.bot.tick - best_at > 20:
                if d <= contact:
                    return
                raise OrderFailed(f"P{self.port} stuck {d:.0f} from ({tx:.0f}, {tz:.0f})", "timeout")
            if self.bot.tick - start > max_ticks:
                raise OrderFailed(f"P{self.port} still {d:.0f} from ({tx:.0f}, {tz:.0f}) after {max_ticks} ticks", "timeout")
            if not w.standing:
                raise OrderFailed(f"P{self.port} interrupted: {self.bot.names.label(w.state)}", "interrupted")
            hold = None
            if avoid_walls and not detour_ticks:
                dx, dz = tx - w.x, tz - w.z
                hit = ai.nearest_segment_along(self.bot, w, dx, dz)
                if hit:
                    n = math.hypot(dx, dz)
                    candidates = []
                    for vx, vz in ((-dz / n, dx / n), (dz / n, -dx / n)):
                        h = ai.nearest_segment_along(self.bot, w, vx * 300.0, vz * 300.0)
                        candidates.append((300.0 if h is None else h[0], vx, vz))
                    _, vx, vz = max(candidates, key=lambda item: item[0])
                    detour = (vx, vz)
                    detour_ticks = 24
                    best_at = self.bot.tick
            if detour_ticks:
                vx, vz = detour
                hold = tuple(game.dpad_toward(vx, vz))
                detour_ticks -= WALK_TICKS
                if detour_ticks <= 0:
                    detour = None
            else:
                hold = tuple(game.dpad_toward(tx - w.x, tz - w.z))
            yield Intent(hold=hold, ticks=WALK_TICKS)

    def walk_gen(self, x: float, z: float, tol: float = 12, max_ticks: int = 450, avoid_walls: bool = False):
        return self._walk_gen(lambda: (float(x), float(z)), tol, max_ticks, avoid_walls=avoid_walls)

    def walk_task(self, x: float, z: float, tol: float = 12, max_ticks: int = 450, avoid_walls: bool = False) -> Task:
        return self.task(self.walk_gen(x, z, tol, max_ticks, avoid_walls))

    def approach_gen(self, distance: float = 65, max_ticks: int = 450):
        return self._walk_gen(lambda: (self.opp.x, self.opp.z), float(distance), max_ticks, contact=CONTACT)

    def approach_task(self, distance: float = 65, max_ticks: int = 450) -> Task:
        return self.task(self.approach_gen(distance, max_ticks))

    def ready_task(self, max_ticks: int = 300) -> Task:
        return self.task(self._wait_standing_gen(max_ticks))

    def wait_task(self, ticks: int) -> Task:
        def gen():
            yield Intent(ticks=max(1, int(ticks)))
        return self.task(gen())

    def press_task(self, buttons: str, ticks: int = TAP_TICKS) -> Task:
        def gen():
            yield Intent(press=tuple(b.strip() for b in buttons.split("+")), ticks=max(1, int(ticks)))
        return self.task(gen())

    # ---- ring transitions --------------------------------------------------------------

    def _push_and_c_up_gen(self, dirs: list[str], into_state: int, max_ticks: int = 120):
        start = self.bot.tick
        while True:
            w = self.wrestler
            if w.walls & 0xF00:
                break
            if self.bot.tick - start > max_ticks:
                raise OrderFailed(f"P{self.port} never reached the wall", "timeout")
            if not w.standing:
                raise OrderFailed(f"P{self.port} interrupted: {self.bot.names.label(w.state)}", "interrupted")
            yield Intent(hold=tuple(dirs), ticks=WALK_TICKS)
        yield Intent(hold=tuple(dirs), ticks=1)
        for _ in range(3):
            yield Intent(hold=tuple(dirs), press=("C Up",), ticks=TAP_TICKS)
            for _ in range(3):
                if self.wrestler.state == into_state:
                    return
                yield Intent(hold=tuple(dirs), ticks=1)
        raise OrderFailed(f"P{self.port} C Up at the wall did nothing ({self.bot.names.label(self.wrestler.state)})", "precondition")

    def _apron_to_floor_gen(self):
        s = game.nearest_side(self.wrestler.x, self.wrestler.z)
        yield from self._push_and_c_up_gen(game.dpad_for_side(s), game.ST_DROP_DOWN)
        yield from self._wait_standing_gen(150)
        if not self.wrestler.on_floor:
            raise OrderFailed(f"P{self.port} off the apron but at {self.wrestler.where}", "precondition")

    def exit_ring_gen(self, side: str = "", to: str = "apron"):
        """Leaves the ring through the ropes, and drops to the floor when to=floor."""
        to = to.lower()
        yield from self._wait_standing_gen()
        w = self.wrestler
        s = side.lower() or game.nearest_side(w.x, w.z)
        if s not in game.SIDES:
            raise OrderFailed(f"no side {s} (left, right, top, bottom)", "precondition")
        if w.in_ring:
            sx, sz = game.SIDES[s]
            along = max(-120.0, min(120.0, w.z if sx else w.x))
            tx, tz = (sx * game.ROPE_REACH, along) if sx else (along, sz * game.ROPE_REACH)
            yield from self._walk_gen(lambda: (tx, tz), 14, 300)
            yield from self._push_and_c_up_gen(game.dpad_for_side(s), game.ST_DROP_DOWN)
            yield from self._wait_standing_gen(150)
            if not self.wrestler.on_apron and not self.wrestler.on_floor:
                raise OrderFailed(f"P{self.port} went through the ropes but is at {self.wrestler.where}", "precondition")
        if to == "floor" and self.wrestler.on_apron:
            yield from self._apron_to_floor_gen()
        want = {"apron": self.wrestler.on_apron, "floor": self.wrestler.on_floor}.get(to)
        if want is None:
            raise OrderFailed(f"to is apron or floor, not {to}", "precondition")
        if not want:
            raise OrderFailed(f"P{self.port} ended at {self.wrestler.where}, not {to}", "precondition")

    def enter_ring_gen(self, side: str = "", stop: str = "ring"):
        """Climbs from the floor to the apron (stop=apron) or into the ring."""
        stop = stop.lower()
        yield from self._wait_standing_gen()
        w = self.wrestler
        s = side.lower() or game.nearest_side(w.x, w.z)
        if s not in game.SIDES:
            raise OrderFailed(f"no side {s} (left, right, top, bottom)", "precondition")
        toward_ring = game.dpad_for_side({"left": "right", "right": "left", "top": "bottom", "bottom": "top"}[s])
        if w.on_floor:
            sx, sz = game.SIDES[s]
            along = max(-150.0, min(150.0, w.z if sx else w.x))
            tx, tz = (sx * 300.0, along) if sx else (along, sz * 300.0)
            yield from self._walk_gen(lambda: (tx, tz), 20, 450)
            yield from self._push_and_c_up_gen(toward_ring, game.ST_CLIMB_ONTO)
            yield from self._wait_standing_gen(150)
            if not self.wrestler.on_apron:
                raise OrderFailed(f"P{self.port} climbed but is at {self.wrestler.where}", "precondition")
        if stop == "apron":
            return
        if self.wrestler.on_apron:
            yield from self._push_and_c_up_gen(toward_ring, game.ST_CLIMB_ONTO)
            yield from self._wait_standing_gen(150)
        if not self.wrestler.in_ring:
            raise OrderFailed(f"P{self.port} ended at {self.wrestler.where}, not ring", "precondition")

    # ---- goals -------------------------------------------------------------------------

    def _climb_onto_gen(self, x: float, z: float, max_ticks: int = 300):
        if not self.wrestler.on_floor:
            raise OrderFailed(f"P{self.port} must be on the floor to climb ({self.wrestler.where})", "precondition")
        w = self.wrestler
        vx, vz = w.x - x, w.z - z
        n = math.hypot(vx, vz)
        if n == 0:
            vx, vz, n = 0, 1, 1
        approach = (x + vx / n * 96, z + vz / n * 96)
        yield from self._walk_gen(lambda: approach, 12, max_ticks)
        dirs = game.dpad_toward(x - self.wrestler.x, z - self.wrestler.z)
        yield Intent(hold=tuple(dirs), ticks=30)
        yield Intent(hold=tuple(dirs), press=("C Up",), ticks=4)
        yield from self._wait_standing_gen(150)
        if not self.wrestler.on_raised:
            raise OrderFailed(f"P{self.port} could not climb onto the raised place (at {self.wrestler.where})", "precondition")

    def go_to_gen(self, x: float, z: float, place: str | None = None, allow=(), tol: float = 12,
                  max_ticks: int = 1200, avoid_walls: bool = True):
        """Walks to (x, z), taking ring/apron/floor/raised transitions from `allow`.

        allow may contain: leave_ring (ring -> apron -> floor), enter_ring
        (floor -> apron -> ring), climb (floor -> raised place). The target place is
        inferred from the point when not given; use place="raised"/"table" for a table top.
        avoid_walls uses the AI's wall probe to detour around arena walls; it is on by default.
        """
        allowed = _allow_set(allow)
        target_place = (place or game.place_of_point(x, z)).lower()
        if target_place == "table":
            target_place = "raised"
        if target_place not in ("ring", "apron", "floor", "raised"):
            raise OrderFailed(f"no target place {target_place!r}", "precondition")
        self.bot.mark(f"P{self.port} go_to {x:g},{z:g} {target_place}"
                      + (f" allow={','.join(sorted(allowed))}" if allowed else ""))
        start = self.bot.tick
        while True:
            if self.bot.tick - start > max_ticks:
                raise OrderFailed(f"P{self.port} go_to {target_place} took over {max_ticks} ticks", "timeout")
            cur = self.wrestler.region
            if cur == target_place:
                break
            if cur == "ring" and target_place in ("apron", "floor", "raised"):
                if "leave_ring" not in allowed:
                    raise OrderFailed(f"P{self.port} would have to leave the ring (allow leave_ring)", "precondition")
                side = game.nearest_side(x, z)
                yield from self.exit_ring_gen(side, "apron" if target_place == "apron" else "floor")
            elif cur == "apron" and target_place == "floor":
                if "leave_ring" not in allowed:
                    raise OrderFailed(f"P{self.port} would have to drop to the floor (allow leave_ring)", "precondition")
                yield from self._apron_to_floor_gen()
            elif cur == "apron" and target_place == "raised":
                if "leave_ring" not in allowed:
                    raise OrderFailed(f"P{self.port} would have to drop to the floor (allow leave_ring)", "precondition")
                yield from self._apron_to_floor_gen()
            elif cur in ("floor", "apron") and target_place == "ring":
                if "enter_ring" not in allowed:
                    raise OrderFailed(f"P{self.port} would have to enter the ring (allow enter_ring)", "precondition")
                side = game.nearest_side(x, z)
                yield from self.enter_ring_gen(side, "ring")
            elif cur == "floor" and target_place == "apron":
                if "enter_ring" not in allowed:
                    raise OrderFailed(f"P{self.port} would have to climb to the apron (allow enter_ring)", "precondition")
                side = game.nearest_side(x, z)
                yield from self.enter_ring_gen(side, "apron")
            elif cur == "floor" and target_place == "raised":
                if "climb" not in allowed:
                    raise OrderFailed(f"P{self.port} would have to climb onto the raised place (allow climb)", "precondition")
                yield from self._climb_onto_gen(x, z, max_ticks=300)
            else:
                raise OrderFailed(f"P{self.port} cannot get from {cur} to {target_place} with allow={sorted(allowed)}", "precondition")
        if target_place in ("ring", "apron", "floor"):
            yield from self._walk_gen(lambda: (float(x), float(z)), float(tol),
                                      max(60, max_ticks - (self.bot.tick - start)), avoid_walls=avoid_walls)

    def go_to(self, x: float, z: float, place: str | None = None, allow=(), tol: float = 12,
              max_ticks: int = 1200, avoid_walls: bool = True) -> Task:
        return self.task(self.go_to_gen(x, z, place, allow, tol, max_ticks, avoid_walls))

    def _dist_to(self, x: float, z: float) -> float:
        w = self.wrestler
        return math.hypot(w.x - x, w.z - z)

    # ---- simple mechanics --------------------------------------------------------------

    def strike_gen(self, kind: str = "weak", direction: str = "", approach: float = 0,
                   need_hit: bool = True):
        kind = kind.lower()
        if kind not in ("weak", "strong"):
            raise OrderFailed("kind is weak or strong", "precondition")
        dirs = [d.strip().upper() for d in direction.split("+") if d.strip()]
        self.bot.mark(f"P{self.port} strike {kind}")
        if approach > 0:
            yield from self.approach_gen(approach, 300)
        yield from self._wait_standing_gen(120)
        before = self.opp.health
        yield Intent(hold=tuple(dirs), press=("B",), ticks=HOLD_TICKS if kind == "strong" else TAP_TICKS)
        hit = False
        start = self.bot.tick
        while self.bot.tick - start <= 45:
            if self.opp.health < before:
                hit = True
                break
            yield Intent(ticks=1)
        yield from self._wait_standing_gen(120)
        if need_hit and not hit:
            raise OrderFailed(f"strike {kind} missed", "missed")

    def strike(self, kind: str = "weak", direction: str = "", approach: float = 0,
               need_hit: bool = True) -> Task:
        return self.task(self.strike_gen(kind, direction, approach, need_hit))

    def _go_behind_gen(self):
        if self.wrestler.grapple_flags & game.GRAPPLE_REAR:
            return
        yield Intent(press=("L",), ticks=TAP_TICKS)
        start = self.bot.tick
        while not (self.wrestler.state == game.ST_LOCKUP_ATTACKER and self.wrestler.grapple_flags & game.GRAPPLE_REAR
                   and self.wrestler.step == 2):
            if self.wrestler.state != game.ST_LOCKUP_ATTACKER:
                raise OrderFailed("the lock-up ended going behind", "precondition")
            if self.bot.tick - start > 60:
                raise OrderFailed("never got behind", "timeout")
            yield Intent(ticks=1)

    def grapple_move_gen(self, button: str = "A", direction: str = "none", kind: str = "weak",
                         side: str = "front", approach: float = 60):
        button = button.upper()
        d = direction.lower()
        dirs = {"none": [], "": [], "side": ["LEFT"], "left": ["LEFT"], "right": ["RIGHT"],
                "up": ["UP"], "down": ["DOWN"]}.get(d)
        if button not in ("A", "B", "LIFT", "CARRY") or dirs is None:
            raise OrderFailed("button is A, B, LIFT or CARRY; direction none, side, up or down", "precondition")
        rear = side.lower() == "rear" or button in ("LIFT", "CARRY")
        self.bot.mark(f"P{self.port} grapple_move {button} {d or 'none'}"
                      + (" rear" if rear else ""))
        yield from self._wait_standing_gen(120)
        if self.wrestler.state != game.ST_LOCKUP_ATTACKER:
            yield from self._wait_until_gen(
                lambda: self.opp.state in (game.ST_STANDING, game.ST_LOCKUP_DEFENDER),
                200, "waited for the opponent to stand", "precondition")
            if self._dist_to(self.opp.x, self.opp.z) > approach:
                yield from self._walk_gen(lambda: (self.opp.x, self.opp.z), approach, 300, contact=CONTACT)
            yield Intent(press=("A",), ticks=HOLD_TICKS if kind.lower() == "strong" else TAP_TICKS)
            yield from self._wait_until_gen(
                lambda: self.wrestler.state == game.ST_LOCKUP_ATTACKER, 30,
                f"no lock-up ({self.bot.names.label(self.wrestler.state)})", "precondition")
        yield from self._wait_until_gen(
            lambda: self.wrestler.state != game.ST_LOCKUP_ATTACKER or self.wrestler.step == 2,
            40, "the lock-up never took input", "precondition")
        if self.wrestler.state != game.ST_LOCKUP_ATTACKER:
            raise OrderFailed("the lock-up ended", "precondition")
        if rear:
            yield from self._go_behind_gen()
        if button in ("LIFT", "CARRY"):
            want = game.ST_REAR_LIFT if button == "LIFT" else game.ST_CARRY
            yield Intent(press=("C Down" if button == "LIFT" else "C Up",), ticks=TAP_TICKS)
            yield from self._wait_until_gen(lambda: self.wrestler.state == want, 10,
                                            f"no {button.lower()}", "precondition")
            start = self.bot.tick
            while self.wrestler.state in (game.ST_REAR_LIFT, game.ST_CARRY) and self.bot.tick - start < 400:
                yield Intent(ticks=3)
            yield from self._wait_standing_gen(200)
            return
        yield Intent(hold=tuple(dirs), press=(button,), ticks=TAP_TICKS)
        yield from self._wait_until_gen(
            lambda: self.wrestler.state in (game.ST_MOVE_ATTACKER, game.ST_MOVE_DEFENDER), 10,
            f"no move started ({self.bot.names.label(self.wrestler.state)})", "precondition")
        if self.wrestler.state == game.ST_MOVE_DEFENDER:
            raise OrderFailed("reversed: the opponent did its move instead", "reversed")
        busy = {game.ST_MOVE_ATTACKER, game.ST_FOLLOW_UP_ATTACKER, game.ST_CHAIN_ATTACKER,
                game.ST_MOVE_DEFENDER, game.ST_GROUND_HOLD}
        start = self.bot.tick
        while self.wrestler.state in busy and self.bot.tick - start < 400:
            yield Intent(ticks=1)
        if self.wrestler.state == game.ST_MOVE_DEFENDER:
            raise OrderFailed("reversed partway through", "reversed")
        start = self.bot.tick
        while self.opp.state not in (game.ST_LYING, game.ST_STANDING) and self.bot.tick - start < 90:
            yield Intent(ticks=1)

    def grapple_move(self, button: str = "A", direction: str = "none", kind: str = "weak",
                     side: str = "front", approach: float = 60) -> Task:
        return self.task(self.grapple_move_gen(button, direction, kind, side, approach))

    def _lockup_ready_gen(self):
        yield from self._wait_until_gen(
            lambda: self.wrestler.state != game.ST_LOCKUP_ATTACKER or self.wrestler.step == 2,
            40, "the lock-up never took input", "precondition")
        if self.wrestler.state != game.ST_LOCKUP_ATTACKER:
            raise OrderFailed("the lock-up ended", "precondition")

    def _runner_follow_gen(self, follow: str, trigger: float):
        yield from self._wait_standing_gen(200)
        yield from self._wait_until_gen(
            lambda: self.opp.state in (game.ST_ROPE_REBOUND, game.ST_RUNNING), 120,
            "the runner never came back", "timeout")
        start, last = self.bot.tick, math.inf
        while True:
            dd = self._dist_to(self.opp.x, self.opp.z)
            if dd <= trigger and dd < last:
                break
            if self.opp.state not in (game.ST_ROPE_REBOUND, game.ST_RUNNING, game.ST_WHIP_RUNNER):
                raise OrderFailed("the runner stopped", "interrupted")
            if self.bot.tick - start > 120:
                raise OrderFailed("the runner never came close", "timeout")
            last = dd
            yield Intent(ticks=1)
        before = self.opp.health
        if follow == "grapple":
            yield Intent(press=("A",), ticks=TAP_TICKS)
            yield from self._wait_until_gen(lambda: self.wrestler.state != game.ST_STANDING, 10,
                                            "the grapple never started", "missed")
            yield from self._wait_until_gen(
                lambda: self.opp.state not in (game.ST_ROPE_REBOUND, game.ST_RUNNING), 30,
                "the grapple missed", "missed")
            if self.opp.state in (game.ST_ROPE_REBOUND, game.ST_RUNNING, game.ST_STANDING):
                raise OrderFailed("the grapple missed", "missed")
            return
        yield Intent(press=("B",), ticks=HOLD_TICKS if follow == "strong" else TAP_TICKS)
        hit = False
        start = self.bot.tick
        while self.bot.tick - start <= 45:
            if self.opp.health < before:
                hit = True
                break
            yield Intent(ticks=1)
        yield from self._wait_standing_gen(120)
        if not hit:
            raise OrderFailed("the follow-up missed", "missed")

    def whip_gen(self, direction: str = "", follow: str = "none", trigger: float = 120):
        follow = follow.lower()
        if follow not in ("none", "strike", "strong", "grapple"):
            raise OrderFailed("follow is none, strike, strong or grapple", "precondition")
        d = direction.strip()
        dirs = game.dpad_for_side(d.lower()) if d.lower() in game.SIDES else [
            x.strip().upper() for x in d.split("+") if x.strip()]
        self.bot.mark(f"P{self.port} whip {d or 'ahead'} {follow}")
        if self.wrestler.state != game.ST_LOCKUP_ATTACKER:
            yield from self._wait_standing_gen(120)
            yield from self._wait_until_gen(
                lambda: self.opp.state in (game.ST_STANDING, game.ST_LOCKUP_DEFENDER), 200,
                "waited for the opponent to stand", "precondition")
            if self._dist_to(self.opp.x, self.opp.z) > 60:
                yield from self._walk_gen(lambda: (self.opp.x, self.opp.z), 60, 300, contact=CONTACT)
            yield Intent(press=("A",), ticks=TAP_TICKS)
            yield from self._wait_until_gen(lambda: self.wrestler.state == game.ST_LOCKUP_ATTACKER, 30,
                                            "no lock-up", "precondition")
        yield from self._lockup_ready_gen()
        yield Intent(hold=tuple(dirs), press=("C Down",), ticks=TAP_TICKS)
        yield from self._wait_until_gen(lambda: self.opp.state == game.ST_WHIP_RUNNER, 10,
                                        "no whip", "precondition")
        if follow == "none":
            yield from self._wait_standing_gen(200)
            yield from self._wait_until_gen(lambda: self.opp.state != game.ST_WHIP_RUNNER, 60,
                                            "the runner never left", "timeout")
            return
        yield from self._runner_follow_gen(follow, trigger)

    def whip(self, direction: str = "", follow: str = "none", trigger: float = 120) -> Task:
        return self.task(self.whip_gen(direction, follow, trigger))

    def climb_gen(self, corner: str = ""):
        c = corner.lower() or game.nearest_corner(self.wrestler.x, self.wrestler.z)
        if c not in game.CORNERS:
            raise OrderFailed(f"no corner {c}", "precondition")
        self.bot.mark(f"P{self.port} climb {c}")
        yield from self._wait_standing_gen(120)
        sx, sz = game.CORNERS[c]
        cx, cz = game.corner_point(c)
        yield from self._walk_gen(lambda: (cx - sx * 40, cz - sz * 40), 12, 450)
        dirs = game.dpad_toward(sx, sz)
        yield Intent(hold=tuple(dirs), ticks=3)
        ok = False
        for _ in range(3):
            yield Intent(hold=tuple(dirs), press=("C Down",), ticks=TAP_TICKS)
            start = self.bot.tick
            while self.wrestler.state != game.ST_TURNBUCKLE and self.bot.tick - start < 4:
                yield Intent(hold=tuple(dirs), ticks=1)
            if self.wrestler.state == game.ST_TURNBUCKLE:
                ok = True
                break
            if not self.wrestler.standing:
                break
        if not ok:
            raise OrderFailed(f"didn't climb ({self.bot.names.label(self.wrestler.state)})", "precondition")
        start = self.bot.tick
        while not (self.wrestler.state == game.ST_TURNBUCKLE and self.wrestler.step == 3):
            if self.wrestler.state != game.ST_TURNBUCKLE:
                raise OrderFailed("not on the turnbuckle", "precondition")
            if self.bot.tick - start > 120:
                raise OrderFailed("started climbing but not perched", "timeout")
            yield Intent(hold=("A",), ticks=1)
        yield Intent(hold=("A",), ticks=1)

    def climb(self, corner: str = "") -> Task:
        return self.task_hold(self.climb_gen(corner), "A")

    def crowd_weapon_gen(self, side: str = "right", walk_ticks: int = 60):
        if side.lower() not in game.SIDES:
            raise OrderFailed(f"no side {side}", "precondition")
        dirs = game.dpad_for_side(side.lower())
        self.bot.mark(f"P{self.port} crowd_weapon {side}")
        yield from self._wait_standing_gen(120)
        yield Intent(hold=tuple(dirs), ticks=int(walk_ticks))
        yield Intent(hold=tuple(dirs), press=("C Left",), ticks=4)
        yield Intent(ticks=10)
        yield from self._wait_until_gen(
            lambda: self.wrestler.state == game.ST_STANDING and (self.wrestler.weapon_flags & 1),
            200, "the weapon was not handed over", "timeout")

    def crowd_weapon(self, side: str = "right", walk_ticks: int = 60) -> Task:
        return self.task(self.crowd_weapon_gen(side, walk_ticks))

    def cpu_toggle_gen(self, on: bool = True):
        self.bot.mark(f"P{self.port} cpu_toggle {'on' if on else 'off'}")
        self.bot.enable_cpu_toggle()
        yield Intent(press=("Z", "C Up"), ticks=3)
        yield Intent(ticks=20)
        if bool(self.wrestler.role_flags & 8) != bool(on):
            raise OrderFailed(f"P{self.port} did not become {'CPU' if on else 'human'}", "precondition")

    def cpu_toggle(self, on: bool = True) -> Task:
        return self.task(self.cpu_toggle_gen(on))


class Bot:
    def __init__(self, dj: Dj, port: int = 1, slot: int | None = None, slots=(0, 1, 2, 3)):
        self.dj = dj
        self.port = port
        self.slot = port - 1 if slot is None else slot
        self.slots = tuple(slots)
        self.names = game.StateNames()
        self.watch = game.watch_for(self.slots)
        self.session: str | None = None
        self.draft: str | None = None
        self.frame = 0
        self.tick = 0
        self.w: dict[int, Wrestler] = {}
        self.held: dict[int, set[str]] = {}
        self.port_slots: dict[int, int] = {p: p - 1 for p in range(1, 5)}
        self.port_slots[self.port] = self.slot
        self.events: list[tuple[int, str]] = []
        self.poked = False
        self.proof: str | None = None
        self.proof_frame: int | None = None

    def use_port(self, port: int, slot: int | None = None) -> None:
        self.release_port(self.port)
        self.port = int(port)
        self.slot = self.port - 1 if slot is None else int(slot)
        self.port_slots[self.port] = self.slot

    def player(self, port: int, slot: int | None = None) -> Player:
        return Player(self, port, slot)

    def players(self, *ports: int) -> list[Player]:
        return [self.player(p) for p in (ports or (1, 2))]

    def open(self, from_: str, frame: int | None = None, title: str | None = None) -> dict:
        r = self.dj.call("open_session", **{"from": from_, "frame": frame, "title": title})
        self.session, self.draft = r["session"], r["draft"]
        self.frame = r["frame"]
        self.tick = 0
        self.held = {}
        self.events = []
        self.poked = False
        self.read()
        return r

    def close(self, keep: bool) -> dict:
        return self.dj.call("close_session", session=self.session, keep=keep)

    def _update(self, r: dict) -> dict:
        if "frame" in r:
            self.frame = r["frame"]
        self.tick += r.get("ticks_run", 0) or 0
        if "values" in r:
            if self.proof and self.proof_frame is None and r["values"].get("_proof"):
                self.proof_frame = self.frame
            self.w = game.parse_watch(r["values"], self.slots)
        return r

    def call(self, tool: str, extra_watch: dict | None = None, **args) -> dict:
        watch = {**self.watch, **extra_watch} if extra_watch else self.watch
        if self.proof and self.proof_frame is None:
            watch = {**watch, "_proof": self.proof}
        try:
            r = self.dj.call(tool, session=self.session, watch=watch, **args)
        except DjError as e:
            if "[tick]" in str(e):
                raise DjError("the project needs a [tick] section (match_tick at RDRAM:0x114514)") from e
            raise
        return self._update(r)

    def read(self) -> dict:
        return self.call("values")

    @property
    def me(self) -> Wrestler:
        return self.w[self.slot]

    @property
    def opp(self) -> Wrestler:
        o = self.me.opponent
        return self.w[o if o in self.w else (1 - self.slot if self.slot < 2 else 0)]

    def observe(self, exprs: dict[str, str]) -> dict:
        r = self.call("values", extra_watch=exprs)
        return {k: r["values"][k] for k in exprs}

    def poke(self, addr: int, data, region: str = "RAM") -> None:
        """Writes RAM directly, recording decomp-dj's [WRITE] line and marking the draft poked."""
        self.call("poke", region=region, addr=int(addr), bytes=list(data))
        self.poked = True

    def enable_cpu_toggle(self) -> None:
        """Writes the CPU-toggle unlock that the CPU-manual switch needs."""
        if self.observe({"unlock": CPU_UNLOCK_EXPR})["unlock"] != 1:
            self.poke(CPU_UNLOCK_ADDR, [1])
        if self.observe({"unlock": CPU_UNLOCK_EXPR})["unlock"] != 1:
            raise OrderFailed("the CPU-toggle unlock write didn't take", "precondition")

    def set_cpu(self, ports=(1, 2), on: bool = True) -> Outcome:
        """Unlocks the CPU toggle and toggles these ports to the CPU (or back)."""
        self.enable_cpu_toggle()
        tasks = [self.player(p).cpu_toggle(on=on) for p in ports]
        return self.run_together(*tasks)

    def watch_for_proof(self, cond: str | None) -> None:
        """Notes in proof_frame the first frame at which this dj condition holds."""
        self.proof, self.proof_frame = cond, None

    def _holds(self, cond: str) -> bool:
        return bool(self.call("values", extra_watch={"_c": cond})["values"]["_c"])

    def mark(self, text: str) -> None:
        self.events.append((self.frame, text))

    def btn(self, name: str, port: int | None = None) -> str:
        p = self.port if port is None else int(port)
        return name if p == 1 else f"P{p} {name}"

    def hold_on(self, port: int, *names: str) -> None:
        port = int(port)
        held = self.held.setdefault(port, set())
        new = [n for n in names if n not in held]
        if new:
            self.call("hold", buttons=[self.btn(n, port) for n in new])
            held.update(new)

    def release_on(self, port: int, *names: str) -> None:
        port = int(port)
        held = self.held.get(port)
        if not held:
            return
        gone = [n for n in names if n in held]
        if gone:
            self.call("release", buttons=[self.btn(n, port) for n in gone])
            held.difference_update(gone)
            if not held:
                self.held.pop(port, None)

    def release_port(self, port: int) -> None:
        names = tuple(self.held.get(int(port), ()))
        if names:
            self.release_on(port, *names)

    def release_all(self) -> None:
        for port in list(self.held):
            self.release_port(port)

    def set_held_on(self, port: int, names) -> None:
        port, desired = int(port), set(names)
        held = set(self.held.get(port, ()))
        self.release_on(port, *[n for n in held if n not in desired])
        self.hold_on(port, *[n for n in desired if n not in held])

    def set_dpad_on(self, port: int, dirs: list[str]) -> None:
        held = self.held.get(int(port), set())
        self.release_on(port, *[d for d in DPAD if d in held and d not in dirs])
        self.hold_on(port, *dirs)

    def run(self, ticks: int, press: list[str] | None = None, port: int | None = None) -> dict:
        ticks = max(1, int(ticks))
        target = self.port if port is None else int(port)
        return self.call("step", until=f"tick >= {ticks}", max_frames=ticks * FRAMES_PER_TICK_MAX + 8,
                         press=[self.btn(p, target) for p in press or []] or None)

    def run_together(self, *tasks: Task) -> Outcome:
        start_frame, start_tick = self.frame, self.tick
        owners: dict[int, Task] = {}
        for task in tasks:
            if task.player.bot is not self:
                raise ValueError("task belongs to another bot")
            if task.player.port in owners:
                raise ValueError(f"two tasks for port {task.player.port}")
            owners[task.player.port] = task
        state: dict[int, list | None] = {p: None for p in owners}
        try:
            while owners:
                for port, task in list(owners.items()):
                    if state.get(port) is not None:
                        continue
                    try:
                        intent = next(task.gen)
                    except StopIteration:
                        self.set_held_on(port, task.hold_after)
                        owners.pop(port, None)
                        state.pop(port, None)
                        continue
                    if not isinstance(intent, Intent):
                        raise TypeError(f"task for P{port} yielded {type(intent).__name__}, not Intent")
                    if intent.ticks < 1:
                        raise ValueError(f"task for P{port} yielded ticks={intent.ticks}")
                    self.set_held_on(port, set(intent.hold) | set(intent.press))
                    state[port] = [intent, intent.ticks]
                if not owners:
                    break
                ticks = min(state[p][1] for p in owners)
                self.run(ticks)
                for port in list(owners):
                    state[port][1] -= ticks
                    if state[port][1] == 0:
                        state[port] = None
            return Outcome("together", True, start_frame=start_frame, end_frame=self.frame,
                           start_tick=start_tick, end_tick=self.tick)
        finally:
            for port in owners:
                self.set_held_on(port, ())

    def status(self) -> dict:
        me, op = self.me, self.opp
        return {
            "frame": self.frame,
            "tick": self.tick,
            "port": self.port,
            "me": me.summary(self.names),
            "opponent": op.summary(self.names),
            "wrestlers": [self.w[s].summary(self.names) for s in self.slots if s in self.w and self.w[s].present],
            "distance": round(math.dist((me.x, me.z), (op.x, op.z)), 1),
        }
