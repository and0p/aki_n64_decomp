# WCW/nWo Revenge: decomp plan for the match overlay

Written 2026-12-10. Static only, like the No Mercy and VPW2 work: nothing here gets run, so "decompiled"
means read and audited against the machine code, not replayed. The method is VPW2's
(`../virtual_pro_wrestling_2/decomp_plan.md`): decomp by difference from the No Mercy C++ in `games/nomercy/src`,
then audit against Revenge's own machine code.

## Where it stands

ovl_b (text 0x80090000-0x800E2B10) has 653 functions (338,520 bytes). By what is known about each
(`_local/sym/revenge.sqlite`, `py tools/decomp/pair_groups.py ... --game revenge`):

| | Functions | Bytes |
|--|--|--|
| Paired with a No Mercy function that is decompiled, pairing `likely` | 225 | 143,384 |
| Paired with a decompiled No Mercy function, pairing `guess` | 115 | 45,920 |
| Named (mostly from World Tour), no No Mercy counterpart found | 271 | 112,444 |
| Unnamed | 42 | 36,772 |

So 340 functions, a little over half the overlay's code, have a counterpart in `games/nomercy/src`. That is
much less than VPW2's three quarters: Revenge is two years and one game (WrestleMania 2000) before No
Mercy, and its state table has 146 entries to No Mercy's 211. Revenge is compiled with optimisation
like No Mercy, so the code does line up where the function is the same.

What differs from VPW2 in the setting-up:

- **Revenge already had names**, from World Tour (`from_worldtour.toml`, `bulk.toml`, `states_aligned.toml`
  and the old `states.toml` / `ai.toml`). The No Mercy pairings were weighed against them (below).
- **The state handlers take no argument.** There is no handler context record: the handlers read
  globals that `wrestler_update` fills each frame (`g_cur_wrestler` and its second copy `0x800FAF5C`,
  the opponent, partner and two more records, the slot, the buttons). No Mercy's `WrestlerCtx` holds
  the same things; `types.h` lists which global stands for which member. 76 of the 134 state handlers
  are a single call to a body function, where the code is.
- The flag words are packed differently (`flags_hi` / `flags_lo` at +0x20 / +0x24 hold what No Mercy
  spreads over `flags80`, `location`, `flags88` and others), so masks must come from this game's code,
  as with VPW2's `flags5c`.

## Approach: decomp by difference from No Mercy

As for VPW2: the decompiling agent gets the function's disassembly and pseudocode, the C++ of its No Mercy
counterpart, and the record layouts of both games, writes this game's C++ and lists every difference;
the auditor gets the new C++ and the disassembly only, and checks it instruction by instruction.
Verified fixes are applied by the lead. Code goes in `games/revenge/src/` (README there), laid out like
`games/nomercy/src/` (a function goes in the file its counterpart is in).

Things the decomp agents need told, beyond VPW2's brief:

- A handler is `void state_XX_name()` and reads `g_cur_wrestler` (one host pointer for both N64
  copies) where No Mercy reads `ctx->self`; the other context members likewise (`rv_host.h`).
- A function named after a No Mercy function whose number is in the name (`state_22_strike`, a body)
  carries No Mercy's number; the handlers in `states.toml` carry Revenge's (`state_1E_strike`).
- A name from World Tour is kept where it had the stronger evidence; its description then ends with
  `[Paired with No Mercy NAME (0x...) by METHOD, STATUS; name kept ...]`. A function that took the No
  Mercy name has `was` (its old name) in `from_nomercy.toml`. 26 functions are paired only because
  their World Tour name is also a No Mercy name (`by the same name only`, status `guess`).

## Needed before batches can start

1. **Pairing with No Mercy. Done 2026-12-10.** `match_games.py --keep-named`, `match_consts.py`,
   `match_calls.py --strict-seeds` (four rounds until nothing new), merged by `merge_carry.py
   --back-refs --resolve --carried states_aligned.toml` into `symbols/revenge/from_nomercy.toml`
   (255 entries). The handler tables lined up with `table_symbols.py --game revenge` (states.toml /
   ai.toml rewritten; the World Tour line-up that named them before is in `handlers_wt.toml` here and
   in each handler's description after "Before"). Pairs, whole game / in ovl_b:

   | Method | Pairs | In ovl_b |
   |--------|-------|----------|
   | identical machine code | 109 | 13 |
   | constants | 59 | 20 |
   | call graph (`--strict-seeds`: seeded only from No Mercy pairings) | 213 | 139 |
   | the earlier Revenge -> No Mercy match, read back from No Mercy's descriptions (`--back-refs`) | 57 | 50 |
   | state / AI-mode table line-up (handlers; 37 rest on a paired function, 55 on table order and similarity) | 92 | 92 |
   | the World Tour name is also a No Mercy name, no matcher pairing (`guess`) | 34 | 26 |
   | all | 564 | 340 |

   Against the names Revenge had: 165 pairs gave the name it already had; 52 renamed a function to the
   No Mercy name (a World Tour-based name with equal or weaker evidence, mostly call-graph pairs and
   the earlier reverse match, e.g. `move_apply_hit` stays but `match_end` became `match_result`,
   `wrestler_floor_height` became `head_look_update`); 17 kept the existing name because it had
   stronger evidence (read from this game's code in `bulk.toml`, or a `likely` World Tour pair against
   a `guess` No Mercy one); 1 clash left alone: No Mercy's `lying_body_dist` pairs with 0x800D7128
   (`ground_approach_plan` here), while the World Tour pairing gives that name to 0x800D3EEC. The full
   list is `_local/revenge_carry/resolve_final.tsv` (regenerated by the merge).

   The tables: 76 of the 146 states have a No Mercy partner (30 on a function pairing, 46 on order and
   similarity, `align_tables.py` floor 0.7: two games apart, the blind check recovers 15 of 19 named
   entries at 0.7 and 11 at 0.9), and 22 of the 62 AI modes (7 and 15). Entries without a partner
   that look like No Mercy's by name and place (0x0A turnbuckle, 0x45 / 0x46 the lock-up, 0x49 / 0x4A
   the move, 0x4F / 0x50 the whip catch) are left for the decomp agents to confirm. `states_and_modes.md`
   here has the table.
2. **Record layouts. Done 2026-12-10** (`symbols/revenge/types.h`, replacing World Tour's copy).
   `map_fields.py --src nomercy --dst revenge --all --loose --streams 3 --dst-ptr Wrestler=<the ten
   g_cur_* globals> AiBlock=0x800FABD0 --src-ptr AiBlock=0x8015A6F0 --ctx-globals WrestlerCtx`: 514
   pairs, 44,234 instructions lined up. The exact-register line-up alone found few Wrestler fields
   (44): Revenge's register allocation differs from No Mercy's and its handlers reload
   `g_cur_wrestler` from a global where No Mercy keeps `ctx->self`, so `--loose` (operations only, lui
   left out), `--streams` (the two functions' record accesses alone, in order) and the pointer globals
   were added. Result: **Wrestler**, 944 bytes, 46 fields named (No Mercy's names, vote counts per
   method in each comment); **AiBlock**, 96 bytes (Revenge's own reading from `ai.md`, widths from a
   count of every access through `g_ai_cur_block`; No Mercy has no struct for its 176-byte block, so
   only five offsets got a No Mercy offset); the **context globals** (13, in `globals.toml`); and 53
   **globals** paired with named No Mercy ones at 3+ votes and 75 % (`globals.toml`, e.g.
   `g_match_type` 0x8007E280, `g_match_rules` 0x8007F0A0, `A_AI_SELF` 0x800FAF58). The record-pointer
   globals are typed `struct Wrestler *` / `struct AiBlock *`, so the pseudocode names the fields.

   Checked by hand against the pseudocode (split or missing votes): `state` +0x0A and `state_step`
   +0x0C (`wrestler_set_state_now` writes them; the streams' votes for +0x20 / +0x24 are noise), +0x0E
   is `state_counter` (zeroed with the step, used as per-state flag bits, as VPW2's +0x58; no votes),
   `state_flags` +0x360 (zeroed there too), `turn_step` +0x348 (`angle_add(facing, +0x348)`; the
   +0x368 in `wrestler.md` is wrong), `hit_flags` +0x30 (4 of 9 votes; the hit states test its high
   bits), `counter_bits` +0x3A (1 vote; the counter states test its bits), `ring_zone` +0x3C, the
   slot bytes +0x351 / +0x352 / +0x353 / +0x355 against the records `wrestler_update` loads (No Mercy's
   rec_c / rec_d / opponent / rec_b), the partner's flag words copied to +0x358, `frame_flags` +0x37 and
   +0x38 (cleared every frame). Not settled: `count_timer` +0x16 also draws No Mercy's `aux_timer`
   votes (one counter here for both?); No Mercy's `flags80`, `location`, `flags88` and `flags8a` /
   `end_flags` votes are split between +0x20, +0x24 and noise; the joint array (stride 16 here, but
   the votes do not agree on where joint 1 is); `move_params` +0x38C is not laid out.
3. **Tools that take a game. Done 2026-12-10.** `tools/sym/games.py` holds each game's title,
   overlay range, tables, file prefix and namespace, and the tools read it instead of their own
   tables: `mips_dis.py --game revenge` (it already took any game; `games/revenge/regions.toml`
   gives it the record field names), `audit_units.py --game revenge`, `pair_groups.py --game revenge`,
   `decomp_integrate.py --game revenge`, `decomp_report.py --game revenge`, `fields.py --game revenge
   header`, `codegen_diff.py` (strict aliasing per game), `merge_carry.py`, `match_calls.py`,
   `map_fields.py`, `table_symbols.py` (a `revenge` entry). New: `tools/sym/fields_header.py` drafts a
   struct from `map_fields.py`'s votes. Left as for VPW2: `hr_draft.py`, `static_checks.py`, and the
   generated-header tools (`gen_states.py`, `gen_globals.py`, `gen_enums.py`), which come with the
   consolidation passes.
4. **The tree. Done 2026-12-10**: `games/revenge/src/` (README there) and the `revenge_decomp` library
   target (`-fno-strict-aliasing`, like `vpw2_decomp`), which builds; `rv_types.h`'s offset checks pass.
   No functions decompiled yet.
5. **A pilot.** Not done: the first small run (one phase-1 group, decompiled and audited) should come before
   the batches, as for VPW2, to see what the decomp agents trip over without a context record.

## Batches

Ten groups a batch, each group decompiled, audited and fixed inside the batch, then a short report and a
wait. `py tools/decomp/pair_groups.py _local/revenge_decomp --game revenge` cuts **83 groups** (at most ten
functions or 7,000 bytes of code each), so about 8 batches:

| Phase | Groups | Functions | Bytes | What |
|--|--|--|--|--|
| 1 | 32 | 225 | 143,384 | `likely` pairs, by the No Mercy file: misc (6), frame (3), down (3), grapple (3), run (3), ai, stand, strike, tag (2 each), camera, hud, match, math, pause, wrestler (1 each) |
| 2 | 16 | 115 | 45,920 | `guess` pairs: the agent first confirms or rejects the pairing; a rejected one is decompiled from the machine code alone |
| 3 | 29 | 271 | 112,444 | named without a decompiled counterpart (mostly World Tour names, a few read from this game's code); decompiled from the machine code, using `../../worldtour/docs/` and this folder's notes |
| 4 | 6 | 42 | 36,772 | unnamed, from the machine code alone |

Phase 3 is much larger than VPW2's (7 groups): a third of the overlay has no No Mercy counterpart found.
Some of it will turn out to be No Mercy functions the matchers missed; the decomp agents report a likely
counterpart, and a call-graph round after the first batches (seeded from the confirmed pairs) should
move some of phase 3 into 1 and 2.

## Progress

Done 2026-12-10, every group through decomp, audit and fix inside its batch (pilot `p1_run_01`, then eight
batches): **all 653 functions** of ovl_b are in `games/revenge/src` (84,630 instructions audited) and
`revenge_decomp` builds. 302 differ from No Mercy in more than offsets and numbers; 36 pairings were wrong
(decompiled from the machine code either way). Per-function notes: `decomp_log.md` (`tools/decomp/decomp_report.py`).

At integration (the fix stage had already settled each audit, so `decomp_integrate.py` ran with the audit files
moved aside; `_local/revenge_decomp/integrate.sh`), declarations that groups disagreed on were settled from the
asm: `keep_in_bounds_self` / `_pair` / `_pair_c` return the full 32-bit result of `keep_in_bounds` (as u16 the
crowd-weapon test in `state_01_standing` could never fire), `input_crowd_weapon` takes the open sides crossed as
a fourth argument, `clock_tick` works on an RDRAM address, `wrestler_slide` / `wrestler_spirit_tick` return
values. Helpers one group kept `static` but others call are shared. Open naming and type points from the fix
stages are collected in `_local/revenge_decomp/NOTES.md` for the consolidation passes.

## Consolidation (done 2026-12-10)

The passes VPW2 had, each checked by compiling before and after (`tools/decomp/codegen_diff.py`):

1. **Function names:** every function checked against its code; 276 changed (table in `decomp_log.md`).
   Handlers and their one-call bodies then renamed after the reviewed state names
   (`state_XX_<state name>` / `..._body`, 143 more).
2. **State and AI-mode enums:** `state_enum.toml` / `ai_mode_enum.toml` (146 / 62), generated into
   `rv_state_ids.h` / `rv_ai_mode_ids.h`; 1,237 uses by name.
3. **Fields and shared addresses:** 10 Wrestler fields and the AI block renamed to No Mercy's AI names (the
   `move_slot` byte split fixed a host-layout mix-up between its writer and readers); 308 shared addresses in
   `globals.toml` / `globals_shared.toml`, generated into `rv_globals.h`, 1,251 bare addresses replaced.
4. **Value sets and flag bits:** 37 namespaces in `enums.toml`, generated into `rv_enums.h`.
5. **Readability:** locals and per-step headers in 29 units, each reviewed.

Every pass after the fields compiled to identical machine code; the field pass changed only register order
where named members replaced `wf<>` views. CTests `rv_globals_header` / `rv_enums_header` keep the headers in
step with the symbol files. Nothing has been run against the game.

## Main segment (decompiled 2026-12-13)

The main-segment functions the overlay depends on, decompiled the way the overlay was (by difference from No
Mercy's `games/nomercy/src/nm_main_*.cpp`, then audit and fix per group), as WrestleMania 2000's was
(`games/wm2000/provenance/decomp_plan.md`, "Main segment"). Static only.

**Decompiled 2026-12-13:** all 196 game-code functions (20 groups in two batches), 17,666 instructions audited,
`revenge_decomp` builds with no new warnings; per-function notes in `main_decomp_log.md`. 104 differ from No Mercy
beyond offsets; 11 pairings were wrong. The 39 boundary functions stay stubs (below). Fixes the fix stages made:
`camera_viewproj_set` wrote its product to 0x80040288 (it is 0x80048288), `fade_quad_build`'s depth is -15000.0f
(0xC66A6000; the disassembler's annotation said -14976), shift counts masked to 5 bits as the hardware does
(`material_dl_build_prim`), `hud_image_build` reads the palette pointer after storing G_SETTIMG, `func_80028E28` /
`func_800295B4` take `u32` flags, and `func_80011334` passes `func_80001CA0` RDRAM points. Integration
(`_local/revenge_main/fix_b1.py`, `fix_b2.py`): both forms of `mtx_mul_point` (RDRAM address and host matrix);
`attire_field74` takes the roster word as s32 (a0 passed on whole); declarations from the asm for
`material_dl_build` (returns u32), `func_80029A24` (`u32(u32, s32, u32)`), `tex_paint_mask`, `func_8000B370`,
`func_80029868`; `file_read`'s record is a host `u32[4]` for every caller (each passes `addiu a0, sp, N`, its own
frame); `cur_frame_sp` moved to `rv_host.h`. Host-only RDRAM scratch (0x807FFE00-0x807FFE1B for `func_80011334`,
0x807FFF00-0x807FFF1F for `text_create`'s number string) is listed in `rv_host.h`. `tools/decomp/decl_check.py
games/revenge/src`: no mismatches.

**Scope** (`tools/decomp/main_closure.py --game revenge`, into `_local/revenge_main/main_funcs.json`): the 97
main functions the overlay calls directly (`jal` targets below 0x80090000), plus their own main callees
transitively, stopping at the library: **235 functions, 196 to decomp (70,760 bytes), 39 boundary**. Only `jal`
calls are followed (none of the 196 has a `jalr`). 90 of the 196 are already declared in `rv_funcs.h` (the
overlay calls them); their group entries carry that declaration as `declared`, which the decomp agent keeps.

**The library is a band, not the tail of main.** No Mercy's (and WrestleMania 2000's) library runs from
`osDriveRomInit` to the end of main. Revenge's sits in the middle: **0x80013260-0x80028B48**, with game code on
both sides. The start is the first music-library function after `game_thread_start` (0x800130A0) and the game
thread body (0x80013108, which calls game code); 0x80013260 has the same masked machine code as No Mercy's
0x80026D40 (the function after its `osDriveRomInit`), 0x800137F0 as No Mercy's 0x800271E8 (master volume), and
from there to 0x80028AB0 nearly every function has the same code as one in No Mercy's library (libultra, the gu
builders, `__osSi*`, the 64-bit compiler helpers at 0x800286F0 / 0x800289B0 = No Mercy's 0x8003FFC0 /
0x80040280). Game code resumes at `hex_digit_ptr` 0x80028B48 (No Mercy's 0x80007F80: the text, attire and
HUD-buffer code, which No Mercy links early in main). The symbol index pairs Revenge's 0x80021AA0 with No Mercy's
`osDriveRomInit` 0x80026BE0, the default library start, which is wrong twice over: it is mid-band, and its code is
`osCartRomInit`'s (older libultra: PI domain 0xB0000000, returns the handle `models_init` stores). The default
rule (library from 0x80021AA0 up) gave 245 functions, 207 to decomp: it would have decompiled 18 library functions below
0x80021AA0 (the music library and its internals, guRotateF, guNormalize, two controller calls) and stubbed 7 game
functions above the band (`hud_buffers_free`, 0x8002B7E0, ...). `main_closure.py` takes the band from its `LIB_RANGE` table (or
`--lib-start` / `--lib-end`).

A function is the boundary when it has a libultra / C-library name, a syscall / COP0 / cache instruction or a
0xA4xx hardware address, or sits in the band, unless No Mercy decompiled its counterpart as game code: `sinf_n64` /
`cosf_n64` (`nm_math`), `rng_main` (`nm_rng`), `mtx_identity` / `mtx_translate` / `mtx_mul_point` and 0x8001BE70
(guScaleF: `mtx_identity`, then x / y / z / 1.0 on the diagonal; No Mercy's `mtx_scale`, a pairing the symbol
index lacks, given by hand in `main_closure.py`'s `NM_PAIR_EXTRA`): 7 functions in the band, decompiled here.

**Groups** (`pair_groups.py --funcs-file main_funcs.json --funcs 12`): **20 groups**, targets mirroring No Mercy's
files (`nm_main_pads.cpp` -> `rv_main_pads.cpp`, 22 new `rv_main_*` files plus `rv_model.cpp` / `rv_strings.cpp`;
a few into the existing `rv_math.cpp`, `rv_rng.cpp`, `rv_object.cpp`, `rv_anim.cpp`, `rv_hud_draw.cpp`,
`rv_hud_bars.cpp`, `rv_main_texdl.cpp`):

| Phase | Groups | Functions | Bytes | What |
|--|--|--|--|--|
| 1 | 11 | 102 | 36,520 | `likely` pairs: main_misc (5), model (2), main_boot, main_gfx_audio, main_texdl, main_textures (1 each) |
| 2 | 3 | 30 | 13,224 | `guess` pairs (the decomp agent confirms the pairing first; 0x8001BE70 / `mtx_scale` is one) |
| 3 | 1 | 12 | 6,024 | named without a decompiled counterpart: 10 in `rv_main_new.cpp`, 2 placed by neighbours |
| 4 | 5 | 52 | 14,992 | unnamed, from the machine code alone; 22 placed in the file both paired neighbours are in (`target_from: neighbours`), 30 in `rv_main_unsorted.cpp` |

**Boundary** (`_local/revenge_main/boundary.json`, from `make_boundary.py`): declared once in
`games/revenge/src/rv_libultra.h` with stubs in `rv_libultra.cpp` that stop at `RV_UNDECOMPILED` (written by
`_local/revenge_main/make_libultra.py`), as `nm_libultra.h` / `.cpp`; never decompiled or emulated. "Same code" means
the same machine code as the No Mercy function, relocations and immediates masked; the music library is an older
libmus than No Mercy's, so four of its entries are paired by what they do.

| Address | Revenge name | Stub | No Mercy stub | What |
|--|--|--|--|--|
| 0x800137F0 | sub_800137F0 | func_800137F0 | func_800271E8 | music library: master volume (same code) |
| 0x8001381C | sub_8001381C | func_8001381C | func_80027214 | music library: start a song (older code, 376 bytes) |
| 0x80013B58 | audio_voices_set | audio_voices_set | audio_voices_set | music library |
| 0x80013C24 | sub_80013C24 | func_80013C24 | func_800276F8 | music library: anything still playing (near-identical) |
| 0x80013CA4 | sub_80013CA4 | func_80013CA4 | func_80027778 | music library: stop a handle (near-identical) |
| 0x80013D58 | sub_80013D58 | func_80013D58 | func_8002782C | music library: channels playing a handle (near-identical) |
| 0x80013F7C | audio_sfx_start | audio_sfx_start | audio_sfx_start | music library |
| 0x80014064 | sub_80014064 | func_80014064 | func_80027494 | music library: start an effect; **takes the bank first** `(u32 bank, s16 n)` |
| 0x80014140 | sub_80014140 | func_80014140 | func_80027514 | music library: start an effect (5 args); **bank first** `(u32 bank, s16 n, vol, pan, restart, prio)` |
| 0x8001A480 | sqrtf | sqrtf_n64 | sqrtf_n64 (`nm_math.h` inline) | `sqrt.s`: host `std::sqrt`, exact; not a stop |
| 0x8001A490 | sub_8001A490 | func_8001A490 | func_80034B50 | guRotateF (same code) |
| 0x8001A980 | mtx_look_at | mtx_look_at | mtx_look_at | guLookAtF-shaped |
| 0x8001B310 | mtx_mul_obj | mtx_mul_obj | mtx_mul_obj | guMtxCatF (compiled differently from No Mercy's) |
| 0x8001B4A0 | sub_8001B4A0 | func_8001B4A0 | func_80038A60 | guNormalize (compiled differently) |
| 0x8001B550 | mtx_mul4 | mtx_mul4 | mtx_mul4 | guOrthoF-shaped |
| 0x8001B7D0 | mtx_perspective | mtx_perspective | mtx_perspective | guPerspectiveF-shaped |
| 0x8001C5B0 | sub_8001C5B0 | func_8001C5B0 | func_80034310 | osInvalDCache (same code) |
| 0x8001C740 | osSetIntMask | osSetIntMask | osSetIntMask | |
| 0x8001C890 | osCreateMesgQueue | osCreateMesgQueue | osCreateMesgQueue | |
| 0x8001C8C0 | osCreateThread | osCreateThread | osCreateThread | |
| 0x8001C990 | osRecvMesg | osRecvMesg | osRecvMesg | |
| 0x8001CAC0 | osSendMesg | osSendMesg | osSendMesg | |
| 0x8001CD20 | osStartThread | osStartThread | osStartThread | |
| 0x8001CE80 | virt_to_phys | virt_to_phys | virt_to_phys | osVirtualToPhysical |
| 0x80020ED0 | osViSetMode | osViSetMode | osViSetMode | |
| 0x80020F20 | osViSetSpecialFeatures | osViSetSpecialFeatures | osViSetSpecialFeatures | |
| 0x80021130 | osViBlack | osViBlack | osViBlack | |
| 0x80021190 | sub_80021190 | func_80021190 | func_800344F0 | osContStartQuery (same code) |
| 0x80021210 | sub_80021210 | func_80021210 | func_80034570 | osContGetQuery (same code) |
| 0x800219B0 | osEPiStartDma | osEPiStartDma | osEPiStartDma | |
| 0x80021AA0 | osDriveRomInit | **osCartRomInit** | osCartRomInit | osCartRomInit by its code (see above); returns the PI handle |
| 0x80021C40 | mem_copy | mem_copy | mem_copy | bcopy |
| 0x80021F60 | mem_zero | mem_zero | mem_zero | bzero |
| 0x80022FD0 | sub_80022FD0 | func_80022FD0 | func_80034590 | osContStartReadData (same code) |
| 0x80023058 | sub_80023058 | func_80023058 | func_80034618 | osContGetReadData (same code) |
| 0x800232A0 | sub_800232A0 | func_800232A0 | func_80039890 | __osMotorAccess (Rumble Pak; same code) |
| 0x800233E4 | sub_800233E4 | func_800233E4 | func_800399D4 | osMotorInit (same code) |
| 0x800286F0 | sub_800286F0 | (none) | (none; No Mercy 0x8003FFC0) | `__ll_div`: written inline as an `s64` division |
| 0x800289B0 | sub_800289B0 | (none) | (none; No Mercy 0x80040280) | `__ll_to_f`: written inline as `(f32)(s64)x` |

Six of these are already declared in `rv_funcs.h`'s "not decompiled yet" list because the overlay calls them
(`audio_sfx_start`, `audio_voices_set`, `mtx_look_at`, `mtx_mul4`, `sqrtf_n64`, `virt_to_phys`), with the same
signatures; `rv_funcs.h` includes `rv_libultra.h`.

**How to run.** `_local/revenge_main/` has `PORT.md`, `AUDIT.md`, `FIX.md` (adapted from WrestleMania 2000's main
briefs: the library band, the bank-first music calls, `osCartRomInit`, `__ll_div` / `__ll_to_f` inline; Revenge
has no handler context, the `g_cur_*` host globals stand for it; the pair is No Mercy), `wf.js` and
`integrate.sh`. Batches as for the overlay: `wf.js` over 8-12 group ids, `sh _local/revenge_main/integrate.sh
GROUP...`, `decomp_report.py _local/revenge_main main_decomp_log.md --game revenge` (not `decomp_log.md`: that is the
overlay's). Expect the cross-file problems WrestleMania 2000's integration hit (`_local/wm2000_main/fix_b1..b3.py`):
records and helpers two files use moved to `rv_funcs.h`, both forms (RDRAM address and host pointer) of a callee
the overlay already declares, ids passed on as s32; `tools/decomp/decl_check.py games/revenge/src` lists any declaration
that differs from its definition. To regenerate:

```
py -I tools/decomp/main_closure.py --game revenge --out _local/revenge_main/main_funcs.json
py -I _local/revenge_main/make_boundary.py
py -I _local/revenge_main/make_libultra.py
py -I tools/decomp/pair_groups.py _local/revenge_main --game revenge --funcs-file _local/revenge_main/main_funcs.json --funcs 12
```

## Not in this plan

- **The rest of the main segment** (683 functions; 196 are in the section above). Boot, menus and what only
  other overlays call are out of scope.
- **Running anything.** The emulator build loads No Mercy only.
- **Missed functions.** Revenge's function starts come from the recomp's `syms/dump.toml`, so fewer
  should be missing than for VPW2; the agents report code that falls outside their function.
