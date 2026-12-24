# World Tour states and AI modes beside Revenge's

Generated 2026-12-10 from `tools/sym/align_tables.py --src revenge --dst wcw --paired --floor 0.6` (the order-keeping
line-up of the two handler tables, each World Tour handler named by the Revenge function it is paired with; files in
`_local/wt_carry/align_*.tsv`). **Unchecked**: `paired` means the two handlers were already paired (by the earlier
World Tour -> Revenge match, read back, or the matchers), `similarity` that only the alignment puts them together.
The enum names (`games/worldtour/symbols/state_enum.toml`, `ai_mode_enum.toml`) are Revenge's where the entry does the same thing (for 0x2B, 0x52 and 0x6D that is another Revenge row than the one shown), and World Tour's own elsewhere (such as 0x17, 0x74-0x76, modes 39, 44 and 46).
Blind check at floor 0.6 (shared names hidden): 99 of 109 paired states land on their partner (4 wrong, 6 not
lined up), 34 of 46 modes (none wrong).

The Name column was updated on 2026-12-11 to the names checked against World Tour's code (the enum TOMLs);
the Revenge and Basis columns are still the 2026-12-10 line-up, so a row whose Revenge pair was wrong keeps it.

## States

| World Tour | Handler | Name | Revenge | Basis |
|---|---|---|---|---|
| 0x00 | `state_00_pre_bell` | PreBell |  |  |
| 0x01 | `state_01_standing` | Standing | 0x01 Standing | paired |
| 0x02 | `state_02_apron_corner_walk` | ApronCornerWalk | 0x02 ApronCornerWalk | paired |
| 0x03 | `state_03_running` | Running | 0x03 Running | paired |
| 0x04 | `state_04_running_rope_rebound` | RunningRopeRebound | 0x04 RunningRopeRebound | paired |
| 0x05 | `state_05_runner_bump` | RunnerBump | 0x05 RunnerBump | paired |
| 0x06 | `state_06_running_r_button_move` | RunningRButtonMove | 0x06 RunningRButtonMove | paired |
| 0x07 | `state_07_running_shoulder_block` | RunningShoulderBlock | 0x07 RunningShoulderBlock | paired |
| 0x08 | `state_08_apron_dodge` | ApronDodge | 0x09 ApronDodge | paired |
| 0x09 | `state_09_turnbuckle_perch` | TurnbucklePerch | 0x0A TurnbucklePerch | paired |
| 0x0A | `state_0A_irish_whip_attacker` | IrishWhipAttacker | 0x0B IrishWhipAttacker | paired |
| 0x0B | `state_0B_irish_whip_runner` | IrishWhipRunner | 0x0C IrishWhipRunner | paired |
| 0x0C | `state_0C_ropes_lockup_push_from_ring_attacker` | RopesLockupPushFromRingAttacker | 0x0D RopesLockupPushFromRingAttacker | paired |
| 0x0D | `state_0D_ropes_lockup_push_from_ring_defender` | RopesLockupPushFromRingDefender | 0x0E RopesLockupPushFromRingDefender | paired |
| 0x0E | `state_0E_ropes_lockup_push_from_apron_attacker` | RopesLockupPushFromApronAttacker | 0x0F RopesLockupPushFromApronAttacker | paired |
| 0x0F | `state_0F_ropes_lockup_push_from_apron_defender` | RopesLockupPushFromApronDefender | 0x10 RopesLockupPushFromApronDefender | paired |
| 0x10 | `state_10_run_into_wall` | RunIntoWall | 0x11 RunIntoWall | paired |
| 0x11 | `state_10_run_into_wall` | RunIntoBarrier | 0x12 RunIntoBarrier | paired |
| 0x12 | `state_12_run_knockout_fall` | RunKnockoutFall | 0x13 RunKnockoutFall | similarity 0.66 |
| 0x13 | `state_13_slumped_in_corner` | SlumpedInCorner | 0x14 SlumpedInCorner | paired |
| 0x14 | `state_14_turning_in_corner` | TurningInCorner | 0x15 TurningInCorner | paired |
| 0x15 | `state_15_corner_rebound_strike` | CornerReboundStrike | 0x16 CornerReboundStrike | paired |
| 0x16 | `state_16_taunt` | Taunt | 0x17 Taunt | paired |
| 0x17 | `state_17_special_pose` | SpecialPose | 0x18 CornerTaunt | paired |
| 0x18 | `state_18_ducking_runner` | DuckingRunner | 0x19 DuckingRunner | paired |
| 0x19 | `state_19_runner_hop_over` | RunnerHopOver |  |  |
| 0x1A | `state_1A_apron_strike_into_ring` | ApronStrikeIntoRing | 0x1B ApronStrikeIntoRing | paired |
| 0x1B | `state_1A_apron_strike_into_ring` | ApronStrikeDownToFloor | 0x1C ApronStrikeDownToFloor | paired |
| 0x1C | `state_1A_apron_strike_into_ring` | ApronStrikeAlongApron | 0x1D ApronStrikeAlongApron | paired |
| 0x1D | `state_1D_strike` | Strike | 0x1E Strike | paired |
| 0x1E | `state_1E_strong_strike` | StrongStrike | 0x1F StrongStrike | paired |
| 0x1F | `state_1F_strike_at_runner` | StrikeAtRunner | 0x20 StrikeAtRunner | paired |
| 0x20 | `state_20_get_up_attack` | GetUpAttack | 0x21 GetUpAttack | paired |
| 0x21 | `state_21_weapon_swing_light` | WeaponSwingLight | 0x22 WeaponSwingLight | paired |
| 0x22 | `state_21_weapon_swing_light` | WeaponSwingHard | 0x23 WeaponSwingHard | paired |
| 0x23 | `state_23_weapon_ground_attack` | WeaponGroundAttack | 0x24 WeaponGroundAttack | paired |
| 0x24 | `state_24_knocked_down` | KnockedDown | 0x28 KnockedDown | paired |
| 0x25 | `state_25_technical_knockout_stagger` | TechnicalKnockoutStagger | 0x29 TechnicalKnockoutStagger | paired |
| 0x26 | `state_26_bleeding_stagger` | BleedingStagger | 0x2A BleedingStagger | paired |
| 0x27 | `state_27_settle_after_animation` | SettleAfterAnimation | 0x2B SettleAfterAnimation | paired |
| 0x28 | `state_28_lying_down` | LyingDown | 0x2C LyingDown | paired |
| 0x29 | `state_29_dazed` | Dazed | 0x2D Dazed | paired |
| 0x2A | `state_2A_off_balance` | OffBalance | 0x2E OffBalance | paired |
| 0x2B | `state_2B_flip_downed_opponent_attacker` | FlipDownedOpponentAttacker | 0x2F KnockedBack | paired |
| 0x2C | `state_2C_flip_downed_opponent_defender` | FlipDownedOpponentDefender | 0x31 FlipDownedOpponentDefender | paired |
| 0x2D | `state_2D_pick_up_downed_opponent_attacker` | PickUpDownedOpponentAttacker | 0x32 PickUpDownedOpponentAttacker | paired |
| 0x2E | `state_2E_pick_up_downed_opponent_defender` | PickUpDownedOpponentDefender | 0x33 PickUpDownedOpponentDefender | paired |
| 0x2F | `state_2F_cover_from_standing` | CoverFromStanding | 0x36 CoverFromStanding | paired |
| 0x30 | `state_30_pin_start_defender` | PinStartDefender | 0x37 PinStartDefender | similarity 0.62 |
| 0x31 | `state_31_pin_attacker` | PinAttacker | 0x38 PinAttacker | paired |
| 0x32 | `state_32_pin_defender` | PinDefender | 0x39 PinDefender | paired |
| 0x33 | `state_33_ground_grapple_attacker` | GroundGrappleAttacker | 0x3A GroundGrappleAttacker | paired |
| 0x34 | `state_34_ground_grapple_defender` | GroundGrappleDefender | 0x3B GroundGrappleDefender | paired |
| 0x35 | `state_35_ground_hold_attacker` | GroundHoldAttacker | 0x3C GroundHoldAttacker | paired |
| 0x36 | `state_36_ground_hold_defender` | GroundHoldDefender | 0x3D GroundHoldDefender | paired |
| 0x37 | `state_37_pin_from_move_attacker` | PinFromMoveAttacker | 0x3E PinFromMoveAttacker | paired |
| 0x38 | `state_38_pin_from_move_defender` | PinFromMoveDefender | 0x3F PinFromMoveDefender | paired |
| 0x39 | `state_39_blocking` | Blocking | 0x40 Blocking | paired |
| 0x3A | `state_3A_block_hit` | BlockHit | 0x41 BlockHit | paired |
| 0x3B | `state_3B_crouch_after_get_up` | CrouchAfterGetUp | 0x42 CrouchAfterGetUp | paired |
| 0x3C | `state_3C_get_up` | GetUp | 0x43 GetUp | paired |
| 0x3D | `state_3D_grapple_attempt` | GrappleAttempt | 0x44 GrappleAttempt | paired |
| 0x3E | `state_3E_lockup_attacker` | LockupAttacker | 0x45 LockupAttacker | paired |
| 0x3F | `state_3F_lockup_defender` | LockupDefender | 0x46 LockupDefender | paired |
| 0x40 | `state_40_lockup_struggle_attacker` | LockupStruggleAttacker | 0x47 LockupStruggleAttacker | paired |
| 0x41 | `state_41_lockup_struggle_defender` | LockupStruggleDefender | 0x48 LockupStruggleDefender | paired |
| 0x42 | `state_42_move_attacker` | MoveAttacker | 0x49 MoveAttacker | paired |
| 0x43 | `state_43_move_defender` | MoveDefender | 0x4A MoveDefender | paired |
| 0x44 | `state_44_strike_exchange_attacker` | StrikeExchangeAttacker | 0x4B StrikeExchangeAttacker | paired |
| 0x45 | `state_45_strike_exchange_defender` | StrikeExchangeDefender | 0x4C StrikeExchangeDefender | paired |
| 0x46 | `state_46_move_follow_up_walk_attacker` | MoveFollowUpWalkAttacker | 0x4D MoveFollowUpWalkAttacker | paired |
| 0x47 | `state_47_move_follow_up_defender` | MoveFollowUpDefender | 0x4E MoveFollowUpDefender | paired |
| 0x48 | `state_48_catch_whipped_runner_attacker` | CatchWhippedRunnerAttacker | 0x4F CatchWhippedRunnerAttacker | paired |
| 0x49 | `state_49_catch_whipped_runner_defender` | CatchWhippedRunnerDefender | 0x50 CatchWhippedRunnerDefender | paired |
| 0x4A | `state_4A_chain_move_attacker` | ChainMoveAttacker | 0x51 ChainMoveAttacker | paired |
| 0x4B | `state_4B_chain_move_defender` | ChainMoveDefender | 0x52 ChainMoveDefender | paired |
| 0x4C | `state_4C_carry_move_attacker` | CarryMoveAttacker | 0x53 CarryMoveAttacker | paired |
| 0x4D | `state_4D_carry_move_defender` | CarryMoveDefender | 0x54 CarryMoveDefender | similarity 1.60 |
| 0x4E | `state_23_weapon_ground_attack` | BareHandedGroundAttack | 0x55 BareHandedGroundAttack | paired |
| 0x4F | `state_23_weapon_ground_attack` | RunningGroundAttack | 0x56 RunningGroundAttack | paired |
| 0x50 | `state_50_hit_while_down` | HitWhileDown | 0x57 HitWhileDown | paired |
| 0x51 | `state_51_strike_counter_attacker` | StrikeCounterAttacker | 0x58 StrikeCounterAttacker | paired |
| 0x52 | `state_52_strike_counter_defender` | StrikeCounterDefender | 0x5B WeaponTakeAwayDefender | paired |
| 0x53 | `state_53_grapple_evade` | GrappleEvade | 0x5F GrappleEvade | similarity 1.04 |
| 0x54 | `state_54_drop_down` | DropDown | 0x60 DropDown | paired |
| 0x55 | `state_55_climb_onto` | ClimbOnto | 0x61 ClimbOnto | paired |
| 0x56 | `state_56_knocked_over_top_rope` | KnockedOverTopRope | 0x62 KnockedOverTopRope | paired |
| 0x57 | `state_57_running_move_off_the_side` | RunningMoveOffTheSide | 0x63 RunningMoveOffTheSide | paired |
| 0x58 | `state_58_rope_taunt` | RopeTaunt | 0x64 RopeTaunt | paired |
| 0x59 | `state_59_apron_dive_move271` | ApronDiveMove271 | 0x67 ApronDiveMove271 | paired |
| 0x5A | `state_5A_apron_dive_move272` | ApronDiveMove272 | 0x68 ApronDiveMove272 | similarity 0.63 |
| 0x5B | `state_5B_apron_to_ring_move` | ApronToRingMove |  |  |
| 0x5C | `state_5C_running_flying_move` | RunningFlyingMove | 0x6A RunningFlyingMove | similarity 0.67 |
| 0x5D | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMoves256And257 | 0x6B TurnbuckleDiveMoves256And257 | paired |
| 0x5E | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMoves263And264 | 0x6C TurnbuckleDiveMoves263And264 | paired |
| 0x5F | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMoves261And262 | 0x6D TurnbuckleDiveMoves261And262 | paired |
| 0x60 | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMove279 | 0x6E TurnbuckleDiveMove279 | paired |
| 0x61 | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMove280 | 0x6F TurnbuckleDiveMove280 | paired |
| 0x62 | `state_62_walk_to_climb` | WalkToClimb | 0x70 WalkToClimb | paired |
| 0x63 | `state_63_roll_out_of_ring` | RollOutOfRing | 0x71 RollOutOfRing | paired |
| 0x64 | `state_64_rear_hold_attacker` | RearHoldAttacker | 0x72 RearHoldAttacker | paired |
| 0x65 | `state_65_rear_hold_defender` | RearHoldDefender | 0x73 RearHoldDefender | paired |
| 0x66 | `state_66_carry_attacker` | CarryAttacker | 0x74 CarryAttacker | paired |
| 0x67 | `state_67_carry_defender` | CarryDefender | 0x75 CarryDefender | paired |
| 0x68 | `state_68_double_team_first_attacker` | DoubleTeamFirstAttacker | 0x76 DoubleTeamFirstAttacker | paired |
| 0x69 | `state_69_double_team_partner` | DoubleTeamPartner | 0x77 DoubleTeamPartner | paired |
| 0x6A | `state_6A_double_team_victim` | DoubleTeamVictim | 0x78 DoubleTeamVictim | paired |
| 0x6B | `state_6B_grapple_from_floor_attacker` | GrappleFromFloorAttacker | 0x79 GrappleFromFloorAttacker | paired |
| 0x6C | `state_6C_grapple_from_floor_defender` | GrappleFromFloorDefender | 0x7A GrappleFromFloorDefender | paired |
| 0x6D | `state_6D_catch_flyer_attacker` | CatchFlyerAttacker | 0x7C CatchFlyerDefender | paired |
| 0x6E | `state_6E_catch_flyer_defender` | CatchFlyerDefender |  |  |
| 0x6F | `state_6F_crowd_weapon_grab` | CrowdWeaponGrab | 0x7D CrowdWeaponGrab | paired |
| 0x70 | `state_70_illegal_man_return` | IllegalManReturn | 0x7E IllegalManReturn | paired |
| 0x71 | `state_71_tag_received` | TagReceived | 0x7F TagReceived | paired |
| 0x72 | `state_72_tag_out` | TagOut | 0x80 TagOut | paired |
| 0x73 | `state_73_apron_partner_waiting` | ApronPartnerWaiting | 0x81 ApronPartnerWaiting | paired |
| 0x74 | `state_74_intro_pose` | IntroPose | 0x86 RunOffOrOntoEdge | paired |
| 0x75 | `state_75_eliminated_leave_ring` | EliminatedLeaveRing | 0x87 GrappleFromFloorToApronAttacker | paired |
| 0x76 | `state_76_eliminated_collapse` | EliminatedCollapse | 0x88 GrappleFromFloorToApronDefender | paired |
| 0x77 | `state_77_unused_test_pose` | UnusedTestPose | 0x91 UnusedTestPose | similarity 1.31 |

## AI modes

| World Tour | Handler | Name | Revenge | Basis |
|---|---|---|---|---|
| 0 | `ai_mode_0_think` | Think | 0 Think | paired |
| 1 | `ai_mode_1_engage` | EngageNearbyOpponent | 1 EngageNearbyOpponent | paired |
| 2 | `ai_mode_2_grapple_approach` | GrappleApproach | 2 GrappleApproach | paired |
| 3 | `ai_mode_3_strike` | StrikeThenReact | 3 StrikeThenReact | paired |
| 4 | `ai_mode_4_hold_r` | ShortBlockHold | 4 ShortBlockHold | paired |
| 5 | `ai_mode_5_pin` | PinDownedOpponent | 5 PinDownedOpponent | paired |
| 6 | `ai_mode_6_strong_strike` | Strike | 6 Strike | paired |
| 7 | `ai_mode_7_run_and_strike` | RunAndStrike | 7 RunAndStrike | paired |
| 8 | `ai_mode_8_whip_follow_up` | WhipFollowUp | 8 WhipFollowUp | paired |
| 9 | `ai_mode_9_meet_runner` | CatchRunner | 9 CatchRunner | paired |
| 10 | `ai_mode_10_pickup` | PickUpDownedOpponent | 10 PickUpDownedOpponent | paired |
| 11 | `ai_mode_11_counter_l` | PressLButton | 11 PressLButton | paired |
| 12 | `ai_mode_12_strike_downed` | StrikeDownedOpponent | 12 StrikeDownedOpponent | paired |
| 13 | `ai_mode_13_grapple` | Grapple | 13 Grapple | paired |
| 14 | `ai_mode_14_lockup_choose` | LockupChooseAction | 14 LockupChooseAction | paired |
| 15 | `ai_mode_15_run_at_cornered` | RunAtCorneredOpponent | 15 RunAtCorneredOpponent | paired |
| 16 | `ai_mode_16_grappled_struggle` | StruggleWhileHeldInLockup | 16 StruggleWhileHeldInLockup | paired |
| 17 | `ai_mode_17_whip_reverse` | ReverseWhip | 17 ReverseWhip | paired |
| 18 | `ai_mode_18_ground_hold` | GroundHold | 18 GroundHold | paired |
| 19 | `ai_mode_19_wait` | WaitAndWatch | 19 WaitAndWatch | paired |
| 20 | `ai_mode_20_walk_to_opponent_timed` | WalkToOpponentBriefly | 20 WalkToOpponentBriefly | paired |
| 21 | `ai_mode_21_apron` | HeadForRing | 21 HeadForRing | paired |
| 22 | `ai_mode_22_leave_ring` | DropOffApron | 22 DropOffApron | paired |
| 23 | `ai_mode_23_dive_to_floor` | DiveAtOpponentOnFloor | 23 DiveAtOpponentOnFloor | paired |
| 24 | `ai_mode_24_taunt` | Taunt | 24 Taunt | paired |
| 25 | `ai_mode_25_walk_to_opponent` | HeadForOpponent | 25 HeadForOpponent | paired |
| 26 | `ai_mode_26_run` | Run | 26 Run | paired |
| 27 | `ai_mode_27_approach` | WalkTowardOpponent | 27 WalkTowardOpponent | paired |
| 28 | `ai_mode_28_evade_grapple` | GrappleEvade | 28 GrappleEvade | paired |
| 29 | `ai_mode_29_wait_then_grapple` | WaitThenGrapple | 29 WaitThenGrapple | paired |
| 30 | `ai_mode_30_run_away` | RunAwayFromOpponent | 30 RunAwayFromOpponent | paired |
| 31 | `ai_mode_31_hold_block` | HoldBlock | 31 HoldBlock | paired |
| 32 | `ai_mode_32_timed_block` | TimedBlock | 32 BlockDive | paired |
| 33 | `ai_mode_33_approach_downed` | WalkToDownedOpponent | 33 WalkToDownedOpponent | paired |
| 34 | `ai_mode_34_taunt_hold` | TauntAtOpponent | 34 TauntAtOpponent | paired |
| 35 | `ai_mode_35_running_strike` | RunThenMove | 35 RunThenMove | paired |
| 36 | `ai_mode_36_flip_over` | FlipDownedOpponent | 36 FlipDownedOpponent | paired |
| 37 | `ai_mode_37_react_dazed` | StruggleWhileDazed | 37 StruggleWhileDazed | paired |
| 38 | `ai_mode_38_get_up` | GetUp | 38 GetUp | paired |
| 39 | `ai_mode_39_wander` | Wander | 39 LongWait | paired |
| 40 | `ai_mode_40_dodge_dive` | DodgeDive | 40 DodgeDive | paired |
| 41 | `ai_mode_41_move_to_corner` | WalkToPerchedOpponent | 41 WalkToPerchedOpponent | paired |
| 42 | `ai_mode_42_move_to_corner_run` | RunToPerchedOpponent | 42 RunToPerchedOpponent | paired |
| 43 | `ai_mode_43_strike_facing` | StrikeOncomingRunner | 43 StrikeOncomingRunner | paired |
| 44 | `ai_mode_44_walk_to_corner` | WalkTowardCorner | 44 WalkRandomlyByZone | paired |
| 45 | `ai_mode_45_tag` | WalkToPartnerAndTag | 45 WalkToPartnerAndTag | paired |
| 46 | `ai_mode_46_whip_wait` | WaitOutWhip |  |  |
| 47 | `ai_mode_47_go_outside` | GoOutsideToOpponent |  |  |
