# Virtual Pro Wrestling 2: decomp plan for the match overlay

Written 2026-11-27. Static only, like the current No Mercy work: nothing here gets run, so
"decompiled" means read and audited against the machine code, not replayed.

## Where it stands

ovl_d has 789 functions (435,288 bytes). By what is known about each (`_local/sym/vpw2.sqlite`):

| | Functions | Bytes |
|--|--|--|
| Paired with a No Mercy function that is already decompiled, status `likely` | 381 | 209,796 |
| Paired with a decompiled No Mercy function, status `guess` | 172 | 116,820 |
| Read by hand (`handlers_read.toml`) | 28 | 16,840 |
| Named, but no No Mercy counterpart found | 45 | 21,788 |
| Unnamed | 163 | 70,044 |

So 553 functions, three quarters of the code, have a counterpart in `games/nomercy/src` that has been
decompiled and audited.

## Approach: decomp by difference from No Mercy

No Mercy's overlays were decompiled from the machine code alone. Here most functions can start from
the No Mercy C++ instead:

- The decompiling agent gets the function's disassembly and pseudocode, the C++ of its No Mercy
  counterpart, and the record layouts of both games. It writes this game's C++ and lists every
  place the two differ.
- The auditor gets the new C++ and the disassembly, not the No Mercy code, and checks it
  instruction by instruction, as in the No Mercy audit. Verified fixes are applied by the lead.
- The difference lists are a second result: a per-function record of what No Mercy changed.

Code goes in `games/vpw2/src/`, laid out like `games/nomercy/src/` (a function goes in the file its
counterpart is in). One shared engine comes later, from the two trees side by side.

## Needed before batches can start

1. **Record layouts. Done 2026-11-27** (README, "Record layouts"; `tools/sym/map_fields.py`). Before that: `symbols/vpw2/types.h` had only basic types. The wrestler record, the
   handler context and the AI record are the same structures as No Mercy's at different offsets
   (state is +0x20 here, the step +0x22, the context's own wrestler +0x3C). The map can be worked
   out mechanically from the 381 `likely` pairs (same code, different offsets), then checked by
   hand. Globals need the same: three are named today.
2. **Tools that take a game. Done 2026-11-27**, as far as the batches need: `mips_dis.py --game vpw2`,
   `audit_units.py --game vpw2`, `fields.py --game vpw2 header`, and the group cutter
   `pair_groups.py` (each function with its disassembly, pseudocode and No Mercy counterpart's
   C++). Left as they are: `hr_draft.py` (its clean-up is No Mercy's; `sym.py --game vpw2 code`
   gives the pseudocode) and `static_checks.py` (the No Mercy gate: 1,100 lines tied to its
   enums and symbols; worth adapting once there is decompiled code to gate).
3. **The tree. Done 2026-11-27**: `games/vpw2/src/` (README there) and the `vpw2_decomp` library
   target, which builds; the generated struct header's offset checks pass.
4. **A pilot. Done 2026-11-27**, see below.

Items 1 to 3 are lead work, no subagents. Item 4 is the first small run.

## Pilot (2026-11-27)

Group `p1_run_01`: ten running-state functions (1,499 instructions), now in `games/vpw2/src/vp_run.cpp`.
One Opus agent decompiled them, a second audited the result against the machine code without seeing
the No Mercy code.

- **The audit found nothing to change**: no behaviour finding, no comment finding. It read the
  five jump tables from the image itself and they agree with the decomp. Four doubts were
  recorded, none a provable difference.
- **Seven of the ten differ from No Mercy in more than offsets and numbers.** No ladder, cage
  or object-underfoot branches; no weapon versions of the rebound animations; damage is one call
  here where No Mercy has two (`hit_move_copy` + `apply_damage`); `walk_speed` takes three
  arguments; the corner tables hold x and z only; the bounds check runs at the start of the
  frame in the leapfrog and run dodge. All ten pairings were right.
- **Cost**: about 195,000 tokens to decomp and 157,000 to audit, so about 35,000 a function, three
  times the No Mercy audit's 12,000 (that one only audited). The 789 functions would come to
  roughly 28 million.
- **What it changed**: `mips_dis.py` now lists a switch's jump-table targets (the decomp agent had to
  take them from the pseudocode); three fields the decomp agent found were named in `types.h`
  (`Wrestler.flags_ef`, `WrestlerCtx.opp_distance` and `.facing_to_opponent`);
  `tools/decomp/decomp_integrate.py` puts a group's output into the tree and keeps `vp_funcs.h`.
- **Open from the pilot**: +0x58 (`state_counter` by No Mercy's name) is used as flag bits here
  and is read together with `flags86` as one 32-bit word; `run_inputs` is passed a second
  argument it does not seem to read; the leapfrog and the run dodge index the wrestlers with an
  unchecked slot (the decomp stops there instead); 25 animation ids in the group have no tag.
  The decomp agent's and auditor's notes are kept in the batch folder's `out/`.

## Batches

Ten groups a batch, each group decompiled, audited and fixed inside the batch, then a short report
and a wait, as with the No Mercy overlays. `pair_groups.py` cuts **101 groups** (a group is at
most ten functions or 7,000 bytes of code), so about 10 batches:

1. The `likely` pairs, by system: stand / walk / run, strikes, grapples and moves, down and
   get-up, pins and holds, aerial, tag, match rules, AI. 50 groups, 384 functions.
2. The `guess` pairs. The agent first confirms or rejects the pairing; a rejected one is decompiled
   from the machine code alone. 26 groups, 175 functions.
3. What only this game has: the strike exchange and the mount (states 0x5A to 0x61 and their
   helpers and AI modes), using Andrew's tags, and the named functions without a decompiled
   counterpart. 7 groups, 67 functions.
4. The 163 unnamed and 45 unpaired functions, from the machine code alone, named as they are
   understood. 18 groups, 163 functions.

## Progress

Per-function notes (differences from No Mercy, audit doubts, fields to name, questions) are in
`decomp_log.md`, regenerated by `tools/decomp/decomp_report.py` after each batch.

| Run | Date | Groups | Functions | Audit behaviour findings | State |
|--|--|--|--|--|--|
| Pilot | 2026-11-27 | `p1_run_01` | 10 | 0 | in `games/vpw2/src`, builds |
| Batch 1 | 2026-11-27 | `p1_math_01`, `p1_wrestler_01`, `p1_stand_01`-`03`, `p1_walk_01`, `p1_run_02`-`04`, `p1_frame_01` | 72 | 0 (1 comment fix) | in `games/vpw2/src`, builds |

| Batch 2 | 2026-11-27 | the other 39 phase-1 groups and `p2_misc_01` | 310 | 2 (both fixed) | in `games/vpw2/src`, builds |
| Batch 3 | 2026-11-27 | 20 phase-2 groups (`p2_misc_02`-`04`, `p2_aerial_01`, `p2_ai_01`-`09`, `p2_bounds_01`, `p2_down_01`, `p2_grapple_01`-`02`, `p2_math_01`, `p2_run_01`, `p2_strike_01`) | 139 | 1 (fixed) | in `games/vpw2/src`, builds |
| Batch 4 | 2026-11-27 | the last 5 phase-2 groups (`p2_strike_02`, `p2_tag_01`-`02`, `p2_walk_01`, `p2_wrestler_01`), all 7 phase-3 (`p3_new_01`-`07`), `p4_unsorted_01`-`08` | 160 (2 already in the tree) | 0 (5 comment fixes) | in `games/vpw2/src`, builds |
| Helpers | 2026-11-28 | `p4_unsorted_09`: the six strike-exchange / mount helpers (0x8010C78C-0x8010CE50), the exchange counter 0x8010CF88, three AI deciders against a downed opponent | 10 | 0 | in `games/vpw2/src`, builds |
| Batch 5 | 2026-11-28 | `p4_unsorted_10`-`18` | 88 | 0 (1 comment fix) | in `games/vpw2/src`, builds |

After batch 5: **all 789 functions** of the match overlay are in `games/vpw2/src` (44,000 lines; 787
tags, as `ai_decide_engage_chance` and `ai_try_grapple` each cover a fragment symbol in front of
them), 109,163 instructions audited,
498 differ from No Mercy in more than offsets and numbers, and 11 pairings turned out
wrong (the code is decompiled from the machine code either way; the names need changing). The
audits found 8 behaviour differences in all, in 3 places, all fixed:

- the approach points beside a downed opponent are 16 bytes apart (`types.h` had 12);
- one apron lock-up test read `flags_f1` where the code reads `flags_f0`;
- the contact entries of `wrestler_move_step` are 44 bytes, not 48.

Subagent tokens in all: about 28 million (36,000 a function). No groups are left; the callees
still declared under "not decompiled yet" in `vp_funcs.h` are main-segment functions.

The tackle into the mount (states 0x5C / 0x5D) starts in the function at 0x8013A198 (No Mercy's
`grapple_start_pair`; decompiled in batch 5 as `func_8013A198`), called from `grapple_attempt_resolve`:
its last branch picks 0x5C / 0x5D over the lock-up 0x54 / 0x55 when the attacker's trait word
(attrs +0x30) has 0x04, the grapple is strong (flags +0x50 0x04) and it was not a tie-up (+0x50
0x200000 clear). Read from the disassembly 2026-11-28. The strike exchange's trait bit is 0x02 of
the same word; which wrestlers have either bit is not traced.

Shared pieces added at integration (`vp_host.h`): the AI pointers and `blk()`, the `Body`,
`ObjectPose` and `HudTextStyle` records, and `g_wrestler_ctx` (0x8015D970, batch 4). Hand edits made after the audits, none meant to change
what the code computes: declarations moved before jumps, casts between `Vec4 *` and `Vec3 *`,
two calls that passed an RDRAM address where a host record is expected (the values now go
through a host copy and back), the two move lists of `func_8012C36C` (host arrays, not its heap
blocks), `static` removed from two shared functions.

## Consolidation (from 2026-12-09)

The same passes No Mercy's code went through, in this order, each checked by compiling before and after
(`tools/decomp/codegen_diff.py`) since nothing here can be replayed yet:

1. **Function names** (done 2026-12-09): every function checked against its code; 235 names changed, the
   11 mispairings among them. Symbol entries carry desc, proto and `decomp`. Table at the end of `decomp_log.md`.
2. **State and AI-mode enums** (done 2026-12-09): `state_enum.toml` / `ai_mode_enum.toml` (179 / 136 names,
   No Mercy's where the entry does the same thing), generated into `vp_state_ids.h` / `vp_ai_mode_ids.h`; the
   code writes 2,036 of them by name.
3. **Fields and shared addresses** (done 2026-12-10): 32 Wrestler fields named in `types.h` (289 `wf<>` reads
   now named; 35 with a type mismatch stay `wf<>`); 317 shared addresses in `globals.toml`, generated into
   `vp_globals.h` (CTest `vp_globals_header`), 2,505 bare addresses and 31 local definitions replaced.
4. **Value sets and flag bits** (done 2026-12-10): 56 namespaces, 498 values in `symbols/vpw2/enums.toml`,
   generated into `vp_enums.h` (CTest `vp_enums_header`); written into the code wherever every bit of a mask
   is named.
5. **Readability** (done 2026-12-10): unclear locals renamed and header comments split into one item per step,
   in 38 units, each reviewed; every file compiles to the same machine code as before the pass.

The passes after the fields were checked with `tools/decomp/codegen_diff.py` (identical code); the field pass
changes register order in 13 files because named members alias differently from `wf<>` views, so it rests on
the offsets `vp_types.h` asserts instead.

Also open: one way of reaching the AI's records (some batch-2 groups convert the N64 pointers
themselves), and adapting the static gate.

## Main segment (decompiled 2026-12-13)

The main-segment functions the overlay depends on, decompiled the way WrestleMania 2000's were
(`games/wm2000/provenance/decomp_plan.md`, "Main segment"): by difference from No Mercy's
`games/nomercy/src/nm_main_*.cpp`, then audit and fix per group. Static only.

**Decompiled 2026-12-13:** all 285 game-code functions (30 groups in three batches), 27,151 instructions audited,
`vpw2_decomp` builds without errors or warnings; per-function notes in `main_decomp_log.md`. 84 differ from No Mercy
beyond offsets; 6 pairings were wrong. The 42 boundary functions are stubs in `games/vpw2/src/vp_libultra.h` / `.cpp`,
each stopping at `VP_UNDECOMPILED` until the host supplies it; `sqrtf_n64` is the host `std::sqrt`. Fixes the fix
stages made: `objects_draw`'s loose branch reads the last probe point (s0 after the probe loop), not always the
origin; `sched_client_add` reads the pre-NMI flag before the list stores, as the asm does; shift counts masked to
5 bits as `sllv` does (`material_dl_build` / `material_dl_build_prim`); undefined behaviour removed with the same
results (`dl_textured_rect`'s negative-coordinate shifts done on u32, `number_format`'s negation wrapping as
`subu`); comments corrected for `func_80009D50` (an unclamped quotient, not 0-255) and `func_8001BA40` (both
passes fill band 0). `func_80007D44`'s right-to-left big-digit path (flag 2) stays `VP_UNDECOMPILED`: the asm loop
has no bound. Integration (`_local/vpw2_main/fix_b1..b3.py`): records and helpers used by two files moved to
`vp_funcs.h` or beside their callers (`BitStream`, `put` / `put_ci4_load`, `mtx_load` / `mtx_store`, the model
node helpers); the library matrix helpers (`mtx_identity`, `mtx_scale`, `mtx_translate`, `mtx_mul_point`) decompiled
into `vp_math.cpp`, with both forms (host matrix and RDRAM address) where callers use both, as are
`mtx_set_translation` / `mtx_rotate_y` (the integrator had kept only one form of each) and a host-output
`mtx_mul_point_xz`; `func_80016C88` / `func_80016DC4` / `func_8001707C` return s16 (the asm's `lh` into v0;
declared void before); the option-count getters 0x8001C238-0x8001C374 renamed from `sub_*` and given the
arguments their caller passes (unread: `jr ra; li v0, N`); `func_80018758` takes its two source bytes as a host
`const u8 *` (its only caller passes its host copy of the appearance). `tools/decomp/decl_check.py games/vpw2/src`:
no declaration differs from its definition.

**Scope** (`tools/decomp/main_closure.py --game vpw2`, into `_local/vpw2_main/main_funcs.json`): the 109 main
functions the overlay calls directly (`jal` targets below 0x800E6AF0), plus their own main callees transitively,
stopping at the library: **327 functions, 285 to decomp (108,604 bytes), 42 boundary**. A function is the boundary
when it has a libultra / C-library name, a syscall / COP0 / cache instruction or a 0xA4xx hardware address, or
sits in the library range: **0x80023310 and up**. That is this game's `osDriveRomInit` (paired with No Mercy's
0x80026BE0 by identical machine code, where No Mercy's main decomp stops too; WrestleMania 2000's is 0x80022540, and
the library functions sit 0xDD0 higher here than there, all with the same masked code). No Mercy-decompiled
exceptions in the range, decompiled here as game code: `sinf` / `cosf` (`nm_math`), `rng_main` (`nm_rng`),
`mtx_identity` / `mtx_scale` / `mtx_translate` / `mtx_mul_point` (`nm_model`). Only `jal` calls are followed (none
of the 285 has a `jalr`). A name-and-sysop rule alone (no range) gives 328 game functions: it walks into the music
library and the Controller / Rumble Pak drivers. 103 of the 285 are already declared in `vp_funcs.h` (the overlay
calls them); their group entries carry that declaration as `declared`, which the decomp agent keeps.

**Old names.** 20 functions carry the No Mercy name they were given before No Mercy renamed its counterpart
(`voices_reset` / `voices_stop` / `voices_update` are No Mercy's `rumble_patterns_clear` / `_stop` / `_update`,
`dl_alloc` is `mesh_part_alloc`, `models_reset` is `hand_meshes_free`, `camera_distance_lod` is
`point_in_ring_area`, ...); 18 of them are declared in `vp_funcs.h` and called by the overlay under the old name.
`pair_groups.py` now pairs such a function by the address its description gives (it had put all 20 in phase 3
with no counterpart). The decomp agents keep the old names; renaming them (`from_nomercy.toml`, `vp_funcs.h`, the
callers) is left for consolidation.

**Groups** (`pair_groups.py --funcs-file main_funcs.json --funcs 12`): **30 groups**, targets mirroring No
Mercy's files (`nm_main_pads.cpp` -> `vp_main_pads.cpp`, 26 `vp_main_*` files; a few into the existing
`vp_model.cpp`, `vp_math.cpp`, `vp_rng.cpp`, `vp_object.cpp`, `vp_anim.cpp`, `vp_hud_bars.cpp`,
`vp_main_objects_draw.cpp`):

| Phase | Groups | Functions | Bytes | What |
|--|--|--|--|--|
| 1 | 16 | 152 | 58,472 | `likely` pairs: main_misc (4), main_anim_setup, model (2 each), main_boot, cam_material, gfx_audio, mesh_tex, ropes, scene, texdl, textures (1 each) |
| 2 | 3 | 28 | 12,796 | `guess` pairs (the decomp agent confirms the pairing first) |
| 3 | 0 | 0 | 0 | (no named function without a decompiled counterpart) |
| 4 | 11 | 105 | 37,336 | unnamed, from the machine code alone; 34 placed in the file both paired neighbours are in (`target_from: neighbours`), 71 in `vp_main_unsorted.cpp` |

**Boundary** (`_local/vpw2_main/boundary.json`, from `make_boundary.py`): declared once in
`games/vpw2/src/vp_libultra.h` with stubs in `vp_libultra.cpp` that stop at `VP_UNDECOMPILED`, as `nm_libultra.h` /
`.cpp`; never decompiled or emulated (`_local/vpw2_main/make_libultra.py` writes both). The unnamed ones were checked
to have the same machine code (relocations and immediates masked) as the No Mercy function named. 0x80024468 is
a 12-byte store that matches six No Mercy functions that way; it is 0x80027D38 (effect bank select) by position
(0x80024480 is No Mercy's 0x80027D50) and by its caller (0x80003AE8 selects the music fx bank before starting an
effect, as No Mercy's 0x800037EC does). `vp_base.h` has no 64-bit types, so `vp_libultra.h` defines `s64` /
`u64` for the inline `__ll_to_f`.

| Address | VPW2 name | Stub | No Mercy stub | What |
|--|--|--|--|--|
| 0x80023918 | sub_80023918 | func_80023918 | func_800271E8 | music library: master volume |
| 0x80023944 | sub_80023944 | func_80023944 | func_80027214 | music library: start a song |
| 0x80023BC4 | sub_80023BC4 | func_80023BC4 | func_80027494 | music library: start an effect |
| 0x80023C44 | sub_80023C44 | func_80023C44 | func_80027514 | music library: start an effect (5 args) |
| 0x80023D5C | audio_voices_set | audio_voices_set | audio_voices_set | music library |
| 0x80023EA8 | sub_80023EA8 | func_80023EA8 | func_80027778 | music library: stop a handle |
| 0x80023F5C | sub_80023F5C | func_80023F5C | func_8002782C | music library: channels playing a handle |
| 0x80023FB4 | sub_80023FB4 | func_80023FB4 | func_80027884 | music library: volume of a handle |
| 0x80024180 | audio_sfx_start | audio_sfx_start | audio_sfx_start | music library |
| 0x80024208 | sub_80024208 | func_80024208 | func_80027AD8 | music library: pointer bank init (not in WM2000's closure) |
| 0x800243D0 | sub_800243D0 | func_800243D0 | func_80027CA0 | music library: effect bank init (not in WM2000's closure) |
| 0x80024468 | sub_80024468 | func_80024468 | func_80027D38 | music library: effect bank select (not in WM2000's closure) |
| 0x80024480 | sub_80024480 | func_80024480 | func_80027D50 | music library: the pointer bank of an effect bank (not in WM2000's closure) |
| 0x8002B0B0 | osSetIntMask | osSetIntMask | osSetIntMask |  |
| 0x8002B4D0 | osEPiStartDma | osEPiStartDma | osEPiStartDma |  |
| 0x8002B5C0 | osCartRomInit | osCartRomInit | osCartRomInit |  |
| 0x80030250 | sub_80030250 | func_80030250 | func_80034310 | osInvalDCache (no-op on a host) |
| 0x80030430 | sub_80030430 | func_80030430 | func_800344F0 | osContStartQuery |
| 0x800304B0 | sub_800304B0 | func_800304B0 | func_80034570 | osContGetQuery |
| 0x800304D0 | sub_800304D0 | func_800304D0 | func_80034590 | osContStartReadData |
| 0x80030558 | sub_80030558 | func_80030558 | func_80034618 | osContGetReadData |
| 0x80030A20 | virt_to_phys | virt_to_phys | virt_to_phys | osVirtualToPhysical |
| 0x80030A80 | sqrtf | sqrtf_n64 | sqrtf_n64 (`nm_math.h` inline) | `sqrt.s`: host `std::sqrt`, exact; not a stop |
| 0x80030A90 | sub_80030A90 | func_80030A90 | func_80034B50 | guRotateF |
| 0x80030F80 | mtx_look_at | mtx_look_at | mtx_look_at | guLookAtF-shaped |
| 0x80031690 | mtx_mul4 | mtx_mul4 | mtx_mul4 | guOrthoF-shaped |
| 0x80031910 | mtx_perspective | mtx_perspective | mtx_perspective | guPerspectiveF-shaped |
| 0x80032220 | mem_copy | mem_copy | mem_copy | bcopy |
| 0x80032540 | mem_zero | mem_zero | mem_zero | bzero |
| 0x80032610 | osCreateMesgQueue | osCreateMesgQueue | osCreateMesgQueue |  |
| 0x80032780 | osRecvMesg | osRecvMesg | osRecvMesg |  |
| 0x800328B0 | osSendMesg | osSendMesg | osSendMesg |  |
| 0x80032FD0 | osCreateThread | osCreateThread | osCreateThread |  |
| 0x80033190 | osStartThread | osStartThread | osStartThread |  |
| 0x80033D00 | osViSetMode | osViSetMode | osViSetMode | no-op on a host |
| 0x80033D50 | osViSetSpecialFeatures | osViSetSpecialFeatures | osViSetSpecialFeatures | no-op on a host |
| 0x80034270 | osViBlack | osViBlack | osViBlack | no-op on a host |
| 0x800343C0 | mtx_mul_obj | mtx_mul_obj | mtx_mul_obj | guMtxCatF-shaped |
| 0x80034520 | sub_80034520 | func_80034520 | func_80038A60 | guNormalize |
| 0x80034690 | sub_80034690 | func_80034690 | func_80039890 | __osMotorAccess (Rumble Pak) |
| 0x800347D4 | sub_800347D4 | func_800347D4 | func_800399D4 | osMotorInit |
| 0x80039520 | sub_80039520 | (none) | (none; No Mercy 0x80040280) | `__ll_to_f`: written inline as `(f32)(s64)x` |

Six of these are already declared in `vp_funcs.h`'s "not decompiled yet" list because the overlay calls them
(`audio_sfx_start`, `audio_voices_set`, `mtx_look_at`, `mtx_mul4`, `sqrtf_n64`, `virt_to_phys`), with the same
signatures.

**How to run.** `_local/vpw2_main/` has `PORT.md`, `AUDIT.md`, `FIX.md` (WrestleMania 2000's, with this game's
addresses and host records: `g_wrestler_ctx` is the handler context, as No Mercy's; the AI block is `g_ai_blk`,
an N64 address), `wf.js` and `integrate.sh`. `games/vpw2/src/vp_libultra.h` / `.cpp` are written already and
`vp_funcs.h` includes the header; `vpw2_decomp` builds clean with them. Then batches as for the overlay: `wf.js`
over 8-12 group ids, `sh _local/vpw2_main/integrate.sh GROUP...`, `decomp_report.py _local/vpw2_main
main_decomp_log.md --game vpw2` (not `decomp_log.md`: that is the overlay's). Integration problems WrestleMania 2000
hit (records and helpers two files use, both forms of `mtx_mul_point` / `mtx_translate`, RDRAM-or-host-copy
parameters, ids passed on unnarrowed: its `fix_b1..b3.py`) are likely here too; `tools/decomp/decl_check.py
games/vpw2/src` lists any declaration that differs from its definition. To regenerate:

```
py -I tools/decomp/main_closure.py --game vpw2 --out _local/vpw2_main/main_funcs.json
py -I _local/vpw2_main/make_boundary.py
py -I _local/vpw2_main/make_libultra.py
py -I tools/decomp/pair_groups.py _local/vpw2_main --game vpw2 --funcs-file _local/vpw2_main/main_funcs.json --funcs 12
```

## Not in this plan

- **The rest of the main segment** (843 functions found, 306 named; 285 are in the section above). Boot,
  menus and what only other overlays call are out of scope.
- **Running anything.** The emulator build loads No Mercy only. A recording-based check needs
  that extended first.
- **Missed functions.** There is no recomp dump for this game; on No Mercy the start finder
  missed 40 of 934 overlay functions, mostly pieces inside a larger one. The agents report code
  that falls outside their function.
- **Move and animation tables.** Which animations the moves use (the standing strike exchange,
  for one) is not decoded. It is data work, separate from the code.
