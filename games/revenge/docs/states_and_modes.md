# WCW/nWo Revenge: states and AI modes beside No Mercy's

Every state and AI mode of Revenge beside the No Mercy entry it lines up with. Numbers are Revenge's
own; the handlers' names and descriptions are in `../symbols/states.toml` and `ai.toml`. The earlier
line-up with World Tour is in [`states.md`](states.md). `tools/sym/concordance.py` reads the two
tables below.

## States

| State | Handler | No Mercy | Basis |
|---|---|---|---|
| 0x00 | `state_00` |  |  |
| 0x01 | `state_01_standing` | 0x01 Standing | functions paired (likely) |
| 0x02 | `state_02` |  |  |
| 0x03 | `state_03_running` | 0x03 Running | functions paired (likely) |
| 0x04 | `state_04_running_rope_rebound` | 0x04 RunningRopeRebound | functions paired (likely) |
| 0x05 | `state_05_hit_by_runner` | 0x05 HitByRunner | functions paired (likely) |
| 0x06 | `state_06_running_r_button_move` | 0x06 RunningRButtonMove | alignment, 0.73 |
| 0x07 | `state_07_running_attack` |  |  |
| 0x08 | `state_08_run_weapon_attack` |  |  |
| 0x09 | `state_09_apron_dodge` | 0x09 ApronDodge | functions paired (likely) |
| 0x0A | `state_0A_turnbuckle` |  |  |
| 0x0B | `state_0B_irish_whip_attacker` | 0x0B IrishWhipAttacker | alignment, 0.76 |
| 0x0C | `state_0C_irish_whip_runner` | 0x0C IrishWhipRunner | alignment, 0.83 |
| 0x0D | `state_0D_ropes_lockup_push_from_ring_attacker` | 0x11 RopesLockupPushFromRingAttacker | alignment, 1.20 |
| 0x0E | `state_0E_ropes_lockup_push_from_ring_defender` | 0x12 RopesLockupPushFromRingDefender | alignment, 0.82 |
| 0x0F | `state_0F_ropes_lockup_push_from_apron_attacker` | 0x13 RopesLockupPushFromApronAttacker | alignment, 1.20 |
| 0x10 | `state_10_ropes_lockup_push_from_apron_defender` | 0x14 RopesLockupPushFromApronDefender | alignment, 0.82 |
| 0x11 | `state_11_run_into_corner` | 0x15 RunIntoCorner | alignment, 0.77 |
| 0x12 | `state_11_run_into_corner` |  |  |
| 0x13 | `state_13` |  |  |
| 0x14 | `state_14_slumped_in_corner` | 0x18 SlumpedInCorner | functions paired (likely) |
| 0x15 | `state_15_referee_countout` |  |  |
| 0x16 | `state_16` |  |  |
| 0x17 | `state_17_taunt` | 0x1B Taunt | functions paired (likely) |
| 0x18 | `state_18_counter_b` |  |  |
| 0x19 | `state_19_ducking_runner` |  |  |
| 0x1A | `state_1A_runner_hop_over` |  |  |
| 0x1B | `state_1B_apron_strike_into_ring` | 0x1F ApronStrikeIntoRing | alignment, 1.04 |
| 0x1C | `state_1B_apron_strike_into_ring` | 0x20 ApronStrikeDownToFloor | alignment, 1.04 |
| 0x1D | `state_1B_apron_strike_into_ring` | 0x21 ApronStrikeAlongApron | alignment, 1.04 |
| 0x1E | `state_1E_strike` | 0x22 Strike | functions paired (likely) |
| 0x1F | `state_1F_strong_strike` |  |  |
| 0x20 | `state_20_strike_at_runner` |  |  |
| 0x21 | `state_21_get_up_attack` |  |  |
| 0x22 | `state_22` |  |  |
| 0x23 | `state_22` |  |  |
| 0x24 | `state_24_ground_attack` |  |  |
| 0x25 | `state_25_break_up_pin_or_hold` |  |  |
| 0x26 | `state_25_break_up_pin_or_hold` |  |  |
| 0x27 | `state_27` |  |  |
| 0x28 | `state_28` |  |  |
| 0x29 | `state_29_knocked_down` | 0x2D KnockedDown | alignment, 0.91 |
| 0x2A | `state_2A` |  |  |
| 0x2B | `state_2B_settle_after_animation` | 0x30 SettleAfterAnimation | functions paired (likely) |
| 0x2C | `state_2C_lying_down` | 0x31 LyingDown | functions paired (likely) |
| 0x2D | `state_2D_dazed` | 0x32 Dazed | alignment, 1.06 |
| 0x2E | `state_2E_off_balance` | 0x33 OffBalance | functions paired (likely) |
| 0x2F | `state_2F_knocked_back` | 0x35 KnockedBack | alignment, 0.76 |
| 0x30 | `state_30_cover_from_standing` |  |  |
| 0x31 | `state_31_flip_downed_opponent_defender` | 0x37 FlipDownedOpponentDefender | functions paired (likely) |
| 0x32 | `state_32_pick_up_downed_opponent_attacker` | 0x38 PickUpDownedOpponentAttacker | functions paired (likely) |
| 0x33 | `state_33_pick_up_downed_opponent_defender` | 0x39 PickUpDownedOpponentDefender | functions paired (likely) |
| 0x34 | `state_34_corner_pull_down_attacker` | 0x3A CornerPullDownAttacker | alignment, 0.99 |
| 0x35 | `state_35_corner_hang_flip` | 0x3E LockupCornerHangFlipAttacker | alignment, 0.75 |
| 0x36 | `state_36_cover_from_standing` | 0x42 CoverFromStanding | alignment, 0.85 |
| 0x37 | `state_37_ground_grappled` |  |  |
| 0x38 | `state_38_pin_attacker` | 0x44 PinAttacker | alignment, 0.83 |
| 0x39 | `state_39_pin_defender` | 0x45 PinDefender | functions paired (likely) |
| 0x3A | `state_3A_ground_grapple_attacker` | 0x46 GroundGrappleAttacker | functions paired (likely) |
| 0x3B | `state_3B_ground_grapple_defender` | 0x47 GroundGrappleDefender | functions paired (likely) |
| 0x3C | `state_3C_ground_hold_attacker` | 0x48 GroundHoldAttacker | alignment, 0.89 |
| 0x3D | `state_3D_ground_hold_defender` | 0x49 GroundHoldDefender | alignment, 0.76 |
| 0x3E | `state_3E_pin_from_move_attacker` | 0x4A PinFromMoveAttacker | alignment, 0.83 |
| 0x3F | `state_3F_pin_from_move_defender` | 0x4B PinFromMoveDefender | functions paired (likely) |
| 0x40 | `state_40_blocking` | 0x4C Blocking | functions paired (likely) |
| 0x41 | `state_41_block_hit` | 0x4D BlockHit | alignment, 0.75 |
| 0x42 | `state_42_crouch_after_get_up` | 0x4F GetUp | alignment, 0.79 |
| 0x43 | `state_43_get_up` |  |  |
| 0x44 | `state_44_grapple_attempt` | 0x50 GrappleAttempt | alignment, 0.83 |
| 0x45 | `state_45_grapple` |  |  |
| 0x46 | `state_46_grappled` |  |  |
| 0x47 | `state_47` |  |  |
| 0x48 | `state_48` |  |  |
| 0x49 | `state_49_attack_move` |  |  |
| 0x4A | `state_4A_receive_move` |  |  |
| 0x4B | `state_4B_strike_exchange_attacker` |  |  |
| 0x4C | `state_4C_strike_exchange_defender` |  |  |
| 0x4D | `state_4D_move_follow_up_walk_attacker` | 0x59 MoveFollowUpWalkAttacker | functions paired (likely) |
| 0x4E | `state_4E_move_follow_up_defender` | 0x5A MoveFollowUpDefender | alignment, 0.92 |
| 0x4F | `state_4F_catch_runner` |  |  |
| 0x50 | `state_50_caught_runner` |  |  |
| 0x51 | `state_51_combo_move` |  |  |
| 0x52 | `state_52_combo_received` |  |  |
| 0x53 | `state_53_floor_grapple_attacker` |  |  |
| 0x54 | `state_54_chain_received` |  |  |
| 0x55 | `state_24_ground_attack` |  |  |
| 0x56 | `state_24_ground_attack` |  |  |
| 0x57 | `state_57_dive_knockdown` |  |  |
| 0x58 | `state_58_strike_counter_attacker` | 0x64 StrikeCounterAttacker | functions paired (guess) |
| 0x59 | `state_59_strike_counter_defender` | 0x65 StrikeCounterDefender | functions paired (likely) |
| 0x5A | `state_5A` |  |  |
| 0x5B | `state_5B_strike_countered` |  |  |
| 0x5C | `state_5C_dive_dodge` | 0x68 DiveDodge | alignment, 1.10 |
| 0x5D | `state_5D_caught_leg_holder` | 0x69 CaughtLegHolder | alignment, 0.79 |
| 0x5E | `state_5E_caught_leg_held` | 0x6A CaughtLegHeld | alignment, 0.83 |
| 0x5F | `state_5F_grapple_evade` | 0x6B GrappleEvade | alignment, 0.74 |
| 0x60 | `state_60_climb` |  |  |
| 0x61 | `state_61_drop_down` | 0x6E DropDown | alignment, 0.79 |
| 0x62 | `state_62_knocked_over_top_rope` | 0x70 KnockedOverTopRope | functions paired (likely) |
| 0x63 | `state_63_dive_outside` |  |  |
| 0x64 | `state_64` |  |  |
| 0x65 | `state_65` |  |  |
| 0x66 | `state_65` |  |  |
| 0x67 | `state_67` |  |  |
| 0x68 | `state_68_apron_run_attack` |  |  |
| 0x69 | `state_69` |  |  |
| 0x6A | `state_6A_rv` |  |  |
| 0x6B | `state_6B_turnbuckle_dive_moves256_and257` | 0x79 TurnbuckleDiveMoves256And257 | alignment, 0.72 |
| 0x6C | `state_6B_turnbuckle_dive_moves256_and257` | 0x7A TurnbuckleDiveMoves263And264 | alignment, 0.72 |
| 0x6D | `state_6B_turnbuckle_dive_moves256_and257` | 0x7B TurnbuckleDiveMoves261And262 | alignment, 0.72 |
| 0x6E | `state_6B_turnbuckle_dive_moves256_and257` | 0x7C TurnbuckleDiveMove279 | alignment, 0.72 |
| 0x6F | `state_6B_turnbuckle_dive_moves256_and257` | 0x7D TurnbuckleDiveMove280 | alignment, 0.72 |
| 0x70 | `state_70_walk_to_climb` | 0x7E WalkToClimb | alignment, 1.16 |
| 0x71 | `state_71_roll_out_of_ring` |  |  |
| 0x72 | `state_72_hold_for_partner` |  |  |
| 0x73 | `state_73_rear_lift_defender` | 0x80 RearLiftDefender | functions paired (guess) |
| 0x74 | `state_74_carry_attacker` | 0x81 CarryAttacker | alignment, 0.72 |
| 0x75 | `state_75_carry_carried` |  |  |
| 0x76 | `state_76` |  |  |
| 0x77 | `state_77` |  |  |
| 0x78 | `state_78` |  |  |
| 0x79 | `state_79_apron_strike_caught` |  |  |
| 0x7A | `state_7A` |  |  |
| 0x7B | `state_7B` |  |  |
| 0x7C | `state_7C_catch_flyer_defender` | 0x89 CatchFlyerDefender | alignment, 0.75 |
| 0x7D | `state_7D_crowd_weapon_grab` | 0x8A CrowdWeaponGrab | alignment, 0.81 |
| 0x7E | `state_7E_illegal_man_return` | 0x92 IllegalManReturn | functions paired (likely) |
| 0x7F | `state_7F_tag_received` | 0x93 TagReceived | functions paired (likely) |
| 0x80 | `state_80_tag_out` | 0x94 TagOut | alignment, 0.82 |
| 0x81 | `state_81_apron_partner_waiting` | 0x95 ApronPartnerWaiting | functions paired (likely) |
| 0x82 | `state_82_leave_after_fall` | 0x96 LeaveAfterFall | alignment, 1.55 |
| 0x83 | `state_83_spin_dazed_opponent_attacker` | 0x97 SpinDazedOpponentAttacker | alignment, 1.05 |
| 0x84 | `state_84_spin_dazed_opponent_defender` | 0x98 SpinDazedOpponentDefender | functions paired (likely) |
| 0x85 | `state_85_roll_to_ring_side` | 0x99 RollToRingSide | functions paired (likely) |
| 0x86 | `state_86_run_off_or_onto_edge` | 0x9A RunOffEdge | alignment, 0.77 |
| 0x87 | `state_87_eliminated_leave` |  |  |
| 0x88 | `state_88_eliminated_collapse` |  |  |
| 0x89 | `state_89_leap_over_downed_opponent` | 0x9E LeapOverDownedOpponent | alignment, 0.77 |
| 0x8A | `state_8A_running_leap_over_downed_opponent` | 0x9F RunningLeapOverDownedOpponent | functions paired (likely) |
| 0x8B | `state_8B_apron_grapple` |  |  |
| 0x8C | `state_8C_apron_grappled` |  |  |
| 0x8D | `state_8D_fetch_weapon_off_screen` |  |  |
| 0x8E | `state_8E_stay_down_getup` |  |  |
| 0x8F | `state_8F_run_in` | 0xA3 RunIn | alignment, 0.70 |
| 0x90 | `state_90_illegal_man_leave` | 0xA4 IllegalManLeave | alignment, 1.68 |
| 0x91 | `state_91_pair_receiver` |  |  |

## AI modes

| Mode | Handler | No Mercy | Basis |
|---|---|---|---|
| 0 | `ai_mode_0_ai_decide_move_list` |  |  |
| 1 | `ai_mode_1_engage` | 1 EngageNearbyOpponent | alignment, 1.05 |
| 2 | `ai_mode_2` |  |  |
| 3 | `ai_mode_3_run_in_and_counter` | 3 RunInAndCounter | alignment, 0.93 |
| 4 | `ai_mode_4_hold_r` | 7 ShortBlockHold | alignment, 1.13 |
| 5 | `ai_mode_5_pin` |  |  |
| 6 | `ai_mode_6_strong_strike` |  |  |
| 7 | `ai_mode_7_evade` | 10 EvadeAndCounter | alignment, 0.82 |
| 8 | `ai_mode_8_whip` |  |  |
| 9 | `ai_mode_9_meet_runner` | 18 CatchRunnerVariant3 | functions paired (likely) |
| 10 | `ai_mode_10_pick_up` |  |  |
| 11 | `ai_mode_11_ai_stick_taunt` |  |  |
| 12 | `ai_mode_12_counter_l` | 21 PressLButton | alignment, 0.89 |
| 13 | `ai_mode_13_ground_hold` |  |  |
| 14 | `ai_mode_14_lockup_choose` | 25 LockupChooseAction | alignment, 0.91 |
| 15 | `ai_mode_15` |  |  |
| 16 | `ai_mode_16_grappled_struggle` | 29 StruggleWhileHeldInLockup | alignment, 0.94 |
| 17 | `ai_mode_17_whip_reverse` | 30 ReverseWhip | alignment, 0.72 |
| 18 | `ai_mode_18_reflex_mash` |  |  |
| 19 | `ai_mode_19_wait` | 32 WaitAndWatch | alignment, 0.99 |
| 20 | `ai_mode_20` |  |  |
| 21 | `ai_mode_21_apron` | 34 HeadForRingAlternate | alignment, 0.92 |
| 22 | `ai_mode_22_drop_off_apron` | 35 DropOffApron | alignment, 0.73 |
| 23 | `ai_mode_23` |  |  |
| 24 | `ai_mode_24_taunt` |  |  |
| 25 | `ai_mode_25` |  |  |
| 26 | `ai_mode_26` |  |  |
| 27 | `ai_mode_27_approach` | 41 WalkTowardOpponent | functions paired (guess) |
| 28 | `ai_mode_28_counter_evade` |  |  |
| 29 | `ai_mode_29_counter_grapple` |  |  |
| 30 | `ai_mode_30_back_off` | 45 BackAway | alignment, 1.18 |
| 31 | `ai_mode_31_block` |  |  |
| 32 | `ai_mode_32_timed_block` |  |  |
| 33 | `ai_mode_33` |  |  |
| 34 | `ai_mode_34_taunt_hold` |  |  |
| 35 | `ai_mode_35_grapple_move` | 51 RunThenMove | alignment, 0.93 |
| 36 | `ai_mode_36` |  |  |
| 37 | `ai_mode_37_react_dazed` | 53 ReactToDazedOpponent | alignment, 0.86 |
| 38 | `ai_mode_38_get_up` | 54 GetUp | functions paired (likely) |
| 39 | `ai_mode_39_wander` |  |  |
| 40 | `ai_mode_40` |  |  |
| 41 | `ai_mode_41` |  |  |
| 42 | `ai_mode_42` |  |  |
| 43 | `ai_mode_43_strike_facing` | 59 StrikeWhenOpponentFacesAway | alignment, 1.26 |
| 44 | `ai_mode_44_walk_zone` | 60 WalkRandomlyByZone | functions paired (likely) |
| 45 | `ai_mode_45_tag` |  |  |
| 46 | `ai_mode_46` |  |  |
| 47 | `ai_mode_47` |  |  |
| 48 | `ai_mode_48_walk_to_edge_and_dive` | 64 WalkToEdgeAndDiveAlternate | functions paired (likely) |
| 49 | `ai_mode_49` |  |  |
| 50 | `ai_mode_50_ai_pick_grapple_move` |  |  |
| 51 | `ai_mode_51` |  |  |
| 52 | `ai_mode_52` |  |  |
| 53 | `ai_mode_53` |  |  |
| 54 | `ai_mode_54` |  |  |
| 55 | `ai_mode_54` |  |  |
| 56 | `ai_mode_56_run` | 68 RunInDirection | functions paired (likely) |
| 57 | `ai_mode_57` |  |  |
| 58 | `ai_mode_57` |  |  |
| 59 | `ai_mode_57` |  |  |
| 60 | `ai_mode_57` |  |  |
| 61 | `ai_mode_61_circle_then_block` | 86 CircleThenBlock | functions paired (likely) |
