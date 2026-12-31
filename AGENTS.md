## Goal

An evolving, annotated decompilation of the match code of AKI's five N64 wrestling games, with the
reverse-engineering notes, symbol tables and input replays that go with it, so that others can build
modern ports from it. The decompilation is the product. Any port is a separate, later project in
another repository.

- In scope: match gameplay (the wrestler state machine, moves, strikes, grapples, holds, pins, damage
  and spirit, the CPU opponent, the frame loop) and the main-segment code the match depends on (models,
  animation, pads, arenas, sound and graphics front ends as host boundaries).
- Not in scope: menus, create-a-wrestler, the story and career modes, the N64 rendering pipeline. A
  port reimplements those.

## The games

| id | Game | ROM used | Match overlay |
|---|---|---|---|
| `worldtour` | WCW vs. nWo: World Tour (1997) | USA | ovl_b |
| `revenge` | WCW/nWo Revenge (1998) | USA | ovl_b |
| `wm2000` | WWF WrestleMania 2000 (1999) | USA V1.0 (not the unofficial "V1.2" patch) | ovl_d |
| `nomercy` | WWF No Mercy (2000) | USA Rev 1 / Rev A (not Rev 0) | ovl_e |
| `vpw2` | Virtual Pro Wrestling 2: Oudou Keishou (2000, Japan) | Japan | ovl_d |

The id is the folder name under `games/` and the `--game` value every tool takes. Virtual Pro Wrestling
64 (1997) may be added later; it is the least important. Andrew's own ROM backups are in `_roms/`
(git-ignored) under the names the tools expect (`tools/sym/concordance.py` lists them with SHA1s).

## Layout

- `games/<id>/`: `README.md`, generated `STATUS.md`, `src/` (the decompilation), `symbols/` (the source
  of truth: TOML + `types.h`), `docs/` (notes per system), `provenance/` (process records: plans, logs, audits), `regions.toml`,
  `replays/` (decomp-dj segments), `CMakeLists.txt`.
- `docs/`: shared notes (`methodology/`, `file_formats/`, `concordance/`, `QUESTIONS.md`).
- `tools/`: `decomp/` (generators, checks, batch tools), `sym/` (the symbol index, matchers,
  `games.py` with every per-game fact and path helper), `ida/`, `rom/`.
- `_local/` (git-ignored): everything derived from a ROM or generated locally (IDA databases
  `ida_<id>/`, the index `sym/<id>.sqlite`, viewer pages, batch scratch). No ROM, RAM
  snapshot or art from a ROM (models, textures, animation poses, sound, music) is committed, ever.
  Constants are fine.

## Decisions

- Language: C-style C++17 (plain functions and structs, no classes, exceptions, RTTI or threads), one
  static library per game, CMake with presets and Ninja, checks under CTest.
- Fidelity: frame-exact behaviour with the original from the same inputs, at the original 30 Hz. Float
  operations keep the original's order and precision. Not a byte-matching decompilation.
- Vocabulary: this is a **decompilation**; the code is **decompiled**, never "ported". "Port" means a
  future reimplementation, or a controller port.
- Each later game is decompiled by difference from the nearest earlier tree (Revenge, WrestleMania 2000
  and VPW2 from No Mercy; World Tour from Revenge), checked against its own machine code.
- The symbol files are the one place a name, address, type or description lives; headers are generated
  from them and checked by CTest. Names come from evidence; renames are allowed and noted.
- License: MIT for everything we wrote. The decompiled functions express the games' own code and the
  README says so.
- Replays: decomp-dj segments under `games/<id>/replays/` are the one replay format. The earlier trace
  harness and its recordings were removed on 2026-12-14.

## Working rules

- Conventions for the C++ are in `docs/methodology/decomp_conventions.md`, the symbol-file format in
  `docs/methodology/symbol_files.md`, the batch workflow in `docs/methodology/workflow.md`. Each game's
  `README.md` lists what differs for that game.
- Before and after a change: `cmake --preset native && cmake --build --preset native && ctest --preset native`.
  Regenerate what a check says is stale (`gen_globals.py`, `gen_enums.py`, `gen_states.py`,
  `gen_wm_dispatch.py`, `concordance.py`, `status_md.py`, `decomp_status.py`) rather than editing it.
- Work from the code first. Use RAM or an emulator only when the code cannot answer; take the GameFAQs
  guides (`docs/gamefaq/`) at face value for names and move lists.
- Open questions go in `docs/QUESTIONS.md`; when one is answered, record it in its doc and remove it.
- Never commit, push or touch git state on Andrew's behalf.
