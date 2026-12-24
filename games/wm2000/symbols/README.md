# WrestleMania 2000 symbol files

Same format as `../../worldtour/symbols/README.md`. Addresses are for the **USA V1.0** ROM (SHA1 `442d417a…`,
`_roms/WWF WrestleMania 2000 (USA).z64`).
The match overlay is ovl_d (`0x800E1B90`; text to `0x8014C640`, data to `0x80153F10`, bss to
`0x8016F170`), the one holding `rng_match`.

- `match.toml`: the first landmarks of the match overlay (`rng_match` and its state, the state and AI
  mode tables, and the two functions calling through them), read from this game's code (2026-12-11).
- `from_nomercy.toml`: 672 functions paired with No Mercy's (identical machine code, constants, call graph;
  `match_games.py`, `match_consts.py`, `match_calls.py --strict-seeds`, merged by `merge_carry.py`, 2026-12-11).
  Names and descriptions are No Mercy's; unchecked against this game's code.
- `states.toml` / `ai.toml`: the state (189 entries, 170 handlers) and AI mode (125, 96) handlers, named by lining
  the tables up with No Mercy's (`tools/sym/table_symbols.py --game wm2000`; table in
  `../../wm2000/docs/states_and_modes.md`).
- `libultra.toml`: the 4 recomp dump names (libultra / `game_main`) the No Mercy pairing does not already give,
  each checked against the same-named No Mercy / Revenge function (identical code, relocations masked).
- `types.h`: `Wrestler` (1172 bytes) and `AiBlock` (108), laid out by `map_fields.py` from the No Mercy pairs,
  with the handler-context globals described.
- `globals.toml`: the handler-context globals (0x801588F0 block, read from `wrestler_update`), the AI pointers,
  and 97 globals paired with named No Mercy globals by `map_fields.py` (3+ votes, 75 %).
- `enums.toml`: the controller buttons only (copied from No Mercy's).

IDA build: `py tools/sym/build.py --game wm2000 --ida` (`tools/ida/wm2000_build_idb.py`, output in
`_local/ida_wm2000/`).

The WrestleMania 2000 recomp targets the "V1.2" ROM (SHA1 `d7d1fad4…`), an unofficial patch of V1.0. Its
layout and addresses are the same, so names from its dump apply, but functions that exist only in the patch
(0x800395D0, 0x8003B4D0-0x8003B810, 0x80036358, 0x8016CB5C on) are not in V1.0 and were taken out of
`functions.toml` on 2026-12-24.
