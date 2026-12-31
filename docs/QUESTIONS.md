# Open questions

The tracker for reverse-engineering questions that are still open, grouped by game and by how each can
be settled. Each entry names the doc it belongs to (under that game's `docs/` unless a path is given).
When one is answered, record the answer in that doc and delete the entry here.

Some entries predate later decompilation work and may already be settled by it; check the named doc
first. How earlier questions were settled is in [`provenance/questions_history.md`](provenance/questions_history.md).

## World Tour

### Check in the animation viewer

- **State 0x08**, R on the apron: plays animation 3364, then back to standing. What is it?
  (`outside_ring.md`)
- Animations 3052/3053 (the `chance_roll` 8 branch when a wrestler goes down, probably a roll),
  3055 (L while kneeling after a get-up, probably a roll away) and 3093/3094 (state 0x2A, after
  a move ending in pose class 2). (`knockdown.md`)
- Dive slots 175, 177, 179 and 180 are matched by position only. (`movement.md`)
- Whether the game mirrors x when drawing (`model_animate` negates x); the previewer has a
  toggle. (`docs/file_formats/animations.md`)

### Check in RAM (paused match)

- **Smoke test:** take a couple of pauses at random moments of an ordinary match (singles and
  tag) and check the RAM against what the docs predict: state numbers and steps, `grapple_ctx`,
  `recover_count`, `hits_taken`, the ring-out and pin counts, the AI block, region conditions.
  Anything that disagrees goes back into its doc.
- What the u32 at `0x800E678C` is: it went up by exactly one per match tick (found by a RAM
  search in the emulator). A frame counter would anchor recordings.
- The CPU's AI block (`g_ai_state`, `0x800F1710` + 84 × slot) during a CPU match: confirm the
  mode button readings and the per-frame mash rates. (`ai.md`)
- Whether a wrestler with its own attack frames active really cannot be hit (trading blows).
  (`strikes.md`)
- Whether an illegal tag partner can be counted out or pinned (the counts only use LEGAL
  wrestlers in tag). (`tag_team.md`)
- Rule bits 0x04, 0x08 and 0x40 of `g_match_rules` (`0x8006205A`) under different menu
  settings, and how the CPU level at `0x80062060` maps to the options screen.
  (`match_end.md`, `match_options.md`, `ai.md`)
- The 4 crowd weapon types: their models come from lists filled at run time, so read the weapon
  object (`weapon_model_set`) in RAM while a crowd weapon is held. Revenge's 11 named types
  (`games/revenge/docs/weapons.md`) suggest what to look for. (`outside_ring.md`)

### Read more code

Graphics questions; they belong with the model and arena work.

- Ropes: the rope texture. (`arena.md`)
- Arena: the 5 crowd instances' transforms, the two crowd palette sets, the objects built by
  `0x80091B80`, file 994 and the per-arena flag at `0x800E6288`. (`arena.md`)
- Models: the mesh flag bit (`header[1] & 0x80`), the face texture (`head[9]/[10]`), and the
  unused mesh files 722–890 / 985–1043 (referees, managers, props?).
  (`docs/file_formats/wrestler_models.md`)

### From pairing with Revenge

- Wrestler fields with one vote or none: `third_slot` (+0x342), `move_num` (+0x372), `counter_bits` (+0x30,
  by its use only). AiBlock words +0x00, +0x0A, +0x0E, +0x26, +0x3E: what are they?
- 16 function pairs with Revenge are still `guess` (14 in `symbols/from_revenge.toml`, 2 in
  `bulk.toml`): hand-check them.
- The state and AI-mode enum names are Revenge's by the table line-up; seven states are lined up by
  similarity only (0x12, 0x30, 0x4D, 0x53, 0x5A, 0x5C, 0x77) and 0x00, 0x19, 0x5B, 0x6E and modes
  46 / 47 have no partner. (`states_and_modes.md`)

### Outside the match code

- The default button bindings at `0x80061FF8` (set by the options menu). (`frame_loop.md`)
- The menu code that writes `0x80062058` / `0x8006205A`. (`match_end.md`)
- What the frame-event sound ids sound like (needs the audio bank). (`docs/file_formats/animations.md`)

## Revenge

- **Battle royal mode**: the end-of-match check once every entrant is used, how losers leave
  (0x82 / 0x90), and whether over-the-top-rope has any special handling (none found). (`matches.md`)
- Features listed in an online guide, to match against code: the run-in when one wrestler keeps the
  advantage (probably state 0x8F, `run_in_check`); the stance only near the focused opponent; runners
  always hop over a fallen opponent (maybe 0x89 / 0x8A); fights going up the entrance aisle (0x8D is
  not it: it stands a ladder up); instant replays after a big move in singles; multi-hit combos
  (chained strikes); 6 arena setups. (`states.md`, `matches.md`)
- Move slots marked `weak` in `moves.md` (guide fit): settle them from Revenge's own grapple slot
  table (World Tour's `g_grapple_slots`). Alternate entries, managers and THQ Man (reads as AKI Man)
  are not done. (`moves.md`)
- States 0x71, 0x8E (`SideRollGetUp`) and 0x91 have no setter in the match code. (`states.md`)
- What `flags_hi` 0x20 means, and whether the names of arenas 1, 3, 4 and 5 are right.
  (`provenance/batch_review.md`)
- What writes the per-slot CPU level (0-2, `0x8007E2A8`) that `ai_state_init` copies into the AI block and that indexes
  the skill table {150, 450, 800} at `0x800E3370`: a menu, probably. (`ai.md`)
- From pairing with No Mercy: whether +0x16 is one counter for No Mercy's
  `count_timer` and `aux_timer`; how No Mercy's `action_flags`, `location`, `update_flags`, `pose_flags` and
  `end_flags` bits map into `flags_hi` / `flags_lo`; the joint array's start.
- Arenas: how the untextured turnbuckle pads (mesh 755) are coloured, the objects loaded by
  `0x80011BB4` from `0x80036D18`, and the transforms of the shared stands at `0x80036750`. (`arena.md`)

## WrestleMania 2000

- The batch review of 2026-12-24 (`games/wm2000/provenance/batch_review.md`) answered what stood here before.

## Virtual Pro Wrestling 2

- The batch review of 2026-12-23 (`games/vpw2/provenance/batch_review.md`) answered what stood here.
- `match_tick` (`vp_frame.cpp`) adds 1 to the phase for each end check that fires, as the machine code does, so two
  causes in one frame would skip phase 3 (`match_events` and the end timer). Whether that can happen in a match
  needs a recording.

## No Mercy

Each system doc in `games/nomercy/docs/` ends with an **Open** list of that system's code questions.
Addresses are USA Rev 1. Which functions a recording has run is in `games/nomercy/STATUS.md` and each
symbol entry's `validated` key.

### Names

- The handlers `state_9E_leapfrog` (No Mercy) and `state_A0_leapfrog` / `state_A1_run_dodge` (VPW2) keep
  their names after the states were renamed `LeapOverDownedOpponent` / `RunningLeapOverDownedOpponent`
  (No Mercy's 0x9F handler is `state_9F_run_leap_over` since 2026-12-30).
- 0x75 / 0x76 and 0x79-0x7D are named by their moves until someone says what those are.
- 0xA7's animations were tagged as ducking back from a grab; the setter makes it the guest referee at
  a hold. The tags may just describe how the animation looks. Decide with the viewer.
- 118 animations that state handlers start with a constant id have no tag in `anim_tags.json` (of 216
  such ids). Tags are the one check on a state's name that does not come from reading the code. The
  per-state list is in the "f." section of `static_checks.py --detail`.
- **Fields nothing found reads** (2026-12-24): `WrestlerAttrs` +0x3E (the editor's choice 41, 0 for every wrestler),
  `MoveRecord` +0x19 / +0x1A, `AnimPlayer` +0x0B. (`damage_and_spirit.md`)
- **`ai_decide_vs_lying`, `_b`, `_c` and the `vs_lying` modes** (all three later games) handle a dazed opponent on its
  feet, situations 16 / 19 / 22 / 23, not a lying one. Rename them, `ai_decide_vs_dazed`? (`ai.md`)

### Needs RAM or a recording

- The running corner grab came out a corner one (grapple_flags 0x140) only when A went in while the slumped
  opponent was still in 0x18 step 1, the opposite of what `grapple_start_pair` reads (frame_flags
  0x02 / 0x04, steps 4-5). Watch the defender's frame_flags (+0xEC) and state step on the frame 0x50
  step 8 resolves. (`grapples.md`)
- The dive over the ropes: where `side_point` puts its point, to square the code's 168-180 window with
  the 190-210 from the rope line the bot measured. (`movement.md`)
- State 0x7E (`state_7E_walk_to_climb`) has no constant setter. Watch for it to see what sets it.
- Object probe points: read `0x800A9C70 + 140 × object` (+1 count, +0x2C the points, 12 bytes each)
  for a few weapon types (a stick, a mid-size weapon, a ladder) while they are loose, to pin where
  the 2 / 4 / 8 points sit relative to the model. (`objects_and_weapons.md`)
- Which weapon each type number is (17 = stop sign, 5 = the next crowd weapon) and which 12 types the
  unlock mask (`weapon_type_allowed`, 0x8009FDEA) covers; who a wrestler's ally is (ally_id, set
  outside the match); what `g_arena` (0x80159628) is per arena; which raised place is which.
- `ground_hold_crawl` has not been recorded turning with the d-pad; the holder's stick blocking the give-up
  (state_flags 0x100) is code only. (`pins_and_holds.md`)
- `ai_decide_apron_jump` measures the gap along an odd-numbered ring side with the points' second
  component, which is the height, so on those sides only the near dive (mode 87) is tried. It looks
  like a slip for z in the original; an apron dive on an odd side would confirm it. (`ai.md`)
- Mode 67 (`RunAtCarriedOpponent`, picked by the springboard / apron move bits) goes out on to the apron and then
  presses A (0x80106D44), so the name looks wrong. Which move it is for would settle a better one. (`ai.md`)
- Read but not exercised: a dive that lands on the man on top of a pin, or on either man in a ground hold or a move's own
  pin (`state_79_dive`, 0x44 / 0x48 / 0x4A and 0x49 / 0x4B; landing on the pinned man is recorded: `Dive Breaks Up Pin`),
  and the end of `recover_tick_ground` (getting up, or being held at 0 by the stay-down input).

### Differences seen against the earlier trace recordings

These were open when the trace recordings were removed; a decomp-dj replay of the same situation
would show whether each still stands.

- A held object's model record lagged the recording by one frame in two CPU matches. (It matches on every
  frame of the 2026-12-24 ladder replays, two players, no CPU.)

### Read more code

- World Tour and Revenge update order: `games/nomercy/docs/README.md` ("A different engine") and
  `frame_loop.md` say those two games update wrestlers in a fixed order, but `wt_wrestler.cpp` and
  `rv_wrestler.cpp` rotate the starting slot each frame like the other three. Correct the two pages.
- `location` bits: what 0x800 / 0x1000 do in the collision
  code (both are per-frame bits that the tag and the whip / shove / chain states set again each frame).
- `zone_info` (+0x348): the ring-zone data (forced weapon at +8, place flags at +0x26 / +0x28), layout
  not fully named.
- The move record's bytes +0x19-0x1A have values in file 495 but no reader in the match
  code (maybe menu data); names for the 548 move slots. (`animation_data.md`)
- Which roster wrestlers' move sets have holds with record flags 0x800 / 0x1000, and what those two
  bits change (the hold code tests only 0x1E00 as a whole). (`pins_and_holds.md`)
- State 0x4E: whether `match_play_stopped`'s nonzero really means "stand at once".
- Bytes +0x30-+0x47 of a joint record (`struct ModelJoint`) and +0x00-+0x0B / +0x18-+0x77 of the
  block's record 0: nothing in the posing touches them.
- `anim_event_special` (events 170-175): 1 / 2 write a +-0.25 value for slot 0 through 0x80013FFC,
  3 / 4 copy a 2,056-byte per-slot buffer into the model's texture area. Rendering (sweat, blood or a
  face change?).
- The 28-byte per-slot block at 0x800A3DC0 that `wrestler_tick` writes under elimination rules.
  (`frame_loop.md`)
- `walk_speed` for speed class 0 reads its threshold list through the caller's v1; every wrestler
  checked so far is class 1-3. Which roster wrestlers are class 0? (`movement.md`)
- The camera draws `rng_main` outside the match logic (seen as a camera cut on a move's first frame).
  Which camera function draws it, and does anything in the match logic read the state after it?
- `wrestler_move_anim`'s second argument in 0x1B step 0 (a weapon held) is whatever a1 held, only read
  when the weapon sets none of weapon_flags 0x02-0x20. Is that reachable?
- The tag help time option (0x800AA04E) is not read yet. (`match_rules.md`)
- Wrestler models: appearance bytes 57 and 60 are not read by `appearance_build` (60 differs per
  wrestler); what draws the extra textures in record slots 25-27 (`appearance_colours`, model buffer
  +1300); the display-record offsets `model_nodes_build` applies (+16 on the upper arms, +36 on
  several parts) are not in the previewer yet. (`wrestler_models.md`)
- "Counter/Reversals" (`move_variant`): the editor's value list reads "Heavy", "Light-Heavy", "Martial Arts"
  in that order (ROM 0x142D14) and `wrestler_data_from_choices` stores the choice as it is, which would
  make row 1 Light-Heavy and row 2 Martial Arts. The roster says the opposite: only Ken Shamrock has 1,
  and the light wrestlers and the women have 2. Does the edit screen (0x8010E208) reorder the list, or
  are the two labels swapped on screen? And what style row 3 (Essa Rios alone) is. (`damage_and_spirit.md`)
- `state_2D_knocked_down` step 0 plays whatever the dispatcher left in s0 (the context's address, (s16) -28544)
  when nothing picks an animation: a dive by a move number outside its three lists, or hit_flags with none of
  0x8069FF7. Is either reachable? `strike_land`'s last outcome (3, a knockdown with no outcome bit) is one way
  in, but the weight tables only give outcomes 0-2. The other callers that enter 0x2D are not checked.
- Can both "across the ropes" bits of grapple_flags (0x200 and 0x400) be set in play? The code allows it one way:
  the grapple out of the get-up crouch (0x50 step 7) by a wrestler who got up on the apron, at another standing on
  the same apron. `grapple_anim_attacker`, `grapple_timer` and `lockup_input` then disagree about which bit wins.
  Not tried in RAM. (`grapples.md`)
- `state_50_grapple_attempt` step 4 still runs `move_event(ctx, 0)` on an attacker that `grapple_attempt_resolve`
  has just put into 0x6D, 0x5C or 0x40. It does nothing unless the reach animation has fewer than 2 frames left
  inside its hit window, where it would settle the attacker out of the new state. Does any reach animation's hit
  window run that late?

### From the static checks

From `py tools/decomp/static_checks.py --detail` (binary against decomp against symbol files).

- **`reversal_check` (`0x800ED518`) returns a value.** All 3 callers branch on v0; the proto says void
  and the decomp tests `o->reversal_flags & 2` after it instead. Check the return is exactly that flag on
  every path. Also `vec_from_s16` (`0x8012EC5C`, v0 read after 12 of 26 calls) and `sfx_play`
  (`0x800173C0`, 6 of 30). (`bulk.toml`)
- **Wrappers the decomp inlined.** `double_team_slide` calls `keep_in_bounds_masked` (`0x8012C9F4`) in
  the binary and `keep_in_bounds` in the decomp; `segment_hit` calls `quad_contains_point`
  and `vec_from_s16` against `vec_cross`. Check the inlined arguments match the wrappers'.
- **One side computes what the other has as constants** (59 functions): mostly a helper taking the
  animation as a parameter or a table, but each needs a look, e.g. `state_AE_ladder_control`,
  `run_exit_check`, `input_weapon_use`, `lockup_place_move`, `strike_across_ropes`.
- **States and modes nothing sets with a constant**: 0x2E, 0x2F, 0x79-0x7D, 0x7E, 0x8F, 0x9A, 0x9B,
  0xA6 and 12 more; AI modes 8, 16-18, 27, 28, 52, 59, 82-85 and 14 more. Each is reached through a
  computed value or not at all. The pick tables are data in the overlay and can be decoded to finish
  the graph. (`ai.md`, `state_graph.md`)
- **Symbol-file hygiene**: "Entered through the state setters from:" lists that use names renamed
  since; descs that keep an "Earlier notes:" history; `confirmed` entries that still say "unchecked",
  "probably" or "?"; set_state / ai_set_mode calls that use a raw number where the enum has a name.

## All games

- **Camera logic**: each game's match camera (framing, angle changes, entrance and replay cameras).
  Revenge advertises improved camera angles, entrances with pyrotechnics and instant replays. World
  Tour's camera functions are partly named (`camera_frame_all`, `camera_closeup`, `anim_meta_class`
  gives a framing class) but not documented.
