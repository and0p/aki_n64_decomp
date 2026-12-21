# How a game gets decompiled

The same steps were run for each of the five games. A game is decompiled **by difference** from the
nearest earlier tree (Revenge, WrestleMania 2000 and VPW2 from No Mercy; World Tour from Revenge): the
matchers pair its functions with the other game's, the decomp agent gets both the machine code and the
counterpart's C++, and writes this game's function against its own asm.

## 1. Set the game up

1. Add it to `tools/sym/games.py` (title, match overlay range, state and AI-mode tables, file prefix,
   namespace, the game it is derived from).
2. Write `tools/ida/<game>_build_idb.py` (the ROM's segments laid out at their N64 addresses; function
   starts from `games/<game>/symbols/functions.toml`) and run `py tools/sym/build.py --game <game> --ida`.
3. Name the landmarks by hand in `symbols/match.toml` (`rng_match`, the state and AI-mode tables, the
   functions calling through them).
4. Carry names across: `match_games.py` (identical machine code), `match_consts.py` (constant sets),
   `match_calls.py` (the call graph), merged by `merge_carry.py` into `from_<other>.toml`;
   `align_tables.py` and `table_symbols.py` line the state and AI-mode tables up and write `states.toml`
   / `ai.toml`; `map_fields.py` and `fields_header.py` draft `types.h` from the paired functions.
5. Create the tree: `games/<game>/src/` with `<prefix>_base.h`, `<prefix>_host.*`, `<prefix>_funcs.h`,
   the generated headers, and `games/<game>/CMakeLists.txt`.

## 2. Decompile in batches

1. `py tools/decomp/pair_groups.py OUT_DIR --game <game>` cuts the overlay into groups of related
   functions, each with its disassembly (`mips_dis.py`), Hex-Rays pseudocode (`sym.py code`) and the
   counterpart's C++. The briefs the agents read (`PORT.md`, `AUDIT.md`, `FIX.md`) sit beside the groups
   in the git-ignored `_local/<game>_decomp/`.
2. A decomp agent writes each group's functions in the house style (`decomp_conventions.md`), checked
   against this game's asm instruction by instruction, and reports what differs from the counterpart,
   what it could not name and what it doubts.
3. `py tools/decomp/decomp_integrate.py OUT_DIR GROUP ... --game <game>` puts a group into the tree (the
   file its counterpart is in; `<prefix>_new.cpp` for what has no counterpart, `<prefix>_unsorted.cpp`
   for what is not understood) and keeps `<prefix>_funcs.h` current.
4. A second agent audits each unit (`py tools/decomp/audit_units.py OUT_DIR --game <game>` cuts the
   written files into packets with the asm) and a verifier checks the audit; `audit_apply.py` applies
   the agreed fixes.
5. `py tools/decomp/decomp_report.py OUT_DIR games/<game>/provenance/decomp_log.md --game <game>` writes the
   per-function notes (differences, doubts, fields to name, questions) that stay with the game.

Batches of 8 to 12 groups, each fully audited before the next, worked well. The main segment (boot,
scene, graphics and audio front ends, pads, models, arenas) is a second pass with the same tools
(`main_closure.py` lists the main-segment functions the overlay depends on).

## 3. Consolidate

After the functions are in: name the value sets, flag bits and shared addresses (`enums.toml`,
`[[data]]`, the generated headers), fix the field names `types.h` got wrong, make the locals and
headers readable, and prove each renaming pass changed no object code with `codegen_diff.py`. For No
Mercy, `static_checks.py --gate` compares every state, AI-mode and animation constant the decomp sets
with the machine code and fails on a new contradiction; `--write-facts` records what the machine code
sets, and `--dossier` writes the state graph.

## 4. Keep it honest

- `decomp_status.py` writes each function's `decomp` / `decompiled` / `validated` keys from the tags.
- `status_md.py` writes `STATUS.md` and the README table; `concordance.py` the five-game table.
- `ctest --preset native` checks that every generated file is current.
- Open questions go in `docs/QUESTIONS.md`, grouped by how to settle them; when one is answered, record
  it in its doc and remove it.

## 5. Check against the game

No Mercy's decomp has been run frame by frame against emulator recordings (672 overlay functions carry
`validated = "recording"`). That harness was removed on 2026-12-14; its replacement is built on the
decomp-dj input replays (`games/<game>/replays/`). The other four games are checked against their machine code only
until dj runs their ROMs.
