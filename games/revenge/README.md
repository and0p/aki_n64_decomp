# WCW/nWo Revenge

The decompilation of the match overlay (ovl_b), written by difference from the No Mercy tree: every
function was paired with its No Mercy counterpart, then written against Revenge's own machine code.
Checked against the machine code only; nothing here has been run against the game yet.

## The game

- ROM: WCW/nWo Revenge (USA), SHA1 `e1711a2511394b9357b5f1ac8ca5cc17bd674836`.
- Match overlay ovl_b: text `0x80090000`-`0x800E2B10`, data to `0x800E77B0`, bss to `0x800FAFA0`
  (ovl_a, the other overlay, shares the address range).
- 146 wrestler states (`0x800E2FF0`), 62 CPU AI modes (`0x800E3660`), a 944-byte `Wrestler` record,
  the main segment at `0x80000400`-`0x8003BB70`.

## Status

[STATUS.md](STATUS.md) has the generated counts. All 653 overlay functions were decompiled, audited and
cleaned up by 2026-12-10, and the main segment followed; `provenance/decomp_plan.md` records the batches and
the consolidation passes, `provenance/decomp_log.md` and `provenance/main_decomp_log.md` the per-function notes.

## Layout

| File | What |
|------|------|
| `src/rv_base.h` | basic types, the RDRAM image and `mem_*()`, `RV_UNDECOMPILED`, the divide traps |
| `src/rv_types.h` | generated from `symbols/types.h`: `py tools/decomp/fields.py --game revenge header games/revenge/src/rv_types.h` |
| `src/rv_host.h`, `rv_host.cpp` | the globals the code owns (the records, the handler context globals, the AI pointers) and the host hooks (sound, HUD) |
| `src/rv_globals.h`, `rv_enums.h`, `rv_state_ids.h`, `rv_ai_mode_ids.h` | generated from `symbols/` (`gen_globals.py`, `gen_enums.py`, `gen_states.py --game revenge`) |
| `src/rv_funcs.h` | declarations of every decompiled function (kept by `tools/decomp/decomp_integrate.py --game revenge`) |
| `src/rv_<system>.cpp` | the functions, in the file their No Mercy counterpart is in (`nm_run.cpp` -> `rv_run.cpp`). Functions without a counterpart were sorted into these files on 2026-12-20: most by an identical or similar name in an already-sorted file or by the files of their neighbours in address order (about 7 in 100 of the neighbour placements are expected to be wrong), the last 300 or so by their callers and what they do. `rv_new.cpp` and `rv_unsorted.cpp` (and their `main_` forms) exist only while a new batch is being integrated |
| `src/rv_main_*.cpp` | the main segment, as No Mercy's |
| `symbols/` | the symbol files (`symbols/README.md`: which came from World Tour, which from No Mercy) |
| `docs/` | the system notes (below) |
| `provenance/` | records of how the decompilation was made: the batch plan, per-function logs, audits. Not needed to read the code |
| `regions.toml` | the RAM regions a recording would hold |

## Conventions

The shared ones are in [docs/methodology/decomp_conventions.md](../../docs/methodology/decomp_conventions.md).
Specific to this tree:

- Namespace `revenge`, file prefix `rv_`. Every function's second header line is `// No Mercy: <name>
  (0x........)` followed by what differs.
- **No handler context.** A state handler is `void state_XX_name()`: it takes no argument and reads
  `g_cur_wrestler`, `g_cur_opponent`, `g_cur_partner`, `g_cur_rec_c`, `g_cur_rec_d`, `g_cur_slot`,
  `g_cur_opp_slot`, `g_cur_buttons` and `g_cur_pressed` (`rv_host.h`), which `wrestler_update` sets.
  The N64 keeps each pointer twice (`0x800EB408` and `0x800FAF5C` for self, and so on); the host keeps
  one. Where No Mercy reads `ctx->self`, `ctx->rec_a`, `ctx->buttons`, this tree reads these.
- The flag words `flags_hi` / `flags_lo` (+0x20 / +0x24) hold bits No Mercy spreads over `flags80`,
  `location`, `flags88` and others, with different values.
- A state or mode number in a function's name: the handlers in `symbols/states.toml` / `ai.toml` carry
  Revenge's numbers (`state_1E_strike`); a body function named after a No Mercy handler carries No
  Mercy's (`state_22_strike`). A handler's one-call body is the handler's name with `_body`.

## Docs

`docs/README.md` (the index by topic, shared with the other games; Revenge compared with World Tour: tooling, memory layout, landmarks),
`states.md`, `wrestler.md`, `strikes.md`, `weapons.md`, `matches.md` (match types, falls, run-ins,
battle royal), `ai.md`, `moves.md`, `controls.md`, `models.md` (attires, palette recolouring),
`arena.md`, `states_and_modes.md` (every state and AI mode beside the No Mercy entry it lines up
with).

`provenance/` holds `decomp_plan.md` (the batches and consolidation passes), `decomp_log.md` and
`main_decomp_log.md` (per-function notes), and `handlers_wt.toml` (the World Tour line-up that
named the handlers first).

## Tools

- `py tools/sym/sym.py --game revenge code NAME` for pseudocode (the record pointers are typed, so fields
  show by name), `py tools/decomp/mips_dis.py --game revenge NAME` for disassembly.
- `py tools/decomp/pair_groups.py _local/revenge_decomp --game revenge` cuts the overlay into groups with
  each function's disassembly, pseudocode and No Mercy counterpart; `decomp_integrate.py` puts a group's
  output into the tree; `decomp_report.py` writes the log; `audit_units.py --game revenge` cuts the tree
  into audit units.
- Build: `cmake --build --preset native --target revenge_decomp`.
