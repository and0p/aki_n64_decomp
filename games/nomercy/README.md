# WWF No Mercy

The decompilation of the match overlay (ovl_e) and the main-segment code it depends on. This is the
first and most complete of the five trees: it set the conventions the others follow, and it is the only
one that has been run frame by frame against emulator recordings. The other overlays (ovl_a, the menus
and attract; ovl_c, the story and create modes) have been read and translated too but are outside the
build.

## The game

- ROM: WWF No Mercy (USA) Rev 1 (also called Rev A), SHA1 `91cee3d096f4a76644d8b35b9aead6448909abd1`.
  Rev 0 is not used; its addresses differ.
- Match overlay ovl_e: text `0x800D9960`-`0x80144670`, bss to `0x8016B9F0`. ovl_a and ovl_c load at the
  same addresses, so a `0x800Dxxxx`-`0x8014xxxx` address names a different function in each.
- 211 wrestler states (`g_state_handlers`, `0x80144CF0`), 145 CPU AI modes (`g_ai_modes`, `0x80145A10`),
  an 856-byte `Wrestler` record, four slots, the main segment at `0x80000400`-`0x80026BE0`.

## Status

[STATUS.md](STATUS.md) has the generated counts. In short: the whole match overlay and most of the main
segment are decompiled; a singles match from the lock-up to the results, strikes, grapples, holds, pins,
tag matches, the count-out and time limit, and the CPU's situation classes and deciders replayed exactly
against recordings before the trace harness was retired (2026-12-14). The remaining `NM_UNDECOMPILED`
stops are in paths no recording reached (some lock-up kinds, double teams, the cage, objects, the tag /
elimination / multi-fall results, the end replay). `provenance/static_audit.md` lists the renaming passes;
`docs/state_graph.md` is the generated per-state and per-mode summary.

## Layout

| File | What |
|------|------|
| `src/nm_base.h` | basic types, the RDRAM image and `mem_*()`, `NM_UNDECOMPILED`, the divide traps |
| `src/nm_types.h` | generated from `symbols/types.h`: `py tools/decomp/fields.py --game nomercy header games/nomercy/src/nm_types.h` |
| `src/nm_state.h`, `nm_host.h`, `nm_host.cpp` | the host variables the code owns, `state_import()` / `state_export()`, and the host hooks (HUD, sound, rope shapes, frame events, the ROM's animation stream) |
| `src/nm_globals.h`, `nm_enums.h`, `nm_state_ids.h`, `nm_ai_mode_ids.h` | generated from `symbols/` (`gen_globals.py`, `gen_enums.py`, `gen_states.py`) |
| `src/nm_funcs.h` | declarations of every decompiled function |
| `src/nm_<system>.cpp` | the match overlay by system: `frame` (match_tick's play phase, run-ins, the pin count, the clocks), `wrestler` (the update passes, state setters), `stand`, `walk`, `run`, `bounds`, `anim`, `model`, `strike`, `grapple`, `down`, `hold`, `tag`, `ai`, `aerial`, `ladder`, `counter`, `object`, `camera*`, `hud*`, `match`, `pause`, `results`, `replay_rec` (the instant-replay recorder), `rng`, `math`, `strings`, `uncategorized`, `todo` |
| `src/nm_main_*.cpp` / `.h` | the main segment: boot, scene, graphics and audio front ends, save, pads, wrestler data, text, attires, textures, models and model nodes, animation set-up, arenas, scenery, ring, ropes, objects, props, music |
| `src/nm_libultra.h`, `nm_libultra.cpp` | the library boundary (libultra, the music library, bcopy / bzero), stopping at `NM_UNDECOMPILED`; `nm_main_undecompiled.h` holds the stops for other overlays' code |
| `src/nm_ovla_*.cpp`, `nm_ovlc_*.cpp` | the menu / attract and story / create overlays: translated, not built, not checked against recordings |
| `symbols/` | the symbol files (see `symbols/README.md` for the keys this game adds) |
| `docs/` | the system notes (below) |
| `provenance/` | records of how the decompilation was made: the batch plan, per-function logs, audits. Not needed to read the code |
| `replays/` | decomp-dj input replays: `config.toml` (ROM hash, core build) and `segments/` |
| `regions.toml` | the RAM regions a recording holds, with the comparison rule per field |

## Conventions

The shared ones are in [docs/methodology/decomp_conventions.md](../../docs/methodology/decomp_conventions.md).
This tree is the reference for them; specific to it:

- Namespace `nm`, file prefix `nm_`. State handlers take a `WrestlerCtx *ctx` (the game keeps one per
  slot); the later games' handlers take none.
- Every `[[data]]` entry inside a recorded region is compared exactly by the parity tools; one the
  decomp cannot match (written by code it leaves to the host) gets an `unknown` rule in `regions.toml`.
- The animation keyframes are streamed from the ROM through the host (`rom_read`), as the original DMAs them.
- Function names were checked against the code on 2026-12-09 (renames listed at the end of
  `provenance/static_audit.md`).

## Docs

`docs/README.md` (No Mercy compared with Revenge: ROM, tooling, memory layout, landmarks, engine
changes), `frame_loop.md`, `movement.md`, `strikes.md`, `grapples.md`, `pins_and_holds.md`,
`damage_and_spirit.md`, `match_rules.md`, `ai.md`, `objects_and_weapons.md`, `animation_data.md`,
`wrestler_models.md`, `shared_addresses.md` (every named address), `state_graph.md` (generated),
`anim_tags.json` (Andrew's hand tags for the
generic animations, used to name states and check the code).

`provenance/static_audit.md` records the instruction-by-instruction audit and the renaming passes.
`provenance/annotation_review.md` records the check of names and comments against recorded calls (75 functions so far).

## Tools

- `py tools/sym/sym.py --game nomercy code NAME` for pseudocode, `py tools/decomp/mips_dis.py NAME` for disassembly.
- `py tools/decomp/hr_draft.py NAME` prints a first draft of a function in the house style from the pseudocode.
- `py tools/decomp/static_checks.py --gate` (the CTest case `static_checks`): every state, AI-mode and
  animation constant the decomp sets against the machine code, the IDA function bounds, the prototypes and
  the `types.h` field widths; `--write-facts` refreshes the symbols' `gen_*` keys, `--dossier` the state graph.
- `py tools/decomp/decomp_status.py [--protos]` writes each tagged function's file, completeness and
  prototype into its symbol entry.
- `py tools/decomp/audit_units.py OUT_DIR` cuts the tree into audit units; `audit_apply.py` applies an audit.
- `py tools/decomp/ovl_tool.py` reads the other overlays (their own IDA builds: `nomercy_build_idb.py --overlay a|c`).
- Build: `cmake --build --preset native --target nomercy_decomp`.
