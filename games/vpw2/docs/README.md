# Virtual Pro Wrestling 2: notes

Virtual Pro Wrestling 2: Oudou Keishou (Japan, January 2000) came out between
WrestleMania 2000 and No Mercy and uses their engine. Everything here is from a static read of the
ROM; nothing has been run, and anything not mentioned is not checked. There is no recomp for
this game (jessetbh made none for VPW2), so the layout below comes from the ROM's own overlay table instead of a
splat config, and there is no symbol dump to seed function starts from.

The game has a feature the others lack: MMA-style fighting, with strikes thrown inside a grapple
(noted by Andrew). The code for it is found: see "Handlers read" below.

## Topics

The same list of topics heads every game's notes, so a subject is found the same way in each. [`engine_overview.md`](../../../docs/engine_overview.md) describes what the five games share and [`glossary.md`](../../../docs/glossary.md) defines the terms. This game's notes are this page and the line-up; for the rest, No Mercy's pages describe the same engine and are not checked against this game.

| Topic | Pages here | Same topic in No Mercy | Same topic in World Tour |
|---|---|---|---|
| The frame, input and random numbers | none yet | [`frame_loop.md`](../../nomercy/docs/frame_loop.md) | [`frame_loop.md`](../../worldtour/docs/frame_loop.md) |
| The wrestler record | [this page, "Record layouts"](#record-layouts) | [`README.md`](../../nomercy/docs/README.md) | [`match_state.md`](../../worldtour/docs/match_state.md) |
| States and AI modes, by number | [`states_and_modes.md`](states_and_modes.md) | [`state_graph.md`](../../nomercy/docs/state_graph.md) | [`states_and_modes.md`](../../worldtour/docs/states_and_modes.md), [`animation_states.md`](../../worldtour/docs/animation_states.md) |
| Standing, walking, running, in and out of the ring | none yet | [`movement.md`](../../nomercy/docs/movement.md) | [`movement.md`](../../worldtour/docs/movement.md), [`outside_ring.md`](../../worldtour/docs/outside_ring.md) |
| Strikes, blocks and counters | [this page, "Handlers read"](#handlers-read) | [`strikes.md`](../../nomercy/docs/strikes.md) | [`strikes.md`](../../worldtour/docs/strikes.md) |
| Grapples and grapple moves | [this page, "Handlers read"](#handlers-read) | [`grapples.md`](../../nomercy/docs/grapples.md) | [`grapples.md`](../../worldtour/docs/grapples.md) |
| Knockdowns, getting up, pins and holds | none yet | [`pins_and_holds.md`](../../nomercy/docs/pins_and_holds.md) | [`knockdown.md`](../../worldtour/docs/knockdown.md), [`match_end.md`](../../worldtour/docs/match_end.md) |
| Health, damage, spirit and the odds | none yet | [`damage_and_spirit.md`](../../nomercy/docs/damage_and_spirit.md) | [`body_parts.md`](../../worldtour/docs/body_parts.md), [`frame_loop.md`](../../worldtour/docs/frame_loop.md) |
| Match types, falls and how a match ends | none yet | [`match_rules.md`](../../nomercy/docs/match_rules.md) | [`match_end.md`](../../worldtour/docs/match_end.md), [`match_options.md`](../../worldtour/docs/match_options.md), [`tag_team.md`](../../worldtour/docs/tag_team.md) |
| Weapons and objects | none yet | [`objects_and_weapons.md`](../../nomercy/docs/objects_and_weapons.md) | [`outside_ring.md`](../../worldtour/docs/outside_ring.md) |
| The CPU opponent | [this page, "Handlers read"](#handlers-read) | [`ai.md`](../../nomercy/docs/ai.md) | [`ai.md`](../../worldtour/docs/ai.md) |
| Move sets and animation data | none yet | [`animation_data.md`](../../nomercy/docs/animation_data.md) | [`moves.md`](../../worldtour/docs/moves.md), [`animation_states.md`](../../worldtour/docs/animation_states.md) |
| Wrestler models | none yet | [`wrestler_models.md`](../../nomercy/docs/wrestler_models.md) | [`wrestler_models.md`](../../../docs/file_formats/wrestler_models.md) (the shared format) |
| Arenas | none yet |  | [`arena.md`](../../worldtour/docs/arena.md) |

## ROM

`_roms/Virtual Pro Wrestling 2 - Oudou Keishou (Japan).z64`, 32 MB, big-endian.

| Field | Value |
|-------|-------|
| SHA1 | `82dd25a044689eab57ab362fe10c0da6388c217a` |
| MD5 | `90002501777e3237739f5ed9b0e349e2` |
| Game code / version | `NA2J`, version 0 |
| Header CRCs | `CD094235 88074B62` |
| Entry point | 0x80000400 |
| Internal name | Shift-JIS half-width katakana, "バーチャル プロレス 2" |

## Memory layout

The main segment holds a table of overlays at ROM `0x488C0` (VRAM `0x80047CC0`), 9 words per
entry: ROM start, ROM end, load address, then start / end pairs for text, data and bss. No Mercy
has the same table at ROM `0x539A0` and WrestleMania 2000 at `0x48A80`, and theirs agree with the
recomps' splat configs. The overlay letters below are just the table order, as in the recomps.

| Piece | ROM | VRAM |
|-------|-----|------|
| main (code with data pockets) | 0x1000–0x4BEA0 | 0x80000400–0x8004B2A0, bss –0x800C62F0 (start and size from the entry stub's clear loop) |
| ovl_a | 0x04BF40–0x071A90 | text 0x800E6AF0–0x80104190, data –0x8010C640, bss –0x80119450 |
| ovl_b | 0x071A90–0x084710 | text 0x80119450–0x801240D0, data –0x8012C0D0, bss –0x8012C930 |
| ovl_c | 0x084710–0x0E11A0 | text 0x80119450–0x8016A580, data –0x80175EE0, bss –0x80179140 |
| **ovl_d (the match)** | 0x0E11A0–0x152DF0 | text 0x800E6AF0–0x801515F0, data –0x80158740, bss –0x80175B70 |
| asset archive | 0x152DF0–0x1310F40, table to 0x131DBCC | |

Two overlay slots, as in the sister games: ovl_a sits in the first (0x800E6AF0), ovl_b and ovl_c
in the second (0x80119450, right where ovl_a's bss ends), and ovl_d spans both.

**ovl_d is the match overlay.** It holds the ROM's only `rng_match` (the LCG with multiplier
`0x5D588B65`, the test used for every other game) and the state and AI tables below.

The arrangement is WrestleMania 2000's (four overlays, the match last), not No Mercy's five:

| | WrestleMania 2000 | VPW2 | No Mercy |
|--|--|--|--|
| Overlays | 4 | 4 | 5 |
| First slot | 0x800E1B90 | 0x800E6AF0 | 0x800D9960 |
| Second slot | 0x8011C900 | 0x80119450 | 0x80106760 |
| Match overlay | ovl_d, 0x72380 bytes | ovl_d, 0x71C50 bytes | ovl_e, 0x78570 bytes |
| Match text | 0x6AAB0 bytes | 0x6AB00 bytes | 0x6AD10 bytes |

What ovl_a, ovl_b and ovl_c are for is not checked. By size and slot they line up with
WrestleMania 2000's a, b and c one for one.

## First landmarks

| What | VPW2 | No Mercy |
|------|------|----------|
| `rng_match` | 0x80140944 (ROM 0x13AFF4), seed at 0x8015DCB0 | 0x8012E07C |
| state handler table | 0x80152130, **179 entries** (153 distinct handlers) | 0x80144CF0, 211 states (182 handlers) |
| the call through it | 0x800F3E64, in the function at 0x800F3A00 (`wrestler_update`, a guess) | in `wrestler_update` |
| AI mode table | 0x80152E20, **136 entries** (96 distinct functions) | 0x80145A10, 145 modes (111 functions) |
| the reference to it | 0x800FCAFC, in the function at 0x800FC1D4 (`ai_update`, a guess) | |

- The state call reads a pointer at `0x8015D9AC`, takes the signed 16-bit value at `+0x20` of
  what it points to, and calls `table[value]` with the caller's own argument. That is the shape of
  No Mercy's dispatch (handlers get a context), but the record and the context are not mapped.
- Both tables were sized by counting the unbroken run of pointers into ovl_d's text from the
  address the code loads. Both are preceded by two zero words, which are taken as not part of the
  table. Unlike No Mercy's, neither run has empty entries inside it. The counts are a first
  measurement, not confirmed against a limit check in code.
- The wrestler array, its record size and the frame loop are not found yet.

## Assets

Same archive as the other games, arranged as in No Mercy: data right after the overlays, the
offset table after the data, and the last offset landing exactly on the table.

- **13,090 files**, data at ROM `0x152DF0`, offset table at `0x1310F40` (both constants are loaded
  in the main segment around ROM `0x48D8`–`0x4B20`). 3,668 files are LZSS-compressed.
- `tools/rom/aki_archive.py` knows the ROM by its SHA1 (`game="vpw2"`); `verify` passes for all
  13,090.
- `survey` recognises the texture and palette runs up to file 6,793 and leaves files 6,794–13,090
  (6,297 files) unknown. Animations, models and move sets are not checked.

## Tooling

- Archive: `py tools/rom/aki_archive.py "_roms/Virtual Pro Wrestling 2 - Oudou Keishou (Japan).z64" verify`
  (also `list`, `extract`, `survey`).
- IDA database (2026-11-25): `py tools/sym/build.py --game vpw2 --ida` (`tools/ida/vpw2_build_idb.py`,
  `AKI_GAME=vpw2` in `idb_setup.py`), output in `_local/ida_vpw2/`. It loads main and the match
  overlay ovl_d. **1,632 functions** (843 in main, 789 in ovl_d), 1 fails to decompile. The
  functions cover 435,288 of ovl_d's 436,992 text bytes, and all 153 state handlers and 96 AI mode
  functions are function starts.
- Function starts are found by the build script, since there is no recomp dump: in the overlay,
  every call target and whatever follows a return; in main, only code reached from the entry point
  or a call, because main has data in it (RSP microcode, tables). Run on No Mercy, the same finder
  gets 957 of main's 987 dump starts and 894 of the match overlay's 934, so expect a few dozen
  missing in main here, mostly functions only reached through pointers. Main's code / data
  boundaries are not mapped: it is one code segment in the database.
- Symbols: `games/vpw2/symbols/` (`py tools/sym/sym.py --game vpw2 ...`): `match.toml` has
  `rng_match`, the two tables and two role names; `from_nomercy.toml` has the names carried over
  from No Mercy (below); `states.toml` and `ai.toml` have the table handlers. `types.h` has the basic types only.
- Animation viewer (2026-11-27): `py tools/rom/vpw2_models.py viewer` builds
  `_local/viewer/vpw2_viewer.html` (git-ignored), the same page as the other games'. Animations
  are archive files 6800-13090 (6,291, id = file number). The wrestler models are not decoded, so
  the page shows four No Mercy wrestlers as stand-ins: the skeleton table (0x8003FDD0) is byte
  for byte No Mercy's. 5,689 animations have the same bytes as a No Mercy animation and are
  labelled with its number and Andrew's No Mercy tag where there is one; **602 are not in No
  Mercy** (filter `new:`). Animations the handlers read so far start by constant are labelled
  `check:`. Tags export as `vpw2_anim_tags.json`; Andrew's are kept in `anim_tags.json` here (115
  tags, 2026-11-27). The per-animation records (frame events) are
  not found, so the page shows none.
- `tools/decomp/mips_dis.py` and the other No Mercy decomp tools read No Mercy's image and must
  not be pointed at these addresses.

## Names carried over from No Mercy

Done 2026-11-25 with the matching tools (`--src nomercy --dst vpw2`), merged by
`tools/sym/merge_carry.py` into `games/vpw2/symbols/from_nomercy.toml`. **782 of the 1,632 functions**
have a No Mercy name: 306 in main, 476 of the 789 in the match overlay. None is checked by reading
the code. (The table handlers among them have since moved to `states.toml` / `ai.toml` under this
game's numbers, see below; the counts in this section are from before that.)

| Method | Pairs | Status given |
|--------|-------|--------------|
| identical machine code (`match_games.py`) | 233 | `likely` |
| constants (`match_consts.py`) | 123 | `likely` at score 0.8 and up with similar size, else `guess` |
| call graph (`match_calls.py`, two rounds until nothing new) | 426 | `likely` at score 1.0 and up, else `guess` |

647 are `likely`, 135 `guess`. Nine pairs were dropped because two methods disagreed.

- Identical code finds 546 pairs in all, but only 39 of the named ones are in the match overlay:
  the match code is the same engine with different record offsets, so most of the overlay's names
  come from constants and the call graph.
- **Everything after "No Mercy:" in a description is No Mercy's text.** Its addresses, offsets
  and state / mode numbers are No Mercy's, and a number inside a carried-over name
  (`state_8C_lift_object`) is No Mercy's number, not this game's.
- An independent check on the state handlers: 94 of the 153 distinct handlers got a name, and
  along the table the No Mercy state numbers in those names rise with the table index in all but
  6 of 108 places. Indices 1 to 15 carry the same number as in No Mercy (state 1 is state 1); the
  tables drift apart after that (index 163 is No Mercy's 0xA1).
- The AI is matched much less: 20 of the 96 distinct mode functions, all in rising order, with
  the numbers apart from index 12 on (index 115 is No Mercy's mode 104).
- Two names in `match.toml` are role names, not matches: `wrestler_update` (holds the state
  dispatch; called only by `wrestler_tick`, as in No Mercy) and `ai_update` (holds the reference
  to `g_ai_modes`).

## States and AI modes

`states_and_modes.md` lists every state and AI mode of this game beside the No Mercy entry it
lines up with, and `games/vpw2/symbols/states.toml` / `ai.toml` name the 153 + 96 handlers under this
game's own numbers (`py tools/sym/table_symbols.py --game vpw2`). 145 of the 179 states and 80 of
the 136 modes have a No Mercy partner; 105 and 23 of those rest on a function match, the others on
table order and similarity only. The 66 No Mercy states with no entry here are mostly whole
features this game lacks: ladders, the guest referee, dragging, big weapons and objects, tables,
most of the cage. A further call-graph round seeded from the aligned handlers brought the total to
930 documented functions. After the handlers read below: 932 (672 `likely`, 260 `guess`), 54 of them
handlers with only a number.

## Record layouts

Done 2026-11-27 with `tools/sym/map_fields.py --src nomercy --dst vpw2`, which lines up each
function paired with a No Mercy function instruction by instruction and lets every field access
No Mercy's `types.h` names vote for the offset and width used here (661 pairs, 52,633
instructions lined up). The result is in `games/vpw2/symbols/types.h`:

- **The wrestler record is 788 (0x314) bytes** (No Mercy: 0x358), `g_wrestlers[4]` at
  `0x8016C450`. 103 fields have a No Mercy name; 509 bytes are still unknown. The order is not
  No Mercy's: the slot (+0x00), the animation words (+0x1A to +0x1E), the state (+0x20, 16-bit)
  and the step (+0x22) come first. Position is +0xA8, facing +0xB4, the pair flags +0x2BA.
- **No Mercy's `location` and most of its `action_flags` are one word here** (+0x5C), with different
  bit values. Masks must be read from this game's code, not carried over.
- **The handler context** is No Mercy's with the record pointers 16 bytes later (own record
  +0x3C, opponent +0x40).
- Globals paired the same way: `g_match_type` 0x800980A0, `g_match_rules` 0x800A44D8,
  `g_update_first_slot`, `g_countout_left`, `g_match_minutes` (in `match.toml`). 159 global
  addresses in all have 3 or more agreeing votes; only the ones No Mercy names are recorded.
- A field is in `types.h` with 2 or more votes and 75% agreement. The names are No Mercy's and
  are not checked one by one; the joint array and the fields with a single vote were left out.
- The state handlers now have a prototype (`struct WrestlerCtx *ctx`), so their pseudocode shows
  field names.

## Handlers read

Handlers read from this game's own pseudocode are kept by hand in
`../provenance/handlers_read.toml`; `table_symbols.py` applies it, and the table in
`states_and_modes.md` marks them "read from code". So far 11 state handlers (12 entries) and 14
AI mode functions (28 entries):

- **States 0x00, 0x0D / 0x0F and 0x1E are No Mercy's** (before the bell, the shove, the hop over a
  ducker), under the same numbers. The alignment missed them because the bodies are shorter here
  or call helpers that had no name yet.
- **The grapple strike exchange** is states 0x5A (attacker) and 0x5B (defender), with AI modes 30
  and 31 driving them (situations 37 and 38). No Mercy has nothing in their place: its AI modes
  27 and 28, which do nothing, are where 30 and 31 were. The attacker has 6 or 10 blows. The
  defender blocks a blow by holding the d-pad direction for its side on frame anim_player[8] (it
  lands at anim_player[9]); each block adds to a count that raises the chance of a counter, which ends the exchange.
- **Strikes on a downed opponent** are states 0x5C to 0x61 (read 2026-11-27), also without a
  No Mercy counterpart: two ways in (0x5C / 0x5D, and 0x5E / 0x5F walking to the opponent's
  side), then 0x60 (attacker) and 0x61 (defender), with separate animation sets for an opponent
  face up and face down. The attacker has 60 or 90 frames per input: B with a d-pad direction
  strikes on that side, A goes to a move, running out of time gives the defender a reversal, the stick makes the attacker taunt while mounting the opponent (from on top of it), and R gets
  off. Andrew's tags (`anim_tags.json`, 2026-11-27) call the position the mount. AI modes 116 (attacker) and 117 (defender) drive it; the defender can crawl to the ropes for a break and can reverse a blow. Four sides
  hit on a worn-down opponent can go to a finish animation (7987 / 8018) when submissions
  count (rule 0x10): the defender gives up (end_flags 0x20).
- **AI modes 2, 22, 23, 25, 26 / 27** are No Mercy's 2, 19, 20, 22, 23 / 24 (grapple approach,
  the pick-ups, the strike at a downed opponent, the grapple). **Modes 8 to 11** are No Mercy's
  single go-and-pin mode with three more variants (10 and 11 turn the opponent over with C-left
  first). **83 to 86** and **87 to 91** are No Mercy's two C-left groups (73 to 76, 77 to 81).
- From mode 12 on, this game's mode is No Mercy's plus 3 (the three extra pin modes); that holds
  through the modes read so far and gives candidates for the rest: 46 to 50 against 37 to 40,
  53 against 43, 81 against 71, 126 against 113.
- Two helpers got names on the way: `wrestler_set_state` and `wrestler_anim_invalidate`.

## Next steps

1. Read the rest of the unplaced handlers: states 0x2D (one handler for three knock-down
   states), 0x32, 0x56 / 0x57, the tail states, and the remaining 20 AI mode functions.
2. The wrestler record and array, then the frame loop. `wrestler_tick`, `match_tick` and
   `wrestler_update` are named, so the offsets can be read side by side with No Mercy's.
3. Check the `guess` entries, starting with the ones the decomp already covers in No Mercy.
4. Names from WrestleMania 2000 need its symbols first (it has none yet).
5. Name ovl_a, ovl_b and ovl_c.
