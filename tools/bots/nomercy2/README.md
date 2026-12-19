# No Mercy goal-based bot

A fresh local bot for WWF No Mercy (USA Rev 1) that plays through decomp-dj. The interface
is goal-based: a task says where a player should end up, and the bot chooses the moves and
ring transitions needed to get there. Two ports run in the same frames; a player that
arrives early simply stops.

The old order-based bot is gone. The pieces here are:

- `nmbot/bot.py` — `Bot`, one `Player` per controller port, the task scheduler, `go_to`,
  and a small set of mechanics (`strike`, `grapple_move`).
- `nmbot/game.py` — Wrestler fields, states, places and movement directions.
- `nmbot/ai.py` — deterministic CPU-AI helpers: side/line-up targets, where/situation
  classification, the arena wall probe, and the lock-up/grapple move tables.
- `nmbot/case.py` — cases, saved-case lookup, draft/header/event editing.
- `nmbot/tasks.py` — the text task language used by `run.py` and MCP.
- `refs.py` — segment lookup by id/prefix or `config[/hub]`.
- `run.py` — run concurrent tasks from the command line.
- `record.py` — play, check and save cases from `cases.py`.
- `mcp_server.py` — the same interface over MCP.

## Goals

```sh
python3 run.py --from singles/neutral \
  "P1 go_to 8 -576 place=table allow=leave_ring,climb" \
  "P2 go_to 68 -436 allow=leave_ring"
```

Each task names its port and a target. `go_to X Z` takes:

- `place=ring|apron|floor|raised|table` (optional; a point inside the ring/apron is
  inferred, and a table top needs `place=table` or `place=raised`);
- `allow=` a comma-separated set: `leave_ring`, `enter_ring`, `climb`;
- `tol`, `max_ticks`, `avoid_walls` (default on; probes arena walls and detours).

The planner chooses the rope side from the target, leaves or enters the ring, drops to
the floor, or climbs a table only when the corresponding permission is present. It fails
with a precondition error instead of silently taking an action that was not allowed.

`nmbot.ai` is available to case code for the non-random AI logic:

```python
from nmbot import ai

ai.side_target(bot, p1.wrestler, p2.wrestler)   # (side, walk frames) or None
ai.line_up(bot, p1.wrestler, p2.wrestler)       # (side, walk frames) or None
ai.situation(w, self_slot)                      # AiSituation class
ai.lockup_move_list(bot, flags78)               # [{move, buttons}, ...]
ai.grapple_move_lists(bot)                      # the eight static move lists
```

The wall probe reads the current arena's wall sets from RAM and is cached per session;
`go_to` uses it to route around walls. The CPU's noisy perception, skill rolls and
weighted choices are deliberately not included.

All task lines in one `run.py` call start together; there can be one task per port. A
Python case can also call `bot.run_together(p1.go_to(...), p2.go_to(...))` directly. The
input record still contains only ordinary controller inputs; `[EVENT]` markers come from
the tasks.

## Mechanics

The first mechanics are:

```text
strike [weak|strong] [direction=UP] [approach=65]
grapple_move [A|B|LIFT|CARRY] [none|side|up|down] [kind=weak] [side=front|rear] [approach=60]
whip [direction] [follow=none|strike|strong|grapple] [trigger=120]
climb [corner]
crowd_weapon [side=right] [walk=60]
cpu_toggle [on=yes|no]
```

`grapple_move` walks up and starts the lock-up unless already locked up. It waits for the
lock-up step, presses the chosen button, and reports a reversed/missed precondition
through the error kind. `strike` walks up when `approach` is given and requires a hit
unless `need_hit=no`.

`whip` grapples first unless locked up, then whips and optionally follows the runner.
`climb` walks to a turnbuckle and perches on it holding A; the task keeps A held after
it finishes so the wrestler stays up. `crowd_weapon` walks toward the crowd and takes a
weapon. `cpu_toggle` needs the CPU-toggle unlock; `Bot.set_cpu(ports, on)` writes that
unlock and toggles the ports together (the saved segment is tagged `poked`).

A setup poke is a direct RAM write, recorded as a `[WRITE]` line. `Bot.poke(addr, data)`
is available for that; `Bot.enable_cpu_toggle()` is the CPU-unlock case. Such segments are
tagged `poked` and are no longer pure input.

## Cases and recording

`cases.py` contains the case list; `record.py` plays it:

```sh
python3 record.py --list
python3 record.py --dry
python3 record.py --only table-setup --save
python3 record.py --check
```

A case starts from a hub or segment name, calls the goal/mechanic API, and optionally
checks a dj goal at the end. A saved case is a child of its start segment, tagged
`gameplay`, with `nm-case`/`nm-goal` headers and `[EVENT]` markers from the tasks. It is
saved only when the tasks and goal succeeded.

## Old setup hubs

The `Default Rules` root segment was removed after the replay backup; the 19 old hubs remain on
disk.

`hubs.py` rebuilds the singles hubs from the clean `Default Rules` match segment, using
the same goal/mechanic API:

```sh
python3 hubs.py --list
python3 hubs.py --dry
python3 hubs.py --rebuild
```

Each hub is checked against its goal before it is saved; hubs that write RAM (the
CPU-toggle unlock and the state pokes) are tagged `poked`.

## New exhibition tree

The `Exhibition (P1 vs P2)` root segment was removed after the replay backup; its child segments
remain on disk.

`newtree.py` builds the experimental P1-vs-P2 setup tree under the separate
`Exhibition (P1 vs P2)` match segment:

```sh
python3 newtree.py --list
python3 newtree.py --dry
python3 newtree.py --only lockup-front-weak
```

The old `Default Rules` match root is gone; its 19 hubs remain on disk. The v1 root (now removed)
was a full TAS root (from power-on through the old match selection), tagged `match cfg-exhibition`.

## v2 exhibition tree

`newtree_v2.py` builds the category-first tree under the separate
`Exhibition v2 (P1 vs P2)` root. The old and v1 root segments were removed; their remaining
children are still on disk:

```sh
python3 newtree_v2.py --list
python3 newtree_v2.py --dry
python3 newtree_v2.py --only ring-grapple
```

The v2 root is tagged `match cfg-exhibition-v2`; references resolve as
`exhibition-v2/ring-grapple`, `exhibition-v2/apron`, `exhibition-v2/weapon`, etc. Every v2
segment starts with a 4-frame sync buffer and is at least 30 frames.

The turnbuckle bases and their scenarios are in `turnbuckle_cases.py`:

```sh
python3 record.py --cases turnbuckle_cases.py --list
python3 record.py --cases turnbuckle_cases.py --dry
python3 record.py --cases turnbuckle_cases.py --save
```

Eleven cases are saved, including a P2 Special Dive branch directly under `Turnbuckle`.

The dazed cases are in `dazed_cases.py`:

```sh
python3 record.py --cases dazed_cases.py --list
python3 record.py --cases dazed_cases.py --dry
python3 record.py --cases dazed_cases.py --save
```

`Dazed` now pokes `escape` to 240 (about 526 decomp-dj frames to wake naturally);
`P2 Mashes Out` is 500 frames. Six goal-checked cases are saved under the dazed hub, including
the timed-R `Counter`; the separately added `Pushed` segment is left untouched.

The lock-up cases are in `lockup_cases.py`:

```sh
python3 record.py --cases lockup_cases.py --list
python3 record.py --cases lockup_cases.py --dry
python3 record.py --cases lockup_cases.py --save
```

Forty cases cover the front weak/strong move matrix, the rear weak/strong table, the corner
front table, plus switch, release, whip, and the rear hold/carry outcomes. `Rear Lock-up Strong` and
`Corner Lock-up Strong` were added as setup children. Strong moves that chain into a hold or pin
are checked against either the table move number or the chained move number.
`Rear Hold (P2 Escapes)` and `Rear Carry (Fails)` preserve the immediate escape/failed lift;
`Rear Hold (Held)` and `Rear Carry (Succeeds)` poke P2's health to 31 a few frames before the
attempt and end while the hold/carry is active.
The move cases now wait for both wrestlers to be standing or in a stable downed/dazed state, then
run a one-second tail and check stability again. The four corner move cases were extended in the
editor and were not re-recorded.

The running cases are in `running_cases.py`:

```sh
python3 record.py --cases running_cases.py --list
python3 record.py --cases running_cases.py --dry
python3 record.py --cases running_cases.py --save
```

Sixteen cases cover run directions, rope rebound, running strike/grapple/dodge, the running down
strike, the downed leapfrog and two runners. Whipped-runner-only rows (`run.into-corner`,
`run.stop-turn`, `run.rebound-input`), wall runs, target moves and the self-run corner taunt remain
for a later pass.
The settled running cases now use the same one-second stability tail; the two vertical rope-bound
directions still stop at the rebound.

## MCP

`mcp_server.py` exposes `open`, `run`, `status`, `check`, `save` and `close`. `run` takes
the same task lines as `run.py` and starts them together.
