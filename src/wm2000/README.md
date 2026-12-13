# WWF WrestleMania 2000 decompilation

A faithful C-style C++17 translation of the match overlay (ovl_d, text 0x800E1B90-0x8014C640, 900 functions) of
WWF WrestleMania 2000 (US, V1.2), to be written by difference from the No Mercy decompilation in `src/nomercy`, as
`src/vpw2` and `src/revenge` were. Plan and status: `_re_docs/individual_games/wwf_wrestlemania_2000/decomp_plan.md`.

**Nothing here has been run against the game.** The code is to be checked against the machine code only (a
port and a separate audit per function). Set up 2026-12-11; all 900 functions ported and audited by 2026-12-12 (progress and open points in the plan doc).

## Layout

| File | What |
|------|------|
| `wm_base.h` | basic types, the RDRAM image and `mem_*()`, `WM_UNPORTED` |
| `wm_types.h` | generated from `_re_docs/symbols/wm2000/types.h`: `py tools/trace/fields.py --game wm2000 header src/wm2000/wm_types.h` |
| `wm_host.h`, `wm_host.cpp` | the globals the code owns (the records, the handler context globals, the AI pointers) and the host hooks (sound, HUD) |
| `wm_globals.h` | `A_...` addresses, generated from the `[[data]]` entries of `_re_docs/symbols/wm2000/*.toml` (`py tools/decomp/gen_globals.py --game wm2000`) |
| `wm_enums.h` | value sets and flag bits, generated from `enums.toml` (`gen_enums.py --game wm2000`): 57 namespaces |
| `wm_funcs.h` | declarations of every ported function (kept by `tools/decomp/port_integrate.py --game wm2000`) |
| `wm_<system>.cpp` | ported functions, in the file their No Mercy counterpart is in (`nm_run.cpp` -> `wm_run.cpp`); `wm_new.cpp` for what has no ported counterpart, `wm_unsorted.cpp` for functions not understood yet |

`wm_state_ids.h` / `wm_ai_mode_ids.h`: `state::` / `ai_mode::` names, generated from `state_enum.toml` /
`ai_mode_enum.toml` (`gen_states.py --game wm2000`).

## Conventions

As `src/nomercy` and `src/revenge`, with these differences:

- A divide by a variable is `WM_DIV(a, b)` / `WM_REM(a, b)` (signed) or `WM_DIVU` / `WM_REMU` (`wm_base.h`): the original's compiler
  checked those divides (`break 7` on a zero divisor, `break 6` on INT32_MIN / -1) and the game stops there, so
  the helpers call `trap()` in the same cases instead of running C++ undefined behaviour. A divide by a constant
  had no check (it became a multiply) and stays a plain `/`.
- Namespace `wm2000`, file prefix `wm_`; the symbol files are `_re_docs/symbols/wm2000/` (`--game wm2000` for
  every tool).
- Every function starts with `// N64 0x........: what it does`, and, where it has one, a second line
  `// No Mercy: <name> (0x........)` followed by what differs from it.
- **No handler context** (as in Revenge). `wrestler_update` calls a state handler with no argument; a handler
  is `void state_XX_name()` and reads the globals `wrestler_update` fills each frame: `g_cur_wrestler`,
  `g_cur_opponent`, `g_cur_partner`, `g_cur_rec_c`, `g_cur_rec_d`, the slots `g_cur_slot`, `g_cur_opp_slot`,
  `g_cur_partner_slot`, `g_cur_slot_c`, `g_cur_slot_d`, and the input words `g_cur_buttons`, `g_cur_pressed`,
  `g_cur_in_0a`, `g_cur_in_0c`, `g_cur_in_byte`, `g_cur_stick_x`, `g_cur_stick_y` (`wm_host.h`). On the N64
  they are one block at 0x801588F0 laid out like a packed No Mercy `WrestlerCtx`, each pointer kept once
  (Revenge keeps two copies). Where No Mercy reads `ctx->self`, `ctx->rec_a`, `ctx->slot_a`, `ctx->buttons`,
  the port reads the matching global. The CPU AI's view is `g_ai_cur_block`, `g_ai_self`, `g_ai_opp`.
- Record field names are No Mercy's where the two games' code lines up (`types.h` gives No Mercy's offset and
  the vote counts). `Wrestler` is 1172 bytes (No Mercy's 856), `AiBlock` 108 (No Mercy's 176). Unlike
  Revenge, the flag words line up with No Mercy's one for one (`flags78`, `flags40` (No Mercy's `location` and most of `flags80` in one word), `flags88`, `flags8a`,
  ... each its own field), but a mask is still taken from this game's code, never copied.
- Fields `types.h` does not name yet are read with `wf<T>(w, off)` or through the `_unk` arrays, with the
  offset in the code; name them in `types.h` when understood and regenerate `wm_types.h`.
- A sound call is `host_sfx_slot(slot, id)` / `host_sfx(id)`, never a comment.
- Shared addresses from `wm_globals.h` (`A_...`), states and AI modes by name (`state::`, `ai_mode::`),
  value sets and flag bits from `wm_enums.h` (`flags40::InRing`, `btn::A`). A state or mode number in a
  function's name is WrestleMania 2000's own (from `symbols/wm2000/states.toml` / `ai.toml`); the
  counterpart's name in the `// No Mercy:` line carries No Mercy's.
- Host memory and RDRAM as in Revenge: the records and context globals are host variables; everything else is
  read through `mem_*()` at its N64 address, never through a cast pointer. A function whose parameter points
  into the image takes the address as `u32`. Helpers without an N64 address that several files use are shared
  (declared in `wm_funcs.h`), not `static`.

## Tools

- `py tools/sym/sym.py --game wm2000 code NAME` for pseudocode (the record pointers are typed, so fields show by
  name), `py tools/decomp/mips_dis.py --game wm2000 NAME` for disassembly (record fields named through
  `tools/trace/wm2000_regions.toml`).
- `py tools/decomp/pair_groups.py _tools/wm2000_port --game wm2000` cuts the overlay into porting groups with
  each function's disassembly, pseudocode and No Mercy counterpart.
- `py tools/decomp/port_integrate.py PORT_DIR GROUP ... --game wm2000` puts a group's output into the tree;
  `port_report.py PORT_DIR OUT.md --game wm2000` writes the port log; `_tools/wm2000_port/integrate.sh` does
  both steps the way Revenge's batches did.
- `py tools/decomp/audit_units.py OUT_DIR --game wm2000` cuts the ported files into audit units.
- Build: the `wm2000_decomp` library target (`cmake --build _build/native --target wm2000_decomp`); CTests
  `wm_globals_header` / `wm_enums_header` keep the generated headers in step with the symbol files.
