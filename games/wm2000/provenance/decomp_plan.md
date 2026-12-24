# WWF WrestleMania 2000: decomp plan for the match overlay

Written 2026-12-11. Static only, like the No Mercy, VPW2, Revenge and World Tour work: nothing here gets run,
so "decompiled" means read and audited against the machine code, not replayed. The method is VPW2's and Revenge's
(`../virtual_pro_wrestling_2/decomp_plan.md`, `../../revenge/provenance/decomp_plan.md`): decomp by difference from the
No Mercy C++ in `games/nomercy/src`, then audit against WrestleMania 2000's own machine code. ROM: USA **V1.2**
(`_roms/WWF WrestleMania 2000 (U) (V1.2).z64`), the revision the recomp targets; V1.0 is not used.
(Since 2026-12-24 the reference is V1.0: see `batch_review.md`, The ROM.)

## Where it stands

ovl_d (text 0x800E1B90-0x8014C640) has 900 functions (436,652 bytes). By what is known about each
(`_local/sym/wm2000.sqlite`, `py tools/decomp/pair_groups.py ... --game wm2000`):

| | Functions | Bytes |
|--|--|--|
| Paired with a No Mercy function that is decompiled, pairing `likely` | 371 | 190,348 |
| Paired with a decompiled No Mercy function, pairing `guess` | 186 | 89,696 |
| Named, no decompiled No Mercy counterpart (81 handlers nothing lines up with, 1 other) | 82 | 24,076 |
| Unnamed | 261 | 132,532 |

So 557 functions, two thirds of the overlay's code, have a counterpart in `games/nomercy/src`: between VPW2 (three
quarters) and Revenge (a little over half), as expected for the game directly before No Mercy. WrestleMania
2000 has no names of its own to weigh the pairings against (unlike Revenge, which had World Tour's): every
name here comes from No Mercy, the recomp's dump, or this game's code (`match.toml`).

What the setting-up found:

- **The state handlers take no argument**, as in Revenge: `wrestler_update` (0x800EE5D0) fills a block of
  globals at 0x801588F0 and calls `g_state_handlers[g_cur_wrestler->state]` with nothing in a0. The block is
  laid out like a packed No Mercy `WrestlerCtx` (s8 slots, then the five record pointers, then the input
  words), each pointer kept once (Revenge keeps two copies). No Mercy fills `g_wrestler_ctx` and passes its
  address. The host keeps the block as `g_cur_*` globals (`wm_host.h`).
- **The record lines up with No Mercy's far better than Revenge's did**: 95,148 instructions lined up
  (Revenge: 44,234), and the flag words are separate fields as in No Mercy (`flags78`, `flags40`,
  `flags88`, `flags8a`, `flags_e9` ..., each with 100+ votes), not packed into two words as in Revenge. The
  record itself is larger: 1172 bytes to No Mercy's 856.
- The tables line up number for number with No Mercy's for the first 0x23 states; WrestleMania 2000 has 189
  states and 125 AI modes to No Mercy's 211 and 145.

## Approach: decomp by difference from No Mercy

As for VPW2 and Revenge: the decompiling agent gets the function's disassembly and pseudocode, the C++ of its No
Mercy counterpart, and the record layouts of both games, writes this game's C++ and lists every difference;
the auditor gets the new C++ and the disassembly only, and checks it instruction by instruction. The fix
stage settles each audit inside the batch. Code goes in `games/wm2000/src/` (README there), laid out like
`games/nomercy/src/` (a function goes in the file its counterpart is in).

Things the decomp agents need told, beyond VPW2's brief (`_local/wm2000_decomp/PORT.md`):

- A handler is `void state_XX_name()` and reads `g_cur_wrestler` where No Mercy reads `ctx->self`, and the
  other `g_cur_*` globals for the other context members (`wm_host.h`); the CPU AI reads `g_ai_cur_block`,
  `g_ai_self`, `g_ai_opp`.
- A function named after a No Mercy function whose number is in the name (a body) carries No Mercy's number;
  the handlers in `states.toml` / `ai.toml` carry WrestleMania 2000's.
- Field names and offsets come from vote counts (`types.h`); only the ones marked "hand" were checked. A
  decomp agent who finds a field wrong reports it under `wrong_fields`.

## Needed before batches can start

1. **Pairing with No Mercy. Done 2026-12-11.** `match_games.py --keep-named`, `match_consts.py`,
   `match_calls.py --strict-seeds` (rounds until nothing new: the second and later rounds found only pairs
   already taken or clashing), merged by `merge_carry.py` into `symbols/wm2000/from_nomercy.toml` (672
   entries; 62 pairs dropped as clashes or onto names already given). The handler tables lined up with
   `table_symbols.py --game wm2000` (a new `wm2000` entry, floor 0.7) into `states.toml` / `ai.toml`, then a
   further `match_calls.py` round seeded from the handlers and a re-merge, until stable. Inputs and reports
   are in `_local/wm2000_carry/`. Pairs, whole game / in ovl_d:

   | Method | Pairs | In ovl_d |
   |--------|-------|----------|
   | identical machine code | 196 | 18 |
   | constants | 91 | 40 |
   | call graph (`--strict-seeds`) | 385 | 312 |
   | state / AI-mode table line-up (handlers; 100 rest on a paired function, 88 on table order and similarity) | 188 | 188 |
   | all | 860 | 558 |

   The recomp's dump names 42 main-segment functions (libultra and `game_main`); 38 were already given by
   the identical-code pairing (37 under the same name; `osVirtualToPhysical` is No Mercy's `virt_to_phys`,
   kept). The other 4 (`game_main` and three libultra functions) are in `libultra.toml`, each checked to be
   identical, relocations masked, to the same-named function of the No Mercy or Revenge recomp dump.
   `wrestler_update` and `ai_update` (`match.toml`, guessed from the dispatch) were confirmed by the call-graph
   matcher (paired with No Mercy's same-named functions) and raised to `likely`.

   The tables (`states_and_modes.md` here): 148 of the 189 state entries have a No Mercy partner (96 on a
   function pairing, 52 on order and similarity), 66 of the 125 AI modes (6 and 60). Blind check
   (`align_tables.py --blind`, shared names hidden): the similarity alone puts 25 of 26 named state entries
   back on their partner at floor 0.7 (26 at 0.6) and 4 of 5 named AI modes (5 at 0.8). Nothing in the
   tables is checked against this game's code; the table lengths (189 / 125) are from the pointer runs, not
   a limit check.
2. **Record layouts. Done 2026-12-11** (`symbols/wm2000/types.h`). `map_fields.py --src nomercy --dst wm2000
   --all --loose --streams 3 --dst-ptr Wrestler=<the five g_cur_* pointers 0x801588F8-0x80158908, the four AI
   pointers 0x8016F088, 0x80166F90, 0x8016F0A8, 0x8016EEEC> AiBlock=0x80168430 --src-ptr AiBlock=0x8015A6F0
   Wrestler=<No Mercy's A_AI_SELF, A_AI_PARTNER, A_AI_OPP, A_AI_PARTNER_OPP, A_AI_OPP_PARTNER> --ctx-globals
   WrestlerCtx` (`_local/wm2000_carry/fields_all`): 782 pairs, 95,148 instructions lined up. Result:
   **Wrestler**, 1172 (0x494) bytes, 72 fields named (No Mercy's names, drafted by `fields_header.py` at 2
   votes / 75 %, vote counts per method in each comment; the fields below the mark are listed under the
   struct); `g_wrestlers[4]` at 0x801671E0. **AiBlock**, 108 (0x6C) bytes, 33 fields named by the No Mercy
   block offset each lined up with (`games/nomercy/src/nm_ai.cpp`'s `AI_` enum; No Mercy has no struct for its
   176-byte block); `A_AI_BLOCKS[4]` at 0x80167028, ending where `g_wrestlers` starts. The **context
   globals** (17, read from `wrestler_update`; `self` 51 of 52 context votes, `rec_a` 22 of 22, buttons 6 of
   6, pressed 7 of 7) and 97 **globals** paired with named No Mercy ones at 3+ votes and 75 % (e.g.
   `g_match_type` 0x8008DC00, `g_match_rules` 0x8009EE18, `A_AI_SELF` 0x8016F088, `A_AI_BLOCK` 0x80168430)
   are in `globals.toml`. The record-pointer globals are typed `struct Wrestler *` / `struct AiBlock *`, so the
   pseudocode names the fields; `games/wm2000/regions.toml` lays out `g_wrestlers` and `A_AI_BLOCKS`, so
   `mips_dis.py --game wm2000` names record fields.

   Checked by hand against the code: `state` +0x0A (`wrestler_update` indexes the table with it) and
   `state_step` +0x0C (s16: the handlers `lh` it); the slot bytes +0x419 / +0x41A / +0x41B / +0x41D against
   what `wrestler_update` copies into the context (+0x41B is the opponent, the slot `ai_update` stores
   `A_AI_OPP` from; +0x41D the partner); the AI block's stick bytes +0x0C / +0x0D (cleared by `ai_update` with
   held / pressed). Settled by hand 2026-12-12 (reviewed field pass): +0x40 is one u16 `flags40` holding
   No Mercy's `location` and most of its `flags80` (renamed from `location`; bit values are this game's);
   +0x0E is `state_timer`; `joints` is `Vec4[18]` (16-byte stride from +0x9C, `point_120` is joint 1, its
   fourth word `point_120_w`), with a second table `joint_pts2` (`Vec4[20]`) at +0x22C; the AiBlock's +0x64
   is `flags` (No Mercy's AI_FLAGS and AI_WHERE in one halfword, renamed from `where`), +0x66 `target_bits`
   (from `nm_84`), and `timer`, `quad_opp`, `opp_state`, `run_time` match No Mercy's uses. Still open: the
   fourth AI pointer 0x8016EEEC (`A_AI_REC_4`).
3. **Tools that take a game. Done 2026-12-11.** `tools/sym/games.py` already had the `wm2000` entry. Checked
   with `--game wm2000`: `mips_dis.py`, `audit_units.py`, `pair_groups.py`, `decomp_integrate.py`,
   `decomp_report.py`, `fields.py header`, `codegen_diff.py` (`-fno-strict-aliasing` from games.py),
   `gen_globals.py`, `gen_enums.py`, `merge_carry.py`, `match_calls.py`, `map_fields.py`. Added: a `wm2000`
   entry in `table_symbols.py`'s CONFIG and in `gen_states.py`'s table (it needs `state_enum.toml` /
   `ai_mode_enum.toml`, which come with the consolidation passes, as for Revenge). Left as for VPW2 and
   Revenge: `hr_draft.py`, `static_checks.py`.
4. **The tree. Done 2026-12-11**: `games/wm2000/src/` (README there: `wm_base.h`, the generated `wm_types.h`,
   `wm_globals.h` (120 constants) and `wm_enums.h` (the buttons, from `symbols/wm2000/enums.toml`), `wm_host.h`
   / `wm_host.cpp`, an empty `wm_funcs.h`) and the `wm2000_decomp` library target (`-fno-strict-aliasing`,
   like `revenge_decomp`), which builds; `wm_types.h`'s offset checks pass. CTests `wm_globals_header` /
   `wm_enums_header` pass. No functions decompiled yet.
5. **Groups and briefs. Done 2026-12-11**: `py tools/decomp/pair_groups.py _local/wm2000_decomp --game wm2000`
   (below); `_local/wm2000_decomp/` has Revenge's `PORT.md`, `AUDIT.md`, `FIX.md`, `wf.js` and `integrate.sh`,
   adapted (pair No Mercy, `--game wm2000`, `games/wm2000/src`, the context globals).
6. **A pilot.** Not done: one phase-1 group, decompiled and audited, before the batches, to see what the
   decomp agents trip over with the vote-based field names.

## Batches

Ten groups a batch, each group decompiled, audited and fixed inside the batch, then a short report. `pair_groups.py`
cuts **109 groups** (at most ten functions or 7,000 bytes of code each), so about 11 batches:

| Phase | Groups | Functions | Bytes | What |
|--|--|--|--|--|
| 1 | 47 | 371 | 190,348 | `likely` pairs, by the No Mercy file: ai (7), grapple (6), down (5), misc (4), run, strike (3 each), frame, hud, stand, tag, walk, wrestler (2 each), aerial, bounds, camera, counter, hud_panels, match, math (1 each) |
| 2 | 24 | 186 | 89,696 | `guess` pairs: the agent first confirms or rejects the pairing; a rejected one is decompiled from the machine code alone. ai (8), misc (4), grapple (3), run, strike (2 each), aerial, counter, down, stand, tag (1 each) |
| 3 | 9 | 82 | 24,076 | handlers no No Mercy entry lines up with (states and modes No Mercy dropped or changed), from the machine code |
| 4 | 29 | 261 | 132,532 | unnamed, from the machine code alone |

Phase 4 is large (a third of the code's bytes): the call-graph matcher stopped where No Mercy's code differs
enough that neither constants nor neighbours agree. The decomp agents report a likely counterpart; a call-graph round
after the first batches (seeded from the confirmed pairs) should move some of it into phases 1 and 2. Run with
`_local/wm2000_decomp/wf.js` (decomp, audit, fix per group), then `sh _local/wm2000_decomp/integrate.sh GROUP...` and
`decomp_report.py _local/wm2000_decomp decomp_log.md --game wm2000`.

## Progress

Done 2026-12-12, every group through decomp, audit and fix inside its batch (pilot `p1_run_01`, then ten
batches): **all 900 functions** of ovl_d are in `games/wm2000/src` (106,698 instructions audited) and `wm2000_decomp`
builds without warnings. 526 differ from their No Mercy counterpart in more than offsets and numbers; 28
pairings were wrong. Per-function notes: `decomp_log.md` (`decomp_report.py` now also reads the audits
`integrate.sh` set aside as `<id>.audit.settled.json`).

Real differences the fix stages caught include constants (an apron line at 265.0, not 264.0; a grapple offset
of 72.1; the spirit divisor 30 in `chance_roll` kind 4), an inverted idle test in `ai_tag_help_check`, the
second joint array at +0x22C, and registers a callee leaves set (`grapple_reversal_start` passes the
attacker's `move_num`; `ai_mode_52_walk_zone` stores the slot). Integration settled from the asm
(`_local/wm2000_decomp/fix_b*.py`):

- `approach_pts` is three 16-byte points (`Vec4[3]`, No Mercy's are 12), and `keep_in_bounds` takes them as a
  host pointer;
- records shared between files (`Body` / `Contact`, `HudTextStyle`, `NearbyEntry`) and two inline helpers
  moved to `wm_funcs.h`;
- `func_800F7C9C` and `func_8012AA8C` take the opponent as a `Wrestler *`; `anim_pick` passes `kind` (still in
  a1) as `anim_style_variant`'s fallback; `input_remap` carries the button register from the first call to
  the second, as in Revenge's decomp.

Many `WM_UNDECOMPILED` / `// ?` spots are paths where the original reads a register or stack word a caller left
behind; each is listed in the group's `.fix.json` under `still_open`.

## Consolidation (done 2026-12-12)

The passes Revenge and World Tour had, each checked by compiling before and after
(`tools/decomp/codegen_diff.py`):

1. **Function names:** every function named from its code and checked by a second agent; 148 renamed in the
   code (most functions had only `func_` addresses), 639 symbol entries updated, 261 added to `overlay.toml`.
   Wrong pairings found on the way: `ai_mode_99` / `ai_mode_100` are the ground-strike exchange (VPW2's
   mount strikes), not No Mercy's lock-up modes; `stats_count` is `stats_slot_count` (a per-slot u32 counter,
   not No Mercy's table update). Then 196 handlers and bodies renamed after the state names.
2. **State and AI-mode enums:** 189 states and 125 modes in `state_enum.toml` / `ai_mode_enum.toml`, generated
   into `wm_state_ids.h` / `wm_ai_mode_ids.h`; 2,219 uses by name. Most entries are No Mercy's shifted (states
   by 3, from VPW2's three floor-to-apron strikes at 0x2D-0x2F; modes by 8); entries No Mercy dropped take
   VPW2's names (lock-up struggle, grapple / ground strike exchanges, the mount, modes 99 / 100). Open: the
   move numbers in the turnbuckle-dive names (0x84-0x88) are No Mercy's; 0xA8 SideRoll has no setter.
3. **Fields:** 33 Wrestler and 7 AiBlock fields named; `location` -> `flags40` (No Mercy's location and
   flags80 in one word, like VPW2's flags5c), AiBlock `where` -> `flags`; `joints` is `Vec4[18]` and a second
   joint table `joint_pts2[20]` sits at +0x22C; 534 of 598 `wf<>` views became members (the 64 left are
   computed offsets or a different width).
4. **Shared addresses:** 294 addresses used by two or more functions named (No Mercy's / VPW2's name where the
   role is the same) in `globals_shared.toml`, generated into `wm_globals.h` (318 constants); 1,157 bare
   addresses replaced.
5. **Value sets and flag bits:** 57 namespaces in `enums.toml` (WM2000's own values; bits whose meaning the
   code does not settle stay unnamed), generated into `wm_enums.h`, written into the code unit by unit with
   a review each.
6. **Readability:** locals and per-step headers in 45 units, each reviewed.

Every pass compiled to identical machine code except the field pass: there GCC optimised named members
differently from the `wf<>` views (38 functions: register order, merged stores, block order), each checked to
keep the same offsets, widths and signedness; and the byte-swap table now covers the newly typed fields, which
fixes the byte order of reads that went through `_unk` bytes before. CTests `wm_globals_header` /
`wm_enums_header` keep the headers in step with the symbol files. Nothing has been run against the game.

## Main segment (decompiled 2026-12-12)

The main-segment functions the overlay depends on, decompiled the way the overlay was (by difference from No
Mercy's `games/nomercy/src/nm_main_*.cpp`, then audit and fix per group). Static only.

**Done 2026-12-12:** all 268 game-code functions (pilot `p1_main_scene_01`, then three batches), 26,777
instructions audited, `wm2000_decomp` builds without warnings; per-function notes in `main_decomp_log.md`. 89 differ
from No Mercy beyond offsets; 5 pairings were wrong. The 39 boundary functions are stubs in
`games/wm2000/src/wm_libultra.h` / `.cpp` (written by `_local/wm2000_main/make_libultra.py` from `boundary.json`), each
stopping at `WM_UNDECOMPILED` until the host supplies it; `sqrtf_n64` is the host `std::sqrt`. Fixes the fix stages
made include `anim_system_init`'s build byte (cleared, not set), shift counts masked to 5 bits as the hardware
does (`material_dl_build*`, `tex_mirror_x`, `bits_read`) and `dl_textured_rect`'s negative-coordinate shifts.
Integration (`_local/wm2000_main/fix_b1..b3.py`): records and helpers used by two files moved to `wm_funcs.h`
(`BitStream`, `PropModel` and its table, `objects_draw_mtx_store`, the rope bounce-record helper); both forms of
`mtx_mul_point` / `mtx_translate` (RDRAM address and host matrix, as No Mercy); `func_80019674` /
`func_800195FC` take an RDRAM address or a host stack copy (staged through `A_STACK`); `func_80009964` /
`func_80009980` pass the id on as an s32 (the asm does not narrow it). `tools/decomp/decl_check.py games/wm2000/src`
lists any declaration that differs from its definition (a silent C++ overload): none left.

**Scope** (`tools/decomp/main_closure.py --game wm2000`, into `_local/wm2000_main/main_funcs.json`): the 105
main functions the overlay calls directly (`jal` targets below 0x800E1B90), plus their own main callees
transitively, stopping at the library: **307 functions, 268 to decomp (107,108 bytes), 39 boundary**. A function
is the boundary when it has a libultra / C-library name, a syscall / COP0 / cache instruction or a 0xA4xx
hardware address, or sits in the library range: **0x80022540 and up** (this game's `osDriveRomInit`, identical to
No Mercy's 0x80026BE0, where No Mercy's main decomp stops too), unless No Mercy decompiled its counterpart as game
code (`sinf_n64` / `cosf_n64` in `nm_math`, `rng_main` in `nm_rng`, `mtx_identity` / `mtx_scale` /
`mtx_translate` / `mtx_mul_point` in `nm_model`: 7 functions in the range, decompiled here). Only `jal` calls are
followed (none of the 268 has a `jalr`). A name-and-sysop rule alone (no range) gives 312 game functions: it
walks into the music library and the Controller / Rumble Pak drivers. 98 of the 268 are already declared in
`wm_funcs.h` (the overlay calls them); their group entries carry that declaration as `declared`, which the
decomp agent keeps.

**Groups** (`pair_groups.py --funcs-file main_funcs.json --funcs 12`): **28 groups**, targets mirroring No
Mercy's files (`nm_main_pads.cpp` -> `wm_main_pads.cpp`, 28 `wm_main_*` files; a few into the existing
`wm_model.cpp`, `wm_math.cpp`, `wm_rng.cpp`, `wm_strings.cpp`, `wm_object.cpp`, `wm_anim.cpp`, `wm_main_arena.cpp`):

| Phase | Groups | Functions | Bytes | What |
|--|--|--|--|--|
| 1 | 17 | 157 | 60,872 | `likely` pairs: main_misc (5), main_anim_setup, model (2 each), main_boot, cam_material, gfx_audio, mesh_tex, ropes, scene, texdl, textures (1 each) |
| 2 | 3 | 27 | 12,728 | `guess` pairs (the decomp agent confirms the pairing first) |
| 3 | 0 | 0 | 0 | (no named function without a decompiled counterpart) |
| 4 | 8 | 84 | 33,508 | unnamed, from the machine code alone; 30 placed in the file both paired neighbours are in (`target_from: neighbours`), 54 in `wm_main_unsorted.cpp` |

**Boundary** (`_local/wm2000_main/boundary.json`, from `make_boundary.py`): declared once in
`games/wm2000/src/wm_libultra.h` with stubs in `wm_libultra.cpp` that stop at `WM_UNDECOMPILED` (no-ops for the cache and
video calls), as `nm_libultra.h` / `.cpp`; never decompiled or emulated. The unnamed ones were checked to have the
same machine code (relocations and immediates masked) as the No Mercy function named.

| Address | WM2000 name | Stub | No Mercy stub | What |
|--|--|--|--|--|
| 0x80022B48 | sub_80022B48 | func_80022B48 | func_800271E8 | music library: master volume |
| 0x80022B74 | sub_80022B74 | func_80022B74 | func_80027214 | music library: start a song |
| 0x80022DF4 | sub_80022DF4 | func_80022DF4 | func_80027494 | music library: start an effect |
| 0x80022E74 | sub_80022E74 | func_80022E74 | func_80027514 | music library: start an effect (5 args) |
| 0x80022F8C | audio_voices_set | audio_voices_set | audio_voices_set | music library |
| 0x800230D8 | sub_800230D8 | func_800230D8 | func_80027778 | music library: stop a handle |
| 0x8002318C | sub_8002318C | func_8002318C | func_8002782C | music library: channels playing a handle |
| 0x800231E4 | sub_800231E4 | func_800231E4 | func_80027884 | music library: volume of a handle |
| 0x800233B0 | audio_sfx_start | audio_sfx_start | audio_sfx_start | music library |
| 0x80023698 | sub_80023698 | func_80023698 | func_80029CC4 | music library: stores a word |
| 0x8002A2E0 | osSetIntMask | osSetIntMask | osSetIntMask | |
| 0x8002A700 | osEPiStartDma | osEPiStartDma | osEPiStartDma | |
| 0x8002A7F0 | osCartRomInit | osCartRomInit | osCartRomInit | |
| 0x8002F480 | sub_8002F480 | func_8002F480 | func_80034310 | osInvalDCache (no-op on a host) |
| 0x8002F660 | sub_8002F660 | func_8002F660 | func_800344F0 | osContStartQuery |
| 0x8002F6E0 | sub_8002F6E0 | func_8002F6E0 | func_80034570 | osContGetQuery |
| 0x8002F700 | sub_8002F700 | func_8002F700 | func_80034590 | osContStartReadData |
| 0x8002F788 | sub_8002F788 | func_8002F788 | func_80034618 | osContGetReadData |
| 0x8002FC50 | virt_to_phys | virt_to_phys | virt_to_phys | osVirtualToPhysical |
| 0x8002FCB0 | sqrtf | sqrtf_n64 | sqrtf_n64 (`nm_math.h` inline) | `sqrt.s`: host `std::sqrt`, exact; not a stop |
| 0x8002FCC0 | sub_8002FCC0 | func_8002FCC0 | func_80034B50 | guRotateF |
| 0x800301B0 | mtx_look_at | mtx_look_at | mtx_look_at | guLookAtF-shaped |
| 0x800308C0 | mtx_mul4 | mtx_mul4 | mtx_mul4 | guOrthoF-shaped |
| 0x80030B40 | mtx_perspective | mtx_perspective | mtx_perspective | guPerspectiveF-shaped |
| 0x80031450 | mem_copy | mem_copy | mem_copy | bcopy |
| 0x80031770 | mem_zero | mem_zero | mem_zero | bzero |
| 0x80031840 | osCreateMesgQueue | osCreateMesgQueue | osCreateMesgQueue | |
| 0x800319B0 | osRecvMesg | osRecvMesg | osRecvMesg | |
| 0x80031AE0 | osSendMesg | osSendMesg | osSendMesg | |
| 0x80032200 | osCreateThread | osCreateThread | osCreateThread | |
| 0x800323C0 | osStartThread | osStartThread | osStartThread | |
| 0x80032F30 | osViSetMode | osViSetMode | osViSetMode | no-op on a host |
| 0x80032F80 | osViSetSpecialFeatures | osViSetSpecialFeatures | osViSetSpecialFeatures | no-op on a host |
| 0x800334A0 | osViBlack | osViBlack | osViBlack | no-op on a host |
| 0x800335E0 | mtx_mul_obj | mtx_mul_obj | mtx_mul_obj | guMtxCatF-shaped |
| 0x80033740 | sub_80033740 | func_80033740 | func_80038A60 | guNormalize |
| 0x800338B0 | sub_800338B0 | func_800338B0 | func_80039890 | __osMotorAccess (Rumble Pak) |
| 0x800339F4 | sub_800339F4 | func_800339F4 | func_800399D4 | osMotorInit |
| 0x80038740 | sub_80038740 | (none) | (none; No Mercy 0x80040280) | `__ll_to_f`: written inline as `(f32)(s64)x` |

Six of these are already declared in `wm_funcs.h`'s "not decompiled yet" list because the overlay calls them
(`audio_sfx_start`, `audio_voices_set`, `mtx_look_at`, `mtx_mul4`, `sqrtf_n64`, `virt_to_phys`).

**How to run.** `_local/wm2000_main/` has `PORT.md`, `AUDIT.md`, `FIX.md` (the overlay's, plus the main-segment
rules: decomp the game logic and call the boundary stub, never emulate hardware, RDRAM only through `mem_*()`,
function pointers stay N64 addresses, keep a `declared` signature), `wf.js` and `integrate.sh`. Before the
first integration, write `games/wm2000/src/wm_libultra.h` / `.cpp` from `boundary.json` (`integrate.sh` refuses
without it). Then batches as for the overlay: `wf.js` over 8-12 group ids, `sh _local/wm2000_main/integrate.sh
GROUP...`, `decomp_report.py _local/wm2000_main main_decomp_log.md --game wm2000` (not `decomp_log.md`: that is the overlay's).
`decomp_integrate.py` now drops a
pending declaration by name or N64 address (and reports one whose signature differs), skips callees declared
in another header or marked `"boundary": true` (listing those missing from `wm_libultra.h`), and gives a new
`wm_main_*.cpp` an `#include "wm_libultra.h"`. Declarations go into `wm_funcs.h` under each file's heading (No
Mercy keeps one header per main file; the overlay decomp here uses the one header). To regenerate:

```
py -I tools/decomp/main_closure.py --game wm2000 --out _local/wm2000_main/main_funcs.json
py -I _local/wm2000_main/make_boundary.py
py -I tools/decomp/pair_groups.py _local/wm2000_main --game wm2000 --funcs-file _local/wm2000_main/main_funcs.json --funcs 12
```

## Not in this plan

- **The rest of the main segment** (859 functions by the IDA build; 268 are in the section above). Boot,
  menus and what only other overlays call are out of scope.
- **Running anything.** The emulator build loads No Mercy only.
- **Missed functions.** Function starts come from the recomp's `syms/dump.toml` and the code (1,728 found by the
  code, 1,709 of the dump's 1,789); the agents report code that falls outside their function.
- **Consolidation** (names, state / mode enums, fields, shared addresses, value sets, readability), as for
  Revenge and World Tour, after the decomp.
