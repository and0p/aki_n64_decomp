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
  object (`sub_80091DA8`) in RAM while a crowd weapon is held. Revenge's 11 named types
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

- Three name clashes: Revenge's `match_end`, `ai_vs_dazed` and `input_r` pair with World Tour's
  `match_check_finish_flags` (0x800B29A0), `ai_vs_downed` (0x800B6B78) and `input_strike` (0x800BA448),
  while World Tour gives those names to 0x800B12FC, 0x800B6D9C and 0x800B9FE8. Which pairing is right?
- Wrestler fields with one vote or none: `slot_d` (+0x342), `move_num` (+0x372), `counter_bits` (+0x30,
  by its use only). AiBlock words +0x00, +0x0A, +0x0E, +0x26, +0x3E: what are they?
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
- The few new states still not identified (0x5C, 0x89, 0x13, 0x8E entry): code first, then the
  emulator if needed. (`states.md`)
- Hand-check the 73 `guess` pairs in `symbols/from_worldtour.toml` (call-graph matches with a score
  below 1.0), and re-run `tools/sym/match_calls.py` as more World Tour functions get names.
  (`README.md`, "Function matching")
- RAM (paused CPU match): check the 16 new AI modes 46–61 and the AI block (`0x800F9B88` +
  96 × slot) against the first reading in the notes. (`ai.md`)
- Where Revenge sets CPU difficulty (World Tour's 50 / 250 / 900 skill table is not there in that
  form). Lead: `ai_state_init` (`0x800A97A0`) copies a per-slot level from `0x8007E2A8` (values 0-2,
  3+ becomes 1) into the AI block +0x10. (`ai.md`)
- From pairing with No Mercy: whether +0x16 is one counter for No Mercy's
  `count_timer` and `aux_timer`; how No Mercy's `flags80`, `location`, `flags88`, `flags8a` and
  `end_flags` bits map into `flags_hi` / `flags_lo`; the joint array's start; the handlers with no
  No Mercy partner that look like one by name and place (0x0A, 0x45 / 0x46, 0x49 / 0x4A, 0x4F / 0x50).
- Arenas: how the untextured turnbuckle pads (mesh 755) are coloured, the objects loaded by
  `0x80011BB4` from `0x80036D18`, and the transforms of the shared stands at `0x80036750`. (`arena.md`)

## WrestleMania 2000

From pairing with No Mercy:

- Wrestler +0x40: No Mercy's `location` (313 votes) and `flags80` (180) both land there. One u16 doing
  both jobs, or a 32-bit read of two halves?
- Wrestler +0x0E has no votes; `state_counter` votes for +0x3C here (Revenge has it at +0x0E). What
  is +0x0E?
- `joints[18]` at +0xBC rests on 3 votes and No Mercy's count.
- The fourth wrestler pointer `ai_update` stores (0x8016EEEC, `A_AI_REC_4`): which record is it?
- The table lengths (189 states, 125 AI modes) come from the pointer runs, not a limit check; 41 state
  entries and 59 AI modes line up with nothing in No Mercy's tables.

## Virtual Pro Wrestling 2

- `chance_roll` kind 4 (bleeding), `vp_strike.cpp`: the C++ divides the attacker's spirit by 15. No Mercy's had
  the same and its machine code divides by 30 (corrected 2026-12-21); WrestleMania 2000's C++ has 30. Check
  VPW2's own code.

## No Mercy

Each system doc in `games/nomercy/docs/` ends with an **Open** list of that system's code questions.
Addresses are USA Rev 1. Which functions a recording has run is in `games/nomercy/STATUS.md` and each
symbol entry's `validated` key.

### Names

- The handlers `state_9E_leapfrog` / `state_9F_run_dodge` (No Mercy) and `state_A0_leapfrog` /
  `state_A1_run_dodge` (VPW2) keep their names after the states were renamed
  `LeapOverDownedOpponent` / `RunningLeapOverDownedOpponent`. The names are shared by all five trees.
- 0x75 / 0x76 and 0x79-0x7D are named by their moves until someone says what those are.
- 0xA7's animations were tagged as ducking back from a grab; the setter makes it the guest referee at
  a hold. The tags may just describe how the animation looks. Decide with the viewer.
- 118 animations that state handlers start with a constant id have no tag in `anim_tags.json` (of 216
  such ids). Tags are the one check on a state's name that does not come from reading the code. The
  per-state list is in the "f." section of `static_checks.py --detail`.

### Needs RAM or a recording

- The running corner grab came out a corner one (flags78 0x140) only when A went in while the slumped
  opponent was still in 0x18 step 1, the opposite of what `grapple_start_pair` reads (frame_flags
  0x02 / 0x04, steps 4-5). Watch the defender's frame_flags (+0xEC) and state step on the frame 0x50
  step 8 resolves. (`grapples.md`)
- The dive over the ropes: where `side_point` puts its point, to square the code's 168-180 window with
  the 190-210 from the rope line the bot measured. (`movement.md`)
- State 0x7E (`state_7E_walk_to_climb`) has no constant setter. Watch for it to see what sets it.
- 0x75 / 0x76: which dive each plays.
- Object probe points: read `0x800A9C70 + 140 × object` (+1 count, +0x2C the points, 12 bytes each)
  for a few weapon types (a stick, a mid-size weapon, a ladder) while they are loose, to pin where
  the 2 / 4 / 8 points sit relative to the model. (`objects_and_weapons.md`)
- Which weapon each type number is (17 = stop sign, 5 = the next crowd weapon) and which 12 types the
  unlock mask (`weapon_type_allowed`, 0x8009FDEA) covers; who a wrestler's ally is (ally_id, set
  outside the match); what `g_arena` (0x80159628) is per arena; which raised place is which.
- The cage win: neither setter of 0xC4 tests the meter, so by the code SPECIAL shortens the mash
  rather than being required, which differs from what Andrew saw. A win from the top without SPECIAL
  would settle it. (`match_rules.md`)
- First blood (rule 0x1000) and the guest referee's C-left calls have not been seen in a recording.
  (`match_rules.md`)
- A hold near the ropes: rope breaks and `ground_hold_crawl` are read but not seen; the holder's stick
  blocking the give-up (state_flags 0x100) is code only; no recording has run `recover_tick_ground`.
  (`pins_and_holds.md`)
- A lock-up across the ropes (one wrestler on the apron) would check the 0x600 path of `lockup_input`.
  (`grapples.md`)
- `ai_decide_apron_jump` measures the gap along an odd-numbered ring side with the points' second
  component, which is the height, so on those sides only the near dive (mode 87) is tried. It looks
  like a slip for z in the original; an apron dive on an odd side would confirm it. (`ai.md`)
- Whether mode 67 (picked by the springboard / apron move bits) is a run to the corner like 65 / 66.
  (`ai.md`)
- The count-out's 2 / 3 / 4-second rhythm has not been checked field by field. (`match_rules.md`)
- Read but not exercised: the 0x79 grapple-pair branch (0x44 / 0x48 / 0x4A), the pin pair at the end
  of a dive (0x44 / 0x45 step 3), a 0x79 dive onto an object (`object_set_motion`), 0x39's reversal
  (chance_roll kind 11) and its 0x55 path, `effect_group_show`.

### Differences seen against the earlier trace recordings

These were open when the trace recordings were removed; a decomp-dj replay of the same situation
would show whether each still stands.

- A submission hold, defender in 0x49 step 1: region[3] dropped from 46.6 to 0.5 in the recording
  with no health change. The decomp does not do it, and the only writers found are the array's setup,
  `region_add` and 0x49's own step 2.
- A held ladder's probe points (object model +0x2C on) differed on a few frames while every wrestler
  record matched; probably the render tree (`g_model_nodes`) being stale, but not ruled out as a real
  difference. A held object's model record lagged the recording by one frame in two CPU matches.
- The wrestler model poses differed on 11 of 1,014 frames of one recording with every wrestler record
  identical: something in the animation posing (`nm_model.cpp`).

### Read more code

- `location` bits: 0x10 (ladder top, states 0xAF / 0xB0), and what 0x800 / 0x1000 do in the collision
  code (both are per-frame bits that the tag and the whip / shove / chain states set again each frame).
- Flag words `flags80`-`flags8e`, `flags_e9`-`flags_f7`: the remaining bit meanings from the setters
  and the tests (`sym.py --game nomercy field Wrestler.flags8a`).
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
  when the weapon sets none of flags_ef 0x02-0x20. Is that reachable?
- The tag help time option (0x800AA04E) is not read yet. (`match_rules.md`)
- Wrestler models: appearance bytes 57 and 60 are not read by `appearance_build` (60 differs per
  wrestler); what draws the extra textures in record slots 25-27 (`appearance_colours`, model buffer
  +1300); the display-record offsets `model_nodes_build` applies (+16 on the upper arms, +36 on
  several parts) are not in the previewer yet. (`wrestler_models.md`)

### From the static checks

From `py tools/decomp/static_checks.py --detail` (binary against decomp against symbol files).

- **IDA fragments with their own entries.** `anim_frame_event_run` (`0x800E76D0`) is the tail of
  `state_1E_run_hop_over`; `anim_frame_event_b` (`0x800E7B54`) and `anim_frame_event_c` (`0x800E7BF8`)
  are steps of `state_2F_bleeding`. The decomp has each handler whole. Should the pieces be removed
  from the symbol files or kept as "part of" entries? (`states.toml`, `bulk.toml`)
- **`reversal_check` (`0x800ED518`) returns a value.** All 3 callers branch on v0; the proto says void
  and the decomp tests `o->flags_f0 & 2` after it instead. Check the return is exactly that flag on
  every path. Also `vec_from_s16` (`0x8012EC5C`, v0 read after 12 of 26 calls) and `sfx_play`
  (`0x800173C0`, 6 of 30). (`bulk.toml`)
- **Wrappers the decomp inlined.** `double_team_slide` calls `keep_in_bounds_masked` (`0x8012C9F4`) in
  the binary and `keep_in_bounds` in the decomp; `carry_walk` calls `wrestler_slide_with`
  (`0x8012C044`) against `wrestler_move_step`; `segment_hit` calls `quad_contains_point` and
  `vec_from_s16` against `vec_cross`. Check the inlined arguments match the wrappers'.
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
