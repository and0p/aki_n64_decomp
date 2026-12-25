"""WWF No Mercy state, names and geometry that the bot needs.

Addresses are the USA Rev 1 addresses used by the decomp; a dj expression reads
RDRAM at the KSEG0 address minus 0x80000000.
"""
from __future__ import annotations

import math
import tomllib
from dataclasses import dataclass
from pathlib import Path

WRESTLERS = 0x159990
WRESTLER_SIZE = 0x358

# Wrestler fields the bot watches (offset in struct Wrestler, dj typed read).
FIELDS: dict[str, tuple[int, str]] = {
    "opponent": (0x08, "s32"),
    "partner": (0x0C, "s32"),
    "ring_zone": (0x60, "s32"),
    "state": (0x14, "s32"),
    "step": (0x18, "s32"),
    "prev_state": (0x1C, "s32"),
    "grapple_flags": (0x78, "u32"),  # 0x04 strong, 0x80 behind, 0x100 corner lock-up
    "action_flags": (0x80, "u16"),  # 0x08 lying
    "run_flags": (0x86, "u16"),
    "pose_flags": (0x8A, "u16"),  # 0x01 face down
    "misc_flags": (0x8C, "u16"),
    "location": (0x82, "u16"),
    "walls": (0x98, "u16"),
    "roster_id": (0xA0, "s16"),
    "health": (0xAA, "s16"),
    "spirit": (0xAE, "s16"),
    "spirit_timer": (0xB0, "s16"),
    "escape": (0xB4, "s16"),
    "role_flags": (0xE9, "u8"),
    "meter_flags": (0xEE, "u8"),  # 0x02 SPECIAL
    "weapon_flags": (0xEF, "u8"),  # 0x01 holding a weapon
    "act_flags": (0xF4, "u8"),
    "x": (0xFC, "f32"),
    "y": (0x100, "f32"),
    "z": (0x104, "f32"),
    "facing": (0x10C, "s32"),
    "cx": (0x120, "f32"),
    "cy": (0x124, "f32"),
    "cz": (0x128, "f32"),
    "opp_distance": (0x2B8, "f32"),
    "leg_condition": (0x2D0, "f32"),
    "attrs": (0x2E4, "u32"),
    "move_num": (0x308, "s16"),
    "hit_move_num": (0x318, "s16"),
}

LOC_RING = 0x01
LOC_APRON = 0x02
LOC_FLOOR = 0x04
LOC_PLACE = 0x3C0  # the raised places (tables, steps)
LOC_ON_TOP = 0x20  # part of the raised-place bits
LOC_TURNBUCKLE = 0x800
LOC_BETWEEN = 0x1000

# Wrestler states the bot acts on.
ST_STANDING = 0x01
ST_RUNNING = 0x03
ST_ROPE_REBOUND = 0x04
ST_WHIP_RUNNER = 0x0C
ST_STRIKE = 0x22
ST_STRONG_STRIKE = 0x23
ST_KNOCKED_DOWN = 0x2D
ST_LYING = 0x31
ST_CORNER_SLUMP = 0x18
ST_HUNG_UPSIDE_DOWN = 0x34
ST_CORNER_FLIP = 0x3E
ST_TURNBUCKLE = 0x0A
ST_DROP_DOWN = 0x6E
ST_CLIMB_ONTO = 0x6F
ST_REAR_LIFT = 0x7F
ST_CARRY = 0x81
ST_GROUND_HOLD = 0x48
ST_GROUND_HELD = 0x49
ST_LOCKUP_ATTACKER = 0x51
ST_LOCKUP_DEFENDER = 0x52
ST_MOVE_ATTACKER = 0x55
ST_MOVE_DEFENDER = 0x56
ST_FOLLOW_UP_ATTACKER = 0x59
ST_CHAIN_ATTACKER = 0x5D
ST_GRAPPLE_ATTEMPT = 0x50
ST_ESCAPABLE = (0x45, 0x4B, 0x49, 0x47)

GRAPPLE_STRONG, GRAPPLE_REAR, GRAPPLE_CORNER = 0x04, 0x80, 0x100

RING_HALF = 230.0
ROPE_REACH = 196.0
APRON_LINE = 265.0
DOWNED_REACH = 110.0
STICK = "ANALOG LEFT Y"

DPAD_VECTORS: dict[str, tuple[int, int]] = {
    "RIGHT": (1, 0),
    "LEFT": (-1, 0),
    "UP": (0, 1),
    "DOWN": (0, -1),
}
SIDES: dict[str, tuple[int, int]] = {
    "right": (1, 0),
    "left": (-1, 0),
    "top": (0, 1),
    "bottom": (0, -1),
}
CORNERS: dict[str, tuple[int, int]] = {
    "top-right": (1, 1),
    "bottom-right": (1, -1),
    "bottom-left": (-1, -1),
    "top-left": (-1, 1),
}


def field_expr(slot: int, field: str) -> str:
    off, kind = FIELDS[field]
    return f"{kind}(RAM:{WRESTLERS + slot * WRESTLER_SIZE + off:#x})"


def watch_for(slots) -> dict[str, str]:
    return {f"{s}.{f}": field_expr(s, f) for s in slots for f in FIELDS}


def parse_watch(values: dict, slots) -> dict[int, "Wrestler"]:
    return {s: Wrestler(index=s, **{f: values[f"{s}.{f}"] for f in FIELDS}) for s in slots}


@dataclass
class Wrestler:
    index: int
    opponent: int
    partner: int
    ring_zone: int
    state: int
    step: int
    prev_state: int
    grapple_flags: int
    action_flags: int
    run_flags: int
    pose_flags: int
    misc_flags: int
    location: int
    walls: int
    roster_id: int
    health: int
    spirit: int
    spirit_timer: int
    escape: int
    role_flags: int
    meter_flags: int
    weapon_flags: int
    act_flags: int
    x: float
    y: float
    z: float
    facing: int
    cx: float
    cy: float
    cz: float
    opp_distance: float
    leg_condition: float
    attrs: int
    move_num: int
    hit_move_num: int

    @property
    def present(self) -> bool:
        return self.roster_id >= 0

    @property
    def in_ring(self) -> bool:
        return bool(self.location & LOC_RING) and not self.location & LOC_BETWEEN

    @property
    def on_apron(self) -> bool:
        return bool(self.location & LOC_APRON) and not self.location & LOC_BETWEEN

    @property
    def on_floor(self) -> bool:
        return bool(self.location & LOC_FLOOR) and not self.location & (LOC_BETWEEN | LOC_PLACE)

    @property
    def on_raised(self) -> bool:
        return bool(self.location & LOC_PLACE) and not self.location & LOC_BETWEEN

    @property
    def standing(self) -> bool:
        return self.state == ST_STANDING

    @property
    def lying(self) -> bool:
        return bool(self.action_flags & 0x08)

    @property
    def region(self) -> str:
        if self.in_ring:
            return "ring"
        if self.on_apron:
            return "apron"
        if self.on_raised:
            return "raised"
        if self.on_floor:
            return "floor"
        return "other"

    @property
    def where(self) -> str:
        if self.location & LOC_BETWEEN:
            return "between"
        if self.location & LOC_PLACE:
            return f"place {self.location:#x}"
        return self.region

    def summary(self, names: "StateNames") -> dict:
        return {
            "slot": self.index,
            "state": names.label(self.state),
            "step": self.step,
            "where": self.where,
            "pos": [round(self.x, 1), round(self.z, 1)],
            "health": self.health,
            "spirit": self.spirit,
        }


class StateNames:
    def __init__(self, path: Path | None = None):
        path = path or Path(__file__).resolve().parents[4] / "games" / "nomercy" / "symbols" / "state_enum.toml"
        self.names: dict[int, str] = {}
        if path.exists():
            with open(path, "rb") as f:
                data = tomllib.load(f)
            self.names = {int(k, 16): v for k, v in data.get("states", {}).items()}
        self.by_name = {v: k for k, v in self.names.items()}

    def label(self, state: int) -> str:
        n = self.names.get(state)
        return f"{n} ({state:#04x})" if n else f"{state:#04x}"


# ---- places and movement ---------------------------------------------------------------

def place_of_point(x: float, z: float) -> str:
    """The place a target point most likely means when no place is named."""
    if abs(x) <= RING_HALF - 30 and abs(z) <= RING_HALF - 30:
        return "ring"
    if (abs(abs(x) - APRON_LINE) <= 25 and abs(z) <= 150) or (abs(abs(z) - APRON_LINE) <= 25 and abs(x) <= 150):
        return "apron"
    return "floor"


def corner_point(name: str) -> tuple[float, float]:
    sx, sz = CORNERS[name]
    return sx * RING_HALF, sz * RING_HALF


def nearest_corner(x: float, z: float) -> str:
    return min(CORNERS, key=lambda c: math.dist((x, z), corner_point(c)))


def dpad_for_z(sign: int) -> str:
    return "DOWN" if DPAD_VECTORS["DOWN"][1] == sign else "UP"


def dpad_toward(dx: float, dz: float, dead: float = 0.38) -> list[str]:
    n = math.hypot(dx, dz)
    if n == 0:
        return []
    ux, uz = dx / n, dz / n
    out = []
    if ux > dead:
        out.append("RIGHT")
    elif ux < -dead:
        out.append("LEFT")
    if uz > dead:
        out.append(dpad_for_z(1))
    elif uz < -dead:
        out.append(dpad_for_z(-1))
    return out


def dpad_for_side(side: str) -> list[str]:
    sx, sz = SIDES[side]
    return dpad_toward(sx, sz)


def nearest_side(x: float, z: float) -> str:
    return max(SIDES, key=lambda s: SIDES[s][0] * x + SIDES[s][1] * z)


def corner_dpad(name: str) -> list[str]:
    sx, sz = CORNERS[name]
    return [dpad_for_z(sz), "RIGHT" if sx > 0 else "LEFT"]
