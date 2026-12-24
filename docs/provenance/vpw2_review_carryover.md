# VPW2's corrections carried to the other games (2026-12-23)

VPW2's batch review (`games/vpw2/provenance/batch_review.md`) found mistakes that No Mercy, WrestleMania 2000, Revenge
and World Tour shared. Each one was checked against that game's own machine code before it was changed: one reader per
game for names and text, with the behaviour fixes and a sample of the names read again by hand. Nothing was run in a game.

## Behaviour fixed

| Game | Where | Was | Is |
|---|---|---|---|
| No Mercy | `dive_aim_target` | +-9984 | +-10000 |
| Revenge | `arena_crowd_build` | 2992 | 3000 |
| Revenge | `match_init_wrestlers` | 1496 | 1500 |
| Revenge | `whip_target` | 1208 | 1210 |
| Revenge | `state_8F_run_in_body` | 1496, 1144 | 1500, 1150 |
| Revenge | `pair_follow`, `keep_in_bounds_with_point` | u16 result | u32 (no caller reads it) |
| WrestleMania 2000 | `ring_build`, `flare_sprites_build` | 2992 | 3000 |
| WrestleMania 2000 | `apron_line_snap`, `apron_settle_on_side` | 264 | 265 |
| WrestleMania 2000 | `match_init_wrestlers` | 1496 | 1500 |
| WrestleMania 2000 | `floor_grapple_anim` | 344 | 345 |
| WrestleMania 2000 | `pair_scripted_place` | 472, 334 | 473, 335 |

- The constants are floats built with `lui` + `ori` and read from the `lui` alone. Every such constant in the decompiled
  functions of the four games was compared with the C++; no other was half-read.
- WrestleMania 2000's were read from the V1.0 ROM, then the match overlay's were confirmed on V1.2. For the two 3000s
  the C++ already carried V1.2's full word in a comment.
- No Mercy's bounds wrappers really do cut the result to u16 (`andi 0xFFFF`), unlike the other four games.
- VPW2's other logic errors (`chance_roll` kind 4, the climb's turn, the CPU run) are not in these games.
- Compiled code before and after was compared function by function in all five games: only these functions, and one that
  inlines one of them (WrestleMania 2000's `state_1B_taunt`), differ.

## Text

483 edits, comments and descriptions only. The most common: head and feet swapped for a lying wrestler; "runs at" for a
mode that runs away; the held pad for `wall_dirs`; a power-out for a torn mask; a ring corner for the ring's side.

The torn mask: World Tour's second faces were decoded from the ROM (25 pairs: 20 torn masks, 5 face paint rubbed off,
both Stings). Revenge and WrestleMania 2000 have the same code but never load a second face, so only the 100 spirit
could show there.

## Renames

### No Mercy

| Old | New |
|---|---|
| `ai_lockup_tag_check` | `ai_lockup_carry_check` |
| `ai_lockup_whip_check` | `ai_lockup_rear_hold_check` |
| `ai_mode_101_go_to_area` | `ai_mode_101_fetch_crowd_weapon` |
| `ai_mode_111_lockup_whip` | `ai_mode_111_lockup_rear_hold` |
| `ai_mode_15_partner_decide` | `ai_mode_15_after_whip` |
| `ai_mode_44_run_at` | `ai_mode_44_run_away` |
| `ai_mode_49_apron_wait_taunt` | `ai_mode_49_taunt` |
| `ai_mode_51_grapple_move` | `ai_mode_51_running_strike` |
| `ai_mode_57_move_from_corner` | `ai_mode_57_move_to_corner` |
| `ai_mode_61_apron_walk` | `ai_mode_61_walk_to_partner` |
| `ai_mode_72_walk_to_centre` | `ai_mode_72_walk_to_team_corner` |
| `ai_partner_mode` | `ai_meet_runner_mode` |
| `ai_runner_target` | `ai_corner_is_free` |
| `state_73_apron_move` | `state_73_ropes_aerial` |
| `attire_appearance_byte60` | `attire_portrait_index` |
| `string_get_b` | `roster_theme_track` |
| `Wrestler.dpad_held` | `Wrestler.wall_dirs` |
| `Wrestler.move_anim2` | `Wrestler.move_record_id` |
| `Wrestler.move_anim2_prev` | `Wrestler.move_record_id_prev` |
| `Wrestler.hit_move_anim2` | `Wrestler.hit_move_record_id` |
| `Wrestler.hit_move_anim2_prev` | `Wrestler.hit_move_record_id_prev` |
| `ai_mode::PartnerDecision` | `ai_mode::AfterWhipDecision` |
| `ai_mode::RunAtOpponent` | `ai_mode::RunAwayFromOpponent` |
| `ai_mode::ApronWait` | `ai_mode::Taunt` |
| `ai_mode::ApronWaitAndTaunt` | `ai_mode::TauntForFinisherMode` |
| `ai_mode::WalkOutOfCorner` | `ai_mode::WalkToPerchedOpponent` |
| `ai_mode::WalkOutOfCornerAlternate` | `ai_mode::RunToPerchedOpponent` |
| `ai_mode::StrikeWhenOpponentFacesAway` | `ai_mode::StrikeOncomingRunner` |
| `ai_mode::ApronWalkTowardPartner` | `ai_mode::WalkToPartnerAndTag` |
| `ai_mode::WalkToRingCentre` | `ai_mode::WalkToTeamCorner` |
| `ai_mode::WalkToOpponentAndGrappleAcrossRopes` | `ai_mode::RopesAerialAtDownedOpponent` |
| `ai_mode::WalkToArea` | `ai_mode::FetchCrowdWeapon` |
| `ai_mode::LockupWhip` | `ai_mode::LockupRearHold` |
| `ai_mode::LockupWhipAlternate` | `ai_mode::LockupCarry` |
| `state::ApronMove` | `state::RopesAerial` |

### WrestleMania 2000

| Old | New |
|---|---|
| `ai_lockup_tag_check` | `ai_lockup_carry_check` |
| `ai_lockup_whip_check` | `ai_lockup_rear_hold_check` |
| `ai_mode_95_go_to_area` | `ai_mode_95_fetch_crowd_weapon` |
| `ai_mode_9_partner_decide` | `ai_mode_9_after_whip` |
| `ai_mode_36_run_at` | `ai_mode_36_run_away` |
| `ai_mode_41_apron_wait_taunt` | `ai_mode_41_taunt` |
| `ai_mode_43_grapple_move` | `ai_mode_43_running_strike` |
| `ai_mode_49_move_from_corner` | `ai_mode_49_move_to_corner` |
| `ai_mode_53_apron_walk` | `ai_mode_53_walk_to_partner` |
| `ai_mode_64_walk_to_centre` | `ai_mode_64_walk_to_team_corner` |
| `ai_partner_mode` | `ai_meet_runner_mode` |
| `ai_runner_target` | `ai_corner_is_free` |
| `ai_style_class` | `ai_finisher_class` |
| `anim_pick_hurt` | `walk_anim_pick` |
| `anim_pick_hurt_b` | `idle_anim_pick` |
| `apron_walk_dpad` | `illegal_man_may_be_in_ring` |
| `attire_appearance_byte60` | `model_record_build_packed` |
| `grapple_anim_defender` | `grapple_anim_attacker` |
| `ground_strikes_check_push_off` | `ground_strikes_check_broken_up` |
| `hud_countout_show` | `hud_countout_hide` |
| `hud_submission_message` | `hud_rope_break_message` |
| `lying_body_dist` | `body_radius_toward` |
| `results_page_draw` | `text_layer_draw` |
| `results_page_text` | `banner_text_draw` |
| `running_ground_attack_check` | `body_in_reach` |
| `state_05_hit_by_runner` | `state_05_runner_bump` |
| `state_05_hit_by_runner_body` | `state_05_runner_bump_body` |
| `state_15_run_into_corner` | `state_15_run_into_wall` |
| `state_15_run_into_corner_body` | `state_15_run_into_wall_body` |
| `state_7E_apron_move` | `state_7E_ropes_aerial` |
| `state_7E_apron_move_body` | `state_7E_ropes_aerial_body` |
| `state_8A_rear_lift_attacker` | `state_8A_rear_hold_attacker` |
| `state_8A_rear_lift_attacker_body` | `state_8A_rear_hold_attacker_body` |
| `state_8B_rear_lift_defender` | `state_8B_rear_hold_defender` |
| `state_8B_rear_lift_defender_body` | `state_8B_rear_hold_defender_body` |
| `whip_ctx_dpad` | `rope_push_end` |
| `whip_ctx_steer` | `rope_push_steer` |
| `whip_ctx_targets` | `rope_push_targets` |
| `whip_push_check` | `rope_push_blocked` |
| `Wrestler.dpad_held` | `Wrestler.wall_dirs` |
| `Wrestler.finisher_heat` | `Wrestler.last_damage` |
| `ai_mode::StrikeWhenOpponentFacesAway` | `ai_mode::StrikeOncomingRunner` |
| `ai_mode::WalkToOpponentAndGrappleAcrossRopes` | `ai_mode::RopesAerialAtDownedOpponent` |
| `ai_mode::RunAtOpponent` | `ai_mode::RunAwayFromOpponent` |
| `ai_mode::ApronWait` | `ai_mode::Taunt` |
| `ai_mode::ApronWaitAndTaunt` | `ai_mode::TauntForFinisherMode` |
| `ai_mode::ApronWalkTowardPartner` | `ai_mode::WalkToPartnerAndTag` |
| `ai_mode::WalkToRingCentre` | `ai_mode::WalkToTeamCorner` |
| `ai_mode::WalkToArea` | `ai_mode::FetchCrowdWeapon` |
| `ai_mode::WalkOutOfCorner` | `ai_mode::WalkToPerchedOpponent` |
| `ai_mode::WalkOutOfCornerAlternate` | `ai_mode::RunToPerchedOpponent` |
| `ai_mode::LockupWhip` | `ai_mode::LockupRearHold` |
| `ai_mode::LockupWhipAlternate` | `ai_mode::LockupCarry` |
| `ai_mode::PartnerDecision` | `ai_mode::AfterWhipDecision` |
| `state::HitByRunner` | `state::RunnerBump` |
| `state::RunIntoCorner` | `state::RunIntoWall` |
| `state::ApronMove` | `state::RopesAerial` |
| `state::RearLiftAttacker` | `state::RearHoldAttacker` |
| `state::RearLiftDefender` | `state::RearHoldDefender` |
| `flags_58::RearLift` | `flags_58::RearHold` |
| `bonus_flags::RegionBrokenInHold` | `bonus_flags::MaskTorn` |
| `slot_condition_flags::RegionBrokenInHold` | `slot_condition_flags::MaskTorn` |
| `state_flags::HeldPowersUp` | `state_flags::MaskTorn` |
| `string_get_b` | `roster_theme_track` |
| `Wrestler.move_anim2` | `Wrestler.move_record_id` |

### Revenge

| Old | New |
|---|---|
| `ai_mode_30_run_at` | `ai_mode_30_run_away` |
| `ai_mode_35_grapple_move` | `ai_mode_35_running_corner_strike` |
| `ai_mode_41_move_from_corner` | `ai_mode_41_move_to_corner` |
| `ai_mode_42_move_from_corner_run` | `ai_mode_42_move_to_corner_run` |
| `ai_mode_53_walk_to_centre` | `ai_mode_53_walk_to_team_corner` |
| `apron_walk_dpad` | `illegal_man_may_be_in_ring` |
| `hud_countout_show` | `hud_countout_hide` |
| `hud_submission_message` | `hud_rope_break_message` |
| `lying_body_dist` | `body_radius_toward` |
| `results_page_draw` | `text_layer_draw` |
| `results_page_text` | `banner_text_draw` |
| `state_05_hit_by_runner` | `state_05_runner_bump` |
| `state_11_run_into_corner` | `state_11_run_into_wall` |
| `state_65_apron_move` | `state_65_ropes_aerial` |
| `state_65_apron_move_body` | `state_65_ropes_aerial_body` |
| `state_72_rear_lift_attacker` | `state_72_rear_hold_attacker` |
| `state_72_rear_lift_attacker_body` | `state_72_rear_hold_attacker_body` |
| `state_73_rear_lift_defender` | `state_73_rear_hold_defender` |
| `state_73_rear_lift_defender_body` | `state_73_rear_hold_defender_body` |
| `whip_ctx_dpad` | `rope_push_end` |
| `whip_ctx_steer` | `rope_push_steer` |
| `whip_ctx_targets` | `rope_push_targets` |
| `whip_push_check` | `rope_push_blocked` |
| `wrestler_alt_look_apply` | `torn_mask_apply` |
| `wrestler_alt_look` | `torn_mask_loaded` |
| `ai_mode::RunAtOpponent` | `ai_mode::RunAwayFromOpponent` |
| `ai_mode::WalkOutOfCorner` | `ai_mode::WalkToPerchedOpponent` |
| `ai_mode::WalkOutOfCornerAlternate` | `ai_mode::RunToPerchedOpponent` |
| `ai_mode::StrikeWhenOpponentFacesAway` | `ai_mode::StrikeOncomingRunner` |
| `ai_mode::WalkToRingCentre` | `ai_mode::WalkToTeamCorner` |
| `state::HitByRunner` | `state::RunnerBump` |
| `state::RunIntoCorner` | `state::RunIntoWall` |
| `state::ApronMove` | `state::RopesAerial` |
| `state::RearLiftAttacker` | `state::RearHoldAttacker` |
| `state::RearLiftDefender` | `state::RearHoldDefender` |
| `flags_hi::RearLift` | `flags_hi::RearHold` |
| `flags_hi::AltLook` | `flags_hi::MaskTorn` |
| `state_flags::HeldPowersUp` | `state_flags::MaskTorn` |

### World Tour

| Old | New |
|---|---|
| `ai_mode_30_run_at` | `ai_mode_30_run_away` |
| `ai_mode_35_grapple_move` | `ai_mode_35_running_strike` |
| `ai_mode_41_move_from_corner` | `ai_mode_41_move_to_corner` |
| `ai_mode_42_move_from_corner_run` | `ai_mode_42_move_to_corner_run` |
| `hud_countout_show` | `hud_countout_hide` |
| `hud_submission_message` | `hud_rope_break_message` |
| `lying_body_dist` | `body_radius_toward` |
| `results_page_draw` | `text_layer_draw` |
| `results_page_text` | `banner_text_draw` |
| `state_05_hit_by_runner` | `state_05_runner_bump` |
| `state_10_run_into_corner` | `state_10_run_into_wall` |
| `state_64_rear_lift_attacker` | `state_64_rear_hold_attacker` |
| `state_64_rear_lift_attacker_body` | `state_64_rear_hold_attacker_body` |
| `state_65_rear_lift_defender` | `state_65_rear_hold_defender` |
| `state_65_rear_lift_defender_body` | `state_65_rear_hold_defender_body` |
| `whip_ctx_dpad` | `rope_push_end` |
| `whip_ctx_steer` | `rope_push_steer` |
| `whip_ctx_targets` | `rope_push_targets` |
| `whip_push_check` | `rope_push_blocked` |
| `model_alt_look_apply` | `torn_mask_apply` |
| `ai_mode::RunAtOpponent` | `RunAwayFromOpponent` |
| `ai_mode::WalkOutOfCorner` | `WalkToPerchedOpponent` |
| `ai_mode::WalkOutOfCornerAlternate` | `RunToPerchedOpponent` |
| `ai_mode::StrikeWhenOpponentFacesAway` | `StrikeOncomingRunner` |
| `state::HitByRunner` | `RunnerBump` |
| `state::RunIntoCorner` | `RunIntoWall` |
| `state::RearLiftAttacker` | `RearHoldAttacker` |
| `state::RearLiftDefender` | `RearHoldDefender` |
| `state_flags::HeldPowersUp` | `MaskTorn` |
| `flags_hi::AltLook` | `MaskTorn` |
| `match_results_flags::AltLook` | `MaskTorn` |
| `move_flags::PowerOutAllowed` | `MayTearMask` |

### VPW2

| Old | New |
|---|---|
| `string_get_b` | `roster_theme_track` |
| `Wrestler.move_anim2` | `Wrestler.move_record_id` |
