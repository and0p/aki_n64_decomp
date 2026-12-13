# WCW vs. nWo: World Tour decompilation

A faithful C-style C++17 translation of the match overlay (ovl_b, text 0x80090000-0x800E5F70) of WCW vs. nWo:
World Tour (US), to be written by difference from the Revenge decompilation in `src/revenge`, as `src/revenge` was
from `src/nomercy`. Plan and status: `_re_docs/individual_games/wcw_world_tour/decomp_plan.md`.

**Nothing here has been run against the game.** The code is to be checked against the machine code only (a
port and a separate audit per function). Set up 2026-12-10; all 585 functions ported and audited by 2026-12-11,
then consolidated (names, enums, fields, shared addresses, flag bits, readability; see the plan's Consolidation
section).

## Layout

| File | What |
|------|------|
| `wt_base.h` | basic types, the RDRAM image and `mem_*()`, `WT_UNPORTED` |
| `wt_types.h` | generated from `_re_docs/symbols/wcw/types.h`: `py tools/trace/fields.py --game wcw header src/wt/wt_types.h` |
| `wt_host.h`, `wt_host.cpp` | the globals the code owns (the records, the handler context globals, the AI pointers) and the host hooks (sound, HUD) |
| `wt_globals.h` | `A_...` addresses, generated from the `[[data]]` entries of `_re_docs/symbols/wcw/*.toml` (`py tools/decomp/gen_globals.py --game wcw`) |
| `wt_state_ids.h`, `wt_ai_mode_ids.h` | `state::` / `ai_mode::` names, generated from `state_enum.toml` / `ai_mode_enum.toml` (`gen_states.py --game wcw`) |
| `wt_enums.h` | value sets and flag bits, generated from `enums.toml` (`gen_enums.py --game wcw`): 39 namespaces, including `ap::` (anim-player byte offsets) |
| `wt_funcs.h` | declarations of every ported function (kept by `tools/decomp/port_integrate.py --game wcw`) |
| `wt_<system>.cpp` | ported functions, in the file their Revenge counterpart is in (`rv_run.cpp` -> `wt_run.cpp`); `wt_new.cpp` for what has no ported Revenge counterpart, `wt_unsorted.cpp` for functions not understood yet |

## Conventions

As `src/revenge` (and through it `src/nomercy`), with these differences:

- A divide by a variable is `WT_DIV(a, b)` / `WT_REM(a, b)` (signed) or `WT_DIVU` / `WT_REMU` (`wt_base.h`): the original's compiler
  checked those divides (`break 7` on a zero divisor, `break 6` on INT32_MIN / -1) and the game stops there, so
  the helpers call `trap()` in the same cases instead of running C++ undefined behaviour. A divide by a constant
  had no check (it became a multiply) and stays a plain `/`.
- Namespace `wt`, file prefix `wt_`; the symbol files are `_re_docs/symbols/wcw/` (`--game wcw` for every tool).
- Every function starts with `// N64 0x........: what it does`, and, where it has one, a second line
  `// Revenge: <name> (0x........)` followed by what differs from it.
- **World Tour is compiled without optimisation.** Arguments and locals live on the stack and every statement
  reloads what it reads, so the asm follows the C source statement by statement and the load widths show the
  declared types. The code does not line up with Revenge's optimised code instruction by instruction: a port
  is by behaviour, checked against this game's asm.
- **No handler context** (as in Revenge). A state handler is `void state_XX_name()`: it takes no argument and
  reads `g_cur_wrestler`, `g_cur_opponent`, `g_cur_rec_c`, `g_cur_rec_d`, `g_cur_slot`, `g_cur_opp_slot`,
  `g_cur_far`, `g_cur_buttons` and `g_cur_pressed` (`wt_host.h`), which `wrestler_update` sets. The N64 keeps
  each pointer twice (0x800F1680 and 0x800F1670 for self, and so on); the host keeps one. The host names are
  Revenge's: World Tour's symbol `g_cur_partner` is the record of +0x341 (`pair_other`), Revenge's
  `g_cur_rec_c`, so the host calls it that; there is no pointer to the tag partner's record (Revenge's
  `g_cur_partner`), only its index `Wrestler.partner` and its flags `partner_flags`.
- Record field names are Revenge's (mostly No Mercy's) where the two games' code lines up (`types.h` gives
  Revenge's offset and the name World Tour's docs used before). `anim_player` and `move_params` are byte
  arrays as in Revenge; their layouts are `AnimPlayer` and `MoveParams` in `wt_types.h`, and `move` (+0x398) is
  MoveParams' flags word.
- Record offsets and flag masks come from this game's machine code. The flag words `flags_hi` / `flags_lo` are
  at +0x18 / +0x1C (+0x20 / +0x24 in Revenge) with other bit values (CPU-controlled is `flags_lo` 1 here, 4 in
  Revenge), so a mask is never copied from the Revenge code.
- Fields `types.h` does not name yet are read with `wf<T>(w, off)` or through the `_unk` arrays, with the
  offset in the code; name them in `types.h` when understood and regenerate `wt_types.h`.
- A sound call is `host_sfx_slot(slot, id)` / `host_sfx(id)`, never a comment.
- Names as in `src/revenge`: shared addresses from `wt_globals.h` (`A_...`), states and AI modes from
  `wt_state_ids.h` / `wt_ai_mode_ids.h`, value sets and flag bits from `wt_enums.h`, all generated from
  `_re_docs/symbols/wcw/`. The state and mode names were given by lining World Tour's tables up with Revenge's
  and are not checked yet: a `state::` name is used only where its value is the number in the asm. Value sets
  and flag bits other than the buttons are numbers with a comment until the consolidation passes name them.
- A state or mode number in a function's name is World Tour's own (`state_28_down`, from
  `symbols/wcw/states.toml`); the counterpart's name in the `// Revenge:` line carries Revenge's.
- Host memory and RDRAM as in Revenge: the records and context globals are host variables; everything else is
  read through `mem_*()` at its N64 address, never through a cast pointer. A function whose parameter points
  into the image takes the address as `u32`. Helpers without an N64 address that several files use are shared
  (declared in `wt_funcs.h`), not `static`.

## Tools

- `py tools/sym/sym.py --game wcw code NAME` for pseudocode (the record pointers are typed, so fields show by
  name), `py tools/decomp/mips_dis.py --game wcw NAME` for disassembly.
- `py tools/decomp/pair_groups.py _tools/wt_port --game wcw` cuts the overlay into porting groups with each
  function's disassembly, pseudocode and Revenge counterpart (`--src` defaults to `revenge` for this game,
  `tools/sym/games.py`).
- `py tools/decomp/port_integrate.py PORT_DIR GROUP ... --game wcw` puts a group's output into the tree;
  `port_report.py PORT_DIR OUT.md --game wcw` writes the port log; `_tools/wt_port/integrate.sh` does both
  steps the way Revenge's batches did.
- `py tools/decomp/audit_units.py OUT_DIR --game wcw` cuts the ported files into audit units.
- Build: the `wt_decomp` library target (`cmake --build --preset native --target wt_decomp`); CTests
  `wt_globals_header` / `wt_enums_header` keep the generated headers in step with the symbol files.
