# WCW vs. nWo: World Tour: decomp plan for the match overlay

Written 2026-12-10. Static only, like the No Mercy, VPW2 and Revenge work: nothing here gets run, so "decompiled"
means read and audited against the machine code, not replayed. The method is Revenge's
(`../../revenge/provenance/decomp_plan.md`): decomp by difference from an earlier decomp, here the Revenge C++ in
`games/revenge/src`, then audit against World Tour's own machine code.

## Where it stands

ovl_b (text 0x80090000-0x800E5F70) has 585 functions (351,552 bytes; the recomp's symbol dump is now seeded
into the IDA build, which added ten small functions nothing calls). By what is known about each
(`_local/sym/worldtour.sqlite`, `py tools/decomp/pair_groups.py _local/wt_decomp --game worldtour`):

| | Functions | Bytes |
|--|--|--|
| Paired with a Revenge function that is decompiled, pairing `likely` | 304 | 208,268 |
| Paired with a decompiled Revenge function, pairing `guess`, or with one of the same name that no matcher paired (9) | 139 | 73,872 |
| Named, no decompiled Revenge counterpart (12 of them pair with a Revenge main-segment function, which is not decompiled) | 132 | 69,284 |
| Unnamed (empty `jr ra` stubs and two small leaf functions nothing calls) | 10 | 128 |

So 443 functions, four fifths of the overlay's code, have a counterpart in `games/revenge/src`: more than Revenge had
in No Mercy (340 of 653), as World Tour and Revenge are one year apart. World Tour names every function of the
overlay already, from reading its own code (2026-10-30 to 11-01), and Revenge's names were first carried from
it, so most of the pairing was there to be read back.

What differs from Revenge in the setting-up:

- **World Tour is compiled without optimisation** (IDO with no -O: every argument spilled to the stack, every
  statement reloading what it reads; `rng_match` is 136 bytes here, 100 in Revenge). Identical-code matching
  finds nothing in the overlay, and the instruction line-up that map_fields.py does is weak; the asm, on the
  other hand, is easy to follow and shows the declared types in its load widths.
- **World Tour keeps its own names.** Its names were read from its own code, so a pairing is noted on the
  function (`[Paired with Revenge NAME (0x...) by METHOD, STATUS]`) and replaces the name only where World Tour's
  was a `guess` and Revenge's pair is `likely` (six functions in the overlay; `was` in `from_revenge.toml`).
  Handler names (`states.toml`, `ai.toml`) and names with Revenge's state or mode numbers never replace one.
- **The record fields take Revenge's names** (below), so the Revenge C++ keeps its field accesses.
- **No handler context** here either: the handlers read `g_cur_*` globals as Revenge's do.

## Approach: decomp by difference from Revenge

As for Revenge: the decompiling agent gets the function's disassembly and pseudocode, the C++ of its Revenge
counterpart, and the record layouts of both games, writes this game's C++ and lists every difference; the
auditor gets the new C++ and the disassembly only, and checks it instruction by instruction. Verified fixes are
applied in a fix stage inside the batch. Code goes in `games/worldtour/src/` (README there), laid out like `games/revenge/src/`
(a function goes in the file its counterpart is in). The briefs are `_local/wt_decomp/PORT.md`, `AUDIT.md` and
`FIX.md`, run by `_local/wt_decomp/wf.js` and integrated by `_local/wt_decomp/integrate.sh`.

Things the decomp agents need told, beyond Revenge's brief:

- The unoptimised code: compare behaviour, not shape; take types from the load widths; a value left in `v0`
  that the caller reads is a return value.
- World Tour's symbol `g_cur_partner` is Revenge's `g_cur_rec_c` (the record of +0x341); there is no pointer to
  the tag partner's record. The host globals in `wt_host.h` carry Revenge's names.
- The flag words are at +0x18 / +0x1C with other bit values (CPU-controlled `flags_lo` 1, Revenge 4); Revenge's
  `flags_hi::` / `flags_lo::` / `flags78::` names do not carry over.
- `state::` / `ai_mode::` names exist for every entry (`wt_state_ids.h`, `wt_ai_mode_ids.h`), lined up with
  Revenge's but unchecked: a name is used only where its value is the asm's number.
- The function names are World Tour's (278 of the 443 functions with a counterpart are named differently from their
  counterpart); a handler's number is World Tour's own.

## Needed before batches can start

1. **Pairing with Revenge. Done 2026-12-10.** Revenge -> World Tour (`--src revenge --dst wcw`):
   `tools/sym/prior_pairs.py` reads the earlier World Tour -> Revenge match back from Revenge's symbol files now
   and at its first commit (a9345e7, before the No Mercy merge rewrote many descriptions) and from
   `../../revenge/provenance/handlers_wt.toml` (450 pairs, `_local/wt_carry/prior.tsv`); `match_games.py --keep-named`,
   `match_consts.py`, `match_calls.py --strict-seeds` (rounds until a round adds only pairs the merge drops),
   merged by `merge_carry.py --resolve --prior prior.tsv --annotate states.toml ai.toml`; then the handler
   tables lined up with `align_tables.py --paired --floor 0.6 --pairs-out` (each World Tour handler named by
   its Revenge partner) and merged with `--tables`, and more call-graph rounds. The whole run is
   `_local/wt_carry/` (inputs and `resolve_final.tsv`, the decision per already-named function). Pairs by the
   first method that found them, whole game / in ovl_b:

   | Method | Pairs | In ovl_b |
   |--------|-------|----------|
   | identical machine code | 3 | 0 |
   | constants | 105 | 51 |
   | call graph (`--strict-seeds`) | 105 | 40 |
   | the earlier World Tour -> Revenge match, read back: a description naming the World Tour function | 240 | 202 |
   | the earlier match: World Tour's state / AI-mode table line-up (`handlers_wt.toml`, Revenge's old `states.toml` / `ai.toml`) | 123 | 123 |
   | the earlier match: the same name in Revenge's first naming pass (`bulk.toml` and others at a9345e7; `guess`) | 24 | 23 |
   | the new table line-up, by similarity only (`guess`) | 7 | 7 |
   | all | 607 | 446 |

   42 of the read-back pairs in ovl_b were also found again by a matcher (counted under the matcher). The 446
   are 313 `likely` and 133 `guess`; 434 have a decompiled counterpart, 12 pair with Revenge main-segment functions
   (arena, HUD set-up, shadows, the manual camera), which are not decompiled, and go to phase 3. Nine more get a
   counterpart in `pair_groups.py` by the same name only (no matcher paired them: `camera_set`, `camera_update`,
   `wrestler_anim_invalidate`, `input_run`, `input_r`, `ai_situation`, `hud_sprite_alloc`, `results_page_draw`,
   `strike_land`); they are graded `guess` (phase 2). Against the names World Tour had: 209 pairs gave the name it
   already had (159 in ovl_b); 290 kept World Tour's name with the note (281); 7 renamed a World Tour `guess`
   name to Revenge's (6 in ovl_b: `hud_text_node` -> `hud_sprite_set_texture`, `hud_panel_4` ->
   `hud_timed_popup_animate`, `results_screen_build` -> `text_layer_build`, `camera_interest` ->
   `wrestlers_status_bits`, `run_step_corner` -> `run_step_keep_off_corner`, `input_cup_ropes` -> `input_c_up`;
   the World Tour docs and symbol files were updated); 3 clashes left alone: Revenge's `match_end` pairs with
   0x800B29A0 (`match_check_finish_flags`) while World Tour's `match_end` is 0x800B12FC, Revenge's `ai_vs_dazed`
   with 0x800B6B78 (`ai_vs_downed`) while World Tour's `ai_vs_dazed` is 0x800B6D9C, Revenge's `input_r` with
   0x800BA448 (`input_strike`) while World Tour's `input_r` is 0x800B9FE8 (which gets Revenge's `input_r` as a
   same-name counterpart, phase 2). Settle them when the functions are decompiled.
   (The third is settled, 2026-12-20, from both decompiled functions: `input_strike` is the B handler and
   pairs with Revenge's `input_b` 0x800DF99C; `input_grapple` with `input_a` 0x800DFDD4; the C-up handler
   `input_cup_opponent` 0x800BADA4 with `input_flip_opponent` 0x800E0590, no longer with the B handler.)

   The tables: 116 of the 120 states and 46 of the 48 AI modes line up with a Revenge entry (109 and 46 on a
   paired handler, 7 states by similarity only). Blind check (`--paired --blind`): at floor 0.6 the similarity
   alone puts 99 of the 109 paired states on their partner (4 wrong) and 34 of 46 modes (none wrong); at 0.7
   it is 95 / 4 wrong and 24 / 0. Not lined up: states 0x00 (the intro, Revenge's pre-bell differs),
   0x19, 0x5B, 0x6E, modes 46 and 47. `states_and_modes.md` here has the table; `symbols/wcw/state_enum.toml` /
   `ai_mode_enum.toml` give each entry its Revenge partner's enum name (unchecked).
2. **Record layouts. Done 2026-12-10** (`symbols/wcw/types.h`). `map_fields.py --src revenge --dst wcw --all
   --loose --streams 3 --src-ptr Wrestler=<Revenge's 14 record-pointer globals> AiBlock=0x800FABD0 --dst-ptr
   Wrestler=<World Tour's 8 g_cur_* globals, 0x800F1860, 0x800F1864> AiBlock=0x800F1868` (`_local/wt_carry/
   fields_all`): 620 pairs but only 7,673 instructions lined up (Revenge against No Mercy: 44,234), because
   unoptimised code does not line up with optimised; the access streams carried most votes. Checked against a
   count of every access through the record pointers in ovl_b (width and sign per offset). Result: World Tour's
   own layout (read from its code with two RAM snapshots, 2026-10-31) was right throughout; **Wrestler** (928
   bytes) now has Revenge's field names (mostly No Mercy's), each comment giving Revenge's offset, the votes and
   the name the World Tour docs use; `anim_player` / `move_params` are byte arrays as in Revenge (their layouts
   stay as `struct AnimPlayer` / `struct MoveParams`), `move` (+0x398) is MoveParams' flags word. **AiBlock**
   (84 bytes, new) from `ai.md`, the access count and Revenge's names; `g_ai_state` is typed `struct
   AiBlock[4]`, the duplicate `g_ai` (0x800F1714, the same block 4 bytes on) is gone, and `A_AI_SELF` /
   `A_AI_OPP` / `g_ai_cur_block` (0x800F1860 / 64 / 68) are new [[data]] entries. **Context globals**: the
   comment block in `types.h` lists World Tour's against Revenge's (`g_cur_wrestler` 82 of 86 votes, its second
   copy 181 of 191, `g_cur_index` = Revenge's `g_cur_slot` 32 of 33). Only 5 globals reach the 3-vote / 75 %
   mark (World Tour's globals were named already).

   Checked by hand (split or missing votes): `flags_hi` / `flags_lo` are not swapped (the streams voted 197 to
   165 for a swap, the loose line-up against it; `wrestler_set_state` clears its RERUN bit 0x1000000 in +0x1C as
   Revenge's clears 0x10000000 in +0x24); +0x14 is Revenge's `count_timer` (14 votes against 15 for +0x12,
   which is `state_step`'s noise); +0x30 is `counter_bits` (no votes; set by `block_counter`, read by the
   strike-counter states as in Revenge); joint 1 at +0x5C is Revenge's `point_120` and the joint arrays sit
   0x10 lower than Revenge's; `move_slot` (+0x370) and `move_num` (+0x372) are what the World Tour docs called
   `moveset` and `move_slot`. Four MoveParams bytes and `move_id` are read with signed loads and are now
   declared so. World Tour has no `state_counter`, `frame_flags` / `frame_flags2`, `move_link_param`, `ally_id`
   or `runner_slot`. Not settled: `slot_d` (+0x342, 1 vote), `move_num` (1 vote), the AiBlock words +0x00,
   +0x0A, +0x0E, +0x26 and +0x3E.
3. **Tools that take a game. Done 2026-12-10.** `tools/sym/games.py` has a `wcw` entry (title "World Tour",
   overlay, tables, prefix `wt_`, namespace `wt`, `dir="wt"`: the tree is `games/worldtour/src`, and `derived_from="revenge"`:
   the counterparts' game), with `src_dir()` / `derived_from()` for the tools. Taking it: `pair_groups.py`
   (`--src` defaults to the game's `derived_from`), `decomp_integrate.py`, `decomp_report.py` (the counterpart's game
   in the log), `audit_units.py`, `mips_dis.py` (`games/worldtour/regions.toml` gives it the record field
   names), `fields.py --game worldtour header`, `gen_states.py`, `gen_globals.py`, `gen_enums.py`, `codegen_diff.py`
   (no strict aliasing). New for the reverse direction: `tools/sym/prior_pairs.py`, `merge_carry.py --prior /
   --tables / --annotate`, `align_tables.py --paired / --pairs-out`. The IDA build (`tools/ida/worldtour_build_idb.py`)
   now seeds function starts and sizes from the recomp's `WCWSyms/dump.toml`. Left as for Revenge:
   `hr_draft.py`, `static_checks.py`, `table_symbols.py` (World Tour keeps its own handler names).
4. **The tree. Done 2026-12-10**: `games/worldtour/src/` (README there) and the `wt_decomp` library target
   (`-fno-strict-aliasing`), which builds; `wt_types.h`'s offset checks pass. Generated: `wt_types.h`,
   `wt_globals.h` (103 constants), `wt_state_ids.h` / `wt_ai_mode_ids.h` (120 / 48, from the line-up),
   `wt_enums.h` (only `btn::`, the N64 buttons, from Revenge's `enums.toml`). CTests `wt_globals_header` /
   `wt_enums_header`. No functions decompiled yet.
5. **Decomp briefs. Done 2026-12-10**: `_local/wt_decomp/PORT.md`, `AUDIT.md`, `FIX.md`, `wf.js`, `integrate.sh`,
   Revenge's adapted, with every rule Revenge learnt (Host memory and RDRAM, shared helpers, return types from
   the asm) and the World Tour points above.
6. **A pilot.** Not done: one small phase-1 group, decompiled, audited and fixed, before the batches, to see what
   the decomp agents make of unoptimised asm against optimised counterparts.

## Batches

Ten groups a batch, each group decompiled, audited and fixed inside the batch, then a short report and a wait.
`py tools/decomp/pair_groups.py _local/wt_decomp --game worldtour` cuts **80 groups** (at most ten functions or 7,000
bytes of code each), so 8 batches:

| Phase | Groups | Functions | Bytes | What |
|--|--|--|--|--|
| 1 | 45 | 304 | 208,268 | `likely` pairs, by the Revenge file: new (18: the counterpart is in `rv_new.cpp`, Revenge code with no No Mercy partner), misc (4), down (4), ai, grapple (3 each), aerial, frame, run (2 each), bounds, hud, match, stand, strike, tag, wrestler (1 each) |
| 2 | 20 | 139 | 73,872 | `guess` pairs and same-name counterparts: the agent first confirms or rejects the pairing; a rejected one is decompiled from the machine code alone. new (6), misc (4), grapple, strike (2 each), ai, down, math, run, stand, wrestler (1 each) |
| 3 | 14 | 132 | 69,284 | named without a decompiled counterpart; decompiled from the machine code with the World Tour docs in this folder |
| 4 | 1 | 10 | 128 | the unnamed stubs |

Phase 1 is much larger than Revenge's (32 groups): the code is longer (unoptimised) and more of it pairs. A
`guess` pair is often a handler whose earlier line-up was by table order only; its call-graph partner (the body)
is usually `likely`.

## Progress

Done 2026-12-11, every group through decomp, audit and fix inside its batch (pilot `p1_run_01`, then eight
batches): **all 585 functions** of ovl_b are in `games/worldtour/src` (87,888 instructions audited) and `wt_decomp` builds.
330 differ from their Revenge counterpart in more than offsets and numbers; 18 pairings were wrong. Per-function
notes: `decomp_log.md`. Integration settled the declarations groups disagreed on from the asm
(`vec_xz_dist_angle` returns the distance, `apron_walk` / `side_point` return values; one helper shared
between files). Real differences caught by the fix stages include an AI distance of 150 where Revenge has 200,
the pause menu's five rows, and a display-list TLUT word.

## Consolidation (done 2026-12-11)

The passes Revenge had, each checked by compiling before and after (`tools/decomp/codegen_diff.py`):

1. **Function names:** every function checked against its code; 324 renamed (table in `decomp_log.md`).
   Handlers and their one-call bodies then follow the reviewed state names (15 more).
2. **State and AI-mode enums:** `state_enum.toml` / `ai_mode_enum.toml` (120 / 48) checked entry by entry
   against this game's code (the earlier names came from the table line-up with Revenge); 15 names changed,
   among them 0x2B FlipDownedOpponentAttacker (was KnockedBack), 0x52 StrikeCounterDefender, 0x6D / 0x6E
   CatchFlyerAttacker / CatchFlyerDefender (the line-up had them one off) and 0x75 / 0x76 the eliminated
   wrestler's exit. `states_and_modes.md` has the new names.
3. **Fields:** the decomp already used named members; the one raw offset left became `joints[3]`. The decomp log's
   field notes were settled from the asm: anim-player bytes +8 / +9 are the hit window (`hit_start` /
   `hit_end`) and +0xC / +0xD the busy window (`busy_start` / `busy_end`), written `anim_player[ap::...]`;
   `region` is `s8[5]` and `end_pose` `s8` (their readers use `lb`).
4. **Shared addresses:** 260 addresses used by two or more functions named (Revenge's name where the role is
   the same), in `globals_shared.toml` plus 46 updated entries elsewhere, generated into `wt_globals.h` (302
   constants); 1,070 bare addresses replaced, 24 older names corrected (`A_OPP_ANGLE` was the base of the
   opponent-relation record: now `A_OPP_REL`, with `A_OPP_DISTANCE` / `A_FACING_TO_OPPONENT` in it).
   `A_DIR8_ANGLES` is the 0-based table and `A_DPAD_ANGLES` (4 bytes earlier) the 1-based view.
5. **Value sets and flag bits:** 39 namespaces (334 values) in `enums.toml`, generated into `wt_enums.h`,
   written into the code unit by unit with a review each.
6. **Readability:** locals and per-step headers in 27 units, each reviewed.

Every pass compiled to identical machine code, except the field-type change, which reordered registers in
`apply_damage` and `match_tick` only. CTests `wt_globals_header` / `wt_enums_header` keep the headers in step
with the symbol files. Nothing has been run against the game.

Done 2026-12-13, for all games at once: Revenge / World Tour AI mode 3 RunInAndCounter (holds B into a strike,
never runs) is now StrikeThenReact (No Mercy / VPW2 mode 3, a real run, keep RunInAndCounter); WalkToOpponent (a
dive at an opponent on the floor in every game) is DiveAtOpponentOnFloor; PressCLeftAtDownedOpponent (C-up here)
is FlipDownedOpponent.

## Main segment (decompiled 2026-12-13)

The main-segment functions the overlay depends on, to be decompiled the way WrestleMania 2000's were
(`../wwf_wrestlemania_2000/decomp_plan.md`, "Main segment"): by difference from No Mercy's
`games/nomercy/src/nm_main_*.cpp`, then audit and fix per group. Static only. Revenge's main segment is not decompiled, so
the counterparts are No Mercy's, reached through the pairings World Tour already has: World Tour's description
names a Revenge partner (`symbols/wcw/from_revenge.toml`), and that partner's names the No Mercy one
(`symbols/revenge/from_nomercy.toml`).

**Done 2026-12-13:** all 203 game-code functions (21 groups, two batches), 13,967 instructions audited, `wt_decomp`
builds without warnings; per-function notes in `main_decomp_log.md`. 68 differ from No Mercy beyond offsets; 7
pairings were wrong (`vec3_set`, `attire_ptr`, `tex_pal_load`, `vec_xz_near_zero`, `rope_side_free`, `text_load`,
`absf_b`: names to revisit). The 45 boundary functions are stubs in `games/worldtour/src/wt_libultra.h` / `.cpp`, each stopping
at `WT_UNDECOMPILED`. The one real fix the fix stages made: `fade_quad_build` writes 8 G_FILLRECTs down to y 240, not
No Mercy's 12 down to 360 (the unrolled loop exits at 0x8000829C after two passes). Integration
(`_local/wt_main/fix_b1.py`, `fix_b2.py`): `vtx_bounds_ll_div` (the inline `__ll_div`) shared through `wt_funcs.h`;
both forms (RDRAM address and host pointer) of `func_80013950` (guMtxXFMF), `func_800020EC` (func_80010F74 passes
stack vectors) and `mtx_identity` (guScaleF's host matrix); `osDriveRomInit` returns u32 (`models_init` stores the
PI handle at 0x80047BD0); `wrestler_voice_sound` returns s16 and `anim_frame_events` plays that value, not the
event code (0x8000B2DC); the two host-only stack stand-ins (0x807FE500, 0x807FE540) listed in `wt_host.h`.
`decl_check.py games/worldtour/src`: no mismatches.
Checked 2026-12-13: `func_8000FECC` (frees and zeroes a rope node's +12 / +16; No Mercy's `rope_side_free`) was not missed, since the closure has it (group `p4_main_unsorted_05`, `wt_main_ropes.cpp`) and it matches the asm. A scan of the 203 for `jalr`, `j` tail calls and taken addresses, and of the data for pointers to main functions, finds one function outside the walk: `gfx_thread_main` (0x80003450), the graphics thread entry `gfx_thread_init` hands to `osCreateThread` (not decompiled).

**The main segment is compiled with optimisation**, unlike the overlay: registers kept across statements, filled
delay slots, `beql` / `bnel`, leaf functions without a frame (`heap_alloc`, `text_release`, the game code on both
sides of the library alike). So it is built like No Mercy's main segment and should line up with it much more
closely than the overlay does with Revenge's; the briefs say so.

**Scope** (`tools/decomp/main_closure.py --game worldtour`, into `_local/wt_main/main_funcs.json`): the 92 main
functions the overlay calls directly (`jal` targets below 0x80090000; 86 game code, 6 library), plus their own
main callees transitively, stopping at the library: **248 functions, 203 to decomp (55,868 bytes), 45 boundary**.
Only `jal` calls are followed (none of the 203 has a `jalr`). 83 of the 203 are already declared in
`wt_funcs.h` (the overlay calls them); their group entries carry that declaration as `declared`.

**The library start.** World Tour's library is not the top of the main segment, as in No Mercy and
WrestleMania 2000, but a band inside it, as in Revenge: **0x800112D0 (osInitialize) to 0x80027060**. Below it is
game code up to `game_thread_start` (0x800110D0) and the game thread (0x80011134, which calls `gfx_thread_init`,
`pads_init`, `file_table_init`); the last library function is 0x80026D1C, and from 0x80027060 (a character
lookup the text code calls) the game code resumes: `str_copy`, `attire_ptr`, the text and font code
(`text_load` 0x80028E90, ...), 32 of the 203 (7,520 bytes). The default rule (the function paired with No
Mercy's `osDriveRomInit`, here 0x80011990, "and up") would cut both ways: it lets osInitialize-to-0x80011990 in
by name only and stops the text code as library. `main_closure.py` now takes a range per game (`LIB_RANGE`, with
`--lib-end`), and reads the No Mercy partner through the earlier decomp (Revenge) when the game's own description
names none. Seven functions inside the band are game code and are decompiled: `rng_main`, `mtx_translate`,
`mtx_identity`, `sinf` / `cosf` (their No Mercy counterparts are decompiled), and two the index had no pairing for,
found by lining their callers' call sites up with No Mercy's and reading the code (`NM_PAIR_EXTRA`): 0x80013950
is guMtxXFMF (No Mercy's `mtx_mul_point`; the overlay already calls it as `func_80013950`) and 0x8001C710 guScaleF
(`mtx_scale`).

**Groups** (`pair_groups.py --funcs-file main_funcs.json --src nomercy --funcs 12`): **21 groups**, targets
mirroring No Mercy's files (`nm_main_boot.cpp` -> `wt_main_boot.cpp`; a few into `wt_model.cpp`, `wt_math.cpp`,
`wt_rng.cpp`, `wt_strings.cpp`, `wt_anim.cpp`, and 12 into the existing `wt_main_texdl.cpp`, which already holds
overlay functions paired with No Mercy's `nm_main_texdl.cpp`). A pairing through Revenge is `likely` only when
both links are (`nm_pair_status` in `main_funcs.json`, read by `pair_groups.py`).

| Phase | Groups | Functions | Bytes | What |
|--|--|--|--|--|
| 1 | 7 | 60 | 19,744 | `likely` pairs: main_misc (4), main_texdl, main_textures, model |
| 2 | 5 | 46 | 16,020 | `guess` pairs (the decomp agent confirms the pairing first): main_misc (3), main_boot, model; includes the same-name-only pairs (`atanf`, `sprite_init`, `text_load`, ...), pairs renamed on the way (`lzss_decompress` / `lzss_decode`, `tex_pal_load` / `texts_init`, `vec_xz_near_zero` / `barrier_side_get`: check these) and the two hand pairs |
| 3 | 2 | 19 | 6,212 | named, no decompiled counterpart (`mtx_mul4`, `mtx_rotate_xyz`, the sound front end `crowd_sound_play` / `sound_play_event` / `wrestler_grunt`; `models_init`, `model_build_nodes`, `model_load_textures`, `blood_apply`, ... pair with Revenge main functions No Mercy has no partner for); 6 placed by their neighbours' file |
| 4 | 7 | 78 | 13,892 | unnamed, from the machine code alone; 11 placed in the file both paired neighbours are in (`target_from: neighbours`), 67 in `wt_main_unsorted.cpp` |

**Boundary** (`_local/wt_main/boundary.json`, from `make_boundary.py`; `games/worldtour/src/wt_libultra.h` / `.cpp` written
from it by `make_libultra.py`, each stub stopping at `WT_UNDECOMPILED`, `sqrtf_n64` the host `std::sqrt`;
`wt_funcs.h` includes `wt_libultra.h`). World Tour links an older libultra than No Mercy and a different sound
library: libaudio's compressed-sequence player (`alCSP*`) and sound player (`alSndp*`) where No Mercy has libmus.
So masked machine code finds almost no identical function in No Mercy's library (`__osRestoreInt`,
`osSetIntMask`, `sqrtf` only); the unnamed ones were identified by their callers' call sites lined up with No
Mercy's (pads, matrices) and by reading the code (the libaudio event numbers: AL_SEQP_VOL_EVT 10, SEQ 13, PLAY 15,
STOPPING 17; the sound player's older numbering, stop 1, pan 2, volume 3, pitch 4, FX 8, play 0).

| Address | World Tour name | Stub | No Mercy stub | What |
|--|--|--|--|--|
| 0x80011560 | osCreateThread | osCreateThread | osCreateThread | |
| 0x800116B0 | osStartThread | osStartThread | osStartThread | |
| 0x80011990 | osDriveRomInit | osDriveRomInit | osDriveRomInit | |
| 0x80011AE0 | osCreateMesgQueue | osCreateMesgQueue | osCreateMesgQueue | |
| 0x80011C20 | osSendMesg | osSendMesg | osSendMesg | |
| 0x80011D70 | sub_80011D70 | func_80011D70 | func_80034310 | osInvalDCache (cache ops 0x15 / 0x11) |
| 0x80011E20 | osEPiStartDma | osEPiStartDma | osEPiStartDma | |
| 0x80011F00 | osRecvMesg | osRecvMesg | osRecvMesg | |
| 0x800120C0 | mem_zero | mem_zero | mem_zero | bzero |
| 0x80012500 | osViSetMode | osViSetMode | osViSetMode | |
| 0x80012570 | osViBlack | osViBlack | osViBlack | |
| 0x800126C0 | osSetIntMask | osSetIntMask | osSetIntMask | |
| 0x80012CA0 | mem_copy | mem_copy | mem_copy | bcopy |
| 0x80012FB0 | osViSetSpecialFeatures | osViSetSpecialFeatures | osViSetSpecialFeatures | |
| 0x8001358C | sub_8001358C | (none) | (none) | `__ll_div`: written inline as a 64-bit divide with the break 7 / break 6 checks |
| 0x800138CC | sub_800138CC | (none) | (none) | `__ll_to_f`: written inline as `(f32)(s64)x` |
| 0x800139F0 | mtx_mul_obj | mtx_mul_obj | mtx_mul_obj | guMtxCatF-shaped |
| 0x80013B60 | sub_80013B60 | func_80013B60 | func_80038A60 | guNormalize |
| 0x80013BF0 | sqrtf | sqrtf_n64 | sqrtf_n64 (`nm_math.h` inline) | `sqrt.s`: host `std::sqrt`, exact; not a stop |
| 0x80013C00 | virt_to_phys | virt_to_phys | virt_to_phys | osVirtualToPhysical |
| 0x80015A3C | sub_80015A3C | func_80015A3C | (none) | alCSeqNew |
| 0x80015FA0 | sub_80015FA0 | func_80015FA0 | (none) | alCSPSetSeq |
| 0x80015FE0 | sub_80015FE0 | func_80015FE0 | (none) | alCSPPlay |
| 0x80016010 | sub_80016010 | func_80016010 | (none) | alCSPGetState |
| 0x80016020 | sub_80016020 | func_80016020 | (none) | alCSPStop |
| 0x80016050 | sub_80016050 | func_80016050 | (none) | alCSPSetVol |
| 0x800167A0 | sub_800167A0 | func_800167A0 | (none) | alSndpSetSound |
| 0x800167E0 | sub_800167E0 | func_800167E0 | (none) | alSndpStop |
| 0x80016880 | sub_80016880 | func_80016880 | (none) | alSndpAllocate |
| 0x80016920 | sub_80016920 | func_80016920 | (none) | alSndpSetPriority |
| 0x80016950 | sub_80016950 | func_80016950 | (none) | alSndpSetFXMix |
| 0x800169B0 | sub_800169B0 | func_800169B0 | (none) | alSndpSetPitch |
| 0x80016A10 | sub_80016A10 | func_80016A10 | (none) | alSndpSetPan |
| 0x80016A70 | sub_80016A70 | func_80016A70 | (none) | alSndpSetVol |
| 0x80016AD0 | sub_80016AD0 | func_80016AD0 | (none) | alSndpPlay |
| 0x80017710 | sub_80017710 | func_80017710 | func_80039890 (flag 0) | osMotorStop (a function of its own in this libultra) |
| 0x80017878 | sub_80017878 | func_80017878 | func_80039890 (flag 1) | osMotorStart |
| 0x80017B60 | sub_80017B60 | func_80017B60 | func_800399D4 | osMotorInit |
| 0x80017D30 | sub_80017D30 | func_80017D30 | func_80034590 | osContStartReadData |
| 0x80017DF4 | sub_80017DF4 | func_80017DF4 | func_80034618 | osContGetReadData |
| 0x80017F90 | sub_80017F90 | func_80017F90 | func_800344F0 | osContStartQuery |
| 0x80018014 | sub_80018014 | func_80018014 | func_80034570 | osContGetQuery |
| 0x8001BD90 | mtx_perspective | mtx_perspective | mtx_perspective | guPerspectiveF-shaped |
| 0x8001C020 | mtx_lookat | mtx_lookat | mtx_look_at | guLookAtF-shaped |
| 0x8001C7B0 | mtx_ortho | mtx_ortho | mtx_mul4 | guOrthoF-shaped |

Five of these are already declared in `wt_funcs.h`'s "not decompiled yet" list because the overlay calls them
(`mtx_lookat`, `mtx_mul_obj`, `mtx_ortho`, `sqrtf_n64`, `virt_to_phys`), with the same signatures. Note World
Tour's own `mtx_mul4` (0x80002004) is game code (a 4x4 product, decompiled), not No Mercy's `mtx_mul4` stub.

**How to run.** `_local/wt_main/` has `PORT.md`, `AUDIT.md`, `FIX.md` (the WrestleMania 2000 main briefs, with
World Tour's specifics: counterparts from No Mercy through Revenge, optimised code, libaudio, the library band,
the host globals of `wt_host.h`), `wf.js` and `integrate.sh` (which also runs `decl_check.py games/worldtour/src`). Batches as
for the overlay: `wf.js` over 8-12 group ids, `sh _local/wt_main/integrate.sh GROUP...`, `decomp_report.py
_local/wt_main main_decomp_log.md --game worldtour` (not `decomp_log.md`: that is the overlay's). To regenerate:

```
py -I tools/decomp/main_closure.py --game worldtour --out _local/wt_main/main_funcs.json
py -I _local/wt_main/make_boundary.py
py -I _local/wt_main/make_libultra.py
py -I tools/decomp/pair_groups.py _local/wt_main --game worldtour --src nomercy --funcs-file _local/wt_main/main_funcs.json --funcs 12
```

## Not in this plan

- **The rest of the main segment** (672 functions in the IDA build; 203 are in the section above). Boot, menus
  and what only other screens call are out of scope.
- **Running anything.** The emulator build loads No Mercy only.
- **VPW64**, which should follow World Tour closely; no ROM here.
