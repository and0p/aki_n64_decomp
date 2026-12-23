# WCW vs. nWo: World Tour

The decompilation of the match overlay (ovl_b), written by difference from the Revenge tree (itself
written from No Mercy's): every function was paired with its Revenge counterpart, then written against
World Tour's own machine code. Checked against the machine code only; nothing here has been run against
the game yet. World Tour is the first game in the series and the one the reverse engineering started on,
so its `docs/` hold the earliest and widest system notes.

## The game

- ROM: WCW vs. nWo - World Tour (USA), SHA1 `5ad2d8359058c8bb71f08e3d3433b7a50d3bb645`.
- Match overlay ovl_b: text `0x80090000`-`0x800E5F70`, bss to `0x800F8AC0` (ovl_a shares the range).
- 120 wrestler states (`0x800E723C`), 48 CPU AI modes (`0x800E7AE0`), the main segment at
  `0x80000400`-`0x800393F0` in ROM terms, an archive of 5,498 files.
- **Compiled without optimisation.** Arguments and locals live on the stack and every statement reloads
  what it reads, so the asm follows the C source statement by statement and the load widths show the
  declared types. It does not line up with Revenge's optimised code instruction by instruction: the
  decompilation is by behaviour, checked against this game's asm.

## Status

[STATUS.md](STATUS.md) has the generated counts. Set up 2026-12-10; all 585 overlay functions were
decompiled and audited by 2026-12-11, then consolidated (names, enums, fields, shared addresses, flag
bits, readability; `provenance/decomp_plan.md`, Consolidation section) and the main segment followed.
`provenance/decomp_log.md` and `provenance/main_decomp_log.md` hold the per-function notes.

## Layout

| File | What |
|------|------|
| `src/wt_base.h` | basic types, the RDRAM image and `mem_*()`, `WT_UNDECOMPILED`, the divide traps |
| `src/wt_types.h` | generated from `symbols/types.h`: `py tools/decomp/fields.py --game worldtour header games/worldtour/src/wt_types.h` |
| `src/wt_host.h`, `wt_host.cpp` | the globals the code owns (the records, the handler context globals, the AI pointers) and the host hooks (sound, HUD) |
| `src/wt_globals.h`, `wt_enums.h` (39 namespaces, including `ap::`, the anim-player byte offsets), `wt_state_ids.h`, `wt_ai_mode_ids.h` | generated from `symbols/` (`gen_globals.py`, `gen_enums.py`, `gen_states.py --game worldtour`) |
| `src/wt_funcs.h` | declarations of every decompiled function (kept by `tools/decomp/decomp_integrate.py --game worldtour`) |
| `src/wt_<system>.cpp` | the functions, in the file their Revenge counterpart is in (`rv_run.cpp` -> `wt_run.cpp`). Functions without a counterpart were sorted into these files on 2026-12-20: most by an identical or similar name in an already-sorted file or by the files of their neighbours in address order (about 7 in 100 of the neighbour placements are expected to be wrong), the last 300 or so by their callers and what they do. `wt_new.cpp` and `wt_unsorted.cpp` (and their `main_` forms) exist only while a new batch is being integrated |
| `src/wt_main_*.cpp` | the main segment, as the others' |
| `symbols/` | the symbol files (`symbols/README.md` describes the shared format in full) |
| `docs/` | the system notes (below) |
| `provenance/` | records of how the decompilation was made: the batch plan, per-function logs, audits. Not needed to read the code |
| `regions.toml` | the RAM regions a recording would hold |

## Conventions

The shared ones are in [docs/methodology/decomp_conventions.md](../../docs/methodology/decomp_conventions.md).
Specific to this tree:

- Namespace `wt`, file prefix `wt_`. Every function's second header line is `// Revenge: <name>
  (0x........)` followed by what differs.
- **No handler context** (as in Revenge). A state handler is `void state_XX_name()`: it takes no argument
  and reads `g_cur_wrestler`, `g_cur_opponent`, `g_cur_rec_c`, `g_cur_rec_d`, `g_cur_slot`,
  `g_cur_opp_slot`, `g_cur_far`, `g_cur_buttons` and `g_cur_pressed` (`wt_host.h`), which
  `wrestler_update` sets. The N64 keeps each pointer twice (`0x800F1680` and `0x800F1670` for self); the
  host keeps one. The host names are Revenge's: World Tour's symbol `g_cur_partner` is the record of
  +0x341 (`pair_other`), Revenge's `g_cur_rec_c`, so the host calls it that; there is no pointer to the
  tag partner's record, only its index `Wrestler.partner` and its flags `partner_flags`.
- Record field names are Revenge's (mostly No Mercy's) where the two games' code lines up (`types.h`
  gives Revenge's offset and the name World Tour's docs used before). `anim_player` and `move_params`
  are byte arrays as in Revenge; their layouts are `AnimPlayer` and `MoveParams` in `wt_types.h`, and
  `move` (+0x398) is MoveParams' flags word.
- The flag words `flags_hi` / `flags_lo` are at +0x18 / +0x1C (+0x20 / +0x24 in Revenge) with other bit
  values (CPU-controlled is `flags_lo` 1 here, 4 in Revenge).
- The state and mode names were given by lining World Tour's tables up with Revenge's and are not all
  checked: a `state::` name is used only where its value is the number in the asm. A state or mode number
  in a function's name is World Tour's own (`state_28_down`); the counterpart's name in the `// Revenge:`
  line carries Revenge's.

## Docs

`docs/README.md` (the index by topic, shared with the other games, and what each page holds),
`match_state.md` (the in-match RAM layout), `moves.md` (move sets, the 24-byte move record, the
animation lookup, the archive loader), `animation_states.md`, `grapples.md`, `match_options.md`,
`movement.md`, `arena.md`, `frame_loop.md`, `strikes.md`, `knockdown.md`, `ai.md`, `tag_team.md`,
`outside_ring.md`, `body_parts.md`, `match_end.md`, `ida_database.md` (building the IDA database),
`states_and_modes.md` (every state and AI mode beside the Revenge entry it lines up with),
`anim_tags.json` (Andrew's hand tags for the generic animations 2901-3027).

`provenance/` holds `decomp_plan.md` (the batches and the consolidation passes), `decomp_log.md` and
`main_decomp_log.md` (per-function notes).

## Tools

- `py tools/sym/sym.py --game worldtour code NAME` for pseudocode (the record pointers are typed, so fields
  show by name), `py tools/decomp/mips_dis.py --game worldtour NAME` for disassembly; IDA build
  `py tools/sym/build.py --game worldtour --ida` (`tools/ida/worldtour_build_idb.py`).
- `py tools/decomp/pair_groups.py _local/wt_decomp --game worldtour` (`--src` defaults to `revenge` for
  this game), `decomp_integrate.py`, `decomp_report.py`, `audit_units.py --game worldtour`: the batch tools
  (`docs/methodology/workflow.md`); `_local/wt_decomp/integrate.sh` runs the integrate and report steps together.
- `py tools/rom/worldtour_models.py ROM roster|anim|viewer` reads the models and animations and builds the
  previewer page; `py tools/rom/worldtour_ai.py ROM OUT.json` dumps the CPU AI tables; `tools/rom/aki_archive.py`
  unpacks the archive.
- Build: `cmake --build --preset native --target worldtour_decomp`.
