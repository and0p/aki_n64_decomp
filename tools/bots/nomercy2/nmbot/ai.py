"""Deterministic parts of No Mercy's CPU AI, reimplemented for the bot.

Geometry, side/line-up targets, the wall probe and situation/where classification come from
nm_ai.cpp / nm_bounds.cpp. The RNG-driven perception and choice code is deliberately not here.
"""
from __future__ import annotations

import math

from . import game

# ---- small vector helpers -------------------------------------------------------------|

def _len3(v):
    return math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])


def _sub(a, b):
    # The game's vec_sub(a, b, out) is b - a.
    return (b[0] - a[0], b[1] - a[1], b[2] - a[2])


def _dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def _cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _cross_len(a, b):
    return _len3(_cross(a, b)) * 0.01


def angle_to_xz(ax: float, az: float, bx: float, bz: float) -> int:
    return round(math.atan2(bx - ax, bz - az) * 2048 / math.pi) % 4096


def angle_diff(a: int, b: int) -> int:
    d = (a - b + 2048) % 4096 - 2048
    return d


def dir8_to(a, b) -> int:
    """The AI's 0-7 direction from a point to b."""
    ang = angle_to_xz(a[0], a[1], b[0], b[1])
    return ((ang + 4352) // 512) & 7


DIR8_BUTTONS = (
    ("UP",), ("UP", "RIGHT"), ("RIGHT",), ("DOWN", "RIGHT"),
    ("DOWN",), ("DOWN", "LEFT"), ("LEFT",), ("UP", "LEFT"),
)


def dir8_buttons(d: int):
    return DIR8_BUTTONS[d & 7]


# ---- ring sides and walk speed ---------------------------------------------------------|

SIDE_NAMES = ("top", "right", "bottom", "left")  # ring_side Far / Right / Near / Left
SIDE_NUMBERS = {name: i for i, name in enumerate(SIDE_NAMES)}
SIDE_IN_ANGLES = (2048, -1024, 0, 1024)


def side_distance(side: int, point) -> float:
    x, z = point[0], point[1]
    if side == 0:
        return 230.0 - z
    if side == 1:
        return 230.0 - x
    if side == 2:
        return z + 230.0
    if side == 3:
        return x + 230.0
    return 230.0


SPEED_THRESHOLDS = {1: (10.0,), 2: (30.0, 10.0), 3: (30.0, 10.0)}
SPEED_FAST = {0: 4.5, 1: 5.25, 2: 6.0, 3: 6.75}
SPEED_NORMAL = {0: 3.4, 1: 3.7, 2: 4.0, 3: 4.3}


def _attr_u8(bot, w, offset: int = 0) -> int:
    if not w.attrs:
        return 2
    cache = getattr(bot, "_ai_attr_cache", None)
    if cache is None:
        cache = bot._ai_attr_cache = {}
    key = (w.index, offset)
    if key not in cache:
        addr = w.attrs - 0x80000000 + offset
        cache[key] = bot.observe({"v": f"s8(RAM:{addr:#x})"})["v"]
    return cache[key]


def walk_speed(bot, w, flags: int = 8) -> float:
    """walk_speed(w, flags), including the leg condition lowering the speed class."""
    cls = int(_attr_u8(bot, w, 0))
    if cls not in (1, 2, 3):
        cls = 2
    condition = 50.0 if (w.meter_flags & 2) else w.leg_condition
    for threshold in SPEED_THRESHOLDS[cls]:
        if threshold <= condition:
            break
        cls -= 1
    cls = max(0, min(3, cls))
    fast, normal = SPEED_FAST[cls], SPEED_NORMAL[cls]
    if flags & 0x08:
        fast *= 2.0
        normal *= 2.0
    if flags & 0x10:
        fast = 1.5
    if flags & 0x20:
        fast = 1.5
    if w.on_apron:
        if flags & 0x02:
            fast = 3.0
        if flags & 0x08:
            fast = 12.0
    if flags & 0x40:
        fast = 8.0
    if not (flags & 0x01):
        normal = fast
    return normal


def _points(w, o):
    return (w.cx, w.cz), (o.cx, o.cz)


def side_target(bot, w, o, speed: float | None = None):
    """AI ai_side_target: (side name, walk frames) beyond the opponent, or None."""
    if speed is None:
        speed = walk_speed(bot, w, 8)
    selfp, oppp = _points(w, o)
    side = (dir8_to(selfp, oppp) // 2) ^ 2
    dist = side_distance(side, selfp)
    min_dist = 60.0 + 7.0 * speed
    if not (min_dist < dist < 250.0):
        return None
    return SIDE_NAMES[side], int((dist - 60.0) / speed)


def line_up(bot, w, o, reach: float = 150.0, speed: float | None = None):
    """AI ai_line_up: (side name, walk frames) for a ring-side line-up, or None."""
    if speed is None:
        speed = walk_speed(bot, w, 8)
    selfp, oppp = _points(w, o)
    side = (dir8_to(selfp, oppp) // 2) ^ 2
    dist = side_distance(side, selfp)
    min_dist = 60.0 + 7.0 * speed
    if not (min_dist < dist):
        return None
    x, z = selfp
    if side == 0:
        edge = (x, 230.0)
    elif side == 1:
        edge = (230.0, z)
    elif side == 2:
        edge = (x, -230.0)
    else:
        edge = (-230.0, z)
    here = angle_to_xz(edge[0], edge[1], oppp[0], oppp[1])
    if abs(angle_diff(here, SIDE_IN_ANGLES[side])) >= 227:
        return None
    if math.hypot(edge[0] - oppp[0], edge[1] - oppp[1]) >= reach + 50.0:
        return None
    return SIDE_NAMES[side], int((dist - 60.0) / speed)


# ---- where-class and situation ---------------------------------------------------------|

LOC_CAGE_WALL = 0x400


def where_class(w, o) -> int:
    sl, ol = w.location, o.location
    if sl & game.LOC_RING:
        if ol & game.LOC_RING:
            return 0x01
        if ol & LOC_CAGE_WALL:
            return 0x2000
        return 0x02 if ol & game.LOC_APRON else 0x04
    if sl & game.LOC_APRON:
        if ol & game.LOC_RING:
            return 0x08
        return 0x10 if ol & game.LOC_APRON else 0x20
    if sl & game.LOC_FLOOR:
        if ol & game.LOC_RING:
            return 0x40
        if ol & game.LOC_APRON:
            return 0x80
    if sl & LOC_CAGE_WALL:
        if ol & game.LOC_RING:
            return 0x4000
        if ol & LOC_CAGE_WALL:
            return 0x8000
    return 0x100


_SN = game.StateNames()


def _ids(*names):
    return {_SN.by_name[n] for n in names if n in _SN.by_name}


_SIT1 = _ids("Standing", "ApronCornerWalk", "CarryAttacker")
_SIT8 = _ids("RunningShoulderBlock", "RunningWeaponStrike", "CornerReboundStrike", "ApronStrikeIntoRing",
             "ApronStrikeDownToFloor", "ApronStrikeAlongApron", "StrongStrike", "StrikeAtRunner",
             "GetUpAttack", "WeaponSwingLight", "WeaponSwingHard", "BreakUpPinOrHold", "RunningBreakUpPinOrHold",
             "StrikeAtOpponentSlumpedInCorner", "StrikeAtOpponentHeldUpsideDown", "LadderTopStrike")
_SIT14 = _ids("ApronDodge", "Blocking", "BlockHit", "GrappleEvade")
_SIT32 = _ids("RopesLockupPushFromRingAttacker", "RopesLockupPushFromApronAttacker")
_SIT33 = _ids("RopesLockupPushFromRingDefender", "RopesLockupPushFromApronDefender")
_SIT46 = _ids("RunIntoWall", "RunKnockoutFall", "KnockedDown")
_SIT20 = _ids("SlumpedInCorner", "HeldUpsideDown")
_SIT43 = _ids("Taunt", "CornerTaunt")
_SIT9 = _ids("WeaponGroundAttack", "BareHandedGroundAttack")
_SIT7 = _ids("TechnicalKnockoutStagger", "PinDefender", "GroundGrappleDefender", "GroundHoldDefender",
             "PinFromMoveDefender") | {0x53, 0x54}
_SIT18 = _ids("OffBalance", "GrappleDeflectDefender")
_SIT56 = _ids("CoverFromStanding", "PinAttacker", "PinFromMoveAttacker")
_SIT57 = _ids("GroundGrappleAttacker", "GroundHoldAttacker")
_SIT44 = _ids("MoveAttacker", "ChainMoveAttacker", "CarryMoveAttacker")
_SIT45 = _ids("MoveDefender", "ChainMoveDefender", "CarryMoveDefender")
_SIT12 = _ids("MoveFollowUpDefender", "CatchRunnerDefender")
_SIT49 = _ids("DropDown", "RunOffEdge")
_SIT48 = _ids("ClimbOnto", "RunOntoRaisedPlace")
_SIT26 = _ids("RunningMoveOffTheSide", "RopeTaunt", "ApronDiveMove271", "ApronDiveMove272",
              "ApronToRingMove", "RunningFlyingMove")
_SIT27 = _ids("RopesAerial", "AerialAttackAtDownedOpponent")
_SIT25 = _ids("TurnbuckleDiveMoves256And257", "TurnbuckleDiveMoves263And264", "TurnbuckleDiveMoves261And262",
              "TurnbuckleDiveMove279", "TurnbuckleDiveMove280")
_SIT42 = _ids("LeapOverDownedOpponent", "RunningLeapOverDownedOpponent")


def situation(w, self_slot: int, prev: int = 0, ai_flags: int = 0) -> int:
    """AI ai_situation for a wrestler record."""
    st = w.state
    sit = prev if st == _SN.by_name.get("SettleAfterAnimation") else 0
    if st in _SIT1:
        sit = 1
    elif st in _ids("Running", "RunnerHopOver"):
        if not (w.run_flags & 0x20):
            sit = 2
        elif w.index == self_slot or not (w.run_flags & 0x08):
            sit = 3
        else:
            sit = 31 if (w.run_flags & 0x40) else 30
    elif st in _ids("RunningRopeRebound"):
        sit = 3 if (w.run_flags & 0x20) else 4
    elif st in _ids("RunningRButtonMove"):
        sit = 5
    elif st in _SIT8:
        sit = 8
    elif st in _SIT14:
        sit = 14
    elif st in _ids("TurnbucklePerch"):
        if w.act_flags & 0x0B:
            sit = 25
    elif st in _ids("IrishWhipAttacker"):
        sit = 28
    elif st in _ids("IrishWhipRunner"):
        sit = 29
    elif st in _SIT32:
        sit = 32
    elif st in _SIT33:
        sit = 33
    elif st in _SIT46:
        sit = 46
    elif st in _SIT20:
        sit = 20
    elif st in _SIT43:
        sit = 43
    elif st in _ids("DuckingRunner"):
        sit = 58
    elif st in _ids("Strike"):
        if w.index == self_slot or w.step >= 2:
            sit = 8
    elif st in _SIT9:
        sit = 9
    elif st in _SIT7:
        sit = 7
    elif st in _ids("LyingDown"):
        if w.step < 4:
            sit = 15
        elif 4 <= w.step < 7:
            sit = 19
    elif st in _ids("Dazed"):
        sit = 16
    elif st in _SIT18:
        sit = 18
    elif st in _ids("KnockedBack"):
        sit = 17
    elif st in _ids("FlipDownedOpponentAttacker"):
        sit = 53
    elif st in _ids("PickUpDownedOpponentAttacker"):
        sit = 54
    elif st in _ids("CornerPlaceOnTopAttacker"):
        sit = 21
    elif st in _SIT56:
        sit = 56
    elif st in _SIT57:
        sit = 57
    elif st in _ids("CrouchAfterGetUp"):
        sit = 47
    elif st in _ids("GetUp"):
        sit = 24
    elif st in _ids("GrappleAttempt"):
        if w.index == self_slot:
            sit = 11
        elif w.step in (0, 1, 2, 3):
            sit = 1
        elif w.step in (4, 7, 8):
            sit = 11
        elif w.step == 5:
            sit = 17
    elif st in _ids("LockupAttacker"):
        sit = 13
    elif st in _ids("LockupDefender"):
        if w.step == 2:
            sit = 6
    elif st in _SIT44:
        sit = 44
    elif st in _SIT45:
        sit = 45
    elif st in _SIT12:
        sit = 12
    elif st in _ids("RunningGroundAttack"):
        sit = 10
    elif st in _ids("HitWhileDown"):
        sit = 15
    elif st in _ids("CaughtLegHolder"):
        sit = 34
    elif st in _ids("CaughtLegHeld"):
        sit = 35
    elif st in _SIT49:
        sit = 49
    elif st in _SIT48:
        sit = 48
    elif st in _ids("KnockedOverTopRope"):
        if (ai_flags & 0x40) and w.on_apron:
            sit = 41
    elif st in _SIT26:
        sit = 26
    elif st in _SIT27:
        sit = 27
    elif st in _SIT25:
        sit = 25
    elif st in _ids("RearHoldAttacker"):
        sit = 39
    elif st in _ids("RearHoldDefender"):
        sit = 40
    elif st in _ids("CarryDefender"):
        sit = 38
    elif st in _ids("CrowdWeaponGrab"):
        sit = 50
    elif st in _ids("SpinDazedOpponentAttacker"):
        sit = 51
    elif st in _SIT42:
        sit = 42
    elif st in _ids("RunIn"):
        sit = 52
    elif st in _ids("RunToSidePoint"):
        sit = 55
    elif st in _ids("CageTopClimbOver"):
        sit = 60
    elif st in _ids("CageHang"):
        sit = 59
    elif st in _ids("CageShake"):
        sit = 61
    if w.misc_flags & 0x20:
        sit = 22
    if w.misc_flags & 0x40:
        return 23
    return sit


# ---- wall geometry and the AI wall probe -----------------------------------------------|

A_WALLSET_RING = 0x80146BF0
A_WALLSETS_APRON = 0x8014D390
A_WALLSETS_FLOOR = 0x8014D290
A_WALLSET_PLACE40 = 0x80147E20
A_WALLSET_PLACE80 = 0x8014BC8C
A_WALLSET_PLACE100 = 0x8014B704
A_WALLSET_DEFAULT = 0x8014C500
A_ARENA = 0x80159628


def _read_u32(bot, addr: int) -> int:
    return int(bot.observe({"v": f"u32(RAM:{addr - 0x80000000:#x})"})["v"])


def _read_s32(bot, addr: int) -> int:
    return int(bot.observe({"v": f"s32(RAM:{addr - 0x80000000:#x})"})["v"])


def _read_wall(bot, wall: int):
    exprs = {}
    for k in range(4):
        base = wall + 6 * k
        exprs[f"x{k}"] = f"s16(RAM:{base - 0x80000000:#x})"
        exprs[f"y{k}"] = f"s16(RAM:{base + 2 - 0x80000000:#x})"
        exprs[f"z{k}"] = f"s16(RAM:{base + 4 - 0x80000000:#x})"
    for k in range(3):
        exprs[f"n{k}"] = f"f32(RAM:{wall + 0x18 + 4 * k - 0x80000000:#x})"
    exprs["next"] = f"u32(RAM:{wall + 0x2C - 0x80000000:#x})"
    v = bot.observe(exprs)
    corners = [(float(v[f"x{k}"]), float(v[f"y{k}"]), float(v[f"z{k}"])) for k in range(4)]
    normal = (float(v["n0"]), float(v["n1"]), float(v["n2"]))
    return {"corners": corners, "normal": normal, "next": int(v["next"])}


def _load_wall_set(bot, set_addr: int):
    cache = getattr(bot, "_ai_wall_sets", None)
    if cache is None:
        cache = bot._ai_wall_sets = {}
    if set_addr in cache:
        return cache[set_addr]
    walls = []
    entry = set_addr
    groups = []
    while True:
        group = _read_u32(bot, entry)
        if group == 0:
            break
        groups.append(group)
        entry += 4
    for group in groups:
        first = _read_u32(bot, group)
        last = _read_u32(bot, group + 4)
        wall = first
        while wall:
            info = _read_wall(bot, wall)
            walls.append(info)
            if wall == last:
                break
            wall = info["next"]
    cache[set_addr] = walls
    return walls


def _wall_set_for(bot, w):
    if w.in_ring:
        return A_WALLSET_RING
    if w.on_apron:
        p = _read_u32(bot, A_WALLSETS_APRON + 4 * int(w.ring_zone))
        return p or A_WALLSET_DEFAULT
    if w.on_floor:
        arena = _read_s32(bot, A_ARENA)
        group = 0 if arena < 10 else arena - 9
        p = _read_u32(bot, A_WALLSETS_FLOOR + 4 * (group * 4 + int(w.ring_zone)))
        return p or A_WALLSET_DEFAULT
    if w.location & 0x40:
        return A_WALLSET_PLACE40
    if w.location & 0x80:
        return A_WALLSET_PLACE80
    if w.location & 0x100:
        return A_WALLSET_PLACE100
    return A_WALLSET_DEFAULT


def _plane_distance(origin, normal, point) -> float:
    diff = _sub(origin, point)
    n = _len3(normal)
    if n == 0:
        return 0.0
    return _dot(diff, normal) / n


def _quad_contains(corners, point) -> bool:
    a = _sub(corners[0], corners[1])
    b = _sub(corners[0], corners[2])
    c = _sub(corners[0], corners[3])
    area = _cross_len(a, b) + _cross_len(b, c)
    sa = _sub(point, corners[0])
    sb = _sub(point, corners[1])
    sc = _sub(point, corners[2])
    sd = _sub(point, corners[3])
    total = _cross_len(sa, sb) + _cross_len(sb, sc) + _cross_len(sc, sd) + _cross_len(sd, sa)
    return abs(area - total) <= 1.0


def _segment_hit(start, end, wall):
    corners = wall["corners"]
    normal = wall["normal"]
    d_to = _plane_distance(corners[0], normal, end)
    if d_to > 0.0:
        return None
    d_from = _plane_distance(corners[0], normal, start)
    if d_from < 0.0:
        return None
    total = abs(d_to) + d_from
    if total == 0.0:
        return None
    fraction = d_from / total
    diff = _sub(start, end)
    crossing = (start[0] + diff[0] * fraction, start[1] + diff[1] * fraction, start[2] + diff[2] * fraction)
    if not _quad_contains(corners, crossing):
        return None
    return _len3(_sub(start, crossing))


def nearest_segment_along(bot, w, mx: float, mz: float):
    """AI nearest_segment_along: (distance, wall) of the first wall crossed, or None."""
    if w.on_apron:
        start = (w.x, w.y + 10.0, w.z)
    else:
        start = (w.cx, w.y + 10.0, w.cz)
    end = (start[0] + mx, start[1], start[2] + mz)
    best = None
    walls = _load_wall_set(bot, _wall_set_for(bot, w))
    for wall in walls:
        d = _segment_hit(start, end, wall)
        if d is not None and (best is None or d < best[0]):
            best = (d, wall)
    return best


# ---- AI move lists ---------------------------------------------------------------------|

BUTTON_BITS = (
    (0x8000, "A"), (0x4000, "B"), (0x2000, "Z"), (0x1000, "START"),
    (0x0800, "UP"), (0x0400, "DOWN"), (0x0200, "LEFT"), (0x0100, "RIGHT"),
    (0x0020, "L"), (0x0010, "R"), (0x0008, "C Up"), (0x0004, "C Down"),
    (0x0002, "C Left"), (0x0001, "C Right"),
)


def button_names(bits: int):
    return tuple(name for bit, name in BUTTON_BITS if bits & bit)


LOCKUP_ADDR = {
    ("front", "weak"): (0x80145D9C, 8),
    ("front", "strong"): (0x80145DCC, 8),
    ("front", "strong_alt"): (0x80145DEC, 9),
    ("rear", "weak"): (0x80145DBC, 4),
    ("rear", "strong"): (0x80145E10, 4),
    ("corner", "front", "weak"): (0x80145E20, 2),
    ("corner", "front", "strong"): (0x80145E28, 2),
    ("corner", "rear", "weak"): (0x80145E30, 2),
    ("corner", "rear", "strong"): (0x80145E38, 2),
}


def _read_entries(bot, addr: int, count: int, step: int, move_type: str, button_off: int, slot_off: int | None = None):
    exprs = {}
    for i in range(count):
        base = addr + step * i
        exprs[f"m{i}"] = f"{move_type}(RAM:{base - 0x80000000:#x})"
        exprs[f"b{i}"] = f"u16(RAM:{base + button_off - 0x80000000:#x})"
        if slot_off is not None:
            exprs[f"e{i}"] = f"s8(RAM:{base + slot_off - 0x80000000:#x})"
    v = bot.observe(exprs)
    out = []
    for i in range(count):
        item = {"move": int(v[f"m{i}"]), "buttons": button_names(int(v[f"b{i}"]))}
        if slot_off is not None:
            item["slot"] = int(v[f"e{i}"])
        out.append(item)
    return out


def lockup_move_list(bot, grapple_flags: int, attrs_34: int = 0):
    """The AI's lock-up move list for the current lock-up flags."""
    rear = bool(grapple_flags & game.GRAPPLE_REAR)
    strong = bool(grapple_flags & game.GRAPPLE_STRONG)
    corner = bool(grapple_flags & game.GRAPPLE_CORNER)
    if corner:
        key = ("corner", "rear" if rear else "front", "strong" if strong else "weak")
    elif rear:
        key = ("rear", "strong" if strong else "weak")
    elif strong:
        key = ("front", "strong_alt" if (attrs_34 & 2) else "strong")
    else:
        key = ("front", "weak")
    addr, n = LOCKUP_ADDR[key]
    return _read_entries(bot, addr, n, 4, "s16", 2)


def grapple_move_lists(bot):
    """The eight static AI grapple/strike move lists: move, buttons and list slot."""
    addrs = (0x80145C74, 0x80145C94, 0x80145CAC, 0x80145CBC,
             0x80145CDC, 0x80145CEC, 0x80145CFC, 0x80145D0C)
    counts = (4, 3, 2, 4, 2, 2, 2, 1)
    return [_read_entries(bot, a, n, 8, "s32", 4, 6) for a, n in zip(addrs, counts)]
