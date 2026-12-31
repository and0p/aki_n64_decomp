# Virtual Pro Wrestling 2: states and AI modes against No Mercy

Generated 2026-11-25 by `py tools/sym/table_symbols.py --game vpw2 --md ...`; static only, and
**nothing here is checked by reading this game's code**. It lines the two handler tables up with
No Mercy's (`tools/sym/align_tables.py`): an order-keeping alignment in which two handlers that
the function matchers already paired count most, and the rest are placed by how alike the
functions are (constants, named callees, size).

How far to trust it:

- **Functions paired**: the handler was matched to No Mercy's handler as a function, and the
  table order agrees. `likely` / `guess` is that match's own status.
- **Alignment**: only the table order and the similarity score say so. Treat as a guess. As a
  test of the method, run without the function pairs it puts 105 of 108 paired state entries and
  23 of 27 paired mode entries on the same No Mercy entry.
- Empty third column: no No Mercy entry lines up. Either the state is not in No Mercy or the
  handler changed too much to be recognised.

## What the alignment says

**States** (179 here, 211 in No Mercy): 105 entries are paired as functions, 40 by alignment
only, 34 line up with nothing (28 handlers have no name beyond their number).

- The first part of the table keeps No Mercy's numbers (0x01 to 0x15, and 0x18 is still 0x18).
  Further on this game's numbers are higher than No Mercy's: by 3 around 0x31, by 9 from 0x64 to
  0x8F, then closer again (0x98 is No Mercy's 0x96, 0xA8 its 0xA4). So this game has states in
  the middle of the table that No Mercy dropped or merged, as well as lacking No Mercy's new ones.
- 66 No Mercy states have no entry here. Most are whole features: every ladder state (0xAA to
  0xBD), the guest referee (0xA6 to 0xA9), dragging (0xD0, 0xD1), the big-weapon and object states
  (0x8A to 0x91), tables and steps (0x0F), and most of the cage states (0xC1 to 0xCF).
- The last few entries (0xAC, 0xAD, 0xAF) line up with No Mercy cage and raised-floor states by
  alignment only. This game is not known to have those, so read them as "some strike / yank
  handler", not as cage states.
- States 0x00, 0x0D / 0x0F and 0x1E lined up with nothing but are No Mercy's states of the same
  number: read from the code since (rows marked "read from code", from `../provenance/handlers_read.toml`).
- States 0x5A and 0x5B are the standing strike exchange out of a grapple, and 0x5C to 0x61 are
  strikes on a downed opponent. No Mercy has neither.
- Four handlers were paired as functions with a No Mercy handler that the table order does not
  agree with; their descriptions in `states.toml` say so. Either the function match is wrong or
  the state moved.

**AI modes** (136 here, 145 in No Mercy): 23 entries paired as functions, 57 by alignment only,
56 with nothing (34 handlers without a name). This side is weak: common No Mercy modes such as 2
(grapple approach) and 24 (grapple) found no partner, so many of the unnamed modes here are
probably those, changed enough to score low. Mode 2 here is an example: it sits between modes 1
and 3, which line up with No Mercy's 1 and 3, and got no partner. The numbers match No Mercy's up
to mode 7 and run 3 ahead by mode 16, about 10 ahead from mode 60 on.
Twelve of the unplaced mode functions have been read since (rows marked "read from code"): mode 2
and the grapple and pick-up modes are No Mercy's, modes 9 to 11 are extra pin variants (the 3 the
numbers run ahead by), and modes 30 and 31 drive the grapple strike exchange. Modes 116 and 117
(read 2026-11-27) drive the strikes on a downed opponent.

Handler names are `state_XX_<No Mercy handler's suffix>` / `ai_mode_N_<suffix>`, numbered by the
first entry here that uses the handler. The third column gives No Mercy's number and its enum name.

## States

| State | Handler | No Mercy | Basis |
|---|---|---|---|
| 0x00 | `state_00_pre_bell` | 0x00 PreBell | read from code (likely) |
| 0x01 | `state_01_stand` | 0x01 Standing | functions paired (likely) |
| 0x02 | `state_02_apron_corner_walk` | 0x02 ApronCornerWalk | alignment, 1.42 |
| 0x03 | `state_03_run` | 0x03 Running | functions paired (likely) |
| 0x04 | `state_04_run_rebound` | 0x04 RunningRopeRebound | functions paired (likely) |
| 0x05 | `state_05_runner_bump` | 0x05 RunnerBump | functions paired (likely) |
| 0x06 | `state_06_run_r_move` | 0x06 RunningRButtonMove | functions paired (likely) |
| 0x07 | `state_07_running_shoulder_block` | 0x07 RunningShoulderBlock | functions paired (likely) |
| 0x08 | `state_08_run_weapon_strike` | 0x08 RunningWeaponStrike | alignment, 1.11 |
| 0x09 | `state_09_apron_dodge` | 0x09 ApronDodge | functions paired (likely) |
| 0x0A | `state_0A_turnbuckle_perch` | 0x0A TurnbucklePerch | functions paired (likely) |
| 0x0B | `state_0B_whip_attacker` | 0x0B IrishWhipAttacker | alignment, 1.02 |
| 0x0C | `state_0C_whip_runner` | 0x0C IrishWhipRunner | alignment, 1.02 |
| 0x0D | `state_0D_shove` | 0x0D ShoveAtWallAttacker | read from code (likely) |
| 0x0E | `state_0E_shoved` | 0x0E ShoveAtWallDefender | functions paired (likely) |
| 0x0F | `state_0D_shove` | 0x0F PutOntoRingOrTableAttacker | read from code (likely) |
| 0x10 | `state_0E_shoved` | 0x10 PutOntoRingOrTableDefender | functions paired (likely) |
| 0x11 | `state_11_apron_lockup_c_down` | 0x11 RopesLockupPushFromRingAttacker | functions paired (likely) |
| 0x12 | `state_12_apron_lockup_pushed` | 0x12 RopesLockupPushFromRingDefender | functions paired (likely) |
| 0x13 | `state_11_apron_lockup_c_down` | 0x13 RopesLockupPushFromApronAttacker | functions paired (likely) |
| 0x14 | `state_12_apron_lockup_pushed` | 0x14 RopesLockupPushFromApronDefender | functions paired (likely) |
| 0x15 | `state_15_run_into_wall` | 0x15 RunIntoWall | alignment, 1.15 |
| 0x16 | `state_15_run_into_wall` |  |  |
| 0x17 | `state_17_run_knockout_fall` | 0x16 RunKnockoutFall | alignment, 1.54 |
| 0x18 | `state_18_corner_slump` | 0x18 SlumpedInCorner | functions paired (likely) |
| 0x19 | `state_19_run_stop_turn` | 0x19 TurningInCorner | functions paired (likely) |
| 0x1A | `state_1A_corner_rebound_strike` | 0x1A CornerReboundStrike | functions paired (likely) |
| 0x1B | `state_1B_taunt` | 0x1B Taunt | functions paired (likely) |
| 0x1C | `state_1C_corner_taunt` | 0x1C CornerTaunt | alignment, 1.30 |
| 0x1D | `state_1D_l_vs_runner` |  |  |
| 0x1E | `state_1E_run_hop_over` | 0x1E RunnerHopOver | read from code (likely) |
| 0x1F | `state_1F_apron_strike` | 0x1F ApronStrikeIntoRing | functions paired (likely) |
| 0x20 | `state_1F_apron_strike` | 0x20 ApronStrikeDownToFloor | functions paired (likely) |
| 0x21 | `state_1F_apron_strike` | 0x21 ApronStrikeAlongApron | functions paired (likely) |
| 0x22 | `state_22_strike` | 0x22 Strike | functions paired (likely) |
| 0x23 | `state_23_strong_strike` | 0x23 StrongStrike | functions paired (likely) |
| 0x24 | `state_24` | 0x24 StrikeAtRunner | functions paired (likely) |
| 0x25 | `state_25_getup_attack` | 0x25 GetUpAttack | functions paired (likely) |
| 0x26 | `state_26_weapon_swing` | 0x26 WeaponSwingLight | alignment, 1.09 |
| 0x27 | `state_26_weapon_swing` | 0x27 WeaponSwingHard | alignment, 1.09 |
| 0x28 | `state_28_weapon_ground_attack` | 0x28 WeaponGroundAttack | alignment, 1.21 |
| 0x29 | `state_29_break_up` | 0x29 BreakUpPinOrHold | functions paired (guess) |
| 0x2A | `state_29_break_up` | 0x2A RunningBreakUpPinOrHold | functions paired (guess) |
| 0x2B | `state_2B` | 0x2B StrikeAtOpponentSlumpedInCorner | functions paired (likely) |
| 0x2C | `state_2C_strike_held_upside_down` | 0x2C StrikeAtOpponentHeldUpsideDown | functions paired (likely) |
| 0x2D | `state_2D_floor_strike_at_apron` |  |  |
| 0x2E | `state_2D_floor_strike_at_apron` |  |  |
| 0x2F | `state_2D_floor_strike_at_apron` |  |  |
| 0x30 | `state_30_knocked_down` | 0x2D KnockedDown | functions paired (likely) |
| 0x31 | `state_31_tko_check` | 0x2E TechnicalKnockoutStagger | alignment, 1.22 |
| 0x32 | `state_32_bleeding` |  |  |
| 0x33 | `state_33_settle` | 0x30 SettleAfterAnimation | functions paired (likely) |
| 0x34 | `state_34_down` | 0x31 LyingDown | functions paired (likely) |
| 0x35 | `state_35_dazed` | 0x32 Dazed | functions paired (likely) |
| 0x36 | `state_36_off_balance` | 0x33 OffBalance | functions paired (likely) |
| 0x37 | `state_37_held_upside_down` | 0x34 HeldUpsideDown | functions paired (likely) |
| 0x38 | `state_38_knocked_back` | 0x35 KnockedBack | alignment, 1.10 |
| 0x39 | `state_39_flip_downed_opponent_attacker` | 0x36 FlipDownedOpponentAttacker | functions paired (likely) |
| 0x3A | `state_3A_flipped` | 0x37 FlipDownedOpponentDefender | functions paired (likely) |
| 0x3B | `state_3B_pickup_attacker` | 0x38 PickUpDownedOpponentAttacker | functions paired (likely) |
| 0x3C | `state_3C_pickup_defender` | 0x39 PickUpDownedOpponentDefender | functions paired (likely) |
| 0x3D | `state_3D_pull_down` | 0x3A CornerPullDownAttacker | alignment, 1.50 |
| 0x3E | `state_3E_pair_receiver` | 0x3B CornerPullDownDefender | functions paired (likely) |
| 0x3F | `state_3F_corner_turn_round` | 0x3C CornerTurnRoundAttacker | alignment, 1.50 |
| 0x40 | `state_3E_pair_receiver` | 0x3D CornerTurnRoundDefender | functions paired (likely) |
| 0x41 | `state_41_corner_hang_flip` | 0x3E LockupCornerHangFlipAttacker | alignment, 1.50 |
| 0x42 | `state_42_corner_reversal` | 0x3F LockupCornerHangFlipDefender | functions paired (likely) |
| 0x43 | `state_43_yank_down` | 0x40 YankDownAttacker | alignment, 1.50 |
| 0x44 | `state_3E_pair_receiver` | 0x41 YankDownDefender | functions paired (likely) |
| 0x45 | `state_45_cover_from_standing` | 0x42 CoverFromStanding | functions paired (likely) |
| 0x46 | `state_46_pin_start` | 0x43 PinStartDefender | functions paired (likely) |
| 0x47 | `state_47_pin_attacker` | 0x44 PinAttacker | functions paired (likely) |
| 0x48 | `state_48_pin_defender` | 0x45 PinDefender | functions paired (likely) |
| 0x49 | `state_49_ground_grapple_approach` | 0x46 GroundGrappleAttacker | functions paired (likely) |
| 0x4A | `state_4A_ground_grappled` | 0x47 GroundGrappleDefender | functions paired (likely) |
| 0x4B | `state_4B_hold` | 0x48 GroundHoldAttacker | functions paired (likely) |
| 0x4C | `state_4C_held` | 0x49 GroundHoldDefender | functions paired (likely) |
| 0x4D | `state_47_pin_attacker` | 0x4A PinFromMoveAttacker | functions paired (likely) |
| 0x4E | `state_48_pin_defender` | 0x4B PinFromMoveDefender | functions paired (likely) |
| 0x4F | `state_4F_block` | 0x4C Blocking | functions paired (likely) |
| 0x50 | `state_50_block_hit` | 0x4D BlockHit | alignment, 1.05 |
| 0x51 | `state_51_crouch_after_get_up` | 0x4E CrouchAfterGetUp | functions paired (guess) |
| 0x52 | `state_52_get_up` | 0x4F GetUp | functions paired (likely) |
| 0x53 | `state_53_grapple_attempt` | 0x50 GrappleAttempt | functions paired (likely) |
| 0x54 | `state_54_grapple_attacker` | 0x51 LockupAttacker | functions paired (likely) |
| 0x55 | `state_55_grapple_defender` | 0x52 LockupDefender | functions paired (likely) |
| 0x56 | `state_56_lockup_struggle_attacker` |  |  |
| 0x57 | `state_57_lockup_struggle_defender` |  |  |
| 0x58 | `state_58_move_attacker` | 0x55 MoveAttacker | functions paired (likely) |
| 0x59 | `state_59_move_defender` | 0x56 MoveDefender | functions paired (likely) |
| 0x5A | `state_5A_grapple_strikes_attacker` |  | read from code (likely) |
| 0x5B | `state_5B_grapple_strikes_defender` |  | read from code (likely) |
| 0x5C | `state_5C_ground_strikes_start_attacker` |  | read from code (guess) |
| 0x5D | `state_5D_ground_strikes_start_defender` |  | read from code (guess) |
| 0x5E | `state_5E_ground_strikes_approach_attacker` |  | read from code (guess) |
| 0x5F | `state_5F_ground_strikes_approach_defender` |  | read from code (guess) |
| 0x60 | `state_60_ground_strikes_attacker` |  | read from code (likely) |
| 0x61 | `state_61_ground_strikes_defender` |  | read from code (likely) |
| 0x62 | `state_62_move_walk_attacker` | 0x59 MoveFollowUpWalkAttacker | functions paired (likely) |
| 0x63 | `state_63_move_follow_up_defender` | 0x5A MoveFollowUpDefender | functions paired (likely) |
| 0x64 | `state_64_counter_runner` | 0x5B CatchRunnerAttacker | alignment, 2.30 |
| 0x65 | `state_65_runner_countered` | 0x5C CatchRunnerDefender | functions paired (likely) |
| 0x66 | `state_66_chain_move` | 0x5D ChainMoveAttacker | alignment, 2.31 |
| 0x67 | `state_67_chain_move_defender` | 0x5E ChainMoveDefender | functions paired (likely) |
| 0x68 | `state_68_carry_move` | 0x5F CarryMoveAttacker | functions paired (likely) |
| 0x69 | `state_69_carry_move_defender` | 0x60 CarryMoveDefender | functions paired (likely) |
| 0x6A | `state_28_weapon_ground_attack` | 0x61 BareHandedGroundAttack | alignment, 1.21 |
| 0x6B | `state_28_weapon_ground_attack` | 0x62 RunningGroundAttack | alignment, 1.21 |
| 0x6C | `state_6C_hit_while_down` | 0x63 HitWhileDown | functions paired (likely) |
| 0x6D | `state_6D_counter_strike` | 0x64 StrikeCounterAttacker | functions paired (guess) |
| 0x6E | `state_6E_strike_countered` | 0x65 StrikeCounterDefender | functions paired (likely) |
| 0x6F | `state_6F_counter_b` | 0x66 WeaponTakeAwayAttacker | alignment, 1.23 |
| 0x70 | `state_70_counter_b_taken` | 0x67 WeaponTakeAwayDefender | alignment, 1.30 |
| 0x71 | `state_71_dive_dodge` | 0x68 DiveDodge | functions paired (likely) |
| 0x72 | `state_72_catch_holder` | 0x69 CaughtLegHolder | functions paired (likely) |
| 0x73 | `state_73_catch_held` | 0x6A CaughtLegHeld | functions paired (likely) |
| 0x74 | `state_74_grapple_evade` | 0x6B GrappleEvade | alignment, 1.42 |
| 0x75 | `state_75_grapple_deflect` |  |  |
| 0x76 | `state_76_grapple_deflected` | 0x6D GrappleDeflectDefender | functions paired (likely) |
| 0x77 | `state_77_drop_down` | 0x6E DropDown | functions paired (likely) |
| 0x78 | `state_78_climb_onto` | 0x6F ClimbOnto | functions paired (likely) |
| 0x79 | `state_79_over_ropes` | 0x70 KnockedOverTopRope | functions paired (likely) |
| 0x7A | `state_7A_running_target_move` | 0x71 RunningMoveOffTheSide | alignment, 1.05 |
| 0x7B | `state_7B_rope_taunt` | 0x72 RopeTaunt | alignment, 1.16 |
| 0x7C | `state_7C_ropes_aerial` | 0x73 RopesAerial | alignment, 1.01 |
| 0x7D | `state_7C_ropes_aerial` | 0x74 AerialAttackAtDownedOpponent | alignment, 1.01 |
| 0x7E | `state_7E_apron_dive` | 0x75 ApronDiveMove271 | alignment, 1.01 |
| 0x7F | `state_7E_apron_dive` | 0x76 ApronDiveMove272 | alignment, 1.01 |
| 0x80 | `state_80_apron_to_ring_move` |  |  |
| 0x81 | `state_81_running_move` | 0x78 RunningFlyingMove | alignment, 0.94 |
| 0x82 | `state_82_dive` | 0x79 TurnbuckleDiveMoves256And257 | functions paired (likely) |
| 0x83 | `state_82_dive` | 0x7A TurnbuckleDiveMoves263And264 | functions paired (likely) |
| 0x84 | `state_82_dive` | 0x7B TurnbuckleDiveMoves261And262 | functions paired (likely) |
| 0x85 | `state_82_dive` | 0x7C TurnbuckleDiveMove279 | functions paired (likely) |
| 0x86 | `state_82_dive` | 0x7D TurnbuckleDiveMove280 | functions paired (likely) |
| 0x87 | `state_87_walk_to_climb` | 0x7E WalkToClimb | functions paired (likely) |
| 0x88 | `state_88_rear_hold` | 0x7F RearHoldAttacker | functions paired (likely) |
| 0x89 | `state_89_carried_escape` |  |  |
| 0x8A | `state_8A_carry` | 0x81 CarryAttacker | functions paired (likely) |
| 0x8B | `state_8B_carried` | 0x82 CarryDefender | functions paired (likely) |
| 0x8C | `state_8C_double_team_a` | 0x83 DoubleTeamFirstAttacker | functions paired (guess) |
| 0x8D | `state_8D_double_team_b` | 0x84 DoubleTeamPartner | functions paired (likely) |
| 0x8E | `state_8E_double_team_victim` | 0x85 DoubleTeamVictim | functions paired (likely) |
| 0x8F | `state_8F_floor_grapple_attacker` | 0x86 GrappleFromFloorAttacker | alignment, 1.47 |
| 0x90 | `state_90_pulled_from_above` | 0x87 GrappleFromFloorDefender | alignment, 1.30 |
| 0x91 | `state_91_catch_flyer` | 0x88 CatchFlyerAttacker | functions paired (likely) |
| 0x92 | `state_92_caught_flying` | 0x89 CatchFlyerDefender | functions paired (likely) |
| 0x93 | `state_93_crowd_weapon_grab` |  |  |
| 0x94 | `state_94_illegal_return` | 0x92 IllegalManReturn | functions paired (guess) |
| 0x95 | `state_95_tag_received` | 0x93 TagReceived | functions paired (likely) |
| 0x96 | `state_96_tag_out` |  |  |
| 0x97 | `state_97_apron_partner` | 0x95 ApronPartnerWaiting | functions paired (guess) |
| 0x98 | `state_98_leave_after_fall` | 0x96 LeaveAfterFall | alignment, 1.66 |
| 0x99 | `state_99_spin_dazed` | 0x97 SpinDazedOpponentAttacker | functions paired (likely) |
| 0x9A | `state_9A_spun` | 0x98 SpinDazedOpponentDefender | functions paired (likely) |
| 0x9B | `state_9B_roll` | 0x99 RollToRingSide | functions paired (likely) |
| 0x9C | `state_9C_climb` | 0x9A RunOffEdge | functions paired (likely) |
| 0x9D | `state_9C_climb` | 0x9B RunOntoRaisedPlace | functions paired (likely) |
| 0x9E | `state_9E_floor_to_apron_grapple` | 0x9C GrappleFromFloorToApronAttacker | functions paired (likely) |
| 0x9F | `state_9F_floor_to_apron_grappled` | 0x9D GrappleFromFloorToApronDefender | alignment, 1.83 |
| 0xA0 | `state_A0_leapfrog` | 0x9E LeapOverDownedOpponent | functions paired (likely) |
| 0xA1 | `state_A1_run_dodge` | 0x9F RunningLeapOverDownedOpponent | functions paired (likely) |
| 0xA2 | `state_A2_running_grapple_attacker` | 0xA0 RunningGrappleAttacker | functions paired (likely) |
| 0xA3 | `state_A3_running_grapple_defender` | 0xA1 RunningGrappleDefender | functions paired (likely) |
| 0xA4 | `state_A4_running_corner_grapple_attacker` |  |  |
| 0xA5 | `state_A5_running_corner_grapple_defender` |  |  |
| 0xA6 | `state_A6_do_nothing` |  |  |
| 0xA7 | `state_A7_run_in` | 0xA3 RunIn | alignment, 1.11 |
| 0xA8 | `state_A8_illegal_leave` | 0xA4 IllegalManLeave | alignment, 1.66 |
| 0xA9 | `state_A9_run_to_side` | 0xA5 RunToSidePoint | functions paired (likely) |
| 0xAA | `state_AA_place_40_to_apron` |  |  |
| 0xAB | `state_AB_apron_to_place_40` |  |  |
| 0xAC | `state_AC_strike_raised_at_floor` | 0xBF StrikeFromRaisedPlaceAtFloor | alignment, 1.40 |
| 0xAD | `state_AC_strike_raised_at_floor` | 0xC9 StrikeAtOpponentOnCageWall | alignment, 1.31 |
| 0xAE | `state_7E_apron_dive` |  |  |
| 0xAF | `state_AF_grapple_across_ropes` | 0xCD CageYankAttacker | alignment, 1.13 |
| 0xB0 | `state_B0_place_40_grapple_defender` |  |  |
| 0xB1 | `state_B1_against_side_ropes` |  |  |
| 0xB2 | `state_B2_test_pose` | 0xD2 UnusedTestPose | functions paired (likely) |

## AI modes

| Mode | Handler | No Mercy | Basis |
|---|---|---|---|
| 0 | `ai_mode_0_think` | 0 Think | functions paired (likely) |
| 1 | `ai_mode_1_engage` | 1 EngageNearbyOpponent | alignment, 1.18 |
| 2 | `ai_mode_2_grapple_approach` | 2 GrappleApproach | read from code (likely) |
| 3 | `ai_mode_3_run_in_and_counter` | 3 RunInAndCounter | alignment, 1.42 |
| 4 | `ai_mode_4_line_up_and_run_in` | 4 LineUpAndRunIn | alignment, 1.24 |
| 5 | `ai_mode_4_line_up_and_run_in` | 5 LineUpAndRunInAlternate | alignment, 1.24 |
| 6 | `ai_mode_6_strike` | 6 Strike | functions paired (likely) |
| 7 | `ai_mode_7_hold_r` | 7 ShortBlockHold | alignment, 1.19 |
| 8 | `ai_mode_8_go_pin` | 8 GoPinDownedOpponent | read from code (likely) |
| 9 | `ai_mode_8_go_pin` | 8 GoPinDownedOpponent | read from code (likely) |
| 10 | `ai_mode_8_go_pin` | 8 GoPinDownedOpponent | read from code (likely) |
| 11 | `ai_mode_8_go_pin` | 8 GoPinDownedOpponent | read from code (likely) |
| 12 | `ai_mode_12_strike_follow` | 9 StrikeThenFollowUp | functions paired (likely) |
| 13 | `ai_mode_13_run_and_strike` | 10 RunAndStrike | functions paired (guess) |
| 14 | `ai_mode_14_side_step_and_run` | 11 SideStepAndRun | functions paired (guess) |
| 15 | `ai_mode_14_side_step_and_run` | 12 SideStepAndRunAlternate | functions paired (guess) |
| 16 | `ai_mode_16_line_up_and_run_in_strike` | 13 LineUpAndRunInWithStrike | alignment, 1.46 |
| 17 | `ai_mode_16_line_up_and_run_in_strike` | 14 LineUpAndRunInWithStrikeAlternate | alignment, 1.46 |
| 18 | `ai_mode_18_after_whip` | 15 AfterWhipDecision | functions paired (likely) |
| 19 | `ai_mode_19_meet_runner` | 16 CatchRunnerVariant1 | functions paired (likely) |
| 20 | `ai_mode_19_meet_runner` | 17 CatchRunnerVariant2 | functions paired (likely) |
| 21 | `ai_mode_19_meet_runner` | 18 CatchRunnerVariant3 | functions paired (likely) |
| 22 | `ai_mode_22_pick_up` | 19 WalkToDownedOpponentAndPickUp | read from code (likely) |
| 23 | `ai_mode_23_pickup` | 20 PickUpDownedOpponent | read from code (likely) |
| 24 | `ai_mode_24_counter_l` | 21 PressLButton | alignment, 1.13 |
| 25 | `ai_mode_25_strike` | 22 StrikeDownedOpponent | read from code (likely) |
| 26 | `ai_mode_26_grapple` | 23 GrappleUnlessPickUpMove | read from code (likely) |
| 27 | `ai_mode_26_grapple` | 24 Grapple | read from code (likely) |
| 28 | `ai_mode_28_lockup_choose` | 25 LockupChooseAction | functions paired (guess) |
| 29 | `ai_mode_29_lockup_press_move` | 26 LockupPressMove | alignment, 1.58 |
| 30 | `ai_mode_30_grapple_strikes` |  | read from code (guess) |
| 31 | `ai_mode_31_grapple_strikes_defend` |  | read from code (guess) |
| 32 | `ai_mode_32_grappled_struggle` | 29 StruggleWhileHeldInLockup | alignment, 1.44 |
| 33 | `ai_mode_33_whip_reverse` | 30 ReverseWhip | functions paired (likely) |
| 34 | `ai_mode_34_ground_hold` | 31 GroundHold | functions paired (likely) |
| 35 | `ai_mode_35_wait` | 32 WaitAndWatch | alignment, 1.17 |
| 36 | `ai_mode_36_apron` | 33 HeadForRing | functions paired (guess) |
| 37 | `ai_mode_36_apron` | 34 HeadForRingAlternate | functions paired (guess) |
| 38 | `ai_mode_36_apron` |  |  |
| 39 | `ai_mode_36_apron` |  |  |
| 40 | `ai_mode_36_apron` |  |  |
| 41 | `ai_mode_36_apron` |  |  |
| 42 | `ai_mode_42_drop_off_apron` | 35 DropOffApron | alignment, 1.36 |
| 43 | `ai_mode_43_leave_ring` | 36 LeaveRingThroughRopes | read from code (guess) |
| 44 | `ai_mode_43_leave_ring` | 36 LeaveRingThroughRopes | read from code (guess) |
| 45 | `ai_mode_43_leave_ring` | 36 LeaveRingThroughRopes | read from code (guess) |
| 46 | `ai_mode_46_walk` | 37 DiveAtOpponentOnFloor | alignment, 0.99 |
| 47 | `ai_mode_46_walk` |  |  |
| 48 | `ai_mode_48_taunt_unless_special` |  |  |
| 49 | `ai_mode_49_walk_to_opponent` |  |  |
| 50 | `ai_mode_50_run` |  |  |
| 51 | `ai_mode_51_approach` | 41 WalkTowardOpponent | functions paired (guess) |
| 52 | `ai_mode_52_evade_grapple` | 42 GrappleEvade | alignment, 1.14 |
| 53 | `ai_mode_53_wait_then_grapple` |  |  |
| 54 | `ai_mode_54_run_away` | 44 RunAwayFromOpponent | alignment, 1.21 |
| 55 | `ai_mode_55_back_off` | 45 BackAway | alignment, 1.33 |
| 56 | `ai_mode_56_hold_block` |  |  |
| 57 | `ai_mode_57_block_dive` | 47 BlockDive | alignment, 1.17 |
| 58 | `ai_mode_58_approach_downed` | 48 WalkToDownedOpponent | functions paired (likely) |
| 59 | `ai_mode_59_taunt` | 49 Taunt | alignment, 1.17 |
| 60 | `ai_mode_59_taunt` | 50 TauntForFinisherMode | alignment, 1.17 |
| 61 | `ai_mode_61_running_strike` | 51 RunThenMove | alignment, 1.46 |
| 62 | `ai_mode_62_c_left` |  |  |
| 63 | `ai_mode_63_react_dazed` | 53 StruggleWhileDazed | functions paired (likely) |
| 64 | `ai_mode_64_get_up` | 54 GetUp | alignment, 1.10 |
| 65 | `ai_mode_65_wait_long` |  |  |
| 66 | `ai_mode_66_dodge_dive` |  |  |
| 67 | `ai_mode_67_move_to_corner` |  |  |
| 68 | `ai_mode_67_move_to_corner` |  |  |
| 69 | `ai_mode_69_strike_facing` | 59 StrikeOncomingRunner | functions paired (likely) |
| 70 | `ai_mode_70_walk_zone` | 60 WalkRandomlyByZone | alignment, 1.44 |
| 71 | `ai_mode_71_walk_to_partner` | 61 WalkToPartnerAndTag | alignment, 1.15 |
| 72 | `ai_mode_72_go_outside` | 62 GoOutsideToOpponent | alignment, 1.09 |
| 73 | `ai_mode_73_walk_to_edge_and_dive` | 63 WalkToEdgeAndDive | alignment, 1.16 |
| 74 | `ai_mode_73_walk_to_edge_and_dive` | 64 WalkToEdgeAndDiveAlternate | alignment, 1.16 |
| 75 | `ai_mode_75_run_to_corner_and_climb` | 65 RunToCornerAndClimb | alignment, 1.44 |
| 76 | `ai_mode_75_run_to_corner_and_climb` | 66 RunToCornerAndClimbAlternate | alignment, 1.44 |
| 77 | `ai_mode_77_vs_carried` | 67 RunAtCarriedOpponent | functions paired (likely) |
| 78 | `ai_mode_78_run` | 68 RunInDirection | alignment, 0.93 |
| 79 | `ai_mode_79_kick_catch` | 69 HoldCaughtKick | alignment, 1.44 |
| 80 | `ai_mode_80_leg_caught` | 70 BreakOutOfCaughtKick | alignment, 1.38 |
| 81 | `ai_mode_81_walk_down` |  |  |
| 82 | `ai_mode_82_walk_to_team_corner` | 72 WalkToTeamCorner | alignment, 1.04 |
| 83 | `ai_mode_83_c_left_at_downed_opponent` | 73 CLeftAtDownedOpponentVariant1 | read from code (likely) |
| 84 | `ai_mode_83_c_left_at_downed_opponent` | 74 CLeftAtDownedOpponentVariant2 | read from code (likely) |
| 85 | `ai_mode_83_c_left_at_downed_opponent` | 75 CLeftAtDownedOpponentVariant3 | read from code (likely) |
| 86 | `ai_mode_83_c_left_at_downed_opponent` | 76 CLeftAtDownedOpponentVariant4 | read from code (likely) |
| 87 | `ai_mode_87_c_left_or_strike_at_downed_opponent` | 77 CLeftOrStrikeAtDownedOpponentVariant1 | read from code (guess) |
| 88 | `ai_mode_87_c_left_or_strike_at_downed_opponent` | 78 CLeftOrStrikeAtDownedOpponentVariant2 | read from code (guess) |
| 89 | `ai_mode_87_c_left_or_strike_at_downed_opponent` | 79 CLeftOrStrikeAtDownedOpponentVariant3 | read from code (guess) |
| 90 | `ai_mode_87_c_left_or_strike_at_downed_opponent` | 80 CLeftOrStrikeAtDownedOpponentVariant4 | read from code (guess) |
| 91 | `ai_mode_87_c_left_or_strike_at_downed_opponent` | 81 CLeftOrStrikeAtDownedOpponentVariant5 | read from code (guess) |
| 92 | `ai_mode_92_approach_downed_opponent_and_act` | 82 ApproachDownedOpponentAndActVariant1 | alignment, 1.19 |
| 93 | `ai_mode_92_approach_downed_opponent_and_act` | 83 ApproachDownedOpponentAndActVariant2 | alignment, 1.19 |
| 94 | `ai_mode_92_approach_downed_opponent_and_act` | 84 ApproachDownedOpponentAndActVariant3 | alignment, 1.19 |
| 95 | `ai_mode_92_approach_downed_opponent_and_act` | 85 ApproachDownedOpponentAndActVariant4 | alignment, 1.19 |
| 96 | `ai_mode_96_circle_then_block` | 86 CircleThenBlock | functions paired (likely) |
| 97 | `ai_mode_97_walk_to_opponent_zone_axis` |  |  |
| 98 | `ai_mode_97_walk_to_opponent_zone_axis` |  |  |
| 99 | `ai_mode_99_run_attack` |  |  |
| 100 | `ai_mode_100_vs_lying` | 89 LineUpOnLyingOpponent | alignment, 1.48 |
| 101 | `ai_mode_101_run_to` | 90 PickTargetAndRun | alignment, 1.37 |
| 102 | `ai_mode_102_walk_to` | 91 RopesAerialAtDownedOpponent | functions paired (likely) |
| 103 | `ai_mode_103_go_to_corner` |  |  |
| 104 | `ai_mode_104_finisher_taunt_then_grapple` |  |  |
| 105 | `ai_mode_105_corner_set_up` |  |  |
| 106 | `ai_mode_106_vs_runner_reply` | 95 ReplyToRunner | alignment, 1.06 |
| 107 | `ai_mode_107_approach_downed_opponent_by_angle` | 96 ApproachDownedOpponentByAngleVariant1 | alignment, 1.17 |
| 108 | `ai_mode_107_approach_downed_opponent_by_angle` | 97 ApproachDownedOpponentByAngleVariant2 | alignment, 1.17 |
| 109 | `ai_mode_107_approach_downed_opponent_by_angle` | 98 ApproachDownedOpponentByAngleVariant3 | alignment, 1.17 |
| 110 | `ai_mode_107_approach_downed_opponent_by_angle` | 99 ApproachDownedOpponentByAngleVariant4 | alignment, 1.17 |
| 111 | `ai_mode_111_spin_dazed_opponent` |  |  |
| 112 | `ai_mode_112_fetch_crowd_weapon` | 101 FetchCrowdWeapon | alignment, 1.23 |
| 113 | `ai_mode_113_lockup_direction` | 102 LockupDirectionMove | alignment, 0.93 |
| 114 | `ai_mode_114_walk_around` | 103 LockupWalkToRing | alignment, 0.96 |
| 115 | `ai_mode_115_circle` | 104 CircleBriefly | functions paired (guess) |
| 116 | `ai_mode_116_ground_strikes` |  | read from code (likely) |
| 117 | `ai_mode_117_ground_strikes_defend` |  | read from code (likely) |
| 118 | `ai_mode_118_running` | 105 RunWithMoveVariant1 | alignment, 1.03 |
| 119 | `ai_mode_118_running` | 106 RunWithMoveVariant2 | alignment, 1.03 |
| 120 | `ai_mode_118_running` | 107 RunWithMoveVariant3 | alignment, 1.03 |
| 121 | `ai_mode_118_running` | 108 RunWithMoveVariant4 | alignment, 1.03 |
| 122 | `ai_mode_118_running` | 109 RunWithAButtonMove | alignment, 1.03 |
| 123 | `ai_mode_123_c_left_turn` | 110 CLeftTurningAway | alignment, 1.14 |
| 124 | `ai_mode_124_lockup_rear_hold` | 111 LockupRearHold | read from code (guess) |
| 125 | `ai_mode_124_lockup_rear_hold` | 112 LockupCarry | read from code (guess) |
| 126 | `ai_mode_126_special_move` |  |  |
| 127 | `ai_mode_127_l_vs_runner` | 114 LButtonAgainstRunner | alignment, 1.13 |
| 128 | `ai_mode_128_timed_follow_up_strike` |  |  |
| 129 | `ai_mode_129_run_ropes` | 116 RunOffRopes | alignment, 1.15 |
| 130 | `ai_mode_130_lockup_react` | 117 LockupReact | alignment, 1.33 |
| 131 | `ai_mode_131_apron_walk_to_tag` | 118 ApronWalkToTag | alignment, 0.92 |
| 132 | `ai_mode_132_stop_run` |  |  |
| 133 | `ai_mode_133_go_to_place_40` |  |  |
| 134 | `ai_mode_134_walk_down_from_place_40` |  |  |
| 135 | `ai_mode_135_lockup` | 120 Lockup | alignment, 1.14 |
