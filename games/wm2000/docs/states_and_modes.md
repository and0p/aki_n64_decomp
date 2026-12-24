# WrestleMania 2000: state and AI-mode tables lined up with No Mercy's

Generated 2026-12-11 by `py tools/sym/table_symbols.py --game wm2000 --md FILE` (floor 0.7), after the No
Mercy pairing (`games/wm2000/symbols/from_nomercy.toml`). The handlers' names and descriptions are in
`games/wm2000/symbols/states.toml` and `ai.toml`. Numbers are WrestleMania 2000's own; the No Mercy column is
the entry it lines up with (state names from No Mercy's `state_enum.toml`, mode names from `ai_mode_enum.toml`).

- **States**: 189 entries (170 handlers). 148 have a No Mercy partner: 96 because the two handlers were
  already paired by the matchers, 52 by table order and similarity only. 41 have none. The first 0x23
  entries line up number for number with No Mercy's; the gaps come from states No Mercy put in later.
- **AI modes**: 125 entries (96 handlers). 66 have a partner: 6 on a function pairing, 60 on order and
  similarity. 59 have none.
- Nothing here is checked against this game's code: a `guess` (alignment) row is a lead for the decomp agent,
  who confirms or rejects it. A handler name used by more than one entry (12 state handlers, 15 mode handlers)
  is one function serving them all.
- Rows the decompilation has since shown to be wrong: state 0xAB is No Mercy's 0xC8 CageShake, 0xA5 its 0xA1
  RunningGrappleDefender, and 0xBB has no partner; mode 1 is No Mercy's 1, mode 9 its 15, modes 113 / 114 / 115
  its 124 / 125 / 126, and modes 99 and 100 have no partner.
- Check of the floor: with the shared names hidden (`align_tables.py --blind`), the similarity alone puts
  25 of the 26 named state entries back on their No Mercy entry at 0.7 (26 at 0.6), and 4 of the 5 named
  AI modes (5 at 0.8).

## States

| State | Handler | No Mercy | Basis |
|---|---|---|---|
| 0x00 | `state_00_pre_bell` | 0x00 PreBell | alignment, 0.98 |
| 0x01 | `state_01_standing` | 0x01 Standing | functions paired (guess) |
| 0x02 | `state_02_apron_corner_walk` | 0x02 ApronCornerWalk | alignment, 0.86 |
| 0x03 | `state_03_running` | 0x03 Running | functions paired (guess) |
| 0x04 | `state_04_running_rope_rebound` | 0x04 RunningRopeRebound | functions paired (likely) |
| 0x05 | `state_05_runner_bump` | 0x05 RunnerBump | functions paired (likely) |
| 0x06 | `state_06_running_r_button_move` | 0x06 RunningRButtonMove | functions paired (likely) |
| 0x07 | `state_07_running_shoulder_block` | 0x07 RunningShoulderBlock | functions paired (likely) |
| 0x08 | `state_08_running_weapon_strike` |  |  |
| 0x09 | `state_09_apron_dodge` | 0x09 ApronDodge | functions paired (likely) |
| 0x0A | `state_0A_turnbuckle_perch` | 0x0A TurnbucklePerch | functions paired (likely) |
| 0x0B | `state_0B_irish_whip_attacker` | 0x0B IrishWhipAttacker | alignment, 0.71 |
| 0x0C | `state_0C_irish_whip_runner` | 0x0C IrishWhipRunner | alignment, 0.99 |
| 0x0D | `state_0D_shove_at_wall_attacker` |  |  |
| 0x0E | `state_0E_shove_at_wall_defender` | 0x0E ShoveAtWallDefender | functions paired (likely) |
| 0x0F | `state_0D_shove_at_wall_attacker` |  |  |
| 0x10 | `state_0E_shove_at_wall_defender` | 0x10 PutOntoRingOrTableDefender | functions paired (likely) |
| 0x11 | `state_11_ropes_lockup_push_from_ring_attacker` | 0x11 RopesLockupPushFromRingAttacker | functions paired (likely) |
| 0x12 | `state_12_ropes_lockup_push_from_ring_defender` | 0x12 RopesLockupPushFromRingDefender | functions paired (likely) |
| 0x13 | `state_13_ropes_lockup_push_from_apron_attacker` | 0x13 RopesLockupPushFromApronAttacker | functions paired (likely) |
| 0x14 | `state_14_ropes_lockup_push_from_apron_defender` | 0x14 RopesLockupPushFromApronDefender | functions paired (likely) |
| 0x15 | `state_15_run_into_wall` | 0x15 RunIntoWall | alignment, 1.00 |
| 0x16 | `state_15_run_into_wall` |  |  |
| 0x17 | `state_17_run_knockout_fall` | 0x16 RunKnockoutFall | alignment, 1.29 |
| 0x18 | `state_18_slumped_in_corner` | 0x18 SlumpedInCorner | functions paired (guess) |
| 0x19 | `state_19_turning_in_corner` | 0x19 TurningInCorner | functions paired (likely) |
| 0x1A | `state_1A_corner_rebound_strike` | 0x1A CornerReboundStrike | functions paired (likely) |
| 0x1B | `state_1B_taunt` | 0x1B Taunt | functions paired (likely) |
| 0x1C | `state_1C_corner_taunt` | 0x1C CornerTaunt | functions paired (likely) |
| 0x1D | `state_1D_ducking_runner` |  |  |
| 0x1E | `state_1E_runner_hop_over` |  |  |
| 0x1F | `state_1F_apron_strike_into_ring` | 0x1F ApronStrikeIntoRing | functions paired (guess) |
| 0x20 | `state_1F_apron_strike_into_ring` | 0x20 ApronStrikeDownToFloor | functions paired (guess) |
| 0x21 | `state_1F_apron_strike_into_ring` | 0x21 ApronStrikeAlongApron | functions paired (guess) |
| 0x22 | `state_22_strike` | 0x22 Strike | functions paired (likely) |
| 0x23 | `state_23_strong_strike` | 0x23 StrongStrike | functions paired (guess) |
| 0x24 | `state_24_strike_at_runner` | 0x24 StrikeAtRunner | alignment, 0.87 |
| 0x25 | `state_25_get_up_attack` | 0x25 GetUpAttack | alignment, 0.87 |
| 0x26 | `state_26_weapon_swing_light` |  |  |
| 0x27 | `state_26_weapon_swing_light` |  |  |
| 0x28 | `state_28_weapon_ground_attack` | 0x28 WeaponGroundAttack | alignment, 0.96 |
| 0x29 | `state_29_break_up_pin_or_hold` | 0x29 BreakUpPinOrHold | functions paired (likely) |
| 0x2A | `state_29_break_up_pin_or_hold` | 0x2A RunningBreakUpPinOrHold | functions paired (likely) |
| 0x2B | `state_2B_strike_at_opponent_slumped_in_corner` | 0x2B StrikeAtOpponentSlumpedInCorner | alignment, 0.94 |
| 0x2C | `state_2C_strike_at_opponent_held_upside_down` | 0x2C StrikeAtOpponentHeldUpsideDown | alignment, 0.94 |
| 0x2D | `state_2D_floor_strike_at_apron_opponent` |  |  |
| 0x2E | `state_2D_floor_strike_at_apron_opponent` |  |  |
| 0x2F | `state_2D_floor_strike_at_apron_opponent` |  |  |
| 0x30 | `state_30_knocked_down` | 0x2D KnockedDown | functions paired (likely) |
| 0x31 | `state_31_technical_knockout_stagger` | 0x2E TechnicalKnockoutStagger | functions paired (guess) |
| 0x32 | `state_32_bleeding_stagger` |  |  |
| 0x33 | `state_33_settle_after_animation` | 0x30 SettleAfterAnimation | functions paired (likely) |
| 0x34 | `state_34_lying_down` | 0x31 LyingDown | functions paired (likely) |
| 0x35 | `state_35_dazed` | 0x32 Dazed | functions paired (likely) |
| 0x36 | `state_36_off_balance` | 0x33 OffBalance | functions paired (likely) |
| 0x37 | `state_37_held_upside_down` | 0x34 HeldUpsideDown | functions paired (likely) |
| 0x38 | `state_38_knocked_back` | 0x35 KnockedBack | alignment, 1.00 |
| 0x39 | `state_39_flip_downed_opponent_attacker` | 0x36 FlipDownedOpponentAttacker | functions paired (likely) |
| 0x3A | `state_3A_flip_downed_opponent_defender` | 0x37 FlipDownedOpponentDefender | alignment, 1.10 |
| 0x3B | `state_3B_pick_up_downed_opponent_attacker` | 0x38 PickUpDownedOpponentAttacker | functions paired (likely) |
| 0x3C | `state_3C_pick_up_downed_opponent_defender` | 0x39 PickUpDownedOpponentDefender | functions paired (likely) |
| 0x3D | `state_3D_corner_pull_down_attacker` | 0x3A CornerPullDownAttacker | alignment, 1.50 |
| 0x3E | `state_3E_corner_pull_down_defender` | 0x3B CornerPullDownDefender | functions paired (likely) |
| 0x3F | `state_3F_corner_place_on_top_attacker` | 0x3C CornerPlaceOnTopAttacker | alignment, 1.50 |
| 0x40 | `state_40_corner_place_on_top_defender` | 0x3D CornerPlaceOnTopDefender | functions paired (likely) |
| 0x41 | `state_41_lockup_corner_hang_flip_attacker` | 0x3E LockupCornerHangFlipAttacker | alignment, 1.50 |
| 0x42 | `state_42_lockup_corner_hang_flip_defender` | 0x3F LockupCornerHangFlipDefender | functions paired (likely) |
| 0x43 | `state_43_yank_down_attacker` | 0x40 YankDownAttacker | alignment, 1.50 |
| 0x44 | `state_44_yank_down_defender` | 0x41 YankDownDefender | functions paired (likely) |
| 0x45 | `state_45_cover_from_standing` | 0x42 CoverFromStanding | functions paired (likely) |
| 0x46 | `state_46_pin_start_defender` | 0x43 PinStartDefender | functions paired (likely) |
| 0x47 | `state_47_pin_attacker` | 0x44 PinAttacker | functions paired (likely) |
| 0x48 | `state_48_pin_defender` | 0x45 PinDefender | functions paired (likely) |
| 0x49 | `state_49_ground_grapple_attacker` | 0x46 GroundGrappleAttacker | functions paired (likely) |
| 0x4A | `state_4A_ground_grapple_defender` | 0x47 GroundGrappleDefender | functions paired (likely) |
| 0x4B | `state_4B_ground_hold_attacker` | 0x48 GroundHoldAttacker | functions paired (likely) |
| 0x4C | `state_4C_ground_hold_defender` | 0x49 GroundHoldDefender | functions paired (guess) |
| 0x4D | `state_4D_pin_from_move_attacker` | 0x4A PinFromMoveAttacker | functions paired (likely) |
| 0x4E | `state_4E_pin_from_move_defender` | 0x4B PinFromMoveDefender | functions paired (likely) |
| 0x4F | `state_4F_blocking` | 0x4C Blocking | functions paired (likely) |
| 0x50 | `state_50_block_hit` | 0x4D BlockHit | alignment, 1.02 |
| 0x51 | `state_51_crouch_after_get_up` | 0x4E CrouchAfterGetUp | functions paired (guess) |
| 0x52 | `state_52_get_up` | 0x4F GetUp | functions paired (likely) |
| 0x53 | `state_53_grapple_attempt` | 0x50 GrappleAttempt | functions paired (likely) |
| 0x54 | `state_54_lockup_attacker` | 0x51 LockupAttacker | functions paired (likely) |
| 0x55 | `state_55_lockup_defender` | 0x52 LockupDefender | functions paired (likely) |
| 0x56 | `state_56_lockup_struggle_attacker` |  |  |
| 0x57 | `state_57_lockup_struggle_defender` |  |  |
| 0x58 | `state_58_move_attacker` | 0x55 MoveAttacker | alignment, 0.93 |
| 0x59 | `state_59_move_defender` | 0x56 MoveDefender | alignment, 0.88 |
| 0x5A | `state_5A_strike_exchange_attacker` |  |  |
| 0x5B | `state_5B_strike_exchange_defender` |  |  |
| 0x5C | `state_5C_mount_tackle_attacker` |  |  |
| 0x5D | `state_5D_mount_tackle_defender` |  |  |
| 0x5E | `state_5E_tackle_strike_exchange_attacker` |  |  |
| 0x5F | `state_5F_tackle_strike_exchange_defender` |  |  |
| 0x60 | `state_60_mount_from_side_attacker` |  |  |
| 0x61 | `state_61_mount_from_side_defender` |  |  |
| 0x62 | `state_62_mount_attacker` |  |  |
| 0x63 | `state_63_mount_defender` |  |  |
| 0x64 | `state_64_move_follow_up_walk_attacker` | 0x59 MoveFollowUpWalkAttacker | functions paired (likely) |
| 0x65 | `state_65_move_follow_up_defender` | 0x5A MoveFollowUpDefender | functions paired (likely) |
| 0x66 | `state_66_catch_whipped_runner_attacker` | 0x5B CatchRunnerAttacker | alignment, 1.05 |
| 0x67 | `state_67_catch_whipped_runner_defender` | 0x5C CatchRunnerDefender | functions paired (likely) |
| 0x68 | `state_68_chain_move_attacker` | 0x5D ChainMoveAttacker | alignment, 1.06 |
| 0x69 | `state_69_chain_move_defender` | 0x5E ChainMoveDefender | functions paired (guess) |
| 0x6A | `state_6A_carry_move_attacker` | 0x5F CarryMoveAttacker | alignment, 0.83 |
| 0x6B | `state_6B_carry_move_defender` |  |  |
| 0x6C | `state_28_weapon_ground_attack` | 0x61 BareHandedGroundAttack | alignment, 0.96 |
| 0x6D | `state_28_weapon_ground_attack` | 0x62 RunningGroundAttack | alignment, 0.96 |
| 0x6E | `state_6E_hit_while_down` | 0x63 HitWhileDown | functions paired (likely) |
| 0x6F | `state_6F_strike_counter_attacker` | 0x64 StrikeCounterAttacker | functions paired (guess) |
| 0x70 | `state_70_strike_counter_defender` | 0x65 StrikeCounterDefender | functions paired (likely) |
| 0x71 | `state_71_weapon_take_away_attacker` | 0x66 WeaponTakeAwayAttacker | alignment, 1.17 |
| 0x72 | `state_72_weapon_take_away_defender` | 0x67 WeaponTakeAwayDefender | alignment, 1.27 |
| 0x73 | `state_73_dive_dodge` | 0x68 DiveDodge | alignment, 1.62 |
| 0x74 | `state_74_caught_leg_holder` | 0x69 CaughtLegHolder | functions paired (likely) |
| 0x75 | `state_75_caught_leg_held` | 0x6A CaughtLegHeld | functions paired (likely) |
| 0x76 | `state_76_grapple_evade` | 0x6B GrappleEvade | alignment, 1.49 |
| 0x77 | `state_77_grapple_deflect_attacker` | 0x6C GrappleDeflectAttacker | alignment, 1.34 |
| 0x78 | `state_78_grapple_deflect_defender` | 0x6D GrappleDeflectDefender | functions paired (likely) |
| 0x79 | `state_79_drop_down` | 0x6E DropDown | alignment, 1.02 |
| 0x7A | `state_7A_climb_onto` | 0x6F ClimbOnto | alignment, 0.85 |
| 0x7B | `state_7B_knocked_over_top_rope` | 0x70 KnockedOverTopRope | functions paired (likely) |
| 0x7C | `state_7C_running_move_off_the_side` | 0x71 RunningMoveOffTheSide | alignment, 0.96 |
| 0x7D | `state_7D_rope_taunt` | 0x72 RopeTaunt | alignment, 1.02 |
| 0x7E | `state_7E_ropes_aerial` | 0x73 RopesAerial | alignment, 0.94 |
| 0x7F | `state_7E_ropes_aerial` | 0x74 AerialAttackAtDownedOpponent | alignment, 0.94 |
| 0x80 | `state_80_apron_dive_move271` | 0x75 ApronDiveMove271 | alignment, 0.83 |
| 0x81 | `state_80_apron_dive_move271` | 0x76 ApronDiveMove272 | alignment, 0.83 |
| 0x82 | `state_80_apron_dive_move271` |  |  |
| 0x83 | `state_83_running_flying_move` | 0x78 RunningFlyingMove | alignment, 0.87 |
| 0x84 | `state_84_turnbuckle_dive_moves256_and257` | 0x79 TurnbuckleDiveMoves256And257 | functions paired (guess) |
| 0x85 | `state_84_turnbuckle_dive_moves256_and257` | 0x7A TurnbuckleDiveMoves263And264 | functions paired (guess) |
| 0x86 | `state_84_turnbuckle_dive_moves256_and257` | 0x7B TurnbuckleDiveMoves261And262 | functions paired (guess) |
| 0x87 | `state_84_turnbuckle_dive_moves256_and257` | 0x7C TurnbuckleDiveMove279 | functions paired (guess) |
| 0x88 | `state_84_turnbuckle_dive_moves256_and257` | 0x7D TurnbuckleDiveMove280 | functions paired (guess) |
| 0x89 | `state_89_walk_to_climb` | 0x7E WalkToClimb | functions paired (guess) |
| 0x8A | `state_8A_rear_hold_attacker` | 0x7F RearHoldAttacker | alignment, 1.11 |
| 0x8B | `state_8B_rear_hold_defender` | 0x80 RearHoldDefender | functions paired (likely) |
| 0x8C | `state_8C_carry_attacker` | 0x81 CarryAttacker | functions paired (likely) |
| 0x8D | `state_8D_carry_defender` | 0x82 CarryDefender | functions paired (guess) |
| 0x8E | `state_8E_double_team_first_attacker` | 0x83 DoubleTeamFirstAttacker | functions paired (likely) |
| 0x8F | `state_8F_double_team_partner` | 0x84 DoubleTeamPartner | functions paired (likely) |
| 0x90 | `state_90_double_team_victim` | 0x85 DoubleTeamVictim | alignment, 1.22 |
| 0x91 | `state_91_grapple_from_floor_attacker` | 0x86 GrappleFromFloorAttacker | alignment, 1.08 |
| 0x92 | `state_92_grapple_from_floor_defender` | 0x87 GrappleFromFloorDefender | functions paired (likely) |
| 0x93 | `state_93_catch_flyer_attacker` | 0x88 CatchFlyerAttacker | functions paired (likely) |
| 0x94 | `state_94_catch_flyer_defender` | 0x89 CatchFlyerDefender | functions paired (likely) |
| 0x95 | `state_95_crowd_weapon_grab` | 0x8A CrowdWeaponGrab | alignment, 0.83 |
| 0x96 | `state_96_illegal_man_return` | 0x92 IllegalManReturn | functions paired (guess) |
| 0x97 | `state_97_tag_received` | 0x93 TagReceived | functions paired (likely) |
| 0x98 | `state_98_tag_out` | 0x94 TagOut | alignment, 1.30 |
| 0x99 | `state_99_apron_partner_waiting` | 0x95 ApronPartnerWaiting | functions paired (likely) |
| 0x9A | `state_9A_leave_after_fall` | 0x96 LeaveAfterFall | alignment, 1.37 |
| 0x9B | `state_9B_spin_dazed_opponent_attacker` | 0x97 SpinDazedOpponentAttacker | functions paired (likely) |
| 0x9C | `state_9C_spin_dazed_opponent_defender` | 0x98 SpinDazedOpponentDefender | functions paired (likely) |
| 0x9D | `state_9D_roll_to_ring_side` | 0x99 RollToRingSide | functions paired (likely) |
| 0x9E | `state_9E_through_ropes_out_of_ring` |  |  |
| 0x9F | `state_9E_through_ropes_out_of_ring` |  |  |
| 0xA0 | `state_A0_grapple_from_floor_to_apron_attacker` | 0x9C GrappleFromFloorToApronAttacker | alignment, 1.18 |
| 0xA1 | `state_A1_grapple_from_floor_to_apron_defender` | 0x9D GrappleFromFloorToApronDefender | functions paired (likely) |
| 0xA2 | `state_A2_leap_over_downed_opponent` | 0x9E LeapOverDownedOpponent | alignment, 1.46 |
| 0xA3 | `state_A3_running_leap_over_downed_opponent` | 0x9F RunningLeapOverDownedOpponent | functions paired (likely) |
| 0xA4 | `state_A4_running_grapple_attacker` |  |  |
| 0xA5 | `state_A5_running_grapple_defender` | 0xA0 RunningGrappleAttacker | alignment, 1.04 |
| 0xA6 | `state_A6_running_corner_grapple_attacker` |  |  |
| 0xA7 | `state_A7_running_corner_grapple_defender` |  |  |
| 0xA8 | `state_A8_side_roll` |  |  |
| 0xA9 | `state_A9_run_in` | 0xA3 RunIn | functions paired (likely) |
| 0xAA | `state_AA_illegal_man_leave` | 0xA4 IllegalManLeave | alignment, 1.37 |
| 0xAB | `state_AB_cage_shake` | 0xC1 TeeteringAtEdge | alignment, 0.96 |
| 0xAC | `state_AC_cage_hang` | 0xC6 CageHang | functions paired (likely) |
| 0xAD | `state_AD_cage_fall_off` | 0xC7 CageFallOff | functions paired (likely) |
| 0xAE | `state_AE_cage_yank_attacker` |  |  |
| 0xAF | `state_AF_cage_yank_defender` |  |  |
| 0xB0 | `state_B0_strike_at_opponent_on_cage_wall` | 0xC9 StrikeAtOpponentOnCageWall | functions paired (guess) |
| 0xB1 | `state_B1_cage_hang_hit` | 0xCA CageHangHit | functions paired (likely) |
| 0xB2 | `state_B2_cage_wall_strike` |  |  |
| 0xB3 | `state_B3_cage_wall_turn_to_opponent` |  |  |
| 0xB4 | `state_B4_cage_escape` |  |  |
| 0xB5 | `state_B5_cage_top_climb_over` |  |  |
| 0xB6 | `state_B6_cage_whip_attacker` |  |  |
| 0xB7 | `state_B7_cage_whip_defender` |  |  |
| 0xB8 | `state_B8_run_at_cage_climber` | 0xCB RunAtCageClimber | alignment, 1.30 |
| 0xB9 | `state_B9_cage_top_dive` | 0xCF CageTopDive | functions paired (likely) |
| 0xBA | `state_BA_run_to_side_point` |  |  |
| 0xBB | `state_BB_cage_wall_taunt` | 0xD1 DragDefender | alignment, 0.72 |
| 0xBC | `state_BC_unused_test_pose` | 0xD2 UnusedTestPose | functions paired (likely) |

## AI modes

| Mode | Handler | No Mercy | Basis |
|---|---|---|---|
| 0 | `ai_mode_0_think` | 0 Think | functions paired (likely) |
| 1 | `ai_mode_1_engage` | 3 RunInAndCounter | alignment, 0.88 |
| 2 | `ai_mode_2_grapple_approach` |  |  |
| 3 | `ai_mode_3_strike` | 6 Strike | alignment, 1.11 |
| 4 | `ai_mode_4_hold_r` | 7 ShortBlockHold | alignment, 1.08 |
| 5 | `ai_mode_5_go_pin` |  |  |
| 6 | `ai_mode_5_go_pin` |  |  |
| 7 | `ai_mode_7_strike_follow` | 9 StrikeThenFollowUp | alignment, 1.01 |
| 8 | `ai_mode_8_run_and_strike` | 10 RunAndStrike | alignment, 1.19 |
| 9 | `ai_mode_9_after_whip` | 15 | by its code |
| 10 | `ai_mode_10_meet_runner` | 16 CatchRunnerVariant1 | alignment, 0.96 |
| 11 | `ai_mode_10_meet_runner` | 17 CatchRunnerVariant2 | alignment, 0.96 |
| 12 | `ai_mode_10_meet_runner` | 18 CatchRunnerVariant3 | alignment, 0.96 |
| 13 | `ai_mode_13_pick_up` |  |  |
| 14 | `ai_mode_14_counter_l` | 21 PressLButton | alignment, 0.76 |
| 15 | `ai_mode_15_strike` |  |  |
| 16 | `ai_mode_16_grapple` |  |  |
| 17 | `ai_mode_17_lockup_choose` | 25 LockupChooseAction | functions paired (likely) |
| 18 | `ai_mode_18_lockup_press_move` | 26 LockupPressMove | alignment, 1.27 |
| 19 | `ai_mode_19_grapple_strikes` |  |  |
| 20 | `ai_mode_20_run_at_corner_slump` |  |  |
| 21 | `ai_mode_21_grappled_struggle` | 29 StruggleWhileHeldInLockup | alignment, 1.00 |
| 22 | `ai_mode_22_whip_reverse` | 30 ReverseWhip | alignment, 1.18 |
| 23 | `ai_mode_23_ground_hold` | 31 GroundHold | alignment, 1.33 |
| 24 | `ai_mode_24_wait` | 32 WaitAndWatch | alignment, 1.13 |
| 25 | `ai_mode_25_apron` |  |  |
| 26 | `ai_mode_25_apron` |  |  |
| 27 | `ai_mode_27_drop_off_apron` |  |  |
| 28 | `ai_mode_28_leave_ring` | 36 LeaveRingThroughRopes | alignment, 0.80 |
| 29 | `ai_mode_29_walk` | 37 DiveAtOpponentOnFloor | alignment, 0.84 |
| 30 | `ai_mode_30_taunt` |  |  |
| 31 | `ai_mode_31_walk_to_opponent` |  |  |
| 32 | `ai_mode_32_run` |  |  |
| 33 | `ai_mode_33_approach` | 41 WalkTowardOpponent | alignment, 0.94 |
| 34 | `ai_mode_34_evade_grapple` |  |  |
| 35 | `ai_mode_35_wait_then_grapple` |  |  |
| 36 | `ai_mode_36_run_away` | 44 RunAwayFromOpponent | alignment, 0.94 |
| 37 | `ai_mode_37_back_off` | 45 BackAway | alignment, 1.18 |
| 38 | `ai_mode_38_hold_block` |  |  |
| 39 | `ai_mode_39_block_dive` |  |  |
| 40 | `ai_mode_40_approach_downed` | 48 WalkToDownedOpponent | alignment, 0.70 |
| 41 | `ai_mode_41_taunt` |  |  |
| 42 | `ai_mode_41_taunt` |  |  |
| 43 | `ai_mode_43_running_strike` | 51 RunThenMove | alignment, 1.27 |
| 44 | `ai_mode_44_c_left` |  |  |
| 45 | `ai_mode_45_react_dazed` | 53 StruggleWhileDazed | alignment, 1.31 |
| 46 | `ai_mode_46_get_up` | 54 GetUp | alignment, 1.15 |
| 47 | `ai_mode_47_wait_long` |  |  |
| 48 | `ai_mode_48_dodge_dive` |  |  |
| 49 | `ai_mode_49_move_to_corner` |  |  |
| 50 | `ai_mode_49_move_to_corner` |  |  |
| 51 | `ai_mode_51_strike_facing` | 59 StrikeOncomingRunner | alignment, 0.87 |
| 52 | `ai_mode_52_walk_zone` | 60 WalkRandomlyByZone | functions paired (likely) |
| 53 | `ai_mode_53_walk_to_partner` |  |  |
| 54 | `ai_mode_54_go_outside` |  |  |
| 55 | `ai_mode_55_walk_to_edge_and_dive` | 63 WalkToEdgeAndDive | alignment, 1.27 |
| 56 | `ai_mode_55_walk_to_edge_and_dive` | 64 WalkToEdgeAndDiveAlternate | alignment, 1.27 |
| 57 | `ai_mode_57_run_to_corner_and_climb` | 65 RunToCornerAndClimb | alignment, 0.82 |
| 58 | `ai_mode_57_run_to_corner_and_climb` | 66 RunToCornerAndClimbAlternate | alignment, 0.82 |
| 59 | `ai_mode_59_apron_to_ring_move` | 67 RunAtCarriedOpponent | alignment, 1.26 |
| 60 | `ai_mode_60_run` | 68 RunInDirection | alignment, 0.98 |
| 61 | `ai_mode_61_kick_catch` | 69 HoldCaughtKick | alignment, 1.28 |
| 62 | `ai_mode_62_leg_caught` | 70 BreakOutOfCaughtKick | alignment, 1.13 |
| 63 | `ai_mode_63_walk_down` |  |  |
| 64 | `ai_mode_64_walk_to_team_corner` | 72 WalkToTeamCorner | alignment, 0.82 |
| 65 | `ai_mode_65_c_left_at_downed_opponent` |  |  |
| 66 | `ai_mode_65_c_left_at_downed_opponent` |  |  |
| 67 | `ai_mode_65_c_left_at_downed_opponent` |  |  |
| 68 | `ai_mode_65_c_left_at_downed_opponent` |  |  |
| 69 | `ai_mode_69_c_left_or_strike_at_downed_opponent` | 77 CLeftOrStrikeAtDownedOpponentVariant1 | alignment, 0.74 |
| 70 | `ai_mode_69_c_left_or_strike_at_downed_opponent` | 78 CLeftOrStrikeAtDownedOpponentVariant2 | alignment, 0.74 |
| 71 | `ai_mode_69_c_left_or_strike_at_downed_opponent` | 79 CLeftOrStrikeAtDownedOpponentVariant3 | alignment, 0.74 |
| 72 | `ai_mode_69_c_left_or_strike_at_downed_opponent` | 80 CLeftOrStrikeAtDownedOpponentVariant4 | alignment, 0.74 |
| 73 | `ai_mode_69_c_left_or_strike_at_downed_opponent` | 81 CLeftOrStrikeAtDownedOpponentVariant5 | alignment, 0.74 |
| 74 | `ai_mode_74_approach_downed_opponent_and_act` | 82 ApproachDownedOpponentAndActVariant1 | alignment, 1.11 |
| 75 | `ai_mode_74_approach_downed_opponent_and_act` | 83 ApproachDownedOpponentAndActVariant2 | alignment, 1.11 |
| 76 | `ai_mode_74_approach_downed_opponent_and_act` | 84 ApproachDownedOpponentAndActVariant3 | alignment, 1.11 |
| 77 | `ai_mode_74_approach_downed_opponent_and_act` | 85 ApproachDownedOpponentAndActVariant4 | alignment, 1.11 |
| 78 | `ai_mode_78_circle_then_block` | 86 CircleThenBlock | alignment, 1.23 |
| 79 | `ai_mode_79_walk_to_opponent_zone_axis` | 87 WalkToOpponentZoneAxis | alignment, 1.20 |
| 80 | `ai_mode_80_run_attack` |  |  |
| 81 | `ai_mode_81_vs_lying` | 89 LineUpOnLyingOpponent | functions paired (guess) |
| 82 | `ai_mode_82_run_to` |  |  |
| 83 | `ai_mode_83_walk_to` | 91 RopesAerialAtDownedOpponent | alignment, 1.02 |
| 84 | `ai_mode_84_go_to_corner` |  |  |
| 85 | `ai_mode_85_finisher_taunt` |  |  |
| 86 | `ai_mode_86_pickup` |  |  |
| 87 | `ai_mode_87_held_random_buttons` |  |  |
| 88 | `ai_mode_88_corner_set_up` |  |  |
| 89 | `ai_mode_89_vs_runner_reply` | 95 ReplyToRunner | alignment, 0.99 |
| 90 | `ai_mode_90_approach_downed_opponent_by_angle` | 96 ApproachDownedOpponentByAngleVariant1 | alignment, 1.07 |
| 91 | `ai_mode_90_approach_downed_opponent_by_angle` | 97 ApproachDownedOpponentByAngleVariant2 | alignment, 1.07 |
| 92 | `ai_mode_90_approach_downed_opponent_by_angle` | 98 ApproachDownedOpponentByAngleVariant3 | alignment, 1.07 |
| 93 | `ai_mode_90_approach_downed_opponent_by_angle` | 99 ApproachDownedOpponentByAngleVariant4 | alignment, 1.07 |
| 94 | `ai_mode_94_spin_dazed_opponent` |  |  |
| 95 | `ai_mode_95_fetch_crowd_weapon` | 101 FetchCrowdWeapon | alignment, 1.01 |
| 96 | `ai_mode_96_lockup_direction` | 102 LockupDirectionMove | alignment, 0.71 |
| 97 | `ai_mode_97_walk_around` | 103 LockupWalkToRing | alignment, 0.70 |
| 98 | `ai_mode_98_circle` | 104 CircleBriefly | functions paired (likely) |
| 99 | `ai_mode_99_ground_strikes` | 117 LockupReact | alignment, 0.79 |
| 100 | `ai_mode_100_ground_strikes_defend` | 124 WalkInDirectionVariant1 | functions paired (guess) |
| 101 | `ai_mode_101_running` |  |  |
| 102 | `ai_mode_101_running` |  |  |
| 103 | `ai_mode_101_running` |  |  |
| 104 | `ai_mode_101_running` |  |  |
| 105 | `ai_mode_105_c_left_turn` |  |  |
| 106 | `ai_mode_106_rear_lockup_l` |  |  |
| 107 | `ai_mode_107_rear_lockup_c_up` |  |  |
| 108 | `ai_mode_108_special_move` |  |  |
| 109 | `ai_mode_109_l_vs_runner` |  |  |
| 110 | `ai_mode_110_cage_climb` |  |  |
| 111 | `ai_mode_110_cage_climb` |  |  |
| 112 | `ai_mode_112_walk_to_edge_then_c_right` |  |  |
| 113 | `ai_mode_113_walk_dir` | 125 WalkInDirectionVariant2 | alignment, 0.94 |
| 114 | `ai_mode_113_walk_dir` | 126 WalkInDirectionVariant3 | alignment, 0.94 |
| 115 | `ai_mode_113_walk_dir` |  |  |
| 116 | `ai_mode_116_walk_to_edge_and_climb_out` | 127 WalkToEdgeAndClimbOutVariant1 | alignment, 0.79 |
| 117 | `ai_mode_116_walk_to_edge_and_climb_out` | 128 WalkToEdgeAndClimbOutVariant2 | alignment, 0.79 |
| 118 | `ai_mode_116_walk_to_edge_and_climb_out` | 129 WalkToEdgeAndClimbOutVariant3 | alignment, 0.79 |
| 119 | `ai_mode_119_c_up_down` |  |  |
| 120 | `ai_mode_120_block_when_level` |  |  |
| 121 | `ai_mode_121_strike_from_cage_wall` |  |  |
| 122 | `ai_mode_122_timed_follow_up_strike` |  |  |
| 123 | `ai_mode_123_run_ropes` |  |  |
| 124 | `ai_mode_124_apron_run_and_climb_in` |  |  |
