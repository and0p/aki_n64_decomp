# Virtual Pro Wrestling 2: Oudou Keishou

The decompilation of the match overlay (ovl_d), written by difference from the No Mercy tree: every
function was paired with its No Mercy counterpart, then written against VPW2's own machine code.
Checked against the machine code only; nothing here has been run against the game yet.

## The game

- ROM: Virtual Pro Wrestling 2 - Oudou Keishou (Japan), SHA1 `82dd25a044689eab57ab362fe10c0da6388c217a`.
- Match overlay ovl_d: text `0x800E6AF0`-`0x801515F0`, bss to `0x80175B70`, the overlay holding
  `rng_match`. The layout comes from the ROM's own overlay table (jessetbh made no recomp of VPW2, so
  there is no `functions.toml`; the IDA build finds function starts itself).
- 179 wrestler states (`0x80152130`), 136 CPU AI modes (`0x80152E20`), the main segment at
  `0x80000400`-`0x8004B4C0`, an archive of 13,090 files.

## Status

[STATUS.md](STATUS.md) has the generated counts. The overlay and the main-segment pass were decompiled
and audited in batches (`provenance/decomp_plan.md` records them; `provenance/decomp_log.md` and
`provenance/main_decomp_log.md` hold the per-function notes).

## Layout

| File | What |
|------|------|
| `src/vp_base.h` | basic types, the RDRAM image and `mem_*()`, `VP_UNDECOMPILED`, the divide traps |
| `src/vp_types.h` | generated from `symbols/types.h`: `py tools/decomp/fields.py --game vpw2 header games/vpw2/src/vp_types.h` |
| `src/vp_host.h`, `vp_host.cpp` | the globals the code owns and the host hooks (sound, HUD) |
| `src/vp_globals.h`, `vp_enums.h`, `vp_state_ids.h`, `vp_ai_mode_ids.h` | generated from `symbols/` (`gen_globals.py`, `gen_enums.py`, `gen_states.py --game vpw2`) |
| `src/vp_funcs.h` | declarations of every decompiled function |
| `src/vp_<system>.cpp` | the functions, in the file their No Mercy counterpart is in (`nm_run.cpp` -> `vp_run.cpp`). Functions without a counterpart were sorted into these files on 2026-12-20: most by an identical or similar name in an already-sorted file or by the files of their neighbours in address order (about 7 in 100 of the neighbour placements are expected to be wrong), the last 300 or so by their callers and what they do. `vp_new.cpp` and `vp_unsorted.cpp` (and their `main_` forms) exist only while a new batch is being integrated |
| `src/vp_main_*.cpp` | the main segment, as No Mercy's |
| `symbols/` | the symbol files (`symbols/README.md`) |
| `docs/` | the notes (below) |
| `provenance/` | records of how the decompilation was made: the batch plan, per-function logs, audits. Not needed to read the code |
| `regions.toml` | the RAM regions a recording would hold |

## Conventions

The shared ones are in [docs/methodology/decomp_conventions.md](../../docs/methodology/decomp_conventions.md).
Specific to this tree:

- Namespace `vpw2`, file prefix `vp_`. Every function's second header line is `// No Mercy: <name>
  (0x........)` followed by what differs.
- State handlers take a context, as No Mercy's do.
- No Mercy's `location` and most of its `flags80` are one word here (`flags5c`) with different bit values.
- A function that does what its No Mercy pair does has that function's name; the same goes for states,
  modes, fields, globals and bits.

## Docs

`docs/README.md` (the index by topic, shared with the other games; ROM identity, the overlay table and
memory layout, landmarks, the archive, tooling), `states_and_modes.md` (every state and AI mode beside the No Mercy entry it lines
up with), `anim_tags.json`.

`provenance/` holds `decomp_plan.md` (the batches), `decomp_log.md` and `main_decomp_log.md`
(per-function notes, including each function's differences from No Mercy), and `handlers_read.toml`
(handlers read from the code; an input of `tools/sym/table_symbols.py`).

## Tools

- `py tools/sym/sym.py --game vpw2 code NAME` for pseudocode, `py tools/decomp/mips_dis.py --game vpw2 NAME`
  for disassembly; IDA build `py tools/sym/build.py --game vpw2 --ida`.
- `py tools/decomp/pair_groups.py OUT_DIR --game vpw2`, `decomp_integrate.py`, `decomp_report.py`,
  `audit_units.py --game vpw2`: the batch tools (`docs/methodology/workflow.md`).
- `py tools/rom/vpw2_models.py` builds the animation previewer page for this game (output under `_local/viewer/`).
- Build: `cmake --build --preset native --target vpw2_decomp`.
