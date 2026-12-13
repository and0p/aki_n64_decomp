# No Mercy states and AI modes (generated)

Written by `py tools/decomp/static_checks.py --dossier`. Do not edit: the facts come from the machine
code (the state setters, ai_set_mode and the weighted pick tables, wrestler_set_anim), the names from
`state_enum.toml` / `ai_mode_enum.toml`, the tags from `anim_tags.json`. A list ends in *computed* when
the function also sets a value the analysis cannot resolve.

## States

### 0x00 PreBell

- Handler `state_00_pre_bell` (confirmed, name from tag+code, validated: recording)
- Entered from: `input_c_left`
- Moves to (in the handler itself): 0x01 Standing, 0x1B Taunt
- Animations:
  - 12959: slamming two peoples heads together

### 0x01 Standing

- Handler `state_01_stand` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `match_init_wrestlers`, `state_00_pre_bell`, `state_03_run`, `state_04_run_rebound`, `state_05_run_collide_hit`, `state_09_apron_dodge`, `state_1B_taunt`, `state_30_settle`, `state_33_off_balance`, `state_4C_block`, `state_6F_climb_onto`, `state_92_illegal_return`, `state_95_apron_partner`, `state_98_spun`, `state_AA_ladder_climb`, `state_CC_cage_climb_idle`, `state_D2_test_pose`, `wrestler_settle_pose`
- Moves to (in the handler itself): 0x1B Taunt, 0x6E DropDown, 0x6F ClimbOnto, 0x92 IllegalManReturn, 0x96 LeaveAfterFall, 0xA4 IllegalManLeave, 0xC7 CageFallOff

### 0x02 ApronCornerWalk

- Handler `state_02_apron_corner_walk` (confirmed, name from code, validated: recording)
- Entered from: `input_apron_dpad`
- Moves to (in the handler itself): -
- Animations:
  - 11795: slide around outer corner from one apron side to the other while holding ropes
  - 11796: same as 11795 but in clockwise direction

### 0x03 Running

- Handler `state_03_run` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `input_run`, `run_collide`, `run_step`, `state_04_run_rebound`, `state_0C_whip_runner`, `state_1E_run_hop_over`, `state_9F_run_dodge`, `state_A5_run_to_side`
- Moves to (in the handler itself): 0x01 Standing, 0x04 RunningRopeRebound
- Animations:
  - 11745: standing on apron, holding the ropes
  - 11850: in a run and then pressing L to dodge to the characters left
  - 11851: finishing the dodge from previous anim by completing spin and stepping behind potential opponent

### 0x04 RunningRopeRebound

- Handler `state_04_run_rebound` (confirmed, name from tag+code, validated: recording)
- Entered from: `run_step`, `state_03_run`
- Moves to (in the handler itself): 0x01 Standing, 0x03 Running
- Animations:
  - 11955: running rope rebound

### 0x05 HitByRunner

- Handler `state_05_run_collide_hit` (confirmed, name from code, validated: recording)
- Entered from: `run_collide`
- Moves to (in the handler itself): 0x01 Standing, 0x35 KnockedBack
- Animations:
  - 11860: looks like a run that collides with another wrestler, followed by an irritated look and stare ahead
  - 11861: indistinguishable from 11860
  - 12907 (untagged)

### 0x06 RunningRButtonMove

- Handler `state_06_run_r_move` (confirmed, name from code, validated: recording)
- Entered from: `run_inputs`
- Moves to (in the handler itself): -

### 0x07 RunningShoulderBlock

- Handler `state_07_running_shoulder_block` (confirmed, name from recording+code, validated: recording)
- Entered from: `move_chain_check`, `run_inputs`
- Moves to (in the handler itself): -

### 0x08 RunningWeaponStrike

- Handler `state_08_run_weapon_strike` (likely, name from code, validated: none)
- Entered from: `run_inputs`
- Moves to (in the handler itself): -

### 0x09 ApronDodge

- Handler `state_09_apron_dodge` (confirmed, name from code, validated: recording)
- Entered from: `input_l`, `input_r`
- Moves to (in the handler itself): 0x01 Standing
- Animations:
  - 11876: dodge back while holding ropes from apron

### 0x0A TurnbucklePerch

- Handler `state_0A_turnbuckle_perch` (confirmed, name from tag+code, validated: recording)
- Entered from: `input_climb_turnbuckle`, `run_step`, `state_30_settle`, `state_93_tag_received`, `state_95_apron_partner`
- Moves to (in the handler itself): *computed*
- Animations:
  - 12092: waiting up on the corner in a squat, ready to pounce maybe
  - 12093: climb onto turnbuckle from apron
  - 12094: 12093 but to the left
  - 12095: more agile turnbuckle climb
  - 12096: 12095 but to the left

### 0x0B IrishWhipAttacker

- Handler `state_0B_whip_attacker` (confirmed, name from code, validated: recording)
- Entered from: `lockup_input`, `state_0C_whip_runner`
- Moves to (in the handler itself): 0xC2 CageWhipAttacker, 0xC3 CageWhipDefender
- Animations:
  - 11981: starting an irish whip
  - 11983: follow through on whipping opponent
  - 11986: finishing an irish whip i think
  - 11987: tripping a runner so they land prone on the ground and then getting up facing them
  - 11989: going for an irish whip but opponent resists so you give up
  - 11991: starting an irish whip on someone who is in corner
  - 11993: trying a whip on someon in the corner but they resist so you break

### 0x0C IrishWhipRunner

- Handler `state_0C_whip_runner` (confirmed, name from recording+code, validated: recording)
- Entered from: `lockup_input`, `state_0C_whip_runner`
- Moves to (in the handler itself): 0x03 Running, 0x0B IrishWhipAttacker, 0x0C IrishWhipRunner
- Animations:
  - 11985: running and turning, maybe into a stop, not a harsh rebound like off the ropes i dont think
  - 12001 (untagged)
  - 12002 (untagged)
  - 12825: someone starts an irish whip and it slams you right into a wall
  - 12826: someone tries to whip you into a wall but you put up a foot to stop it and then slam their head into the wall instead

### 0x0D ShoveAtWallAttacker

- Handler `state_0D_shove` (likely, name from code, validated: recording)
- Entered from: `lockup_place_move`
- Moves to (in the handler itself): -
- Animations:
  - 11995: throwing someone over the ropes by the back of the head, or maybe just slamming their head into something
  - 11997: throwing someone up onto the ring or a table possibly
  - 13036 (untagged)
  - 13038 (untagged)

### 0x0E ShoveAtWallDefender

- Handler `state_0E_shoved` (confirmed, name from code, validated: recording)
- Entered from: `lockup_place_move`
- Moves to (in the handler itself): -

### 0x0F PutOntoTableOrStepsAttacker

- Handler `state_0D_shove` (likely, name from code, validated: recording)
- Entered from: `lockup_place_move`
- Moves to (in the handler itself): -
- Animations:
  - 11995: throwing someone over the ropes by the back of the head, or maybe just slamming their head into something
  - 11997: throwing someone up onto the ring or a table possibly
  - 13036 (untagged)
  - 13038 (untagged)

### 0x10 PutOntoTableOrStepsDefender

- Handler `state_0E_shoved` (confirmed, name from code, validated: recording)
- Entered from: `lockup_place_move`
- Moves to (in the handler itself): -

### 0x11 RopesLockupPushFromRingAttacker

- Handler `state_11_apron_lockup_c_down` (likely, name from code, validated: none)
- Entered from: `lockup_input`
- Moves to (in the handler itself): -
- Animations:
  - 12008: having someone grabbed over the ropes and starting to walk them along, i think
  - 12016: grabbing someone from the apron and starting to walk them by the head over to a turnbuckle to smack them into it
  - 12024: continuing 12016
  - 12032: same as 12024 but to the aggressors right

### 0x12 RopesLockupPushFromRingDefender

- Handler `state_12_apron_lockup_pushed` (likely, name from code, validated: none)
- Entered from: `lockup_input`
- Moves to (in the handler itself): -

### 0x13 RopesLockupPushFromApronAttacker

- Handler `state_11_apron_lockup_c_down` (likely, name from code, validated: none)
- Entered from: `lockup_input`
- Moves to (in the handler itself): -
- Animations:
  - 12008: having someone grabbed over the ropes and starting to walk them along, i think
  - 12016: grabbing someone from the apron and starting to walk them by the head over to a turnbuckle to smack them into it
  - 12024: continuing 12016
  - 12032: same as 12024 but to the aggressors right

### 0x14 RopesLockupPushFromApronDefender

- Handler `state_12_apron_lockup_pushed` (likely, name from code, validated: none)
- Entered from: `lockup_input`
- Moves to (in the handler itself): -

### 0x15 RunIntoCorner

- Handler `state_15_run_into_corner` (likely, name from tag+code, validated: none)
- Entered from: `run_step`
- Moves to (in the handler itself): -
- Animations:
  - 12003: knocked back into wall or corner
  - 12004 (untagged)
  - 12005: corner or wall related thing in a run animation

### 0x16 RunKnockoutFall

- Handler `state_16_run_knockout_fall` (likely, name from tag+code, validated: none)
- Entered from: `run_step`
- Moves to (in the handler itself): -
- Animations:
  - 12625: smacked hard and falling onto back, but in a knocked-out manner

### 0x17 DrapedOverRopes

- Handler `state_17_on_ropes` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_35_knocked_back`, `strike_land`
- Moves to (in the handler itself): -
- Animations:
  - 12147: knocked back onto ropes
  - 12148: dazed on the ropes, with arms dangling back over them
  - 12149: getting up from 12149
  - 12150: hit while dazed on ropes

### 0x18 SlumpedInCorner

- Handler `state_18_corner_slump` (confirmed, name from code, validated: recording)
- Entered from: `run_step`, `state_35_knocked_back`, `wrestler_settle_pose`
- Moves to (in the handler itself): -
- Animations:
  - 12060: hit hard while in a corner or rope, and then stumbling forward away from it

### 0x19 TurningInCorner

- Handler `state_19_run_stop_turn` (confirmed, name from tag+code, validated: recording)
- Entered from: `run_step`
- Moves to (in the handler itself): -
- Animations:
  - 12055: quick running turn, deliberate, maybe into a corner or rope and stopping

### 0x1A CornerReboundStrike

- Handler `state_1A_corner_rebound_strike` (likely, name from code, validated: none)
- Entered from: `run_step`
- Moves to (in the handler itself): -

### 0x1B Taunt

- Handler `state_1B_taunt` (confirmed, name from tag+recording+code+earlier_game, validated: recording)
- Entered from: `input_c_left_held`, `input_climb_turnbuckle`, `input_stick`, `state_00_pre_bell`, `state_01_stand`, `state_4E`, `state_4F_get_up`
- Moves to (in the handler itself): 0x01 Standing, 0x30 SettleAfterAnimation
- Animations:
  - 11745: standing on apron, holding the ropes
  - 12168: get into a crouch

### 0x1C CornerTaunt

- Handler `state_1C_corner_taunt` (likely, name from code, validated: none)
- Entered from: `input_climb_turnbuckle`, `run_step`
- Moves to (in the handler itself): -

### 0x1D DuckingRunner

- Handler `state_1D_l_vs_runner` (likely, name from code, validated: none)
- Entered from: `input_l`
- Moves to (in the handler itself): 0x1E RunnerHopOver
- Animations:
  - 11975: dodging an irish whipped opponent on the rebound by dropping to the ground and tracking them visually as they pass over
  - 11976: leaping over someone who has been irished whipped or is otherwise running

### 0x1E RunnerHopOver

- Handler `state_1E_run_hop_over` (likely, name from tag+code, validated: none)
- Entered from: `state_1D_l_vs_runner`
- Moves to (in the handler itself): 0x03 Running
- Animations:
  - 11978: small leap over something while running

### 0x1F ApronStrikeIntoRing

- Handler `state_1F_apron_strike` (confirmed, name from code, validated: recording)
- Entered from: `apron_strike_start`
- Moves to (in the handler itself): -

### 0x20 ApronStrikeDownToFloor

- Handler `state_1F_apron_strike` (confirmed, name from code, validated: recording)
- Entered from: `apron_strike_start`
- Moves to (in the handler itself): -

### 0x21 ApronStrikeAlongApron

- Handler `state_1F_apron_strike` (confirmed, name from code, validated: recording)
- Entered from: `apron_strike_start`
- Moves to (in the handler itself): -

### 0x22 Strike

- Handler `state_22_strike` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `get_up_finish`, `input_cup_opponent`, `state_50_grapple_attempt`
- Moves to (in the handler itself): 0x23 StrongStrike, 0x24 StrikeAtReturningWhippedRunner, 0x26 WeaponSwingLight, 0x27 WeaponSwingHard, 0x2B StrikeAtOpponentSlumpedInCorner, 0x2C StrikeAtOpponentHeldUpsideDown, 0x50 GrappleAttempt, 0xBF StrikeFromRaisedPlaceAtFloor, 0xC9 StrikeAtOpponentOnCageWall

### 0x23 StrongStrike

- Handler `state_23_strong_strike` (confirmed, name from code, validated: recording)
- Entered from: `move_chain_check`, `state_22_strike`
- Moves to (in the handler itself): -

### 0x24 StrikeAtReturningWhippedRunner

- Handler `state_24` (confirmed, name from code, validated: recording)
- Entered from: `state_22_strike`
- Moves to (in the handler itself): -

### 0x25 GetUpAttack

- Handler `state_25_getup_attack` (confirmed, name from code, validated: recording)
- Entered from: `state_4F_get_up`
- Moves to (in the handler itself): -

### 0x26 WeaponSwingLight

- Handler `state_26_weapon_swing` (confirmed, name from code, validated: recording)
- Entered from: `state_22_strike`
- Moves to (in the handler itself): -

### 0x27 WeaponSwingHard

- Handler `state_26_weapon_swing` (confirmed, name from code, validated: recording)
- Entered from: `state_22_strike`
- Moves to (in the handler itself): -

### 0x28 WeaponGroundAttack

- Handler `state_28_weapon_ground_attack` (confirmed, name from recording+code, validated: recording)
- Entered from: `input_cup_opponent`
- Moves to (in the handler itself): 0x63 HitWhileDown

### 0x29 BreakUpPinOrHold

- Handler `state_29_break_up` (likely, name from code, validated: none)
- Entered from: `input_cup_opponent`
- Moves to (in the handler itself): -

### 0x2A RunningBreakUpPinOrHold

- Handler `state_29_break_up` (likely, name from code, validated: none)
- Entered from: `run_inputs`
- Moves to (in the handler itself): -

### 0x2B StrikeAtOpponentSlumpedInCorner

- Handler `state_2B` (confirmed, name from code, validated: recording)
- Entered from: `state_22_strike`
- Moves to (in the handler itself): -

### 0x2C StrikeAtOpponentHeldUpsideDown

- Handler `state_2C_strike_held_upside_down` (likely, name from code, validated: none)
- Entered from: `state_22_strike`
- Moves to (in the handler itself): -

### 0x2D KnockedDown

- Handler `state_2D_knocked_down` (confirmed, name from unknown, validated: recording)
- Entered from: `dive_land_hit`, `run_collide`, `run_step`, `strike_land`
- Moves to (in the handler itself): 0x35 KnockedBack, 0x70 KnockedOverTopRope

### 0x2E TechnicalKnockoutStagger

- Handler `state_2E_tko_check` (likely, name from code, validated: none)
- Entered from: `move_aftermath_check`
- Moves to (in the handler itself): -
- Animations:
  - 12611: starting to get up from suppine
  - 12612: starting to get up when knocked prone
  - 12613: suppine continued for a couple frames
  - 12614: 12612 for a couple frames
  - 12615: looks like someone failing to finish getting up from suppine and then twitching
  - 12616: 12615 but prone
  - 12617: struggling to stand from supine, ending a crouch
  - 12618: struggling to stand from prone, then on one knee

### 0x2F BleedingStagger

- Handler `state_2F_bleeding` (confirmed, name from code, validated: recording)
- Entered from: `move_aftermath_check`
- Moves to (in the handler itself): -
- Animations:
  - 12621: just hit with a weapon, touch forehead to see blood, and then fall backwards
  - 12622: hit hard from behind, then falling forward but spinning to land on back, i think because bleeding

### 0x30 SettleAfterAnimation

- Handler `state_30_settle` (confirmed, name from code, validated: recording)
- Entered from: `get_up_finish`, `move_event`, `state_1B_taunt`, `state_38_pickup_attacker`, `state_39_pickup_defender`, `state_44_pin_attacker`, `state_45_pin_defender`, `state_47_ground_grappled`, `state_48_hold`, `state_49_held`, `state_70_over_ropes`, `state_71_running_target_move`, `state_72_rope_taunt`, `state_73_apron_move`, `state_75_apron_dive`, `state_77_apron_to_ring_move`, `state_78_running_move`, `state_79_dive`, `state_C5_cage_escape`, `wrestler_settle_pose`
- Moves to (in the handler itself): 0x01 Standing, 0x0A TurnbucklePerch, 0x32 Dazed, 0x33 OffBalance, 0x4E CrouchAfterGetUp, 0x4F GetUp, 0x50 GrappleAttempt, 0xA5 RunToSidePoint, 0xAE OnLadder, 0xB1 OnLadderTop
- Animations:
  - 12564: idle fighting pose, then looking left and then right, then back to idle

### 0x31 LyingDown

- Handler `state_31_down` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `state_37_flipped`, `state_39_pickup_defender`, `state_47_ground_grappled`, `state_63_hit_while_down`, `state_79_dive`, `taunt_stir_check`, `wrestler_settle_pose`
- Moves to (in the handler itself): 0x4F GetUp, 0x99 RollToRingSide
- Animations:
  - 12106 (untagged)
  - 12107: prone and quickly rolling to dodge an aerial attack
  - 12108: 12107 but to the left
  - 12877 (untagged)
  - 12878 (untagged)

### 0x32 Dazed

- Handler `state_32_dazed` (confirmed, name from code, validated: recording)
- Entered from: `state_30_settle`, `state_98_spun`, `wrestler_settle_pose`
- Moves to (in the handler itself): -
- Animations:
  - 12556: dazed, idle, happens when lifted up from ground but dont yet have control
  - 12557: waking up from leaning on ropes, doing a comical head smack to shake off daze
  - 12558: leaning on ropes, injured, leaning forward
  - 12559: getting up from leaning on ropes

### 0x33 OffBalance

- Handler `state_33_off_balance` (confirmed, name from recording+code+earlier_game, validated: recording)
- Entered from: `state_30_settle`, `wrestler_settle_pose`
- Moves to (in the handler itself): 0x01 Standing
- Animations:
  - 12562: shaking head in daze, crouching slightly, trying to recover
  - 12563: 12562 continued up to fighting stance

### 0x34 HeldUpsideDown

- Handler `state_34_held_upside_down` (likely, name from tag+code, validated: none)
- Entered from: `state_3F_corner_reversal`, `wrestler_settle_pose`
- Moves to (in the handler itself): -
- Animations:
  - 12076: being held upside down
  - 12081: being dropped off of something, landing akwardly

### 0x35 KnockedBack

- Handler `state_35_knocked_back` (confirmed, name from tag+code, validated: recording)
- Entered from: `run_collide`, `run_step`, `state_05_run_collide_hit`, `state_2D_knocked_down`, `strike_land`
- Moves to (in the handler itself): 0x17 DrapedOverRopes, 0x18 SlumpedInCorner, 0x70 KnockedOverTopRope, 0xC1 HitCageWall

### 0x36 FlipDownedOpponentAttacker

- Handler `state_36_cover_approach` (confirmed, name from code, validated: recording)
- Entered from: `input_c_left_held`, `state_46_ground_grapple_approach`
- Moves to (in the handler itself): -
- Animations:
  - 12168: get into a crouch

### 0x37 FlipDownedOpponentDefender

- Handler `state_37_flipped` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `input_c_left_held`, `state_46_ground_grapple_approach`
- Moves to (in the handler itself): 0x31 LyingDown

### 0x38 PickUpDownedOpponentAttacker

- Handler `state_38_pickup_attacker` (confirmed, name from tag+code+earlier_game, validated: recording)
- Entered from: `input_r`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x39 PickUpDownedOpponentDefender

- Handler `state_39_pickup_defender` (confirmed, name from tag+code+earlier_game, validated: recording)
- Entered from: `input_r`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation, 0x31 LyingDown, 0x5F CarryMoveAttacker, 0x60 CarryMoveDefender
- Animations:
  - 11910: being grappled in a squat

### 0x3A CornerPullDownAttacker

- Handler `state_3A_pull_down` (likely, name from tag+code, validated: none)
- Entered from: `input_r`
- Moves to (in the handler itself): -
- Animations:
  - 12066: pulling something back from head level
  - 12068: moving or pulling something down from head or chest level

### 0x3B CornerPullDownDefender

- Handler `state_3B_pair_receiver` (likely, name from code, validated: none)
- Entered from: `input_r`
- Moves to (in the handler itself): -

### 0x3C CornerPlaceOnTopAttacker

- Handler `state_3C_place_up` (likely, name from tag+code, validated: none)
- Entered from: `input_c_left_held`, `input_l`
- Moves to (in the handler itself): -
- Animations:
  - 12070: adjusting or arrangin something chest height
  - 12072: placing or moving someone or something chest high

### 0x3D CornerPlaceOnTopDefender

- Handler `state_3B_pair_receiver` (likely, name from code, validated: none)
- Entered from: `input_c_left_held`, `input_l`
- Moves to (in the handler itself): -

### 0x3E LockupCornerHangFlipAttacker

- Handler `state_3E_corner_hang_flip` (likely, name from tag+code, validated: none)
- Entered from: `lockup_input`, `state_3F_corner_reversal`
- Moves to (in the handler itself): -
- Animations:
  - 12074: being lifted up onto something chest height
  - 12083: fighting someone in corner but they flip you and swap places

### 0x3F LockupCornerHangFlipDefender

- Handler `state_3F_corner_reversal` (likely, name from tag+code, validated: none)
- Entered from: `lockup_input`, `state_3F_corner_reversal`
- Moves to (in the handler itself): 0x34 HeldUpsideDown, 0x3E LockupCornerHangFlipAttacker, 0x3F LockupCornerHangFlipDefender
- Animations:
  - 12082: stuck against corner or wall but reversing and throwing the person in front of you there instead

### 0x40 YankDownAttacker

- Handler `state_40_yank_down` (likely, name from tag+code, validated: none)
- Entered from: `grapple_attempt_resolve`, `input_l`, `input_r`
- Moves to (in the handler itself): -
- Animations:
  - 12077: yanking something down from chest level, throwing or disarding onto ground

### 0x41 YankDownDefender

- Handler `state_3B_pair_receiver` (likely, name from code, validated: none)
- Entered from: `grapple_attempt_resolve`, `input_l`, `input_r`
- Moves to (in the handler itself): -

### 0x42 CoverFromStanding

- Handler `state_42_cover_from_standing` (confirmed, name from recording+code+earlier_game, validated: recording)
- Entered from: `input_l`
- Moves to (in the handler itself): -

### 0x43 PinStartDefender

- Handler `state_43_pin_start` (confirmed, name from recording+code, validated: recording)
- Entered from: `input_l`
- Moves to (in the handler itself): 0x44 PinAttacker, 0x45 PinDefender

### 0x44 PinAttacker

- Handler `state_44_pin_attacker` (confirmed, name from code, validated: recording)
- Entered from: `state_43_pin_start`, `state_79_dive`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation
- Animations:
  - 12268: on all fours, dazed, idle
  - 12298: same as 12268 but offset somehow

### 0x45 PinDefender

- Handler `state_45_pin_defender` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `state_43_pin_start`, `state_79_dive`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation
- Animations:
  - 12901 (untagged)

### 0x46 GroundGrappleAttacker

- Handler `state_46_ground_grapple_approach` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `input_stir`, `state_47_ground_grappled`
- Moves to (in the handler itself): 0x36 FlipDownedOpponentAttacker, 0x37 FlipDownedOpponentDefender
- Animations:
  - 12326: lifting supine opponent up by left arm
  - 12334: picking supine opponent up by right arm
  - 12342: picking prone opponent up by right arm
  - 12350: picking prone opponent up by left arm

### 0x47 GroundGrappleDefender

- Handler `state_47_ground_grappled` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `input_stir`, `state_47_ground_grappled`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation, 0x31 LyingDown, 0x46 GroundGrappleAttacker, 0x47 GroundGrappleDefender

### 0x48 GroundHoldAttacker

- Handler `state_48_hold` (confirmed, name from recording+code, validated: recording)
- Entered from: `move_chain_check`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x49 GroundHoldDefender

- Handler `state_49_held` (confirmed, name from recording+code+earlier_game, validated: recording)
- Entered from: `move_chain_check`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x4A PinFromMoveAttacker

- Handler `state_44_pin_attacker` (confirmed, name from code, validated: recording)
- Entered from: `move_chain_check`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation
- Animations:
  - 12268: on all fours, dazed, idle
  - 12298: same as 12268 but offset somehow

### 0x4B PinFromMoveDefender

- Handler `state_45_pin_defender` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `move_chain_check`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation
- Animations:
  - 12901 (untagged)

### 0x4C Blocking

- Handler `state_4C_block` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `dive_counter`, `input_r`, `state_4D_block_hit`, `state_AE_ladder_control`
- Moves to (in the handler itself): 0x01 Standing, 0xB1 OnLadderTop
- Animations:
  - 12105 (untagged)
  - 12990: 12989 but blocking maybe, one hand up

### 0x4D BlockHit

- Handler `state_4D_block_hit` (confirmed, name from tag+code, validated: recording)
- Entered from: `run_collide`, `strike_land`
- Moves to (in the handler itself): 0x4C Blocking
- Animations:
  - 12990: 12989 but blocking maybe, one hand up
  - 12991: 12991 but small twitching

### 0x4E CrouchAfterGetUp

- Handler `state_4E` (confirmed, name from tag+recording+code, validated: recording)
- Entered from: `state_30_settle`
- Moves to (in the handler itself): 0x1B Taunt
- Animations:
  - 12157: stand from crouch
  - 12171: idly crouching, ready

### 0x4F GetUp

- Handler `state_4F_get_up` (confirmed, name from tag+recording+code, validated: recording)
- Entered from: `state_30_settle`, `state_31_down`
- Moves to (in the handler itself): 0x1B Taunt, 0x25 GetUpAttack, 0x50 GrappleAttempt
- Animations:
  - 12157: stand from crouch
  - 12171: idly crouching, ready
  - 12172: doing a cool dodge roll backwards from crouch

### 0x50 GrappleAttempt

- Handler `state_50_grapple_attempt` (confirmed, name from recording, validated: recording)
- Entered from: `get_up_finish`, `input_a`, `input_stick`, `run_inputs`, `state_22_strike`, `state_30_settle`, `state_4F_get_up`
- Moves to (in the handler itself): 0x22 Strike
- Animations:
  - 11794: walking along apron, holding ropes
  - 11894: grapple attempt from a crouching position

### 0x51 LockupAttacker

- Handler `state_51_grapple_attacker` (confirmed, name from recording, validated: recording)
- Entered from: `grapple_start_pair`, `move_chain_check`, `state_52_grapple_defender`
- Moves to (in the handler itself): 0x55 MoveAttacker
- Animations:
  - 11905: normal grapple hold, i think as the aggressor
  - 11909: squating rear grapple
  - 11910: being grappled in a squat
  - 11929 (untagged)
  - 11933: backing up warily and then countering something with a grapple
  - 12099: hoist someone you have grappled into the corner onto the turnbuckle seated and the climb up onto them
  - 12101: same as 12101 but seemingly picking up someone heavier
  - 12531: standing and hit

### 0x52 LockupDefender

- Handler `state_52_grapple_defender` (confirmed, name from recording, validated: recording)
- Entered from: `grapple_start_pair`, `move_chain_check`, `state_52_grapple_defender`
- Moves to (in the handler itself): 0x51 LockupAttacker, 0x52 LockupDefender, 0x55 MoveAttacker, 0x56 MoveDefender
- Animations:
  - 11909: squating rear grapple

### 0x55 MoveAttacker

- Handler `state_55_move_attacker` (confirmed, name from recording, validated: recording)
- Entered from: `move_chain_check`, `state_51_grapple_attacker`, `state_52_grapple_defender`, `state_56_move_defender`, `state_5A_move_follow_up_defender`
- Moves to (in the handler itself): -

### 0x56 MoveDefender

- Handler `state_56_move_defender` (confirmed, name from recording, validated: recording)
- Entered from: `move_chain_check`, `state_52_grapple_defender`, `state_56_move_defender`, `state_59_move_walk_attacker`
- Moves to (in the handler itself): 0x55 MoveAttacker, 0x56 MoveDefender

### 0x59 MoveFollowUpWalkAttacker

- Handler `state_59_move_walk_attacker` (likely, name from code, validated: none)
- Entered from: `lockup_input`, `move_follow_up`
- Moves to (in the handler itself): 0x56 MoveDefender

### 0x5A MoveFollowUpDefender

- Handler `state_5A_move_follow_up_defender` (likely, name from code, validated: none)
- Entered from: `lockup_input`, `move_follow_up`
- Moves to (in the handler itself): 0x55 MoveAttacker

### 0x5B CatchWhippedRunnerAttacker

- Handler `state_5B_counter_runner` (confirmed, name from recording+code, validated: recording)
- Entered from: `grapple_attempt_resolve`
- Moves to (in the handler itself): -

### 0x5C CatchWhippedRunnerDefender

- Handler `state_5C_runner_countered` (confirmed, name from recording+code, validated: recording)
- Entered from: `grapple_attempt_resolve`
- Moves to (in the handler itself): -

### 0x5D ChainMoveAttacker

- Handler `state_5D_chain_move` (likely, name from code, validated: none)
- Entered from: `move_chain_check`, `state_5E_chain_move_defender`
- Moves to (in the handler itself): -

### 0x5E ChainMoveDefender

- Handler `state_5E_chain_move_defender` (likely, name from code, validated: none)
- Entered from: `move_chain_check`, `state_5E_chain_move_defender`
- Moves to (in the handler itself): 0x5D ChainMoveAttacker, 0x5E ChainMoveDefender

### 0x5F CarryMoveAttacker

- Handler `state_5F_carry_move` (confirmed, name from code, validated: recording)
- Entered from: `move_chain_check`, `state_39_pickup_defender`, `state_82_carried`
- Moves to (in the handler itself): -

### 0x60 CarryMoveDefender

- Handler `state_60_carry_move_defender` (confirmed, name from code, validated: recording)
- Entered from: `move_chain_check`, `state_39_pickup_defender`, `state_82_carried`
- Moves to (in the handler itself): -

### 0x61 BareHandedGroundAttack

- Handler `state_28_weapon_ground_attack` (confirmed, name from recording+code, validated: recording)
- Entered from: `input_cup_opponent`
- Moves to (in the handler itself): 0x63 HitWhileDown

### 0x62 RunningGroundAttack

- Handler `state_28_weapon_ground_attack` (confirmed, name from recording+code, validated: recording)
- Entered from: `run_attack_input`
- Moves to (in the handler itself): 0x63 HitWhileDown

### 0x63 HitWhileDown

- Handler `state_63_hit_while_down` (confirmed, name from code, validated: recording)
- Entered from: `dive_land_hit`, `state_28_weapon_ground_attack`, `state_79_dive`
- Moves to (in the handler itself): 0x31 LyingDown
- Animations:
  - 12204: knocked down from a seated position
  - 12205: hit and more slowly falling backwards form a seated position
  - 12218: hit lightly while seated, head snapping back a bit, but not moving otherwise
  - 12219: seated and maybe hit from behind, reacting lightly
  - 12229: on all fours and then knocked fully prone
  - 12230: 12229 but a bit faster and more violent
  - 12243: hit lightly while on all fours
  - 12244: hit hard while on all fours
  - 12901 (untagged)
  - 12902 (untagged)
  - 12903 (untagged)
  - 12904 (untagged)
  - 12905 (untagged)
  - 12906 (untagged)

### 0x64 StrikeCounterAttacker

- Handler `state_64_counter_strike` (confirmed, name from code, validated: recording)
- Entered from: `move_chain_check`, `strike_counter_check`
- Moves to (in the handler itself): -

### 0x65 StrikeCounterDefender

- Handler `state_65_strike_countered` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `move_chain_check`, `strike_counter_check`
- Moves to (in the handler itself): -

### 0x66 WeaponTakeAwayAttacker

- Handler `state_66_counter_b` (confirmed, name from code, validated: recording)
- Entered from: `strike_counter_check`
- Moves to (in the handler itself): -

### 0x67 WeaponTakeAwayDefender

- Handler `state_67_counter_b_taken` (confirmed, name from code, validated: recording)
- Entered from: `strike_counter_check`
- Moves to (in the handler itself): -

### 0x68 DiveDodge

- Handler `state_68_dive_dodge` (likely, name from tag+code, validated: none)
- Entered from: `dive_counter`, `strike_counter_check`
- Moves to (in the handler itself): -
- Animations:
  - 11887: dodge with a roll and turn

### 0x69 CaughtLegHolder

- Handler `state_69_catch_holder` (confirmed, name from code, validated: recording)
- Entered from: `state_6A_catch_held`, `strike_counter_check`
- Moves to (in the handler itself): -
- Animations:
  - 11888: holding a caught kick

### 0x6A CaughtLegHeld

- Handler `state_6A_catch_held` (confirmed, name from code, validated: recording)
- Entered from: `state_6A_catch_held`, `strike_counter_check`
- Moves to (in the handler itself): 0x69 CaughtLegHolder, 0x6A CaughtLegHeld
- Animations:
  - 11889: having your kick caught and held, awkwardly balancing on one leg

### 0x6B GrappleEvade

- Handler `state_6B_grapple_evade` (confirmed, name from tag+code, validated: recording)
- Entered from: `input_l`
- Moves to (in the handler itself): -
- Animations:
  - 11877: dodge backwards, from an L press I think
  - 11878: visually the same as 11877

### 0x6C GrappleDeflectAttacker

- Handler `state_6C_grapple_deflect` (confirmed, name from code, validated: recording)
- Entered from: `grapple_attempt_resolve`
- Moves to (in the handler itself): -
- Animations:
  - 11881: grapple deflection

### 0x6D GrappleDeflectDefender

- Handler `state_6D_grapple_deflected` (confirmed, name from code, validated: recording)
- Entered from: `grapple_attempt_resolve`
- Moves to (in the handler itself): -

### 0x6E DropDown

- Handler `state_6E_drop_down` (confirmed, name from tag+recording+code, validated: recording)
- Entered from: `input_c_up`, `run_exit_check`, `state_01_stand`, `state_92_illegal_return`, `state_96_leave_after_fall`, `state_A4_illegal_leave`
- Moves to (in the handler itself): -
- Animations:
  - 11827: standing on apron, letting go of ropes and running quickly down stairs
  - 11828: same as 11827 but running the left
  - 12128: dropping down off apron from rope hold in a controlled manner
  - 13017: drop off something

### 0x6F ClimbOnto

- Handler `state_6F_climb_onto` (confirmed, name from tag+recording+code, validated: recording)
- Entered from: `input_c_up`, `state_01_stand`, `state_7E_walk_to_climb`, `state_92_illegal_return`
- Moves to (in the handler itself): 0x01 Standing
- Animations:
  - 11824: about to start long stair climb in 11825
  - 12805: climb down and drop off cage
  - 13016: climb onto something

### 0x70 KnockedOverTopRope

- Handler `state_70_over_ropes` (confirmed, name from recording+code, validated: recording)
- Entered from: `dive_land_hit`, `run_collide`, `wrestlers_knock_off_apron`, `run_step`, `state_2D_knocked_down`, `state_35_knocked_back`, `strike_land`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x71 RunningMoveOffTheSide

- Handler `state_71_running_target_move` (likely, name from code, validated: none)
- Entered from: `run_inputs`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x72 RopeTaunt

- Handler `state_72_rope_taunt` (likely, name from tag+code, validated: none)
- Entered from: `input_apron_moves`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation
- Animations:
  - 12104: step up onto ropes and taunt someone outside of the ring

### 0x73 ApronMove

- Handler `state_73_apron_move` (likely, name from code, validated: none)
- Entered from: `input_apron_moves`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x74 AerialAttackAtDownedOpponent

- Handler `state_73_apron_move` (likely, name from code, validated: none)
- Entered from: `input_climb_turnbuckle`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x75 ApronDiveMove271

- Handler `state_75_apron_dive` (confirmed, name from code, validated: recording)
- Entered from: `input_apron_moves`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x76 ApronDiveMove272

- Handler `state_75_apron_dive` (confirmed, name from code, validated: recording)
- Entered from: `run_inputs`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x77 ApronToRingMove

- Handler `state_77_apron_to_ring_move` (likely, name from code, validated: none)
- Entered from: `input_apron_moves`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x78 RunningFlyingMove

- Handler `state_78_running_move` (likely, name from code, validated: none)
- Entered from: `run_inputs`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0x79 TurnbuckleDiveMoves256And257

- Handler `state_79_dive` (confirmed, name from code, validated: recording)
- Entered from: `state_B8_ladder_climb_top`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation, 0x31 LyingDown, 0x44 PinAttacker, 0x45 PinDefender, 0x63 HitWhileDown

### 0x7A TurnbuckleDiveMoves263And264

- Handler `state_79_dive` (confirmed, name from code, validated: recording)
- Entered from: `state_B8_ladder_climb_top`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation, 0x31 LyingDown, 0x44 PinAttacker, 0x45 PinDefender, 0x63 HitWhileDown

### 0x7B TurnbuckleDiveMoves261And262

- Handler `state_79_dive` (confirmed, name from code, validated: recording)
- Entered from: `state_B8_ladder_climb_top`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation, 0x31 LyingDown, 0x44 PinAttacker, 0x45 PinDefender, 0x63 HitWhileDown

### 0x7C TurnbuckleDiveMove279

- Handler `state_79_dive` (confirmed, name from code, validated: recording)
- Entered from: `state_B8_ladder_climb_top`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation, 0x31 LyingDown, 0x44 PinAttacker, 0x45 PinDefender, 0x63 HitWhileDown

### 0x7D TurnbuckleDiveMove280

- Handler `state_79_dive` (confirmed, name from code, validated: recording)
- Entered from: `state_B8_ladder_climb_top`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation, 0x31 LyingDown, 0x44 PinAttacker, 0x45 PinDefender, 0x63 HitWhileDown

### 0x7E WalkToClimb

- Handler `state_7E_walk_to_climb` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to (in the handler itself): 0x6F ClimbOnto

### 0x7F RearLiftAttacker

- Handler `state_7F_rear_lift` (confirmed, name from code, validated: recording)
- Entered from: `grapple_start_pair`, `lockup_input`
- Moves to (in the handler itself): -
- Animations:
  - 12635: hooked foward onto ropes or corner
  - 12637: idly dazed, hooked forward onto ropes or corner
  - 12639: leaving 12637 to go back into idle apron state, holding ropes
  - 12641: put into forward hooked position, both arms slung onto something
  - 12643: same as 12637 roughly
  - 12645: leaving 12645 to then stand in normal fighitng pose
  - 12647: breaking from some kind of grapple

### 0x80 RearLiftDefender

- Handler `state_80_carried_escape` (confirmed, name from code, validated: recording)
- Entered from: `grapple_start_pair`, `lockup_input`
- Moves to (in the handler itself): -
- Animations:
  - 12640: big dodge to the right
  - 12642: struggling when held from behind
  - 12646: breaking out of grappled from behind maybe
  - 12648: dodging from being held by rolling to the right

### 0x81 CarryAttacker

- Handler `state_81_carry` (likely, name from code, validated: none)
- Entered from: `lockup_input`
- Moves to (in the handler itself): -
- Animations:
  - 12651: lifting someone from behind onto shoulders
  - 12653: idly carrying opponent on shoulders
  - 12655: dropping someone off shoulders
  - 12657 (untagged)
  - 12661: was carrying someone on shoulders but they escaped backwards, then turning to face them surprised
  - 12663: someone on shoulders was hit off so you let them go forward
  - 12665: trying to carry someone on shoulders but theyre too heavy so you fall backwards

### 0x82 CarryDefender

- Handler `state_82_carried` (likely, name from code, validated: none)
- Entered from: `lockup_input`
- Moves to (in the handler itself): 0x5F CarryMoveAttacker, 0x60 CarryMoveDefender
- Animations:
  - 12652: being lifted from behind onto shoulders
  - 12654: being carried on shoulders
  - 12656: being dropped from someones shoulders
  - 12658: escaping a shoulder carry, landing behind them
  - 12662: knocked off someones shoulders
  - 12664: carried on shoudlers but hit hard so you flip forward off of their shoulders
  - 12666: someone tries to carry you on their shoulders but youre too heavy so they drop you back down

### 0x83 DoubleTeamFirstAttacker

- Handler `state_83_double_team_a` (confirmed, name from code, validated: recording)
- Entered from: `double_team_grapple_start`, `grapple_attempt_resolve`
- Moves to (in the handler itself): -

### 0x84 DoubleTeamPartner

- Handler `state_84_double_team_b` (confirmed, name from code, validated: recording)
- Entered from: `double_team_grapple_start`, `grapple_attempt_resolve`
- Moves to (in the handler itself): -

### 0x85 DoubleTeamVictim

- Handler `state_85_double_team_victim` (confirmed, name from code, validated: recording)
- Entered from: `double_team_grapple_start`, `grapple_attempt_resolve`
- Moves to (in the handler itself): -

### 0x86 GrappleFromFloorAttacker

- Handler `state_86_floor_grapple_attacker` (likely, name from code, validated: none)
- Entered from: `grapple_start_pair`, `strike_counter_check`
- Moves to (in the handler itself): -

### 0x87 GrappleFromFloorDefender

- Handler `state_87_pulled_from_above` (likely, name from code, validated: none)
- Entered from: `grapple_start_pair`, `strike_counter_check`
- Moves to (in the handler itself): -

### 0x88 CatchFlyerAttacker

- Handler `state_88_catch_flyer` (likely, name from code, validated: none)
- Entered from: `grapple_attempt_resolve`
- Moves to (in the handler itself): -

### 0x89 CatchFlyerDefender

- Handler `state_89_caught_flying` (likely, name from code, validated: none)
- Entered from: `grapple_attempt_resolve`
- Moves to (in the handler itself): -

### 0x8A CrowdWeaponGrab

- Handler `state_8A_crowd_weapon_grab` (confirmed, name from code, validated: recording)
- Entered from: `input_weapon_grab`
- Moves to (in the handler itself): -
- Animations:
  - 12374: grab weapon from over crowd barrier
  - 13062 (untagged)

### 0x8B BigWeaponDrop

- Handler `state_8B_weapon_drop` (confirmed, name from tag+code, validated: recording)
- Entered from: `input_a`, `input_l`, `input_r`
- Moves to (in the handler itself): -
- Animations:
  - 12390: holding weapon two handed, some kinda transition state

### 0x8C LiftObject

- Handler `state_8C_lift_object` (confirmed, name from code, validated: recording)
- Entered from: `input_weapon_grab`, `input_weapon_use`
- Moves to (in the handler itself): -
- Animations:
  - 12379: pick up weapon
  - 12962: starting to lift a big thing that is wait high

### 0x8D LadderSetUp

- Handler `state_8D_ladder_set_up` (confirmed, name from code, validated: recording)
- Entered from: `input_weapon_grab_zone`, `input_weapon_use`
- Moves to (in the handler itself): -
- Animations:
  - 12965 (untagged)
  - 12966 (untagged)

### 0x8E ObjectPairedMove

- Handler `state_8E_object_pair_move` (likely, name from code, validated: none)
- Entered from: `input_weapon_grab_zone`
- Moves to (in the handler itself): -

### 0x8F WeaponThrow

- Handler `state_8F_weapon_throw` (confirmed, name from code, validated: recording)
- Entered from: `input_weapon_use`
- Moves to (in the handler itself): -

### 0x90 HitHoldingBigWeapon

- Handler `state_90_hit_holding_weapon` (confirmed, name from tag+code, validated: recording)
- Entered from: `strike_counter_check`
- Moves to (in the handler itself): -
- Animations:
  - 12458: hit while holding two handed weapon
  - 12459: hit a little harder than 12458
  - 12460: throwing while jumping maybe

### 0x91 WeaponPickup

- Handler `state_91_weapon_pickup` (likely, name from code, validated: none)
- Entered from: `input_weapon_grab_zone`
- Moves to (in the handler itself): -
- Animations:
  - 11901: grabbing weapon, I think from over the crowd barrier

### 0x92 IllegalManReturn

- Handler `state_92_illegal_return` (confirmed, name from recording+code+earlier_game, validated: recording)
- Entered from: `state_01_stand`
- Moves to (in the handler itself): 0x01 Standing, 0x6E DropDown, 0x6F ClimbOnto

### 0x93 TagReceived

- Handler `state_93_tag_received` (confirmed, name from tag+recording+code, validated: recording)
- Entered from: `tag_exchange`
- Moves to (in the handler itself): 0x0A TurnbucklePerch
- Animations:
  - 12092: waiting up on the corner in a squat, ready to pounce maybe
  - 12923 (untagged)
  - 12926 (untagged)
  - 12927 (untagged)

### 0x94 TagOut

- Handler `state_94_tag_out` (confirmed, name from tag+recording+code, validated: recording)
- Entered from: `tag_exchange`
- Moves to (in the handler itself): -
- Animations:
  - 12924: big smack at air

### 0x95 ApronPartnerWaiting

- Handler `state_95_apron_partner` (likely, name from tag+recording+code+earlier_game, validated: none)
- Entered from: `illegal_man_leave`
- Moves to (in the handler itself): 0x01 Standing, 0x0A TurnbucklePerch
- Animations:
  - 12092: waiting up on the corner in a squat, ready to pounce maybe
  - 12919 (untagged)
  - 12920 (untagged)
  - 12921: taunt while balancing on ledge
  - 12922: taunt back while balancing on ledge

### 0x96 LeaveAfterFall

- Handler `state_96_leave_after_fall` (likely, name from code, validated: none)
- Entered from: `state_01_stand`
- Moves to (in the handler itself): 0x6E DropDown

### 0x97 SpinDazedOpponentAttacker

- Handler `state_97_spin_dazed` (confirmed, name from code, validated: recording)
- Entered from: `input_c_left_held`, `input_l`
- Moves to (in the handler itself): -

### 0x98 SpinDazedOpponentDefender

- Handler `state_98_spun` (confirmed, name from code, validated: recording)
- Entered from: `input_c_left_held`, `input_l`
- Moves to (in the handler itself): 0x01 Standing, 0x32 Dazed

### 0x99 RollToRingSide

- Handler `state_99_roll` (likely, name from code, validated: none)
- Entered from: `state_31_down`
- Moves to (in the handler itself): -
- Animations:
  - 12139: rolling the the right
  - 12140: rolling to the left

### 0x9A RunOffEdge

- Handler `state_9A_climb` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `run_exit_check`
- Moves to (in the handler itself): -
- Animations:
  - 11852: exiting run to slide quickly under the ropes to the outside
  - 11853: exiting a run to slide up onto the ring, under the ropes
  - 11855: stepping between the ropes to enter the idle animation holding the ropes from the apron
  - 11857: climbing up into idle apron rope holding animation
  - 13018 (untagged)
  - 13019 (untagged)

### 0x9B RunOntoRaisedPlace

- Handler `state_9A_climb` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `run_exit_check`
- Moves to (in the handler itself): -
- Animations:
  - 11852: exiting run to slide quickly under the ropes to the outside
  - 11853: exiting a run to slide up onto the ring, under the ropes
  - 11855: stepping between the ropes to enter the idle animation holding the ropes from the apron
  - 11857: climbing up into idle apron rope holding animation
  - 13018 (untagged)
  - 13019 (untagged)

### 0x9C GrappleFromFloorToApronAttacker

- Handler `state_9C_floor_to_apron_grapple` (likely, name from code, validated: none)
- Entered from: `grapple_start_pair`
- Moves to (in the handler itself): -

### 0x9D GrappleFromFloorToApronDefender

- Handler `state_9D_floor_to_apron_grappled` (likely, name from code, validated: none)
- Entered from: `grapple_start_pair`
- Moves to (in the handler itself): -

### 0x9E LeapfrogRunner

- Handler `state_9E_leapfrog` (confirmed, name from code, validated: recording)
- Entered from: `input_run`
- Moves to (in the handler itself): -
- Animations:
  - 11979: leaping over someone on the ground, but turning to face them during the descent

### 0x9F SideStepRunner

- Handler `state_9F_run_dodge` (likely, name from code, validated: none)
- Entered from: `run_collide`
- Moves to (in the handler itself): 0x03 Running
- Animations:
  - 11980: jumping over something

### 0xA0 RunningGrappleAttacker

- Handler `state_A0_running_grapple_attacker` (confirmed, name from code, validated: recording)
- Entered from: `grapple_start_pair`
- Moves to (in the handler itself): -

### 0xA1 RunningGrappleDefender

- Handler `state_A1_running_grapple_defender` (confirmed, name from code, validated: recording)
- Entered from: `grapple_start_pair`
- Moves to (in the handler itself): -

### 0xA3 RunIn

- Handler `state_A3_run_in` (likely, name from code, validated: none)
- Entered from: `match_init_wrestlers`, `run_in_check`, `run_in_try`
- Moves to (in the handler itself): -

### 0xA4 IllegalManLeave

- Handler `state_A4_illegal_leave` (likely, name from code, validated: none)
- Entered from: `state_01_stand`
- Moves to (in the handler itself): 0x6E DropDown

### 0xA5 RunToSidePoint

- Handler `state_A5_run_to_side` (likely, name from code, validated: none)
- Entered from: `state_30_settle`
- Moves to (in the handler itself): 0x03 Running

### 0xA6 RefereeCount

- Handler `state_A6_referee_count` (likely, name from code, validated: none)
- Entered from: `input_c_left`
- Moves to (in the handler itself): -
- Animations:
  - 12168: get into a crouch
  - 12933 (untagged)
  - 12934 (untagged)
  - 12935 (untagged)
  - 12936 (untagged)
  - 12937 (untagged)
  - 12938 (untagged)
  - 12939 (untagged)
  - 12940 (untagged)
  - 12956 (untagged)

### 0xA7 RefereeAtHold

- Handler `state_A7_referee_at_hold` (likely, name from tag+code, validated: none)
- Entered from: `input_c_left`
- Moves to (in the handler itself): -
- Animations:
  - 12168: get into a crouch

### 0xA8 GuestRefereeCountOut

- Handler `state_A8_referee_countout` (likely, name from code, validated: none)
- Entered from: `input_c_left_held`, `state_A8_referee_countout`
- Moves to (in the handler itself): 0xA8 GuestRefereeCountOut
- Animations:
  - 12955 (untagged)
  - 12957 (untagged)

### 0xA9 GuestRefereeCall

- Handler `state_A9_referee_call` (likely, name from code, validated: none)
- Entered from: `input_c_left_held`
- Moves to (in the handler itself): -
- Animations:
  - 12957 (untagged)

### 0xAA LadderGetOn

- Handler `state_AA_ladder_climb` (confirmed, name from tag+code, validated: recording)
- Entered from: `input_ladder_climb`
- Moves to (in the handler itself): 0x01 Standing
- Animations:
  - 12967: start ladder climb

### 0xAB LadderGetOff

- Handler `state_AB_ladder_off` (likely, name from tag+code, validated: none)
- Entered from: `state_AE_ladder_control`
- Moves to (in the handler itself): -
- Animations:
  - 12968: get down off ladder

### 0xAC LadderClimbUp

- Handler `state_AC_ladder_up` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_AE_ladder_control`
- Moves to (in the handler itself): -
- Animations:
  - 12969: climb up a step

### 0xAD LadderClimbDown

- Handler `state_AD_ladder_down` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_AE_ladder_control`
- Moves to (in the handler itself): -
- Animations:
  - 12970: climb down a step

### 0xAE OnLadder

- Handler `state_AE_ladder_control` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_30_settle`
- Moves to (in the handler itself): 0x4C Blocking, 0xAB LadderGetOff, 0xAC LadderClimbUp, 0xAD LadderClimbDown, 0xAF LadderClimbToTop, 0xB0 LadderLeaveTop, 0xB6 LadderJumpOff, 0xB7 LadderTopStrike, 0xB8 LadderClimbToDive, 0xB9 LadderRungStrike, 0xBD LadderReachForPrize
- Animations:
  - 12971: idle on ladder
  - 12989: idle near top of ladder maybe

### 0xAF LadderClimbToTop

- Handler `state_AF_ladder_top` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_AE_ladder_control`
- Moves to (in the handler itself): -
- Animations:
  - 12987: reaching near top of ladder maybe

### 0xB0 LadderLeaveTop

- Handler `state_B0_ladder_top_leave` (likely, name from tag+code, validated: none)
- Entered from: `state_AE_ladder_control`
- Moves to (in the handler itself): -
- Animations:
  - 12988: climbing down

### 0xB1 OnLadderTop

- Handler `state_AE_ladder_control` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_30_settle`, `state_4C_block`, `state_B8_ladder_climb_top`, `state_BD_ladder_grab_prize`
- Moves to (in the handler itself): 0x4C Blocking, 0xAB LadderGetOff, 0xAC LadderClimbUp, 0xAD LadderClimbDown, 0xAF LadderClimbToTop, 0xB0 LadderLeaveTop, 0xB6 LadderJumpOff, 0xB7 LadderTopStrike, 0xB8 LadderClimbToDive, 0xB9 LadderRungStrike, 0xBD LadderReachForPrize
- Animations:
  - 12971: idle on ladder
  - 12989: idle near top of ladder maybe

### 0xB2 LadderHit

- Handler `state_B2_ladder_knocked` (confirmed, name from code, validated: recording)
- Entered from: `dive_land_hit`, `run_collide`, `strike_land`
- Moves to (in the handler itself): 0xB3 LadderFallOff
- Animations:
  - 12978 (untagged)
  - 12995 (untagged)

### 0xB3 LadderFallOff

- Handler `state_B3_ladder_fall` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_B2_ladder_knocked`
- Moves to (in the handler itself): -
- Animations:
  - 12979: knocked of ladder
  - 12984: falling off lader

### 0xB4 LadderPullOffAttacker

- Handler `state_B4_ladder_pull_off` (confirmed, name from tag+code, validated: recording)
- Entered from: `grapple_start_pair`
- Moves to (in the handler itself): -
- Animations:
  - 12982: grabbing and smashing something down, maybe a person off ladder
  - 12983: one handed pull down

### 0xB5 LadderPullOffDefender

- Handler `state_B3_ladder_fall` (confirmed, name from tag+code, validated: recording)
- Entered from: `grapple_start_pair`
- Moves to (in the handler itself): -
- Animations:
  - 12979: knocked of ladder
  - 12984: falling off lader

### 0xB6 LadderJumpOff

- Handler `state_B6_ladder_jump` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_AE_ladder_control`
- Moves to (in the handler itself): -
- Animations:
  - 12972: start to jump off ladder
  - 12973: static pose with hands out and legs balanced
  - 12974: small duck after hands up

### 0xB7 LadderTopStrike

- Handler `state_B7_ladder_strike` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_AE_ladder_control`, `state_BA_ladder_top_shove`
- Moves to (in the handler itself): -
- Animations:
  - 12992: punch across top of ladder

### 0xB8 LadderClimbToDive

- Handler `state_B8_ladder_climb_top` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_AE_ladder_control`
- Moves to (in the handler itself): 0x79 TurnbuckleDiveMoves256And257, 0x7A TurnbuckleDiveMoves263And264, 0x7B TurnbuckleDiveMoves261And262, 0x7C TurnbuckleDiveMove279, 0x7D TurnbuckleDiveMove280, 0xB1 OnLadderTop
- Animations:
  - 12996: climb to very top of ladder

### 0xB9 LadderRungStrike

- Handler `state_B9_ladder_mid_strike` (likely, name from code, validated: none)
- Entered from: `state_AE_ladder_control`
- Moves to (in the handler itself): -

### 0xBA LadderTopShove

- Handler `state_BA_ladder_top_shove` (likely, name from tag+code, validated: none)
- Entered from: `strike_counter_check`
- Moves to (in the handler itself): 0xB7 LadderTopStrike
- Animations:
  - 12993: shove from across top of ladder

### 0xBB LadderTopYank

- Handler `state_BB_ladder_top_yank` (likely, name from tag+code, validated: none)
- Entered from: `strike_counter_check`
- Moves to (in the handler itself): -
- Animations:
  - 12994: yank from top of ladder

### 0xBC LadderThrownOff

- Handler `state_BC_ladder_thrown_off` (confirmed, name from code, validated: recording)
- Entered from: `ladder_pose`
- Moves to (in the handler itself): -
- Animations:
  - 13002 (untagged)
  - 13003 (untagged)
  - 13004 (untagged)
  - 13005 (untagged)

### 0xBD LadderReachForPrize

- Handler `state_BD_ladder_grab_prize` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_AE_ladder_control`
- Moves to (in the handler itself): 0xB1 OnLadderTop
- Animations:
  - 12997: reach up from top of ladder
  - 12998: straining reaching from top of ladder
  - 12999: big step and big reach on ladder
  - 13000: fail to grab belt from top of ladder
  - 13001: big grasp at top of ladder

### 0xBE WalkInToStart

- Handler `state_BE_walk_in` (likely, name from code, validated: none)
- Entered from: `area_change`, `match_init_wrestlers`
- Moves to (in the handler itself): -
- Animations:
  - 12042: looks like pulling someone along
  - 12043: looks like being dragged
  - 12048: throwing someone who you are dragging by the back of the head
  - 12049: being thrown by someone who is holding you by the back of the head

### 0xBF StrikeFromRaisedPlaceAtFloor

- Handler `state_BF_strike_raised_at_floor` (likely, name from code, validated: none)
- Entered from: `state_22_strike`
- Moves to (in the handler itself): -
- Animations:
  - 13067 (untagged)

### 0xC0 ApronDiveGenericMove75

- Handler `state_75_apron_dive` (confirmed, name from code, validated: recording)
- Entered from: `input_apron_moves`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation

### 0xC1 HitCageWall

- Handler `state_C1_hit_cage_wall` (likely, name from code, validated: none)
- Entered from: `run_step`, `state_35_knocked_back`
- Moves to (in the handler itself): -

### 0xC2 CageWhipAttacker

- Handler `state_C2_cage_whip` (likely, name from tag+code, validated: none)
- Entered from: `state_0B_whip_attacker`
- Moves to (in the handler itself): -
- Animations:
  - 12827: starting irish whipe but grabbing back of someones head maybe
  - 12829: dragging someone forward, walking, by the back of their head
  - 12831 (untagged)
  - 12833: tray to throw someone but get stopped, then hit and knocked down

### 0xC3 CageWhipDefender

- Handler `state_C3_cage_whip_defender` (likely, name from tag+code, validated: none)
- Entered from: `state_0B_whip_attacker`
- Moves to (in the handler itself): -
- Animations:
  - 12828: failing to grab something head height maybe
  - 12830: running while kinda holding something cumbersome

### 0xC4 CageTopClimbOver

- Handler `state_C4_cage_climb` (confirmed, name from code, validated: recording)
- Entered from: `input_c_up`, `state_C4_cage_climb`
- Moves to (in the handler itself): 0xC4 CageTopClimbOver, 0xC5 CageEscape, 0xC6 CageHang, 0xC7 CageFallOff

### 0xC5 CageEscape

- Handler `state_C5_cage_escape` (confirmed, name from code, validated: recording)
- Entered from: `state_C4_cage_climb`
- Moves to (in the handler itself): 0x30 SettleAfterAnimation
- Animations:
  - 12806: climb off cage
  - 12811: climb over cage and down to other side
  - 12815: climbing up cage, looping animation

### 0xC6 CageHang

- Handler `state_C6_cage_hang` (confirmed, name from tag+code, validated: recording)
- Entered from: `state_C4_cage_climb`, `state_CA_cage_hang_hit`, `turnbuckle_check`, `walk_move`
- Moves to (in the handler itself): 0xC7 CageFallOff
- Animations:
  - 12862: danging very idly, tired
  - 12863: recovering from 12862, then back to a climb

### 0xC7 CageFallOff

- Handler `state_C7_drop_down` (confirmed, name from code, validated: recording)
- Entered from: `state_01_stand`, `state_C4_cage_climb`, `state_C6_cage_hang`, `turnbuckle_check`
- Moves to (in the handler itself): -
- Animations:
  - 12864 (untagged)
  - 12865 (untagged)
  - 12866 (untagged)

### 0xC8 CageClimbStart

- Handler `state_C8_cage_climb_start` (likely, name from tag+code, validated: none)
- Entered from: `cage_climb_check`, `run_exit_check`
- Moves to (in the handler itself): -
- Animations:
  - 12856: reach up and grab something maybe cage
  - 12857 (untagged)
  - 12858: pushing something head height with two hands

### 0xC9 StrikeAtOpponentOnCageWall

- Handler `state_C9_strike_at_cage_wall` (likely, name from code, validated: none)
- Entered from: `state_22_strike`
- Moves to (in the handler itself): -
- Animations:
  - 12849 (untagged)

### 0xCA CageHangHit

- Handler `state_CA_cage_hang_hit` (likely, name from tag+code, validated: none)
- Entered from: `turnbuckle_check`
- Moves to (in the handler itself): 0xC6 CageHang
- Animations:
  - 12859 (untagged)
  - 12860: dangling and being hit
  - 12862: danging very idly, tired

### 0xCB RunAtCageClimber

- Handler `state_CB_run_at_cage_climber` (likely, name from tag+code, validated: none)
- Entered from: `run_inputs`
- Moves to (in the handler itself): -
- Animations:
  - 12855: big jumping hit or grab but then landing on feet sorta neutrally

### 0xCC CageWallStrike

- Handler `state_CC_cage_climb_idle` (confirmed, name from tag+code, validated: recording)
- Entered from: `input_cup_opponent`
- Moves to (in the handler itself): 0x01 Standing
- Animations:
  - 12804: climbing cage but idle, like if the player stops any input during cage climb

### 0xCD CageYankAttacker

- Handler `state_CD_cage_yank` (confirmed, name from code, validated: recording)
- Entered from: `grapple_start_pair`, `strike_counter_check`
- Moves to (in the handler itself): -
- Animations:
  - 12850 (untagged)

### 0xCE CageYankDefender

- Handler `state_CE_cage_yanked` (confirmed, name from code, validated: recording)
- Entered from: `grapple_start_pair`, `strike_counter_check`
- Moves to (in the handler itself): -
- Animations:
  - 12851 (untagged)

### 0xCF CageTopDive

- Handler `state_CF_cage_top_attack` (confirmed, name from tag+code, validated: recording)
- Entered from: `input_a`
- Moves to (in the handler itself): -
- Animations:
  - 12843: elbow drop from cage maybe
  - 12844 (untagged)
  - 12845 (untagged)

### 0xD0 DragAttacker

- Handler `state_D0_drag` (likely, name from tag+code, validated: none)
- Entered from: `lockup_input`
- Moves to (in the handler itself): -
- Animations:
  - 12040 (untagged)
  - 12042: looks like pulling someone along

### 0xD1 DragDefender

- Handler `state_D1_dragged` (likely, name from tag+code, validated: none)
- Entered from: `lockup_input`
- Moves to (in the handler itself): -
- Animations:
  - 12041: grabbed into being dragged
  - 12043: looks like being dragged

### 0xD2 UnusedTestPose

- Handler `state_D2_test_pose` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to (in the handler itself): 0x01 Standing
- Animations:
  - 12491: large two handed weapon hit, like stairs or half a table
  - 12496: big two handed weapon hit, with baseball bat or smaller object
  - 12501: big swing with a large object
  - 12506: smacking someone almost like a battering ram

## AI modes

### 0 Think

- Function `ai_mode_0_think` (confirmed, name from code, validated: recording)
- Entered from: `ai_mode_100_ropes_l_move`, `ai_mode_101_go_to_area`, `ai_mode_102_lockup_direction`, `ai_mode_103_walk_around`, `ai_mode_104_circle`, `ai_mode_105_running`, `ai_mode_10_evade`, `ai_mode_111_lockup_whip`, `ai_mode_113_special_move`, `ai_mode_114_l_vs_runner`, `ai_mode_115_timed_follow_up_strike`, `ai_mode_116_run_ropes`, `ai_mode_117_lockup_react`, `ai_mode_118_apron_walk_to_tag`, `ai_mode_119_keep_running`, `ai_mode_11_side_step_and_run`, `ai_mode_120_lockup`, `ai_mode_121_cage_climb`, `ai_mode_123_walk_to_edge_then_c_right`, `ai_mode_124_walk_dir`, `ai_mode_127_walk_to_edge_and_climb_out`, `ai_mode_130_c_up_down`, `ai_mode_131_block_when_level`, `ai_mode_132_strike_from_cage_wall`, `ai_mode_133_head_for_ladder`, `ai_mode_134_drag_or_flip`, `ai_mode_135_ladder_match_climb`, `ai_mode_136_strike_from_behind`, `ai_mode_137_do_nothing`, `ai_mode_138_ladder_top`, `ai_mode_139_go_for_free_ladder`, `ai_mode_13_line_up_and_run_in_strike`, `ai_mode_140_do_nothing`, `ai_mode_141_after_crowd_weapon`, `ai_mode_142_do_nothing`, `ai_mode_143_tag_assist`, `ai_mode_144_chase_last`, `ai_mode_16_meet_runner`, `ai_mode_19_pick_up`, `ai_mode_1_engage`, `ai_mode_21_counter_l`, `ai_mode_23_grapple`, `ai_mode_25_lockup_choose`, `ai_mode_26_lockup_press_move`, `ai_mode_27_do_nothing`, `ai_mode_28_do_nothing`, `ai_mode_29_grappled_struggle`, `ai_mode_2_grapple_approach`, `ai_mode_30_whip_reverse`, `ai_mode_31_ground_hold`, `ai_mode_32_wait`, `ai_mode_33_apron`, `ai_mode_35_drop_off_apron`, `ai_mode_36_leave_ring`, `ai_mode_37_walk`, `ai_mode_38_evade_unless_special`, `ai_mode_39_walk_to_opponent`, `ai_mode_3_run_in_and_counter`, `ai_mode_40_run`, `ai_mode_41_approach`, `ai_mode_42_evade_grapple`, `ai_mode_44_run_at`, `ai_mode_45_back_off`, `ai_mode_46_hold_block`, `ai_mode_47_block_dive`, `ai_mode_48_approach_downed`, `ai_mode_49_apron_wait_taunt`, `ai_mode_4_line_up_and_run_in`, `ai_mode_51_grapple_move`, `ai_mode_52_c_left`, `ai_mode_53_react_dazed`, `ai_mode_54_get_up`, `ai_mode_55_wait_long`, `ai_mode_56_dodge_dive`, `ai_mode_57_move_from_corner`, `ai_mode_59_strike_facing`, `ai_mode_60_walk_zone`, `ai_mode_61_apron_walk`, `ai_mode_62_go_outside`, `ai_mode_63_walk_to_edge_and_dive`, `ai_mode_65_run_to_corner_and_climb`, `ai_mode_67_vs_carried`, `ai_mode_68_run`, `ai_mode_69_kick_catch`, `ai_mode_6_strike`, `ai_mode_70_leg_caught`, `ai_mode_71_walk_down`, `ai_mode_72_walk_to_centre`, `ai_mode_73_c_left_at_downed_opponent`, `ai_mode_77_c_left_or_strike_at_downed_opponent`, `ai_mode_7_hold_r`, `ai_mode_82_approach_downed_opponent_and_act`, `ai_mode_86_circle_then_block`, `ai_mode_87_walk_to_opponent_zone_axis`, `ai_mode_88_run_attack`, `ai_mode_89_vs_lying`, `ai_mode_8_go_pin`, `ai_mode_90_run_to`, `ai_mode_91_walk_to`, `ai_mode_92_go_to_corner`, `ai_mode_93_do_nothing`, `ai_mode_94_corner_set_up`, `ai_mode_95_vs_runner_reply`, `ai_mode_96_approach_downed_opponent_by_angle`, `ai_mode_9_strike_follow`, `ai_try_corner_climb`, `ai_update`
- Moves to: -

### 1 EngageNearbyOpponent

- Function `ai_mode_1_engage` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_apron_side`, `ai_decide_apron_vs_ring`, `ai_decide_backstage`, `ai_decide_close`, `ai_decide_engage_chance`, `ai_decide_far`, `ai_decide_far_b`, `ai_decide_floor_vs_ring`, `ai_decide_in_ring`, `ai_decide_in_ring_main`, `ai_decide_standing`, `ai_decide_vs_cage_wall`, `ai_decide_vs_down_near`, `ai_decide_vs_lying_b`, `ai_decide_vs_lying_c`, `ai_mode_143_tag_assist`, `ai_mode_2_grapple_approach`, `ai_mode_43_wait_then_grapple`, `ai_mode_57_move_from_corner`, `ai_mode_6_strike`, `ai_tag_reach`
- Moves to: 0 Think, 21 PressLButton, 43 WaitThenGrapple, 46 HoldBlock

### 2 GrappleApproach

- Function `ai_mode_2_grapple_approach` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_apron_vs_ring`, `ai_decide_backstage`, `ai_decide_both_raised`, `ai_decide_close`, `ai_decide_engage_chance`, `ai_decide_far`, `ai_decide_far_b`, `ai_decide_in_ring`, `ai_decide_in_ring_main`, `ai_decide_opponent_raised`, `ai_decide_self_raised`, `ai_decide_standing`, `ai_decide_vs_down_near`, `ai_decide_vs_lying_b`, `ai_decide_vs_lying_c`
- Moves to: 0 Think, 1 EngageNearbyOpponent, 94 CornerSetUp, 100 RopesLButtonMove

### 3 RunInAndCounter

- Function `ai_mode_3_run_in_and_counter` (confirmed, name from code, validated: recording)
- Entered from: `ai_try_running_attack`
- Moves to: 0 Think, 119 KeepRunning

### 4 LineUpAndRunIn

- Function `ai_mode_4_line_up_and_run_in` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_down_near`, `ai_decide_vs_lying_c`
- Moves to: 0 Think, 100 RopesLButtonMove, 119 KeepRunning

### 5 LineUpAndRunInAlternate

- Function `ai_mode_4_line_up_and_run_in` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_down_near`, `ai_decide_vs_lying_c`
- Moves to: 0 Think, 100 RopesLButtonMove, 119 KeepRunning

### 6 Strike

- Function `ai_mode_6_strike` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_apron_side`, `ai_decide_apron_vs_apron`, `ai_decide_apron_vs_ring`, `ai_decide_close`, `ai_decide_engage_chance`, `ai_decide_far`, `ai_decide_far_b`, `ai_decide_floor_vs_ring`, `ai_decide_in_ring_main`, `ai_decide_opponent_focused`, `ai_decide_standing`, `ai_decide_vs_cage_wall`, `ai_decide_vs_down_far`, `ai_mode_95_vs_runner_reply`, `ai_tag_extra`, `ai_tag_reach`
- Moves to: 0 Think, 1 EngageNearbyOpponent

### 7 ShortBlockHold

- Function `ai_mode_7_hold_r` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_apron_side`, `ai_decide_apron_vs_ring`, `ai_decide_both_cage_wall`, `ai_decide_vs_cage_wall`
- Moves to: 0 Think

### 8 GoPinDownedOpponent

- Function `ai_mode_8_go_pin` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 9 StrikeThenFollowUp

- Function `ai_mode_9_strike_follow` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_backstage`, `ai_decide_close`, `ai_decide_engage_chance`, `ai_decide_far`, `ai_decide_far_b`, `ai_decide_floor_vs_ring`, `ai_decide_in_ring`, `ai_decide_in_ring_main`, `ai_decide_opponent_focused`, `ai_decide_standing`, `ai_decide_vs_down_far`, `ai_decide_vs_lying_c`, `ai_mode_139_go_for_free_ladder`
- Moves to: 0 Think

### 10 EvadeAndCounter

- Function `ai_mode_10_evade` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_backstage`, `ai_decide_floor_vs_ring`, `ai_decide_in_ring`, `ai_decide_standing`, `ai_decide_vs_cage_wall`, `ai_decide_vs_down_far`, `ai_try_running_attack`
- Moves to: 0 Think, 119 KeepRunning

### 11 SideStepAndRun

- Function `ai_mode_11_side_step_and_run` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_down_far`, `ai_decide_vs_lying_c`
- Moves to: 0 Think, 119 KeepRunning

### 12 SideStepAndRunAlternate

- Function `ai_mode_11_side_step_and_run` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_down_far`, `ai_decide_vs_lying_c`
- Moves to: 0 Think, 119 KeepRunning

### 13 LineUpAndRunInWithStrike

- Function `ai_mode_13_line_up_and_run_in_strike` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_down_far`, `ai_decide_vs_lying_c`
- Moves to: 0 Think, 119 KeepRunning

### 14 LineUpAndRunInWithStrikeAlternate

- Function `ai_mode_13_line_up_and_run_in_strike` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_down_far`, `ai_decide_vs_lying_c`
- Moves to: 0 Think, 119 KeepRunning

### 15 PartnerDecision

- Function `ai_mode_15_partner_decide` (confirmed, name from code, validated: recording)
- Entered from: `ai_mode_114_l_vs_runner`, `ai_update`
- Moves to: *computed*

### 16 CatchRunnerVariant1

- Function `ai_mode_16_meet_runner` (confirmed, name from code, validated: recording)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 17 CatchRunnerVariant2

- Function `ai_mode_16_meet_runner` (confirmed, name from code, validated: recording)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 18 CatchRunnerVariant3

- Function `ai_mode_16_meet_runner` (confirmed, name from code, validated: recording)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 19 WalkToDownedOpponentAndPickUp

- Function `ai_mode_19_pick_up` (confirmed, name from code, validated: recording)
- Entered from: `ai_mode_23_grapple`, `ai_try_pick_up`
- Moves to: 0 Think

### 20 PickUpDownedOpponent

- Function `ai_mode_20_pickup` (likely, name from code, validated: none)
- Entered from: `ai_decide_in_ring_main`, `ai_mode_73_c_left_at_downed_opponent`, `ai_mode_77_c_left_or_strike_at_downed_opponent`, `ai_mode_96_approach_downed_opponent_by_angle`
- Moves to: *computed*

### 21 PressLButton

- Function `ai_mode_21_counter_l` (confirmed, name from code, validated: recording)
- Entered from: `ai_apron_react`, `ai_decide_close`, `ai_mode_1_engage`, `ai_mode_21_counter_l`
- Moves to: 0 Think, 21 PressLButton, 42 GrappleEvade, 43 WaitThenGrapple

### 22 StrikeDownedOpponent

- Function `ai_mode_22_strike` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_standing`, `ai_list_pick_a`, `ai_mode_82_approach_downed_opponent_and_act`
- Moves to: *computed*

### 23 GrappleUnlessPickUpMove

- Function `ai_mode_23_grapple` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_move_list`, `ai_list_pick_b`
- Moves to: 0 Think, 19 WalkToDownedOpponentAndPickUp

### 24 Grapple

- Function `ai_mode_23_grapple` (confirmed, name from code, validated: recording)
- Entered from: `ai_finisher_check`
- Moves to: 0 Think, 19 WalkToDownedOpponentAndPickUp

### 25 LockupChooseAction

- Function `ai_mode_25_lockup_choose` (confirmed, name from code, validated: recording)
- Entered from: `ai_update`
- Moves to: 0 Think, 26 LockupPressMove, 111 LockupWhip, 112 LockupWhipAlternate, 117 LockupReact

### 26 LockupPressMove

- Function `ai_mode_26_lockup_press_move` (confirmed, name from code, validated: recording)
- Entered from: `ai_lockup_special`, `ai_mode_25_lockup_choose`
- Moves to: 0 Think

### 27 DoNothing27

- Function `ai_mode_27_do_nothing` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 28 DoNothing28

- Function `ai_mode_28_do_nothing` (likely, name from code)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 29 StruggleWhileHeldInLockup

- Function `ai_mode_29_grappled_struggle` (confirmed, name from code, validated: recording)
- Entered from: `ai_update`
- Moves to: 0 Think

### 30 ReverseWhip

- Function `ai_mode_30_whip_reverse` (confirmed, name from code, validated: recording)
- Entered from: `ai_update`
- Moves to: 0 Think, 107 RunWithMoveVariant3, 108 RunWithMoveVariant4

### 31 GroundHold

- Function `ai_mode_31_ground_hold` (confirmed, name from code, validated: recording)
- Entered from: `ai_update`
- Moves to: 0 Think

### 32 WaitAndWatch

- Function `ai_mode_32_wait` (confirmed, name from recording+code, validated: recording)
- Entered from: `ai_decide_apron_vs_ring`, `ai_decide_close`, `ai_decide_engage_chance`, `ai_decide_floor_b`, `ai_decide_floor_vs_ring`, `ai_decide_opponent_focused`, `ai_decide_ring_vs_floor`, `ai_decide_standing`, `ai_update`
- Moves to: 0 Think, 143 TagAssist

### 33 HeadForRing

- Function `ai_mode_33_apron` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_apron_side`, `ai_decide_apron_vs_apron`, `ai_decide_apron_vs_floor`, `ai_decide_apron_vs_ring`, `ai_decide_change_area`, `ai_decide_floor_b`, `ai_decide_floor_timeout`, `ai_decide_floor_vs_ring`, `ai_mode_33_apron`, `ai_tag_extra`, `ai_tag_reach`, `ai_think`
- Moves to: 0 Think, 33 HeadForRing, 119 KeepRunning

### 34 HeadForRingAlternate

- Function `ai_mode_33_apron` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_change_area`, `ai_decide_floor_b`, `ai_decide_floor_timeout`, `ai_decide_floor_vs_ring`, `ai_tag_extra`, `ai_tag_reach`, `ai_think`
- Moves to: 0 Think, 33 HeadForRing, 119 KeepRunning

### 35 DropOffApron

- Function `ai_mode_35_drop_off_apron` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_apron_side`, `ai_decide_apron_vs_apron`, `ai_decide_apron_vs_floor`, `ai_decide_apron_vs_ring`, `ai_tag_extra`, `ai_tag_reach`
- Moves to: 0 Think

### 36 LeaveRingThroughRopes

- Function `ai_mode_36_leave_ring` (likely, name from code, validated: none)
- Entered from: `ai_decide_backstage`, `ai_decide_in_ring`, `ai_decide_ring_vs_floor`, `ai_tag_extra`, `ai_tag_reach`
- Moves to: 0 Think, 119 KeepRunning

### 37 WalkToOpponent

- Function `ai_mode_37_walk` (likely, name from code, validated: none)
- Entered from: `ai_list_pick_floor_a`, `ai_list_pick_floor_b`
- Moves to: 0 Think

### 38 TauntUnlessMeterMode

- Function `ai_mode_38_evade_unless_special` (likely, name from code, validated: none)
- Entered from: `ai_decide_floor_b`, `ai_decide_floor_vs_ring`
- Moves to: 0 Think

### 39 WalkToOpponentRoundWalls

- Function `ai_mode_39_walk_to_opponent` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_engage_chance`, `ai_decide_floor_b`, `ai_decide_floor_vs_ring`, `ai_decide_in_ring_main`, `ai_decide_standing`, `ai_decide_vs_down`, `ai_tag_reach`
- Moves to: 0 Think

### 40 Run

- Function `ai_mode_40_run` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_floor_b`, `ai_decide_in_ring_main`, `ai_decide_vs_down`, `ai_tag_extra`, `ai_tag_reach`
- Moves to: 0 Think, 119 KeepRunning

### 41 WalkTowardOpponent

- Function `ai_mode_41_approach` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_apron_vs_ring`, `ai_decide_change_area`, `ai_decide_close`, `ai_decide_close_b`, `ai_decide_engage_chance`, `ai_decide_floor_b`, `ai_decide_floor_vs_ring`, `ai_decide_in_ring_main`, `ai_decide_opponent_focused`, `ai_decide_ring_vs_floor`, `ai_decide_standing`, `ai_decide_vs_down`, `ai_tag_reach`, `ai_update`, `ai_vs_runner_armed`
- Moves to: 0 Think

### 42 GrappleEvade

- Function `ai_mode_42_evade_grapple` (confirmed, name from code, validated: recording)
- Entered from: `ai_apron_react`, `ai_decide_close`, `ai_mode_21_counter_l`, `ai_mode_54_get_up`
- Moves to: 0 Think

### 43 WaitThenGrapple

- Function `ai_mode_43_wait_then_grapple` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_close`, `ai_mode_1_engage`, `ai_mode_21_counter_l`, `ai_mode_54_get_up`
- Moves to: 1 EngageNearbyOpponent

### 44 RunAtOpponent

- Function `ai_mode_44_run_at` (likely, name from code, validated: none)
- Entered from: `ai_decide_close`, `ai_decide_opponent_focused`, `ai_decide_ring_vs_floor`, `ai_mode_95_vs_runner_reply`, `ai_vs_runner_armed`
- Moves to: 0 Think, 119 KeepRunning

### 45 BackAway

- Function `ai_mode_45_back_off` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_change_area`, `ai_decide_close_b`, `ai_decide_ring_vs_floor`, `ai_decide_standing`, `ai_decide_vs_cage_wall`, `ai_decide_vs_down`, `ai_decide_wait_or_engage`, `ai_update`
- Moves to: 0 Think

### 46 HoldBlock

- Function `ai_mode_46_hold_block` (likely, name from code, validated: none)
- Entered from: `ai_apron_react`, `ai_decide_floor_vs_ring`, `ai_decide_opponent_focused`, `ai_mode_1_engage`
- Moves to: 0 Think

### 47 BlockDive

- Function `ai_mode_47_block_dive` (confirmed, name from code, validated: recording)
- Entered from: `ai_apron_react`, `ai_decide_floor_vs_ring`, `ai_decide_opponent_focused`, `ai_decide_vs_cage_wall`, `ai_decide_wait_or_engage`, `ai_mode_86_circle_then_block`
- Moves to: 0 Think

### 48 WalkToDownedOpponent

- Function `ai_mode_48_approach_downed` (confirmed, name from code+earlier_game, validated: recording)
- Entered from: `ai_decide_backstage`, `ai_decide_both_raised`, `ai_decide_engage_chance`, `ai_decide_far`, `ai_decide_far_b`, `ai_decide_finisher`, `ai_decide_in_ring`, `ai_decide_in_ring_main`, `ai_decide_standing`, `ai_decide_vs_cage_wall`, `ai_decide_vs_down`, `ai_decide_vs_down_far`, `ai_decide_vs_down_near`, `ai_decide_vs_lying`, `ai_decide_vs_lying_b`, `ai_decide_vs_lying_c`, `ai_list_pick_a`, `ai_list_pick_b`
- Moves to: 0 Think

### 49 ApronWait

- Function `ai_mode_49_apron_wait_taunt` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_apron_side`, `ai_decide_apron_vs_floor`, `ai_decide_apron_vs_ring`, `ai_decide_in_ring_main`, `ai_decide_ring_vs_floor`, `ai_decide_special`, `ai_decide_vs_down`, `ai_decide_vs_lying`, `ai_decide_wait_or_engage`, `ai_update`
- Moves to: 0 Think

### 50 ApronWaitAndTaunt

- Function `ai_mode_49_apron_wait_taunt` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_close_b`, `ai_decide_far`, `ai_decide_far_b`, `ai_decide_finisher`, `ai_decide_in_ring_main`, `ai_decide_special`, `ai_decide_standing`, `ai_decide_vs_cage_wall`, `ai_decide_vs_lying`, `ai_decide_vs_lying_c`, `ai_mode_127_walk_to_edge_and_climb_out`
- Moves to: 0 Think

### 51 RunThenMove

- Function `ai_mode_51_grapple_move` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_in_ring_main`
- Moves to: 0 Think, 119 KeepRunning

### 52 PressCLeftAtDownedOpponent

- Function `ai_mode_52_c_left` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 53 ReactToDazedOpponent

- Function `ai_mode_53_react_dazed` (confirmed, name from code, validated: recording)
- Entered from: `ai_update`
- Moves to: 0 Think

### 54 GetUp

- Function `ai_mode_54_get_up` (confirmed, name from code, validated: recording)
- Entered from: `ai_update`
- Moves to: 0 Think, 42 GrappleEvade, 43 WaitThenGrapple

### 55 LongWait

- Function `ai_mode_55_wait_long` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_close_b`, `ai_decide_special`, `ai_decide_vs_cage_wall`, `ai_decide_vs_down_far`, `ai_decide_vs_down_near`, `ai_decide_vs_lying_b`, `ai_decide_vs_lying_c`, `ai_decide_wait_or_engage`
- Moves to: 0 Think

### 56 DodgeDive

- Function `ai_mode_56_dodge_dive` (likely, name from code, validated: none)
- Entered from: `ai_decide_apron_vs_apron`, `ai_decide_wait_or_engage`
- Moves to: 0 Think

### 57 WalkOutOfCorner

- Function `ai_mode_57_move_from_corner` (likely, name from code, validated: none)
- Entered from: `ai_decide_wait_or_engage`
- Moves to: 0 Think, 1 EngageNearbyOpponent, 119 KeepRunning

### 58 WalkOutOfCornerAlternate

- Function `ai_mode_57_move_from_corner` (likely, name from code, validated: none)
- Entered from: `ai_decide_opponent_raised`, `ai_decide_self_raised`, `ai_decide_wait_or_engage`
- Moves to: 0 Think, 1 EngageNearbyOpponent, 119 KeepRunning

### 59 StrikeWhenOpponentFacesAway

- Function `ai_mode_59_strike_facing` (confirmed, name from code, validated: recording)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 60 WalkRandomlyByZone

- Function `ai_mode_60_walk_zone` (likely, name from code, validated: none)
- Entered from: `ai_decide_apron_side`, `ai_decide_apron_vs_apron`, `ai_decide_apron_vs_floor`
- Moves to: 0 Think

### 61 ApronWalkTowardPartner

- Function `ai_mode_61_apron_walk` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_backstage`, `ai_decide_in_ring`
- Moves to: 0 Think

### 62 GoOutsideToOpponent

- Function `ai_mode_62_go_outside` (likely, name from code, validated: none)
- Entered from: `ai_decide_ring_edge`
- Moves to: 0 Think

### 63 WalkToEdgeAndDive

- Function `ai_mode_63_walk_to_edge_and_dive` (likely, name from code, validated: none)
- Entered from: `ai_decide_ring_edge`
- Moves to: 0 Think

### 64 WalkToEdgeAndDiveAlternate

- Function `ai_mode_63_walk_to_edge_and_dive` (likely, name from code, validated: none)
- Entered from: `ai_decide_ring_edge`
- Moves to: 0 Think

### 65 RunToCornerAndClimb

- Function `ai_mode_65_run_to_corner_and_climb` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_move_list`, `ai_decide_vs_lying_b`, `ai_try_corner_climb`, `ai_update`
- Moves to: 0 Think, 119 KeepRunning

### 66 RunToCornerAndClimbAlternate

- Function `ai_mode_65_run_to_corner_and_climb` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_ropes`
- Moves to: 0 Think, 119 KeepRunning

### 67 RunAtCarriedOpponent

- Function `ai_mode_67_vs_carried` (likely, name from code, validated: none)
- Entered from: `ai_decide_apron_vs_ring`, `ai_decide_ropes`, `ai_try_ground_move`, `ai_try_run_at_dazed_opponent`
- Moves to: 0 Think, 119 KeepRunning

### 68 RunInDirection

- Function `ai_mode_68_run` (likely, name from code, validated: none)
- Entered from: `ai_mode_118_apron_walk_to_tag`, `ai_tag_extra`, `ai_tag_reach`
- Moves to: 0 Think, 119 KeepRunning

### 69 HoldCaughtKick

- Function `ai_mode_69_kick_catch` (likely, name from code, validated: none)
- Entered from: `ai_update`
- Moves to: 0 Think

### 70 BreakOutOfCaughtKick

- Function `ai_mode_70_leg_caught` (likely, name from code, validated: none)
- Entered from: `ai_update`
- Moves to: 0 Think

### 71 WalkDownTheRing

- Function `ai_mode_71_walk_down` (likely, name from code, validated: none)
- Entered from: `ai_decide_ring_simple`
- Moves to: 0 Think

### 72 WalkToRingCentre

- Function `ai_mode_72_walk_to_centre` (likely, name from code, validated: none)
- Entered from: `ai_decide_ring_simple`
- Moves to: 0 Think

### 73 CLeftAtDownedOpponentVariant1

- Function `ai_mode_73_c_left_at_downed_opponent` (likely, name from code, validated: none)
- Entered from: `ai_decide_finisher`
- Moves to: 0 Think, 20 PickUpDownedOpponent

### 74 CLeftAtDownedOpponentVariant2

- Function `ai_mode_73_c_left_at_downed_opponent` (likely, name from code, validated: none)
- Entered from: `ai_decide_finisher`
- Moves to: 0 Think, 20 PickUpDownedOpponent

### 75 CLeftAtDownedOpponentVariant3

- Function `ai_mode_73_c_left_at_downed_opponent` (likely, name from code, validated: none)
- Entered from: `ai_decide_finisher`
- Moves to: 0 Think, 20 PickUpDownedOpponent

### 76 CLeftAtDownedOpponentVariant4

- Function `ai_mode_73_c_left_at_downed_opponent` (likely, name from code, validated: none)
- Entered from: `ai_decide_finisher`
- Moves to: 0 Think, 20 PickUpDownedOpponent

### 77 CLeftOrStrikeAtDownedOpponentVariant1

- Function `ai_mode_77_c_left_or_strike_at_downed_opponent` (confirmed, name from code, validated: recording)
- Entered from: `ai_list_pick_a`
- Moves to: 0 Think, 20 PickUpDownedOpponent, 119 KeepRunning

### 78 CLeftOrStrikeAtDownedOpponentVariant2

- Function `ai_mode_77_c_left_or_strike_at_downed_opponent` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_finisher`
- Moves to: 0 Think, 20 PickUpDownedOpponent, 119 KeepRunning

### 79 CLeftOrStrikeAtDownedOpponentVariant3

- Function `ai_mode_77_c_left_or_strike_at_downed_opponent` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_finisher`
- Moves to: 0 Think, 20 PickUpDownedOpponent, 119 KeepRunning

### 80 CLeftOrStrikeAtDownedOpponentVariant4

- Function `ai_mode_77_c_left_or_strike_at_downed_opponent` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_finisher`
- Moves to: 0 Think, 20 PickUpDownedOpponent, 119 KeepRunning

### 81 CLeftOrStrikeAtDownedOpponentVariant5

- Function `ai_mode_77_c_left_or_strike_at_downed_opponent` (confirmed, name from code, validated: recording)
- Entered from: `ai_decide_finisher`
- Moves to: 0 Think, 20 PickUpDownedOpponent, 119 KeepRunning

### 82 ApproachDownedOpponentAndActVariant1

- Function `ai_mode_82_approach_downed_opponent_and_act` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 22 StrikeDownedOpponent

### 83 ApproachDownedOpponentAndActVariant2

- Function `ai_mode_82_approach_downed_opponent_and_act` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 22 StrikeDownedOpponent

### 84 ApproachDownedOpponentAndActVariant3

- Function `ai_mode_82_approach_downed_opponent_and_act` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 22 StrikeDownedOpponent

### 85 ApproachDownedOpponentAndActVariant4

- Function `ai_mode_82_approach_downed_opponent_and_act` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 22 StrikeDownedOpponent

### 86 CircleThenBlock

- Function `ai_mode_86_circle_then_block` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_cage_wall`, `ai_decide_wait_or_engage`, `ai_vs_runner_armed`
- Moves to: 0 Think, 47 BlockDive

### 87 WalkToOpponentZoneAxis

- Function `ai_mode_87_walk_to_opponent_zone_axis` (likely, name from code, validated: none)
- Entered from: `ai_decide_apron_jump`
- Moves to: 0 Think

### 88 RunningAttack

- Function `ai_mode_88_run_attack` (likely, name from code, validated: none)
- Entered from: `ai_decide_apron_jump`
- Moves to: 0 Think

### 89 LineUpOnLyingOpponent

- Function `ai_mode_89_vs_lying` (likely, name from code, validated: none)
- Entered from: `ai_try_line_up_on_lying_opponent`
- Moves to: 0 Think, 119 KeepRunning

### 90 PickTargetAndRun

- Function `ai_mode_90_run_to` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 119 KeepRunning

### 91 WalkToOpponentAndGrappleAcrossRopes

- Function `ai_mode_91_walk_to` (likely, name from code, validated: none)
- Entered from: `ai_try_ground_move`
- Moves to: 0 Think

### 92 GoToCorner

- Function `ai_mode_92_go_to_corner` (likely, name from code, validated: none)
- Entered from: `ai_try_ground_move`
- Moves to: 0 Think, 119 KeepRunning

### 93 DoNothing93

- Function `ai_mode_93_do_nothing` (likely, name from code)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 94 CornerSetUp

- Function `ai_mode_94_corner_set_up` (likely, name from code, validated: none)
- Entered from: `ai_decide_in_ring_main`, `ai_mode_2_grapple_approach`
- Moves to: 0 Think, *computed*

### 95 ReplyToRunner

- Function `ai_mode_95_vs_runner_reply` (likely, name from code, validated: none)
- Entered from: `ai_vs_runner_armed`
- Moves to: 0 Think, 6 Strike, 44 RunAtOpponent

### 96 ApproachDownedOpponentByAngleVariant1

- Function `ai_mode_96_approach_downed_opponent_by_angle` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 20 PickUpDownedOpponent

### 97 ApproachDownedOpponentByAngleVariant2

- Function `ai_mode_96_approach_downed_opponent_by_angle` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 20 PickUpDownedOpponent

### 98 ApproachDownedOpponentByAngleVariant3

- Function `ai_mode_96_approach_downed_opponent_by_angle` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 20 PickUpDownedOpponent

### 99 ApproachDownedOpponentByAngleVariant4

- Function `ai_mode_96_approach_downed_opponent_by_angle` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 20 PickUpDownedOpponent

### 100 RopesLButtonMove

- Function `ai_mode_100_ropes_l_move` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_lying_c`, `ai_mode_2_grapple_approach`, `ai_mode_4_line_up_and_run_in`
- Moves to: 0 Think, *computed*

### 101 WalkToArea

- Function `ai_mode_101_go_to_area` (likely, name from code, validated: none)
- Entered from: `ai_decide_change_area`, `ai_decide_floor_b`, `ai_decide_floor_vs_ring`
- Moves to: 0 Think

### 102 LockupDirectionMove

- Function `ai_mode_102_lockup_direction` (confirmed, name from code, validated: recording)
- Entered from: `ai_lockup_ropes`
- Moves to: 0 Think

### 103 CircleInRing

- Function `ai_mode_103_walk_around` (likely, name from code, validated: none)
- Entered from: `ai_lockup_ropes`
- Moves to: 0 Think

### 104 CircleBriefly

- Function `ai_mode_104_circle` (likely, name from code, validated: none)
- Entered from: `ai_decide_apron_vs_floor`
- Moves to: 0 Think

### 105 RunWithMoveVariant1

- Function `ai_mode_105_running` (confirmed, name from code, validated: recording)
- Entered from: nothing with a constant
- Moves to: 0 Think, 119 KeepRunning

### 106 RunWithMoveVariant2

- Function `ai_mode_105_running` (confirmed, name from code, validated: recording)
- Entered from: nothing with a constant
- Moves to: 0 Think, 119 KeepRunning

### 107 RunWithMoveVariant3

- Function `ai_mode_105_running` (confirmed, name from code, validated: recording)
- Entered from: `ai_mode_30_whip_reverse`
- Moves to: 0 Think, 119 KeepRunning

### 108 RunWithMoveVariant4

- Function `ai_mode_105_running` (confirmed, name from code, validated: recording)
- Entered from: `ai_mode_30_whip_reverse`
- Moves to: 0 Think, 119 KeepRunning

### 109 RunWithAButtonMove

- Function `ai_mode_105_running` (confirmed, name from code, validated: recording)
- Entered from: nothing with a constant
- Moves to: 0 Think, 119 KeepRunning

### 110 CLeftTurningAway

- Function `ai_mode_110_c_left_turn` (likely, name from code, validated: none)
- Entered from: `ai_decide_finisher`, `ai_finisher_check`, `ai_list_pick_b`
- Moves to: *computed*

### 111 LockupWhip

- Function `ai_mode_111_lockup_whip` (likely, name from code, validated: none)
- Entered from: `ai_mode_25_lockup_choose`
- Moves to: 0 Think

### 112 LockupWhipAlternate

- Function `ai_mode_111_lockup_whip` (likely, name from code, validated: none)
- Entered from: `ai_mode_25_lockup_choose`
- Moves to: 0 Think

### 113 SpecialMove

- Function `ai_mode_113_special_move` (likely, name from code, validated: none)
- Entered from: `ai_decide_special`, `ai_decide_vs_lying`
- Moves to: 0 Think, 119 KeepRunning

### 114 LButtonAgainstRunner

- Function `ai_mode_114_l_vs_runner` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think, 15 PartnerDecision

### 115 TimedFollowUpStrike

- Function `ai_mode_115_timed_follow_up_strike` (likely, name from code, validated: none)
- Entered from: `ai_update`
- Moves to: 0 Think

### 116 RunOffRopes

- Function `ai_mode_116_run_ropes` (likely, name from code, validated: none)
- Entered from: `ai_update`
- Moves to: 0 Think, 119 KeepRunning

### 117 LockupReact

- Function `ai_mode_117_lockup_react` (likely, name from code, validated: none)
- Entered from: `ai_mode_25_lockup_choose`
- Moves to: 0 Think, 119 KeepRunning

### 118 ApronWalkToTag

- Function `ai_mode_118_apron_walk_to_tag` (likely, name from code, validated: none)
- Entered from: `ai_tag_reach`
- Moves to: 0 Think, 68 RunInDirection

### 119 KeepRunning

- Function `ai_mode_119_keep_running` (confirmed, name from code, validated: recording)
- Entered from: `ai_mode_105_running`, `ai_mode_10_evade`, `ai_mode_113_special_move`, `ai_mode_116_run_ropes`, `ai_mode_117_lockup_react`, `ai_mode_11_side_step_and_run`, `ai_mode_139_go_for_free_ladder`, `ai_mode_13_line_up_and_run_in_strike`, `ai_mode_144_chase_last`, `ai_mode_33_apron`, `ai_mode_36_leave_ring`, `ai_mode_3_run_in_and_counter`, `ai_mode_40_run`, `ai_mode_44_run_at`, `ai_mode_4_line_up_and_run_in`, `ai_mode_51_grapple_move`, `ai_mode_57_move_from_corner`, `ai_mode_65_run_to_corner_and_climb`, `ai_mode_67_vs_carried`, `ai_mode_68_run`, `ai_mode_77_c_left_or_strike_at_downed_opponent`, `ai_mode_89_vs_lying`, `ai_mode_90_run_to`, `ai_mode_92_go_to_corner`
- Moves to: 0 Think

### 120 Lockup

- Function `ai_mode_120_lockup` (likely, name from code, validated: none)
- Entered from: `ai_lockup_special`
- Moves to: 0 Think

### 121 CageClimbFromRun

- Function `ai_mode_121_cage_climb` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_cage_wall`
- Moves to: 0 Think

### 122 CageClimbFromRunAlternate

- Function `ai_mode_121_cage_climb` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_cage_wall`
- Moves to: 0 Think

### 123 WalkToEdgeThenCRight

- Function `ai_mode_123_walk_to_edge_then_c_right` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_cage_wall`
- Moves to: 0 Think

### 124 WalkInDirectionVariant1

- Function `ai_mode_124_walk_dir` (likely, name from code, validated: none)
- Entered from: `ai_decide_both_cage_wall`, `ai_decide_cage_wall_vs_ring`
- Moves to: 0 Think

### 125 WalkInDirectionVariant2

- Function `ai_mode_124_walk_dir` (likely, name from code, validated: none)
- Entered from: `ai_decide_both_cage_wall`
- Moves to: 0 Think

### 126 WalkInDirectionVariant3

- Function `ai_mode_124_walk_dir` (likely, name from code, validated: none)
- Entered from: `ai_decide_both_cage_wall`
- Moves to: 0 Think

### 127 WalkToEdgeAndClimbOutVariant1

- Function `ai_mode_127_walk_to_edge_and_climb_out` (likely, name from code, validated: none)
- Entered from: `ai_decide_in_ring`
- Moves to: 0 Think, 50 ApronWaitAndTaunt

### 128 WalkToEdgeAndClimbOutVariant2

- Function `ai_mode_127_walk_to_edge_and_climb_out` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_cage_wall`
- Moves to: 0 Think, 50 ApronWaitAndTaunt

### 129 WalkToEdgeAndClimbOutVariant3

- Function `ai_mode_127_walk_to_edge_and_climb_out` (likely, name from code, validated: none)
- Entered from: `ai_decide_both_cage_wall`, `ai_decide_cage_wall_vs_ring`
- Moves to: 0 Think, 50 ApronWaitAndTaunt

### 130 CUpWithDpadDown

- Function `ai_mode_130_c_up_down` (likely, name from code, validated: none)
- Entered from: `ai_decide_both_cage_wall`
- Moves to: 0 Think

### 131 BlockWhenLevel

- Function `ai_mode_131_block_when_level` (likely, name from code, validated: none)
- Entered from: `ai_decide_vs_cage_wall`
- Moves to: 0 Think

### 132 StrikeFromCageWall

- Function `ai_mode_132_strike_from_cage_wall` (likely, name from code, validated: none)
- Entered from: `ai_decide_both_cage_wall`, `ai_decide_cage_wall_vs_ring`
- Moves to: 0 Think

### 133 HeadForLadder

- Function `ai_mode_133_head_for_ladder` (confirmed, name from code, validated: recording)
- Entered from: `ai_think`
- Moves to: 0 Think

### 134 DragOrFlipDownedOpponent

- Function `ai_mode_134_drag_or_flip` (confirmed, name from code, validated: recording)
- Entered from: `ai_think`
- Moves to: 0 Think

### 135 GoToLadderAndClimb

- Function `ai_mode_135_ladder_match_climb` (confirmed, name from code, validated: recording)
- Entered from: `ai_think`
- Moves to: 0 Think

### 136 StrikeFromBehind

- Function `ai_mode_136_strike_from_behind` (confirmed, name from code, validated: recording)
- Entered from: `ai_choose_mode`
- Moves to: 0 Think

### 137 DoNothing137

- Function `ai_mode_137_do_nothing` (likely, name from code)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 138 OnLadderAgainstOpponent

- Function `ai_mode_138_ladder_top` (confirmed, name from code, validated: recording)
- Entered from: `ai_choose_mode`
- Moves to: 0 Think

### 139 GoForFreeLadder

- Function `ai_mode_139_go_for_free_ladder` (confirmed, name from code, validated: recording)
- Entered from: `ai_think`
- Moves to: 0 Think, 9 StrikeThenFollowUp, 119 KeepRunning

### 140 DoNothing140

- Function `ai_mode_140_do_nothing` (likely, name from code)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 141 AfterCrowdWeapon

- Function `ai_mode_141_after_crowd_weapon` (likely, name from code, validated: none)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 142 DoNothing142

- Function `ai_mode_142_do_nothing` (likely, name from code)
- Entered from: nothing with a constant
- Moves to: 0 Think

### 143 TagAssist

- Function `ai_mode_143_tag_assist` (confirmed, name from code, validated: recording)
- Entered from: `ai_mode_32_wait`
- Moves to: 0 Think, 1 EngageNearbyOpponent

### 144 ChaseLastWrestler

- Function `ai_mode_144_chase_last` (likely, name from code, validated: none)
- Entered from: `ai_choose_mode`
- Moves to: 0 Think, 119 KeepRunning
