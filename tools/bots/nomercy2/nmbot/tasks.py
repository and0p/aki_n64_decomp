"""Parse the small text task language used by run.py and the MCP server.

    P1 go_to 0 -480 allow=leave_ring,climb
    P2 go_to 68 -436 allow=leave_ring
    P1 strike strong direction=UP approach=65
    P1 grapple_move A none kind=weak
    P1 whip right follow=strike
    P1 climb top-left
    P1 crowd_weapon right
    P1 cpu_toggle
    P1 wait 10
    P1 press A+B ticks=4
"""
from __future__ import annotations

import shlex

from .bot import Bot


def _bool(v) -> bool:
    return str(v).lower() not in ("no", "false", "0", "off")


def _float(v, name: str) -> float:
    try:
        return float(v)
    except ValueError as e:
        raise ValueError(f"{name} must be a number, not {v!r}") from e


def parse_task(bot: Bot, text: str, default_port: int = 1):
    """A Task for one line of task text."""
    words = shlex.split(text.split("#", 1)[0])
    if not words:
        return None
    port = default_port
    first = words[0]
    if len(first) in (2, 3) and first[0] in "Pp" and first[1] in "1234" and first[2:] in ("", ":"):
        port, words = int(first[1]), words[1:]
    if not words:
        raise ValueError(f"{text!r}: no task")
    command, rest = words[0].lower(), words[1:]
    args, kwargs = [], {}
    for w in rest:
        if "=" in w:
            k, v = w.split("=", 1)
            kwargs[k] = v
        else:
            args.append(w)
    player = bot.player(port)
    if command == "go_to":
        if len(args) != 2:
            raise ValueError("go_to takes X Z")
        return player.go_to(_float(args[0], "x"), _float(args[1], "z"),
                            place=kwargs.get("place"),
                            allow=kwargs.get("allow", ""),
                            tol=_float(kwargs.get("tol", 12), "tol"),
                            max_ticks=int(_float(kwargs.get("max_ticks", 1200), "max_ticks")))
    if command == "strike":
        kind = args[0] if args else "weak"
        return player.strike(kind, kwargs.get("direction", ""),
                             _float(kwargs.get("approach", 0), "approach"),
                             _bool(kwargs.get("need_hit", "yes")))
    if command == "grapple_move":
        button = args[0] if args else "A"
        direction = args[1] if len(args) > 1 else "none"
        return player.grapple_move(button, direction, kwargs.get("kind", "weak"),
                                   kwargs.get("side", "front"),
                                   _float(kwargs.get("approach", 60), "approach"))
    if command == "whip":
        direction = args[0] if args else kwargs.get("direction", "")
        return player.whip(direction, kwargs.get("follow", "none"),
                           _float(kwargs.get("trigger", 120), "trigger"))
    if command == "climb":
        return player.climb(args[0] if args else kwargs.get("corner", ""))
    if command == "crowd_weapon":
        side = args[0] if args else kwargs.get("side", "right")
        return player.crowd_weapon(side, int(_float(kwargs.get("walk", 60), "walk")))
    if command == "cpu_toggle":
        on = _bool(args[0] if args else kwargs.get("on", "yes"))
        return player.cpu_toggle(on)
    if command == "wait":
        ticks = int(_float(args[0] if args else kwargs.get("ticks", 30), "ticks"))
        return player.wait_task(ticks)
    if command == "press":
        if not args:
            raise ValueError("press takes BUTTONS")
        return player.press_task(args[0], int(_float(kwargs.get("ticks", 2), "ticks")))
    raise ValueError(f"no task {command!r}")
