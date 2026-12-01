# Virtual Pro Wrestling 2 decompilation

A faithful C-style C++17 translation of the match overlay (ovl_d) of Virtual Pro Wrestling 2:
Oudou Keishou (Japan), written by difference from the No Mercy decompilation in `src/nomercy`.
Plan and status: `_re_docs/individual_games/virtual_pro_wrestling_2/decomp_plan.md`.

**Nothing here has been run against the game.** The code is checked against the machine code
only (a port and a separate audit per function). The emulator build loads No Mercy only.

## Layout

| File | What |
|------|------|
| `vp_base.h` | basic types, the RDRAM image and `mem_*()`, `VP_UNPORTED` |
| `vp_types.h` | generated from `_re_docs/symbols/vpw2/types.h`: `py tools/trace/fields.py --game vpw2 header src/vpw2/vp_types.h` |
| `vp_host.h`, `vp_host.cpp` | the globals the code owns and the host hooks (sound, HUD) |
| `vp_funcs.h` | declarations of every ported function |
| `vp_<system>.cpp` | ported functions, in the file their No Mercy counterpart is in (`nm_run.cpp` -> `vp_run.cpp`); `vp_new.cpp` for what only this game has, `vp_unsorted.cpp` for functions not understood yet |

## Conventions

As `src/nomercy`, with these differences:

- Namespace `vpw2`, file prefix `vp_`.
- Every function starts with `// N64 0x........: what it does`, and, where it has one, a second
  line `// No Mercy: <name> (0x........)` followed by what differs from it.
- Record offsets and flag masks come from this game's machine code. No Mercy's `location` and
  most of its `flags80` are one word here (`flags5c`) with different bit values, so a mask is
  never copied from the No Mercy code.
- Fields `types.h` does not name yet are read with `mem_*()` on the record's address or through
  the `_unk` arrays, with the offset in the code; name them in `types.h` when understood and
  regenerate `vp_types.h`.
- A sound call is `host_sfx_slot(slot, id)` / `host_sfx(id)`, never a comment.

## Tools

- `py tools/sym/sym.py --game vpw2 code NAME` for pseudocode, `py tools/decomp/mips_dis.py --game vpw2 NAME` for disassembly.
- `py tools/decomp/pair_groups.py OUT_DIR` cuts the overlay into porting groups with each function's
  disassembly, pseudocode and No Mercy counterpart.
- `py tools/decomp/audit_units.py OUT_DIR --game vpw2` cuts the ported files into audit units.
- Build: the `vpw2_decomp` library target (`cmake --build --preset native --target vpw2_decomp`).
