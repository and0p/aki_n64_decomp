# How the decompilations are written

The five trees under `games/<game>/src/` follow one set of conventions. No Mercy's tree set them; the
other four were written by difference from an earlier tree and add a few of their own, listed in each
game's `README.md`.

## What a decompilation is here

A faithful, annotated translation of the game's match code into C-style C++17: plain functions and
structs, no classes, exceptions, RTTI or threads, float operations in the original's order (single
precision where the game uses it, double where it converts). The goal is frame-exact behaviour, not
byte-identical machine code: the C++ is never compiled back and compared with the ROM. It is checked
against the machine code function by function, and for No Mercy also against emulator recordings.

Everything a host would supply (graphics, sound, the HUD, the ROM's files) is behind host calls, so the
code describes the game's logic and nothing else.

## One function per original function

- Every function carries the original's name from the symbol files and a tag `// N64 0x800E5890` on its
  first line, followed by a one-line summary. Where the function was written by difference from an
  earlier game's, a second line names that counterpart: `// No Mercy: <name> (0x........)` and what differs.
- The body's header comment is one `// - ` line per step, case or branch, in the order the code takes them.
- A path not translated yet calls `NM_UNDECOMPILED("what")` (`VP_`, `RV_`, `WT_`, `WM_` in the other trees).
  It stops the program and names the spot, so a replay that reaches one says exactly what is missing.
- `py tools/decomp/decomp_status.py` reads the tags and writes each function's file into its symbol
  entry (`decomp`), with `decompiled = "full"` or `"partial"` (an undecompiled guard is left inside).

## Divide traps

A divide by a variable is `NM_DIV(a, b)` / `NM_REM(a, b)` (signed) or `NM_DIVU` / `NM_REMU` (`*_base.h`).
The original's compiler checked those divides (`break 7` on a zero divisor, `break 6` on INT32_MIN / -1)
and the game stops there, so the helpers call `trap()` in the same cases instead of running C++
undefined behaviour. A divide by a constant had no check (it became a multiply) and stays a plain `/`.

## State: host variables and the RDRAM image

- The structs the code works on (`Wrestler`, `InputSlot`, `Pad`, ...) are generated from the symbol
  files' `types.h` into `<prefix>_types.h` with the N64 offsets (checked by `static_assert`) and host
  byte order: `py tools/decomp/fields.py --game G header games/G/src/<prefix>_types.h`.
- The globals the code uses all the time are host variables (`<prefix>_host.h`); everything else (the
  overlay's tables, the collision walls, the move sets, the attribute records, animation records) stays
  in an N64-order image of RDRAM read with `mem_*()` at its N64 address, never through a cast pointer. A
  function whose parameter points into the image takes the address as `u32`.
- `state_import()` / `state_export()` move the host variables to and from the image, so a run can start
  from a RAM snapshot and write back the regions a recording holds (`games/G/regions.toml`).
- Never read or write a host variable's address with `mem_*()`: between import and export the image holds last
  frame's value, and the export overwrites what was written there. Use the variable (`g_phase_wait`, not
  `mem_s32(A_PHASE_WAIT)`).
- A field `types.h` does not name yet is read with `mem_*()` on the record's address, `wf<T>(w, off)` or
  through the `_unk` arrays, with the offset in the code. Name it in `types.h` when understood and
  regenerate the header, so the reverse-engineering notes grow with the decompilation.

## Named addresses, values and bits

- An address two or more functions use has one name, kept with its type and description in the symbol
  files (`[[data]]`) and generated into `<prefix>_globals.h` by `gen_globals.py` (a CTest case checks the
  two agree). Code writes `mem_u32(A_NAME + 4 * slot)`, never the bare address and never a local name for
  it; a host variable's RDRAM address is `A_` plus its name without `g_`. An address one function uses
  stays local to it, as do plain values such as 0 and 1.
- Small value sets the code compares and stores (options, ring sides, corners, the eight directions,
  controller buttons `btn::A`, arena ids ...) are namespaces in `<prefix>_enums.h`, generated from
  `enums.toml` by `gen_enums.py`, the same shape as `state::` and `ai_mode::` (from `state_enum.toml` /
  `ai_mode_enum.toml` by `gen_states.py`). A value is named only from evidence (the code's use, strings
  or textures it shows, the animation tags); unclear ones stay numbers.
- Flag fields and bit words get named bits the same way (`kind = "bits"`, a namespace named after the
  field: `w->grapple_flags & grapple_flags::Strong`). A mask is written with names only when every bit in it has one,
  so a partly understood mask stays hex.
- Record offsets and flag masks always come from the game's own machine code, never copied from the
  earlier game's tree, since the layouts and bit values differ between games.
- After a renaming pass, `py tools/decomp/codegen_diff.py OLD NEW OUT` (on a copy taken before it)
  shows the compiled code is unchanged.

## Readable code

Locals say what they hold; the short house names are `w` (the wrestler the function acts for), `o` (its
opponent), `ctx`, `d` (a defender), `a` / `b` (a symmetric pair), `i` / `j` / `k`, `n`, `x` / `y` / `z`,
`dx` / `dz`. A local never takes an enum namespace's name (`state`, `dir8`, `location` ...). A sound
call is `host_sfx_slot(slot, id)` / `host_sfx(id)`, never a comment. Helpers without an N64 address
that several files use are shared through `<prefix>_funcs.h`, not `static`.

## Files

`<prefix>_<system>.cpp`, one per match system (`frame`, `wrestler`, `stand`, `walk`, `run`, `strike`,
`grapple`, `hold`, `down`, `tag`, `ai`, `anim`, `model`, `bounds`, `camera*`, `hud*`, `match`, `pause`,
`results`, `rng`, `math`, ...), `<prefix>_main_*.cpp` for the main segment (boot, scene, graphics and
audio front ends, pads, models, arenas, ...), `<prefix>_libultra.cpp` for the library boundary. `<prefix>_new.cpp` (what the earlier game did not
have) and `<prefix>_unsorted.cpp` (functions not understood yet) exist only while a batch is being
integrated: their functions are sorted into the system files afterwards, and no tree has either now. A function written by difference goes in the file its counterpart is in (`nm_run.cpp` ->
`rv_run.cpp`).

## Checks

`cmake --preset native && cmake --build --preset native && ctest --preset native` builds the five
libraries and runs the checks: the generated headers against the symbol files, the WM2000 state
dispatch, the concordance, the status pages, and No Mercy's static checks (`static_checks.py --gate`:
every state, AI-mode and animation constant the decomp sets against the machine code, the IDA
function bounds, the prototypes and `types.h` field widths; a new contradiction fails it, accepted
ones are in `tools/decomp/static_checks_baseline.txt`).
