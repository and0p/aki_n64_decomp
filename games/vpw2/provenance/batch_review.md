# Batch review of VPW2 (2026-12-23)

Every decompiled VPW2 function (1072) was read again against its own machine code: names, prototypes, descriptions,
comments, constants and the C++ itself, in 37 batches. There were no replays, so nothing here was checked by running
the game. Text here uses the names as they were at the time; the renames are in the tables below.

## Result

- **463 findings**, each checked by a second reviewer that tried to disprove it. All were confirmed; many had their
  wording corrected. A few were sampled by hand, and every behaviour fix was read in the machine code or by a scan.
  A second reader that refutes nothing is weak evidence, so treat the text as likely rather than proven.
- **Behaviour errors in 19 functions**, all fixed (next section). The rest were names and text.
- 39 functions, 2 fields and 22 enum values renamed.
- Compiled code before and after was compared function by function: only the functions named below, and ones that
  inline them, differ.

## Behaviour fixed

| Where | Was | Is | Machine code |
|---|---|---|---|
| `wrestler_snap_to_rope_line`, `ai_mode_131_apron_walk_to_tag` | 264 | 265 | half-read `lui` + `ori` float |
| `floor_grapple_anim` | 344 | 345 | the same |
| `match_init_wrestlers`; `state_A7_run_in`; the arena backdrop (`vp_main_arena.cpp`) | 1496; 2992; 2992 | 1500; 3000; 3000 | the same |
| `state_9C_climb`, the turn per frame (three places) | / 3 | / 6 | 0x2AAAAAAB with no shift |
| `chance_roll` kind 4 (bleeding), the attacker's spirit | / 15 | / 30 | 0x801262C4-0x80126330, `sra 4` |
| `ai_mode_50_run`, the situation tested | 1 (standing) | 2 (running) | delay slot at 0x80116700 |
| `keep_in_bounds_pair`, `_pair_c`, `_pair_mask`, `_with_point`, `pair_follow`, `state_bounds`, `wrestler_probe_walls` and three callers' locals | u16 | u32 | no mask after the call; the high half is the floor's and raised place's sides |

## How it was done

`_local/annot/vpw2/review/` (not committed) held a packet per batch with each function's symbol entry, C++ and machine
code. One reader wrote findings with exact replacement text, a second verified them, and a script applied the
confirmed ones. Two whole-image scans then looked for more of the float and division errors.

## Mistakes that keep coming up

| Mistake | Examples |
|---|---|
| A float built with `lui` + `ori` read from the `lui` alone (fixed in `tools/decomp/mips_dis.py`) | 264, 344, 1496, 2992 |
| A magic-number division read without its shift | `state_9C_climb`, `chance_roll` |
| A value set in a branch delay slot missed | `ai_mode_50_run` |
| Head and feet swapped for a lying wrestler | `ground_side`, AI modes 92-95 |
| Towards and away, or this side and the far side, swapped | AI modes 16, 54, 120-122, 135 |
| `Wrestler` +0xA4 taken for the held pad; it is the sides the bounds code pushed the wrestler off | about 20 AI functions |
| The floor (`flags5c` 0x20) and the raised place (0x40) mixed up | AI modes 40, 41, 98 |
| A name carried over from another game's older name | most of the table below |

## Renames: functions

| Old | New |
|---|---|
| `ai_lockup_tag_check` | `ai_lockup_carry_check` |
| `ai_lockup_whip_check` | `ai_lockup_rear_hold_check` |
| `ai_mode_112_go_to_area` | `ai_mode_112_fetch_crowd_weapon` |
| `ai_mode_124_lockup_whip` | `ai_mode_124_lockup_rear_hold` |
| `ai_mode_18_partner_decide` | `ai_mode_18_after_whip` |
| `ai_mode_54_run_at` | `ai_mode_54_run_away` |
| `ai_mode_59_apron_wait_taunt` | `ai_mode_59_taunt` |
| `ai_mode_61_grapple_move` | `ai_mode_61_running_strike` |
| `ai_mode_67_move_from_corner` | `ai_mode_67_move_to_corner` |
| `ai_mode_71_apron_walk` | `ai_mode_71_walk_to_partner` |
| `ai_mode_82_walk_to_centre` | `ai_mode_82_walk_to_team_corner` |
| `ai_partner_mode` | `ai_meet_runner_mode` |
| `ai_runner_target` | `ai_corner_is_free` |
| `ai_style_class` | `ai_finisher_class` |
| `ai_style_lookup` | `ai_finisher_validate` |
| `anim_pick_hurt` | `walk_anim_pick` |
| `anim_pick_hurt_b` | `idle_anim_pick` |
| `appearance_hair_limit` | `appearance_facial_hair_limit` |
| `apron_walk_dpad` | `illegal_man_may_be_in_ring` |
| `attire_appearance_byte60` | `model_record_build_packed` |
| `face_texture_restore` | `torn_mask_apply` |
| `grapple_anim_defender` | `grapple_anim_attacker` |
| `grapple_attempt_slide` | `grapple_attempt_from_floor` |
| `ground_strikes_check_push_off` | `ground_strikes_check_broken_up` |
| `hud_countout_show` | `hud_countout_hide` |
| `hud_submission_message` | `hud_rope_break_message` |
| `lying_body_dist` | `body_radius_toward` |
| `ref_count_reset` | `hud_caption_show` |
| `results_page_draw` | `text_layer_draw` |
| `results_page_text` | `banner_text_draw` |
| `running_ground_attack_check` | `body_in_reach` |
| `state_05_run_collide_hit` | `state_05_runner_bump` |
| `state_15_run_into_corner` | `state_15_run_into_wall` |
| `state_7C_apron_move` | `state_7C_ropes_aerial` |
| `state_88_rear_lift` | `state_88_rear_hold` |
| `whip_ctx_dpad` | `rope_push_end` |
| `whip_ctx_steer` | `rope_push_steer` |
| `whip_ctx_targets` | `rope_push_targets` |
| `whip_push_check` | `rope_push_blocked` |

Fields: `Wrestler.finisher_heat` is now `last_damage`, and `Wrestler.dpad_held` is now `wall_dirs`.

`torn_mask_apply` and the two `MaskTorn` flags come from the textures: the second face a masked wrestler loads (files
6628-6649) is the same mask torn open.

## Renames: enum values

| Old | New |
|---|---|
| `ai_mode::StrikeWhenOpponentFacesAway` | `StrikeOncomingRunner` |
| `ai_mode::WalkToOpponentAndGrappleAcrossRopes` | `RopesAerialAtDownedOpponent` |
| `ai_mode::RunAtOpponent` | `RunAwayFromOpponent` |
| `ai_mode::ApronWait` | `Taunt` |
| `ai_mode::ApronWaitAndTaunt` | `TauntForFinisherMode` |
| `ai_mode::ApronWalkTowardPartner` | `WalkToPartnerAndTag` |
| `ai_mode::WalkToRingCentre` | `WalkToTeamCorner` |
| `ai_mode::WalkToArea` | `FetchCrowdWeapon` |
| `ai_mode::WalkOutOfCorner` | `WalkToPerchedOpponent` |
| `ai_mode::WalkOutOfCornerAlternate` | `RunToPerchedOpponent` |
| `ai_mode::LockupWhip` | `LockupRearHold` |
| `ai_mode::LockupWhipAlternate` | `LockupCarry` |
| `ground_side::AtFeet` | `AtHead` |
| `state::HitByRunner` | `RunnerBump` |
| `state::RunIntoCorner` | `RunIntoWall` |
| `state::ApronMove` | `RopesAerial` |
| `state::RearLiftAttacker` | `RearHoldAttacker` |
| `state::RearLiftDefender` | `RearHoldDefender` |
| `flags_72::RearLift` | `RearHold` |
| `bonus_flags::RegionBrokenInHold` | `MaskTorn` |
| `state_flags::HeldPowersUp` | `MaskTorn` |
| `ai_mode::PartnerDecision` | `AfterWhipDecision` |

## Left open

- `A_ROSTER_RECORDS` points 4 bytes into the record (it starts at 0x800980D0). Moving it means changing offsets in the
  code, so the text describes the layout instead.
- AI mode 98 is set on the raised place, but its last step asks for the apron, so its A press looks unreachable.
- Found on 2026-12-24 with Revenge's review: `state_handler` and `ai_mode_run` were called but never defined. Both are
  now (`vp_states.cpp`, all 179 states; `vp_ai.cpp`, all 136 modes).
- The same mistakes in the other games were fixed afterwards: `docs/provenance/vpw2_review_carryover.md`.
