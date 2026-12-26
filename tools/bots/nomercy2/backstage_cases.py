"""Leaving the ring area: the ramp, the areas behind it, and what each room offers.

A door (a wall with flag 0x200) is passed in two ways: P1 whips the opponent into it, or, close to it,
C-down drags the opponent through (0xD0 / 0xD1). Both bring everybody along.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot.case import Case  # noqa: E402
from nmbot.bot import HOLD_TICKS, Intent  # noqa: E402
from singles_cases import FLOOR, chances, f, lockup, st, tap, together, until, wait  # noqa: E402

ARENA = "s32(RAM:0x159628)"

HUB = "hub cfg-exhibition-v2"

CASES: list[Case] = []


def case(name, title, start, tags, goal, **kw):
    def add(play):
        def run(bot):
            bot.run(4)
            return play(bot, bot.player(1), bot.player(2))
        CASES.append(Case(name, title, start if start == FLOOR else "exhibition-v2/" + start, run, tags=tags.split(), goal=goal, **kw))
        return play
    return add


def arena(bot) -> int:
    return int(bot.observe({"a": ARENA})["a"])


def through(bot, new: int, ticks: int = 300):
    """Waits for the new area to be loaded and play to go on in it."""
    for _ in range(ticks):
        if arena(bot) == new and bot.w[0].state == 1:
            return
        bot.run(1)
    raise RuntimeError(f"not in area {new}: {arena(bot)}")


def up_the_ramp(p, x: float, z: float, tol: float = 14):
    """From the ring's right-hand side, round the ring steps and up the ramp."""
    for wx, wz in ((440, 330), (250, 470), (60, 540)):
        yield from p.walk_gen(wx, wz, tol=30)
    yield from p.walk_gen(x, z, tol=tol)


# ---- doors ----------------------------------------------------------------------------------
# (x, z) of the middle of the door and the way out through it.
RAMP_DOOR = (0, 800, 0, 1)
STAGE_TO_RING = (0, -600, 0, -1)          # area 10, behind ring 0
STAGE_TO_HALLWAY = (0, 130, 0, 1)
HALLWAY_TO_STAGE = (0, -1000, 0, -1)     # area 20 (the wall itself is at -960)
HALLWAY_TO_BAR = (180, 480, 1, 0)
HALLWAY_TO_GARAGE = (-180, 480, -1, 0)
HALLWAY_TO_BOILER_ROOM = (180, -240, 1, 0)
HALLWAY_TO_LOCKER_ROOM = (-180, -240, -1, 0)
BOILER_ROOM_TO_HALLWAY = (-620, -70, -1, 0)


def drag_through(bot, p1, p2, door, new: int, back: float = 62, side: int = 1):
    """Both walk to the door side by side; C-down in the lock-up there is the drag."""
    x, z, nx, nz = door
    # P1 a little nearer: the drag needs the door within 100 of it, on a side it is not facing.
    a = (x - nx * back - side * 34 * nz, z - nz * back - side * 34 * nx)
    c = (x - nx * (back + 25) + side * 34 * nz, z - nz * (back + 25) + side * 34 * nx)
    together(bot, (p1, p1.walk_gen(*a, tol=12)), (p2, p2.walk_gen(*c, tol=12)))
    dirs = {(0, 1): ("UP",), (0, -1): ("DOWN",), (1, 0): ("RIGHT",), (-1, 0): ("LEFT",)}[(nx, nz)]
    together(bot, (p1, lockup(p1), tap("C Down", *dirs)))
    wait(bot, lambda: bot.w[0].state == 0xD0, 20, "no drag")
    through(bot, new)


def dash(p, z: float):
    """Runs straight along the hallway and stops, with a press of the d-pad, just short of `z`."""
    way, back = ("UP", "DOWN") if z > p.me.z else ("DOWN", "UP")
    yield from tap("C Down", way)
    yield from until(p, lambda: p.me.state == 3 and p.me.step == 2, 40, "does not run")
    yield from until(p, lambda: abs(z - p.me.z) < 150, 200, "ran past")
    yield from tap(back)
    yield from until(p, lambda: p.me.state == 1, 60, "does not stop")


def whip_through(bot, p1, p2, door, new: int, back: float = 170):
    """P1 between the opponent and the door: the whip goes behind the whipper."""
    x, z, nx, nz = door
    together(bot, (p1, p1.walk_gen(x - nx * back, z - nz * back, tol=12)),
             (p2, p2.walk_gen(x - nx * (back + 70), z - nz * (back + 70), tol=12)))
    together(bot, (p1, lockup(p1), tap("C Down")))
    wait(bot, lambda: bot.w[0].state == 0x0B, 20, "no whip")
    through(bot, new)


def up_the_ramp(p, x: float, z: float, tol: float = 14):
    """From the ring's right-hand side, round the ring steps and up the ramp."""
    for wx, wz in ((440, 330), (250, 470), (60, 540)):
        yield from p.walk_gen(wx, wz, tol=30)
    yield from p.walk_gen(x, z, tol=tol)


# ---- the way backstage: each area is a setup for what happens in it ---------------------------

@case("ramp", "Ramp", FLOOR, HUB, f"{st(1, 1)} && {f(0, 'z')} > 540 && {f(1, 'z')} > 540",
      extra={"nm-situation": "both on the entrance ramp, side by side, near the way backstage"})
def _(bot, p1, p2):
    together(bot, (p1, up_the_ramp(p1, -38, 640)), (p2, up_the_ramp(p2, 38, 640)))


@case("entrance-stage", "Entrance Stage", "ramp", HUB, f"{ARENA} == 10 && {st(1, 1)}",
      extra={"nm-situation": "both on the entrance stage (area 10), dragged in from the ramp"})
def _(bot, p1, p2):
    drag_through(bot, p1, p2, RAMP_DOOR, 10)


@case("hallway", "Hallway", "entrance-stage", HUB, f"{ARENA} == 20 && {st(1, 1)}",
      extra={"nm-situation": "both in the hallway (area 20), whose doors lead to the bar, the garage, the boiler room and the locker room"})
def _(bot, p1, p2):
    drag_through(bot, p1, p2, STAGE_TO_HALLWAY, 20)


def room(name: str, title: str, door, area: int, situation: str, side: int = 1):
    @case(name, title, "hallway", HUB, f"{ARENA} == {area} && {st(1, 1)}", extra={"nm-situation": situation})
    def _(bot, p1, p2):
        if door[1] > 0:       # the far doors: down the hallway at a run
            together(bot, (p1, dash(p1, door[1])), (p2, dash(p2, door[1])))
        drag_through(bot, p1, p2, door, area, side=side)


room("bar", "Bar", HALLWAY_TO_BAR, 21, "both in the bar (area 21), beside the pool table")
room("garage", "Parking Garage", HALLWAY_TO_GARAGE, 22, "both in the parking garage (area 22); a car can be climbed")
room("boiler-room", "Boiler Room", HALLWAY_TO_BOILER_ROOM, 23, "both in the boiler room (area 23)")
room("locker-room", "Locker Room", HALLWAY_TO_LOCKER_ROOM, 24,
     "both in the locker room (area 24): a breakable table and two boxes to lift", side=-1)


# ---- whipped through, and the ways back ---------------------------------------------------------

@case("ramp-whip-backstage", "Whip Through Entrance", "ramp", "area whip", f"{ARENA} == 10 && {st(None, 0xBE)}")
def _(bot, p1, p2):
    whip_through(bot, p1, p2, RAMP_DOOR, 10)


@case("stage-return", "Back To Ringside (Drag)", "entrance-stage", "area drag return", f"{ARENA} == 0")
def _(bot, p1, p2):
    drag_through(bot, p1, p2, STAGE_TO_RING, 0)


@case("stage-return-whip", "Back To Ringside (Whip)", "entrance-stage", "area whip return", f"{ARENA} == 0")
def _(bot, p1, p2):
    whip_through(bot, p1, p2, STAGE_TO_RING, 0)


@case("hallway-return", "Back To Entrance Stage", "hallway", "area drag return", f"{ARENA} == 10")
def _(bot, p1, p2):
    drag_through(bot, p1, p2, HALLWAY_TO_STAGE, 10)


@case("hallway-whip-locker", "Whip Into Locker Room", "hallway", "area whip", f"{ARENA} == 24")
def _(bot, p1, p2):
    whip_through(bot, p1, p2, HALLWAY_TO_LOCKER_ROOM, 24)


@case("boiler-room-return", "Back To Hallway", "boiler-room", "area whip return", f"{ARENA} == 20")
def _(bot, p1, p2):
    whip_through(bot, p1, p2, BOILER_ROOM_TO_HALLWAY, 20)


# ---- walls, edges and props ------------------------------------------------------------------------

def whip_into(bot, p1, p2, wall, hit, back: float = 120):
    x, z, nx, nz = wall
    together(bot, (p1, p1.walk_gen(x - nx * back, z - nz * back, tol=12)),
             (p2, p2.walk_gen(x - nx * (back + 70), z - nz * (back + 70), tol=12)))
    together(bot, (p1, lockup(p1), tap("C Down")))
    wait(bot, lambda: bot.w[1].state in hit, 140, "P2 did not hit it")


def strike_into(bot, p1, p2, wall, hit, gap: float = 90):
    x, z, nx, nz = wall
    together(bot, (p1, p1.walk_gen(x - nx * (gap + 72), z - nz * (gap + 72), tol=10)),
             (p2, p2.walk_gen(x - nx * gap, z - nz * gap, tol=10)))
    chances(bot)
    together(bot, (p1, tap("B", ticks=HOLD_TICKS)))
    wait(bot, lambda: bot.w[1].state in hit, 60, "P2 was not knocked into it")


def push(p, *dirs: str):
    """Walks against a wall until it touches."""
    return until(p, lambda: p.me.walls & 0xF00, 90, "touches no wall", hold=dirs)


def path(p, *points, tol: float = 12):
    for i, (x, z) in enumerate(points):
        yield from p.walk_gen(x, z, tol=tol if i == len(points) - 1 else 30)


def weapon_from(bot, p1, p2, x, z, dirs, p2_to, via=(), p2_via=()):
    together(bot, (p1, path(p1, *via, (x, z)), lambda: push(p1, *dirs), tap("C Left", *dirs)), (p2, path(p2, *p2_via, p2_to)))
    wait(bot, lambda: bot.w[0].state == 0x8A, 20, "no grab")
    wait(bot, lambda: bot.w[0].state == 1 and bot.w[0].weapon_flags & 1, 200, "nothing in hand")


GRAB = f"{st(0x8A)}"


@case("stage-weapon", "Weapon From Entrance Stage", "entrance-stage", "area weapon", GRAB)
def _(bot, p1, p2):
    weapon_from(bot, p1, p2, -300, -370, ("DOWN",), (-200, -270), via=((-140, -340),))


@case("stage-edge", "Whip To Stage Edge", "entrance-stage", "area whip edge", st(None, 0xC1))
def _(bot, p1, p2):
    whip_into(bot, p1, p2, (-340, -440, 0, -1), (0xC1,))


@case("stage-edge-strike", "Knocked To Stage Edge", "entrance-stage", "area strike edge", st(None, 0xC1))
def _(bot, p1, p2):
    strike_into(bot, p1, p2, (210, -520, 1, 0), (0xC1,))


@case("hallway-whip-wall", "Whip Into Hallway Wall", "hallway", "area whip wall", f"{f(1, 'move_num')} == 92")
def _(bot, p1, p2):
    whip_into(bot, p1, p2, (180, -720, 1, 0), (0x2D, 0x35))


@case("hallway-strike-wall", "Knocked Into Hallway Wall", "hallway", "area strike wall", st(None, 0x35))
def _(bot, p1, p2):
    strike_into(bot, p1, p2, (180, -720, 1, 0), (0x35,))


@case("boiler-room-whip-pipes", "Whip Into Boiler Room Pipes", "boiler-room", "area whip wall", st(None, 0x15))
def _(bot, p1, p2):
    whip_into(bot, p1, p2, (-410, 70, 0, 1), (0x15,))


# ---- the pool table, the car and the locker room table ------------------------------------------------

def climb(p, x, z, dirs):
    yield from p.walk_gen(x, z, tol=12)
    yield from push(p, *dirs)
    yield from tap("C Up", *dirs)
    yield from until(p, lambda: p.me.state == 1 and p.me.location & 0x3C0, 120, "not up")


def put_on(bot, p1, p2, a, c, dirs, p2_via=()):
    together(bot, (p1, p1.walk_gen(*a, tol=10)), (p2, path(p2, *p2_via, c, tol=10)))
    together(bot, (p1, lockup(p1), tap("C Up", *dirs)))
    wait(bot, lambda: bot.w[0].state == 0x0F, 20, "not put on it")


PUT = st(0x0F, 0x10)


@case("bar-table-put-on", "Put Onto Pool Table", "bar", "area table shove", PUT)
def _(bot, p1, p2):
    put_on(bot, p1, p2, (-108, -60), (-108, -124), ("RIGHT",), p2_via=((-130, -230),))


@case("bar-table-dive", "Dive Off Pool Table", "bar", "area table climb aerial", st(0xC0))
def _(bot, p1, p2):
    together(bot, (p1, climb(p1, -105, -90, ("RIGHT",)), lambda: push(p1, "LEFT"), tap("A", "LEFT")),
             (p2, p2.walk_gen(-180, -140, tol=14)))
    wait(bot, lambda: bot.w[0].state == 0xC0, 10, "no dive")


@case("bar-table-run-onto", "Run Onto Pool Table", "bar", "area table running climb", st(0x9B))
def _(bot, p1, p2):
    def go():
        yield Intent(hold=("C Down", "RIGHT"), ticks=4)
        yield from until(p1, lambda: p1.me.state == 0x9B, 60, "not onto the table", hold=("C Down",))
    together(bot, (p1, p1.walk_gen(-290, -90, tol=12), go), (p2, p2.walk_gen(-60, -260, tol=14)))


@case("bar-table-break", "Slammed Through Pool Table", "bar", "area table break slam", "(u8(RAM:0x16b928) & 8) == 0")
def _(bot, p1, p2):
    together(bot, (p1, climb(p1, -105, -120, ("RIGHT",)), p1.walk_gen(60, -90, tol=14)),
             (p2, climb(p2, 60, -235, ("UP",))))
    together(bot, (p1, lockup(p1, strong=True), tap("A", "UP")))


@case("bar-weapon", "Weapon From Bar", "bar", "area weapon", GRAB)
def _(bot, p1, p2):
    weapon_from(bot, p1, p2, -250, 190, ("UP",), (-150, 80), p2_via=((-130, -230),))


@case("garage-car-put-on", "Put Onto Car", "garage", "area car shove", PUT)
def _(bot, p1, p2):
    put_on(bot, p1, p2, (-220, 382), (-284, 382), ("UP",))


@case("garage-car-run-onto", "Run Onto Car", "garage", "area car running climb", st(0x9B))
def _(bot, p1, p2):
    def go():
        yield Intent(hold=("C Down", "UP"), ticks=4)
        yield from until(p1, lambda: p1.me.state == 0x9B, 60, "not onto the car", hold=("C Down",))
    together(bot, (p1, p1.walk_gen(-230, 200, tol=12), go), (p2, p2.walk_gen(-60, 330, tol=14)))


@case("on-car", "On Car", "garage", HUB, f"{st(1, 1)} && ({f(0, 'location')} & {f(1, 'location')} & 0x80) != 0",
      extra={"nm-situation": "both up on the car's bonnet, side by side near its front edge, P1 in reach"})
def _(bot, p1, p2):
    together(bot, (p1, climb(p1, -200, 385, ("UP",)), p1.walk_gen(-200, 510, tol=12)),
             (p2, climb(p2, -290, 385, ("UP",)), p2.walk_gen(-275, 500, tol=10)))


@case("garage-car-slam", "Slammed On Car", "on-car", "area car slam", f"{st(0x55, 0x56)} && ({f(1, 'location')} & 0x80) != 0")
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(-220, 560, tol=16)), (p2, p2.walk_gen(-285, 560, tol=16)))
    together(bot, (p1, lockup(p1), tap("A")))


@case("garage-car-shove-off", "Shoved Off Car", "on-car", "area car lockup shove", st(0x0D, 0x0E))
def _(bot, p1, p2):
    together(bot, (p1, lockup(p1), tap("C Up", "DOWN")))
    wait(bot, lambda: bot.w[0].state == 0x0D, 20, "not shoved off")


@case("garage-car-dive", "Dive Off Car", "shoved-off-car", "area car aerial", st(0xC0))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(-225, 470, tol=12), lambda: push(p1, "DOWN"), tap("A", "DOWN")))
    wait(bot, lambda: bot.w[0].state == 0xC0, 10, "no dive")


@case("garage-car-knocked-off", "Knocked Off Car", "on-car", "area car strike edge fall",
      f"{st(None, 0xC1)} && {f(1, 'step')} == 5")
def _(bot, p1, p2):
    # P1 round behind P2, who has the edge in front.
    together(bot, (p1, path(p1, (-190, 590), (-275, 580), tol=10)))
    chances(bot)
    # The first blow leaves P2 teetering at the edge, the second one sends it down.
    together(bot, (p1, tap("B", ticks=HOLD_TICKS), lambda: until(p1, lambda: p2.me.state == 0xC1, 60, "P2 does not teeter"),
                   lambda: until(p1, lambda: p1.me.state == 1, 90, "P1 not ready"), tap("B", "DOWN")))
    wait(bot, lambda: bot.w[1].step == 5, 30, "not knocked off")


@case("locker-room-weapon", "Weapon From Lockers", "locker-room", "area weapon", GRAB)
def _(bot, p1, p2):
    weapon_from(bot, p1, p2, 230, 305, ("UP",), (300, 180))


@case("locker-room-box", "Box Lifted And Swung", "locker-room", "area weapon box lift swing", st(0x8C))
def _(bot, p1, p2):
    together(bot, (p1, p1.walk_gen(140, 40, tol=12), lambda: push(p1, "UP", "LEFT"), tap("C Left", "UP", "LEFT")),
             (p2, p2.walk_gen(210, 90, tol=14)))
    wait(bot, lambda: bot.w[0].state == 0x8C, 20, "no lift")
    wait(bot, lambda: bot.w[0].state == 1 and bot.w[0].weapon_flags & 1, 120, "nothing in hand")
    together(bot, (p1, p1.approach_gen(80), tap("B")))
    wait(bot, lambda: bot.w[0].state in (0x26, 0x27), 30, "no swing")


@case("locker-room-table", "Put On Table And Slammed Through", "locker-room", "area table shove climb break slam",
      "(u8(RAM:0x16b928) & 0x10) == 0")
def _(bot, p1, p2):
    put_on(bot, p1, p2, (70, -72), (22, -118), ("UP", "LEFT"))
    wait(bot, lambda: bot.w[0].state == 1, 120, "P1 not ready")
    together(bot, (p1, climb(p1, 85, -75, ("UP", "LEFT"))))
    wait(bot, lambda: bot.w[1].state == 1, 300, "P2 not up")
    together(bot, (p1, lockup(p1, strong=True), tap("A", "UP")))
