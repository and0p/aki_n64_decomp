# WCW/nWo Revenge decompilation

A faithful C-style C++17 translation of the match overlay (ovl_b, text 0x80090000-0x800E2B10) of WCW/nWo
Revenge (US), written by difference from the No Mercy decompilation in `src/nomercy`, as `src/vpw2` was.
Plan and status: `_re_docs/individual_games/wcw_revenge/decomp_plan.md`.

**Nothing here has been run against the game.** The code is checked against the machine code only (a
port and a separate audit per function). The emulator build loads No Mercy only. All 653 overlay
functions are ported, audited and cleaned up (2026-12-10).

## Layout

| File | What |
|------|------|
| `rv_base.h` | basic types, the RDRAM image and `mem_*()`, `RV_UNPORTED` |
| `rv_types.h` | generated from `_re_docs/symbols/revenge/types.h`: `py tools/trace/fields.py --game revenge header src/revenge/rv_types.h` |
| `rv_host.h`, `rv_host.cpp` | the globals the code owns (the records, the handler context globals, the AI pointers) and the host hooks (sound, HUD) |
| `rv_funcs.h` | declarations of every ported function (kept by `tools/decomp/port_integrate.py --game revenge`) |
| `rv_<system>.cpp` | ported functions, in the file their No Mercy counterpart is in (`nm_run.cpp` -> `rv_run.cpp`); `rv_new.cpp` for what has no ported No Mercy counterpart, `rv_unsorted.cpp` for functions not understood yet |

## Conventions

As `src/nomercy` and `src/vpw2`, with these differences:

- A divide by a variable is `RV_DIV(a, b)` / `RV_REM(a, b)` (signed) or `RV_DIVU` / `RV_REMU` (`rv_base.h`): the original's compiler
  checked those divides (`break 7` on a zero divisor, `break 6` on INT32_MIN / -1) and the game stops there, so
  the helpers call `trap()` in the same cases instead of running C++ undefined behaviour. A divide by a constant
  had no check (it became a multiply) and stays a plain `/`.
- Namespace `revenge`, file prefix `rv_`.
- Every function starts with `// N64 0x........: what it does`, and, where it has one, a second line
  `// No Mercy: <name> (0x........)` followed by what differs from it.
- **No handler context.** A state handler is `void state_XX_name()`: it takes no argument and reads
  `g_cur_wrestler`, `g_cur_opponent`, `g_cur_partner`, `g_cur_rec_c`, `g_cur_rec_d`, `g_cur_slot`,
  `g_cur_opp_slot`, `g_cur_buttons` and `g_cur_pressed` (`rv_host.h`), which `wrestler_update` sets.
  The N64 keeps each pointer twice (0x800EB408 and 0x800FAF5C for self, and so on); the host keeps one.
  Where No Mercy reads `ctx->self`, `ctx->rec_a`, `ctx->buttons`, the port reads these.
- Record offsets and flag masks come from this game's machine code. The flag words `flags_hi` /
  `flags_lo` (+0x20 / +0x24) hold bits No Mercy spreads over `flags80`, `location`, `flags88` and
  others, with different values, so a mask is never copied from the No Mercy code.
- Fields `types.h` does not name yet are read with `wf<T>(w, off)` or through the `_unk` arrays, with
  the offset in the code; name them in `types.h` when understood and regenerate `rv_types.h`.
- A sound call is `host_sfx_slot(slot, id)` / `host_sfx(id)`, never a comment.
- Names as in `src/nomercy` and `src/vpw2`: shared addresses from `rv_globals.h` (`A_...`), states and AI modes
  from `rv_state_ids.h` / `rv_ai_mode_ids.h`, value sets and flag bits from `rv_enums.h`, all generated from
  `_re_docs/symbols/revenge/` (`gen_globals.py` / `gen_states.py` / `gen_enums.py --game revenge`). A handler is
  `state_XX_<state name>`, its one-call body the same with `_body`.
- A state or mode number in a function's name: the handlers in `symbols/revenge/states.toml` / `ai.toml`
  carry Revenge's numbers (`state_1E_strike`); a body function named after a No Mercy handler carries No
  Mercy's (`state_22_strike`).

## Tools

- `py tools/sym/sym.py --game revenge code NAME` for pseudocode (the record pointers are typed, so fields
  show by name), `py tools/decomp/mips_dis.py --game revenge NAME` for disassembly.
- `py tools/decomp/pair_groups.py _tools/revenge_port --game revenge` cuts the overlay into porting groups
  with each function's disassembly, pseudocode and No Mercy counterpart.
- `py tools/decomp/port_integrate.py PORT_DIR GROUP ... --game revenge` puts a group's output into the tree;
  `port_report.py PORT_DIR OUT.md --game revenge` writes the port log.
- `py tools/decomp/audit_units.py OUT_DIR --game revenge` cuts the ported files into audit units.
- Build: the `revenge_decomp` library target (`cmake --build --preset native --target revenge_decomp`).
