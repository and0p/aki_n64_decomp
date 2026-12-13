# World Tour states and AI modes beside Revenge's

Generated 2026-12-10 from `tools/sym/align_tables.py --src revenge --dst wcw --paired --floor 0.6` (the order-keeping
line-up of the two handler tables, each World Tour handler named by the Revenge function it is paired with; files in
`_tools/wt_carry/align_*.tsv`). **Unchecked**: `paired` means the two handlers were already paired (by the earlier
World Tour -> Revenge match, read back, or the matchers), `similarity` that only the alignment puts them together.
The enum names (`symbols/wcw/state_enum.toml`, `ai_mode_enum.toml`) are Revenge's for every lined-up entry.
Blind check at floor 0.6 (shared names hidden): 99 of 109 paired states land on their partner (4 wrong, 6 not
lined up), 34 of 46 modes (none wrong).

The Name column was updated on 2026-12-11 to the names checked against World Tour's code (the enum TOMLs);
the Revenge and Basis columns are still the 2026-12-10 line-up, so a row whose Revenge pair was wrong keeps it.

## States

| World Tour | Handler | Name | Revenge | Basis |
|---|---|---|---|---|
| 0x00 | `state_00_intro` | PreBell |  |  |
| 0x01 | `state_01_stand` | Standing | 0x01 Standing | paired |
| 0x02 | `state_02_apron_turn` | ApronCornerWalk | 0x02 ApronCornerWalk | paired |
| 0x03 | `state_03_run` | Running | 0x03 Running | paired |
| 0x04 | `state_04` | RunningRopeRebound | 0x04 RunningRopeRebound | paired |
| 0x05 | `state_05` | HitByRunner | 0x05 HitByRunner | paired |
| 0x06 | `state_06` | RunningRButtonMove | 0x06 RunningRButtonMove | paired |
| 0x07 | `state_07_running_attack` | RunningShoulderBlock | 0x07 RunningShoulderBlock | paired |
| 0x08 | `state_08` | ApronDodge | 0x09 ApronDodge | paired |
| 0x09 | `state_09_turnbuckle` | TurnbucklePerch | 0x0A TurnbucklePerch | paired |
| 0x0A | `state_0A_whip_attacker` | IrishWhipAttacker | 0x0B IrishWhipAttacker | paired |
| 0x0B | `state_0B_whip_runner` | IrishWhipRunner | 0x0C IrishWhipRunner | paired |
| 0x0C | `state_0C_whip_ctx_attacker` | RopesLockupPushFromRingAttacker | 0x0D RopesLockupPushFromRingAttacker | paired |
| 0x0D | `state_0D_whip_ctx_runner` | RopesLockupPushFromRingDefender | 0x0E RopesLockupPushFromRingDefender | paired |
| 0x0E | `state_0E_whip_ctx_attacker` | RopesLockupPushFromApronAttacker | 0x0F RopesLockupPushFromApronAttacker | paired |
| 0x0F | `state_0F_whip_ctx_runner` | RopesLockupPushFromApronDefender | 0x10 RopesLockupPushFromApronDefender | paired |
| 0x10 | `state_10_crash` | RunIntoCorner | 0x11 RunIntoCorner | paired |
| 0x11 | `state_10_crash` | RunIntoBarrier | 0x12 RunIntoBarrier | paired |
| 0x12 | `state_12_post_crash_floor` | RunKnockoutFall | 0x13 RunKnockoutFall | similarity 0.66 |
| 0x13 | `state_13_corner_slump` | SlumpedInCorner | 0x14 SlumpedInCorner | paired |
| 0x14 | `state_14` | TurningInCorner | 0x15 TurningInCorner | paired |
| 0x15 | `state_15` | CornerReboundStrike | 0x16 CornerReboundStrike | paired |
| 0x16 | `state_16_taunt` | Taunt | 0x17 Taunt | paired |
| 0x17 | `state_17_special_pose` | SpecialPose | 0x18 CornerTaunt | paired |
| 0x18 | `state_18_trip_runner` | DuckingRunner | 0x19 DuckingRunner | paired |
| 0x19 | `state_19` | RunnerHopOver |  |  |
| 0x1A | `state_1A` | ApronStrikeIntoRing | 0x1B ApronStrikeIntoRing | paired |
| 0x1B | `state_1A` | ApronStrikeDownToFloor | 0x1C ApronStrikeDownToFloor | paired |
| 0x1C | `state_1A` | ApronStrikeAlongApron | 0x1D ApronStrikeAlongApron | paired |
| 0x1D | `state_1D_strike` | Strike | 0x1E Strike | paired |
| 0x1E | `state_1E_strong_strike` | StrongStrike | 0x1F StrongStrike | paired |
| 0x1F | `state_1F_strike_runner` | StrikeAtReturningWhippedRunner | 0x20 StrikeAtReturningWhippedRunner | paired |
| 0x20 | `state_20_getup_attack` | GetUpAttack | 0x21 GetUpAttack | paired |
| 0x21 | `state_21_weapon_swing` | WeaponSwingLight | 0x22 WeaponSwingLight | paired |
| 0x22 | `state_21_weapon_swing` | WeaponSwingHard | 0x23 WeaponSwingHard | paired |
| 0x23 | `state_23_ground_attack` | WeaponGroundAttack | 0x24 WeaponGroundAttack | paired |
| 0x24 | `state_24_hit_reaction` | KnockedDown | 0x28 KnockedDown | paired |
| 0x25 | `state_25_tko_check` | TechnicalKnockoutStagger | 0x29 TechnicalKnockoutStagger | paired |
| 0x26 | `state_26` | BleedingStagger | 0x2A BleedingStagger | paired |
| 0x27 | `state_27_recover` | SettleAfterAnimation | 0x2B SettleAfterAnimation | paired |
| 0x28 | `state_28_down` | LyingDown | 0x2C LyingDown | paired |
| 0x29 | `state_29_dazed` | Dazed | 0x2D Dazed | paired |
| 0x2A | `state_2A_recover_bent` | OffBalance | 0x2E OffBalance | paired |
| 0x2B | `state_2B_flip_over` | FlipDownedOpponentAttacker | 0x2F KnockedBack | paired |
| 0x2C | `state_2C_flipped` | FlipDownedOpponentDefender | 0x31 FlipDownedOpponentDefender | paired |
| 0x2D | `state_2D_pickup_attacker` | PickUpDownedOpponentAttacker | 0x32 PickUpDownedOpponentAttacker | paired |
| 0x2E | `state_2E_pickup_defender` | PickUpDownedOpponentDefender | 0x33 PickUpDownedOpponentDefender | paired |
| 0x2F | `state_2F_cover_attacker` | CoverFromStanding | 0x36 CoverFromStanding | paired |
| 0x30 | `state_30_cover_defender` | PinStartDefender | 0x37 PinStartDefender | similarity 0.62 |
| 0x31 | `state_31_pin_attacker` | PinAttacker | 0x38 PinAttacker | paired |
| 0x32 | `state_32_pin_defender` | PinDefender | 0x39 PinDefender | paired |
| 0x33 | `state_33` | GroundGrappleAttacker | 0x3A GroundGrappleAttacker | paired |
| 0x34 | `state_34_ground_grapple_def` | GroundGrappleDefender | 0x3B GroundGrappleDefender | paired |
| 0x35 | `state_35_hold_attacker` | GroundHoldAttacker | 0x3C GroundHoldAttacker | paired |
| 0x36 | `state_36_hold_defender` | GroundHoldDefender | 0x3D GroundHoldDefender | paired |
| 0x37 | `state_37_move_pin` | PinFromMoveAttacker | 0x3E PinFromMoveAttacker | paired |
| 0x38 | `state_38_move_pinned` | PinFromMoveDefender | 0x3F PinFromMoveDefender | paired |
| 0x39 | `state_39_block` | Blocking | 0x40 Blocking | paired |
| 0x3A | `state_3A_block_hit` | BlockHit | 0x41 BlockHit | paired |
| 0x3B | `state_3B_stance` | CrouchAfterGetUp | 0x42 CrouchAfterGetUp | paired |
| 0x3C | `state_3C_get_up` | GetUp | 0x43 GetUp | paired |
| 0x3D | `state_3D_grapple_attempt` | GrappleAttempt | 0x44 GrappleAttempt | paired |
| 0x3E | `state_3E_grapple` | LockupAttacker | 0x45 LockupAttacker | paired |
| 0x3F | `state_3F_grappled` | LockupDefender | 0x46 LockupDefender | paired |
| 0x40 | `state_40_strength_test` | LockupStruggleAttacker | 0x47 LockupStruggleAttacker | paired |
| 0x41 | `state_41_strength_test_def` | LockupStruggleDefender | 0x48 LockupStruggleDefender | paired |
| 0x42 | `state_42_attack_move` | MoveAttacker | 0x49 MoveAttacker | paired |
| 0x43 | `state_43_receive_move` | MoveDefender | 0x4A MoveDefender | paired |
| 0x44 | `state_44_strike_combo` | StrikeExchangeAttacker | 0x4B StrikeExchangeAttacker | paired |
| 0x45 | `state_45_strike_combo_received` | StrikeExchangeDefender | 0x4C StrikeExchangeDefender | paired |
| 0x46 | `state_46_move_walk_attacker` | MoveFollowUpWalkAttacker | 0x4D MoveFollowUpWalkAttacker | paired |
| 0x47 | `state_47_move_walk_defender` | MoveFollowUpDefender | 0x4E MoveFollowUpDefender | paired |
| 0x48 | `state_48_catch_runner` | CatchWhippedRunnerAttacker | 0x4F CatchWhippedRunnerAttacker | paired |
| 0x49 | `state_49_caught_runner` | CatchWhippedRunnerDefender | 0x50 CatchWhippedRunnerDefender | paired |
| 0x4A | `state_4A_combo_move` | ChainMoveAttacker | 0x51 ChainMoveAttacker | paired |
| 0x4B | `state_4B_combo_received` | ChainMoveDefender | 0x52 ChainMoveDefender | paired |
| 0x4C | `state_4C_chain_move` | CarryMoveAttacker | 0x53 CarryMoveAttacker | paired |
| 0x4D | `state_4D_chain_received` | CarryMoveDefender | 0x54 CarryMoveDefender | similarity 1.60 |
| 0x4E | `state_23_ground_attack` | BareHandedGroundAttack | 0x55 BareHandedGroundAttack | paired |
| 0x4F | `state_23_ground_attack` | RunningGroundAttack | 0x56 RunningGroundAttack | paired |
| 0x50 | `state_50_dive_knockdown` | HitWhileDown | 0x57 HitWhileDown | paired |
| 0x51 | `state_51_strike_counter` | StrikeCounterAttacker | 0x58 StrikeCounterAttacker | paired |
| 0x52 | `state_52_strike_countered` | StrikeCounterDefender | 0x5B WeaponTakeAwayDefender | paired |
| 0x53 | `state_53_evade` | GrappleEvade | 0x5F GrappleEvade | similarity 1.04 |
| 0x54 | `state_54_ropes_a` | DropDown | 0x60 DropDown | paired |
| 0x55 | `state_55_ropes_b` | ClimbOnto | 0x61 ClimbOnto | paired |
| 0x56 | `state_56_apron_recover` | KnockedOverTopRope | 0x62 KnockedOverTopRope | paired |
| 0x57 | `state_57_dive_outside` | RunningMoveOffTheSide | 0x63 RunningMoveOffTheSide | paired |
| 0x58 | `state_58` | RopeTaunt | 0x64 RopeTaunt | paired |
| 0x59 | `state_59` | ApronDiveMove271 | 0x67 ApronDiveMove271 | paired |
| 0x5A | `state_5A` | ApronDiveMove272 | 0x68 ApronDiveMove272 | similarity 0.63 |
| 0x5B | `state_5B` | ApronToRingMove |  |  |
| 0x5C | `state_5C` | RunningFlyingMove | 0x6A RunningFlyingMove | similarity 0.67 |
| 0x5D | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMoves256And257 | 0x6B TurnbuckleDiveMoves256And257 | paired |
| 0x5E | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMoves263And264 | 0x6C TurnbuckleDiveMoves263And264 | paired |
| 0x5F | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMoves261And262 | 0x6D TurnbuckleDiveMoves261And262 | paired |
| 0x60 | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMove279 | 0x6E TurnbuckleDiveMove279 | paired |
| 0x61 | `state_5D_turnbuckle_dive_moves256_and257` | TurnbuckleDiveMove280 | 0x6F TurnbuckleDiveMove280 | paired |
| 0x62 | `state_62_return_to_ring` | WalkToClimb | 0x70 WalkToClimb | paired |
| 0x63 | `state_63_roll_out` | RollOutOfRing | 0x71 RollOutOfRing | paired |
| 0x64 | `state_64_hold_for_partner` | RearLiftAttacker | 0x72 RearLiftAttacker | paired |
| 0x65 | `state_65_held_for_partner` | RearLiftDefender | 0x73 RearLiftDefender | paired |
| 0x66 | `state_66_carry_attacker` | CarryAttacker | 0x74 CarryAttacker | paired |
| 0x67 | `state_67_carry_carried` | CarryDefender | 0x75 CarryDefender | paired |
| 0x68 | `state_68` | DoubleTeamFirstAttacker | 0x76 DoubleTeamFirstAttacker | paired |
| 0x69 | `state_69` | DoubleTeamPartner | 0x77 DoubleTeamPartner | paired |
| 0x6A | `state_6A` | DoubleTeamVictim | 0x78 DoubleTeamVictim | paired |
| 0x6B | `state_6B_apron_strike_caught` | GrappleFromFloorAttacker | 0x79 GrappleFromFloorAttacker | paired |
| 0x6C | `state_6C_apron_striker_pulled` | GrappleFromFloorDefender | 0x7A GrappleFromFloorDefender | paired |
| 0x6D | `state_6D_turnbuckle_pull` | CatchFlyerAttacker | 0x7C CatchFlyerDefender | paired |
| 0x6E | `state_6E_catch_flyer_defender` | CatchFlyerDefender |  |  |
| 0x6F | `state_6F_crowd_weapon` | CrowdWeaponGrab | 0x7D CrowdWeaponGrab | paired |
| 0x70 | `state_70_to_apron` | IllegalManReturn | 0x7E IllegalManReturn | paired |
| 0x71 | `state_71_tag_in` | TagReceived | 0x7F TagReceived | paired |
| 0x72 | `state_72_tag_out` | TagOut | 0x80 TagOut | paired |
| 0x73 | `state_73_tag_reach` | ApronPartnerWaiting | 0x81 ApronPartnerWaiting | paired |
| 0x74 | `state_74_intro_pose` | IntroPose | 0x86 RunOffOrOntoEdge | paired |
| 0x75 | `state_75_eliminated_leave_ring` | EliminatedLeaveRing | 0x87 GrappleFromFloorToApronAttacker | paired |
| 0x76 | `state_76_eliminated_collapse` | EliminatedCollapse | 0x88 GrappleFromFloorToApronDefender | paired |
| 0x77 | `state_77_wait` | UnusedTestPose | 0x91 UnusedTestPose | similarity 1.31 |

## AI modes

| World Tour | Handler | Name | Revenge | Basis |
|---|---|---|---|---|
| 0 | `ai_mode_0` | Think | 0 Think | paired |
| 1 | `ai_mode_1` | EngageNearbyOpponent | 1 EngageNearbyOpponent | paired |
| 2 | `ai_mode_2` | GrappleApproach | 2 GrappleApproach | paired |
| 3 | `ai_mode_3_strike` | RunInAndCounter | 3 RunInAndCounter | paired |
| 4 | `ai_mode_4` | ShortBlockHold | 4 ShortBlockHold | paired |
| 5 | `ai_mode_5` | PinDownedOpponent | 5 PinDownedOpponent | paired |
| 6 | `ai_mode_6` | Strike | 6 Strike | paired |
| 7 | `ai_mode_7` | EvadeAndCounter | 7 EvadeAndCounter | paired |
| 8 | `ai_mode_8` | WhipFollowUp | 8 WhipFollowUp | paired |
| 9 | `ai_mode_9` | CatchRunner | 9 CatchRunner | paired |
| 10 | `ai_mode_10` | PickUpDownedOpponent | 10 PickUpDownedOpponent | paired |
| 11 | `ai_mode_11` | PressLButton | 11 PressLButton | paired |
| 12 | `ai_mode_12` | StrikeDownedOpponent | 12 StrikeDownedOpponent | paired |
| 13 | `ai_mode_13` | Grapple | 13 Grapple | paired |
| 14 | `ai_mode_14_grapple` | LockupChooseAction | 14 LockupChooseAction | paired |
| 15 | `ai_mode_15` | RunAtCorneredOpponent | 15 RunAtCorneredOpponent | paired |
| 16 | `ai_mode_16` | StruggleWhileHeldInLockup | 16 StruggleWhileHeldInLockup | paired |
| 17 | `ai_mode_17` | ReverseWhip | 17 ReverseWhip | paired |
| 18 | `ai_mode_18` | GroundHold | 18 GroundHold | paired |
| 19 | `ai_mode_19` | WaitAndWatch | 19 WaitAndWatch | paired |
| 20 | `ai_mode_20` | WalkToOpponentBriefly | 20 WalkToOpponentBriefly | paired |
| 21 | `ai_mode_21` | HeadForRing | 21 HeadForRing | paired |
| 22 | `ai_mode_22` | DropOffApron | 22 DropOffApron | paired |
| 23 | `ai_mode_23` | WalkToOpponent | 23 WalkToOpponent | paired |
| 24 | `ai_mode_24` | Taunt | 24 Taunt | paired |
| 25 | `ai_mode_25` | HeadForOpponent | 25 HeadForOpponent | paired |
| 26 | `ai_mode_26` | Run | 26 Run | paired |
| 27 | `ai_mode_27` | WalkTowardOpponent | 27 WalkTowardOpponent | paired |
| 28 | `ai_mode_28` | GrappleEvade | 28 GrappleEvade | paired |
| 29 | `ai_mode_29` | WaitThenGrapple | 29 WaitThenGrapple | paired |
| 30 | `ai_mode_30` | RunAtOpponent | 30 RunAtOpponent | paired |
| 31 | `ai_mode_31` | HoldBlock | 31 HoldBlock | paired |
| 32 | `ai_mode_32` | BlockDive | 32 BlockDive | paired |
| 33 | `ai_mode_33` | WalkToDownedOpponent | 33 WalkToDownedOpponent | paired |
| 34 | `ai_mode_34` | TauntAtOpponent | 34 TauntAtOpponent | paired |
| 35 | `ai_mode_35` | RunThenMove | 35 RunThenMove | paired |
| 36 | `ai_mode_36` | PressCLeftAtDownedOpponent | 36 PressCLeftAtDownedOpponent | paired |
| 37 | `ai_mode_37` | ReactToDazedOpponent | 37 ReactToDazedOpponent | paired |
| 38 | `ai_mode_38` | GetUp | 38 GetUp | paired |
| 39 | `ai_mode_39` | Wander | 39 LongWait | paired |
| 40 | `ai_mode_40` | DodgeDive | 40 DodgeDive | paired |
| 41 | `ai_mode_41` | WalkOutOfCorner | 41 WalkOutOfCorner | paired |
| 42 | `ai_mode_42` | WalkOutOfCornerAlternate | 42 WalkOutOfCornerAlternate | paired |
| 43 | `ai_mode_43` | StrikeWhenOpponentFacesAway | 43 StrikeWhenOpponentFacesAway | paired |
| 44 | `ai_mode_44` | WalkTowardCorner | 44 WalkRandomlyByZone | paired |
| 45 | `ai_mode_45` | WalkToPartnerAndTag | 45 WalkToPartnerAndTag | paired |
| 46 | `ai_mode_46` | WaitOutWhip |  |  |
| 47 | `ai_mode_47` | GoOutsideToOpponent |  |  |
