// wm_ai.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_ai.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// No N64 address: the AI mode table g_ai_modes (A_AI_MODES, 0x8014D960, 125 entries), which ai_update calls
// through (jalr) unchecked. Every entry is decompiled; several modes share one function, as in the table.
void ai_mode_run(s16 mode) {
    switch (mode) {
    case ai_mode::Think: ai_mode_0_think(); return;
    case ai_mode::EngageNearbyOpponent: ai_mode_1_engage(); return;
    case ai_mode::GrappleApproach: ai_mode_2_grapple_approach(); return;
    case ai_mode::Strike: ai_mode_3_strike(); return;
    case ai_mode::ShortBlockHold: ai_mode_4_hold_r(); return;
    case ai_mode::GoPinDownedOpponent: ai_mode_5_go_pin(); return;
    case ai_mode::GoPinInsteadOfPickUp: ai_mode_5_go_pin(); return;
    case ai_mode::StrikeThenFollowUp: ai_mode_7_strike_follow(); return;
    case ai_mode::RunAndStrike: ai_mode_8_run_and_strike(); return;
    case ai_mode::AfterWhipDecision: ai_mode_9_after_whip(); return;
    case ai_mode::CatchRunnerVariant1: ai_mode_10_meet_runner(); return;
    case ai_mode::CatchRunnerVariant2: ai_mode_10_meet_runner(); return;
    case ai_mode::CatchRunnerVariant3: ai_mode_10_meet_runner(); return;
    case ai_mode::WalkToDownedOpponentAndPickUp: ai_mode_13_pick_up(); return;
    case ai_mode::PressLButton: ai_mode_14_counter_l(); return;
    case ai_mode::StrikeDownedOpponent: ai_mode_15_strike(); return;
    case ai_mode::GrappleUnlessPickUpMove: ai_mode_16_grapple(); return;
    case ai_mode::LockupChooseAction: ai_mode_17_lockup_choose(); return;
    case ai_mode::LockupPressMove: ai_mode_18_lockup_press_move(); return;
    case ai_mode::StrikeExchangeAttack: ai_mode_19_grapple_strikes(); return;
    case ai_mode::RunAtCornerSlumpedOpponent: ai_mode_20_run_at_corner_slump(); return;
    case ai_mode::StruggleWhileHeldInLockup: ai_mode_21_grappled_struggle(); return;
    case ai_mode::ReverseWhip: ai_mode_22_whip_reverse(); return;
    case ai_mode::GroundHold: ai_mode_23_ground_hold(); return;
    case ai_mode::WaitAndWatch: ai_mode_24_wait(); return;
    case ai_mode::HeadForRing: ai_mode_25_apron(); return;
    case ai_mode::HeadForRingAlternate: ai_mode_25_apron(); return;
    case ai_mode::DropOffApron: ai_mode_27_drop_off_apron(); return;
    case ai_mode::LeaveRingThroughRopes: ai_mode_28_leave_ring(); return;
    case ai_mode::DiveAtOpponentOnFloor: ai_mode_29_walk(); return;
    case ai_mode::TauntUnlessMeterMode: ai_mode_30_taunt(); return;
    case ai_mode::HeadForOpponent: ai_mode_31_walk_to_opponent(); return;
    case ai_mode::Run: ai_mode_32_run(); return;
    case ai_mode::WalkTowardOpponent: ai_mode_33_approach(); return;
    case ai_mode::GrappleEvade: ai_mode_34_evade_grapple(); return;
    case ai_mode::WaitThenGrapple: ai_mode_35_wait_then_grapple(); return;
    case ai_mode::RunAwayFromOpponent: ai_mode_36_run_away(); return;
    case ai_mode::BackAway: ai_mode_37_back_off(); return;
    case ai_mode::HoldBlock: ai_mode_38_hold_block(); return;
    case ai_mode::BlockDive: ai_mode_39_block_dive(); return;
    case ai_mode::WalkToDownedOpponent: ai_mode_40_approach_downed(); return;
    case ai_mode::Taunt: ai_mode_41_taunt(); return;
    case ai_mode::TauntForFinisherMode: ai_mode_41_taunt(); return;
    case ai_mode::RunThenMove: ai_mode_43_running_strike(); return;
    case ai_mode::FlipDownedOpponent: ai_mode_44_c_left(); return;
    case ai_mode::StruggleWhileDazed: ai_mode_45_react_dazed(); return;
    case ai_mode::GetUp: ai_mode_46_get_up(); return;
    case ai_mode::LongWait: ai_mode_47_wait_long(); return;
    case ai_mode::DodgeDive: ai_mode_48_dodge_dive(); return;
    case ai_mode::WalkToPerchedOpponent: ai_mode_49_move_to_corner(); return;
    case ai_mode::RunToPerchedOpponent: ai_mode_49_move_to_corner(); return;
    case ai_mode::StrikeOncomingRunner: ai_mode_51_strike_facing(); return;
    case ai_mode::WalkRandomlyByZone: ai_mode_52_walk_zone(); return;
    case ai_mode::WalkToPartnerAndTag: ai_mode_53_walk_to_partner(); return;
    case ai_mode::GoOutsideToOpponent: ai_mode_54_go_outside(); return;
    case ai_mode::WalkToEdgeAndDive: ai_mode_55_walk_to_edge_and_dive(); return;
    case ai_mode::WalkToEdgeAndDiveAlternate: ai_mode_55_walk_to_edge_and_dive(); return;
    case ai_mode::RunToCornerAndClimb: ai_mode_57_run_to_corner_and_climb(); return;
    case ai_mode::RunToCornerAndClimbAlternate: ai_mode_57_run_to_corner_and_climb(); return;
    case ai_mode::ApronToRingMove: ai_mode_59_apron_to_ring_move(); return;
    case ai_mode::RunInDirection: ai_mode_60_run(); return;
    case ai_mode::HoldCaughtKick: ai_mode_61_kick_catch(); return;
    case ai_mode::BreakOutOfCaughtKick: ai_mode_62_leg_caught(); return;
    case ai_mode::WalkDownTheRing: ai_mode_63_walk_down(); return;
    case ai_mode::WalkToTeamCorner: ai_mode_64_walk_to_team_corner(); return;
    case ai_mode::CLeftAtDownedOpponentVariant1: ai_mode_65_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftAtDownedOpponentVariant2: ai_mode_65_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftAtDownedOpponentVariant3: ai_mode_65_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftAtDownedOpponentVariant4: ai_mode_65_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant1: ai_mode_69_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant2: ai_mode_69_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant3: ai_mode_69_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant4: ai_mode_69_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant5: ai_mode_69_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant1: ai_mode_74_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant2: ai_mode_74_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant3: ai_mode_74_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant4: ai_mode_74_approach_downed_opponent_and_act(); return;
    case ai_mode::CircleThenBlock: ai_mode_78_circle_then_block(); return;
    case ai_mode::WalkToOpponentZoneAxis: ai_mode_79_walk_to_opponent_zone_axis(); return;
    case ai_mode::RunningAttack: ai_mode_80_run_attack(); return;
    case ai_mode::LineUpOnLyingOpponent: ai_mode_81_vs_lying(); return;
    case ai_mode::PickTargetAndRun: ai_mode_82_run_to(); return;
    case ai_mode::RopesAerialAtDownedOpponent: ai_mode_83_walk_to(); return;
    case ai_mode::GoToCorner: ai_mode_84_go_to_corner(); return;
    case ai_mode::FinisherStickUpThenGrapple: ai_mode_85_finisher_taunt(); return;
    case ai_mode::PickUpDownedOpponent: ai_mode_86_pickup(); return;
    case ai_mode::StrikeExchangeDefend: ai_mode_87_held_random_buttons(); return;
    case ai_mode::CornerSetUp: ai_mode_88_corner_set_up(); return;
    case ai_mode::ReplyToRunner: ai_mode_89_vs_runner_reply(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant1: ai_mode_90_approach_downed_opponent_by_angle(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant2: ai_mode_90_approach_downed_opponent_by_angle(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant3: ai_mode_90_approach_downed_opponent_by_angle(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant4: ai_mode_90_approach_downed_opponent_by_angle(); return;
    case ai_mode::SpinDazedOpponent: ai_mode_94_spin_dazed_opponent(); return;
    case ai_mode::FetchCrowdWeapon: ai_mode_95_fetch_crowd_weapon(); return;
    case ai_mode::LockupDirectionMove: ai_mode_96_lockup_direction(); return;
    case ai_mode::LockupWalkToRing: ai_mode_97_walk_around(); return;
    case ai_mode::CircleBriefly: ai_mode_98_circle(); return;
    case ai_mode::MountAttack: ai_mode_99_ground_strikes(); return;
    case ai_mode::MountDefend: ai_mode_100_ground_strikes_defend(); return;
    case ai_mode::RunWithMoveVariant1: ai_mode_101_running(); return;
    case ai_mode::RunWithMoveVariant2: ai_mode_101_running(); return;
    case ai_mode::RunWithMoveVariant3: ai_mode_101_running(); return;
    case ai_mode::RunWithMoveVariant4: ai_mode_101_running(); return;
    case ai_mode::CLeftTurningAway: ai_mode_105_c_left_turn(); return;
    case ai_mode::LockupRearHold: ai_mode_106_rear_lockup_l(); return;
    case ai_mode::LockupCarry: ai_mode_107_rear_lockup_c_up(); return;
    case ai_mode::SpecialMove: ai_mode_108_special_move(); return;
    case ai_mode::LButtonAgainstRunner: ai_mode_109_l_vs_runner(); return;
    case ai_mode::CageClimbFromRun: ai_mode_110_cage_climb(); return;
    case ai_mode::CageClimbFromRunAlternate: ai_mode_110_cage_climb(); return;
    case ai_mode::WalkToEdgeThenCRight: ai_mode_112_walk_to_edge_then_c_right(); return;
    case ai_mode::WalkInDirectionVariant1: ai_mode_113_walk_dir(); return;
    case ai_mode::WalkInDirectionVariant2: ai_mode_113_walk_dir(); return;
    case ai_mode::WalkInDirectionVariant3: ai_mode_113_walk_dir(); return;
    case ai_mode::WalkToEdgeAndClimbOutVariant1: ai_mode_116_walk_to_edge_and_climb_out(); return;
    case ai_mode::WalkToEdgeAndClimbOutVariant2: ai_mode_116_walk_to_edge_and_climb_out(); return;
    case ai_mode::WalkToEdgeAndClimbOutVariant3: ai_mode_116_walk_to_edge_and_climb_out(); return;
    case ai_mode::CUpWithDpadDown: ai_mode_119_c_up_down(); return;
    case ai_mode::BlockWhenLevel: ai_mode_120_block_when_level(); return;
    case ai_mode::StrikeFromCageWall: ai_mode_121_strike_from_cage_wall(); return;
    case ai_mode::TimedFollowUpStrike: ai_mode_122_timed_follow_up_strike(); return;
    case ai_mode::RunOffRopes: ai_mode_123_run_ropes(); return;
    case ai_mode::ApronRunAndClimbIn: ai_mode_124_apron_run_and_climb_in(); return;
    default: break;
    }
    WM_UNDECOMPILED("an AI mode outside the table (g_ai_modes, A_AI_MODES)");
}

// N64 0x800FA644: the CPU's frame for `slot` (from wrestler_tick, before the state handler).
// No Mercy: ai_update (0x800F03F0). No move set / list pointers, no opponent's-partner pointer; ai_situation
// takes two arguments and runs before the distance; the distance can be measured on the cage walls
// laid flat (both up on the cage wall, place_action_flags 0x80); the overrides are this game's own (see below).
// - Sets the AI pointers: self, opponent (host), the partner's record (A_AI_PARTNER) and the partner's
//   opponent's (A_AI_PARTNER_OPP), the block (host).
// - Clears the stick and held / pressed.
// - Situations: own (+0x16), the opponent's (+0x22).
// - The distance record (+0x40: vec_xz_offset's out, with the distance at +0x44, the angle at +0x4C): with
//   both wrestlers up on the cage wall (place_action_flags 0x80) between their points on the walls laid flat
//   (cage_wall_unfold_point into 0x8016F150 / 0x8016EA90), else between both point_120.
// - The height difference (+0x3C); ai_update_perception; the four corners' distances (+0x50); the opponent's
//   lying body distance + 90 (+0x60); both ring quarters (+0x1C / +0x2A) and zones (+0x1E / +0x2C).
// - Copies both point_120 (and the word after) and the ten personality bytes; clears update_flags 0x01.
// Then the overrides:
// - An opponent taunting (0x1B / 0x1C), with block +0x12 set, self's opponent slot != partner slot,
//   where-flags 0x10B0, its health 51+ and not 100 under the opponent's, the opponent's 31+ with spirit
//   under 90, and the opponent's last 16 states holding fewer than three 0x1B and three 0x1C: mode 24
//   (when new).
// - An opponent in the TKO check (0x31) at place_action_flags 0x200 reads as situation 8.
// - Running (state 3 without run_flags 0x28, or 4) for 151 frames: mode 0.
// - By its own situation:
//   - always: 3 → 21, 5 → 22, 23 → 87;
//   - when new: 4 / 8 / 14 / 30-33 / 35 → 23, 9 / 11 / 12 → 45, 15 → 46, 16 → 17 (unless in 18, 96, 97,
//     106, 107), 19 → 9, 20 → 61, 21 → 62, 24 → 100, 28 → 19 (unless in 18), 29 → 99.
// - The opponent's situation 34 → 122.
// - In state 0xBA at place_action_flags 0x08 with the opponent lying (0x34, scratch_flags 0x02) → 123.
// - role_flags 0x08 at place_action_flags 0x10 for 151 frames (+0x30): mode 0.
// - The floor timer.
// - A watchdog that resets a mode (other than 19 / 99) that has run 300 frames.
// - The mode history; then the mode runs.
void ai_update(s8 slot) {
    if ((u32)slot >= 4)
        WM_UNDECOMPILED("slot out of range (the original does not check)");
    Wrestler *w = &g_wrestlers[slot];
    g_ai_self = w;
    if ((u32)w->opponent >= 4)
        WM_UNDECOMPILED("opponent slot out of range (the original does not check)");
    g_ai_opp = &g_wrestlers[w->opponent];
    // A_AI_PARTNER: the partner's record, an N64 pointer.
    mem_w32(A_AI_PARTNER, A_WRESTLERS + 1172u * (u32)(s32)w->partner);
    if ((u32)w->partner >= 4)
        WM_UNDECOMPILED("partner slot out of range (the original does not check)");
    s8 partner_opp = g_wrestlers[w->partner].opponent;
    g_ai_cur_block = &g_ai_blocks[slot];
    // A_AI_PARTNER_OPP: the partner's opponent's record, an N64 pointer.
    mem_w32(A_AI_PARTNER_OPP, A_WRESTLERS + 1172u * (u32)(s32)partner_opp);
    g_ai_cur_block->stick_x = 0;
    g_ai_cur_block->held = 0;
    g_ai_cur_block->pressed = 0;
    g_ai_cur_block->stick_y = 0;
    s32 situation = ai_situation(g_ai_self, g_ai_self);
    *(s16 *)((u8 *)g_ai_cur_block + 0x16) = (s16)situation;  // +0x16: own situation (No Mercy AI_SIT_SELF)
    situation = ai_situation(g_ai_opp, g_ai_self);
    g_ai_cur_block->sit_opp = (s16)situation;
    f32 *dist_rec = (f32 *)((u8 *)g_ai_cur_block + 0x40);  // +0x40: dx, distance (+0x44), dz, angle (+0x4C)
    if ((g_ai_self->place_action_flags & place_action_flags::CageWall) && (g_ai_opp->place_action_flags & place_action_flags::CageWall)) {
        // Both up on the cage wall: their points on the walls laid flat, built in RDRAM (0x8016F150 / 0x8016EA90).
        cage_wall_unfold_point(g_ai_self, g_ai_self->ring_zone, 1, 0x8016F150);
        cage_wall_unfold_point(g_ai_opp, g_ai_self->ring_zone, 1, 0x8016EA90);
        Vec3 self_side = {mem_f32(0x8016F150), mem_f32(0x8016F154), mem_f32(0x8016F158)};
        Vec3 opp_side = {mem_f32(0x8016EA90), mem_f32(0x8016EA94), mem_f32(0x8016EA98)};
        vec_xz_offset(&self_side, &opp_side, dist_rec);  // the return value (the distance) is dropped
    } else {
        vec_xz_offset(&g_ai_self->point_120, &g_ai_opp->point_120, dist_rec);
    }
    g_ai_cur_block->height_diff = absf(g_ai_self->point_120.y - g_ai_opp->point_120.y);
    ai_update_perception();
    for (s16 k = 0; k < 4; k++) {
        Vec3 corner;
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)k);  // the ring corners, (x, z) f32 pairs
        corner.y = 0.0f;  // ? the original leaves y (sp+20) unwritten; vec_xz_offset reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)k);
        f32 distance = vec_xz_offset(&g_ai_self->point_120, &corner, nullptr);
        ((f32 *)((u8 *)g_ai_cur_block + 0x50))[k] = distance;  // +0x50: the corners' distances (No Mercy AI_CORNERS)
    }
    Body body;
    lying_body_axis(g_ai_opp, &body, 0);
    f32 body_dist = body_radius_toward(&body, &g_ai_self->point_120);
    g_ai_cur_block->body_dist = (f32)((f64)body_dist + 90.0);
    s32 quarter = ring_quadrant(g_ai_self);
    g_ai_cur_block->quad_self = (s16)quarter;
    quarter = ring_quadrant(g_ai_opp);
    g_ai_cur_block->quad_opp = (s16)quarter;
    s32 zone = ring_zone_of(&g_ai_self->point_120);
    g_ai_cur_block->zone_self = (s16)zone;
    zone = ring_zone_of(&g_ai_opp->point_120);
    g_ai_cur_block->zone_opp = (s16)zone;
    Wrestler *self = g_ai_self;
    Wrestler *o = g_ai_opp;
    // point_120 and the word after it (point_120_w, +0xB8), copied raw.
    mem_wf32(A_AI_SELF_POINT, self->point_120.x);
    mem_wf32(A_AI_SELF_POINT + 4, self->point_120.y);
    mem_wf32(A_AI_SELF_POINT + 8, self->point_120.z);
    mem_w32(A_AI_SELF_POINT + 12, self->point_120_w);
    mem_wf32(A_AI_OPP_POINT, o->point_120.x);
    mem_wf32(A_AI_OPP_POINT + 4, o->point_120.y);
    mem_wf32(A_AI_OPP_POINT + 8, o->point_120.z);
    mem_w32(A_AI_OPP_POINT + 12, o->point_120_w);
    // The ten personality bytes, from the attribute record.
    mem_w8(A_AI_TRAIT_25, mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_standing_list)));  // trait +25
    mem_w8(A_AI_TRAIT_26, mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_standing_list) + 1));  // trait +26
    mem_w8(A_AI_TRAIT_30, mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_down_list)));
    mem_w8(A_AI_TRAIT_31, mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_down_list) + 1));
    mem_w8(A_AI_TRAIT_34, mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_traits)));  // trait +34
    mem_w8(A_AI_TRAIT_35, mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_traits) + 1));  // trait +35
    mem_w8(A_AI_TRAIT_36, mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_traits) + 2));  // trait +36
    mem_w8(A_AI_TRAIT_37, mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_traits) + 3));  // trait +37
    mem_w8(A_AI_TRAIT_38, mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_traits) + 4));
    u8 trait39 = mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_traits) + 5);
    self->update_flags &= (u16)~update_flags::RunAgain;
    mem_w8(A_AI_TRAIT_39, trait39);

    s16 opp_state = o->state;
    if (opp_state == state::Taunt || opp_state == state::CornerTaunt) {
        AiBlock *block = g_ai_cur_block;
        if (*(s16 *)((u8 *)block + 0x12) != 0 && self->opponent != self->partner &&
            (block->flags & (ai_flags::BothInRing | ai_flags::RingVsApron | ai_flags::ApronVsRing | ai_flags::BothOnFloor))) {
            s16 health = block->health, opp_health = block->opp_health;
            if (health - opp_health >= -99 && health >= 51 && opp_health >= 31 && block->opp_spirit < 90 &&
                ai_history_count(o->slot, state::Taunt, 16, 0) < 3 &&
                ai_history_count(g_ai_opp->slot, state::CornerTaunt, 16, 0) < 3)
                ai_set_mode_if_new(ai_mode::WaitAndWatch);
        }
    } else if (opp_state == state::TechnicalKnockoutStagger) {  // TKO check
        if (o->place_action_flags & place_action_flags::Down)
            g_ai_cur_block->sit_opp = 8;
    }

    self = g_ai_self;
    s16 own_state = self->state;
    if ((own_state == state::Running && !(self->run_flags & (run_flags::ToCorner | run_flags::Whipped))) || own_state == state::RunningRopeRebound) {
        AiBlock *block = g_ai_cur_block;
        block->run_time = (s16)(block->run_time + 1);
        if (block->run_time >= 151)
            ai_set_mode(ai_mode::Think);
    } else {
        g_ai_cur_block->run_time = 0;
    }

    switch (*(s16 *)((u8 *)g_ai_cur_block + 0x16)) {  // own situation; jump table 0x8014FAD8 (situation - 3)
    case 3: ai_set_mode(ai_mode::StruggleWhileHeldInLockup); break;
    case 23: ai_set_mode(ai_mode::StrikeExchangeDefend); break;
    case 5: ai_set_mode(ai_mode::ReverseWhip); break;
    case 4: case 8: case 14: case 30: case 31: case 32: case 33: case 35:
        ai_set_mode_if_new(ai_mode::GroundHold);
        break;
    case 9: case 11: case 12: ai_set_mode_if_new(ai_mode::StruggleWhileDazed); break;
    case 20: ai_set_mode_if_new(ai_mode::HoldCaughtKick); break;
    case 21: ai_set_mode_if_new(ai_mode::BreakOutOfCaughtKick); break;
    case 15: ai_set_mode_if_new(ai_mode::GetUp); break;
    case 19: ai_set_mode_if_new(ai_mode::AfterWhipDecision); break;
    case 24: ai_set_mode_if_new(ai_mode::MountDefend); break;
    case 16: {
        s16 mode = g_ai_cur_block->mode;
        if (mode < ai_mode::CircleBriefly) {
            if (mode >= ai_mode::LockupDirectionMove || mode == ai_mode::LockupPressMove)  // 96 / 97, 18
                break;
        } else if (mode < ai_mode::SpecialMove && mode >= ai_mode::LockupRearHold) {  // 106 / 107
            break;
        }
        ai_set_mode_if_new(ai_mode::LockupChooseAction);
        break;
    }
    case 28:
        if (g_ai_cur_block->mode != ai_mode::LockupPressMove)
            ai_set_mode_if_new(ai_mode::StrikeExchangeAttack);
        break;
    case 29: ai_set_mode_if_new(ai_mode::MountAttack); break;
    default: break;
    }
    if (g_ai_cur_block->sit_opp == 34)
        ai_set_mode_if_new(ai_mode::TimedFollowUpStrike);
    self = g_ai_self;
    if (self->state == state::RunToSidePoint && (self->place_action_flags & place_action_flags::InRing)) {
        o = g_ai_opp;
        if (o->state == state::LyingDown && (o->scratch_flags & 0x2))
            ai_set_mode_if_new(ai_mode::RunOffRopes);
    }
    self = g_ai_self;
    if ((self->role_flags & role_flags::Legal) && (self->place_action_flags & place_action_flags::OnApron)) {
        AiBlock *block = g_ai_cur_block;
        block->apron_time = (u16)(block->apron_time + 1);
        if ((s16)block->apron_time >= 151) {
            block->apron_time = 0;
            ai_set_mode(ai_mode::Think);
        }
    } else {
        g_ai_cur_block->apron_time = 0;
    }
    ai_floor_timer(g_ai_self->slot);
    // The watchdog: the mode last seen (0x8014D290, s16[4]) and how long it has run (0x8014D298, s16[4]).
    self = g_ai_self;
    u32 stuck_mode_addr = A_AI_STUCK_MODE + 2u * (u32)(s32)self->slot;
    s16 mode = g_ai_cur_block->mode;
    if (mem_s16(stuck_mode_addr) == mode) {
        u32 stuck_time_addr = A_AI_STUCK_TIME + 2u * (u32)(s32)self->slot;
        mem_w16(stuck_time_addr, (u16)(mem_u16(stuck_time_addr) + 1));
        if (mem_s16(A_AI_STUCK_TIME + 2u * (u32)(s32)self->slot) >= 300) {
            s16 current_mode = g_ai_cur_block->mode;
            if (current_mode != ai_mode::StrikeExchangeAttack && current_mode != ai_mode::MountAttack) {
                ai_set_mode_if_new(ai_mode::Think);
                mem_w16(A_AI_STUCK_MODE + 2u * (u32)(s32)g_ai_self->slot, g_ai_cur_block->mode);
                mem_w16(A_AI_STUCK_TIME + 2u * (u32)(s32)g_ai_self->slot, 0);
            }
        }
    } else {
        mem_w16(stuck_mode_addr, (u16)mode);
        mem_w16(A_AI_STUCK_TIME + 2u * (u32)(s32)self->slot, 0);
    }
    ai_mode_history_push(g_ai_self->slot);
    ai_mode_run(g_ai_cur_block->mode);  // g_ai_modes[mode] (A_AI_MODES), called through the table
}

// N64 0x800FAF84: the time the CPU has spent on the floor (place_action_flags 0x20) and not out of the fall
// (end_flags 0x01), as minutes / seconds / frames bytes at 0x8016EA80 + 3 x slot; cleared otherwise.
// No Mercy: ai_floor_timer (0x800F0D04). The place_action_flags bit is 0x20 (No Mercy 0x04); the frames byte is
// cleared after the seconds byte counts up, and the seconds byte after the minutes byte.
void ai_floor_timer(s8 slot) {
    u32 timer = A_AI_FLOOR_TIME + 3u * (u32)(s32)slot;
    if (!(g_ai_self->place_action_flags & place_action_flags::OnFloor) || (g_ai_self->end_flags & end_flags::Out)) {
        mem_w8(timer, 0);
        mem_w8(timer + 1, 0);
        mem_w8(timer + 2, 0);
        return;
    }
    mem_w8(timer + 2, (u8)(mem_u8(timer + 2) + 1));
    if (mem_s8(timer + 2) >= 30) {
        mem_w8(timer + 1, (u8)(mem_u8(timer + 1) + 1));
        mem_w8(timer + 2, 0);
    }
    if (mem_s8(timer + 1) >= 60) {
        mem_w8(timer, (u8)(mem_u8(timer) + 1));
        mem_w8(timer + 1, 0);
    }
}

// N64 0x800FB08C: the slot's last ten modes (0x8016ECD8 + 20 x slot): a new non-zero mode is pushed in
// front.
// No Mercy: ai_mode_history_push (0x800F0DA4). No difference found.
void ai_mode_history_push(s8 slot) {
    s16 mode = g_ai_cur_block->mode;
    if (mode == ai_mode::Think)
        return;
    u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)slot;
    if (mode == mem_s16(history))
        return;
    for (s32 i = 9; i > 0; i--)
        mem_w16(history + 2u * (u32)i, mem_u16(history + 2u * (u32)(i - 1)));
    mem_w16(history, g_ai_cur_block->mode);
}

// N64 0x800FB1A0: how often `value` is among the first n (at most 16) entries of the slot's state history
// (0x8016ED30 + 32 x slot); with mode 1 the count's sign bit (always 0), other modes 0.
// No Mercy: ai_history_count (0x800F0E78). No difference found.
s8 ai_history_count(s8 slot, s16 value, s8 n, s8 mode) {
    if (n >= 17)
        n = 16;
    s32 count = 0;
    u32 history = A_STATE_HISTORY + 32u * (u32)(s32)slot;
    for (s32 i = 0; i < n; i++)
        count += mem_s16(history + 2u * (u32)i) == value;
    if (mode == 0)
        return (s8)count;
    if (mode != 1)
        return 0;
    return (s8)((u32)count >> 31);
}

// N64 0x800FB240: the CPU's choice (from mode 0). In order:
// No Mercy: ai_choose_mode (0x800F0EF0). The focus flags and the where-class share the block's +0x64 word
// (No Mercy keeps them apart, +0x80 / +0x82), the where bits are this game's own; the follower's part has no
// arena check and always ends in ai_decide_in_ring's sibling ai_decide_ring_simple (No Mercy ai_decide_ring_simple
// only in ring arenas, C-right elsewhere);
// not standing only presses the d-pad after 151 frames running (no ladder); the weak-opponent byte reads two
// per-slot s16 words; no partner-hold R press (state 0x8C just skips the deciders); no backstage, raised-place,
// ladder or elimination deciders; where 0x1000 calls ai_decide_floor even in state 0x8C; no C-left object pick.
// - A following wrestler (role_flags 0x01), when no other present (+0x02 not -1) line-up wrestler (role_flags 0x02)
//   is marked entrant_flags 0x02: in a hurt state (0x15-0x17, 0x30, 0x4A, 0x4C, 0x4E, 0x59, 0x5B, 0x65, 0x67,
//   0x69, 0x6B, 0x6E) each new one counts +0x34 down; below 0 it sets flag 0x04 and re-rolls 0-7 (other
//   states only note the state at +0x20).
//   - Flag 0x08: within 300 (vec_xz_within) and sharing a place (place_action_flags 0xB8): on to the line-up part;
//     else flags 0x04 / 0x08 clear, done.
//   - Flag 0x04: slot ^ 1's opposite ((slot & 1) ^ 1), then that | 2: one whose opponent is the CPU within
//     120: already its opponent → flag 0x08, else ai_press_focus_switch; done. None: ai_decide_ring_simple, done.
//   - Neither: ai_decide_ring_simple, done.
// - A line-up wrestler (role_flags 0x02, not itself entrant_flags 0x02) with no other marked: ai_decide_ring_simple,
//   done.
// - Not standing (situation != 1): in states 3 / 4 for 151+ frames running (+0x32) presses 0x0F00; done.
// - Standing: 0x8016EEE8[slot] = 1 when the opponent looks weak (health < 30, spirit < 50) and either
//   0x8016ECCA[slot] or 0x8016EA72[slot] is set, else 0. Unless in state 0x8C (carry), the deciders by
//   where-flag: 0x10 / 0x20 ai_decide_in_ring, 0x40 ai_decide_ring_vs_floor, 0x200 ai_decide_apron_vs_floor,
//   0x80 ai_decide_apron_vs_ring, 0x400 / 0x800 ai_decide_floor_vs_ring, 0x100 ai_decide_apron_vs_apron, 0x2000
//   ai_decide_vs_cage_wall, 0x4000 ai_decide_cage_wall_vs_ring, 0x8000 ai_decide_both_cage_wall; then 0x1000
//   ai_decide_floor.
void ai_choose_mode() {
    Wrestler *self = g_ai_self;
    s16 i;
    if (self->role_flags & role_flags::RingsideAlly) {
        s8 own_slot = self->slot;
        for (i = 0; i < 4; i++) {
            if (i == own_slot)
                continue;
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1 || !(other->role_flags & role_flags::RunIn))
                continue;
            if (other->entrant_flags & entrant_flags::FreshRunIn)
                break;
        }
        if (i != 4)
            goto line_up;
        switch (g_ai_self->state) {  // jump table 0x8014FB60 (state - 21)
        case state::RunIntoWall: case state::RunIntoBarrier: case state::RunKnockoutFall:
        case state::KnockedDown: case state::GroundGrappleDefender: case state::GroundHoldDefender:
        case state::PinFromMoveDefender: case state::MoveDefender: case state::StrikeExchangeDefender:
        case state::MoveFollowUpDefender: case state::CatchWhippedRunnerDefender: case state::ChainMoveDefender:
        case state::CarryMoveDefender: case state::HitWhileDown: {
            AiBlock *block = g_ai_cur_block;
            if (!(block->flags & ai_flags::RefocusDue)) {
                s16 cur_state = g_ai_self->state;
                if (block->last_state != cur_state) {
                    block->last_state = (s16)cur_state;
                    block->focus_count = (s16)(block->focus_count - 1);
                    if (block->focus_count < 0) {
                        block->flags |= ai_flags::RefocusDue;
                        s16 roll = (s16)rand_pool_next();
                        g_ai_cur_block->focus_count = (s16)(roll % 8);
                    }
                }
            }
            break;
        }
        default:
            g_ai_cur_block->last_state = (s16)g_ai_self->state;
            break;
        }
        u16 focus_flags = g_ai_cur_block->flags;
        if (focus_flags & ai_flags::Refocused) {
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
            if ((s8)vec_xz_within(&self_point, &opp_point, 300.0f, nullptr) != 0 &&
                (g_ai_self->place_action_flags & g_ai_opp->place_action_flags & place_action_flags::AnyPlace))
                goto line_up;
            g_ai_cur_block->flags &= (u16)~(ai_flags::RefocusDue | ai_flags::Refocused);
            return;
        }
        if (focus_flags & ai_flags::RefocusDue) {
            s8 first = (s8)(((u8)g_ai_self->slot & 1) ^ 1);
            s8 candidate = first;
            bool found = false;
            if (g_wrestlers[candidate].opponent == g_ai_self->slot) {
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                found = (s8)vec_xz_within(&self_point, &g_wrestlers[candidate].point_120, 120.0f, nullptr) != 0;
            }
            if (!found) {
                candidate = (s8)(first | 2);
                if (g_wrestlers[candidate].opponent != g_ai_self->slot) {
                    ai_decide_ring_simple();
                    return;
                }
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                if ((s8)vec_xz_within(&self_point, &g_wrestlers[candidate].point_120, 120.0f, nullptr) == 0) {
                    ai_decide_ring_simple();
                    return;
                }
            }
            if (g_ai_self->opponent == candidate)
                g_ai_cur_block->flags |= ai_flags::Refocused;
            else
                ai_press_focus_switch();
            return;
        }
        ai_decide_ring_simple();
        return;
    }
line_up:
    self = g_ai_self;
    if ((self->role_flags & role_flags::RunIn) && !(self->entrant_flags & entrant_flags::FreshRunIn)) {
        s8 own_slot = self->slot;
        for (i = 0; i < 4; i++) {
            if (i == own_slot)
                continue;
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1 || !(other->role_flags & role_flags::RunIn))
                continue;
            if (other->entrant_flags & entrant_flags::FreshRunIn)
                break;
        }
        if (i == 4) {
            ai_decide_ring_simple();
            return;
        }
    }
    AiBlock *block = g_ai_cur_block;
    if (*(s16 *)((u8 *)block + 0x16) != 1) {  // own situation not standing
        s16 cur_state = g_ai_self->state;
        // run / run rebound
        if (cur_state <= state::RunningRopeRebound && cur_state >= state::Running && block->run_time >= 151)
            block->pressed = btn::DPad;  // all four d-pad bits
        return;
    }
    bool weak = false;
    if (block->opp_health < 30 && block->opp_spirit < 50) {
        s8 own_slot = g_ai_self->slot;
        if (mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)own_slot) != 0 ||
            mem_s16(A_AI_FINISHER + 2u * (u32)(s32)own_slot) != 0) {
            mem_w8(A_AI_FINISH_PLAN + (u32)(s32)own_slot, 1);  // the weak-opponent byte (No Mercy 0x8016B718)
            weak = true;
        }
    }
    if (!weak)
        mem_w8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot, 0);
    if (g_ai_self->state != state::CarryAttacker) {
        if (g_ai_cur_block->flags & ai_flags::BothInRing) ai_decide_in_ring();
        if (g_ai_cur_block->flags & ai_flags::RingVsApron) ai_decide_in_ring();
        if (g_ai_cur_block->flags & ai_flags::RingVsFloor) ai_decide_ring_vs_floor();
        if (g_ai_cur_block->flags & ai_flags::ApronVsFloor) ai_decide_apron_vs_floor();
        if (g_ai_cur_block->flags & ai_flags::ApronVsRing) ai_decide_apron_vs_ring();
        if (g_ai_cur_block->flags & ai_flags::FloorVsRing) ai_decide_floor_vs_ring();
        if (g_ai_cur_block->flags & ai_flags::FloorVsApron) ai_decide_floor_vs_ring();
        if (g_ai_cur_block->flags & ai_flags::BothOnApron) ai_decide_apron_vs_apron();
        if (g_ai_cur_block->flags & ai_flags::RingVsCageWall) ai_decide_vs_cage_wall();
        if (g_ai_cur_block->flags & ai_flags::CageWallVsRing) ai_decide_cage_wall_vs_ring();
        if (g_ai_cur_block->flags & ai_flags::BothOnCageWall) ai_decide_both_cage_wall();
    }
    if (g_ai_cur_block->flags & ai_flags::BothOnFloor)
        ai_decide_floor();
}

// N64 0x800FC9C8: the standing engage roll.
// No Mercy: ai_decide_engage_chance (0x800F25D4).
// - The apron boost needs where 0x20 with match type 0x400 and rule 0x400 (No Mercy where 0x02 with block
//   flag 0x40).
// - Chance B comes from an unsigned table.
// - The held test is the opponent's +0x58 & 0x03.
// - Failing A has no meter-mode branch (33 / 24 on skill).
// - The apron-rule path presses mode 1 when B fails.
// Here:
// - Chance A = skill x the trait +37 rate (0x8014D35C, f32) x 1.2, x 1.75 with meter_flags 0x04, x 1.5 with
//   meter_flags 0x02, x 1.25 against an opponent on the apron (where 0x20) under match type and rule 0x400,
//   x 1.15 / x 1.3 on the floor (place_action_flags 0x20) with trait +38 2 / 3, x 1.5 when not faced by the opponent;
//   each step truncated, the next one starting from its low 16 bits.
// - Chance B = trait +34's 0x8014D350 (u16) (+50 with where 0x20).
// - An opponent with +0x58 & 0x03 forces A 100 and B 1000.
// - Under type and rule 0x400 with where 0x20: failing A nothing; A only mode 1; A then B 3 or 7
//   (ai_chance_by_opp_health).
// - Otherwise: A then B 3 / 7; A only 1 / 2 (the health roll); failing A 33 on a skill roll, else 24.
void ai_decide_engage_chance() {
    AiBlock *block = g_ai_cur_block;
    s8 trait37 = mem_s8(A_AI_TRAIT_37);  // personality byte +37
    f32 rate = mem_f32(0x8014D35C + 4u * (u32)(s32)trait37);
    s32 chance_a = (s32)((f64)((f32)block->skill * rate) * 1.2);
    u8 self_meter_flags = g_ai_self->meter_flags;
    if (self_meter_flags & meter_flags::FinisherMode)
        chance_a = (s32)((f64)(s16)chance_a * 1.75);
    if (self_meter_flags & meter_flags::Special)
        chance_a = (s32)((f64)(s16)chance_a * 1.5);
    if ((block->flags & ai_flags::RingVsApron) && (g_match_type & match_type::Elimination) &&
        (g_match_rules & match_rules::OverTheTop))
        chance_a = (s32)((f64)(s16)chance_a * 1.25);
    if (g_ai_self->place_action_flags & place_action_flags::OnFloor) {
        s8 trait38 = mem_s8(A_AI_TRAIT_38);
        if (trait38 == 2)
            chance_a = (s32)((f64)(s16)chance_a * 1.15);
        if (trait38 == 3)
            chance_a = (s32)((f64)(s16)chance_a * 1.3);
    }
    if ((s8)ai_faced_by(g_ai_self, g_ai_opp) == 0)
        chance_a = (s32)((f64)(s16)chance_a * 1.5);
    s32 chance_b;
    if (g_ai_cur_block->flags & ai_flags::RingVsApron)
        chance_b = mem_u16(0x8014D350 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)) + 50;  // personality byte +34
    else
        chance_b = mem_u16(0x8014D350 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if (g_ai_opp->hold_flags & hold_flags::InHold) {
        chance_a = 100;
        chance_b = 1000;
    }
    s16 mode;
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop) &&
        (g_ai_cur_block->flags & ai_flags::RingVsApron)) {
        if ((s8)chance_check((s16)chance_a) == 0)
            return;
        if ((s8)chance_check((s16)chance_b) == 0)
            mode = ai_mode::EngageNearbyOpponent;
        else
            mode = (s8)ai_chance_by_opp_health() != 0 ? ai_mode::Strike : ai_mode::StrikeThenFollowUp;
    } else if ((s8)chance_check((s16)chance_a) != 0) {
        if ((s8)chance_check((s16)chance_b) != 0)
            mode = (s8)ai_chance_by_opp_health() != 0 ? ai_mode::Strike : ai_mode::StrikeThenFollowUp;
        else
            mode = (s8)ai_chance_by_opp_health() != 0 ? ai_mode::EngageNearbyOpponent : ai_mode::GrappleApproach;
    } else {
        mode = (s8)chance_check(g_ai_cur_block->skill) != 0 ? ai_mode::WalkTowardOpponent : ai_mode::WaitAndWatch;
    }
    ai_set_mode(mode);
}

// N64 0x800FD4CC: the CPU on the apron, its opponent on the floor (AI where-class 0x200, from ai_choose_mode).
// No Mercy: ai_decide_apron_vs_floor (0x800F312C).
// - The tag deciders are called one by one here (No Mercy's ai_decide_tag, with its triple-threat
//   ai_tag_extra under type 0x10000).
// - The opening test is type 0x400 with rule 0x400 (no legal-man test).
// - The illegal-man drop (27) tests role_flags 0x08 on both and rule 0x04 instead of the AI walk flag.
// - The carried-opponent check is situation 30.
// - The apron walk needs the apron (+0x40 0x10), type 0x200, no rule 0x40 and role_flags 0x08 clear.
// - The count-out entry tests the opponent on the floor and the count byte 0x8016ECC0 below 6 (no legal-man
//   or type test).
// - The mode history check reads only the first five entries.
// - On a different side: rule 0x04 or a failed round chance goes in (25); a passed one drops to the floor (27)
//   unless 25 is recent (then 25).
// - After the dive / climb the round chance also needs rule 0x04 clear.
// - Failing everything: 98 after a recent 27 / 28, else 25 (no legal-man test).
// In order:
// - Rule 0x400 under type 0x400: mode 25 (No Mercy's 33, back into the ring).
// - The tag deciders: ai_focus_switch_check, ai_tag_help_check, ai_tag_reach_check then ai_tag_reach, and in
//   type 0x10000 ai_tag_extra.
// - Neither has role_flags 0x08, no rule 0x04, allowed into the ring (illegal_man_may_be_in_ring): 27 (No Mercy's 35).
// - An opponent being carried (30, state 0x8D): ai_decide_vs_carried.
// - On the apron in type 0x200 without rule 0x40, role_flags 0x08 clear: ai_apron_walk for 52 (walk by zone).
// - An opponent on the floor with count-outs on and the count byte below 6: 25.
// - The trait level flag (No Mercy's ai_trait_flag2, inlined): trait +31 / +30 against a downed opponent (8),
//   else +26 / +25, by perceived health below 100.
// - The round chance (for 27, down to the floor: 0x8014D3B8 by trait +38, +150 under rule 0x100) and
//   the dive chance (0x8014D3AC by +38).
// - A skill roll; failing it, the last step.
// - Another ring side: rule 0x04 or a failed round chance 25; else 27, or 25 when 25 is recent.
// - The same side, the dive chance by the opponent's situation (the +N only with the flag):
//   - 8: +200, the climb bit 0x100;
//   - 9 / 13: +300; a lying opponent, 13, may first draw the trait +39 chance 0x8014D3C4 for 41, not in
//     finisher mode;
//   - 11 / 12: +200, both chances halved;
//   - else: +200, the dive chance halved.
//   - The dive chance: 50% the apron jump (ai_decide_apron_jump), else the climb (ai_try_corner_climb) with
//     that bit in attrs +0x34.
//   - Then the round chance, without rule 0x04 and 25 not recent: 27.
// - Last: 98 (circle) after a recent 27 or 28, else 25.
void ai_decide_apron_vs_floor() {
    // The first five entries of the CPU's AI mode history (0x8016ECD8 + 20 x slot, s16 each; ai_mode_history_push
    // fills it). No Mercy calls ai_mode_recent(mode, 10); here the loop is inline and stops at five.
    auto mode_recent = [](s32 mode) -> s32 {
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 5; i++)
            if (mem_s16(history + 2u * (u32)i) == mode)
                return 1;
        return 0;
    };
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop)) {
        ai_set_mode(ai_mode::HeadForRing);  // back into the ring (No Mercy's 33)
        return;
    }
    if (ai_focus_switch_check())
        return;
    if (ai_tag_help_check())
        return;
    if (ai_tag_reach_check() && ai_tag_reach())  // No Mercy's ai_tag_reach_check, ai_tag_reach
        return;
    if ((g_match_type & match_type::TripleThreat) && ai_tag_extra())
        return;
    if (!(g_ai_self->role_flags & role_flags::Legal) && !(g_ai_opp->role_flags & role_flags::Legal) &&
        !(g_match_rules & match_rules::InRingOnly) && illegal_man_may_be_in_ring(g_ai_self->slot)) {
        ai_set_mode(ai_mode::DropOffApron);  // No Mercy's 35
        return;
    }
    if (g_ai_cur_block->sit_opp == 30 && ai_decide_vs_carried())  // being carried: No Mercy's 38
        return;
    if ((g_ai_self->place_action_flags & place_action_flags::OnApron) && (g_match_type & match_type::Tag) &&
        !(g_match_rules & match_rules::NoTag) && !(g_ai_self->role_flags & role_flags::Legal) && ai_apron_walk()) {
        ai_set_mode(ai_mode::WalkRandomlyByZone);  // No Mercy's 60
        return;
    }
    // 0x8016ECC0: the count-out count (No Mercy's A_COUNTOUT_LEFT, s32 there, < 5).
    if ((g_ai_opp->place_action_flags & place_action_flags::OnFloor) && mem_s8(A_COUNTOUT_OPTION) != countout::Off &&
        mem_s8(A_COUNTOUT_LEFT) < 6) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    // No Mercy's ai_trait_flag2, inlined: the trait picked by the opponent's situation and perceived health is 2.
    s32 trait_flag2 = 0;
    if (g_ai_cur_block->sit_opp == 8) {  // downed
        if (g_ai_cur_block->opp_health >= 100)
            trait_flag2 = mem_s8(A_AI_TRAIT_30) == down_list::ListC;
        else
            trait_flag2 = mem_s8(A_AI_TRAIT_31) == down_list::ListC;
    } else {
        s8 trait;
        if (g_ai_cur_block->opp_health >= 100)
            trait = mem_s8(A_AI_TRAIT_25);  // trait +25 (ai_update copies attrs +25 there)
        else
            trait = mem_s8(A_AI_TRAIT_26);  // trait +26
        if (trait == standing_list::Flying)
            trait_flag2 = 1;
    }
    s16 round_chance;
    if (g_match_rules & match_rules::FallsCountAnywhere)
        round_chance = (s16)(mem_u16(0x8014D3B8 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) + 150);
    else
        round_chance = (s16)mem_u16(0x8014D3B8 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
    s16 dive_chance = (s16)mem_u16(0x8014D3AC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
    if (chance_check(g_ai_cur_block->skill)) {
        if (g_ai_cur_block->zone_self != g_ai_cur_block->zone_opp) {
            if (g_match_rules & match_rules::InRingOnly) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
            if (!chance_check(round_chance)) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
            ai_set_mode(mode_recent(ai_mode::HeadForRing) ? ai_mode::HeadForRing : ai_mode::DropOffApron);
            return;
        }
        u32 climb_bit = 128;
        switch ((s16)(g_ai_cur_block->sit_opp - 8)) {  // jump table 0x8014FE38
        case 0:  // 8: downed
            if (trait_flag2)
                dive_chance = (s16)(dive_chance + 200);
            climb_bit = 256;
            break;
        case 1: case 5:  // 9, 13 (lying)
            if (g_ai_cur_block->sit_opp == 13 &&
                chance_check(mem_s16(0x8014D3C4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) &&
                !(g_ai_self->meter_flags & meter_flags::FinisherMode)) {  // not in finisher mode
                ai_set_mode(ai_mode::Taunt);  // No Mercy's 49
                return;
            }
            if (trait_flag2)
                dive_chance = (s16)(dive_chance + 300);
            break;
        case 3: case 4:  // 11, 12
            if (trait_flag2)
                dive_chance = (s16)(dive_chance + 200);
            dive_chance = (s16)(dive_chance / 2);
            round_chance = (s16)(round_chance / 2);
            break;
        default:
            if (trait_flag2)
                dive_chance = (s16)(dive_chance + 200);
            dive_chance = (s16)(dive_chance / 2);
            break;
        }
        if (chance_check(dive_chance)) {
            if (chance_check(500)) {
                if (ai_decide_apron_jump())
                    return;
            } else if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & climb_bit) && ai_try_corner_climb()) {
                return;
            }
        }
        if (chance_check(round_chance) && !(g_match_rules & match_rules::InRingOnly) &&
            !mode_recent(ai_mode::HeadForRing)) {
            ai_set_mode(ai_mode::DropOffApron);
            return;
        }
    }
    if (mode_recent(ai_mode::DropOffApron) || mode_recent(ai_mode::LeaveRingThroughRopes))  // No Mercy's 35 / 36
        ai_set_mode(ai_mode::CircleBriefly);  // No Mercy's 104
    else
        ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x800FE57C: the CPU on the apron deciding what to do there (1 when it is done for the frame; called by
// ai_decide_apron_vs_ring for a CPU without role_flags 0x08).
// No Mercy: ai_decide_apron_side (0x800F3D70). What differs:
// - Here it returns a value.
// - Allowed into the ring it only checks the target in the ring (25; else 0, no floor case).
// - The history count is over the opponent's 16 states for 27 and its test (count < 0) is never true, so a
//   passed trait +39 roll always gives 41.
// - Within 160 a failed skill roll, and every fall-through, still return 1.
// - The opponent-targeting checks are situations 6 / 10.
// - The last step tests the opponent's +0x40 0x01 only, with no 130 distance check and no flag tests on the
//   modes (3 / 1).
// In order:
// - Allowed into the ring (illegal_man_may_be_in_ring): the target is the opponent, or its slot ^ 1 when it has
//   role_flags 0x08; in the ring mode 25, else 0.
// - A skill roll, then for each other wrestler running (state 3) within 160 of the CPU's point and facing
//   within 284 of it: 80% (40% for the partner) mode 4.
// - ai_apron_walk: 52.
// - Against an opponent in situation 8 / 9 / 13, or beyond 250 (perceived): the trait +39 chance (0x8014D420)
//   for 41, else the list 0x8014D414.
// - Within 160 and a skill roll: an opponent targeting the CPU in situation 6 (trait +35, 0x8014D430) or 10
//   (trait +36, 0x8014D428) chance: 4.
// - An opponent without +0x40 0x01: the trait +37 chance (0x8014D438), then the trait +34 chance (0x8014D444)
//   for 3, else 1.
s8 ai_decide_apron_side() {
    if (illegal_man_may_be_in_ring(g_ai_self->slot)) {
        Wrestler *o = g_ai_opp;
        s8 target = (o->role_flags & role_flags::Legal) ? (s8)(o->slot ^ 1) : o->slot;
        if ((u32)target >= 4)
            WM_UNDECOMPILED("apron target slot out of range (the original does not check)");
        if (!(g_wrestlers[target].place_action_flags & place_action_flags::InRing))  // not in the ring
            return 0;
        ai_set_mode(ai_mode::HeadForRing);  // No Mercy's 33
        return 1;
    }
    if (chance_check(g_ai_cur_block->skill)) {
        for (s8 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            if (other->slot == g_ai_self->slot)
                continue;
            if (other->state != state::Running)
                continue;
            // A_AI_SELF_POINT: ai_update's copy of the CPU's point_120 (RDRAM), copied to a host temporary.
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            f32 offset[4];  // sp+16: dx, distance, dz, then the angle as an s32
            if (!((f64)vec_xz_offset(&other->point_120, &self_point, offset) < 160.0))
                continue;
            s32 angle;
            std::memcpy(&angle, &offset[3], 4);  // lw sp+28
            if (abs_i(angle_diff(angle, other->facing)) >= 284)
                continue;
            // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
            const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
            if (chance_check((s16)(other->slot == partner->slot ? 400 : 800))) {
                ai_set_mode(ai_mode::ShortBlockHold);  // hold R (No Mercy's 7)
                return 1;
            }
        }
    }
    if (ai_apron_walk()) {
        ai_set_mode(ai_mode::WalkRandomlyByZone);  // No Mercy's 60
        return 1;
    }
    f64 dist = (f64)g_ai_cur_block->dist_p;
    if ((u32)((u16)g_ai_cur_block->sit_opp - 8) < 2 || g_ai_cur_block->sit_opp == 13 || dist > 250.0) {
        if (chance_check(mem_s16(0x8014D420 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
            // No Mercy's ai_history_count(o->slot, 27, 16, 1), inlined: the opponent's last 16 states
            // (0x8016ED30 + 32 x slot) counted for 27; the test is count < 0, never true.
            u32 history = A_STATE_HISTORY + 32u * (u32)(s32)g_ai_opp->slot;
            s32 count = 0;
            for (s32 i = 0; i < 16; i++)
                count += mem_s16(history + 2u * (u32)i) == state::Taunt;
            if (!(count < 0)) {
                ai_set_mode(ai_mode::Taunt);  // No Mercy's 49
                return 1;
            }
        }
        ai_pick_mode_weighted(0x8014D414);
        return 1;
    }
    if (!(dist < 160.0))
        return 1;
    if (!chance_check(g_ai_cur_block->skill))
        return 1;
    if (g_ai_opp->opponent == g_ai_self->slot) {
        if (g_ai_cur_block->sit_opp == 6) {
            if (chance_check(mem_s16(0x8014D430 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35)))) {  // trait +35
                ai_set_mode(ai_mode::ShortBlockHold);
                return 1;
            }
        } else if (g_ai_cur_block->sit_opp == 10) {
            if (chance_check(mem_s16(0x8014D428 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36)))) {  // trait +36
                ai_set_mode(ai_mode::ShortBlockHold);
                return 1;
            }
        }
    }
    if (g_ai_opp->place_action_flags & place_action_flags::Busy)  // ? +0x40 0x01 (No Mercy tests action_flags Busy here)
        return 1;
    if (!chance_check(mem_s16(0x8014D438 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))  // trait +37
        return 1;
    // trait +34: strike (3, No Mercy's 6), else 1 (No Mercy's 1)
    ai_set_mode(chance_check(mem_s16(0x8014D444 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34))) ? ai_mode::Strike
                                                                                       : ai_mode::EngageNearbyOpponent);
    return 1;
}

// N64 0x800FE9A8: the CPU on the floor, its opponent in the ring (AI where-class 0x400) or on the apron (0x800).
// No Mercy: ai_decide_floor_vs_ring (0x800F4164).
// - The tag deciders are called one by one (No Mercy's ai_decide_tag order differs: the role_flags entry check
//   comes before ai_tag_extra).
// - The three history checks (own 15 over 10 entries, the opponent's 0x7A and 0x9F over 16) test count < 0
//   and never act.
// - A failed skill roll returns without a mode.
// - The armed entry needs weapon_flags 0x01 (no legal test) and gives 26 only.
// - meter_flags 0x02 gives 25 outright.
// - Within 160 a passed situation chance always enters (25: no 50% 33 / 34), at an opponent in the ring the
//   grapple is 1 only when the CPU is unarmed (weapon_flags 0x01), and the apron grapple's 7 / 3 choice is by
//   situation 9.
// - The beyond-160 weapon chance is masked by end_flags 0x01 and illegal_man_may_be_in_ring only in type 0x200 without
//   rule 0x40 for a CPU without role_flags 0x08.
// - Within 160 no case for an opponent attacking the CPU (No Mercy's situation 8: 46 / 47).
// In order:
// - ai_decide_floor_timeout, ai_focus_switch_check, ai_tag_help_check, ai_tag_reach_check then ai_tag_reach.
// - role_flags 0x01 against an opponent with role_flags 0x02 and entrant_flags 0x02: 26.
// - Type 0x10000: ai_tag_extra. Situations 0x11 / 0x16: ai_decide_wait_or_engage.
// - A skill roll. Armed (weapon_flags 0x01) with trait +38 at 3 at an opponent in the ring: 26. meter_flags 0x02: 25.
// - Within 160 (perceived):
//   - Unless the opponent is downed (8) or has +0x40 0x03, the trait +38 chance (0x8014D488): in the ring 1
//     when unarmed; on the apron the trait +34 chance (0x8014D4A0) for 7 against 9, else 3, failing it 1
//     when unarmed.
//   - Else the +38 chance (0x8014D47C), doubled against 8 / 9 / 13, halved otherwise, for 25, else the list
//     0x8014D464.
// - Beyond 160:
//   - An opponent on the apron (+0x40 0x10, not 0x05) of the same zone beyond 220: the trait +37 chance
//     (0x8014D494) for 8.
//   - Unarmed: the weapon chance (0x8014D470 by +38 times 0x8014D4B4 by attrs +6) for 95, then the trait +39
//     chance (0x8014D4AC) for 30.
//   - The +38 chance (0x8014D47C) for 25, else the list 0x8014D450.
// VPW2: ai_decide_floor_vs_ring (0x8010057C).
void ai_decide_floor_vs_ring() {
    // No Mercy's ai_history_count(slot, value, n, 1), inlined: counts value among the first n of the slot's
    // 16-entry state history (0x8016ED30 + 32 x slot); the original then tests count < 0.
    auto history_count = [](s8 slot, s32 value, s32 n) -> s32 {
        u32 history = A_STATE_HISTORY + 32u * (u32)(s32)slot;
        s32 count = 0;
        for (s32 i = 0; i < n; i++)
            count += mem_s16(history + 2u * (u32)i) == value;
        return count;
    };
    if (ai_decide_floor_timeout())
        return;
    if (ai_focus_switch_check())
        return;
    if (ai_tag_help_check())
        return;
    if (ai_tag_reach_check() && ai_tag_reach())  // No Mercy's ai_tag_reach_check, ai_tag_reach
        return;
    if ((g_ai_self->role_flags & role_flags::RingsideAlly) && (g_ai_opp->role_flags & role_flags::RunIn) &&
        (g_ai_opp->entrant_flags & entrant_flags::FreshRunIn)) {
        ai_set_mode(ai_mode::HeadForRingAlternate);  // into the ring from the floor (No Mercy's 34)
        return;
    }
    if ((g_match_type & match_type::TripleThreat) && ai_tag_extra())
        return;
    if (g_ai_cur_block->sit_opp == 0x11 || g_ai_cur_block->sit_opp == 0x16) {  // diving (No Mercy's 25 / 26)
        ai_decide_wait_or_engage();
        return;
    }
    // ? Three history checks that can never act (a count is never negative), kept as the original has them.
    if (history_count(g_ai_self->slot, state::PutIntoRingAttacker, 10) < 0) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (history_count(g_ai_opp->slot, state::ClimbOnto, 16) < 0) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (history_count(g_ai_opp->slot, state::ThroughRopesIntoRing, 16) < 0) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (!chance_check(g_ai_cur_block->skill))
        return;
    if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3 &&
        (g_ai_opp->place_action_flags & place_action_flags::InRing)) {
        ai_set_mode(ai_mode::HeadForRingAlternate);
        return;
    }
    if (g_ai_self->meter_flags & meter_flags::Special) {  // ? No Mercy's SPECIAL bit
        ai_set_mode(ai_mode::HeadForRing);  // No Mercy's 33
        return;
    }
    f64 dist = (f64)g_ai_cur_block->dist_p;
    if (dist < 160.0) {
        s16 grab_chance = (s16)mem_u16(0x8014D488 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
        if (g_ai_cur_block->sit_opp != 8 && !(g_ai_opp->place_action_flags & 0x3) && chance_check(grab_chance)) {
            u16 location = g_ai_opp->place_action_flags;
            if (!(location & place_action_flags::InRing)) {  // not in the ring
                if (!(location & place_action_flags::OnApron))  // nor on the apron
                    return;
                if (chance_check(mem_s16(0x8014D4A0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {  // trait +34
                    if (g_ai_cur_block->sit_opp == 9)
                        ai_set_mode(ai_mode::StrikeThenFollowUp);  // No Mercy's 9
                    else
                        ai_set_mode(ai_mode::Strike);  // No Mercy's 6
                    return;
                }
            }
            if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)  // armed
                return;
            ai_set_mode(ai_mode::EngageNearbyOpponent);
            return;
        }
        s16 enter_chance = (s16)mem_u16(0x8014D47C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
        s16 opp_situation = g_ai_cur_block->sit_opp;
        s16 roll;
        if (opp_situation >= 8 && (opp_situation < 10 || opp_situation == 13))
            roll = (s16)(enter_chance << 1);
        else
            roll = (s16)(enter_chance / 2);
        if (chance_check(roll)) {
            ai_set_mode(ai_mode::HeadForRing);
            return;
        }
        ai_pick_mode_weighted(0x8014D464);
        return;
    }
    u16 location = g_ai_opp->place_action_flags;
    if (!(location & (place_action_flags::Busy | place_action_flags::Aerial)) && (location & place_action_flags::OnApron) && g_ai_cur_block->zone_self == g_ai_cur_block->zone_opp &&
        dist > 220.0 && chance_check(mem_s16(0x8014D494 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
        ai_set_mode(ai_mode::RunAndStrike);  // No Mercy's 10
        return;
    }
    Wrestler *self = g_ai_self;
    if (!(self->weapon_flags & weapon_flags::HoldingWeapon)) {
        // The weapon chance: the trait +38 entry times the attrs +6 factor, zero once end_flags 0x01 is set.
        f32 product = (f32)(s32)mem_s16(0x8014D470 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) *
                      mem_f32(0x8014D4B4 + 4u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck)));
        s32 chance = (s32)product & -(s32)((self->end_flags & end_flags::Out) == 0);
        if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) &&
            !(self->role_flags & role_flags::Legal))
            chance = chance & -(s32)(illegal_man_may_be_in_ring(self->slot) != 0);
        if (chance_check((s16)chance)) {
            ai_set_mode(ai_mode::FetchCrowdWeapon);  // No Mercy's 101
            return;
        }
        if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && chance_check(mem_s16(0x8014D4AC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
            ai_set_mode(ai_mode::TauntUnlessMeterMode);  // No Mercy's 38
            return;
        }
    }
    if (chance_check(mem_s16(0x8014D47C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)))) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    ai_pick_mode_weighted(0x8014D450);
}

// N64 0x800FFBE4: the CPU below an opponent up on the cage wall (AI where-class 0x2000).
// No Mercy: ai_decide_vs_cage_wall (0x800FB64C).
// - The opponent's cage states are 172 (0xAC, hanging), 178 (0xB2, striking), 181 (0xB5, going over) and 185 (0xB9, its
//   top attack).
// - No Mercy's idle-opponent check is here state 178, its strike from the wall, with the share giving 39, else 4.
// - The finisher-mode check reads the first five modes of the history.
// - In the last step a hanging opponent skips the chance (as No Mercy) but a climbing one gives 112 outright,
//   and with 51+ spirit 117 unless 25 is recent.
// In order:
// - meter_flags 0x02 at a hanging opponent (172): 42.
// - Beyond 200 (perceived): a skill roll (else 40) for 110 in finisher mode at an opponent not climbing (181),
//   else 50% 8 / 111.
// - A skill roll; beyond 160: 40.
// - The trait +35 chance (0x8014D554) and its share by trait +37 (x 0x8014D55C): at a top attack (185) the chance
//   then the share for 120, else the list 0x8014D528.
// - A climbing opponent: 112.
// - Within 180 of its height:
//   - at 178 the +35 chance for 39 (the share) or 4;
//   - in finisher mode 117 (unless 25 recently);
//   - the trait +34 chance (0x8014D53C) for 1;
//   - within 130 the inverse chance for 3;
//   - with 51+ spirit 117.
// - The trait +37 chance (0x8014D548, +500 in finisher mode): at a hanging opponent skipped, at a climbing one
//   112; passed (or skipped) with 51+ spirit 117 unless 25 recently, else 112.
void ai_decide_vs_cage_wall() {
    // The first five entries of the CPU's AI mode history (0x8016ECD8 + 20 x slot; No Mercy's ai_mode_recent).
    auto mode_recent = [](s32 mode) -> s32 {
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 5; i++)
            if (mem_s16(history + 2u * (u32)i) == mode)
                return 1;
        return 0;
    };
    if ((g_ai_self->meter_flags & meter_flags::Special) && g_ai_opp->state == state::CageHang) {  // 0xAC: hanging on the cage
        ai_set_mode(ai_mode::TauntForFinisherMode);  // No Mercy's 50
        return;
    }
    if ((f64)g_ai_cur_block->dist_p > 200.0) {
        if (!chance_check(g_ai_cur_block->skill)) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);  // walk up (No Mercy's 48)
            return;
        }
        if ((g_ai_self->meter_flags & meter_flags::FinisherMode) && g_ai_opp->state != state::CageTopClimbOver) {  // finisher mode; 0xB5
            ai_set_mode(ai_mode::CageClimbFromRun);  // No Mercy's 121
            return;
        }
        ai_set_mode(chance_check(500) ? ai_mode::RunAndStrike : ai_mode::CageClimbFromRunAlternate);  // No Mercy's 10 / 122
        return;
    }
    if (!chance_check(g_ai_cur_block->skill))
        return;
    if (!((f64)g_ai_cur_block->dist_p < 160.0)) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    s32 trait35_chance = mem_s16(0x8014D554 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));  // trait +35
    s32 share = (s32)((f32)trait35_chance * mem_f32(0x8014D55C + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37)));  // trait +37
    if (g_ai_opp->state == state::CageTopDive && chance_check(trait35_chance)) {  // 0xB9: its top attack
        if (chance_check((s16)share))
            ai_set_mode(ai_mode::BlockWhenLevel);  // No Mercy's 131
        else
            ai_pick_mode_weighted(0x8014D528);
        return;
    }
    if (g_ai_opp->state == state::CageTopClimbOver) {
        ai_set_mode(ai_mode::WalkToEdgeThenCRight);  // No Mercy's 123
        return;
    }
    if ((f64)g_ai_cur_block->height_diff < 180.0) {
        if (g_ai_opp->state == state::CageWallStrike && chance_check((s16)trait35_chance)) {  // 0xB2
            ai_set_mode(chance_check((s16)share) ? ai_mode::BlockDive : ai_mode::ShortBlockHold);  // No Mercy's 47 / 7
            return;
        }
        if ((g_ai_self->meter_flags & meter_flags::FinisherMode) && !mode_recent(ai_mode::HeadForRing)) {
            ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant2);  // No Mercy's 128
            return;
        }
        if (chance_check(mem_s16(0x8014D53C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {  // trait +34
            ai_set_mode(ai_mode::EngageNearbyOpponent);
            return;
        }
        if ((f64)g_ai_cur_block->dist_p < 130.0 &&
            chance_check((s16)(1000 - mem_u16(0x8014D53C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34))))) {
            ai_set_mode(ai_mode::Strike);  // No Mercy's 6
            return;
        }
        if (g_ai_cur_block->spirit >= 51) {
            ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant2);
            return;
        }
    }
    u32 trait37_chance;
    if (g_ai_self->meter_flags & meter_flags::FinisherMode)
        trait37_chance = mem_u16(0x8014D548 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)) + 500;
    else
        trait37_chance = mem_u16(0x8014D548 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
    if (g_ai_opp->state != state::CageHang) {
        if (g_ai_opp->state == state::CageTopClimbOver) {
            ai_set_mode(ai_mode::WalkToEdgeThenCRight);
            return;
        }
        if (!chance_check((s16)trait37_chance)) {
            ai_set_mode(ai_mode::WalkToEdgeThenCRight);
            return;
        }
    }
    if (g_ai_cur_block->spirit < 51) {
        ai_set_mode(ai_mode::WalkToEdgeThenCRight);
        return;
    }
    ai_set_mode(mode_recent(ai_mode::HeadForRing) ? ai_mode::WalkToEdgeThenCRight
                                                  : ai_mode::WalkToEdgeAndClimbOutVariant2);
}

// N64 0x80100A14: the tag-team helper (1 when it acted), called after ai_tag_reach_check (No Mercy's
// ai_tag_reach_check) by the where-class deciders.
// - Together with the partner (both in the ring, +0x40 0x08; or both on the floor, 0x20, under rule 0x100),
//   with the partner's hold flags (partner_hold_flags 0x03):
//   - 0x01: not while the partner is in state 0x8A / 0x8C (0). At an opponent with +0x58 0x02 the focus switch
//     (ai_press_focus_switch). Else only with where-class bits 0x1010: beyond 170 mode 8, else 3.
//   - 0x02: at an opponent without +0x58 0x01 the focus switch; within 170 mode 3; else 60, unless the
//     opponent's slot ^ 1 wrestler is within 130 of the CPU's point and within 512 of the angle to the opponent
//     (3).
// - Apart: only while the partner or the partner's opponent is below 64 health.
//   - In type 0x200 without rule 0x40, a CPU without role_flags 0x08, not allowed into the ring, with the
//     partner busy (ai_partner_busy) and on the apron on its own team's half: at the opponent (its slot ^ 1 one
//     when it has role_flags 0x08) on the apron on that one's team's half, mode 124.
//   - Then with the partner hold and allowed into the ring: to the partner in the ring (26 from the floor,
//     else 25); on the floor under rule 0x100, 27.
// No Mercy: ai_tag_reach (0x800F5770). ai_tag_position's relation is inlined as the two location tests, and the
// together branch has no relations 3 / 4. Apart there is no attack or focus switch by the hold, and a CPU that
// illegal_man_may_be_in_ring refuses (a legal man, or any type but 0x200) never goes to its partner.
s8 ai_tag_reach() {
    // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
    Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
    u16 self_location = g_ai_self->place_action_flags;
    bool together = false;
    if ((self_location & place_action_flags::InRing) && (partner->place_action_flags & place_action_flags::InRing))  // both in the ring
        together = true;
    else if ((g_match_rules & match_rules::FallsCountAnywhere) && (self_location & place_action_flags::OnFloor) &&
             (partner->place_action_flags & place_action_flags::OnFloor))  // both on the floor
        together = true;
    if (together) {
        u8 hold_flags = g_ai_self->partner_hold_flags;
        if (!(hold_flags & hold_flags::InHold))
            return 0;
        if (hold_flags & hold_flags::Holding) {
            if (partner->state == state::RearHoldAttacker || partner->state == state::CarryAttacker)
                return 0;
            if (g_ai_opp->hold_flags & hold_flags::Held) {
                ai_press_focus_switch();
                return 1;
            }
            if (!(g_ai_cur_block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor)))
                return 0;
            if ((f64)g_ai_cur_block->dist > 170.0)
                ai_set_mode(ai_mode::RunAndStrike);  // No Mercy's 10
            else
                ai_set_mode(ai_mode::Strike);  // No Mercy's 6
            return 1;
        }
        Wrestler *o = g_ai_opp;
        if (!(o->hold_flags & hold_flags::Holding)) {
            ai_press_focus_switch();
            return 1;
        }
        if (!((f64)g_ai_cur_block->dist > 170.0)) {
            ai_set_mode(ai_mode::Strike);
            return 1;
        }
        s8 mate_slot = (s8)(o->slot ^ 1);  // the opponent's team-mate
        if ((u32)mate_slot >= 4)
            WM_UNDECOMPILED("opponent's team-mate slot out of range (the original does not check)");
        // A_AI_SELF_POINT: ai_update's copy of the CPU's point_120 (RDRAM), copied to a host temporary.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        f32 offset[4];  // sp+16: dx, distance, dz, then the angle as an s32
        if (!((f64)vec_xz_offset(&self_point, &g_wrestlers[mate_slot].point_120, offset) < 130.0)) {
            ai_set_mode(ai_mode::RunInDirection);  // No Mercy's 68
            return 1;
        }
        s32 angle;
        std::memcpy(&angle, &offset[3], 4);  // lw sp+28
        ai_set_mode(abs_i(angle_diff(angle, g_ai_cur_block->angle)) < 512 ? ai_mode::Strike : ai_mode::RunInDirection);
        return 1;
    }
    // A_AI_PARTNER_OPP: an N64 pointer to the partner's opponent's record (no host mirror yet).
    const Wrestler *partner_opp = &g_wrestlers[(mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 1172u];
    if (partner->health >= 64 && partner_opp->health >= 64)
        return 0;
    if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag)) {
        if (g_ai_self->role_flags & role_flags::Legal)
            goto hold_check;
        if (!illegal_man_may_be_in_ring(g_ai_self->slot) && ai_partner_busy()) {  // No Mercy's ai_partner_busy
            Wrestler *self = g_ai_self;
            if (!(self->place_action_flags & place_action_flags::OnApron))  // not on the apron
                goto hold_check;
            bool own_half = (self->slot & 2) ? !(self->ring_zone & 2) : (self->ring_zone & 2) != 0;
            if (own_half) {
                Wrestler *o = g_ai_opp;
                s8 target_slot = (o->role_flags & role_flags::Legal) ? (s8)(o->slot ^ 1) : o->slot;
                if ((u32)target_slot >= 4)
                    WM_UNDECOMPILED("apron target slot out of range (the original does not check)");
                const Wrestler *target = &g_wrestlers[target_slot];
                if (target->place_action_flags & place_action_flags::OnApron) {
                    bool its_half = (target->slot & 2) ? !(target->ring_zone & 2) : (target->ring_zone & 2) != 0;
                    if (its_half) {
                        ai_set_mode(ai_mode::ApronRunAndClimbIn);  // No Mercy's 118
                        return 1;
                    }
                }
            }
        }
    }
hold_check:
    if (!(g_ai_self->partner_hold_flags & hold_flags::InHold))
        return 0;
    if (!illegal_man_may_be_in_ring(g_ai_self->slot))
        return 0;
    u16 partner_location = partner->place_action_flags;
    if (partner_location & place_action_flags::InRing) {
        ai_set_mode((g_ai_self->place_action_flags & place_action_flags::OnFloor) ? ai_mode::HeadForRingAlternate
                                                 : ai_mode::HeadForRing);  // No Mercy's 34 / 33
        return 1;
    }
    if (!(partner_location & place_action_flags::OnFloor))
        return 0;
    if (!(g_match_rules & match_rules::FallsCountAnywhere))
        return 0;
    ai_set_mode(ai_mode::DropOffApron);  // No Mercy's 35
    return 1;
}

// N64 0x80101118: the legal man on the floor (role_flags 0x08, place_action_flags 0x20, not finished: end_flags 0x01)
// heads back into the ring (1 when it set a mode), by the count-out option (A_COUNTOUT_OPTION).
// No Mercy: ai_decide_floor_timeout (0x800F6154). What differs:
// - No arena check.
// - Options 1 / 2 (tables 0x8014D270 / 0x8014D27C by trait +38) both pick 26 beyond z 528, else 25
//   (no 50% roll).
// - Option 0: not with where-class 0x1000 in finisher mode (meter_flags 0x04); the floor-time limit table is
//   0x8014D5E8 under rule 0x100, else 0x8014D5D8; on the roll always mode 25 (no second roll).
// In order:
// - Options 1 / 2: margin = counts left (0x8016ECC0) - (table[trait +38] - 1); 5 or more: nothing. Under 3
//   counts mode 26 at once, else chance_check(1000 / margin, margin at least 1): beyond z 528 26, else 25.
// - Option 0: the time on the floor (0x8016EA80 + 3 x slot: minutes, seconds) over the limit (3 bytes by
//   trait +38), in seconds; from -9 up, chance_check(500 + 50 x that) for mode 25.
s32 ai_decide_floor_timeout() {
    Wrestler *self = g_ai_self;
    if (!(self->role_flags & role_flags::Legal))
        return 0;
    if (!(self->place_action_flags & place_action_flags::OnFloor))
        return 0;
    if (self->end_flags & end_flags::Out)
        return 0;
    s32 option = mem_s8(A_COUNTOUT_OPTION);
    if (option == countout::Ten || option == countout::Twenty) {
        // 0x8016ECC0: the count-out counts left (s8, read lbu and sign-extended).
        s32 counts_left = mem_s8(A_COUNTOUT_LEFT);
        u32 count_table = (option == countout::Ten) ? 0x8014D270u : 0x8014D27Cu;
        s32 margin = counts_left - ((s32)mem_u16(count_table + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) - 1);
        if ((s16)margin >= 5)
            return 0;
        if ((s16)margin <= 0)
            margin = 1;
        s32 mode;
        if (counts_left < 3) {
            mode = ai_mode::HeadForRingAlternate;
        } else {
            if (!(u8)chance_check(WM_DIV(1000, (s16)margin)))
                return 0;
            // A_AI_SELF_POINT + 8: its own point's z.
            if (528.0 < (f64)mem_f32(A_AI_SELF_POINT + 8))
                mode = ai_mode::HeadForRingAlternate;
            else
                mode = ai_mode::HeadForRing;
        }
        ai_set_mode(mode);
        return 1;
    }
    if (option != countout::Off)
        return 0;
    if ((g_ai_cur_block->flags & ai_flags::BothOnFloor) && (self->meter_flags & meter_flags::FinisherMode))
        return 0;
    // The limit: 3 bytes (minutes, seconds, -) by trait +38, under rule 0x100 the longer table.
    u32 limit_entry = ((g_match_rules & match_rules::FallsCountAnywhere) ? 0x8014D5E8u : 0x8014D5D8u) + 3u * (u32)(s32)mem_s8(A_AI_TRAIT_38);
    // 0x8016EA80: the time on the floor per slot (No Mercy's A_AI_FLOOR_TIME), 3 bytes each.
    u32 floor_time_entry = A_AI_FLOOR_TIME + 3u * (u32)(s32)g_ai_self->slot;
    s32 over = (mem_s8(floor_time_entry + 1) - mem_s8(limit_entry + 1)) + 60 * (mem_s8(floor_time_entry) - mem_s8(limit_entry));
    over = (s16)over;
    if (over < -9)
        return 0;
    if (!(u8)chance_check((s16)(50 * over + 500)))
        return 0;
    ai_set_mode(ai_mode::HeadForRing);
    return 1;
}

// N64 0x801014C0: whether to switch focus to another wrestler (ai_press_focus_switch; 1 when it pressed),
// after a skill roll.
// No Mercy: ai_focus_switch_check (0x800F4BAC). What differs:
// - A skill roll comes first.
// - The team-play type is 0x100 and the down situations are 8 / 9 / 13.
// - At a finished opponent the distance is 180 (150 with where-class 0x1000), f32, with no location test.
// - A wrestler held from behind or carried (states 0x8B / 0x8D) who is not self / opponent / partner switches
//   only when it is not already self's opponent.
// - The later types are 0x10400 (no one-fall-left test, no 0x8000 type): under 0x400 an opponent in state 169
//   or with entrant_flags 0x01 switches, and under rule 0x400 the where-class 0x20 / the opponent on the floor
//   test; the nearby-wrestler scan skips +0x58 & 0x03 (No Mercy's hold bits) and its apron case needs type
//   0x400 and rule 0x400.
// In order:
// - Type 0x100: legal at a non-legal opponent out of the ring; with role_flags 0x01 the slot ^ 1 wrestler
//   loaded with role_flags / entrant_flags 0x02, not the opponent, without partner_hold_flags 0x03; with role_flags
//   0x02 at a non-legal opponent in situation 8, 9 or 13.
// - Finished (end_flags 0x01): anyone else finished or within 160.
// - A finished opponent beyond 180 / 150.
// - Someone held from behind or carried (0x8B / 0x8D).
// - Types 0x10400: the scan for the first free wrestler (by slot) within 160 (1000 unless facing the CPU, 800 when
//   it targets the CPU, else 400; halved in situations 8, 9, 13), or 1000 for one on the apron within 200;
//   rolled beyond 160 of the opponent.
s32 ai_focus_switch_check() {
    if (!(u8)chance_check(g_ai_cur_block->skill))
        return 0;
    if (g_match_type & match_type::Singles) {
        if (g_ai_self->role_flags & role_flags::Legal) {
            Wrestler *o = g_ai_opp;
            if (!(o->role_flags & role_flags::Legal) && !(o->place_action_flags & place_action_flags::InRing))
                goto press;
        }
        {
            Wrestler *self = g_ai_self;
            s16 ally_slot = (s8)((u8)self->slot ^ 1);
            if (self->role_flags & role_flags::RingsideAlly) {
                // The original does not check the slot.
                if ((u32)ally_slot >= 4) WM_UNDECOMPILED("ai_focus_switch_check: ally slot out of range");
                Wrestler *ally = &g_wrestlers[ally_slot];
                // +0x02: the roster id (-1: no wrestler).
                if (ally->roster_id != -1 && (ally->role_flags & role_flags::RunIn) && (ally->entrant_flags & entrant_flags::FreshRunIn) &&
                    self->opponent != ally_slot && !(self->partner_hold_flags & hold_flags::InHold))
                    goto press;
            }
        }
        if (!(g_ai_self->role_flags & role_flags::RunIn))
            return 0;
        if (g_ai_opp->role_flags & role_flags::Legal)
            return 0;
        {
            s32 sit = g_ai_cur_block->sit_opp;
            if (sit < 8)
                return 0;
            if (sit < 10 || sit == 13)
                goto press;
        }
        return 0;
    }
    if (g_ai_self->end_flags & end_flags::Out) {
        for (s8 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1)
                continue;
            if (other->slot == g_ai_self->slot)
                continue;
            if (other->slot == g_ai_opp->slot)
                continue;
            if (other->end_flags & end_flags::Out)
                goto press;
            // A_AI_SELF_POINT lives in RDRAM: copied into a host Vec3 for vec_xz_offset.
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            if ((f64)vec_xz_offset(&self_point, &other->point_120, nullptr) < 160.0)
                goto press;
        }
        return 0;
    }
    if (g_ai_opp->end_flags & end_flags::Out) {
        f32 limit = 180.0f;
        if (g_ai_cur_block->flags & ai_flags::BothOnFloor)
            limit = 150.0f;
        if (limit < g_ai_cur_block->dist_p)
            goto press;
    }
    {
        Wrestler *self = g_ai_self;
        Wrestler *o = g_ai_opp;
        // A_AI_PARTNER holds an N64 pointer to a record in A_WRESTLERS; the host reads the matching
        // g_wrestlers entry. The original does not check it.
        u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
        for (s8 i = 0; i < 4; i++) {
            Wrestler *carried = &g_wrestlers[i];
            if (carried->roster_id == -1)
                continue;
            if (carried->state != state::RearHoldDefender && carried->state != state::CarryDefender)  // carried
                continue;
            if (carried->slot == self->slot)
                return 0;
            if (carried->slot == o->slot)
                return 0;
            if (partner_index >= 4) WM_UNDECOMPILED("ai_focus_switch_check: A_AI_PARTNER is not a wrestler record");
            if (carried->slot == g_wrestlers[partner_index].slot)
                return 0;
            if (self->opponent != carried->slot)
                goto press;
            return 0;
        }
    }
    {
        u32 type = g_match_type;
        if (!(type & (match_type::Elimination | match_type::TripleThreat)))
            return 0;
        s16 chance = 0;
        if (type & match_type::Elimination) {
            Wrestler *o = g_ai_opp;
            if (o->state == state::RunIn)
                goto press;
            if (o->entrant_flags & entrant_flags::NextEntrantPending)
                goto press;
            if (g_match_rules & match_rules::OverTheTop) {
                if (g_ai_cur_block->flags & ai_flags::RingVsApron)
                    return 0;
                if (o->place_action_flags & place_action_flags::OnFloor)
                    goto press;
            }
        }
        for (s8 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id != -1 && other->slot != g_ai_self->slot && other->slot != g_ai_opp->slot && !(other->hold_flags & hold_flags::InHold)) {
                if (other->state != state::RunIn && !(other->entrant_flags & entrant_flags::NextEntrantPending)) {
                    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                    if ((f64)vec_xz_offset(&self_point, &other->point_120, nullptr) < 160.0) {
                        if (!(u8)ai_faced_by(g_ai_self, other))
                            chance = 1000;
                        else
                            chance = (other->opponent == g_ai_self->slot) ? 800 : 400;
                        s32 sit = g_ai_cur_block->sit_opp;
                        if (sit >= 8 && (sit < 10 || sit == 13))
                            chance = (s16)((u32)(chance + (s32)((u32)chance >> 31)) >> 1);  // ? srl: chance / 2 for the positive values used
                    }
                }
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                if ((f64)vec_xz_offset(&self_point, &other->point_120, nullptr) < 200.0 && (g_match_type & match_type::Elimination) &&
                    (g_match_rules & match_rules::OverTheTop) && (g_ai_self->place_action_flags & place_action_flags::InRing) &&
                    (other->place_action_flags & place_action_flags::OnApron)) {
                    chance = 1000;
                    break;
                }
            }
            if (chance != 0)
                break;
        }
        if (!(160.0 < (f64)g_ai_cur_block->dist_p))
            return 0;
        if (!(u8)chance_check(chance))
            return 0;
    }
press:
    ai_press_focus_switch();
    return 1;
}

// N64 0x80101BEC: whether to switch focus to help in a tag match (type 0x200; ai_press_focus_switch, 1 when
// it pressed), not while the opponent is held from behind or carried (0x8B / 0x8D).
// No Mercy: ai_tag_help_check (0x800F51E4). What differs:
// - The opponent's partner is the slot ^ 1 record, not +0x41D.
// - The apron and in-ring tests differ: tag_may_be_in_ring gates the apron case and a new closing test, the legal
//   in-ring case reads the record of self's +0x41B (not A_AI_OPP), and the skill-roll scan needs the CPU legal
//   (role_flags 0x08) instead of the opponent's partner off the floor.
// In order:
// - Without rule 0x40, on the apron (0x10) and not legal: at a legal opponent in the ring with its partner on
//   the apron at the same ring zone within 160, else on to the in-ring tests; at a non-legal one on the apron:
//   nothing at the same zone within 160, otherwise when tag_may_be_in_ring returns 0 (non-zero goes on to the in-ring tests).
// - In the ring and legal, at self's +0x41B record: on the floor, unless its partner is on the floor too;
//   not legal and out of the ring, unless its partner is on the floor; not legal in the ring with its partner
//   in the ring. In the ring and not legal: at a legal opponent on the floor with its partner in the ring.
// - Then without partner_hold_flags 0x03, tag_may_be_in_ring, not legal, at a legal opponent.
// - Then a skill roll, no partner_hold_flags 0x03, in the ring and legal: a chance from the opponent's partner
//   within 160 (700 unless it faces the CPU, 500 when it targets the CPU, else 250), beyond 160 of the
//   opponent.
s32 ai_tag_help_check() {
    if (!(g_match_type & match_type::Tag))
        return 0;
    {
        Wrestler *o = g_ai_opp;
        if (o->state == state::RearHoldDefender || o->state == state::CarryDefender)
            return 0;
        if (g_match_rules & match_rules::NoTag)
            goto roll;
        Wrestler *self = g_ai_self;
        if ((self->place_action_flags & place_action_flags::OnApron) && !(self->role_flags & role_flags::Legal)) {
            if (o->role_flags & role_flags::Legal) {
                if (o->place_action_flags & place_action_flags::InRing) {
                    s8 opp_partner_slot = (s8)((u8)o->slot ^ 1);
                    // The original does not check the slot.
                    if ((u32)opp_partner_slot >= 4) WM_UNDECOMPILED("ai_tag_help_check: opponent's partner slot out of range");
                    Wrestler *opp_partner = &g_wrestlers[opp_partner_slot];
                    if ((opp_partner->place_action_flags & place_action_flags::OnApron) && self->ring_zone == opp_partner->ring_zone) {
                        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                        if ((f64)vec_xz_offset(&self_point, &opp_partner->point_120, nullptr) < 160.0)
                            goto press;
                    }
                }
                // ? Re-reads A_AI_OPP and tests role_flags 0x08 again, which always holds here.
                o = g_ai_opp;
                if (o->role_flags & role_flags::Legal)
                    goto in_ring;
            }
            if (!(o->place_action_flags & place_action_flags::OnApron))
                goto in_ring;
            if (g_ai_self->ring_zone == o->ring_zone) {
                if ((f64)g_ai_cur_block->dist_p < 160.0)
                    return 0;
            }
            if (!(u8)tag_may_be_in_ring(g_ai_self))
                goto press;
        }
    }
in_ring:
    {
        Wrestler *self = g_ai_self;
        if (self->place_action_flags & place_action_flags::InRing) {
            if (self->role_flags & role_flags::Legal) {
                s8 target_slot = self->opponent;
                s8 target_partner_slot = (s8)((u8)target_slot ^ 1);
                // The original checks neither slot.
                if ((u32)target_slot >= 4 || (u32)target_partner_slot >= 4) WM_UNDECOMPILED("ai_tag_help_check: opponent slot out of range");
                Wrestler *target = &g_wrestlers[target_slot];
                u16 location = target->place_action_flags;
                if (location & place_action_flags::OnFloor) {
                    if (g_wrestlers[target_partner_slot].place_action_flags & place_action_flags::OnFloor)
                        return 0;
                    goto press;
                }
                if (!(target->role_flags & role_flags::Legal)) {
                    if (!(location & place_action_flags::InRing)) {
                        if (g_wrestlers[target_partner_slot].place_action_flags & place_action_flags::OnFloor)
                            return 0;
                        goto press;
                    }
                    if (g_wrestlers[target_partner_slot].place_action_flags & place_action_flags::InRing)
                        goto press;
                }
            } else {
                Wrestler *o = g_ai_opp;
                if ((o->role_flags & role_flags::Legal) && (o->place_action_flags & place_action_flags::OnFloor)) {
                    s8 opp_partner_slot = (s8)((u8)o->slot ^ 1);
                    if ((u32)opp_partner_slot >= 4) WM_UNDECOMPILED("ai_tag_help_check: opponent's partner slot out of range");
                    if (g_wrestlers[opp_partner_slot].place_action_flags & place_action_flags::InRing)
                        goto press;
                }
            }
        }
        self = g_ai_self;
        if (!(self->partner_hold_flags & hold_flags::InHold) && (u8)tag_may_be_in_ring(self) && !(g_ai_self->role_flags & role_flags::Legal) &&
            (g_ai_opp->role_flags & role_flags::Legal))
            goto press;
    }
roll:
    {
        if (!(u8)chance_check(g_ai_cur_block->skill))
            return 0;
        Wrestler *self = g_ai_self;
        if (self->partner_hold_flags & hold_flags::InHold)
            return 0;
        if (!(self->place_action_flags & place_action_flags::InRing))
            return 0;
        if (!(self->role_flags & role_flags::Legal))
            return 0;
        s8 opp_partner_slot = (s8)((u8)g_ai_opp->slot ^ 1);
        // The original does not check the slot.
        if ((u32)opp_partner_slot >= 4) WM_UNDECOMPILED("ai_tag_help_check: opponent's partner slot out of range");
        Wrestler *opp_partner = &g_wrestlers[opp_partner_slot];
        s32 chance = 0;
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        if ((f64)vec_xz_offset(&self_point, &opp_partner->point_120, nullptr) < 160.0) {
            if (!(u8)ai_faced_by(g_ai_self, opp_partner))
                chance = 700;
            else
                chance = (opp_partner->opponent == g_ai_self->slot) ? 500 : 250;
        }
        if (!(160.0 < (f64)g_ai_cur_block->dist_p))
            return 0;
        if (!(u8)chance_check(chance))
            return 0;
    }
press:
    ai_press_focus_switch();
    return 1;
}

// N64 0x8010229C: from the apron at an opponent on the floor below the same ring side (1 when it set a
// mode): mode 80 (the long dive) or 79 (the near dive).
// No Mercy: ai_decide_apron_jump (0x800F6798). What differs:
// - The count-out test needs only a count-out option (no legal test): under 4 counts left (0x8016ECC0, s8)
//   nothing.
// - The limits are z 528, the situations 8 / 9 / 13, the opponent's down time AiBlock +0x28, the move bits
//   attrs +0x34 (0x10000 long, 0x8000 near), modes 80 / 79.
// In order:
// - The gap along the side: x on even zones (AiBlock +0x1E), the second component on odd ones.
// - Against a down opponent: beyond 300, down longer than gap x 0.1 with bit 0x10000, 80; within 150 with bit
//   0x8000 and the opponent within 215 of the centre line on x or the second component, 79; then only when it
//   stays down longer than gap x 0.2.
// - Otherwise beyond 300 80 with bit 0x10000; within 150 bit 0x8000 needed, then the 215 test for 79.
// - Last: bit 0x8000 and the 215 test, 79.
s32 ai_decide_apron_jump() {
    if (mem_s8(A_COUNTOUT_OPTION) != countout::Off) {
        // 0x8016ECC0: the count-out counts left.
        if (mem_s8(A_COUNTOUT_LEFT) < 4)
            return 0;
    }
    // A_AI_OPP_POINT + 8: the opponent's point's z.
    if (528.0 < (f64)mem_f32(A_AI_OPP_POINT + 8))
        return 0;
    AiBlock *block = g_ai_cur_block;
    s16 zone = block->zone_self;
    if (zone != block->zone_opp)
        return 0;
    f32 gap;
    if (zone & 1)
        gap = absf(mem_f32(A_AI_SELF_POINT + 4) - mem_f32(A_AI_OPP_POINT + 4));
    else
        gap = absf(mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT));
    s32 mode;
    s32 sit = block->sit_opp;
    if (sit >= 8 && (sit < 10 || sit == 13)) {
        if (300.0 < (f64)gap) {
            if ((f64)gap * 0.1 < (f64)(s32)g_ai_cur_block->opp_down && (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x10000)) {
                mode = ai_mode::RunningAttack;
                goto set;
            }
        } else if ((f64)gap < 150.0 && (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x8000)) {
            mode = ai_mode::WalkToOpponentZoneAxis;
            if ((f64)absf(mem_f32(A_AI_OPP_POINT)) < 215.0)
                goto set;
            if ((f64)absf(mem_f32(A_AI_OPP_POINT + 4)) < 215.0)
                goto set;
        }
        if (!((f64)gap * 0.2 < (f64)(s32)g_ai_cur_block->opp_down))
            return 0;
    } else if (300.0 < (f64)gap) {
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x10000) {
            mode = ai_mode::RunningAttack;
            goto set;
        }
    } else if ((f64)gap < 150.0) {
        if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x8000))
            return 0;
        mode = ai_mode::WalkToOpponentZoneAxis;
        if ((f64)absf(mem_f32(A_AI_OPP_POINT)) < 215.0)
            goto set;
        if ((f64)absf(mem_f32(A_AI_OPP_POINT + 4)) < 215.0)
            goto set;
    }
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x8000))
        return 0;
    mode = ai_mode::WalkToOpponentZoneAxis;
    if ((f64)absf(mem_f32(A_AI_OPP_POINT)) < 215.0)
        goto set;
    if (!((f64)absf(mem_f32(A_AI_OPP_POINT + 4)) < 215.0))
        return 0;
set:
    ai_set_mode(mode);
    return 1;
}

// N64 0x80102604: a dive from the ring at the opponent on the floor near the ring (1 when it set a mode):
// kind 1 mode 54 (move bit attrs +0x34 0x200), kind 0 55 (0x400), kind 2 56 (0x800).
// No Mercy: ai_decide_ring_edge (0x800F6B20). What differs:
// - No count-out test.
// - The opponent within 230 of the centre line on x or z and short of z 528.
// - Kinds 0 / 1 test the situation 1 / 8 and the move-set words 0x800A1F1C / 0x800A1EFC + 0x4480 x slot
//   (bit 0x2000000) directly.
// - Kind 2 is new in its tests: not with meter_flags 0x02 nor with trait +39 at 2.
// In order:
// - Kinds 0 / 1: the opponent down 31+ frames or in situation 1; against situation 8 the move-set word without
//   bit 0x2000000.
s32 ai_decide_ring_edge(s32 kind_arg) {
    if (!((f64)absf(mem_f32(A_AI_OPP_POINT)) < 230.0)) {
        if (!((f64)absf(mem_f32(A_AI_OPP_POINT + 8)) < 230.0))
            return 0;
    }
    if (!((f64)mem_f32(A_AI_OPP_POINT + 8) < 528.0))
        return 0;
    s8 kind = (s8)kind_arg;
    if (kind == 1) {
        AiBlock *block = g_ai_cur_block;
        if (block->opp_down < 31 && block->sit_opp != 1)
            return 0;
        Wrestler *self = g_ai_self;
        if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200))
            return 0;
        if (block->sit_opp == 8) {
            // 0x800A1EFC + 0x4480 x slot: a word of the slot's move set (No Mercy's +0x2564 entry).
            if (mem_u32(0x800A1EFCu + 17536u * (u32)(s32)self->slot) & 0x2000000)
                return 0;
        }
        ai_set_mode(ai_mode::GoOutsideToOpponent);
        return 1;
    }
    if (kind == 0) {
        AiBlock *block = g_ai_cur_block;
        if (block->opp_down < 31 && block->sit_opp != 1)
            return 0;
        Wrestler *self = g_ai_self;
        if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x400))
            return 0;
        if (block->sit_opp == 8) {
            // 0x800A1F1C + 0x4480 x slot: a word of the slot's move set (No Mercy's +0x2588 entry).
            if (mem_u32(0x800A1F1Cu + 17536u * (u32)(s32)self->slot) & 0x2000000)
                return 0;
        }
        ai_set_mode(ai_mode::WalkToEdgeAndDive);
        return 1;
    }
    if (kind == 2) {
        Wrestler *self = g_ai_self;
        if (self->meter_flags & meter_flags::Special)
            return 0;
        if (mem_s8(A_AI_TRAIT_39) == 2)
            return 0;
        if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x800))
            return 0;
        ai_set_mode(ai_mode::WalkToEdgeAndDiveAlternate);
        return 1;
    }
    return 0;
}

// N64 0x8010361C: the CPU's answer to an opponent coming at it from above (always sets a mode).
// No Mercy: ai_decide_wait_or_engage (0x800F7BFC). What differs:
// - No test that the opponent targets the CPU.
// - The modes and tests are rearranged: in the ring only a perched opponent (state 10) with act_flags 1, 2
//   or 8 counts; trait StyleShoot a skill roll for 37; out of the ring by location (apron 48, floor a
//   corner test).
// In order:
// - A failed skill roll: 47.
// - Beyond 380: the trait +39 chance (0x8014D83C) for 41, else 47.
// - In the ring: not at a perched opponent (state 10, act_flags 1, 2 or 8) 78; trait StyleShoot: a skill roll
//   for 37, else 78; within 200 of the opponent's corner (AiBlock +0x50 by its +0x6A) 49; else (after setting
//   50 at its step 3) 50% 78, else 39.
// - Out of the ring: on the apron 48; not on the floor 47; on the floor 78 within 380 of the opponent's
//   corner, else 47.
void ai_decide_wait_or_engage() {
    AiBlock *block = g_ai_cur_block;
    s32 mode;
    if (!(u8)chance_check(block->skill)) {
        mode = ai_mode::LongWait;
    } else if (380.0 < (f64)block->dist_p) {
        mode = (u8)chance_check(mem_s16(0x8014D83Cu + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) ? ai_mode::Taunt
                                                                                               : ai_mode::LongWait;
    } else {
        Wrestler *self = g_ai_self;
        u16 location = self->place_action_flags;
        if (location & place_action_flags::InRing) {
            Wrestler *o = g_ai_opp;
            u8 opp_act = o->act_flags;
            if (o->state != state::TurnbucklePerch) {
                mode = ai_mode::CircleThenBlock;
            } else if (!((u32)(opp_act - 1) < 2u || opp_act == 8)) {
                mode = ai_mode::CircleThenBlock;
            } else if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
                mode = (u8)chance_check(block->skill) ? ai_mode::BackAway : ai_mode::CircleThenBlock;
            } else {
                // AiBlock +0x50: the distances to the four ring corners (No Mercy's AI_CORNERS), by the
                // opponent's +0x6A. The original does not check the index.
                s16 corner_index = o->dir;
                if ((u32)corner_index >= 4) WM_UNDECOMPILED("ai_decide_wait_or_engage: corner index out of range");
                f32 corner_dist;
                std::memcpy(&corner_dist, &block->corners[corner_index], 4);
                if ((f64)corner_dist < 200.0) {
                    mode = ai_mode::WalkToPerchedOpponent;
                } else {
                    // ? Sets mode 50 at the opponent's step 3, then sets the mode again below.
                    if (o->state_step == 3)
                        ai_set_mode(ai_mode::RunToPerchedOpponent);
                    mode = (u8)chance_check(500) ? ai_mode::CircleThenBlock : ai_mode::BlockDive;
                }
            }
        } else if (location & place_action_flags::OnApron) {
            mode = ai_mode::DodgeDive;
        } else if (!(location & place_action_flags::OnFloor)) {
            mode = ai_mode::LongWait;
        } else {
            s16 corner_index = g_ai_opp->dir;
            if ((u32)corner_index >= 4) WM_UNDECOMPILED("ai_decide_wait_or_engage: corner index out of range");
            f32 corner_dist;
            std::memcpy(&corner_dist, &block->corners[corner_index], 4);
            // ? Compares with f2 still holding the 380.0 loaded for the distance test above.
            mode = ((f64)corner_dist < 380.0) ? ai_mode::CircleThenBlock : ai_mode::LongWait;
        }
    }
    ai_set_mode(mode);
}

// N64 0x801037DC: the far decision (1 when it chose, only beyond 200).
// No Mercy: ai_decide_at_distance (0x800F7DB0). No beyond-250 taunt roll first. In order:
// - Down situations 8 / 9 / 13, or meter_flags 0x02: the size chance (0x8014D858 by attrs +0x15 / 3) runs (32),
//   else 40.
// - The tag case needs a match minute gone (g_match_clock[0]), where-class 0x10 and the opponent's slot ^ 1
//   partner on the apron, and returns 1 without a mode when the size + 450 roll fails; then 75% mode 8,
//   else 32.
// - Then ai_decide_vs_down_b.
// - An opponent in finisher mode (meter_flags 0x04) 33.
// - Beyond 250 the size chance / 5 for 32 (no where-class test).
// - The list is 0x8014D844.
s32 ai_decide_at_distance() {
    AiBlock *block = g_ai_cur_block;
    if (!(200.0 < (f64)block->dist_p))
        return 0;
    s32 mode;
    u16 sit = (u16)block->sit_opp;
    if ((u32)(sit - 8) < 2u || (s16)sit == 13 || (g_ai_self->meter_flags & meter_flags::Special)) {
        // 0x8014D858: the size-class chance, s16 by attrs +0x15 / 3.
        s8 size_class = (s8)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        mode = (u8)chance_check(mem_s16(0x8014D858u + 2u * (u32)(s32)size_class)) ? ai_mode::Run
                                                                                   : ai_mode::WalkToDownedOpponent;
        ai_set_mode(mode);
        return 1;
    }
    {
        Wrestler *self = g_ai_self;
        // g_match_clock[0]: the minutes.
        if (mem_s16(A_MATCH_CLOCK) > 0 && (g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) &&
            (block->flags & ai_flags::BothInRing)) {
            Wrestler *o = g_ai_opp;
            s8 opp_partner_slot = (s8)((u8)o->slot ^ 1);
            // The original does not check the slot.
            if ((u32)opp_partner_slot >= 4) WM_UNDECOMPILED("ai_decide_at_distance: opponent's partner slot out of range");
            if ((g_wrestlers[opp_partner_slot].place_action_flags & place_action_flags::OnApron) && (self->role_flags & role_flags::Legal) &&
                (o->role_flags & role_flags::Legal) &&
                block->quad_opp == ((((u8)o->slot & 2) == 0) ? ring_corner::NearLeft : ring_corner::FarRight) &&
                (u8)chance_check(block->skill)) {
                s8 size_class = (s8)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
                if (!(u8)chance_check((s16)(mem_u16(0x8014D858u + 2u * (u32)(s32)size_class) + 450)))
                    return 1;  // ? returns 1 without setting a mode
                mode = (u8)chance_check(750) ? ai_mode::RunAndStrike : ai_mode::Run;
                ai_set_mode(mode);
                return 1;
            }
        }
    }
    if ((u8)ai_decide_vs_down_b())
        return 1;
    if (g_ai_opp->meter_flags & meter_flags::FinisherMode) {
        ai_set_mode(ai_mode::WalkTowardOpponent);
        return 1;
    }
    if (250.0 < (f64)g_ai_cur_block->dist_p) {
        s8 size_class = (s8)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        if ((u8)chance_check((s16)((s16)mem_u16(0x8014D858u + 2u * (u32)(s32)size_class) / 5))) {
            ai_set_mode(ai_mode::Run);
            return 1;
        }
    }
    ai_pick_mode_weighted(0x8014D844);
    return 1;
}

// N64 0x801041D0: a move on a downed opponent (1 when it chose).
// No Mercy: ai_decide_vs_down_b (0x800F87A8). The situations are 8 (down), 9 (dazed) and 13 (lying) (No Mercy
// 15 / 16 / 19); the turnbuckle dives are attrs word +0x38 bits 0x4000 (262, down) / 0x2000 (257, dazed / lying),
// read as a word (No Mercy reads the halfword at +0x3C, 0x400 / 0x200).
// - A skill roll.
// - By the opponent's perceived health (under 100 the traits +31 / +26, else +30 / +25, for down 8 /
//   dazed or lying 9, 13) a roll of 50 per mille (500 with that trait at 2).
// - Then in finisher mode (meter_flags 0x04) with that turnbuckle dive a corner climb (ai_try_corner_climb),
//   else a move from the lists (ai_list_pick_c for down, ai_list_pick_d for dazed / lying).
s32 ai_decide_vs_down_b() {
    if (!(u8)chance_check(g_ai_cur_block->skill))
        return 0;
    s32 chance;
    if (g_ai_cur_block->opp_health >= 100) {
        s16 opp_sit = g_ai_cur_block->sit_opp;
        s8 trait;
        if (opp_sit == 8)
            trait = mem_s8(A_AI_TRAIT_30);
        else if (opp_sit == 9 || opp_sit == 13)
            trait = mem_s8(A_AI_TRAIT_25);  // trait +25 (attrs byte 25, copied by ai_update)
        else
            return 0;
        chance = (trait == 2) ? 500 : 50;
    }
    // (The original tests the health again here; it is the same value, so this is the else branch.)
    if (g_ai_cur_block->opp_health < 100) {
        s16 opp_sit = g_ai_cur_block->sit_opp;
        s8 trait;
        if (opp_sit == 8)
            trait = mem_s8(A_AI_TRAIT_31);
        else if (opp_sit == 9 || opp_sit == 13)
            trait = mem_s8(A_AI_TRAIT_26);  // trait +26 (attrs byte 26, copied by ai_update)
        else
            return 0;
        chance = (trait == 2) ? 500 : 50;
    }
    if (!(u8)chance_check(chance))
        return 0;
    s16 opp_sit = g_ai_cur_block->sit_opp;
    if (opp_sit == 8) {
        Wrestler *self = g_ai_self;
        if ((self->meter_flags & meter_flags::FinisherMode) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x4000) && (u8)ai_try_corner_climb())
            return 1;
        return (u8)ai_list_pick_c(g_ai_self->slot) ? 1 : 0;
    }
    if (opp_sit != 9 && opp_sit != 13)
        return 0;
    Wrestler *self = g_ai_self;
    if ((self->meter_flags & meter_flags::FinisherMode) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x2000) && (u8)ai_try_corner_climb())
        return 1;
    return (u8)ai_list_pick_d(g_ai_self->slot) ? 1 : 0;
}

// N64 0x801046FC: the finish plan in the ring (1 when it acted).
// No Mercy: ai_decide_finisher (0x800F8C04). Several differences:
// - A finisher-mode check on the slot's value at 0x8016ECCA (0x47 / 0x52: mode 85) comes before SPECIAL
//   (meter_flags 0x02, mode 42).
// - The mode-time test is spirit_update(self, 0, 4) < 150 (No Mercy's spirit_timer), skipped outright with
//   meter_flags 0x08.
// - The plan is an s16 at 0x8016EA72 by slot.
// - With no plan the pick-up try (0x8010599C) is made (not when the AI block +0x66 has 0x08 outside finisher
//   mode) and, failing it, the code goes on with plan 0 rather than returning.
// - The plan switch has 252 / 254 (return 0), 261 / 262 the corner climb and 274 ai_try_ground_move_274
//   (no argument).
// - The strike modes are 65, 66, 70, 71, 67, 68, 72, 73.
// - The ground grapples go through mode 105 with arg 74-77 / 90-93, and 236's test is the table at
//   0x80168440 by its animation (+6619 == 9126, i.e. 2507) with the CPU under 70 spirit.
// In order:
// - Armed (weapon_flags 0x01): hold R (0x10).
// - In finisher mode without +0x5B 0x04: the slot's 0x8016ECCA value 0x47 or 0x52: mode 85.
// - SPECIAL: mode 42.
// - ai_finisher_check, unless in finisher mode with meter_flags 0x08 or 150+ on spirit_update(self, 0, 4).
// - No plan: the pick-up try (0x8010599C), not when +0x66 0x08 outside finisher mode.
// - The plan: 252 / 254 none; 261 the corner climb, 262 (finisher mode only) too; 274 ai_try_ground_move_274.
// - Beyond the perceived reach (+0x60 < +0x44): walk up (40).
// - Strikes 209-216: modes 65, 66, 70, 71, 67, 68, 72, 73.
// - Unless a third party is busy (ai_third_party_active), ground grapples 236-250 (even): mode 105 with arg
//   74-77 / 90-93.
s32 ai_decide_finisher() {
    Wrestler *self = g_ai_self;
    if (self->weapon_flags & weapon_flags::HoldingWeapon)
        g_ai_cur_block->held = btn::R;
    self = g_ai_self;
    if ((self->meter_flags & meter_flags::FinisherMode) && !(self->bonus_flags & bonus_flags::FinisherTauntUsed)) {
        // the finisher planned from attrs +28: moves 71 / 82 need meter_flags 0x08, which the mode 85 taunt gives
        s16 finisher_value = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot);
        if (finisher_value == 0x47 || finisher_value == 0x52) {
            ai_set_mode(ai_mode::FinisherStickUpThenGrapple);
            return 1;
        }
    }
    self = g_ai_self;
    u8 ee_flags = self->meter_flags;
    if (ee_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);  // No Mercy 50, the taunt
        return 1;
    }
    bool try_finisher;
    if (!(ee_flags & meter_flags::FinisherMode))
        try_finisher = true;
    else if (ee_flags & meter_flags::FinisherTauntBoost)
        try_finisher = false;
    else
        try_finisher = (s16)spirit_update(self, 0, 4) < 150;  // No Mercy: spirit_timer < 150
    if (try_finisher && (u8)ai_finisher_check())
        return 1;
    self = g_ai_self;
    // the slot's finish plan (s16; No Mercy's A_AI_FINISHER, s32 there)
    if (mem_s16(A_AI_FINISHER + 2u * (u32)(s32)self->slot) == 0) {
        if ((g_ai_cur_block->target_bits & target_bits::NeedsFinisherMode) && !(self->meter_flags & meter_flags::FinisherMode))
            return 0;
        // the pick-up try (mode 6 or 13)
        if ((u8)ai_try_pick_up())
            return 1;
        // ? with no plan the original goes on with plan 0 (no early return as in No Mercy)
    }
    u16 plan = mem_u16(A_AI_FINISHER + 2u * (u32)(s32)g_ai_self->slot);
    switch (plan) {
    case 252:
    case 254:
        return 0;
    case 261:
        return (u8)ai_try_corner_climb() ? 1 : 0;
    case 262:
        if (!(g_ai_self->meter_flags & meter_flags::FinisherMode))
            return 0;
        return (u8)ai_try_corner_climb() ? 1 : 0;
    case 274:
        return (u8)ai_try_ground_move_274() ? 1 : 0;
    default:
        break;
    }
    if (g_ai_cur_block->body_dist < g_ai_cur_block->dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // walk up
        return 1;
    }
    u16 move = mem_u16(A_AI_FINISHER + 2u * (u32)(s32)g_ai_self->slot);
    s32 mode;
    switch (move) {
    case 209: mode = ai_mode::CLeftAtDownedOpponentVariant1; break;
    case 210: mode = ai_mode::CLeftAtDownedOpponentVariant2; break;
    case 211: mode = ai_mode::CLeftOrStrikeAtDownedOpponentVariant2; break;
    case 212: mode = ai_mode::CLeftOrStrikeAtDownedOpponentVariant3; break;
    case 213: mode = ai_mode::CLeftAtDownedOpponentVariant3; break;
    case 214: mode = ai_mode::CLeftAtDownedOpponentVariant4; break;
    case 215: mode = ai_mode::CLeftOrStrikeAtDownedOpponentVariant4; break;
    case 216: mode = ai_mode::CLeftOrStrikeAtDownedOpponentVariant5; break;
    default: mode = -1; break;
    }
    if (mode >= 0) {
        ai_set_mode(mode);
        return 1;
    }
    if ((u8)ai_third_party_active())  // a third wrestler is busy with the opponent
        return 0;
    s32 arg;
    switch (mem_u16(A_AI_FINISHER + 2u * (u32)(s32)g_ai_self->slot)) {
    case 236: {
        s32 slot = g_ai_self->slot;
        s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)slot + 2u * 236u);
        // ? an s16 table at 0x80168440 by animation (No Mercy A_MOVE_ANIM_BASES): 2507 with under 70 spirit
        if (mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 6619 == 9126 && g_ai_cur_block->spirit < 70)
            return 0;
        arg = ai_mode::ApproachDownedOpponentAndActVariant1;
        break;
    }
    case 238: arg = ai_mode::ApproachDownedOpponentAndActVariant2; break;
    case 240: arg = ai_mode::ApproachDownedOpponentAndActVariant3; break;
    case 242: arg = ai_mode::ApproachDownedOpponentAndActVariant4; break;
    case 244: arg = ai_mode::ApproachDownedOpponentByAngleVariant1; break;
    case 246: arg = ai_mode::ApproachDownedOpponentByAngleVariant2; break;
    case 248: arg = ai_mode::ApproachDownedOpponentByAngleVariant3; break;
    case 250: arg = ai_mode::ApproachDownedOpponentByAngleVariant4; break;
    default: return 0;
    }
    ai_set_mode_arg(ai_mode::CLeftTurningAway, arg);  // returning to arg
    return 1;
}

// N64 0x80104ADC: a move on a downed opponent from the CPU's lists, after a skill roll.
// No Mercy: ai_decide_move_list (0x800F8F48). What differs:
// - The "on the floor" test is the AI block +0x64 bit 0x1000.
// - In finisher mode meter_flags 0x08 first tries the pick-up (0x8010599C).
// - The mode-time tests call spirit_update(self, 0, 4).
// - Mode 16 for No Mercy's 23 and 57 for 65.
// - The corner-climb roll is 300 / 600 (No Mercy 200 / 450) by a per-slot move-set word
//   (0x800A1E9C + 0x4480 x slot); the turnbuckle dive 262 is the attrs word +0x38 bit 0x4000.
// - List 1 is ai_ground_grapple_or_walk_up (0x801056E0; No Mercy's ai_list_pick_b in this place).
// In order:
// - Which list: 40% the trait +30 (health 100+) or +31 (below) level, else a random 0-3; with +0x64
//   0x1000 list 2 is re-rolled to 0, 1 or 3.
// - In finisher mode: meter_flags 0x08 the pick-up; against an opponent below 10 spirit with list 1 and
//   under 90 on the mode time: 10% mode 16, 30% 0x801056E0; under 150 ai_finisher_check; with 301+,
//   list 2 and the turnbuckle dive 262 a roll of 300 (600 with the move-set bit 0x8000) for mode 57; the
//   pick-up.
// - Then unless ai_finisher_check: list 0-3 = ai_list_pick_a / 0x801056E0 / ai_list_pick_c / the pick-up.
void ai_decide_move_list() {
    if (!(u8)chance_check(g_ai_cur_block->skill))
        return;
    s8 list;
    if (g_ai_cur_block->opp_health >= 100) {
        if ((u8)chance_check(400))
            list = (s8)mem_u8(A_AI_TRAIT_30);
        else
            list = (s8)((s16)rand_pool_next() % 4);
    }
    // (The original tests the health again here; it is the same value, so this is the else branch.)
    if (g_ai_cur_block->opp_health < 100) {
        if ((u8)chance_check(400))
            list = (s8)mem_u8(A_AI_TRAIT_31);
        else
            list = (s8)((s16)rand_pool_next() % 4);
    }
    if ((g_ai_cur_block->flags & ai_flags::BothOnFloor) && list == down_list::ListC) {
        s16 reroll = (s16)((s16)rand_pool_next() % 3);
        if (reroll == 1)
            list = down_list::ListB;
        else if (reroll < 2) {
            if (reroll == 0)
                list = down_list::ListA;
        } else if (reroll == 2)
            list = down_list::PickUp;
    }
    u8 ee_flags = g_ai_self->meter_flags;
    if (ee_flags & meter_flags::FinisherMode) {
        if ((ee_flags & meter_flags::FinisherTauntBoost) && (u8)ai_try_pick_up())  // ? the pick-up try
            return;
        if (g_ai_cur_block->opp_spirit < 10 && list == down_list::ListB && (s16)spirit_update(g_ai_self, 0, 4) < 90) {
            if ((u8)chance_check(100)) {
                ai_set_mode(ai_mode::GrappleUnlessPickUpMove);
                return;
            }
            if ((u8)chance_check(300) && (u8)ai_ground_grapple_or_walk_up(g_ai_self->slot))
                return;
        }
        if ((s16)spirit_update(g_ai_self, 0, 4) < 150 && (u8)ai_finisher_check())
            return;
        if ((s16)spirit_update(g_ai_self, 0, 4) >= 301 && list == down_list::ListC) {
            Wrestler *self = g_ai_self;
            if (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x4000) {
                // ? a per-slot word (0x4480 bytes a slot); 0x8009FDDC + 32 x 262: No Mercy reads move 262's
                // move-set flags here (ai_move_flags(262) & 0x8000)
                u32 move_set_word = mem_u32(0x800A1E9C + 17536u * (u32)(s32)self->slot);
                if ((u8)chance_check((move_set_word & 0x8000) ? 600 : 300)) {
                    ai_set_mode(ai_mode::RunToCornerAndClimb);
                    return;
                }
            }
        }
        if ((u8)ai_try_pick_up())  // ? the pick-up try
            return;
    }
    if ((u8)ai_finisher_check())
        return;
    switch (list) {
    case down_list::ListA: ai_list_pick_a(g_ai_self->slot); break;
    case down_list::ListB: ai_ground_grapple_or_walk_up(g_ai_self->slot); break;
    case down_list::ListC: ai_list_pick_c(g_ai_self->slot); break;
    case down_list::PickUp: ai_try_pick_up(); break;  // ? the pick-up try
    default: break;
    }
}

// N64 0x80104EF0: whether the CPU goes for the win (1 when it set a mode): the cover (mode 5 through 105), a
// ground move that ends in a pin, or in a cage match the climb out (116).
// No Mercy: ai_finisher_check (0x800F9288). Largely different:
// - The place test is the AI block +0x64 bit 0x1000 needing rule 0x100; rule 0x20 is needed only without
//   match type 0x20000.
// - Armed is misc_flags 0x04 or mode 123 (no low-health OwnFinisher case).
// - Under match type 0x20000 the outcome is mode 116 (with 71+ spirit, and after the roll only when none of
//   the slot's five s16 at 0x8016ECD8 is 13), otherwise mode 105 with arg 5 when the slot's s16 at
//   0x80166E7C is 0, else ai_list_pick_pin_move(slot)'s result.
// - The roll's down test is opp_down 81+ (an s16 compare, No Mercy a float > 90) and the last hit's damage is an s16
//   array at 0x8016F080 by slot (No Mercy a Wrestler field); the TKO state is 49; the second 1.5 needs the
//   slot's byte at 0x8016EEE8.
// In order:
// - Rule tests: +0x64 0x1000 needs rule 0x100; without match type 0x20000, rule 0x20.
// - Both legal (role_flags 0x08) and the opponent's perceived spirit under 81.
// - Armed (misc_flags 0x04 or mode 123): type 0x20000 with 71+ spirit mode 116; type 0x20000 below 71 goes
//   on to the roll; otherwise the choice below.
// - The roll: below 40 opponent health a roll of 100 (200 with time limit option 1) x match minutes; the
//   opponent down 81+, its last hit's damage 25+ or in state 49; then 20 x that + 2 x (15 or 25) x minutes (x1.5 with
//   misc_flags 0x01, again with the slot's 0x8016EEE8 byte and misc_flags 0x02).
// - Type 0x20000: under 71 spirit none; any of the five 13: none; else mode 116.
// - The choice: the slot's 0x80166E7C halfword 0: mode 105 with arg 5; else ai_list_pick_pin_move(slot).
s32 ai_finisher_check() {
    if ((g_ai_cur_block->flags & ai_flags::BothOnFloor) && !(g_match_rules & match_rules::FallsCountAnywhere))
        return 0;
    if (!(g_match_type & match_type::Cage) && !(g_match_rules & match_rules::Pin))
        return 0;
    Wrestler *self = g_ai_self;
    if (!(self->role_flags & role_flags::Legal))
        return 0;
    if (!(g_ai_opp->role_flags & role_flags::Legal))
        return 0;
    AiBlock *block = g_ai_cur_block;
    if (block->opp_spirit >= 81)
        return 0;
    bool roll = true;
    if ((self->misc_flags & misc_flags::GrappleFinisher) || block->mode == ai_mode::RunOffRopes) {
        if (g_match_type & match_type::Cage) {
            if (block->spirit >= 71) {
                ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant1);
                return 1;
            }
        } else {
            roll = false;
        }
    }
    if (roll) {
        if (g_ai_cur_block->opp_health >= 40)
            return 0;
        // g_match_clock[0]: the minutes
        s32 minutes = mem_s16(A_MATCH_CLOCK);
        s32 first_chance = (mem_s8(A_TIME_LIMIT) == time_limit::Min5) ? minutes * 200 : minutes * 100;
        if (!(u8)chance_check((s16)first_chance))
            return 0;
        // ? the s16 array at 0x8016F080 by slot: No Mercy's last_damage
        if (g_ai_cur_block->opp_down < 81 && mem_s16(A_LAST_HIT_AMOUNT + 2u * (u32)(s32)g_ai_opp->slot) < 25 &&
            g_ai_opp->state != state::TechnicalKnockoutStagger)
            return 0;
        s32 chance;
        if (mem_s8(A_TIME_LIMIT) == time_limit::Min5) {
            s32 heat = mem_s16(A_LAST_HIT_AMOUNT + 2u * (u32)(s32)g_ai_opp->slot);
            s32 clock_minutes = mem_s16(A_MATCH_CLOCK);
            chance = heat * 20 + (clock_minutes * 25) * 2;
        } else {
            s32 heat = mem_s16(A_LAST_HIT_AMOUNT + 2u * (u32)(s32)g_ai_opp->slot);
            s32 clock_minutes = mem_s16(A_MATCH_CLOCK);
            chance = heat * 20 + (clock_minutes * 15) * 2;
        }
        self = g_ai_self;
        u16 move_flags = self->misc_flags;
        if (move_flags & misc_flags::FavouriteMove)
            chance = (s32)((f64)(s16)chance * 1.5);
        // ? the slot's byte at 0x8016EEE8: No Mercy's A_AI_FINISH_PLAN
        if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0 && (move_flags & misc_flags::OwnFinisher))
            chance = (s32)((f64)(s16)chance * 1.5);
        if (!(u8)chance_check((s16)chance))
            return 0;
        if (g_match_type & match_type::Cage) {
            if (g_ai_cur_block->spirit < 71)
                return 0;
            u32 mode_history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
            for (s32 i = 0; i < 5; i++) {
                if (mem_s16(mode_history + 2u * (u32)i) == ai_mode::WalkToDownedOpponentAndPickUp)
                    return 0;
            }
            ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant1);
            return 1;
        }
    }
    s32 slot = g_ai_self->slot;
    // ? the halfword at 0x80166E7C + 14 x slot: its low byte is the count ai_list_pick_pin_move reads
    if (mem_s16(0x80166E7C + 14u * (u32)slot) == 0) {
        ai_set_mode_arg(ai_mode::CLeftTurningAway, ai_mode::GoPinDownedOpponent);
        return 1;
    }
    return (u8)ai_list_pick_pin_move(slot) != 0;
}

// N64 0x80105308: picks a move from one of the slot's CPU lists (count the byte at 0x80166E7D + 14 x slot,
// entries 0x8016EDB0 + 32 x slot) and, when it is one of the eight moves in the table at 0x8014D8C4,
// sets mode 105 with that table entry's argument (1 when it did).
// No Mercy: ai_finisher_kind (0x800F95A0). Not the same function: this is a list pick like No Mercy's
// ai_list_pick_* (ai_list_filter, a favourite at 40% / always, else another), taking the slot; nothing of the
// kind / facing reading is here.
// - A favourite at 40% (always when there is nothing else): its move looked up in the 8 (move, arg) pairs.
// - Else (or no match) another entry, looked up the same way.
s32 ai_list_pick_pin_move(s32 slot) {
    s8 slot_index = (s8)slot;
    s8 count = mem_s8(0x80166E7D + 14u * (u32)(s32)slot_index);
    s16 fav[8];
    s16 rest[8];
    s32 fav_count = ai_list_filter(count, fav, rest, A_AI_LIST_PIN_MOVES + 32u * (u32)(s32)slot_index);
    s32 rest_count = count - fav_count;
    s8 fav_total = (s8)fav_count;
    if (fav_total != 0 && (u8)chance_check((s8)rest_count != 0 ? 400 : 1000)) {
        s16 move = fav[WM_REM((s16)rand_pool_next(), fav_total)];
        for (s8 i = 0; i < 8; i++) {
            if (move == mem_s16(0x8014D8C4 + 4u * (u32)(s32)i)) {
                ai_set_mode_arg(ai_mode::CLeftTurningAway, mem_s16(0x8014D8C6 + 4u * (u32)(s32)i));
                return 1;
            }
        }
    }
    s8 rest_total = (s8)rest_count;
    if (rest_total <= 0)
        return 0;
    s16 move = rest[WM_REM((s16)rand_pool_next(), rest_total)];
    for (s8 i = 0; i < 8; i++) {
        if (move == mem_s16(0x8014D8C4 + 4u * (u32)(s32)i)) {
            ai_set_mode_arg(ai_mode::CLeftTurningAway, mem_s16(0x8014D8C6 + 4u * (u32)(s32)i));
            return 1;
        }
    }
    return 0;
}

// N64 0x801054DC: the slot's CPU list of strikes on a downed opponent (count the byte at 0x80166E73 +
// 14 x slot, entries 0x8016F0B8 + 32 x slot: moves 209-216); 1 when it set a mode.
// No Mercy: ai_list_pick_a (0x800F96CC). The local arrays are s16 (No Mercy s32); 209 / 210 / 213 / 214 give
// mode 15 (or walk up, 40, beyond the perceived reach), 211 / 212 / 215 / 216 mode 69.
// - A favourite at 40% (always when there is nothing else), else another entry.
s32 ai_list_pick_a(s32 slot) {
    s8 slot_index = (s8)slot;
    s8 count = mem_s8(0x80166E73 + 14u * (u32)(s32)slot_index);
    s16 fav[8];
    s16 rest[8];
    s32 fav_count = ai_list_filter(count, fav, rest, A_AI_LIST_A + 32u * (u32)(s32)slot_index);
    s32 rest_count = count - fav_count;
    s8 fav_total = (s8)fav_count;
    if (fav_total != 0 && (u8)chance_check((s8)rest_count != 0 ? 400 : 1000)) {
        u16 move = (u16)fav[WM_REM((s16)rand_pool_next(), fav_total)];
        switch (move) {
        case 209: case 210: case 213: case 214:
            // walk up beyond the perceived reach
            ai_set_mode(g_ai_cur_block->body_dist < g_ai_cur_block->dist ? ai_mode::WalkToDownedOpponent
                                                                         : ai_mode::StrikeDownedOpponent);
            return 1;
        case 211: case 212: case 215: case 216:
            ai_set_mode(ai_mode::CLeftOrStrikeAtDownedOpponentVariant1);
            return 1;
        default:
            break;
        }
    }
    s8 rest_total = (s8)rest_count;
    if (rest_total <= 0)
        return 0;
    u16 move = (u16)rest[WM_REM((s16)rand_pool_next(), rest_total)];
    switch (move) {
    case 209: case 210: case 213: case 214:
        ai_set_mode(g_ai_cur_block->body_dist < g_ai_cur_block->dist ? ai_mode::WalkToDownedOpponent
                                                                     : ai_mode::StrikeDownedOpponent);
        return 1;
    case 211: case 212: case 215: case 216:
        ai_set_mode(ai_mode::CLeftOrStrikeAtDownedOpponentVariant1);
        return 1;
    default:
        return 0;
    }
}

// N64 0x801056E0: unless a third party is busy (ai_third_party_active), walk up (40) beyond the perceived reach,
// else mode 16; 1 when it set a mode.
// No Mercy: ai_mode_43_wait_then_grapple (0x80104428). Not the same function: this is not a mode handler
// but the list-1 choice ai_decide_move_list makes (No Mercy's ai_list_pick_b there), reduced to these
// two modes. Callers pass the slot; it is not read.
s32 ai_ground_grapple_or_walk_up(s32 slot) {
    (void)slot;  // passed by the callers, never read
    if ((u8)ai_third_party_active())
        return 0;
    ai_set_mode(g_ai_cur_block->body_dist < g_ai_cur_block->dist ? ai_mode::WalkToDownedOpponent
                                                                 : ai_mode::GrappleUnlessPickUpMove);
    return 1;
}

// N64 0x80105FC4: at a lying or dazed opponent, after a skill roll.
// No Mercy: ai_decide_vs_lying_b (0x800F9FB4). What differs:
// - The "on the floor" test is +0x64 0x1000.
// - New: with +0x64 0x20, match type 0x400 and rule 0x400 ai_decide_vs_down_far(slot) first (returning when
//   it set a mode).
// - In finisher mode meter_flags 0x08 skips the corner climb; the climb roll is 300 / 600 by a per-slot
//   move-set word (0x800A1DFC + 0x4480 x slot; No Mercy 200 / 450 by move 257's flags) with the attrs word
//   +0x38 bit 0x2000, mode 57.
// - The close choice is mode 2 alone (No Mercy chance_check(0) for 1 or 2); lying is 13, modes 40 / 47.
// In order:
// - A choice 0-2: 40% the trait +25 (opponent health 100+) or +26 level, else random; with +0x64 0x1000
//   2 becomes 0 or 1.
// - +0x64 0x20 with type 0x400 and rule 0x400: ai_decide_vs_down_far.
// - Finisher mode: (without meter_flags 0x08) 301+ on spirit_update(self, 0, 4), choice 2 and dive 257:
//   the climb roll for 57; then beyond 130 walk up (40), lying (13) 47, else 2.
// - Otherwise choice 0 ai_decide_vs_down_far, 1 ai_decide_vs_down_near, 2 ai_list_pick_d.
void ai_decide_vs_lying_b() {
    if (!(u8)chance_check(g_ai_cur_block->skill))
        return;
    s16 choice;
    if (g_ai_cur_block->opp_health >= 100) {
        if ((u8)chance_check(400))
            choice = (s8)mem_u8(A_AI_TRAIT_25);  // trait +25
        else
            choice = (s16)((s16)rand_pool_next() % 3);
    }
    // (The original tests the health again here; it is the same value, so this is the else branch.)
    if (g_ai_cur_block->opp_health < 100) {
        if ((u8)chance_check(400))
            choice = (s8)mem_u8(A_AI_TRAIT_26);  // trait +26
        else
            choice = (s16)((s16)rand_pool_next() % 3);
    }
    if ((g_ai_cur_block->flags & ai_flags::BothOnFloor) && choice == standing_list::Flying) {
        s16 coin = (s16)((s16)rand_pool_next() % 2);
        if (coin == 0)
            choice = standing_list::Strikes;
        else if (coin == 1)
            choice = standing_list::Grapples;
    }
    if ((g_ai_cur_block->flags & ai_flags::RingVsApron) && (g_match_type & match_type::Elimination) &&
        (g_match_rules & match_rules::OverTheTop) && (u8)ai_decide_vs_down_far(g_ai_self->slot))
        return;
    Wrestler *self = g_ai_self;
    u8 ee_flags = self->meter_flags;
    if (ee_flags & meter_flags::FinisherMode) {
        if (!(ee_flags & meter_flags::FinisherTauntBoost) && (s16)spirit_update(self, 0, 4) >= 301 && choice == standing_list::Flying) {
            Wrestler *climber = g_ai_self;
            if (mem_u32(climber->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x2000) {
                // ? a per-slot word (0x4480 bytes a slot); 0x8009FDDC + 32 x 257: No Mercy reads move 257's
                // move-set flags here
                u32 move_set_word = mem_u32(0x800A1DFC + 17536u * (u32)(s32)climber->slot);
                if ((u8)chance_check((move_set_word & 0x8000) ? 600 : 300)) {
                    ai_set_mode(ai_mode::RunToCornerAndClimb);
                    return;
                }
            }
        }
        if ((f64)g_ai_cur_block->dist > 130.0)
            ai_set_mode(ai_mode::WalkToDownedOpponent);  // walk up
        else if (g_ai_cur_block->sit_opp == 13)
            ai_set_mode(ai_mode::LongWait);  // No Mercy 55
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    switch (choice) {
    case standing_list::Strikes: ai_decide_vs_down_far(self->slot); break;
    case standing_list::Grapples: ai_decide_vs_down_near(self->slot); break;
    case standing_list::Flying: ai_list_pick_d(self->slot); break;
    default: break;
    }
}

// N64 0x8010637C: the finish plan against a lying or dazed opponent (1 when it acted).
// No Mercy: ai_decide_vs_lying_c (0x800FA26C).
// - The plan is an s16 at 0x8016ECCA by slot and is tested first (none: 0).
// - Under match type 0x20000 the AI block +0x66 bits 0x800 with 0x2000 return 0.
// - The finisher-mode 0x47 / 0x52 check (mode 85) comes before SPECIAL (42); there is no 105 case.
// - A successful corner climb sets mode 57 and a successful run-at 59 here.
// - The target bits are 0x800 (faced: 2 / 1 by 0x2000, else 94), 0x1000 (faced 1, else 94), 0x100 (with
//   0x10 or faced 2 / 1 by 0x2000, else 94), 0x200 mode 7.
// - No AI-flags 0x10 test and no list of moves 192-198 / 104 / 278.
// Steps:
// - No plan: 0. Type 0x20000 with +0x66 0x800 and 0x2000: 0.
// - Armed (weapon_flags 0x01): hold R (0x10).
// - Lying (13): 47, beyond 130 walk up (40).
// - Finisher mode without +0x5B 0x04: the plan 0x47 or 0x52: mode 85.
// - SPECIAL: 42. +0x66 0x08 outside finisher mode: 0.
// - The plan: 257 (finisher mode only) and 256 the corner climb (57); 275 (finisher mode only) and 273
//   ai_try_run_at_dazed_opponent (59).
// - Beyond 130: 40. Then by the target bits (+0x66).
s32 ai_decide_vs_lying_c() {
    if (mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)g_ai_self->slot) == 0)
        return 0;
    if (g_match_type & match_type::Cage) {
        u16 bits = g_ai_cur_block->target_bits;
        if ((bits & 0x800) && (bits & target_bits::StrongGrapple))
            return 0;
    }
    if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)
        g_ai_cur_block->held = btn::R;
    AiBlock *block = g_ai_cur_block;
    if (block->sit_opp == 13) {
        ai_set_mode((f64)block->dist > 130.0 ? ai_mode::WalkToDownedOpponent : ai_mode::LongWait);  // walk up / wait
        return 1;
    }
    Wrestler *self = g_ai_self;
    if ((self->meter_flags & meter_flags::FinisherMode) && !(self->bonus_flags & bonus_flags::FinisherTauntUsed)) {
        s16 plan = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot);
        if (plan == 0x47 || plan == 0x52) {  // moves 71 / 82: they need meter_flags 0x08 (the mode 85 taunt)
            ai_set_mode(ai_mode::FinisherStickUpThenGrapple);
            return 1;
        }
    }
    u8 self_flags = g_ai_self->meter_flags;
    if (self_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return 1;
    }
    if ((g_ai_cur_block->target_bits & target_bits::NeedsFinisherMode) && !(self_flags & meter_flags::FinisherMode))
        return 0;
    self = g_ai_self;
    switch (mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot)) {
    case 257:
        if (!(self->meter_flags & meter_flags::FinisherMode))
            return 0;
        // fall through
    case 256:
        if (!(u8)ai_try_corner_climb())
            return 0;
        ai_set_mode(ai_mode::RunToCornerAndClimb);
        return 1;
    case 275:
        if (!(self->meter_flags & meter_flags::FinisherMode))
            return 0;
        // fall through
    case 273:
        if (!(u8)ai_try_run_at_dazed_opponent())
            return 0;
        ai_set_mode(ai_mode::ApronToRingMove);
        return 1;
    default:
        break;
    }
    block = g_ai_cur_block;
    if ((f64)block->dist > 130.0) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // walk up
        return 1;
    }
    u16 bits = block->target_bits;
    s32 mode;
    if (bits & 0x800) {
        if (!(u8)ai_faced_by(g_ai_self, g_ai_opp))
            mode = ai_mode::SpinDazedOpponent;
        else
            mode = (g_ai_cur_block->target_bits & target_bits::StrongGrapple) ? ai_mode::GrappleApproach
                                                                              : ai_mode::EngageNearbyOpponent;
    } else if (bits & target_bits::InCorner) {
        mode = (u8)ai_faced_by(g_ai_self, g_ai_opp) ? ai_mode::EngageNearbyOpponent : ai_mode::SpinDazedOpponent;
    } else if (bits & target_bits::Grapple) {
        if (bits & target_bits::FromBehind)
            mode = (bits & target_bits::StrongGrapple) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent;
        else if (!(u8)ai_faced_by(g_ai_self, g_ai_opp))
            mode = ai_mode::SpinDazedOpponent;
        else
            mode = (g_ai_cur_block->target_bits & target_bits::StrongGrapple) ? ai_mode::GrappleApproach
                                                                              : ai_mode::EngageNearbyOpponent;
    } else if (bits & target_bits::Strike) {
        mode = ai_mode::StrikeThenFollowUp;
    } else {
        return 0;
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x801066C0: at a downed opponent, the far choice (1 when it set a mode, except mode 3).
// No Mercy: ai_decide_vs_down_far (0x800FA5E0).
// - The run-at chance is the trait +37 f32 table at 0x8014D8EC times 10 (No Mercy an s16 table), mode 8.
// - There is no favourite-move branch: the 7 / 3 choice is a roll of 300 at 100+ opponent health, else 700
//   (No Mercy 50% / 25% moves then 90%).
// - Lying is 13 (mode 47); modes 40 / 7 / 3.
// Steps:
// - Lying (13): 47.
// - Beyond 200 (perceived +0x38): a 60% roll and the trait +37 chance to run at it (8).
// - 7 or 3 by the roll; 7: beyond 200 walk up (40), else 7. 3: beyond 200 40, else mode 3, returning 0.
s32 ai_decide_vs_down_far(s32 slot) {
    (void)slot;  // passed by the callers, never read
    AiBlock *block = g_ai_cur_block;
    if (block->sit_opp == 13) {
        ai_set_mode(ai_mode::LongWait);
        return 1;
    }
    if ((f64)block->dist_p > 200.0 && (u8)chance_check(600)) {
        // trait +37 (attrs byte 37, copied by ai_update to 0x8016F0B2) indexes an f32 table at 0x8014D8EC
        f32 rate = mem_f32(0x8014D8EC + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
        if ((u8)chance_check((s16)(s32)(rate * 10.0f))) {
            ai_set_mode(ai_mode::RunAndStrike);
            return 1;
        }
    }
    s32 choice;
    if (g_ai_cur_block->opp_health >= 100)
        choice = (u8)chance_check(300) ? 7 : 3;
    // (The original tests the health again here; it is the same value, so this is the else branch.)
    if (g_ai_cur_block->opp_health < 100)
        choice = (u8)chance_check(700) ? 7 : 3;
    if (choice == 3) {
        if ((f64)g_ai_cur_block->dist_p > 200.0) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);  // walk up
            return 1;
        }
        ai_set_mode(ai_mode::Strike);
        return 0;
    }
    if (choice == 7) {
        ai_set_mode((f64)g_ai_cur_block->dist_p > 200.0 ? ai_mode::WalkToDownedOpponent
                                                        : ai_mode::StrikeThenFollowUp);  // walk up / strike
        return 1;
    }
    return 0;
}

// N64 0x8010686C: at a downed opponent, the near choice (always sets a mode; 1).
// No Mercy: ai_decide_vs_down_near (0x800FA7C8).
// - The lying situation is 13 (mode 47).
// - Healthy (perceived health 100+) is 30% mode 2 (No Mercy 50%), hurt 70% mode 2 (No Mercy 90%).
// - There is no favourite-move (104 / 105) line-up branch. Walk up is mode 40.
// Steps:
// - Opponent getting up at once (situation 13, state 0x34 steps 4-6): mode 47.
// - Healthy: 30% mode 2, else 1; hurt: 70% mode 2, else 1.
// - Mode 1 beyond 160, mode 2 beyond 130 (dist_p): walk up to the downed opponent (40).
s32 ai_decide_vs_down_near(s32 slot) {
    (void)slot;  // the caller passes self->slot; the code does not read it
    s32 mode;
    if (g_ai_cur_block->sit_opp == 13) {
        mode = ai_mode::LongWait;
    } else {
        s32 choice = 0;
        if (g_ai_cur_block->opp_health >= 100)
            choice = (u8)chance_check(300) ? 2 : 1;
        // The perceived health is read again (the healthy branch skips this one).
        if (g_ai_cur_block->opp_health < 100)
            choice = (u8)chance_check(700) ? 2 : 1;
        if (choice == 1) {
            mode = ai_mode::EngageNearbyOpponent;
            if (160.0 < (f64)g_ai_cur_block->dist_p)
                mode = ai_mode::WalkToDownedOpponent;
        } else if (choice == 2) {
            mode = ai_mode::GrappleApproach;
            if (130.0 < (f64)g_ai_cur_block->dist_p)
                mode = ai_mode::WalkToDownedOpponent;
        } else {
            return 0;  // ? unreachable: choice is 1 or 2
        }
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x80106C58: the slot's fifth CPU list when the opponent is on the floor (place_action_flags 0x20); 1 when it
// set a mode.
// - The list: count the low byte of the halfword 0x80166E78 + 14 x slot, entries 0x8016EAA0 + 16 x slot.
// - A 40% chance for a favourite, else (or when the favourite does nothing) one of the rest.
// - 264 is the corner climb, 265 / 266 a ring-edge dive (kinds 1 / 0), 268 the dive off the ropes (29).
// No Mercy: ai_list_pick_floor_a (0x800FABB4). The shared helper No Mercy calls (ai_list_pick_floor) is
// inlined here; the count is a byte in a 14-byte-a-slot block, the local arrays are s16, the dive mode is 29.
s32 ai_list_pick_floor_a(s8 slot) {
    u8 count_raw = mem_u8(0x80166E79 + (u32)(14 * slot));  // low byte of the list's count (ai_lists_init)
    if (!(g_ai_opp->place_action_flags & place_action_flags::OnFloor))
        return 0;
    s8 count = (s8)count_raw;
    if (count == 0)
        return 0;
    s16 favourites[4], rest[4];
    s32 favourite_total = ai_list_filter(count, favourites, rest, A_AI_LIST_FLOOR_A + (u32)(16 * slot));
    s8 rest_count = (s8)(count_raw - favourite_total);
    s8 favourite_count = (s8)favourite_total;
    if (favourite_count != 0 && (u8)chance_check(400)) {
        s16 move = favourites[(s8)WM_REM((s16)rand_pool_next(), favourite_count)];
        if (move == 265) {
            if ((u8)ai_decide_ring_edge(1))
                return 1;
        } else if (move < 266) {
            if (move == 264) {
                if ((u8)ai_try_corner_climb())
                    return 1;
            }
        } else if (move == 266) {
            if ((u8)ai_decide_ring_edge(0))
                return 1;
        } else if (move == 268) {
            ai_set_mode(ai_mode::DiveAtOpponentOnFloor);  // walk the ropes, dive
            return 1;
        }
    }
    if (rest_count <= 0)
        return 0;
    s16 move = rest[(s8)WM_REM((s16)rand_pool_next(), rest_count)];
    if (move == 265)
        return (u8)ai_decide_ring_edge(1) ? 1 : 0;
    if (move < 266) {
        if (move == 264)
            return (u8)ai_try_corner_climb() ? 1 : 0;
        return 0;
    }
    if (move == 266)
        return (u8)ai_decide_ring_edge(0) ? 1 : 0;
    if (move == 268) {
        ai_set_mode(ai_mode::DiveAtOpponentOnFloor);  // walk the ropes, dive
        return 1;
    }
    return 0;
}

// N64 0x80106EA4: the slot's sixth CPU list (count: the low byte of the halfword 0x80166E7A + 14 x slot,
// entries 0x80166FE8 + 16 x slot) at a 50% favourite chance; as ai_list_pick_floor_a with 263 as the corner
// climb (264 does nothing here).
// No Mercy: ai_list_pick_floor_b (0x800FADC8). As ai_list_pick_floor_a: the helper inlined, a byte count in
// a 14-byte-a-slot block, s16 local arrays, mode 29 for the dive off the ropes.
s32 ai_list_pick_floor_b(s8 slot) {
    u8 count_raw = mem_u8(0x80166E7B + (u32)(14 * slot));  // low byte of the list's count (ai_lists_init)
    if (!(g_ai_opp->place_action_flags & place_action_flags::OnFloor))
        return 0;
    s8 count = (s8)count_raw;
    if (count == 0)
        return 0;
    s16 favourites[4], rest[4];
    s32 favourite_total = ai_list_filter(count, favourites, rest, A_AI_LIST_FLOOR_B + (u32)(16 * slot));
    s8 rest_count = (s8)(count_raw - favourite_total);
    s8 favourite_count = (s8)favourite_total;
    if (favourite_count != 0 && (u8)chance_check(500)) {
        s16 move = favourites[(s8)WM_REM((s16)rand_pool_next(), favourite_count)];
        if (move == 265) {
            if ((u8)ai_decide_ring_edge(1))
                return 1;
        } else if (move < 266) {
            if (move == 263) {
                if ((u8)ai_try_corner_climb())
                    return 1;
            }
        } else if (move == 266) {
            if ((u8)ai_decide_ring_edge(0))
                return 1;
        } else if (move == 268) {
            ai_set_mode(ai_mode::DiveAtOpponentOnFloor);  // walk the ropes, dive
            return 1;
        }
    }
    if (rest_count <= 0)
        return 0;
    s16 move = rest[(s8)WM_REM((s16)rand_pool_next(), rest_count)];
    if (move == 265)
        return (u8)ai_decide_ring_edge(1) ? 1 : 0;
    if (move < 266) {
        if (move == 263)
            return (u8)ai_try_corner_climb() ? 1 : 0;
        return 0;
    }
    if (move == 266)
        return (u8)ai_decide_ring_edge(0) ? 1 : 0;
    if (move == 268) {
        ai_set_mode(ai_mode::DiveAtOpponentOnFloor);  // walk the ropes, dive
        return 1;
    }
    return 0;
}

// N64 0x80107168: builds the slot's seven CPU move lists from the (bit, move) pair tables, each count
// (a signed byte, stored as a halfword) into the slot's 14-byte count block at 0x80166E70.
// No Mercy: ai_lists_init (0x800FB038). Seven lists, not six: the seventh (0x8016EDB0, from the first
// pair table again) is built by ai_list_build_moveset (moves with the moveset bit 0x200). Counts are 14 bytes a
// slot (No Mercy 12); the first list has 8 entries (No Mercy 12), and every address is this game's.
// - 8 pairs at 0x8014DE20 -> 0x8016EE68 + 32 x slot, count +0.
// - 8 pairs at 0x8014DE60 -> 0x8016F0B8 + 32 x slot, count +2.
// - 4 pairs at 0x8014DEA0 -> 0x80166F98 + 16 x slot, count +4.
// - 3 pairs at 0x8014DEC0 -> 0x8016EE30 + 12 x slot, count +6.
// - 4 pairs at 0x8014DED8 -> 0x8016EAA0 + 16 x slot, count +8 (ai_list_pick_floor_a).
// - 4 pairs at 0x8014DEF8 -> 0x80166FE8 + 16 x slot, count +10 (ai_list_pick_floor_b).
// - ai_list_build_moveset, 8 pairs at 0x8014DE20 -> 0x8016EDB0 + 32 x slot, count +12.
void ai_lists_init(s8 slot) {
    u32 counts = 0x80166E70 + (u32)(14 * slot);
    s8 n = (s8)ai_list_build(slot, 8, 0x8016EE68 + (u32)(32 * slot), 0x8014DE20);
    mem_w16(counts + 0, (u16)(s16)n);
    n = (s8)ai_list_build(slot, 8, A_AI_LIST_A + (u32)(32 * slot), 0x8014DE60);
    mem_w16(counts + 2, (u16)(s16)n);
    n = (s8)ai_list_build(slot, 4, A_AI_LIST_C + (u32)(16 * slot), 0x8014DEA0);
    mem_w16(counts + 4, (u16)(s16)n);
    n = (s8)ai_list_build(slot, 3, A_AI_LIST_D + (u32)(12 * slot), 0x8014DEC0);
    mem_w16(counts + 6, (u16)(s16)n);
    n = (s8)ai_list_build(slot, 4, A_AI_LIST_FLOOR_A + (u32)(16 * slot), 0x8014DED8);
    mem_w16(counts + 8, (u16)(s16)n);
    n = (s8)ai_list_build(slot, 4, A_AI_LIST_FLOOR_B + (u32)(16 * slot), 0x8014DEF8);
    mem_w16(counts + 10, (u16)(s16)n);
    n = (s8)ai_list_build_moveset(slot, 8, A_AI_LIST_PIN_MOVES + (u32)(32 * slot), 0x8014DE20);
    mem_w16(counts + 12, (u16)(s16)n);
}

// N64 0x801076D4: whether the CPU w (in the ring, tag match, tags allowed) wants to tag out, with its
// partner ready on the apron (tag_place_flags 0x18).
// No Mercy: ai_wants_tag_out (0x800FB4C0). No legal-man (role_flags) check. The time-in check reads the
// record of slot ^ 1 (its slot byte not -1, place_action_flags 0x10) where No Mercy reads the partner's roster id.
// The opponent situations that block it (50%) are 8, 9 and 13.
// - 30% when it has lost 51+ health since it came in (tag_health), or after 2,700 frames in (tag_state)
//   with slot ^ 1 present and on the apron.
// - Only below 90 perceived spirit; not (50%) against an opponent in situation 8, 9 or 13.
// - The partner must be in its team's own quarter of the ring (ring_quadrant bit 0x02 set for slots 0 / 1,
//   clear for slots 2 / 3).
s32 ai_wants_tag_out(Wrestler *w) {
    if (!(w->place_action_flags & place_action_flags::InRing))
        return 0;
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (g_match_rules & match_rules::NoTag)
        return 0;
    Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
    if (!(partner->tag_place_flags & (tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner)))
        return 0;
    s32 want = 0;
    if (abs_i(g_ai_self->tag_health - w->health) >= 51) {
        want = (u8)chance_check(300) != 0;
    } else if (g_ai_self->tag_state >= 2701) {
        s8 other_slot = (s8)((u8)w->slot ^ 1);
        if ((u32)other_slot >= 4) WM_UNDECOMPILED("slot ^ 1 out of range");  // the original does not check
        if (g_wrestlers[other_slot].slot != -1 && (g_wrestlers[other_slot].place_action_flags & place_action_flags::OnApron)) {
            if ((u8)chance_check(300))
                want = 1;
        }
    }
    if (g_ai_cur_block->spirit >= 90)
        return 0;
    s32 opp_situation = g_ai_cur_block->sit_opp;
    if (opp_situation >= 8 && (opp_situation < 10 || opp_situation == 13)) {
        if ((u8)chance_check(500))
            return 0;
    }
    s32 quadrant = ring_quadrant(partner);
    if (partner->slot & 2) {
        if (quadrant & 2)
            return 0;
    } else {
        if (!(quadrant & 2))
            return 0;
    }
    return want != 0 ? 1 : 0;
}

// N64 0x801078A4: 1 when the CPU (not allowed into the ring by illegal_man_may_be_in_ring) stands on the wrong
// team's ring sides (ring_zone 0-1 for slots 2 / 3, 2-3 for slots 0 / 1) away from its own corner
// (perceived quarter quad_self not 0 / not 2).
// No Mercy: ai_apron_walk (0x800FBEB4). No difference found.
s32 ai_apron_walk() {
    if ((u8)illegal_man_may_be_in_ring(g_ai_self->slot))
        return 0;
    Wrestler *self = g_ai_self;
    s32 zone = self->ring_zone;
    if (zone < 0)
        return 0;
    if (zone < 2) {
        if (!((u8)self->slot & 2))
            return 0;
        return g_ai_cur_block->quad_self != ring_corner::FarRight ? 1 : 0;
    }
    if (zone >= 4)
        return 0;
    if ((u8)self->slot & 2)
        return 0;
    return (g_ai_cur_block->quad_self ^ 2) != 0 ? 1 : 0;
}

// N64 0x8010A890: a wrestler's situation class for the CPU from its state (1-181), step and flags; any
// other state gives 0. misc_flags 0x20 makes it 26 and 0x40 27 (checked last). `self` is the CPU.
// No Mercy: ai_situation (0x800FCBB0). No `prev` argument (no state keeps the previous class), and the
// classes are numbered differently (lying 8 / 13, strikes 6, held 4, ...): every number is this game's.
s32 ai_situation(const Wrestler *w, const Wrestler *self) {
    s32 situation = 0;
    switch (w->state) {
    case state::Standing: case state::Taunt: case state::CarryAttacker:
        situation = 1;
        break;
    case state::Running:
        if (!(w->run_flags & run_flags::Whipped))
            situation = 2;
        else if (w->slot == self->slot)
            situation = 5;
        else if (!(w->run_flags & run_flags::ToCorner))
            situation = 5;
        else
            situation = 25;
        break;
    case state::RunningRopeRebound:
        if (w->run_flags & run_flags::Whipped)
            situation = 5;
        break;
    case state::RunningShoulderBlock: case state::CornerReboundStrike: case state::ApronStrikeIntoRing:
    case state::ApronStrikeDownToFloor: case state::ApronStrikeAlongApron: case state::StrongStrike:
    case state::StrikeAtRunner: case state::GetUpAttack: case state::WeaponSwingLight:
    case state::WeaponSwingHard:
        situation = 6;
        break;
    case state::TurnbucklePerch:
        if (w->act_flags != 0) {
            if (w->act_flags < 3)
                situation = 17;
            else if (w->act_flags == 8)
                situation = 17;
        }
        break;
    case state::IrishWhipAttacker:
        situation = 19;
        break;
    case state::SlumpedInCorner: case state::HeldUpsideDown:
        situation = 14;
        break;
    case state::Strike:
        if (w->state_step >= 2)
            situation = 6;
        break;
    case state::TechnicalKnockoutStagger: case state::PinDefender: case state::GroundHoldDefender:
    case state::PinFromMoveDefender: case state::LockupStruggleAttacker: case state::LockupStruggleDefender:
        situation = 4;
        break;
    case state::LyingDown:
        if (w->state_step < 4)
            situation = 8;
        else if ((u32)(u16)(w->state_step - 4) < 3)
            situation = 13;
        break;
    case state::Dazed:
        situation = 9;
        break;
    case state::OffBalance: case state::GrappleDeflectDefender:
        situation = 12;
        break;
    case state::KnockedBack:
        situation = 11;
        break;
    case state::Blocking:
        situation = 18;
        break;
    case state::GetUp:
        situation = 15;
        break;
    case state::GrappleAttempt:
        switch ((u32)w->state_step) {
        case 0: case 1: case 2: case 3: situation = 1; break;
        case 4: case 7: case 8: situation = 10; break;
        default: break;
        }
        break;
    case state::LockupAttacker:
        situation = 16;
        break;
    case state::LockupDefender:
        if (w->state_step == 2)
            situation = 3;
        break;
    case state::StrikeExchangeDefender: case state::TackleStrikeExchangeDefender:
        situation = 23;
        break;
    case state::MountTackleAttacker:
        situation = (w->grapple_flags & grapple_flags::Strong) ? 29 : 28;
        break;
    case state::MountTackleDefender:
        // ? reads the second argument's (self's) grapple_flags, not w's (lw +0x34 through a1)
        situation = (self->grapple_flags & grapple_flags::Strong) ? 24 : 23;
        break;
    case state::TackleStrikeExchangeAttacker:
        situation = 28;
        break;
    case state::MountAttacker:
        situation = 29;
        break;
    case state::MountDefender:
        situation = 24;
        break;
    case state::HitWhileDown:
        situation = 8;
        break;
    case state::CaughtLegHolder:
        situation = 20;
        break;
    case state::CaughtLegHeld:
        situation = 21;
        break;
    case state::GrappleEvade:
        situation = 7;
        break;
    case state::KnockedOverTopRope:
        if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop) &&
            (w->place_action_flags & place_action_flags::OnApron))
            situation = 34;
        break;
    case state::RunningMoveOffTheSide: case state::RopeTaunt: case state::ApronDiveMove271:
    case state::ApronDiveMove272: case state::ApronToRingMove: case state::RunningFlyingMove:
        situation = 22;
        break;
    case state::TurnbuckleDiveMoves256And257: case state::TurnbuckleDiveMoves263And264:
    case state::TurnbuckleDiveMoves261And262: case state::TurnbuckleDiveMove279: case state::TurnbuckleDiveMove280:
        situation = 17;
        break;
    case state::RearHoldDefender:
        situation = 31;
        break;
    case state::CarryDefender:
        situation = 30;
        break;
    case state::CageShake:  // 0xAB (the old decomp's note: hit_cage_wall)
        situation = 35;
        break;
    case state::CageHang:
        situation = 32;
        break;
    case state::CageTopClimbOver:  // 0xB5
        situation = 33;
        break;
    default:
        break;
    }
    if (w->misc_flags & misc_flags::KnockdownCue)
        situation = 26;
    if (w->misc_flags & misc_flags::CornerStumble)
        situation = 27;
    return situation;
}

// N64 0x8010ABE0: picks the next AI mode from a weighted table and sets it.
// - Entries are 6 bytes {s16 cumulative threshold, u16 mode, u16 mode flags}, scanned while the threshold
//   is below a random roll (rand_pool_next, as s16) and not -1.
// - Sets the mode as ai_set_mode does (inlined), then ors the entry's flags halfword into the block's +0x64
//   word.
// No Mercy: ai_pick_mode_weighted (0x800FCFA4). The ai_set_mode steps are inlined, and the flags are the
// entry's halfword at +4 or-ed into the u16 at +0x64 (No Mercy: the byte at +5 into the byte at +0x80).
void ai_pick_mode_weighted(u32 table) {
    s16 roll = (s16)rand_pool_next();
    while (mem_s16(table) != -1 && mem_s16(table) < roll)
        table += 6;
    AiBlock *block = g_ai_cur_block;
    block->mode = (s16)mem_u16(table + 2);
    u16 flags = (u16)(block->flags & 0xFFFC);
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = flags;
    block->flags = (u16)(flags | mem_u16(table + 4));
}

// N64 0x8010AC8C: ai_set_mode with an argument for the mode, kept in AI block +0x68: mode, argument, step
// and sub-step 0, the opponent's state noted, mode flags 0x03 (+0x64) cleared.
// No Mercy: ai_set_mode_arg (0x800FD0F0). No difference found.
void ai_set_mode_arg(s32 mode, s16 arg) {
    AiBlock *block = g_ai_cur_block;
    block->mode = (s16)mode;
    block->return_mode = arg;  // +0x68: the mode's argument (No Mercy AI_RETURN_MODE, +0x86)
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x8010ACC4: which quarter of the ring a wrestler's point_120 is in: x > 0: 0 (z > 0) or 1; else 3
// (z > 0) or 2.
// No Mercy: ring_quadrant (0x800FD128). No difference found.
s32 ring_quadrant(const Wrestler *w) {
    if (0.0f < w->point_120.x)
        return (0.0f < w->point_120.z) ? ring_corner::FarRight : ring_corner::NearRight;
    return (0.0f < w->point_120.z) ? ring_corner::FarLeft : ring_corner::NearLeft;
}

// N64 0x8010AD24: the CPU's perceived values (ai_perceive with a cap), then its where-class.
// No Mercy: ai_update_perception (0x800FD188).
// - No region readings.
// - The where-class keeps bits 0x0F and has its own codes (0x10 .. 0x8000 by both places).
// - There are no mode flags (finisher / illegal man / over the top) here.
// - Two paths leave the class unset (the caller's s0).
// Steps:
// - Perceived: own health (0.1) and spirit (0.1), the opponent's health (0.3) and spirit (0.2), the
//   distance (0.2) and height difference (0.1).
// - How long the opponent stays down: its escape counter (0.3) in states 0x18 / 0x34 / 0x35 / 0x37, 60
//   in state 0x31, else 0.
// - The where-class (+0x64, bits 0x0F kept), by self place_action_flags / opponent place_action_flags:
//   self 0x08: 0x10 (opp 0x08), 0x2000 (opp 0x80), 0x20 (opp 0x10), else 0x40;
//   self 0x10: 0x80 / 0x100 / 0x200 (opp 0x08 / 0x10 / else);
//   self 0x20: 0x400 / 0x800 / 0x1000 (opp 0x08 / 0x10 / else);
//   self 0x80: 0x4000 / 0x8000 (opp 0x08 / 0x80).
void ai_update_perception() {
    g_ai_cur_block->health = (s16)(s32)ai_perceive((f32)g_ai_self->health, 0.1f);
    g_ai_cur_block->opp_health = (s16)(s32)ai_perceive((f32)g_ai_opp->health, 0.3f);
    g_ai_cur_block->spirit = (s16)(s32)ai_perceive((f32)g_ai_self->spirit, 0.1f);
    g_ai_cur_block->opp_spirit = (s16)(s32)ai_perceive((f32)g_ai_opp->spirit, 0.2f);
    g_ai_cur_block->dist_p = ai_perceive(g_ai_cur_block->dist, 0.2f);
    g_ai_cur_block->height_diff = ai_perceive(g_ai_cur_block->height_diff, 0.1f);
    // The opponent's state - 0x18 as an s16, compared unsigned below 32 (jump table 0x80150CA0).
    s16 state_index = (s16)(g_ai_opp->state - state::SlumpedInCorner);
    switch ((u32)(s32)state_index < 32 ? state_index : -1) {
    case state::SlumpedInCorner - state::SlumpedInCorner:
    case state::LyingDown - state::SlumpedInCorner:
    case state::Dazed - state::SlumpedInCorner:
    case state::HeldUpsideDown - state::SlumpedInCorner:
        g_ai_cur_block->opp_down = (s16)(s32)ai_perceive((f32)g_ai_opp->escape, 0.3f);
        break;
    case state::TechnicalKnockoutStagger - state::SlumpedInCorner:
        g_ai_cur_block->opp_down = 60;
        break;
    default:
        g_ai_cur_block->opp_down = 0;
        break;
    }
    g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xF);
    u16 self_location = g_ai_self->place_action_flags;
    u16 where;
    if (self_location & place_action_flags::InRing) {
        u16 opp_location = g_ai_opp->place_action_flags;
        if (opp_location & place_action_flags::InRing)
            where = ai_flags::BothInRing;
        else if (opp_location & place_action_flags::CageWall)
            where = ai_flags::RingVsCageWall;
        else if (opp_location & place_action_flags::OnApron)
            where = ai_flags::RingVsApron;
        else
            where = ai_flags::RingVsFloor;
    } else if (self_location & place_action_flags::OnApron) {
        u16 opp_location = g_ai_opp->place_action_flags;
        if (opp_location & place_action_flags::InRing)
            where = ai_flags::ApronVsRing;
        else if (opp_location & place_action_flags::OnApron)
            where = ai_flags::BothOnApron;
        else
            where = ai_flags::ApronVsFloor;
    } else if (self_location & place_action_flags::OnFloor) {
        u16 opp_location = g_ai_opp->place_action_flags;
        if (opp_location & place_action_flags::InRing)
            where = ai_flags::FloorVsRing;
        else if (opp_location & place_action_flags::OnApron)
            where = ai_flags::FloorVsApron;
        else
            where = ai_flags::BothOnFloor;
    } else if (self_location & place_action_flags::CageWall) {
        u16 opp_location = g_ai_opp->place_action_flags;
        if (opp_location & place_action_flags::InRing)
            where = ai_flags::CageWallVsRing;
        else if (opp_location & place_action_flags::CageWall)
            where = ai_flags::BothOnCageWall;
        else
            // ? the original ORs in s0 unset: the low half of ai_update's s0 (0x8016EA90 on the path
            // through 0x800FA810, else ai_update's caller's s0).
            WM_UNDECOMPILED("self location 0x80, opponent neither 0x08 nor 0x80: where-class is the caller's s0");
    } else {
        // ? as above: none of the self place_action_flags bits leaves s0 as the caller's.
        WM_UNDECOMPILED("self location none of 0x08 / 0x10 / 0x20 / 0x80: where-class is the caller's s0");
    }
    g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags | where);
}

// N64 0x8010B034: how far a point (an N64 address: the callers pass A_AI_SELF_POINT) is from ring side
// 0-3 (the ring edges at +-230): 230 - z, 230 - x, z + 230, x + 230.
// No Mercy: ai_side_distance (0x800FD5FC). The side is an s16; for any other side the original returns
// f0 unchanged (No Mercy returns 230).
f32 ai_side_distance(s16 side, u32 point) {
    switch (side) {
    case ring_side::Far: return (f32)(230.0 - (f64)mem_f32(point + 8));
    case ring_side::Right: return (f32)(230.0 - (f64)mem_f32(point + 0));
    case ring_side::Near: return (f32)((f64)mem_f32(point + 8) + 230.0);
    case ring_side::Left: return (f32)((f64)mem_f32(point + 0) + 230.0);
    default:
        // ? the original jumps to the return with f0 not set: whatever the caller left in f0.
        WM_UNDECOMPILED("side outside 0-3: the original returns f0 unset");
    }
}

// N64 0x8010B0C8: 1 when b faces a: |angle_diff(the angle from a's point_120 to b's, b's facing)| >= 1024.
// No Mercy: ai_faced_by (0x800FD694). The angle comes from vec_xz_offset's record (word 3) instead of
// angle_to.
s32 ai_faced_by(Wrestler *a, Wrestler *b) {
    f32 offset[4];  // sp+16: dx, xz distance, dz, then the angle as an s32
    vec_xz_offset(&a->point_120, &b->point_120, offset);
    s32 angle;
    std::memcpy(&angle, &offset[3], 4);  // lw of the angle word (sp+28)
    return abs_i(angle_diff(angle, b->facing)) < 1024 ? 0 : 1;  // angle_diff: angle_diff
}

// N64 0x8010B114: the CPU's noisy reading of a value: error e = value x (1 - skill / 1000), at most
// value x cap; returns value + e x 0.001 x r - e x 0.5 for a random r, not below 0.
// No Mercy: ai_perceive (0x800FD6DC). The skill is an s16 (+0x14), and the random number is cut to an
// s16 before use.
f32 ai_perceive(f32 value, f32 cap) {
    f32 error = value * (f32)(1.0 - (f64)g_ai_cur_block->skill * 0.001);
    f32 max_error = value * cap;
    if (max_error < error)
        error = max_error;
    s16 roll = (s16)rand_pool_next();
    f64 error_double = (f64)error;
    f32 result = (f32)((f64)value + error_double * 0.001 * (f64)roll - error_double * 0.5);
    if ((f64)result < 0.0)
        result = 0.0f;
    return result;
}

// N64 0x8010BD0C: picks an entry (6 bytes: s16 move, u16 buttons, s8 list slot) from the CPU's move
// list of `kind` and returns its buttons; `out_addr` (an N64 address, 0 for none) gets the list slot.
// No Mercy: ai_pick_strike_move (0x800FE7C8).
// - Lists of 6-byte entries at 0x8014DB68 ..
// - The planned move (0x8016ECCA, s16 per slot) and the 0x8000-flag search keep the last match, not the
//   first; a pick of 0 is re-rolled.
// - The frame counts are read straight from 0x8016EAE4 (120 bytes a slot) with no -1 skip.
// - The list slot goes out as a byte to an N64 address.
// Steps:
// - Lists by kind 0-7: 0x8014DB68 (4), 0x8014DB80 (3), 0x8014DB94 (2), 0x8014DBA0 (4), 0x8014DBB8 (2),
//   0x8014DBC4 (2), 0x8014DBD0 (2), 0x8014DBDC (1).
// - With the weak-opponent flag (0x8016EEE8[slot]): the last entry whose move is the planned one.
// - Else with flags bit 0x01: a 30% roll, then the last entry whose move record (0x8009FDDC + 0x4480 x
//   slot + 32 x move) has flag 0x8000.
// - Either way a pick of 0 becomes a random entry.
// - Flags bit 0x02 instead: the entry whose list slot has the fewest frames (the move's measured animation
//   length, move_metrics_measure; ties 50 / 50).
u16 ai_pick_strike_move(s32 flags, s8 kind, u32 out_addr) {
    u32 list;
    s8 n;
    switch (kind) {  // jump table 0x80150D70
    case 0: list = 0x8014DB68; n = 4; break;
    case 1: list = 0x8014DB80; n = 3; break;
    case 2: list = 0x8014DB94; n = 2; break;
    case 3: list = 0x8014DBA0; n = 4; break;
    case 4: list = 0x8014DBB8; n = 2; break;
    case 5: list = 0x8014DBC4; n = 2; break;
    case 6: list = 0x8014DBD0; n = 2; break;
    case 7: list = 0x8014DBDC; n = 1; break;
    default:
        // ? the original goes on with s2 / s4 (list, count) as the caller left them.
        WM_UNDECOMPILED("kind outside 0-7: list and count unset");
    }
    s8 slot = g_ai_self->slot;
    s8 weak_plan = mem_s8(A_AI_FINISH_PLAN + (u32)(s32)slot);  // the weak-opponent plan flag (No Mercy 0x8016B718)
    s8 pick;
    if (weak_plan != 0 || (flags & 1)) {
        pick = 0;
        if (weak_plan != 0) {
            s16 planned_move = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)slot);  // No Mercy 0x8016B580
            for (s8 i = 0; i < n; i++) {
                if (planned_move == mem_s16(list + 6u * (u32)(s32)i))
                    pick = i;
            }
        } else if (chance_check(300)) {
            if (weak_plan < n) {  // weak_plan is 0 here: the original compares it with the count
                for (s8 i = 0; i < n; i++) {
                    s16 move = mem_s16(list + 6u * (u32)(s32)i);
                    // the move's record flags (moveset records, 32 bytes, 0x4480 bytes a slot)
                    if (mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)g_ai_self->slot + 32u * (u32)(s32)move) & 0x8000)
                        pick = i;
                }
            }
        }
        if (pick == 0)
            pick = (s8)WM_REM((s16)rand_pool_next(), n);
    } else if (!(flags & 2)) {
        // ? the original returns with s3 (the pick) unset; every caller passes flags 1 or 2.
        WM_UNDECOMPILED("flags without 0x01 / 0x02 and no weak-opponent flag: pick unset");
    }
    if (flags & 2) {
        pick = 0;
        for (s8 i = 1; i < n; i++) {
            u32 counts = A_AI_MOVE_REACH_FRAMES + 120u * (u32)(s32)g_ai_self->slot;  // s16 frames, 8 bytes a list slot
            s16 count = mem_s16(counts + 8u * (u32)(s32)mem_s8(list + 6u * (u32)(s32)i + 4));
            if (count < mem_s16(counts + 8u * (u32)(s32)mem_s8(list + 6u * (u32)(s32)pick + 4)))
                pick = i;
            if (count == mem_s16(counts + 8u * (u32)(s32)mem_s8(list + 6u * (u32)(s32)pick + 4)) && chance_check(500))
                pick = i;
        }
    }
    if (out_addr != 0)
        mem_w8(out_addr, mem_u8(list + 6u * (u32)(s32)pick + 4));
    return mem_u16(list + 6u * (u32)(s32)pick + 2);
}

// N64 0x8010C8A0: the direction the opponent lies in, for the d-pad of mode 8's running strike.
// - 0 / 2 / 4 / 6 for the first of the four side angles (A_SIDE_ANGLES) within 170 of the CPU's angle to
//   the opponent (AI block +0x4C).
// - Else 1 / 3 / 5 / 7 for the first ring corner (0x8014E5B0, x / z pairs) whose direction from the CPU is
//   within 170 of it.
// - -1 for none.
// No Mercy: ai_run_strike_dir (0x800FF1B4). The corner direction comes from vec_xz_offset's record
// (word 3) instead of angle_to; the corners are x / z pairs (8 bytes) instead of Vec3s.
s32 ai_run_strike_dir() {
    for (s16 i = 0; i < 4; i++) {
        if (abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)i), g_ai_cur_block->angle)) < 170)
            return (s16)(i * 2);
    }
    // A_AI_SELF_POINT copied to a host temporary for vec_xz_offset.
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i);
        corner.y = 0.0f;  // ? sp+20 is not written by the original (vec_xz_offset reads x / z only)
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)i);
        f32 offset[4];  // sp+32: dx, distance, dz, the angle (an s32)
        vec_xz_offset(&self_point, &corner, offset);
        s32 angle;
        std::memcpy(&angle, &offset[3], 4);
        if (abs_i(angle_diff(angle, g_ai_cur_block->angle)) < 170)
            return (s16)(i * 2 + 1);
    }
    return -1;
}

// N64 0x8010DC10: mode 17, the lock-up choice.
// No Mercy: ai_mode_25_lockup_choose (0x801009B0). Same steps.
// - The wait table is 0x8014DC2C / 0x8014DC38.
// - "Still locked up" is self state 0x54 (not the situation).
// - The branch for a strong grapple begun in finisher mode (grapple_flags 0x05) reads the special-move bits from
//   attrs +0x38. L, never with grapple_flags 0x780: always at 0x0C == 8 (with grapple_flags 0x02) or 0x03 == 2
//   (without), 20% at 0x03 == 3 (or 0 without 0x02). A+B only at the opponent's spirit under 10 (10%). Kinds by
//   grapple_flags 0x100 / 0x200 / 0x400.
// - In the open, from the front the opponent's trait IrishWhip gates the calls to 0x8010FE1C / 0x8010F2E0 /
//   0x8010EF1C; from behind 0x8010F4D4 / 0x8010F6B4 (modes 106 / 107) are tried with or without it.
// - No Mercy's backstage and finisher-direction steps are not here; its 50% C-right in a cage match is.
// - Step 2 waits in states 0x11 / 0x13 and sends state 0x5A to mode 19.
// Steps:
// - Step 0: clears the pending stick and buttons; a wait of base +- spread frames (by size class attrs
//   +0x15 / 3; 15 +- 7 against an opponent with meter_flags 0x04; 10% 15 +- 5).
// - Step 1 (self in state 0x54): when the wait is over (or 0x8010E6F0 for the weak-opponent plan):
//   - grapple_flags 0x05 both set: the L side switch (step 3) or the special (stick 80), else by kind (0x100
//     corner / 0x200 / 0x400 / open) the special, A, B, A+B or mode 18;
//   - else 10% L; corner from the front L by moves 178 / 179 / 204 then mode 0; 0x600 C-down (30%,
//     strong 15%) or A; corner mode 18 or a 5% C-down; then the open ring.
// - Step 2: pushes the pending stick and buttons while in state 0x54.
// - Steps 3 / 4: wait out the side switch (state_step 10 and back).
void ai_mode_17_lockup_choose() {
    // Entering a mode, as the original writes it each time: mode, step 0, sub-step 0, the opponent's state,
    // mode flags 0x03 (+0x64) cleared.
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    auto next_step = []() { g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1); };
    auto pend = [&](u16 buttons) {
        g_ai_cur_block->pending = buttons;
        next_step();
    };
    auto special = [&]() {
        g_ai_cur_block->stick_pending = 80;
        next_step();
    };
    auto press_l = []() {  // 0x8010E154
        g_ai_cur_block->pressed = btn::L;
        g_ai_cur_block->held = btn::L;
        g_ai_cur_block->step = 3;
    };
    switch ((s16)g_ai_cur_block->step) {  // lh; jump table 0x80150F78
    case 0: {
        g_ai_cur_block->stick_pending = 0;
        g_ai_cur_block->pending = 0;
        s16 base = 15, spread;
        if (g_ai_opp->meter_flags & meter_flags::FinisherMode) {
            spread = 7;
        } else {
            s8 size_class = (s8)((s8)mem_u8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
            base = (s16)mem_u16(0x8014DC2C + 2u * (u32)(s32)size_class);
            spread = (s16)mem_u16(0x8014DC38 + 2u * (u32)(s32)size_class);
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s32 roll = WM_REM((s16)rand_pool_next(), (spread * 2));
        next_step();
        g_ai_cur_block->mode_timer = (u16)(base + roll - spread);
        return;
    }
    case 1: {
        if (g_ai_self->state != state::LockupAttacker) {  // 0x54 grapple attacker
            set_mode(ai_mode::Think);  // think
            return;
        }
        s16 timer = (s16)(g_ai_cur_block->mode_timer - 1);
        g_ai_cur_block->mode_timer = (u16)timer;
        if (timer >= 0)
            return;
        if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) != 0 && ai_lockup_special())  // weak-opponent plan
            return;
        u32 flags = g_ai_self->grapple_flags;
        if ((flags & (grapple_flags::FinisherMode | grapple_flags::Strong)) == (grapple_flags::FinisherMode | grapple_flags::Strong)) {
            if (flags & grapple_flags::FinisherTauntBoost) {
                if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC) == 8 && !(flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
                    press_l();
                    return;
                }
                if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x3) == 3 && chance_check(200) && !(g_ai_self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
                    press_l();
                    return;
                }
                special();
                return;
            }
            if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x3) == 2 && !(flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
                press_l();
                return;
            }
            u32 special_bits = mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x3;
            if ((special_bits == 3 || special_bits == 0) && chance_check(200) && !(g_ai_self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
                press_l();
                return;
            }
            u32 flags_now = g_ai_self->grapple_flags;
            if (flags_now & grapple_flags::CornerSlumped) {
                if (g_ai_cur_block->opp_spirit < 10 && chance_check(100)) {
                    pend(btn::A | btn::B);
                    return;
                }
                if (g_ai_self->grapple_flags & grapple_flags::Rear) {
                    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x400) {
                        special();
                        return;
                    }
                } else if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x200) {
                    special();
                    return;
                }
                set_mode(ai_mode::LockupPressMove);  // lock-up press move
                return;
            }
            if (flags_now & grapple_flags::DefenderOnApron) {
                if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x800)
                    special();
                else
                    pend(btn::A);
                return;
            }
            if (flags_now & grapple_flags::AttackerOnApron) {
                if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1000)
                    special();
                else
                    pend(btn::A);
                return;
            }
            if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) && !(flags_now & grapple_flags::Rear) && chance_check(700)) {
                pend(btn::B);
                return;
            }
            if (g_ai_cur_block->opp_spirit < 10 && chance_check(100)) {
                pend(btn::A | btn::B);
                return;
            }
            if (g_ai_self->grapple_flags & grapple_flags::Rear) {
                if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x2) {
                    special();
                    return;
                }
            } else if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1) {
                special();
                return;
            }
            set_mode(ai_mode::LockupPressMove);  // lock-up press move
            return;
        }
        if (chance_check(100) && !(g_ai_self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
            press_l();
            return;
        }
        if ((g_ai_self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) == grapple_flags::CornerSlumped) {
            // Moves 178 / 179 / 204's record flags (0x800A141C / 0x800A143C / 0x800A175C + 0x4480 x slot).
            u32 slot_offset = 0x4480u * (u32)(s32)g_ai_self->slot;
            s32 chance = 300;
            if (!(mem_u32(0x800A141C + slot_offset) & 0x8000) && !(mem_u32(0x800A143C + slot_offset) & 0x8000) &&
                !(mem_u32(0x800A175C + slot_offset) & 0x8000))
                chance = 100;
            if (chance_check(chance)) {
                g_ai_cur_block->pressed = btn::L;
                g_ai_cur_block->held = btn::L;
                set_mode(ai_mode::Think);  // think
                return;
            }
        }
        u32 flags_now = g_ai_self->grapple_flags;
        if (flags_now & grapple_flags::AcrossRopes) {
            if (chance_check((flags_now & grapple_flags::Strong) ? 150 : 300))
                pend(btn::CDown);
            else
                pend(btn::A);
            return;
        }
        if (flags_now & grapple_flags::CornerSlumped) {
            if (!(flags_now & grapple_flags::Rear) && (mem_u32(g_ai_opp->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip) && chance_check((flags_now & grapple_flags::Strong) ? 0 : 50)) {
                pend(btn::CDown);
                return;
            }
            set_mode(ai_mode::LockupPressMove);  // lock-up press move
            return;
        }
        if (mem_u32(g_ai_opp->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip) {
            if (!(flags_now & grapple_flags::Rear)) {
                bool try_free = true;
                if (flags_now & grapple_flags::Strong) {
                    if (ai_lockup_ropes())
                        return;
                    try_free = !(g_ai_self->grapple_flags & grapple_flags::Strong);
                }
                if (try_free && chance_check(75)) {
                    s8 direction = (s8)ai_lockup_free_dir();
                    pend((u16)(mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)direction) | btn::CDown));  // d-pad by dir8
                    return;
                }
                if ((g_match_type & match_type::Cage) && chance_check(500)) {
                    pend(btn::CRight);
                    return;
                }
                if (chance_check(250)) {
                    s8 side = ai_lockup_dir_move();
                    pend((u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)side) | btn::CDown));  // d-pad by side
                    return;
                }
            }
        }
        // 0x8010E44C
        flags_now = g_ai_self->grapple_flags;
        if (flags_now & grapple_flags::Rear) {
            // 0x8010E464
            if (ai_lockup_rear_hold_check())
                set_mode(ai_mode::LockupRearHold);
            else if (ai_lockup_carry_check())
                set_mode(ai_mode::LockupCarry);
            else
                set_mode(ai_mode::LockupPressMove);  // lock-up press move
            return;
        }
        if ((flags_now & grapple_flags::Strong) && (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) && chance_check(700)) {
            pend(btn::B);
            return;
        }
        set_mode(ai_mode::LockupPressMove);  // lock-up press move
        return;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RopesLockupPushFromApronAttacker || self_state == state::RopesLockupPushFromRingAttacker)  // 0x13 / 0x11 apron lock-up pushes: wait
            return;
        if (self_state == state::LockupAttacker) {  // 0x54 grapple attacker
            g_ai_cur_block->stick_y = (s8)g_ai_cur_block->stick_pending;
            u16 pending = g_ai_cur_block->pending;
            g_ai_cur_block->pressed = pending;
            g_ai_cur_block->held = pending;
            return;
        }
        if (self_state == state::StrikeExchangeAttacker) {  // 0x5A
            set_mode(ai_mode::StrikeExchangeAttack);
            return;
        }
        set_mode(ai_mode::Think);  // think
        return;
    }
    case 3:
        if (g_ai_self->state != state::LockupAttacker) {
            set_mode(ai_mode::Think);  // think
            return;
        }
        if (g_ai_self->state_step < 10)
            return;
        next_step();
        return;
    case 4:
        if (g_ai_self->state != state::LockupAttacker) {
            set_mode(ai_mode::Think);  // think
            return;
        }
        if (g_ai_self->state_step >= 10)
            return;
        g_ai_cur_block->step = 0;
        return;
    default:
        return;
    }
}

// N64 0x8010EE4C: the CPU's lock-up move list (4-byte entries: s16 move, u16 buttons) and its length, by the lock-up.
// No Mercy: ai_lockup_move_list (0x80101774). The states 0x5A / 0x5E list is new; the strong front list
// has no attrs +0x34 0x02 variant (always 8 entries).
// - Self in state 0x5A or 0x5E: 0x8014DC44 (4).
// - In the corner (grapple_flags 0x100): front 0x8014DCB4 / strong 0x8014DCBC, rear 0x8014DCC4 / strong
//   0x8014DCCC (2 each).
// - Rear (0x80): 0x8014DC74 / strong 0x8014DCA4 (4).
// - Front: 0x8014DC54 / strong 0x8014DC84 (8).
s32 ai_lockup_move_list(u32 *list) {
    s16 self_state = g_ai_self->state;
    if (self_state == state::StrikeExchangeAttacker || self_state == state::TackleStrikeExchangeAttacker) {
        *list = 0x8014DC44;
        return 4;
    }
    u32 flags = g_ai_self->grapple_flags;
    if (flags & grapple_flags::CornerSlumped) {
        if (flags & grapple_flags::Rear)
            *list = (flags & grapple_flags::Strong) ? 0x8014DCCC : 0x8014DCC4;
        else
            *list = (flags & grapple_flags::Strong) ? 0x8014DCBC : 0x8014DCB4;
        return 2;
    }
    if (flags & grapple_flags::Rear) {
        *list = (flags & grapple_flags::Strong) ? 0x8014DCA4 : 0x8014DC74;
        return 4;
    }
    *list = (flags & grapple_flags::Strong) ? 0x8014DC84 : 0x8014DC54;
    return 8;
}

// N64 0x8010F2E0: a free direction (dir8) for the lock-up push: the first of the three by the CPU's
// facing (0x8014DCEC, 3 bytes a dir8, -1 for none) that is not toward another wrestler, else a random even
// one.
// - The others: up to two wrestlers loaded (+0x02 != -1), neither the CPU nor its opponent, sharing a
//   place_action_flags bit 0xB8 with the CPU; their direction (dir8) from the CPU's point.
// No Mercy: ai_lockup_free_dir (0x80101E44). Differences:
// - ai_others_dirs is inlined;
// - the random number is cut to an s16.
s32 ai_lockup_free_dir() {
    s8 facing_dir = (s8)angle_dir8(g_ai_self->facing);
    s8 others[2] = {-1, -1};  // sp+16 / sp+17
    s8 n = 0;
    // A_AI_SELF_POINT copied to a host temporary for vec_xz_offset.
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    for (s8 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // not loaded (No Mercy's roster_id)
            continue;
        if (other->slot == g_ai_self->slot || other->slot == g_ai_opp->slot)
            continue;
        if (!(g_ai_self->place_action_flags & other->place_action_flags & place_action_flags::AnyPlace))
            continue;
        f32 xz_offset[4];  // sp+24: dx, distance, dz, the angle (an s32)
        vec_xz_offset(&self_point, &other->point_120, xz_offset);
        s32 angle;
        std::memcpy(&angle, &xz_offset[3], 4);
        others[n] = (s8)angle_dir8(angle);
        n++;
        if (n >= 2)
            break;
    }
    u32 dir_row = 0x8014DCEC + 3u * (u32)(s32)facing_dir;
    for (s8 i = 0; i < 3; i++) {
        s8 dir = mem_s8(dir_row + (u32)(s32)i);
        if (dir != -1 && dir != others[0] && dir != others[1])
            return dir;
    }
    s16 roll = (s16)rand_pool_next();
    return (s8)((roll % 4) * 2);
}

// N64 0x8010FE1C: whether to take a chance at modes 96 / 97 (from the where-class), setting the mode:
// - Never with grapple_flags 0x780, in match type 0x20000, or in type 0x400 with rule 0x400.
// - Both in the ring (where 0x10): unless self or opponent has role_flags 0x08, a chance of 1000; else 0
//   with the weak-opponent flag (0x8016EEE8[slot]), rule 0x04 or time limit 1, else 0x8014DD2C[trait 38]
//   (+150 with rule 0x100). Success: mode 96, returns 1.
// - Else with where 0x1000, self or opponent with role_flags 0x08 and the CPU's z at most 528: a chance of
//   0x8014DD38[trait 38] (halved with rule 0x100), or the weak-opponent flag: mode 97, returns 1.
// - Else 0.
// No Mercy: ai_lockup_ropes (0x8010183C, modes 102 / 103). Differences: the cage test; the over-the-top rule
// counts only in type 0x400; rule 0x04 also gives chance 0; no z limit in the ring (No Mercy 510); on the floor
// where 0x1000 without No Mercy's arena test, z limit 528 (No Mercy 530).
s32 ai_lockup_ropes() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    if (g_ai_self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))
        return 0;
    if (g_match_type & match_type::Cage)
        return 0;
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop))
        return 0;
    if (g_ai_cur_block->flags & ai_flags::BothInRing) {
        s16 chance = 0;
        if (!(g_ai_self->role_flags & role_flags::Legal) && !(g_ai_opp->role_flags & role_flags::Legal)) {
            chance = 1000;
        } else if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) != 0) {
            // chance stays 0
        } else if (g_match_rules & match_rules::InRingOnly) {
            // chance stays 0
        } else if (mem_s8(A_TIME_LIMIT) == time_limit::Min5) {
            // chance stays 0
        } else if (g_match_rules & match_rules::FallsCountAnywhere) {
            chance = (s16)(mem_u16(0x8014DD2C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) + 150);
        } else {
            chance = (s16)mem_u16(0x8014DD2C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
        }
        if (chance_check(chance)) {
            set_mode(ai_mode::LockupDirectionMove);
            return 1;
        }
    }
    if (!(g_ai_cur_block->flags & ai_flags::BothOnFloor))
        return 0;
    if (!(g_ai_self->role_flags & role_flags::Legal) && !(g_ai_opp->role_flags & role_flags::Legal))
        return 0;
    if (528.0 < (f64)mem_f32(A_AI_SELF_POINT + 8))
        return 0;
    s16 chance;
    if (g_match_rules & match_rules::FallsCountAnywhere)
        chance = (s16)((s16)mem_u16(0x8014DD38 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) / 2);
    else
        chance = (s16)mem_u16(0x8014DD38 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
    if (!chance_check(chance) && mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) == 0)
        return 0;
    set_mode(ai_mode::LockupWalkToRing);
    return 1;
}

// N64 0x80113E54: Mode 52: walks 25-42 frames along the d-pad direction its ring zone and slot pick, while
// its own situation stays 1 (standing); then back to mode 0 (think).
// No Mercy: ai_mode_60_walk_zone (0x80105BDC). Differences:
// - the mode timer is a u16 (+0x10) checked as s16;
// - the situation is read from block +0x16 (No Mercy's AI_SIT_SELF +0x24);
// - the step's end is mode 0 set inline (mode, step, sub-step 0, flags &= ~3, opp_state = the opponent's
//   state);
// - a zone outside 0-3 stores the caller's a2 (the slot, see below).
// Here:
// - step 0: zone 0 / 2: d-pad right if slot & 2 else left; zone 1 / 3: up if slot & 2 else down
// - store it as pending, roll, step 1, mode timer = roll % 18 + 25
// - step 1: count the timer down, hold pending; out of time or no longer standing: think
void ai_mode_52_walk_zone() {
    AiBlock *block = g_ai_cur_block;
    if (block->step == 0) {
        s16 zone = block->zone_self;
        // a2 is not set here when the zone is not 0-3. The only caller is ai_update's g_ai_modes jalr
        // (0x800FAF68), just after ai_mode_history_push(lb A_AI_SELF+0), whose delay slot 0x800FB09C sets
        // a2 = a0 on every path: so that zone stores the sign-extended slot (No Mercy stores 0).
        u16 dpad = (u16)(s16)g_ai_self->slot;
        if (zone == ring_side::Right || zone == ring_side::Left)
            dpad = ((u8)g_ai_self->slot & 2) ? btn::DUp : btn::DDown;          // 2048 / 1024
        else if (zone == ring_side::Far || zone == ring_side::Near)
            dpad = ((u8)g_ai_self->slot & 2) ? btn::DRight : btn::DLeft;       // 256 / 512
        g_ai_cur_block->pending = dpad;
        s16 roll = (s16)rand_pool_next();
        block = g_ai_cur_block;
        block->step = (u16)(block->step + 1);
        block->mode_timer = (u16)(roll % 18 + 25);
    } else if (block->step == 1) {
        u16 timer = (u16)(block->mode_timer - 1);
        block->mode_timer = timer;
        block->held = block->pending;
        // +0x16: its own situation (No Mercy's AI_SIT_SELF); 1 = standing
        if ((s16)timer >= 0 && block->sit_self == 1)
            return;
        // back to mode 0 (think)
        u16 where = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(where & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    }
}

// N64 0x80115B8C: How hard the CPU mashes out of a struggle: 0.75 at perceived health under 65, 0.65 under
// 129, 0.55 from 129, plus (spirit x 16 / 100 - 8) x 0.01. Health comes from the block passed, spirit from
// the current AI block.
// No Mercy: ai_struggle_rate (0x80107584). The spirit term is truncated to s16 before the multiply; the block is a
// host AiBlock here. Otherwise no difference found.
f32 ai_struggle_rate(const AiBlock *block) {
    s16 health = block->health;
    f32 base;
    if (health >= 129)
        base = 0.55f;   // 0x3F0CCCCD
    else if (health < 65)
        base = 0.75f;   // 0x3F400000
    else
        base = 0.65f;   // 0x3F266666
    s16 spirit_bonus = (s16)((g_ai_cur_block->spirit << 4) / 100 - 8);
    return (f32)((f64)base + (f64)spirit_bonus * 0.01);  // 0.01: f64 at 0x801513E0
}

// N64 0x80119330: Mode 98: a short walk (0-12 frames) along the ring side of its zone, one way or the other
// at random, while it stays in state 1 (standing); then back to mode 0 (think).
// No Mercy: ai_mode_104_circle (0x80109F50). Differences:
// - step 1 checks the wrestler's own state (+0x0A == 1, stand) instead of the block's situation;
// - the mode timer is a u16 checked as s16;
// - mode 0 is set inline.
// Here:
// - step 0: zone 0 / 2: 50 % d-pad right else left; zone 1 / 3: 50 % up else down (other zones: pending kept)
// - roll; mode timer = roll & 0xC; hold pending; step 1
// - step 1: while standing and the timer, counted down, stays above 0: hold pending; else think
void ai_mode_98_circle() {
    AiBlock *block = g_ai_cur_block;
    if (block->step == 0) {
        s16 zone = block->zone_self;
        if (zone == ring_side::Right || zone == ring_side::Left) {
            if ((u8)chance_check(500))
                g_ai_cur_block->pending = btn::DUp;     // 2048
            else
                g_ai_cur_block->pending = btn::DDown;   // 1024
        } else if (zone == ring_side::Far || zone == ring_side::Near) {
            if ((u8)chance_check(500))
                g_ai_cur_block->pending = btn::DRight;  // 256
            else
                g_ai_cur_block->pending = btn::DLeft;   // 512
        }
        s32 roll = rand_pool_next();
        block = g_ai_cur_block;
        u16 pending = block->pending;
        u16 step = block->step;
        block->mode_timer = (u16)(roll & 0xC);
        block->held = pending;
        block->step = (u16)(step + 1);
    } else if (block->step == 1) {
        if (g_ai_self->state == state::Standing) {  // stand
            u16 timer = (u16)(block->mode_timer - 1);
            block->mode_timer = timer;
            if ((s16)timer > 0) {
                block->held = block->pending;
                return;
            }
        }
        // back to mode 0 (think)
        u16 where = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(where & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    }
}

// N64 0x80139F14: the direction 0-7 opposite an angle (angle_dir8 of the angle turned half a turn).
// No Mercy: angle_dir8_back (0x8012E198). The result is truncated to s16 (no effect: it is 0-7). No difference found.
s32 angle_dir8_back(s32 angle) { return (s16)angle_dir8(angle + 2048); }

// N64 0x80139F50: the direction 0-7 nearest an angle: ((angle + 4352) / 512) & 7, the division rounding to 0.
// No Mercy: angle_dir8 (0x8012E1CC). No difference found.
s32 angle_dir8(s32 angle) { return ((angle + 4352) / 512) & 7; }

// N64 0x8014416C: whether the wrestler in a slot, as an illegal man, may be in the ring (1):
// - only in a tag match (g_match_type 0x200) without rule 0x40, not flagged role_flags 0x08 (the legal man),
//   with a partner;
// - then if its partner_hold_flags has 0x03, unless it also has 0x20;
// - else when it may act (wrestler_may_act) or may stay inside (may_stay_inside).
// No Mercy: illegal_man_may_be_in_ring (0x80138B14). partner_hold_flags is a byte read here, tested with 0x03 and 0x20
// (No Mercy's u16 with 0xC0 and 0x400). Otherwise no difference found.
s32 illegal_man_may_be_in_ring(s32 slot) {
    s32 slot_index = (s8)slot;
    // The original does not check the slot.
    if ((u32)slot_index >= 4) WM_UNDECOMPILED("illegal_man_may_be_in_ring: slot out of range");
    Wrestler *w = &g_wrestlers[slot_index];
    if (!(g_match_type & match_type::Tag))     // a tag match
        return 0;
    if (g_match_rules & match_rules::NoTag)        // tag rules off (No Mercy's match_rules::NoTag)
        return 0;
    if (w->role_flags & role_flags::Legal)           // the legal man
        return 0;
    if (w->partner == w->slot)       // no partner
        return 0;
    u8 partner_flags = w->partner_hold_flags;
    if (partner_flags & hold_flags::InHold)
        return (partner_flags & hold_flags::NoPartnerSave) ? 0 : 1;
    if ((u8)wrestler_may_act(w))
        return 1;
    if ((u8)may_stay_inside(w))
        return 1;
    return 0;
}

// N64 0x800FA350: sets up a slot's AI block at the start of the match: the CPU level (0x80090290, 3 and up
// forced to 1), the skill by level (u16 table 0x8014D288) +- 20 clamped to 10-990, a random focus count,
// the move lists, the slot's floor timer, every slot's mode history, the slot's two finisher plans and
// its finisher class (+0x66).
// No Mercy: ai_state_init (0x800F01E0). Differences:
// - the block is not cleared as a whole: only +0x64 (where), +0x68 and the mode are zeroed;
// - the level rule is level >= 3 -> 1, written back into the level array; the level is kept at block +0x12
//   (s16);
// - the floor timer (0x8016EA80 + 3 x slot) and all four slots' mode histories (0x8016ECD8, 4 x 10 s16) are
//   cleared here;
// - attrs +28 goes to its own array (0x8016ECCA) and the plan at 0x8016EA72 is 236 (special animation 2507
//   by the table 0x80168440) or attrs +32, both s16;
// - there is no ai_style_lookup call.
// Here:
// - The level: 0x80090290 + 2 x slot (u16), 3 or more written back as 1; copied to block +0x12.
// - Zero where (+0x64), +0x68 and the mode.
// - Skill = table[level] + rand % 40 - 20, clamped to 10 .. 990.
// - Focus count = rand % 8.
// - ai_lists_init; the floor timer bytes; the mode histories.
// - 0x8016ECCA[slot] = attrs +28; 0x8016EA72[slot] = 236 when the slot's move 236 animation maps to style
//   2507, else attrs +32.
// - ai_finisher_class.
void ai_state_init(s32 slot) {
    s8 slot_index = (s8)slot;
    // 0x80090290: the per-slot CPU level (No Mercy's A_CPU_LEVEL, s16[4]).
    u32 level_at = A_CPU_LEVEL + 2u * (u32)(s32)slot_index;
    if (!(mem_u16(level_at) < 3))
        mem_w16(level_at, cpu_level::Normal);
    if ((u32)slot_index >= 4)
        WM_UNDECOMPILED("slot out of range (the original does not check)");
    AiBlock *block = &g_ai_blocks[slot_index];
    block->flags = 0;
    *(u16 *)&block->level = mem_u16(level_at);  // +0x12: the CPU level (No Mercy AI_LEVEL, +0x1C)
    s16 level = block->level;
    *(u16 *)&block->return_mode = 0;  // +0x68 (No Mercy AI_RETURN_MODE, +0x86)
    u16 base_skill = mem_u16(0x8014D288 + 2u * (u32)(s32)level);  // skill by level (No Mercy 0x80145284, s32 there)
    block->mode = ai_mode::Think;
    s16 roll = (s16)rand_pool_next();
    block->skill = (s16)base_skill;
    block->skill = (s16)((u16)block->skill + (roll % 40 - 20));
    if (block->skill < 10)
        block->skill = 10;
    if (!(block->skill < 991))
        block->skill = 990;
    roll = (s16)rand_pool_next();
    block->focus_count = (s16)(roll % 8);
    ai_lists_init(slot_index);
    // 0x8016EA80: the slot's time on the floor (No Mercy's A_AI_FLOOR_TIME), 3 bytes.
    mem_w8(A_AI_FLOOR_TIME + 3u * (u32)(s32)slot_index, 0);
    mem_w8(0x8016EA81 + 3u * (u32)(s32)slot_index, 0);
    mem_w8(0x8016EA82 + 3u * (u32)(s32)slot_index, 0);
    // 0x8016ECD8: every slot's AI mode history (s16[4][10]), cleared for all four slots.
    for (s8 i = 0; i < 4; i++)
        for (s8 j = 0; j < 10; j++)
            mem_w16(A_AI_MODE_HISTORY + 20u * (u32)(s32)i + 2u * (u32)(s32)j, 0);
    Wrestler *w = &g_wrestlers[slot_index];
    // 0x8016ECCA: s16 by slot, attrs +28 (No Mercy's first finisher choice).
    mem_w16(A_AI_FINISHER_B + 2u * (u32)(s32)slot_index, mem_u16(w->attrs + offsetof(WrestlerAttrs, finisher)));
    // The slot's move 236 animation, looked up in the style table at 0x80168440 (No Mercy's A_MOVE_ANIM_BASES).
    s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)(s32)slot_index + 2u * 236u);
    u16 plan;
    if (mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 6619 == 9126)  // style 2507
        plan = 236;
    else
        plan = mem_u16(w->attrs + offsetof(WrestlerAttrs, finisher2));
    // 0x8016EA72: s16 by slot, the planned finisher (No Mercy's A_AI_FINISHER, s32 there).
    mem_w16(A_AI_FINISHER + 2u * (u32)(s32)slot_index, plan);
    ai_finisher_class(slot_index);
}

// N64 0x800FCD48: a roll on the opponent's perceived health (clamped 100-250) x 0.004 x 100 x 10: 40-100%
// (more likely against a healthier opponent); 1 when it passes.
// No Mercy: ai_chance_by_opp_health (0x800F28E0). The chance is truncated to s16 before chance_check, and the
// result is the s8 test of its return.
s8 ai_chance_by_opp_health() {
    s16 health = g_ai_cur_block->opp_health;
    if (!(health < 251))
        health = 250;
    if (health < 100)
        health = 100;
    f32 percent = (f32)((f64)((f32)health * 0.004f) * 100.0);
    s8 passed = (s8)chance_check((s16)(s32)(percent * 10.0f));
    return passed != 0;
}

// N64 0x800FCDF0: the CPU in the ring, its opponent on the floor.
// No Mercy: ai_decide_ring_vs_floor (0x800F2BBC). Differences:
// - the tag deciders are called one by one (and ai_tag_extra under type 0x10000);
// - the illegal-man entry tests role_flags 0x08 on both and rule 0x04, and the partner's hold bits
//   partner_hold_flags 0x03 (50% 33, else 24; without them 28);
// - no three-on-the-floor test;
// - the chance tables are this game's (go out 0x8014D390 by trait +38, +150 under rule 0x100; dive
//   0x8014D384);
// - the carried-opponent check is situation 30;
// - the history test (13 among the CPU's last 10 states) is count < 0 and never acts;
// - a failed skill roll returns with no mode;
// - the situations are 8 (floor list a, +200), 9 / 13 (floor list b, +300), 10 (within 160 the trait +36
//   chance 0x8014D39C for 36; else both chances zeroed), 11 / 12 (both halved), else the dive halved; a
//   failed first roll falls through to a second dive roll for floor list b (no 30% ai_decide_ring_edge);
// - the count-out margins are bytes (0x8014D271 / 0x8014D27D by trait +38) against the s8 count 0x8016ECC0;
// - the go-out also needs rule 0x04 clear and 25 not among the last 10 modes;
// - the taunt (trait +39 chance 0x8014D3A4, not with meter_flags 0x02) is 50% ai_decide_ring_edge(2), else 41;
//   otherwise the list 0x8014D370.
// Here:
// - ai_focus_switch_check, ai_tag_help_check, ai_tag_reach_check then ai_tag_reach; type 0x10000 ai_tag_extra.
// - Neither has role_flags 0x08 and no rule 0x04: with partner_hold_flags 0x03, 50% 33 (approach) else 24 (wait);
//   without, 28 (leave the ring).
// - The go-out and dive chances; x1.5 with the CPU's meter_flags 0x04, x0.5 with the opponent's.
// - Situation 30: ai_decide_vs_carried.
// - (Never) the history test.
// - The trait level flag (No Mercy's ai_trait_flag2, inlined).
// - A skill roll (failing it: nothing); the situation switch; the dive roll for floor list b; the count-out
//   margin; the go-out roll for 28.
// - The taunt chance, else the list 0x8014D370.
void ai_decide_ring_vs_floor() {
    if (ai_focus_switch_check())
        return;
    if (ai_tag_help_check())
        return;
    if (ai_tag_reach_check() && ai_tag_reach())  // No Mercy's ai_tag_reach_check, ai_tag_reach
        return;
    if ((g_match_type & match_type::TripleThreat) && ai_tag_extra())
        return;
    if (!(g_ai_self->role_flags & role_flags::Legal) && !(g_ai_opp->role_flags & role_flags::Legal) && !(g_match_rules & match_rules::InRingOnly)) {
        if (!(g_ai_self->partner_hold_flags & hold_flags::InHold)) {
            ai_set_mode(ai_mode::LeaveRingThroughRopes);  // leave the ring (No Mercy's 36)
            return;
        }
        if (chance_check(500))
            ai_set_mode(ai_mode::WalkTowardOpponent);  // approach (No Mercy's 41)
        else
            ai_set_mode(ai_mode::WaitAndWatch);  // wait (No Mercy's 32)
        return;
    }
    // The go-out and dive chances (u16 tables by trait +38); s32 registers, read as s16 at each use.
    s32 go_out_chance;
    if (g_match_rules & match_rules::FallsCountAnywhere)
        go_out_chance = (s32)mem_u16(0x8014D390 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) + 150;
    else
        go_out_chance = (s32)mem_u16(0x8014D390 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
    s32 dive_chance = (s32)mem_u16(0x8014D384 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
    if (g_ai_self->meter_flags & meter_flags::FinisherMode) {  // finisher mode
        f64 go_out = (f64)(s16)go_out_chance * 1.5;
        f64 dive = (f64)(s16)dive_chance * 1.5;
        go_out_chance = (s32)go_out;
        dive_chance = (s32)dive;
    }
    if (g_ai_opp->meter_flags & meter_flags::FinisherMode) {
        f64 go_out = (f64)(s16)go_out_chance * 0.5;
        f64 dive = (f64)(s16)dive_chance * 0.5;
        go_out_chance = (s32)go_out;
        dive_chance = (s32)dive;
    }
    if (g_ai_cur_block->sit_opp == 30 && ai_decide_vs_carried())  // being carried: No Mercy's 38
        return;
    {
        // No Mercy's ai_history_count(slot, 13, 10, 1), inlined: 13 among the CPU's last 10 states (0x8016ED30 +
        // 32 x slot); the test is count < 0, never true.
        u32 history = A_STATE_HISTORY + 32u * (u32)(s32)g_ai_self->slot;
        s32 count = 0;
        for (s32 i = 0; i < 10; i++)
            count += mem_s16(history + 2u * (u32)i) == state::ShoveAtWallAttacker;
        if (count < 0 && !(g_ai_opp->meter_flags & meter_flags::FinisherMode) && !(g_match_rules & match_rules::InRingOnly)) {
            ai_set_mode(ai_mode::LeaveRingThroughRopes);
            return;
        }
    }
    // No Mercy's ai_trait_flag2, inlined: the trait picked by the opponent's situation and perceived health is 2.
    s32 trait_flag2 = 0;
    if (g_ai_cur_block->sit_opp == 8) {
        if (g_ai_cur_block->opp_health >= 100)
            trait_flag2 = mem_s8(A_AI_TRAIT_30) == down_list::ListC;
        else if (mem_s8(A_AI_TRAIT_31) == down_list::ListC)
            trait_flag2 = 1;
    } else {
        s8 trait;
        if (g_ai_cur_block->opp_health >= 100)
            trait = mem_s8(A_AI_TRAIT_25);  // trait +25
        else
            trait = mem_s8(A_AI_TRAIT_26);  // trait +26
        if (trait == standing_list::Flying)
            trait_flag2 = 1;
    }
    if (!chance_check(g_ai_cur_block->skill))
        return;
    // The halvings below are srl of the sign-adjusted s16; only the low 16 bits are ever used, which match
    // the s16 division.
    switch ((s16)((u16)g_ai_cur_block->sit_opp - 8)) {  // jump table 0x8014FE18
    case 0:  // 8
        if (trait_flag2)
            dive_chance += 200;
        if (chance_check((s16)dive_chance) && ai_list_pick_floor_a(g_ai_self->slot))
            return;
        break;
    case 1: case 5:  // 9, 13
        if (trait_flag2)
            dive_chance += 300;
        if (chance_check((s16)dive_chance) && ai_list_pick_floor_b(g_ai_self->slot))
            return;
        break;
    case 2:  // 10
        dive_chance = 0;
        if ((f64)g_ai_cur_block->dist_p < 160.0) {
            if (chance_check(mem_s16(0x8014D39C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36)))) {  // trait +36
                ai_set_mode(ai_mode::RunAwayFromOpponent);  // run away (No Mercy's 44)
                return;
            }
        }
        go_out_chance = 0;
        break;
    case 3: case 4:  // 11, 12
        if (trait_flag2)
            dive_chance += 200;
        dive_chance = (s16)dive_chance / 2;
        go_out_chance = (s16)go_out_chance / 2;
        break;
    default:
        if (trait_flag2)
            dive_chance += 200;
        dive_chance = (s16)dive_chance / 2;
        break;
    }
    if (chance_check((s16)dive_chance) && ai_list_pick_floor_b(g_ai_self->slot))
        return;
    // Count-outs on: no going out once the count (0x8016ECC0, s8) is down to the trait +38 margin (s8 at
    // 0x8014D271 / 0x8014D27D, 2 bytes a level; No Mercy's A_AI_COUNTOUT_MARGIN_10 / _20).
    s8 countout_option = mem_s8(A_COUNTOUT_OPTION);
    if (countout_option == countout::Ten) {
        s32 margin = (s32)mem_s8(A_COUNTOUT_LEFT) - (s32)mem_s8(0x8014D271 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
        if (!(margin > 0))
            go_out_chance = 0;
    } else if (countout_option == countout::Twenty) {
        s32 margin = (s32)mem_s8(A_COUNTOUT_LEFT) - (s32)mem_s8(0x8014D27D + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
        if (!(margin > 0))
            go_out_chance = 0;
    }
    if (chance_check((s16)go_out_chance) && !(g_match_rules & match_rules::InRingOnly)) {
        // 25 (back into the ring) among the CPU's last 10 AI modes (0x8016ECD8 + 20 x slot).
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        s32 recent = 0;
        for (s32 i = 0; i < 10; i++) {
            if (mem_s16(history + 2u * (u32)i) == ai_mode::HeadForRing) {
                recent = 1;
                break;
            }
        }
        if (!recent) {
            ai_set_mode(ai_mode::LeaveRingThroughRopes);  // leave the ring
            return;
        }
    }
    if (chance_check(mem_s16(0x8014D3A4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) && !(g_ai_self->meter_flags & meter_flags::Special)) {
        if (chance_check(500) && ai_decide_ring_edge(2))
            return;
        ai_set_mode(ai_mode::Taunt);  // No Mercy's 49 (taunt)
        return;
    }
    ai_pick_mode_weighted(0x8014D370);
}

// N64 0x800FDB34: the CPU on the apron, its opponent in the ring.
// No Mercy: ai_decide_apron_vs_ring (0x800F356C). Differences:
// - the opening test is type 0x400 with rule 0x400 (no legal-man test, mode 25);
// - the carried-opponent check (30) comes before ai_tag_reach_check / ai_tag_reach and there is no ai_tag_extra;
// - the apron decider (ai_decide_apron_side) runs in type 0x200 without rule 0x40 for a CPU without
//   role_flags 0x08, and ends the decision only when it returns 1;
// - situations 2 / 6 / 10 take a skill roll for 4 (no targeting test, no 45% 33); 8 / 9 / 13 the trait +39
//   chance 0x8014D40C for 41; 11 / 12 within 160 the list 0x8014D3CC; 17 / 22 ai_decide_wait_or_engage;
// - the armed drop (27) needs rule 0x04 clear and 25 not among the last 5 modes; the beyond-200 taunt
//   checks 41 among the last 5;
// - the move-set bits differ: finisher mode reads attrs +0x38 (0xA000 pair, climb 0x2000, mode 59 for
//   0x8000), the normal roll attrs +0x34 (0x20020 pair, climb 0x20, 59 for 0x20000); situation 8 is No
//   Mercy's 15, situation 9's finisher case is mode 2 with attrs +0x38 0x1000;
// - in type 0x100 the last loop tests wrestler +0x02 != -1.
// Here:
// - Type 0x400 with rule 0x400: 25.
// - ai_focus_switch_check, ai_tag_help_check, situation 30 ai_decide_vs_carried, ai_tag_reach_check then
//   ai_tag_reach, the apron decider.
// - The trait level flag (No Mercy's ai_trait_flag2, inlined); the keenness by situation.
// - A skill roll, then the climb / mode 59 rolls (finisher-mode set first), legal man 25; else within 160
//   the trait +37 chance (0x8014D400) for list 0x8014D3CC (chance 10 x spirit) or 0x8014D3E0.
// - Back in: a skill roll, armed (trait +38 at 2 / 3), 50%, no rule 0x04, 25 not recent: 27. A legal man 25;
//   in type 0x100, anyone loaded with role_flags 0x02 and entrant_flags 0x02: 25.
void ai_decide_apron_vs_ring() {
    // 25 or 41 among the first five entries of the CPU's AI mode history (0x8016ECD8 + 20 x slot).
    auto mode_recent = [](s32 mode) -> s32 {
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 5; i++)
            if (mem_s16(history + 2u * (u32)i) == mode)
                return 1;
        return 0;
    };
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop)) {
        ai_set_mode(ai_mode::HeadForRing);  // into the ring (No Mercy's 33)
        return;
    }
    if (ai_focus_switch_check())
        return;
    if (ai_tag_help_check())
        return;
    if (g_ai_cur_block->sit_opp == 30 && ai_decide_vs_carried())  // being carried: No Mercy's 38
        return;
    if (ai_tag_reach_check() && ai_tag_reach())  // No Mercy's ai_tag_reach_check, ai_tag_reach
        return;
    if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) && !(g_ai_self->role_flags & role_flags::Legal) &&
        ai_decide_apron_side())  // No Mercy's ai_decide_apron_side
        return;
    // No Mercy's ai_trait_flag2, inlined.
    s32 trait_flag2 = 0;
    if (g_ai_cur_block->sit_opp == 8) {
        if (g_ai_cur_block->opp_health >= 100)
            trait_flag2 = mem_s8(A_AI_TRAIT_30) == down_list::ListC;
        else if (mem_s8(A_AI_TRAIT_31) == down_list::ListC)
            trait_flag2 = 1;
    } else {
        s8 trait;
        if (g_ai_cur_block->opp_health >= 100)
            trait = mem_s8(A_AI_TRAIT_25);  // trait +25
        else
            trait = mem_s8(A_AI_TRAIT_26);  // trait +26
        if (trait == standing_list::Flying)
            trait_flag2 = 1;
    }
    s32 keen = 0;
    switch ((s16)((u16)g_ai_cur_block->sit_opp - 2)) {  // jump table 0x8014FE50
    case 0: case 4: case 8:  // 2, 6, 10
        if (chance_check(g_ai_cur_block->skill)) {
            ai_set_mode(ai_mode::ShortBlockHold);  // hold R (No Mercy's 7)
            return;
        }
        break;
    case 6: case 7: case 11:  // 8, 9, 13
        keen = trait_flag2 ? 800 : 300;
        if (chance_check(g_ai_cur_block->skill) && !(g_ai_cur_block->opp_down < 61) &&
            chance_check(mem_s16(0x8014D40C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) &&
            !(g_ai_self->meter_flags & meter_flags::FinisherMode)) {
            ai_set_mode(ai_mode::Taunt);  // No Mercy's 49 (taunt)
            return;
        }
        break;
    case 9: case 10:  // 11, 12
        if (chance_check(g_ai_cur_block->skill) && (f64)g_ai_cur_block->dist_p < 160.0) {
            ai_pick_mode_weighted(0x8014D3CC);
            return;
        }
        break;
    case 15: case 20:  // 17, 22
        ai_decide_wait_or_engage();
        return;
    default:
        if ((u32)(mem_u8(A_AI_TRAIT_38) - 2) < 2 && chance_check(200) && !(g_match_rules & match_rules::InRingOnly) && !mode_recent(ai_mode::HeadForRing)) {
            ai_set_mode(ai_mode::DropOffApron);  // round the floor (No Mercy's 35)
            return;
        }
        if (200.0 < (f64)g_ai_cur_block->dist_p) {
            if (chance_check(mem_s16(0x8014D40C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) && !mode_recent(ai_mode::Taunt)) {
                ai_set_mode(ai_mode::Taunt);
                return;
            }
            keen = trait_flag2 ? 600 : 300;
        } else {
            keen = trait_flag2 ? 400 : 200;
        }
        break;
    }
    if (chance_check(g_ai_cur_block->skill)) {
        if (g_ai_cur_block->sit_opp == 8) {
            if (g_ai_self->meter_flags & meter_flags::FinisherMode) {  // finisher mode
                if (chance_check(keen)) {
                    u32 move_set = mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b));
                    if ((move_set & 0xA000) == 0xA000) {
                        if (!chance_check(500)) {
                            ai_set_mode(ai_mode::ApronToRingMove);  // No Mercy's 67
                            return;
                        }
                        if (ai_try_corner_climb())
                            return;
                    } else {
                        if ((move_set & 0x2000) && ai_try_corner_climb())
                            return;
                        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x8000) {
                            ai_set_mode(ai_mode::ApronToRingMove);
                            return;
                        }
                    }
                }
                if (g_ai_self->role_flags & role_flags::Legal) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
            if (chance_check(g_ai_cur_block->skill) && chance_check(keen)) {
                u32 move_set = mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a));
                if ((move_set & 0x20020) == 0x20020) {
                    if (!chance_check(500)) {
                        ai_set_mode(ai_mode::ApronToRingMove);
                        return;
                    }
                    if (ai_try_corner_climb())
                        return;
                } else {
                    if ((move_set & 0x20) && ai_try_corner_climb())
                        return;
                    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x20000) {
                        ai_set_mode(ai_mode::ApronToRingMove);
                        return;
                    }
                }
            }
            if (g_ai_self->role_flags & role_flags::Legal) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
        } else {
            if (g_ai_self->meter_flags & meter_flags::FinisherMode) {  // finisher mode
                if (chance_check(keen)) {
                    u32 move_set = mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b));
                    if ((move_set & 0xA000) == 0xA000) {
                        if (!chance_check(500)) {
                            ai_set_mode(ai_mode::ApronToRingMove);
                            return;
                        }
                        if (ai_try_corner_climb())
                            return;
                    } else {
                        if ((move_set & 0x2000) && ai_try_corner_climb())
                            return;
                        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x8000) {
                            ai_set_mode(ai_mode::ApronToRingMove);
                            return;
                        }
                    }
                }
                if (g_ai_cur_block->sit_opp == 9) {
                    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1000) {
                        ai_set_mode(ai_mode::GrappleApproach);  // mode 2, as in No Mercy
                        return;
                    }
                } else if (g_ai_self->role_flags & role_flags::Legal) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
            if (chance_check(g_ai_cur_block->skill) && chance_check(keen)) {
                u32 move_set = mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a));
                if ((move_set & 0x20020) == 0x20020) {
                    if (!chance_check(500)) {
                        ai_set_mode(ai_mode::ApronToRingMove);
                        return;
                    }
                    if (ai_try_corner_climb())
                        return;
                } else {
                    if ((move_set & 0x20) && ai_try_corner_climb())
                        return;
                    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x20000) {
                        ai_set_mode(ai_mode::ApronToRingMove);
                        return;
                    }
                }
            }
            // The trait +37 chance (u16 table, read as s16; the original loads it before the distance test).
            s16 near_chance = (s16)mem_u16(0x8014D400 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
            if ((f64)g_ai_cur_block->dist_p < 160.0 && chance_check(near_chance)) {
                if (chance_check((s16)(g_ai_cur_block->spirit * 10)))
                    ai_pick_mode_weighted(0x8014D3CC);
                else
                    ai_pick_mode_weighted(0x8014D3E0);
                return;
            }
        }
    }
    // Back into the ring.
    if (chance_check(g_ai_cur_block->skill) && (u32)(mem_u8(A_AI_TRAIT_38) - 2) < 2 && chance_check(500) &&
        !(g_match_rules & match_rules::InRingOnly) && !mode_recent(ai_mode::HeadForRing)) {
        ai_set_mode(ai_mode::DropOffApron);
        return;
    }
    if (g_ai_self->role_flags & role_flags::Legal)
        ai_set_mode(ai_mode::HeadForRing);  // no return: the loop below may set it again
    if (g_match_type & match_type::Singles) {
        for (s8 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            // +0x02: -1 for an empty slot (No Mercy's roster_id).
            if (other->roster_id != -1 && (other->role_flags & role_flags::RunIn) && (other->entrant_flags & entrant_flags::FreshRunIn)) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
        }
    }
}

// N64 0x80100EFC: with the opponent in a hold, a move by the hold or by the opponent's place (1 when it acted).
// - With it in a hold (+0x58 0x03, either side) and it or the third wrestler (the first loaded one that is neither
//   the CPU nor the opponent) below 64 health, in the where-classes 0x10 (or 0x1000 under rule 0x100): at an
//   opponent held 0x02, not carried (0x8B / 0x8D), C-right; at one holding (0x01), within 130 mode 3 else 60;
//   else 1.
// - Otherwise by the opponent's place: in the ring 25 (26 from the floor), on the floor under rule 0x100 27.
// No Mercy: ai_tag_extra (0x800F5E5C). Differences:
// - there is no ai_tag_position call: the where-class picks between the hold branch and the ring / floor
//   branch;
// - the hold bits are a byte at +0x58 (No Mercy's action_flags 0xC0);
// - an opponent holding (0x01) gives 3 / 60 by the distance (130) instead of 6 / 68 (170);
// - with no third wrestler the index is 4 (No Mercy's 0).
// Here:
// - The opponent in no hold (+0x58 0x03 clear): 0.
// - The third wrestler: +0x02 != -1, neither the CPU's slot nor the opponent's.
// - The opponent at 64+ health and the third too: 0.
// - Where 0x10, or rule 0x100 with where 0x1000: by the hold bits (above).
// - Else the opponent in the ring (+0x40 0x08): 25, or 26 when the CPU is on the floor (+0x40 0x20); on the
//   floor (0x20) under rule 0x100: 27; else 0.
s8 ai_tag_extra() {
    Wrestler *o = g_ai_opp;
    if (!(o->hold_flags & hold_flags::InHold))  // +0x58: the hold bits (No Mercy's action_flags 0xC0)
        return 0;
    Wrestler *self = g_ai_self;
    s8 third = 0;
    for (; third < 4; third++) {
        Wrestler *other = &g_wrestlers[third];
        if (other->roster_id == -1)  // +0x02: -1 for an empty slot (No Mercy's roster_id)
            continue;
        if (other->slot == self->slot)
            continue;
        if (other->slot != o->slot)
            break;
    }
    o = g_ai_opp;
    if (!(o->health < 64)) {
        if ((u32)third >= 4)
            WM_UNDECOMPILED("no third wrestler: index 4 (the original does not check)");
        if (!(g_wrestlers[third].health < 64))
            return 0;
    }
    u16 where = g_ai_cur_block->flags;
    if ((where & ai_flags::BothInRing) || ((g_match_rules & match_rules::FallsCountAnywhere) && (where & ai_flags::BothOnFloor))) {
        u8 hold = o->hold_flags;
        if (hold & hold_flags::Held) {
            if (o->state == state::RearHoldDefender || o->state == state::CarryDefender)  // carried_escape, carried
                return 0;
            ai_press_focus_switch();
            return 1;
        }
        if (!(hold & hold_flags::Holding))
            return 1;
        if ((f64)g_ai_cur_block->dist < 130.0)
            ai_set_mode(ai_mode::Strike);  // strike (No Mercy's 6)
        else
            ai_set_mode(ai_mode::RunInDirection);  // run (No Mercy's 68)
        return 1;
    }
    u16 location = g_ai_opp->place_action_flags;
    s16 mode;
    if (location & place_action_flags::InRing) {  // in the ring
        mode = (g_ai_self->place_action_flags & place_action_flags::OnFloor) ? ai_mode::HeadForRingAlternate : ai_mode::HeadForRing;
    } else {
        if (!(location & place_action_flags::OnFloor))  // not on the floor
            return 0;
        if (!(g_match_rules & match_rules::FallsCountAnywhere))
            return 0;
        mode = ai_mode::DropOffApron;
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x80102148: presses C-right (AI block +0x08 = 1, the focus switch) when the CPU can: standing (0x01),
// perched on the corner (0x0A with +0x5C equal to 2) or getting up (0x52) at step 2.
// No Mercy: ai_press_focus_switch (0x800F559C). The perch test is act_flags == 2 (No Mercy tests the bit),
// the get-up state is 0x52. The return register is left as the compares set it; no caller reads it.
void ai_press_focus_switch() {
    Wrestler *self = g_ai_self;
    s16 state_id = self->state;
    if (state_id == state::TurnbucklePerch) {  // turnbuckle perch
        if (self->act_flags != act_flags::Perched)
            return;
    } else if (state_id < 11) {
        if (state_id != state::Standing)  // stand
            return;
    } else {
        if (state_id != state::GetUp)  // 0x52: get up
            return;
        if (self->state_step != 2)
            return;
    }
    g_ai_cur_block->pressed = btn::CRight;
}

// N64 0x801021B8: mode 81 (line up on a lying opponent) when the CPU can; 1 when set.
// - Needs the where-class 0x10 and a line-up (ai_line_up), and the move-set bit attrs +0x34 0x80000.
// - Then against situation 13 (state 0x34 steps 4-6) after a skill roll, or an opponent down longer than
//   the trait +37 time (0x8014D5F8).
// No Mercy: ai_try_line_up_on_lying_opponent (0x800F66B8). Where-class bit 0x10 (No Mercy 0x01), situation 13
// (No Mercy 19), the move-set word attrs +0x34 (No Mercy +0x38), mode 81 (No Mercy 89).
s8 ai_try_line_up_on_lying_opponent() {
    if (!(g_ai_cur_block->flags & ai_flags::BothInRing))
        return 0;
    if (!ai_line_up(0))
        return 0;
    if (g_ai_cur_block->sit_opp == 13 && chance_check(g_ai_cur_block->skill) &&
        (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000)) {
        ai_set_mode(ai_mode::LineUpOnLyingOpponent);
        return 1;
    }
    // trait +37 (0x8016F0B2): the time table 0x8014D5F8.
    if (!(mem_s16(0x8014D5F8 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)) < g_ai_cur_block->opp_down))
        return 0;
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000))
        return 0;
    ai_set_mode(ai_mode::LineUpOnLyingOpponent);
    return 1;
}

// N64 0x80103F80: 1 when the CPU can line up with the opponent against a ring side (mode 81):
// - the side behind the CPU, away from the opponent ((dir8 / 2) ^ 2), is more than 60 + 7 x walk_speed away;
// - from the CPU's spot on that side's edge (x or z at +-230) the opponent lies within 227 of the side's
//   angle (0x8014E600) and within the slot's list reach (0x8016EB48 + 120 x slot) + 50.
// - out (an N64 address, when not 0) gets the side (s16) and the frames to walk there (s8 at +2).
// No Mercy: ai_line_up (0x800F8594). Differences:
// - walk_speed is called with no speeds and mode 2;
// - the reach is the f32 at 0x8016EB48 + 120 x slot (No Mercy's list block +0x68);
// - out is an RDRAM record (s16 side, s8 frames).
s8 ai_line_up(u32 out) {
    f32 speed = walk_speed(g_ai_self, nullptr, 2);
    f32 min_dist = (f32)((f64)(speed * 7.0f) + 60.0);
    // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
    s32 side_raw = ((s16)dir8_to(&self_point, &opp_point) / 2) ^ 2;
    s8 side = (s8)side_raw;
    f32 dist = ai_side_distance(side, A_AI_SELF_POINT);
    if (!(min_dist < dist))
        return 0;
    // ? The original leaves the stack record unwritten where a case does not set it (y always; x / z for a
    // side outside 0-3, which dir8_to's 0-7 cannot give); vec_xz_offset reads x and z only.
    Vec3 edge = {0.0f, 0.0f, 0.0f};
    switch (side) {
    case ring_side::Far:
        edge.x = mem_f32(A_AI_SELF_POINT);
        edge.z = 230.0f;
        break;
    case ring_side::Right:
        edge.x = 230.0f;
        edge.z = mem_f32(A_AI_SELF_POINT + 8);
        break;
    case ring_side::Near:
        edge.x = mem_f32(A_AI_SELF_POINT);
        edge.z = -230.0f;
        break;
    case ring_side::Left:
        edge.x = -230.0f;
        edge.z = mem_f32(A_AI_SELF_POINT + 8);
        break;
    default:
        break;
    }
    f32 xz_offset[4];  // sp+32: dx, distance, dz, then the angle as an s32
    f32 edge_dist = vec_xz_offset(&edge, &opp_point, xz_offset);
    s32 angle;
    std::memcpy(&angle, &xz_offset[3], 4);  // lw sp+44
    s8 side_index = (s8)side_raw;
    // 0x8014E600: the sides' angles (No Mercy's A_SIDE_IN_ANGLES).
    if (!(abs_i(angle_diff(angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)side_index))) < 227))
        return 0;
    // 0x8016EB48 + 120 x slot: the reach of the slot's list block (No Mercy's list block +0x68).
    f32 reach = mem_f32(A_AI_MOVE_REACH_13 + 120u * (u32)(s32)g_ai_self->slot);
    if (!((f64)edge_dist < (f64)reach + 50.0))
        return 0;
    if (out == 0)
        return 1;
    f64 frames = ((f64)dist - 60.0) / (f64)speed;
    mem_w16(out, (u16)(s16)side_index);
    mem_w8(out + 2, (u8)(s32)frames);
    return 1;
}

// N64 0x8010440C: against a downed opponent: the finisher check, a taunt chance on an opponent staying
// down, a trait +37 chance at an opponent in state 49, the finish plan, a finisher-mode chance for mode 85,
// then SPECIAL (42) or the move list.
// No Mercy: ai_decide_vs_opponent_down (0x800F89D0). Differences:
// - the finisher check runs on misc_flags 0x04 alone (no match-type test);
// - "staying down" is opp_down 71+ (No Mercy 61+);
// - the taunt is 108 at 15% (match type 0x20100, in the ring 0x10) else 41;
// - the state-49 chance (0x8014D8B0 by the byte at 0x8016F0B2) gives 47 and is tried with no match-type test;
// - new: in finisher mode without +0x5B 0x04, with attrs +0x38 0x0C and the slot's finisher (0x8016ECCA) not
//   0x47 / 0x52, both healths under 30, a 2.5% roll for mode 85.
// Here:
// - With misc_flags 0x04: ai_finisher_check; done when it acted.
// - Not in finisher mode (meter_flags 0x04), the opponent down 71+ or in state 49: the trait +39 chance
//   (0x8014D8BC; halved with the slot's byte at 0x8016EEE8) for 108 (match type 0x20100, in the ring,
//   15%) or 41.
// - Unless that was skipped for neither condition: the opponent in state 49, not in finisher mode: the
//   chance at 0x8014D8B0 by the byte at 0x8016F0B2 for 47.
// - In the ring (+0x64 0x10) with the 0x8016EEE8 byte: ai_decide_finisher; done when it acted.
// - +0x64 0x1010, finisher mode, no +0x5B 0x04, attrs +0x38 0x0C, finisher not 0x47 / 0x52, own and
//   opponent's perceived health under 30: 2.5% for 85.
// - SPECIAL (meter_flags 0x02): 42; else ai_decide_move_list.
void ai_decide_vs_opponent_down() {
    Wrestler *self = g_ai_self;
    if ((self->misc_flags & misc_flags::GrappleFinisher) && (s8)ai_finisher_check())
        return;
    self = g_ai_self;
    bool skip_state49 = false;
    if (!(self->meter_flags & meter_flags::FinisherMode)) {  // not in finisher mode
        if (g_ai_cur_block->opp_down >= 71 || g_ai_opp->state == state::TechnicalKnockoutStagger) {  // 49: state_31_technical_knockout_stagger
            // ? the slot's byte at 0x8016EEE8: No Mercy's A_AI_FINISH_PLAN (the weak-opponent plan)
            s8 plan = mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot);
            s16 chance = mem_s16(0x8014D8BC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39));  // by trait +39
            if (plan != 0)
                chance = (s16)(chance / 2);
            if ((s8)chance_check(chance)) {
                if ((g_match_type & (match_type::Singles | match_type::Cage)) && (g_ai_cur_block->flags & ai_flags::BothInRing) && (s8)chance_check(150))
                    ai_set_mode(ai_mode::SpecialMove);  // ai_mode_108_special_move
                else
                    ai_set_mode(ai_mode::Taunt);  // ai_mode_41_taunt (the taunt; No Mercy's 49)
                return;
            }
        } else {
            skip_state49 = true;
        }
    }
    if (!skip_state49 && g_ai_opp->state == state::TechnicalKnockoutStagger && !(g_ai_self->meter_flags & meter_flags::FinisherMode) &&
        (s8)chance_check(mem_s16(0x8014D8B0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // by trait +37
        ai_set_mode(ai_mode::LongWait);  // ai_mode_47_wait_long
        return;
    }
    if ((g_ai_cur_block->flags & ai_flags::BothInRing) && mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) != 0 && (s8)ai_decide_finisher())
        return;
    AiBlock *block = g_ai_cur_block;
    self = g_ai_self;
    if ((block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor)) && (self->meter_flags & meter_flags::FinisherMode) && !(self->bonus_flags & bonus_flags::FinisherTauntUsed) &&
        (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC)) {
        // ? the slot's s16 at 0x8016ECCA (ai_finisher_class reads it as the finisher move)
        s16 finisher = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot);
        if (finisher != 0x47 && finisher != 0x52 && block->health < 30 && block->opp_health < 30 && (s8)chance_check(25)) {
            ai_set_mode(ai_mode::FinisherStickUpThenGrapple);  // ai_mode_85_finisher_taunt
            return;
        }
    }
    if (g_ai_self->meter_flags & meter_flags::Special)  // SPECIAL
        // g_ai_modes[42] = 0x80112A64, the ai_mode_41_taunt handler (No Mercy's 50)
        ai_set_mode(ai_mode::TauntForFinisherMode);
    else
        ai_decide_move_list();
}

// N64 0x8010573C: the slot's third CPU list (count the byte at 0x80166E75 + 14 x slot, entries
// A_AI_LIST_C + 16 x slot: 261, 269, 270, 274), not at an opponent on the floor; 1 when it acted.
// No Mercy: ai_list_pick_c (0x800F9A70). Differences:
// - the favourite / rest arrays are s16; the count is a byte;
// - 269 / 270 / 274 are three functions of their own (ai_try_ground_move_269, ai_try_ground_move_270,
//   ai_try_ground_move_274; No Mercy's ai_try_ground_move(1 / 0 / 2));
// - the floor test is place_action_flags 0x20.
// Here:
// - A favourite at 50% (an unknown one falls through to the rest), else another entry.
// - 261 the corner climb, 269 ai_try_ground_move_269, 270 ai_try_ground_move_270, 274 ai_try_ground_move_274.
s32 ai_list_pick_c(s32 slot) {
    s8 slot_index = (s8)slot;
    u8 count = mem_u8(0x80166E75 + 14u * (u32)(s32)slot_index);  // low byte of the list's count (ai_lists_init)
    if (g_ai_opp->place_action_flags & place_action_flags::OnFloor)  // opponent on the floor
        return 0;
    if ((s8)count == 0)
        return 0;
    s16 fav[4];
    s16 rest[4];
    s32 fav_count = ai_list_filter((s8)count, fav, rest, A_AI_LIST_C + 16u * (u32)(s32)slot_index);
    s32 rest_count = (s32)count - fav_count;
    s8 favs = (s8)fav_count;
    if (favs != 0 && (s8)chance_check(500)) {
        s16 move = fav[(s8)WM_REM((s16)rand_pool_next(), favs)];
        s8 acted;
        switch (move) {
        case 261: acted = (s8)ai_try_corner_climb(); break;
        case 269: acted = (s8)ai_try_ground_move_269(); break;
        case 270: acted = (s8)ai_try_ground_move_270(); break;
        case 274: acted = (s8)ai_try_ground_move_274(); break;
        default: acted = 0; break;  // not a move of this list: on to the rest
        }
        if (acted != 0)
            return 1;
    }
    s8 rests = (s8)rest_count;
    if (rests <= 0)
        return 0;
    s16 move = rest[(s8)WM_REM((s16)rand_pool_next(), rests)];
    s8 acted;
    switch (move) {
    case 261: acted = (s8)ai_try_corner_climb(); break;
    case 269: acted = (s8)ai_try_ground_move_269(); break;
    case 270: acted = (s8)ai_try_ground_move_270(); break;
    case 274: acted = (s8)ai_try_ground_move_274(); break;
    default: return 0;
    }
    return acted != 0 ? 1 : 0;
}

// N64 0x8010599C: the pick-up try: unless a third party is busy (ai_third_party_active), mode 6 with the move-set
// bit trait MountOnDowned, else mode 13; 1 when it set a mode.
// No Mercy: ai_mode_38_evade_unless_special (0x80103A5C). Not the same function: this is No Mercy's
// ai_try_pick_up (0x800F9C6C), which sets mode 19 alone; here the mode is 6 or 13 by trait MountOnDowned.
s32 ai_try_pick_up() {
    if ((s8)ai_third_party_active())  // a third wrestler is busy with the opponent
        return 0;
    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::MountOnDowned)
        ai_set_mode(ai_mode::GoPinInsteadOfPickUp);  // g_ai_modes[6] = 0x8010C190, the ai_mode_5_go_pin handler
    else
        ai_set_mode(ai_mode::WalkToDownedOpponentAndPickUp);  // ai_mode_13_pick_up
    return 1;
}

// N64 0x80105B08: mode 57 (run to the corner and climb); 1 when it set it.
// No Mercy: ai_try_corner_climb (0x800F6524). Much shorter:
// - no from-the-floor test (No Mercy sets mode 0);
// - no legal-man test on the count-out (the opponent on the floor, place_action_flags 0x20, with the count-out option
//   on and the count at 0x8016ECC0 under 4);
// - the z limit is 528 (No Mercy 530);
// - the tag test is match type 0x200 with the partner in states 69, 71, 73, 75, 77;
// - there is no distance-to-corner test;
// - the down time is 31+ frames else a 20% roll (No Mercy 61+ / 10%).
// Here:
// - The opponent on the floor late in a count-out (under 4): 0.
// - The opponent's point beyond z 528: 0.
// - Tag (match type 0x200): the partner in state 69, 71, 73, 75 or 77: 0.
// - Opponent down 31+ frames, else a 20% roll: mode 57, 1.
s8 ai_try_corner_climb() {
    if ((g_ai_opp->place_action_flags & place_action_flags::OnFloor) && mem_s8(A_COUNTOUT_OPTION) != countout::Off &&
        mem_s8(A_COUNTOUT_LEFT) < 4)  // 0x8016ECC0: the count-out count (No Mercy's A_COUNTOUT_LEFT)
        return 0;
    if (528.0 < (f64)mem_f32(A_AI_OPP_POINT + 8))
        return 0;
    if (g_match_type & match_type::Tag) {
        // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
        const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
        s16 state_offset = (s16)((u16)partner->state - state::CoverFromStanding);
        if ((u32)(s32)state_offset < 9 && !(state_offset & 1))  // jump table: states 69, 71, 73, 75, 77
            return 0;
    }
    if (g_ai_cur_block->opp_down < 31 && !(s8)chance_check(200))
        return 0;
    ai_set_mode(ai_mode::RunToCornerAndClimb);  // ai_mode_57_run_to_corner_and_climb
    return 1;
}

// N64 0x80105D78: against a lying or dazed opponent: the finish plan, a finisher-mode chance for mode 85,
// SPECIAL (42), a taunt chance on an opponent staying down, then walk up or ai_decide_vs_lying_b.
// No Mercy: ai_decide_vs_lying (0x800F9E40). Differences:
// - in the ring is +0x64 0x10;
// - new: the finisher-mode 2.5% roll for 85 (as in ai_decide_vs_opponent_down);
// - staying down is 101+ (No Mercy 81+); the chance table is 0x8014D8E4;
// - the taunt is 108 at 15% (match type 0x20100, in the ring) else 41;
// - lying is 13 and the walk-up mode 40.
// Here:
// - In the ring with the slot's 0x8016EEE8 byte: ai_decide_vs_lying_c; done when it acted.
// - +0x64 0x1010, finisher mode, no +0x5B 0x04, attrs +0x38 0x0C, finisher not 0x47 / 0x52, both
//   perceived healths under 30: 2.5% for 85.
// - SPECIAL: 42.
// - Not in finisher mode, opponent down 101+: the trait +39 chance (0x8014D8E4) for 108 / 41.
// - Situation 13 (state 0x34 steps 4-6) beyond 130: walk up (40); else ai_decide_vs_lying_b.
void ai_decide_vs_lying() {
    if ((g_ai_cur_block->flags & ai_flags::BothInRing) && mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) != 0 && (s8)ai_decide_vs_lying_c())
        return;
    AiBlock *block = g_ai_cur_block;
    Wrestler *self = g_ai_self;
    if ((block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor)) && (self->meter_flags & meter_flags::FinisherMode) && !(self->bonus_flags & bonus_flags::FinisherTauntUsed) &&
        (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC)) {
        // ? the slot's s16 at 0x8016ECCA (ai_finisher_class reads it as the finisher move)
        s16 finisher = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot);
        if (finisher != 0x47 && finisher != 0x52 && block->health < 30 && block->opp_health < 30 && (s8)chance_check(25)) {
            ai_set_mode(ai_mode::FinisherStickUpThenGrapple);  // ai_mode_85_finisher_taunt
            return;
        }
    }
    u8 self_meter_flags = g_ai_self->meter_flags;
    if (self_meter_flags & meter_flags::Special) {  // SPECIAL
        // g_ai_modes[42] = 0x80112A64, the ai_mode_41_taunt handler (No Mercy's 50)
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    if (!(self_meter_flags & meter_flags::FinisherMode) && g_ai_cur_block->opp_down >= 101 &&
        (s8)chance_check(mem_s16(0x8014D8E4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
        if ((g_match_type & (match_type::Singles | match_type::Cage)) && (g_ai_cur_block->flags & ai_flags::BothInRing) && (s8)chance_check(150))
            ai_set_mode(ai_mode::SpecialMove);  // ai_mode_108_special_move
        else
            ai_set_mode(ai_mode::Taunt);  // ai_mode_41_taunt (the taunt; No Mercy's 49)
        return;
    }
    block = g_ai_cur_block;
    if (block->sit_opp == 13 && 130.0 < (f64)block->dist)  // lying, beyond 130
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // ai_mode_40_approach_downed
    else
        ai_decide_vs_lying_b();
}

// N64 0x80106978: the slot's fourth CPU list (count the byte at 0x80166E77 + 14 x slot, entries 0x8016EE30
// + 12 x slot: 256, 273, 278), not at an opponent on the floor; 1 when it acted.
// No Mercy: ai_list_pick_d (0x800FA920). The favourite / rest arrays are s16; the count is a byte; the floor
// test is place_action_flags 0x20.
// - A favourite at 50% (an unknown one falls through to the rest), else another entry.
// - 256 the corner climb, 273 ai_try_run_at_dazed_opponent, 278 ai_try_line_up_on_lying_opponent.
s32 ai_list_pick_d(s32 slot) {
    s8 slot_index = (s8)slot;
    u8 count = mem_u8(0x80166E77 + 14u * (u32)(s32)slot_index);  // low byte of the list's count (ai_lists_init)
    if (g_ai_opp->place_action_flags & place_action_flags::OnFloor)  // opponent on the floor
        return 0;
    if ((s8)count == 0)
        return 0;
    s16 fav[4];
    s16 rest[4];
    // No Mercy's A_AI_LIST_D
    s32 fav_count = ai_list_filter((s8)count, fav, rest, A_AI_LIST_D + 12u * (u32)(s32)slot_index);
    s32 rest_count = (s32)count - fav_count;
    s8 favs = (s8)fav_count;
    if (favs != 0 && (s8)chance_check(500)) {
        s16 move = fav[(s8)WM_REM((s16)rand_pool_next(), favs)];
        s8 acted;
        switch (move) {
        case 256: acted = (s8)ai_try_corner_climb(); break;
        case 273: acted = (s8)ai_try_run_at_dazed_opponent(); break;
        case 278: acted = (s8)ai_try_line_up_on_lying_opponent(); break;
        default: acted = 0; break;  // not a move of this list: on to the rest
        }
        if (acted != 0)
            return 1;
    }
    s8 rests = (s8)rest_count;
    if (rests <= 0)
        return 0;
    s16 move = rest[(s8)WM_REM((s16)rand_pool_next(), rests)];
    s8 acted;
    switch (move) {
    case 256: acted = (s8)ai_try_corner_climb(); break;
    case 273: acted = (s8)ai_try_run_at_dazed_opponent(); break;
    case 278: acted = (s8)ai_try_line_up_on_lying_opponent(); break;
    default: return 0;
    }
    return acted != 0 ? 1 : 0;
}

// N64 0x80106BB0: mode 59 against a dazed opponent (situation 9) down 11+ frames in the ring (+0x64 0x10),
// with the move-set bit attrs +0x34 0x20000 (or in finisher mode +0x38 0x8000); 1 when set.
// No Mercy: ai_try_run_at_dazed_opponent (0x800FAB0C). In the ring only (+0x64 0x10; No Mercy where 0x09),
// down 11+ (No Mercy 31+); the finisher-mode bit is a 32-bit test of +0x38 0x8000 (No Mercy a u16 read
// of +0x3C).
s32 ai_try_run_at_dazed_opponent() {
    AiBlock *block = g_ai_cur_block;
    if (!(block->flags & ai_flags::BothInRing))
        return 0;
    if (block->sit_opp != 9 || block->opp_down < 11)
        return 0;
    const Wrestler *self = g_ai_self;
    if (!((self->meter_flags & meter_flags::FinisherMode) &&(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x8000)) &&
        !(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x20000))
        return 0;
    ai_set_mode(ai_mode::ApronToRingMove);  // ai_mode_59_apron_to_ring_move
    return 1;
}

// N64 0x801070F0: splits a slot's move list (count entries of s16 move, u8 favourite at +2) into the favourites
// (0x01, into fav) and the rest (into rest); returns how many are favourites.
// No Mercy: ai_list_filter (0x800FAFDC). The out arrays are s16; the count, the counter and the result are
// bytes.
s32 ai_list_filter(s32 count, s16 *fav, s16 *rest, u32 list) {
    s8 n = (s8)count;
    s32 favs = 0;
    for (s8 i = 0; i < n; i++) {
        u32 entry = list + (u32)((s32)i * 4);
        if (mem_u8(entry + 2) & 1) {
            favs++;
            *fav++ = (s16)mem_u16(entry);
        } else {
            *rest++ = (s16)mem_u16(entry);
        }
    }
    return (s8)favs;
}

// N64 0x80107558: the slot's finisher (s16 at 0x8016ECCA) to a class of 24, and the class's word
// (0x8014D900) to its AI block +0x66 (0 for an unknown move).
// No Mercy: ai_finisher_class (0x800FB35C).
// - The finisher is an s16 at 0x8016ECCA.
// - The move sets differ (70-72, 81-83, 86 / 94, 90 / 98, 102, 129, 139, 200 / 202 at 17, 205 at 18,
//   256 / 257 at 19 / 20, 273 22, 275 23, 278 21).
// - 24 classes (No Mercy 26); the table is 0x8014D900; the block's field is +0x66.
void ai_finisher_class(s32 slot) {
    s8 slot_index = (s8)slot;
    s8 style_class = -1;
    switch ((s16)(mem_u16(A_AI_FINISHER_B + 2u * (u32)(s32)slot_index) - 5)) {  // jump table on move - 5, 0-273
    case 5 - 5: case 10 - 5: case 15 - 5: case 20 - 5: style_class = 0; break;
    case 25 - 5: case 30 - 5: case 35 - 5: case 40 - 5: case 45 - 5: case 50 - 5: case 55 - 5: case 60 - 5: case 65 - 5:
        style_class = 1; break;
    case 70 - 5: case 71 - 5: case 72 - 5: style_class = 2; break;
    case 73 - 5: case 74 - 5: case 75 - 5: case 76 - 5: style_class = 3; break;
    case 77 - 5: case 78 - 5: case 79 - 5: case 80 - 5: style_class = 4; break;
    case 81 - 5: case 82 - 5: case 83 - 5: style_class = 5; break;
    case 86 - 5: case 94 - 5: style_class = 6; break;
    case 90 - 5: case 98 - 5: style_class = 7; break;
    case 102 - 5: style_class = 8; break;
    case 108 - 5: case 113 - 5: style_class = 9; break;
    case 118 - 5: case 123 - 5: style_class = 10; break;
    case 128 - 5: case 129 - 5: style_class = 11; break;
    case 130 - 5: case 132 - 5: style_class = 12; break;
    case 134 - 5: case 136 - 5: style_class = 13; break;
    case 138 - 5: case 139 - 5: style_class = 14; break;
    case 186 - 5: case 188 - 5: case 190 - 5: style_class = 15; break;
    case 192 - 5: case 194 - 5: case 196 - 5: case 198 - 5: style_class = 16; break;
    case 200 - 5: case 202 - 5: style_class = 17; break;
    case 205 - 5: style_class = 18; break;
    case 256 - 5: style_class = 19; break;
    case 257 - 5: style_class = 20; break;
    case 273 - 5: style_class = 22; break;
    case 275 - 5: style_class = 23; break;
    case 278 - 5: style_class = 21; break;
    default: break;
    }
    if ((u32)(s32)slot_index >= 4)
        WM_UNDECOMPILED("ai_finisher_class: slot out of range (the original does not check)");
    if (style_class == -1)
        g_ai_blocks[slot_index].target_bits = 0;
    else
        g_ai_blocks[slot_index].target_bits = mem_u16(0x8014D900 + 2u * (u32)(s32)style_class);
}

// N64 0x8010AB14: sets the CPU's mode: step and sub-step 0, +0x64 bits 0x03 cleared, the opponent's state
// noted (+0x2E).
// No Mercy: ai_set_mode (0x800FCEB4). The fields are halfwords; the mode flags are the low bits of +0x64
// (flags, shared with the where-class) and bit 0x01 is not set afterwards (No Mercy sets it).
void ai_set_mode(s16 mode) {
    AiBlock *block = g_ai_cur_block;
    block->mode = mode;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)(u16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x8010B434: mode 0: the choice every frame until a mode is set.
// No Mercy: ai_mode_0_think (0x800FD970). No difference found.
void ai_mode_0_think() { ai_choose_mode(); }

// N64 0x8010B450: mode 1, the grapple attempt: A, then once standing again (or settling) within 160 a skill
// roll against a striker (situation 6) goes to mode 38, against a grappler (10) 75% to mode 14 (the L
// counter) else 35; anything else mode 0; while its own grapple attempt (state 0x53) runs it waits.
// No Mercy: ai_mode_3_run_in_and_counter (0x800FDCD8). Not the same function.
// No Mercy: ai_mode_1_engage (0x800FD98C). Against that:
// - its own state is read (1 stand / 0x33 settle go on, 0x53 waits) instead of its situation;
// - the opponent's situations are 6 / 10 (No Mercy's 8 / 11); the modes are 38 / 14 / 35;
// - modes are set inline.
// - Step 0: A, step 1.
// - Step 1: state 0x53 waits; states 1 / 0x33 within 160 and a skill roll: situation 6 mode 38, 10 a 75%
//   roll mode 14 else 35; anything else mode 0.
void ai_mode_1_engage() {
    // Entering a mode, as the original writes it each time: mode, step 0, sub-step 0, the opponent's state,
    // where-class bits 0x03 cleared.
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::A;  // 0x8000
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::GrappleAttempt)  // 0x53 grapple attempt: wait
        return;
    if (self_state == state::SettleAfterAnimation || self_state == state::Standing) {  // 0x33 settle, 1 stand
        // dist_p < 160.0 (f64 at 0x80150D58)
        if ((f64)g_ai_cur_block->dist_p < 160.0 && (u8)chance_check(g_ai_cur_block->skill)) {
            s16 opp_situation = g_ai_cur_block->sit_opp;
            if (opp_situation == 6) {
                set_mode(ai_mode::HoldBlock);  // ai_mode_38_hold_block (No Mercy's HoldBlock 46?)
                return;
            }
            if (opp_situation == 10) {
                if ((u8)chance_check(750))
                    set_mode(ai_mode::PressLButton);  // counter_l
                else
                    set_mode(ai_mode::WaitThenGrapple);  // ai_mode_35_wait_then_grapple
                return;
            }
        }
    }
    set_mode(ai_mode::Think);  // think
}

// N64 0x8010B9AC: mode 3, a strike and what follows it.
// No Mercy: ai_mode_6_strike (0x800FE508).
// - Step 0 presses B for any where-class bit of 0xEE40 or armed (weapon_flags 0x01) with no DQ-rule R; the
//   corner kinds are for situation 14 (frame_flags 0x08: 5).
// - Step 1 reads its own state (0x22 / 0x26 / 0x2D / 0xB0 / 0xB2 go on to step 2, else mode 0) and returns
//   there.
// - Step 2 goes on only in state 1; the running attack is mode 8 set inline, for opponent situations
//   11 / 12 with where-class (read as a word) 0x1030; the standing replies are opponent state 1 / 0x4F
//   (mode 1), situation 6 (R) or 10 (50% A else L), each followed by mode 0.
// - Step 0: B, or the strike move list (ai_pick_strike_move flags 1); step 1.
// - Step 1: in a strike state step 2, else mode 0.
// - Step 2 (state 1 only):
//   - opponent situation 11 / 12, where 0x1030, beyond 170, skill roll: mode 8;
//   - within 160: a skill roll and 25% strike again (step 0); armed: mode 0; a failed skill roll mode 0;
//     opponent standing / blocking (state 1 / 0x4F) mode 1; situation 6 R, 10 A or L; mode 0.
void ai_mode_3_strike() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        if ((b->flags & (ai_flags::RingVsFloor | ai_flags::ApronVsFloor | ai_flags::FloorVsRing | ai_flags::FloorVsApron |
                         ai_flags::RingVsCageWall | ai_flags::CageWallVsRing | ai_flags::BothOnCageWall)) ||
            (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)) {  // weapon_flags 0x01: armed
            b->held = btn::B;  // 0x4000
        } else {
            s8 kind;
            if (b->sit_opp == 14)
                kind = (g_ai_opp->frame_flags & frame_flags::HeldUpsideDown) ? 5 : 4;
            else
                kind = 0;
            u16 buttons = ai_pick_strike_move(1, kind, 0);
            g_ai_cur_block->held = buttons;
        }
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::FloorStrikeAtApronOpponent || self_state == state::Strike ||
            self_state == state::WeaponSwingLight || self_state == state::StrikeAtOpponentOnCageWall ||
            self_state == state::CageWallStrike) {  // the strike states
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state != state::Standing)  // stand
        return;
    s16 opp_situation = b->sit_opp;
    // where read as a word (lw +0x64: flags << 16 | target_bits) and masked with 0x10300000
    u32 where_word = ((u32)b->flags << 16) | b->target_bits;
    // dist_p > 170.0 (f64 at 0x80150D60)
    if (opp_situation < 13 && opp_situation >= 11 && (where_word & 0x10300000) && 170.0 < (f64)b->dist_p &&
        (u8)chance_check(b->skill)) {
        set_mode(ai_mode::RunAndStrike);  // the run with a planned attack
        return;
    }
    // dist_p < 160.0 (f64 at 0x80150D68)
    if (!((f64)g_ai_cur_block->dist_p < 160.0)) {
        set_mode(ai_mode::Think);
        return;
    }
    if ((u8)chance_check(g_ai_cur_block->skill) && (u8)chance_check(250)) {
        g_ai_cur_block->step = 0;  // strike again
        return;
    }
    if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) {  // armed
        set_mode(ai_mode::Think);
        return;
    }
    if (!(u8)chance_check(g_ai_cur_block->skill)) {
        set_mode(ai_mode::Think);
        return;
    }
    s16 opp_state = g_ai_opp->state;
    if (opp_state == state::Standing || opp_state == state::Blocking) {  // stand, 0x4F block
        set_mode(ai_mode::EngageNearbyOpponent);  // the grapple attempt
        return;
    }
    s16 opp_situation_now = g_ai_cur_block->sit_opp;
    if (opp_situation_now == 6) {
        g_ai_cur_block->held = btn::R;  // 16
    } else if (opp_situation_now == 10) {
        if ((u8)chance_check(500))
            g_ai_cur_block->held = btn::A;  // 0x8000
        else
            g_ai_cur_block->held = btn::L;  // 32
    }
    set_mode(ai_mode::Think);
}

// N64 0x8010C0E8: mode 4: holds R for 1, 5, 9 or 13 frames after the first (rand_pool_next & 0xC, counted
// down past 0), then mode 0.
// No Mercy: ai_mode_7_hold_r (0x800FEA94). The mode timer is a u16 checked as s16; mode 0 is set inline.
// Otherwise no difference found.
void ai_mode_4_hold_r() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::R;  // 16
        s32 roll = rand_pool_next();
        b = g_ai_cur_block;
        b->mode_timer = (u16)(roll & 0xC);
        b->step = (u16)(b->step + 1);
    } else if (step == 1) {
        u16 timer = (u16)(b->mode_timer - 1);
        b->held = btn::R;
        b->mode_timer = timer;
        if ((s16)timer < 0) {
            // back to mode 0 (think)
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->sub_step = 0;
            b->flags = (u16)(where & 0xFFFC);
            b->opp_state = (s16)(u16)g_ai_opp->state;
        }
    }
}

// N64 0x8010C28C: mode 7, a strike and a follow-up.
// No Mercy: ai_mode_9_strike_follow (0x800FEC98).
// - Step 1 reads its own state (0x22 strike) for the situation; floor against apron is where 0x800; armed
//   (no weak-opponent plan) pends B with no DQ-rule R and keeps it (No Mercy's slip, the armed input
//   overwritten, is not here); the pick flags come from where 0x02.
// - Step 2 reads its own state through a jump table: 0x22 keeps holding, 0x23 / 0x27 / 0x2E wait, state 1
//   against situation 11 / 12 with where 0x1010 beyond 170 a 50% roll sets mode 8 (inline) and otherwise
//   waits (no mode 0); any other state mode 0.
// - Step 0: B, step 1.
// - Step 1: not in state 0x22: mode 0. Else pending: B on where 0x800; with the weak-opponent plan the
//   strike list (ai_pick_strike_move(1, 1)); armed B; else the list with flags 2 (where 0x02) or 1;
//   held = pending, step 2.
// - Step 2: as above.
void ai_mode_7_strike_follow() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::B;  // 0x4000
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        if (self->state != state::Strike) {  // 0x22 strike
            set_mode(ai_mode::Think);  // think
            return;
        }
        u16 where = b->flags;
        if (where & ai_flags::FloorVsApron) {
            b->pending = btn::B;
        } else if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0) {  // the weak-opponent plan (No Mercy 0x8016B718)
            u16 buttons = ai_pick_strike_move(1, 1, 0);
            g_ai_cur_block->pending = buttons;
        } else if (self->weapon_flags & weapon_flags::HoldingWeapon) {  // armed
            b->pending = btn::B;
        } else {
            s32 pick_flags = (where & 0x2) ? 2 : 1;
            u16 buttons = ai_pick_strike_move(pick_flags, 1, 0);
            g_ai_cur_block->pending = buttons;
        }
        b = g_ai_cur_block;
        b->held = b->pending;
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step != 2)
        return;
    s16 state_index = (s16)(g_ai_self->state - state::Standing);  // lhu, - 1, as s16
    if ((u32)(s32)state_index >= 46) {
        set_mode(ai_mode::Think);
        return;
    }
    switch (state_index) {  // jump table 0x80150D90
    case 33:  // state 0x22 strike: keep holding
        g_ai_cur_block->held = g_ai_cur_block->pending;
        return;
    case 34:  // state 0x23
    case 38:  // state 0x27
    case 45:  // state 0x2E
        return;
    case 0: {  // state 1 stand
        AiBlock *block = g_ai_cur_block;
        s16 opp_situation = block->sit_opp;
        if (opp_situation >= 13 || opp_situation < 11)
            return;
        if (!(block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor)))
            return;
        // dist_p > 170.0 (f64 at 0x80150E48)
        if (!(170.0 < (f64)block->dist_p))
            return;
        if (!(u8)chance_check(500))
            return;
        set_mode(ai_mode::RunAndStrike);  // the run with a planned attack
        return;
    }
    default:
        set_mode(ai_mode::Think);  // think
        return;
    }
}

// N64 0x8010C4CC: mode 8, a run with a planned attack (C-down, the follow-up pending, its reach in the
// global f32 at 0x80158960).
// No Mercy: ai_mode_10_run_and_strike (0x800FEE64).
// - The reach is a global (No Mercy's block +0xA0) and is not cleared first; floor against apron is where
//   0x800; armed pends B with no DQ-rule R; the pick flags come from where 0x01; the list-slot byte goes
//   out to the caller's s1, which ai_update leaves at 0x8014D290 (see below).
// - Step 1 reads its own state (3 run, 4 rebound) instead of the situation: rebounding moves on to step 2
//   (not mode 119), the counter roll is against situations 6 / 10 / 32 and armed presses the d-pad mask
//   0x0F00 into pressed, else 50% R or L, then step 2; the reach + 25 (not 20) releases the pending input
//   into held and goes on to step 2 (no running counter).
// - Step 2 is new: running (state 3) presses 0x0F00, states 4 / 7 / 8 / 0x2F wait, anything else mode 0.
// - Step 0: held C-down; where 0x800: pending B, reach 175; else armed (no weak-opponent plan): pending B,
//   reach = the slot's list block +0x70 (0x8016EB50 + 120 x slot); else ai_run_strike_dir: none: list 2,
//   else list 3 (its entries 5 / 6 add the direction's d-pad bits, 0x8014E670); the reach from the list
//   block entry (0x8016EAE0 + 120 x slot + 8 x the list slot). Step 1.
// - Step 1: state 4: step 2; not state 3: mode 0; at the run's step 2: within 170 a skill roll against
//   situation 6 / 10 / 32: armed pressed 0x0F00 else R / L, step 2; else within the reach + 25: held =
//   pending, step 2.
// - Step 2: as above.
void ai_mode_8_run_and_strike() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        f32 reach;
        b->held = btn::CDown;  // 4
        if (b->flags & ai_flags::FloorVsApron) {
            b->pending = btn::B;  // 0x4000
            reach = 175.0f;       // 0x432F0000
        } else {
            Wrestler *self = g_ai_self;
            if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) == 0 && (self->weapon_flags & weapon_flags::HoldingWeapon)) {  // no plan, armed
                b->pending = btn::B;
                // the slot's list block +0x70 (No Mercy's AI_LISTS +0x70)
                reach = mem_f32(A_AI_MOVE_REACH_14 + 120u * (u32)(s32)self->slot);
            } else {
                s16 dir = (s16)ai_run_strike_dir();
                // ? the out pointer is s1, never set here: the only caller, ai_update's g_ai_modes jalr
                // (0x800FAF68), leaves s1 = 0x8014D290 (set at 0x800FAE70 on every path to the call), so the
                // list slot is written over the first byte of that halfword table (No Mercy: a stack local).
                u32 list_slot_out = A_AI_STUCK_MODE;
                s32 pick_flags = (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) != 0 || (g_ai_cur_block->flags & 0x1)) ? 1 : 2;
                if (dir == -1) {
                    u16 buttons = ai_pick_strike_move(pick_flags, 2, list_slot_out);
                    g_ai_cur_block->pending = buttons;
                } else {
                    u16 buttons = ai_pick_strike_move(pick_flags, 3, list_slot_out);
                    AiBlock *block = g_ai_cur_block;
                    block->pending = buttons;
                    if ((u32)(mem_u8(list_slot_out) - 5) < 2)  // list slots 5 / 6: add the direction's d-pad bits
                        block->held = (u16)(block->held | mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)dir));
                }
                // the reach from the slot's list block entry (No Mercy's AI_LISTS + 8 x entry)
                s32 entry = 15 * (s32)g_ai_self->slot + (s32)mem_s8(list_slot_out);
                reach = mem_f32(A_AI_MOVE_REACH + 8u * (u32)entry);
            }
        }
        mem_wf32(0x80158960, reach);  // the planned move's reach (No Mercy's block +0xA0)
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        s16 self_state = self->state;
        if (self_state == state::RunningRopeRebound) {  // rebound
            b->step = (u16)(step + 1);
            return;
        }
        if (self_state != state::Running) {  // run
            set_mode(ai_mode::Think);  // think
            return;
        }
        if (self->state_step != 2)
            return;
        // dist_p < 170.0 (f64 at 0x80150E50)
        if ((f64)b->dist_p < 170.0 && (u8)chance_check(b->skill)) {
            s16 opp_situation = g_ai_cur_block->sit_opp;
            if (opp_situation == 10 || opp_situation == 6 || opp_situation == 32) {
                if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) {  // armed
                    g_ai_cur_block->pressed = btn::DPad;
                } else if ((u8)chance_check(500)) {
                    g_ai_cur_block->held = btn::R;  // 16
                } else {
                    g_ai_cur_block->held = btn::L;  // 32
                }
                g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
                return;
            }
        }
        AiBlock *block = g_ai_cur_block;
        // dist < reach + 25.0 (f64 at 0x80150E58)
        if ((f64)block->dist < (f64)mem_f32(0x80158960) + 25.0) {
            block->held = block->pending;
            block->step = (u16)(block->step + 1);
        }
        return;
    }
    if (step != 2)
        return;
    s16 state_index = (s16)(g_ai_self->state - state::Running);  // lhu, - 3, as s16
    if ((u32)(s32)state_index >= 45) {
        set_mode(ai_mode::Think);
        return;
    }
    switch (state_index) {  // jump table 0x80150E60
    case 0:  // state 3 run
        g_ai_cur_block->pressed = btn::DPad;
        return;
    case 1:   // state 4 rebound
    case 4:   // state 7
    case 5:   // state 8
    case 44:  // state 0x2F
        return;
    default:
        set_mode(ai_mode::Think);  // think
        return;
    }
}

// N64 0x8010C9D0: mode 9, at an opponent coming off the ropes: waits through its own whip (state 0x0B) or
// settle (0x33) and the opponent's whip run (state 0x0C), then, once the opponent is a runner (situation
// 5) or in state 0x1E, chooses: mode 109 (a chance by the room toward the opponent), mode 82 (a roll by
// ai_side_target and the move set), or the mode ai_meet_runner_mode picks when the opponent has run_flags 0x20.
// No Mercy: ai_mode_15_after_whip (0x800FFB98). Differences: no mode for a runner the partner can reach, no
// both-in-the-ring test (only not on the floor), and the 45% does not depend on the match type or a trait.
// - Step 0: own state 0x0B / 0x33 wait; own state 1: the opponent in state 0x0C waits, situation 5 or
//   state 0x1E step 1, else mode 0; any other own state mode 0.
// - Step 1: on the floor (place_action_flags 0x20) mode 0. Else:
//   - match type 0x20100 (or 0x400 with rule 0x400), attrs +0x30 0x380000, mode 109 not among the last 5:
//     the distance from the self point to the ring side the opponent lies toward, measured as 230 -+ x / z,
//     over 260, block +0x12 non-zero and 45%: mode 109;
//   - attrs +0x34 0x80000 and ai_side_target(0): a roll of 100% (weak-opponent plan for move 278), 40%
//     (move 278 a favourite: its record flags at 0x800A209C + 0x4480 x slot, 0x8000) or 20%: mode 82;
//   - the opponent's run_flags 0x20: mode ai_meet_runner_mode(run_flags 0x40 ? 1 : 0); else it stays.
// VPW2: ai_mode_18_after_whip (0x80110CF4).
void ai_mode_9_after_whip() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::IrishWhipAttacker || self_state == state::SettleAfterAnimation)  // wait
            return;
        if (self_state != state::Standing) {
            set_mode(ai_mode::Think);
            return;
        }
        s16 opp_state = g_ai_opp->state;
        if (opp_state == state::IrishWhipRunner)  // wait
            return;
        if (b->sit_opp == 5 || opp_state == state::RunnerHopOver) {  // a runner, or state 0x1E
            b->step = (u16)(step + 1);
            return;
        }
        set_mode(ai_mode::Think);
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = g_ai_self;
    if (self->place_action_flags & place_action_flags::OnFloor) {  // on the floor
        set_mode(ai_mode::Think);
        return;
    }
    bool try_109 = (g_match_type & (match_type::Cage | match_type::Singles)) ||
                   ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop));
    if (try_109 && (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & (trait::LeapRunner | trait::DropUnderRunner | trait::LeapOrDropRunner)) && !(u8)ai_mode_recent(ai_mode::LButtonAgainstRunner, 5)) {
        // the ring side the opponent lies toward (dir8_to's dir8 / 2), from host copies of the points
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s8 side = (s8)((s16)dir8_to(&self_point, &opp_point) / 2);
        // ? f20 keeps the caller's value for a side outside 0-3; dir8_to returns 0-7, so it never is.
        f32 room = 0.0f;
        switch (side) {
        case ring_side::Far: room = (f32)(230.0 - (f64)self_point.z); break;  // 230.0: f64 at 0x80150F18
        case ring_side::Right: room = (f32)(230.0 - (f64)self_point.x); break;
        case ring_side::Near: room = (f32)((f64)self_point.z + 230.0); break;  // 230.0: f64 at 0x80150F20
        case ring_side::Left: room = (f32)((f64)self_point.x + 230.0); break;
        default: break;
        }
        // room > 260.0 (f64 at 0x80150F28)
        if (260.0 < (f64)room && g_ai_cur_block->level != cpu_level::Easy && (u8)chance_check(450)) {
            set_mode(ai_mode::LButtonAgainstRunner);
            return;
        }
    }
    if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000) && (u8)ai_side_target(0)) {
        s8 slot = g_ai_self->slot;
        s32 chance;
        if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)slot) != 0 &&                 // the weak-opponent plan
            mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)slot) == 278) {         // planned move 278
            chance = 1000;
        } else {
            s8 slot_now = g_ai_self->slot;
            // move 278's record flags (A_MOVESET_FLAGS + 0x4480 x slot + 32 x 278): 0x8000 a favourite
            chance = (mem_u32(0x800A209C + 0x4480u * (u32)(s32)slot_now) & 0x8000) ? 400 : 200;
        }
        if ((u8)chance_check(chance)) {
            set_mode(ai_mode::PickTargetAndRun);
            return;
        }
    }
    u16 opp_flags = g_ai_opp->run_flags;
    if (!(opp_flags & run_flags::Whipped))
        return;
    s16 mode = ai_meet_runner_mode((opp_flags & run_flags::StrongWhip) ? 1 : 0);
    set_mode(mode);
}

// N64 0x8010D118: modes 10-12, a runner (situation 5) meeting the CPU face to face: within 200 (11) or 150
// (10 / 12) A for up to 14 or 2 frames in all (12 up-stick 80 with meter_flags 0x04); once its grapple attempt
// (state 0x53) has begun, A for what is left of the timer.
// No Mercy: ai_mode_16_meet_runner (0x80100174).
// - The runner is situation 5 (No Mercy's 3); step 0 goes to step 1 (mode 11) or 2 (modes 10 / 12) and the
//   distance steps are split by mode.
// - The A / stick step (3) counts its u16 timer checked as s16, moves on only in state 0x53 and never sets
//   mode 0; step 4 holds A while in state 0x53, else mode 0; modes are set inline.
// - Step 0's mode-0 set does not return (as No Mercy's): the mode, then read again, is 0 and the step
//   stays.
// - Step 0: not a runner: mode 0. Facing apart by 1793 or more: mode 11 step 1, modes 10 / 12 step 2.
// - Step 1: within 200: timer 15, step 3; else not a runner: mode 0.
// - Step 2: within 150: timer 3, step 3; else not a runner: mode 0.
// - Step 3: timer counted down; above 0: mode 12 with meter_flags 0x04 stick_y 80, else A. State 0x53: step 4.
// - Step 4: in state 0x53, timer counted down, above 0: A; else mode 0.
void ai_mode_10_meet_runner() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    switch ((s16)g_ai_cur_block->step) {  // jump table 0x80150F48
    case 0: {
        AiBlock *b = g_ai_cur_block;
        if (b->sit_opp != 5)  // not a runner
            set_mode(ai_mode::Think);  // (no return)
        if (abs_i(angle_diff(g_ai_self->facing, g_ai_opp->facing)) < 1793)
            return;
        b = g_ai_cur_block;
        s16 mode = b->mode;
        if (mode == ai_mode::CatchRunnerVariant1)
            b->step = 2;
        else if (mode == ai_mode::CatchRunnerVariant2)
            b->step = 1;
        else if (mode == ai_mode::CatchRunnerVariant3)
            b->step = 2;
        return;
    }
    case 1: {
        AiBlock *b = g_ai_cur_block;
        // dist_p < 200.0 (f64 at 0x80150F60)
        if ((f64)b->dist_p < 200.0) {
            b->mode_timer = 15;
            b->step = 3;
            return;
        }
        if (b->sit_opp != 5)
            set_mode(ai_mode::Think);
        return;
    }
    case 2: {
        AiBlock *b = g_ai_cur_block;
        // dist_p < 150.0 (f64 at 0x80150F68)
        if ((f64)b->dist_p < 150.0) {
            b->mode_timer = 3;
            b->step = 3;
            return;
        }
        if (b->sit_opp != 5)
            set_mode(ai_mode::Think);
        return;
    }
    case 3: {
        AiBlock *b = g_ai_cur_block;
        u16 timer = (u16)(b->mode_timer - 1);
        b->mode_timer = timer;
        if ((s16)timer > 0) {
            if (b->mode == ai_mode::CatchRunnerVariant3 && (g_ai_self->meter_flags & meter_flags::FinisherMode))
                b->stick_y = 80;
            else
                g_ai_cur_block->held = btn::A;  // 0x8000
        }
        s16 self_state = g_ai_self->state;
        if (self_state == state::Standing)
            return;
        if (self_state != state::GrappleAttempt)
            return;
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    case 4:
        if (g_ai_self->state == state::GrappleAttempt) {
            AiBlock *b = g_ai_cur_block;
            u16 timer = (u16)(b->mode_timer - 1);
            b->mode_timer = timer;
            if ((s16)timer > 0)
                b->held = btn::A;
            return;
        }
        set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x8010D5EC: mode 14: L, then once standing again (or settling) within 130 a skill roll against a
// grappler (situation 10) rolls on.
// No Mercy: ai_mode_21_counter_l (0x8010051C).
// - It reads its own state (1 stand / 0x33 settle go on, 0x76 waits) instead of the situation.
// - The grappler is situation 10 (No Mercy's 11); one rand_pool_next draw split 500 / 750 instead of a
//   chance by where-class; the modes are 14 / 34 / 35; modes are set inline.
// - Step 0: L, step 1.
// - Step 1: in state 0x76 (the grapple evade) it waits; standing / settling within 130, a skill roll and
//   a grappler: under 500 mode 14 again, under 750 mode 34, else 35; anything else mode 0.
void ai_mode_14_counter_l() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::L;  // 32
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::GrappleEvade)  // wait
        return;
    if (self_state == state::SettleAfterAnimation || self_state == state::Standing) {
        // dist_p < 130.0 (f64 at 0x80150F70)
        if ((f64)g_ai_cur_block->dist_p < 130.0 && (u8)chance_check(g_ai_cur_block->skill) &&
            g_ai_cur_block->sit_opp == 10) {
            s16 roll = (s16)rand_pool_next();
            if (roll < 500)
                set_mode(ai_mode::PressLButton);
            else if (roll < 750)
                set_mode(ai_mode::GrappleEvade);
            else
                set_mode(ai_mode::WaitThenGrapple);
            return;
        }
    }
    set_mode(ai_mode::Think);
}

// N64 0x8010EB94: mode 18, the lock-up move.
// No Mercy: ai_mode_26_lockup_press_move (0x80101590).
// - The lock-up is its own state 0x54 / 0x5A / 0x5E (No Mercy's situation 13); the planned move is the s16
//   at 0x8016ECCA + 2 x slot; with no match the pick falls through to the random entry.
// - The step is incremented (not set to 1); no step 2; mode 0 set inline.
// - Step 0 (self in state 0x54 / 0x5A / 0x5E): into pending, the planned move's buttons with the
//   weak-opponent plan, else 30% the first entry whose move record has flag 0x8000, else a random entry of
//   the list (ai_lockup_move_list, 4-byte entries).
// - Step 1: pressed and held while in those states; then mode 0.
void ai_mode_18_lockup_press_move() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    auto in_lockup = []() {
        s16 self_state = g_ai_self->state;
        return self_state == state::StrikeExchangeAttacker || self_state == state::LockupAttacker ||
               self_state == state::TackleStrikeExchangeAttacker;
    };
    s16 step = (s16)g_ai_cur_block->step;
    if (step == 1) {
        if (in_lockup()) {
            AiBlock *b = g_ai_cur_block;
            u16 pending = b->pending;
            b->pressed = pending;
            b->held = pending;
            return;
        }
        set_mode(ai_mode::Think);
        return;
    }
    if (step != 0)
        return;
    u32 list = 0;
    s32 count = ai_lockup_move_list(&list);
    if (!in_lockup()) {
        set_mode(ai_mode::Think);
        return;
    }
    s8 n = (s8)count;
    s8 slot = g_ai_self->slot;
    s8 weak_plan = mem_s8(A_AI_FINISH_PLAN + (u32)(s32)slot);  // the weak-opponent plan (No Mercy 0x8016B718)
    if (weak_plan != 0) {
        if (n > 0) {
            // the planned move (No Mercy 0x8016B580)
            s16 planned_move = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)slot);
            for (s8 i = 0; i < n; i++) {
                u32 entry = list + 4u * (u32)(s32)i;
                if (mem_s16(entry) == planned_move) {
                    AiBlock *b = g_ai_cur_block;
                    b->pending = mem_u16(entry + 2);
                    b->step = (u16)(b->step + 1);
                    return;
                }
            }
        }
    } else if ((u8)chance_check(300)) {
        if (weak_plan < n) {  // weak_plan is 0 here: the original compares it with the count
            s8 slot_now = g_ai_self->slot;
            for (s8 i = 0; i < n; i++) {
                u32 entry = list + 4u * (u32)(s32)i;
                s16 move = mem_s16(entry);
                // the move's record flags (move-set records, 32 bytes, 0x4480 bytes a slot)
                if (mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)slot_now + 32u * (u32)(s32)move) & 0x8000) {
                    AiBlock *b = g_ai_cur_block;
                    b->pending = mem_u16(entry + 2);
                    b->step = (u16)(b->step + 1);
                    return;
                }
            }
        }
    }
    // n is never 0 here (the original traps a division by 0)
    s16 roll = (s16)rand_pool_next();
    s8 pick = (s8)WM_REM(roll, (s32)n);
    AiBlock *b = g_ai_cur_block;
    b->step = (u16)(b->step + 1);
    b->pending = mem_u16(list + 4u * (u32)(s32)pick + 2);
}

// N64 0x801101D0: Mode 21: struggling while held in a lock-up (own situation 3).
// No Mercy: ai_mode_29_grappled_struggle (0x80102404).
// - The health factors are 1.5 / 1.25 with no CPU-level variants; no losing-CPU factor at levels 5-6;
//   instead x 1.2 below skill 700.
// - The chance is truncated to s16; the situation left is 3 (No Mercy's 6); mode 0 is set inline.
// - A roll presses A+B+L+R (0xC030) on skill x rate, the rate being:
//   - the trait +36 rate (f32 table 0x8014DD58),
//   - x 1.5 under 65 perceived health or x 1.25 under 128,
//   - x the trait +37 rate (f32 table 0x8014DD44),
//   - x 1.2 below skill 700.
// - Back to mode 0 (think, set inline) once its situation is no longer 3.
void ai_mode_21_grappled_struggle() {
    s16 health = g_ai_cur_block->health;
    // 0x8016F169: trait +36 (s8); 0x8014DD58: its rate table (f32).
    f32 rate = mem_f32(0x8014DD58 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_36));
    if (health < 128) {
        f64 scale = 1.5;      // f64 at 0x80150FB8
        if (!(health < 65))
            scale = 1.25;     // f64 at 0x80150FC0
        rate = (f32)((f64)rate * scale);
    }
    s16 skill = g_ai_cur_block->skill;
    // 0x8016F0B2: trait +37 (s8); 0x8014DD44: its rate table (f32).
    rate = rate * mem_f32(0x8014DD44 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
    if (skill < 700)
        rate = (f32)((f64)rate * 1.2);  // f64 at 0x80150FC8
    if ((u8)chance_check((s16)(s32)((f32)skill * rate)))
        g_ai_cur_block->pressed = btn::A | btn::B | btn::L | btn::R;  // 0xC030
    AiBlock *b = g_ai_cur_block;
    // +0x16: its own situation (No Mercy's AI_SIT_SELF); 3 = held in a lock-up
    if (b->sit_self != 3) {
        // back to mode 0 (think)
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->flags = (u16)(where & 0xFFFC);
        b->opp_state = (s16)(u16)g_ai_opp->state;
    }
}

// N64 0x801102FC: Mode 22: being whipped (own situation 5). A roll on skill x the struggle rate, then 90%:
// B or A 50 / 50 (the reversal). When the whip is over: running (state 3) in the ring (place_action_flags 0x08), mode
// 103 or 104 50 / 50; else mode 0. The modes are set inline.
// No Mercy: ai_mode_30_whip_reverse (0x8010257C). The situation kept is 5 (No Mercy's 3); the follow-up
// tests the wrestler's own state 3 (running) instead of situation 2; the chance is truncated to s16.
void ai_mode_22_whip_reverse() {
    f32 rate = ai_struggle_rate(g_ai_cur_block);
    if ((u8)chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate)) && (u8)chance_check(900)) {
        if ((u8)chance_check(500))
            g_ai_cur_block->pressed = btn::B;  // 0x4000
        else
            g_ai_cur_block->pressed = btn::A;  // 0x8000
    }
    // +0x16: its own situation (No Mercy's AI_SIT_SELF); 5 = being whipped
    if (g_ai_cur_block->sit_self == 5)
        return;
    Wrestler *self = g_ai_self;
    s16 mode = ai_mode::Think;
    if (self->state == state::Running && (self->place_action_flags & place_action_flags::InRing)) {  // in the ring
        if ((u8)chance_check(500))
            mode = ai_mode::RunWithMoveVariant3;  // ai_mode_101_running's handler
        else
            mode = ai_mode::RunWithMoveVariant4;  // ai_mode_101_running's handler
    }
    AiBlock *b = g_ai_cur_block;
    u16 where = b->flags;
    b->mode = mode;
    b->step = 0;
    b->sub_step = 0;
    b->opp_state = (s16)(u16)g_ai_opp->state;
    b->flags = (u16)(where & 0xFFFC);
}

// N64 0x80110484: Mode 23: held (in a hold, a pin, the corner ...).
// No Mercy: ai_mode_31_ground_hold (0x80102660). The held situations are 4, 8, 14, 30-33 (No Mercy's 7, 15,
// 20, 38, 40, 59, 60) and the special one 35 (No Mercy's 61); the ground hold is state 76 (0x4C held, No
// Mercy's 0x49); for 35 the opponent's place_action_flags bit is 0x80 and its states 172 / 173 (No Mercy's 0xC6 /
// 0xC7); the mash is a plain chance_check (no ai_mash_roll); mode 0 is set inline.
// - step 0: in state 76 by its own ring zone: zones 0 / 2: d-pad right if the opponent's x is below its own,
//   else left; zones 1 / 3: up if the opponent's z is below its own, else down (pending); then step 1
// - step 1: by its own situation: 4 / 8 / 14 / 30-33 held; 35 only with the opponent at place_action_flags 0x80 and
//   not in state 173, nor in 172 with its own perceived spirit 51 or more; anything else: mode 0
// - held: in state 76 it holds pending when the opponent's +0x88 word has the zone's side bit (0x8014E630);
//   then A+B+L+R on skill x the struggle rate
void ai_mode_23_ground_hold() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        if (g_ai_self->state == state::GroundHoldDefender) {  // held
            s16 zone = b->zone_self;
            if (zone == ring_side::Far || zone == ring_side::Near) {
                if (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT))
                    g_ai_cur_block->pending = btn::DRight;  // 256
                else
                    g_ai_cur_block->pending = btn::DLeft;   // 512
            } else if (zone == ring_side::Right || zone == ring_side::Left) {
                if (mem_f32(A_AI_OPP_POINT + 8) < mem_f32(A_AI_SELF_POINT + 8))
                    g_ai_cur_block->pending = btn::DUp;     // 2048
                else
                    g_ai_cur_block->pending = btn::DDown;   // 1024
            }
        }
        b = g_ai_cur_block;
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    // +0x16: its own situation (No Mercy's AI_SIT_SELF)
    switch (b->sit_self) {
    case 4: case 8: case 14: case 30: case 31: case 32: case 33:
        break;
    case 35: {
        Wrestler *o = g_ai_opp;
        bool leave = false;
        if (!(o->place_action_flags & place_action_flags::CageWall))
            leave = true;
        else if (o->state == state::CageHang) {
            if (!(g_ai_cur_block->spirit < 51))
                leave = true;
        } else if (o->state == state::CageFallOff) {
            leave = true;
        }
        if (leave) {
            // back to mode 0 (think)
            b = g_ai_cur_block;
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->sub_step = 0;
            b->opp_state = (s16)(u16)o->state;
            b->flags = (u16)(where & 0xFFFC);
            return;
        }
        break;
    }
    default: {
        // back to mode 0 (think)
        b = g_ai_cur_block;
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(where & 0xFFFC);
        return;
    }
    }
    if (g_ai_self->state == state::GroundHoldDefender) {
        b = g_ai_cur_block;
        // 0x8014E630: the side d-pad bits by ring zone (u16); the opponent's +0x88: No Mercy's wall_dirs
        if (g_ai_opp->wall_dirs & mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)b->zone_self))
            b->held = b->pending;
    }
    f32 rate = ai_struggle_rate(g_ai_cur_block);
    if ((u8)chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate)))
        g_ai_cur_block->pressed = btn::A | btn::B | btn::L | btn::R;  // 0xC030
}

// N64 0x8011075C: Mode 24: waiting and watching.
// No Mercy: ai_mode_32_wait (0x801028F0).
// - Step 0 also notes the opponent's state in 0x80158964.
// - Step 1 tests the wrestler's own state 1 (No Mercy: situation 1) and then always leaves the mode in the
//   same frame: there is no "just wait" case, no team / tag branch, no ai_try_running_attack.
// - The running attack is mode 8 (set inline) on 20% rolls and where-flags 0x1010, and a taunt the
//   opponent has ended (noted state 27) gives modes 39 / 34 / 35 by the opponent's situation.
// - Every mode is set inline.
// - step 0: note the opponent's state (0x80158964); wait 8-35 frames (roll % 28 + 8); step 1
// - step 1: not standing (state 1), the wait out (s16 <= 0) or not wrestler_may_act: mode 0
// - the opponent's state unchanged since the mode was set: a weapon holder (weapon_flags 0x01) with trait +38 3,
//   the opponent's situation not 8, more than 170 away, a 20% roll and where-flags 0x1010: mode 8; else more
//   than 170 away, a 20% roll and where-flags 0x1010: mode 8; else mode 0
// - changed: from a taunt (noted 27), without misc_flags 0x80, within 160: the opponent's situation 6: mode
//   39; 10: 50% mode 34 else 35; anything else mode 0
void ai_mode_24_wait() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        // 0x80158964: the opponent's state as the wait begins (s16)
        mem_w16(0x80158964, (u16)g_ai_opp->state);
        s16 roll = (s16)rand_pool_next();
        b = g_ai_cur_block;
        b->step = (u16)(b->step + 1);
        b->mode_timer = (u16)(roll % 28 + 8);
        return;
    }
    if (step != 1)
        return;
    s16 next_mode = ai_mode::Think;
    if (g_ai_self->state == state::Standing) {
        u16 timer = (u16)(b->mode_timer - 1);
        b->mode_timer = timer;
        if ((s16)timer > 0 && (u8)wrestler_may_act(g_ai_self)) {
            b = g_ai_cur_block;
            Wrestler *o = g_ai_opp;
            if (b->opp_state == o->state) {
                bool evade = false;
                if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3 && b->sit_opp != 8 &&
                    170.0 < (f64)b->dist_p && (u8)chance_check(200) &&
                    (g_ai_cur_block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor)))
                    evade = true;  // f64 170.0 at 0x80151050
                else if (170.0 < (f64)g_ai_cur_block->dist_p && (u8)chance_check(200) &&
                         (g_ai_cur_block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor)))
                    evade = true;  // f64 170.0 at 0x80151058
                if (evade)
                    next_mode = ai_mode::RunAndStrike;
            } else if (mem_s16(0x80158964) == state::Taunt && !(g_ai_self->misc_flags & misc_flags::TauntDone) &&
                       (f64)b->dist_p < 160.0) {
                // f64 160.0 at 0x80151060; the opponent was taunting (27) when the wait began
                if (b->sit_opp == 6)
                    next_mode = ai_mode::BlockDive;
                else if (b->sit_opp == 10)
                    next_mode = (u8)chance_check(500) ? ai_mode::GrappleEvade : ai_mode::WaitThenGrapple;
            }
        }
    }
    b = g_ai_cur_block;
    u16 where = b->flags;
    b->mode = next_mode;
    b->step = 0;
    b->sub_step = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x80110F6C: Mode 28: leaving the ring.
// No Mercy: ai_mode_36_leave_ring (0x80103310). Rewritten:
// - the over-the-top test is g_match_type 0x400 with g_match_rules 0x400 for every caller;
// - the count-out test is any count-out option with fewer than 4 counts (0x8016ECC0, s8) and no legal-man
//   test;
// - the distance to the ropes is 230 -/+ its own x / z by the opponent's ring zone (no ai_side_distance);
//   under 180 C-up gets out through the ropes (step 3), else C-down runs (step 1);
// - the steps go by the wrestler's own state (3 run, 4 rebound, 121 drop down, 158) and there is no apron
//   counter.
// - not over the top; count-out on with under 4 counts left: mode 0
// - step 0: within 180 of the opponent's side: C-up pressed, the d-pad toward the opponent held, step 3;
//   else C-down held, step 1
// - step 1: running (3): C-down; rebounding (4): step 2; state 158: nothing; else mode 0
// - step 2: running (3): d-pad 0xF00 pressed; rebounding (4): nothing; else mode 0
// - step 3: C-up pressed, the d-pad toward the opponent held; standing (1): mode 0 once the opponent is in
//   the ring (place_action_flags 0x08); dropping down (121): step 4; else mode 0
// - step 4: 50% C-up held; mode 0 unless in state 121
void ai_mode_28_leave_ring() {
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop)) {
        // back to mode 0 (think)
        AiBlock *b = g_ai_cur_block;
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(where & 0xFFFC);
        return;
    }
    AiBlock *b = g_ai_cur_block;
    bool think = false;
    switch ((s16)b->step) {
    case 0: {
        // 0x8016ECC0: the count-out counts left (s8)
        if (mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 4) {
            think = true;
            break;
        }
        // A zone outside 0-3 would leave f0 as it was on entry, but zone_opp is only ever written from
        // ring_zone_of (0x800F60EC, ends andi 0x3), so it is always 0-3: the 0.0 default is unreachable.
        f32 side_dist = 0.0f;
        s16 zone = g_ai_cur_block->zone_opp;
        if (zone == ring_side::Right)
            side_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT));        // f64 at 0x80151080
        else if (zone == ring_side::Far)
            side_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT + 8));
        else if (zone == ring_side::Near)
            side_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT + 8) + 230.0);    // f64 at 0x80151088
        else if (zone == ring_side::Left)
            side_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0);
        if ((f64)side_dist < 180.0) {  // f64 at 0x80151090
            g_ai_cur_block->pressed = btn::CUp;  // 8
            // A_AI_SELF_POINT / A_AI_OPP_POINT live in RDRAM: copied into host temporaries.
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
            s32 dir = dir8_to(&self_point, &opp_point);
            b = g_ai_cur_block;
            b->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
            b->step = 3;
        } else {
            b = g_ai_cur_block;
            b->held = btn::CDown;  // 4
            b->step = 1;
        }
        return;
    }
    case 1: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {
            b = g_ai_cur_block;
            b->step = (u16)(b->step + 1);
            return;
        }
        if (self_state == state::Running) {
            g_ai_cur_block->held = btn::CDown;  // 4
            return;
        }
        if (self_state == state::ThroughRopesOutOfRing)
            return;
        think = true;
        break;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            g_ai_cur_block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (self_state == state::RunningRopeRebound)
            return;
        think = true;
        break;
    }
    case 3: {
        g_ai_cur_block->pressed = btn::CUp;  // 8
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 dir = dir8_to(&self_point, &opp_point);
        u16 dpad = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
        b = g_ai_cur_block;
        b->held = dpad;
        s16 self_state = g_ai_self->state;
        if (self_state == state::Standing) {
            if (g_ai_opp->place_action_flags & place_action_flags::InRing)  // the opponent in the ring
                think = true;
            else
                return;
        } else if (self_state == state::DropDown) {
            b->step = (u16)(b->step + 1);
            return;
        } else {
            think = true;
        }
        break;
    }
    case 4:
        if ((u8)chance_check(500))
            g_ai_cur_block->held = btn::CUp;  // 8
        if (g_ai_self->state == state::DropDown)
            return;
        think = true;
        break;
    default:
        return;
    }
    if (think) {
        // back to mode 0 (think)
        b = g_ai_cur_block;
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(where & 0xFFFC);
    }
}

// N64 0x801112E8: Mode 29: in the ring (place_action_flags 0x08) with the opponent on the floor (0x20), walks to the
// ropes on the opponent's side, along them to it, then A at it.
// No Mercy: ai_mode_37_walk (0x80103690).
// - No legal-man / count-out test and no second mode sharing it; past z 528 it only returns (No Mercy: 530,
//   mode 0).
// - The steps go by the wrestler's own state (1 stand, 125) instead of situations.
// - Step 0 always falls through into step 1's code in the same frame (also after setting mode 0); its own
//   part raises the step only when the +0x88 word has the opponent's zone's side bit (at 0 it stays 0).
// - Step 1 also leaves on the opponent's states 122 / 159 and steers only within 200 of it.
// - The press in step 2 waits for the opponent's place_action_flags 0x01 to clear (No Mercy: the same bit in
//   action_flags).
// - Mode 0 is set inline.
// What it does:
// - both the opponent's |x| and |z| over 230: mode 0; opponent's z over 528: nothing
// - step 0: standing: the d-pad toward the opponent held; +0x88 zero: stays 0; with the side bit (0x8014E630 by
//   the opponent's zone): step 1; else mode 0. Not standing: mode 0. Then step 1's code.
// - step 1: standing, in the opponent's zone, the opponent not in 122 / 159: along x (zones 0 / 2) or z
//   (1 / 3): within 30: step + 1; within 200: the d-pad toward it; else mode 0
// - step 2: standing: unless the opponent's place_action_flags 0x01, A pressed and the zone's side d-pad held; state
//   125: step 3; else mode 0
// - step 3: mode 0 once out of state 125
void ai_mode_29_walk() {
    if (!(g_ai_self->place_action_flags & place_action_flags::InRing) || !(g_ai_opp->place_action_flags & place_action_flags::OnFloor)) {
        // back to mode 0 (think)
        AiBlock *block = g_ai_cur_block;
        u16 where = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(where & 0xFFFC);
        return;
    }
    // f64 230.0 at 0x80151098
    if (230.0 < (f64)absf(mem_f32(A_AI_OPP_POINT)) && 230.0 < (f64)absf(mem_f32(A_AI_OPP_POINT + 8))) {
        AiBlock *block = g_ai_cur_block;
        u16 where = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(where & 0xFFFC);
        return;
    }
    if (528.0 < (f64)mem_f32(A_AI_OPP_POINT + 8))  // f64 at 0x801510A0
        return;
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    switch (step) {
    case 0:
        if (g_ai_self->state == state::Standing) {
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
            s32 dir = dir8_to(&self_point, &opp_point);
            u16 dpad = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
            block = g_ai_cur_block;
            block->held = dpad;
            u32 bounds = g_ai_self->wall_dirs;  // No Mercy's wall_dirs
            if (bounds != 0) {
                // 0x8014E630: the side d-pad bits by ring zone (u16)
                if (bounds & mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)block->zone_opp)) {
                    block->step = (u16)(block->step + 1);
                } else {
                    // back to mode 0 (think); the original goes on into step 1's code
                    u16 where = block->flags;
                    block->mode = ai_mode::Think;
                    block->step = 0;
                    block->sub_step = 0;
                    block->flags = (u16)(where & 0xFFFC);
                    block->opp_state = (s16)(u16)g_ai_opp->state;
                }
            }
        } else {
            // back to mode 0 (think); the original goes on into step 1's code
            u16 where = block->flags;
            block->mode = ai_mode::Think;
            block->step = 0;
            block->sub_step = 0;
            block->flags = (u16)(where & 0xFFFC);
            block->opp_state = (s16)(u16)g_ai_opp->state;
        }
        [[fallthrough]];
    case 1: {
        if (g_ai_self->state != state::Standing)
            break;  // mode 0
        block = g_ai_cur_block;
        if (block->zone_self != block->zone_opp)
            break;  // mode 0
        Wrestler *o = g_ai_opp;
        if (o->state == state::ClimbOnto || o->state == state::ThroughRopesIntoRing)
            break;  // mode 0
        s16 zone = block->zone_self;
        if (zone == ring_side::Far || zone == ring_side::Near) {
            if ((f64)absf(mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT)) < 30.0) {  // f64 at 0x801510A8
                block = g_ai_cur_block;
                block->step = (u16)(block->step + 1);
                return;
            }
            if (!((f64)absf(mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT)) < 200.0))  // f64 at 0x801510B0
                return;
            if (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT))
                g_ai_cur_block->held = btn::DLeft;   // 512
            else
                g_ai_cur_block->held = btn::DRight;  // 256
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            if ((f64)absf(mem_f32(A_AI_SELF_POINT + 8) - mem_f32(A_AI_OPP_POINT + 8)) < 30.0) {  // f64 at 0x801510B8
                block = g_ai_cur_block;
                block->step = (u16)(block->step + 1);
                return;
            }
            if (!((f64)absf(mem_f32(A_AI_SELF_POINT + 8) - mem_f32(A_AI_OPP_POINT + 8)) < 200.0))  // f64 at 0x801510C0
                return;
            if (mem_f32(A_AI_OPP_POINT + 8) < mem_f32(A_AI_SELF_POINT + 8))
                g_ai_cur_block->held = btn::DDown;  // 1024
            else
                g_ai_cur_block->held = btn::DUp;    // 2048
        }
        return;
    }
    case 2: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Standing) {
            if (g_ai_opp->place_action_flags & place_action_flags::Busy)
                return;
            u16 side = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)block->zone_opp);  // the side d-pad by zone
            block->pressed = btn::A;  // 0x8000
            block->held = side;
            return;
        }
        if (own_state == state::RopeTaunt) {  // 0x7D
            block->step = (u16)(step + 1);
            return;
        }
        break;  // mode 0
    }
    case 3:
        if (g_ai_self->state == state::RopeTaunt)
            return;
        break;  // mode 0
    default:
        return;
    }
    // back to mode 0 (think)
    block = g_ai_cur_block;
    u16 where = block->flags;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)(u16)g_ai_opp->state;
    block->flags = (u16)(where & 0xFFFC);
}

// N64 0x80111BB0: Mode 33: walking toward the opponent.
// No Mercy: ai_mode_41_approach (0x80104024).
// - The outward test is written out (ai_avoid_outward inlined: more than 100 from the centre, the outward and
//   the opponent's directions' angles (0x8014E650) within 768 of each other).
// - Both cases walk 5-36 frames (No Mercy: 7-38 for the second).
// - Step 1 leaves on a stand state other than 1 only while time is left, and once the time is up it decides:
//   - the running attack is mode 8 (RunAndStrike, set inline) on 40% rolls more than 170 away with where-flags 0x1010
//     (a weapon holder with trait +38 3 first, unless the opponent's situation is 8);
//   - an opponent standing (1) gives mode 0;
//   - else 15% back to step 0, else mode 0.
// - No ai_try_running_attack. Modes are set inline.
// What it does:
// - step 0: dir = the direction toward the opponent; away from the centre and pointing outward: two
//   steps aside (50 / 50), else 60% a direction 2-6 steps round, 40% straight (pending); 5-36 frames; step 1
// - step 1: hold pending; while time is left: mode 0 when not standing or the opponent's state changed
// - time up: the opponent's state changed: mode 0; else the decisions above
void ai_mode_33_approach() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        // A_AI_SELF_POINT / A_AI_OPP_POINT live in RDRAM: copied into host temporaries.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 origin;
        origin.x = 0.0f;
        origin.y = 0.0f;  // ? the original leaves y (sp+20) unwritten; vec_xz_offset / dir8_to read only x and z
        origin.z = 0.0f;
        s32 dir = dir8_to(&self_point, &opp_point);
        f32 from_centre = vec_xz_offset(&origin, &self_point, nullptr);
        bool turned = false;
        if (100.0 < (f64)from_centre) {  // f64 at 0x801510D8
            s32 outward = dir8_to(&origin, &self_point);
            // 0x8014E650: the dir8 angles (s32, No Mercy's A_DIR8_ANGLES)
            s32 outward_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)outward);
            s32 dir_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)dir);
            if (abs_i(angle_diff(outward_angle, dir_angle)) < 768) {
                s32 offset = (u8)chance_check(500) ? 2 : -2;
                g_ai_cur_block->pending = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(((s32)(s16)dir + offset) & 7));
                turned = true;
            }
        }
        if (!turned) {
            s32 offset = 0;
            if (!((s16)rand_pool_next() < 400)) {
                s16 roll = (s16)rand_pool_next();
                offset = roll % 5 + 2;
            }
            g_ai_cur_block->pending = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(((s32)(s16)dir + (s32)(s16)offset) & 7));
        }
        s32 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)((roll & 0x1F) + 5);
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    u16 timer = (u16)(block->mode_timer - 1);
    block->mode_timer = timer;
    block->held = block->pending;
    s16 next_mode = ai_mode::Think;
    if ((s16)timer >= 0) {
        // time left: walk on while standing and the opponent's state is unchanged
        if (g_ai_self->state == state::Standing && block->opp_state == g_ai_opp->state)
            return;
    } else if (block->opp_state == g_ai_opp->state) {
        bool evade = false;
        if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3 && block->sit_opp != 8 &&
            (u8)chance_check(400) && 170.0 < (f64)g_ai_cur_block->dist_p &&  // f64 at 0x801510E0
            (g_ai_cur_block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor))) {
            evade = true;
        } else {
            if (g_ai_opp->state == state::Standing)
                goto set_mode;
            if ((u8)chance_check(400) && 170.0 < (f64)g_ai_cur_block->dist_p &&  // f64 at 0x801510E8
                (g_ai_cur_block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor))) {
                evade = true;
            } else if ((u8)chance_check(150)) {
                block = g_ai_cur_block;
                block->step = (u16)(block->step - 1);  // back to step 0: a new direction
                return;
            }
        }
        if (evade)
            next_mode = ai_mode::RunAndStrike;
    }
set_mode:
    block = g_ai_cur_block;
    u16 where = block->flags;
    block->mode = next_mode;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(where & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x80112200: Mode 36: runs (C-down) away from the opponent's side, turned two directions aside when that
// points outward from more than 100 out; after 8-15 frames running, presses the d-pad (0xF00).
// No Mercy: ai_mode_44_run_away (0x801044B8).
// - ai_avoid_outward written out (the dir8 angles at 0x8014E650).
// - Steps 1 / 2 go by the wrestler's own state (3 run, 4 rebound) instead of situations: step 1 counts the
//   timer only while running and moves to step 2 on the press or on a rebound; step 2 presses 0xF00 while
//   running.
// - No StopRun mode, mode 0 set inline.
// What it does:
// - step 0: dir = the direction from the opponent to itself; turned aside as above; held = its d-pad | C-down;
//   8-15 frames; step 1
// - step 1: running: count down; below 0: d-pad 0xF00 pressed, step 2. Rebounding: step 2. Else mode 0.
// - step 2: running: 0xF00 pressed; rebounding: nothing; else mode 0
void ai_mode_36_run_away() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 origin;
        origin.x = 0.0f;
        origin.y = 0.0f;  // ? the original leaves y (sp+20) unwritten; vec_xz_offset / dir8_to read only x and z
        origin.z = 0.0f;
        s32 dir = dir8_to(&opp_point, &self_point);
        f32 from_centre = vec_xz_offset(&origin, &self_point, nullptr);
        if (100.0 < (f64)from_centre) {  // f64 at 0x801510F0
            s32 outward = dir8_to(&origin, &self_point);
            s32 outward_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)outward);  // the dir8 angles
            s32 dir_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)dir);
            if (abs_i(angle_diff(outward_angle, dir_angle)) < 768)
                dir = (dir + ((u8)chance_check(500) ? 2 : -2)) & 7;
        }
        u16 dpad = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
        g_ai_cur_block->held = (u16)(dpad | btn::CDown);  // | 4
        s32 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)((roll & 7) + 8);
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {
            u16 timer = (u16)(block->mode_timer - 1);
            block->mode_timer = timer;
            if ((s16)timer >= 0)
                return;
            block->pressed = btn::DPad;  // 0xF00
            block->step = (u16)(block->step + 1);
            return;
        }
        if (own_state == state::RunningRopeRebound) {
            block->step = (u16)(step + 1);
            return;
        }
    } else if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {
            block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (own_state == state::RunningRopeRebound)
            return;
    } else {
        return;
    }
    // back to mode 0 (think)
    block = g_ai_cur_block;
    u16 where = block->flags;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)(u16)g_ai_opp->state;
    block->flags = (u16)(where & 0xFFFC);
}

// N64 0x80112458: Mode 37: backing off: the direction away from the opponent (turned two aside when that
// points outward from more than 100 out), held for 15-30 frames while standing (state 1); then mode 0.
// No Mercy: ai_mode_45_back_off (0x80104648).
// - ai_avoid_outward written out (the dir8 angles at 0x8014E650).
// - Step 1 tests the wrestler's own state 1 instead of situation 1; the timer is a u16 tested as s16.
// - Mode 0 is set inline.
void ai_mode_37_back_off() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 origin;
        origin.x = 0.0f;
        origin.y = 0.0f;  // ? the original leaves y (sp+20) unwritten; vec_xz_offset / dir8_to read only x and z
        origin.z = 0.0f;
        s32 dir = dir8_to(&opp_point, &self_point);
        f32 from_centre = vec_xz_offset(&origin, &self_point, nullptr);
        if (100.0 < (f64)from_centre) {  // f64 at 0x801510F8
            s32 outward = dir8_to(&origin, &self_point);
            s32 outward_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)outward);  // the dir8 angles
            s32 dir_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)dir);
            if (abs_i(angle_diff(outward_angle, dir_angle)) < 768)
                dir = (dir + ((u8)chance_check(500) ? 2 : -2)) & 7;
        }
        u16 dpad = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
        block = g_ai_cur_block;
        block->pending = dpad;
        block->held = dpad;
        s32 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)((roll & 0xF) + 15);
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::Standing) {
        u16 timer = block->mode_timer;
        block->mode_timer = (u16)(timer - 1);
        if ((s16)timer > 0) {
            block->held = block->pending;
            return;
        }
    }
    // back to mode 0 (think)
    u16 where = block->flags;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(where & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x801128C0: Mode 40: walking up to a downed opponent: the direction toward it (pending), held each frame;
// mode 0 (set inline) within reach (its lying body's distance + 75 when its situation is 8, else 120), when
// the opponent's state has changed, or when it stops standing (state 1). The hold is written even after.
// No Mercy: ai_mode_48_approach_downed (0x80104BB8). The opponent's situation for the body reach is 8 (No
// Mercy's 15); the reach compare is f32 (c.lt.s); mode 0 is set inline. Otherwise no difference found.
void ai_mode_40_approach_downed() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 dir = dir8_to(&self_point, &opp_point);
        u16 dpad = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
        block = g_ai_cur_block;
        block->pending = dpad;
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    f32 reach;
    if (block->sit_opp == 8) {
        Body body;
        lying_body_axis(g_ai_opp, &body, 0);
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        reach = (f32)((f64)body_radius_toward(&body, &self_point) + 75.0);  // f64 at 0x80151100
    } else {
        reach = 120.0f;  // 0x42F00000
    }
    block = g_ai_cur_block;
    if (block->dist < reach) {
        // back to mode 0 (think)
        u16 where = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(where & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block = g_ai_cur_block;
    }
    Wrestler *o = g_ai_opp;
    if (block->opp_state != o->state) {
        u16 where = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)(u16)o->state;
        block->flags = (u16)(where & 0xFFFC);
    }
    if (g_ai_self->state != state::Standing) {
        block = g_ai_cur_block;
        u16 where = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(where & 0xFFFC);
    }
    block = g_ai_cur_block;
    block->held = block->pending;
}

// N64 0x80112C4C: Mode 43, a running strike: walks away until 220 from the opponent, picks a strike (or,
// holding a weapon with no weak-opponent plan, B) and its reach, runs (C-down), and at the opponent on the run
// holds the move's buttons; beyond reach it may press the d-pad or hold R; then waits out the run.
// No Mercy: ai_mode_51_running_strike (0x80104E18).
// - Steps switch on the CPU's own state, not its situation.
// - A running rebound (state 4) advances the step instead of setting a mode.
// - The weapon button is always B (no rules check).
// - The reach is one global (0x80158968), not a block field.
// - The d-pad / R choice also advances to a step 3 that presses the d-pad while the run lasts.
// - The list slot's out pointer is ai_update's s0 (see step 1).
// What it does:
// - step 0: under 220 (perceived): hold the inward d-pad by the opponent's zone (0x8014E648), away from it; else step 1
// - step 1: hold C-down; pick the move and its reach (or B with list entry 14's reach); step 2
// - step 2, by its state: run (3) on its run step: within reach + 20 hold the move; else, the opponent not in
//   situation 14 / 25, a skill roll and beyond 160: d-pad (armed with trait 38 == 3, or 50 %) or R, step 3;
//   rebound (4), 7, 8: step 3; else think
// - step 3: run (3): press the d-pad; rebound (4), 6-8: wait; else think
void ai_mode_43_running_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        if ((f64)block->dist_p < 220.0)  // 0x80151108
            block->held = mem_u16(A_CORNER_IN_DPAD + 2u * (u32)(s32)block->zone_opp);  // No Mercy A_CORNER_DPAD + 2 x (zone + 4)
        else
            block->step = (u16)(step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        block->held = btn::CDown;  // 4
        f32 reach;
        // 0x8016EEE8: the weak-opponent plan flag by slot; weapon_flags 0x01: holding a weapon
        if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) == 0 && (self->weapon_flags & weapon_flags::HoldingWeapon)) {
            block->pending = btn::B;  // 0x4000
            // the CPU list block (0x8016EAE0, 120 bytes a slot) entry 14 (+0x70): the weapon's reach
            reach = mem_f32(A_AI_MOVE_REACH_14 + 120u * (u32)(s32)self->slot);
        } else {
            s8 kind = (g_ai_opp->frame_flags & frame_flags::HeldUpsideDown) ? 7 : 6;
            // ? a2 (the list slot's out address) is s0, which this function never sets: it is ai_update's s0 at
            // the g_ai_modes call (0x800FAF68). That is 0x8014D298 (the stuck-mode timers, s16[4]) when the
            // watchdog found the same mode as last frame, else ai_update's stack (sp+32, its body record). The
            // byte is read straight back (lb 0(s0)). On the 0x8014D298 path the slot's timer was just counted up
            // (never 0 here); on the other it was cleared to 0. The stack path is not expressible in the decomp.
            if (mem_s16(A_AI_STUCK_TIME + 2u * (u32)(s32)self->slot) == 0)
                WM_UNDECOMPILED("list slot written through ai_update's stack (s0 = sp+32)");
            u16 buttons = ai_pick_strike_move(1, kind, A_AI_STUCK_TIME);
            g_ai_cur_block->pending = buttons;
            // ? this overwrites the high byte of slot 0's stuck-mode timer with the list slot
            s8 list_slot = mem_s8(A_AI_STUCK_TIME);
            // the CPU list block (0x8016EAE0, 120 bytes a slot, 8 bytes an entry): the entry's reach
            reach = mem_f32(A_AI_MOVE_REACH + 8u * (u32)(15 * (s32)g_ai_self->slot + (s32)list_slot));
        }
        mem_wf32(0x80158968, reach);  // the move's reach (No Mercy's AI_REACH, per block there)
        block = g_ai_cur_block;
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 2) {
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::RunningRopeRebound) {
            block = g_ai_cur_block;
            block->step = (u16)(block->step + 1);
            return;
        }
        if (own_state == state::Running) {
            if (self->state_step != step)
                return;
            if ((f64)block->dist < (f64)mem_f32(0x80158968) + 20.0) {  // 20.0: 0x80151110
                block->held = block->pending;
                return;
            }
            s16 opp_situation = block->sit_opp;
            if (!(opp_situation != 14 && opp_situation != 25))
                return;
            if (!(s8)chance_check(block->skill))
                return;
            block = g_ai_cur_block;
            if (!(160.0 < (f64)block->dist_p))  // 0x80151118
                return;
            // own_state is 3 here
            if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == own_state) {
                block->pressed = btn::DPad;  // 0xF00
            } else if ((s8)chance_check(500)) {
                g_ai_cur_block->pressed = btn::DPad;
            } else {
                g_ai_cur_block->held = btn::R;  // 16
            }
            block = g_ai_cur_block;
            block->step = (u16)(block->step + 1);
            return;
        }
        if (own_state >= state::RunningShoulderBlock && own_state < state::ApronDodge) {  // 7, 8
            block = g_ai_cur_block;
            block->step = (u16)(block->step + 1);
            return;
        }
        // states under 3, 5, 6, 9 and up
    } else if (step == 3) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::RunningRopeRebound)
            return;
        if (own_state < state::RunnerBump) {
            if (own_state == state::Running) {
                block->pressed = btn::DPad;
                return;
            }
        } else if (own_state < state::ApronDodge) {
            if (own_state >= state::RunningRButtonMove)  // 6, 7, 8
                return;
        }
        // states under 3, 5, 9 and up
    } else {
        return;
    }
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x80113030: Mode 45, struggling while dazed, off balance or knocked back.
// - A roll on skill x the struggle rate, then a skill x 1.25 roll picks the button by the opponent's situation
//   (10: A or L, 50 / 50; 6, 17, 22: R; else B; failing it B).
// - In states 53 / 54 / 56 the button is pressed and held, unless its time down (53: escape) or animation
//   (54 / 56) is under 3 frames with the two in different places other than ring and apron, or both on the cage
//   wall (where-class 0xEE40).
// - Any other state ends the mode, but only on a frame where the first roll passed.
// No Mercy: ai_mode_53_react_dazed (0x80105134).
// - No x 1.2 rate bonus by level; the second roll is skill x 1.25 (No Mercy 1.15).
// - The opponent situations are 10 / 6, 17, 22 (No Mercy 11 / 8, 25, 26).
// - It checks its own state (53, 54, 56), not its situation, and the where mask is 0xEE40 (No Mercy 0xE0FE).
void ai_mode_45_react_dazed() {
    f32 rate = ai_struggle_rate(g_ai_cur_block);
    if (!(s8)chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate)))
        return;
    if ((s8)chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 1.25))) {  // 1.25: 0x80151120
        s16 opp_situation = g_ai_cur_block->sit_opp;
        if (opp_situation == 10) {
            if ((s8)chance_check(500))
                g_ai_cur_block->pending = btn::A;  // 0x8000
            else
                g_ai_cur_block->pending = btn::L;  // 32
        } else if (opp_situation == 6 || opp_situation == 17 || opp_situation == 22) {
            g_ai_cur_block->pending = btn::R;      // 16
        } else {
            g_ai_cur_block->pending = btn::B;      // 0x4000
        }
    } else {
        g_ai_cur_block->pending = btn::B;
    }
    Wrestler *self = g_ai_self;
    s16 own_state = self->state;
    AiBlock *block;
    // 0xEE40: every where-class but BothInRing, RingVsApron, ApronVsRing, BothOnApron and BothOnFloor
    const u16 outside = ai_flags::RingVsFloor | ai_flags::ApronVsFloor | ai_flags::FloorVsRing | ai_flags::FloorVsApron |
                        ai_flags::RingVsCageWall | ai_flags::CageWallVsRing | ai_flags::BothOnCageWall;
    if (own_state == state::Dazed) {
        block = g_ai_cur_block;
        if ((block->flags & outside) && self->escape < 3)
            return;
    } else if (own_state == state::OffBalance || own_state == state::KnockedBack) {
        block = g_ai_cur_block;
        if ((block->flags & outside) && g_ai_self->anim_frames_left < 3)
            return;
    } else {
        // back to mode 0 (think)
        block = g_ai_cur_block;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
        return;
    }
    u16 pressed = block->pending;
    u16 held = block->pending;
    block->pressed = pressed;
    block->held = held;
}

// N64 0x80113258: Mode 46, getting up.
// - Step 0, by the get-up's step: in the crouch (state_step 2) near the opponent (under 160), in the
//   where-class 0x1010, it holds R and, facing it within 170, rolls on skill and answers what the opponent
//   does; far from it, a third wrestler close by (tag: the opponent's partner in the ring within 130; 0x10400
//   matches: anyone else within 160) makes it hold R and switch focus, else step 1. Before the crouch a skill
//   roll within 160 holds R; after it, step 1.
// - Step 1, up (51 or 1): a skill roll, then against 6 R, against 10 mode 35 or 34.
// - Still getting up (82) it waits; any other state ends the mode.
// No Mercy: ai_mode_54_get_up (0x80105354).
// - Checks its own state (82 get_up, 51 / 1 standing), not its situation.
// - The near branch needs where-class 0x1010 (No Mercy 0x101) and has no favourite-move chance (B / A 50 / 50,
//   the roll's sense differing between the skill and the random path).
// - Opponent situations 1 / 6 / 8 / 10 / 18 (No Mercy 1 / 8 / 11 / 14 / 15); the other cases test the
//   opponent's +0x58 & 3 or place_action_flags & 7.
// - The far branch is the same: R and ai_press_focus_switch (C-right); in the ring is place_action_flags 0x08.
// - Step 1 answers 6 with R and 10 with mode 35 / 34.
// - After a step 0 that does not return early the get-up state check runs even when the mode was just reset.
// What it does:
// - step 0, state_step 2, under 160: where & 0x1010: hold R; facing within 170: skill roll:
//   - 1: B (50 %) else A, think; 10: B, think; 18: A, think; 6: L, step 1; 8: step 1;
//   - else the opponent's +0x58 & 3 or place_action_flags & 7: step 1
//   - failing the roll: a random 0-449: A (50 %) else B, think; 450-899: L, step 1; 900+: release, step 1
// - step 0, state_step 2, 160 or more: the helper checks above, else step 1 (returns)
// - step 0, state_step under 2: a skill roll and under 160: hold R; over 2: step 1
// - then (step 0): state 82 waits, else think
void ai_mode_46_get_up() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        Wrestler *self = g_ai_self;
        s16 getup_step = self->state_step;
        u16 button = 0;
        if (getup_step == 2) {
            if ((f64)block->dist_p < 160.0) {  // 0x80151128
                if (!(block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor)))
                    goto state_check;
                block->held = btn::R;  // 16
                if (!(abs_i(angle_diff(self->facing, block->angle)) < 170))  // angle_diff: angle_diff
                    return;
                if ((s8)chance_check(g_ai_cur_block->skill)) {
                    // jump table 0x80151130 on the opponent's situation - 1 (0-17)
                    s16 situation_index = (s16)(u16)(g_ai_cur_block->sit_opp - 1);
                    if ((u32)(s32)situation_index < 18) {
                        switch (situation_index) {
                        case 0:  // situation 1
                            button = (s8)chance_check(500) ? btn::B : btn::A;
                            goto press_think;
                        case 9:  // situation 10
                            button = btn::B;
                            goto press_think;
                        case 17:  // situation 18
                            button = btn::A;
                            goto press_think;
                        case 7:  // situation 8
                            block = g_ai_cur_block;
                            block->step = (u16)(block->step + 1);
                            goto state_check;
                        case 5:  // situation 6
                            block = g_ai_cur_block;
                            block->held = (u16)(block->held | btn::L);  // 0x20
                            block->step = (u16)(block->step + 1);
                            goto state_check;
                        default:
                            break;
                        }
                    }
                    {
                        Wrestler *o = g_ai_opp;
                        if (o->hold_flags & hold_flags::InHold) {
                            block = g_ai_cur_block;
                            block->step = (u16)(block->step + 1);
                        } else if (o->place_action_flags & 0x07) {
                            block = g_ai_cur_block;
                            block->step = (u16)(block->step + 1);
                        }
                    }
                    goto state_check;
                }
                {
                    s16 roll = (s16)rand_pool_next();
                    if (roll < 450) {
                        button = btn::B;
                        if ((s8)chance_check(500))
                            button = btn::A;
                        goto press_think;
                    }
                    block = g_ai_cur_block;
                    if (roll < 900) {
                        block->held = (u16)(block->held | btn::L);
                        block->step = (u16)(block->step + 1);
                    } else {
                        block->held = 0;
                        block->step = (u16)(block->step + 1);
                    }
                }
                goto state_check;
            }
            // 160 or more away: a third wrestler close by?
            {
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                if ((g_match_type & match_type::Tag) && (self->place_action_flags & place_action_flags::InRing)) {
                    s8 partner_slot = (s8)((u8)g_ai_opp->slot ^ 1);  // the opponent's partner
                    // the original does not check the slot
                    if ((u32)(s32)partner_slot >= 4) WM_UNDECOMPILED("opponent's partner slot outside 0-3");
                    if (g_wrestlers[partner_slot].place_action_flags & place_action_flags::InRing) {
                        if ((f64)vec_xz_offset(&self_point, &g_wrestlers[partner_slot].point_120, nullptr) < 130.0)  // 0x80151178
                            goto focus;
                    }
                }
                if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
                    for (s8 i = 0; i < 4; i++) {
                        Wrestler *other = &g_wrestlers[i];
                        if (other->roster_id == -1)  // -1: no wrestler in the slot
                            continue;
                        if (other->slot == g_ai_self->slot)
                            continue;
                        if (other->slot == g_ai_opp->slot)
                            continue;
                        if ((f64)vec_xz_offset(&self_point, &other->point_120, nullptr) < 160.0)  // 0x80151180
                            goto focus;
                    }
                }
                block = g_ai_cur_block;
                block->step = (u16)(block->step + 1);
                return;
            }
        focus:
            g_ai_cur_block->held = btn::R;
            ai_press_focus_switch();
            return;
        }
        if (getup_step < 2) {
            if ((s8)chance_check(block->skill)) {
                block = g_ai_cur_block;
                if ((f64)block->dist_p < 160.0)  // 0x80151188
                    block->held = btn::R;
            }
        } else {
            block->step = (u16)(step + 1);
        }
        goto state_check;
    press_think:
        // back to mode 0 (think), with the button added to what it holds
        {
            block = g_ai_cur_block;
            u16 held = block->held;
            block->mode = ai_mode::Think;
            block->step = 0;
            block->sub_step = 0;
            block->held = (u16)(held | button);
            block->flags = (u16)(block->flags & 0xFFFC);
            block->opp_state = (s16)g_ai_opp->state;
        }
    state_check:
        if (g_ai_self->state == state::GetUp)
            return;
    } else if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::SettleAfterAnimation || own_state == state::Standing) {
            if ((s8)chance_check(g_ai_cur_block->skill)) {
                block = g_ai_cur_block;
                s16 opp_situation = block->sit_opp;
                if (opp_situation == 6) {
                    block->held = btn::R;
                    return;
                }
                if (opp_situation == 10) {
                    s16 next_mode = (s8)chance_check(500) ? ai_mode::WaitThenGrapple : ai_mode::GrappleEvade;
                    block = g_ai_cur_block;
                    block->mode = next_mode;
                    block->step = 0;
                    block->sub_step = 0;
                    block->opp_state = (s16)g_ai_opp->state;
                    block->flags = (u16)(block->flags & 0xFFFC);
                    return;
                }
            }
        } else if (own_state == state::GetUp) {
            return;
        }
    } else {
        return;
    }
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x80113CEC: Mode 51, a strike at a runner coming at the CPU.
// - Standing (1), with the facings more than 1024 apart and the opponent nearer (perceived) than the CPU list's
//   strike reach (list +0x50 plus +0x54 x 10), it holds B (step 1).
// - The opponent's situation other than 2 / 5 ends the mode.
// - Step 1 lasts while state 36 does.
// No Mercy: ai_mode_59_strike_facing (0x80105AD0). Checks its own state (1, then 36) instead of its situation;
// the opponent situations that keep the mode are 2 / 5 (No Mercy 2 / 3).
void ai_mode_51_strike_facing() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        Wrestler *self = g_ai_self;
        if (self->state == state::Standing) {
            if (!(abs_i(angle_diff(self->facing, g_ai_opp->facing)) < 1025)) {  // angle_diff: angle_diff
                // the CPU list block (0x8016EAE0, 120 bytes a slot): +0x50 reach, +0x54 an s16 step count
                u32 list_offset = 120u * (u32)(s32)g_ai_self->slot;
                f64 extra = (f64)mem_s16(0x8016EB34 + list_offset) * 10.0;  // 10.0: 0x801511A0
                block = g_ai_cur_block;
                f32 reach = (f32)((f64)mem_f32(0x8016EB30 + list_offset) + extra);
                if (block->dist_p < reach) {
                    block->held = btn::B;  // 0x4000
                    block->step = (u16)(block->step + 1);
                    block = g_ai_cur_block;
                }
            }
            s16 opp_situation = block->sit_opp;
            if (!(opp_situation != 5 && opp_situation != 2))
                return;
        }
    } else if (step == 1) {
        if (g_ai_self->state == state::StrikeAtRunner)  // 0x24
            return;
    } else {
        return;
    }
    // back to mode 0 (think)
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)g_ai_opp->state;
}

// N64 0x801146FC: Modes 55 / 56, at an opponent on the floor (place_action_flags 0x20, not climbing on, 122, or 159).
// - Step 0 lines up with it along the ring side to within 50.
// - Step 1, more than 100 past the ring's middle away from the opponent's side, walks toward that side.
// - Step 2 holds C-down and the d-pad toward the ring (55: then A; 56: then the stick up 80).
// - Step 3 waits for the run.
// - On the rebound / run it holds the button and the stick (or presses the d-pad at an opponent that left the
//   floor); then waits out state 124.
// No Mercy: ai_mode_63_walk_to_edge_and_dive (0x80106438).
// - Checks its own state (3, 4, 124) instead of its situation.
// - The opponent is let go on states 122 / 159 (No Mercy situation 48).
// - Step 4 goes to step 5 on state 124, which waits it out (No Mercy waits in step 4; its 5 / 6 are never set).
// - The stick goes to stick_y from the block's stick_pending (+0x0E).
// In detail:
// - step 0 / 1: the opponent not on the floor or in state 122 / 159: think
// - step 0: zone 0 / 2: x offset >= 50 left, <= -50 right; zone 1 / 3: z offset >= 50 down, <= -50 up; |offset| < 50:
//   step 1 (other zones: wait)
// - step 1: zone 0: z < -100 up; 1: x < -100 right; 2: z > 100 down; 3: x > 100 left; else step 2
// - step 2: hold C-down and 0x8014E638[zone]; mode 55: pending A, stick 0; mode 56: pending 0, stick 80; step 3
// - step 3: run (3) waits, rebound (4) step 4, else think
// - step 4: rebound (4), or run (3) with the opponent still on the floor: hold pending and the stick; run (3)
//   otherwise: press the d-pad; 124: step 5; else think
// - step 5: 124 waits, else think
void ai_mode_55_walk_to_edge_and_dive() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if ((u32)(s32)step >= 6)
        return;
    switch (step) {  // jump table 0x801512A8
    case 0: {
        Wrestler *o = g_ai_opp;
        if (!(o->place_action_flags & place_action_flags::OnFloor) || o->state == state::ClimbOnto || o->state == state::ThroughRopesIntoRing)
            goto think;
        s16 zone = g_ai_cur_block->zone_opp;
        f32 offset;
        if (zone == ring_side::Far || zone == ring_side::Near) {
            offset = mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT);
            f64 wide_offset = (f64)offset;
            if (50.0 <= wide_offset)  // 0x801512C0
                g_ai_cur_block->held = btn::DLeft;   // 512
            if (wide_offset <= -50.0)  // 0x801512C8
                g_ai_cur_block->held = btn::DRight;  // 256
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            offset = mem_f32(A_AI_SELF_POINT + 8) - mem_f32(A_AI_OPP_POINT + 8);
            f64 wide_offset = (f64)offset;
            if (50.0 <= wide_offset)  // 0x801512D0
                g_ai_cur_block->held = btn::DDown;   // 1024
            if (wide_offset <= -50.0)  // 0x801512D8
                g_ai_cur_block->held = btn::DUp;     // 2048
        } else {
            return;
        }
        if (!((f64)absf(offset) < 50.0))
            return;
        block = g_ai_cur_block;
        block->step = (u16)(block->step + 1);
        return;
    }
    case 1: {
        Wrestler *o = g_ai_opp;
        if (!(o->place_action_flags & place_action_flags::OnFloor) || o->state == state::ClimbOnto || o->state == state::ThroughRopesIntoRing)
            goto think;
        block = g_ai_cur_block;
        s16 zone = block->zone_opp;
        if (zone == ring_side::Far) {
            if ((f64)mem_f32(A_AI_SELF_POINT + 8) < -100.0) {  // 0x801512E0
                block->held = btn::DUp;
                return;
            }
        } else if (zone == ring_side::Right) {
            if ((f64)mem_f32(A_AI_SELF_POINT) < -100.0) {  // 0x801512E8
                block->held = btn::DRight;
                return;
            }
        } else if (zone == ring_side::Near) {
            if (100.0 < (f64)mem_f32(A_AI_SELF_POINT + 8)) {  // 0x801512F0
                block->held = btn::DDown;
                return;
            }
        } else if (zone == ring_side::Left) {
            if (100.0 < (f64)mem_f32(A_AI_SELF_POINT)) {  // 0x801512F8
                block->held = btn::DLeft;
                return;
            }
        } else {
            return;
        }
        block->step = (u16)(block->step + 1);
        return;
    }
    case 2: {
        block = g_ai_cur_block;
        u16 dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)block->zone_opp);  // No Mercy A_SIDE_IN_DPAD: toward the ring
        s16 cur_mode = block->mode;
        block->held = (u16)(dpad | btn::CDown);
        if (cur_mode == ai_mode::WalkToEdgeAndDive) {
            block->pending = btn::A;      // 0x8000
            block->stick_pending = 0;
        }
        block = g_ai_cur_block;
        if (block->mode == ai_mode::WalkToEdgeAndDiveAlternate) {
            block->pending = 0;
            block->stick_pending = 80;
        }
        goto next_step;
    }
    case 3: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running)
            return;
        if (own_state == state::RunningRopeRebound)
            goto next_step;
        goto think;
    }
    case 4: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::RunningRopeRebound)
            goto hold_pending;
        if (own_state < state::RunnerBump) {
            if (own_state == state::Running) {
                Wrestler *o = g_ai_opp;
                if (!(o->place_action_flags & place_action_flags::OnFloor) || o->state == state::ClimbOnto || o->state == state::ThroughRopesIntoRing) {
                    g_ai_cur_block->pressed = btn::DPad;  // 0xF00
                    return;
                }
                goto hold_pending;
            }
            goto think;
        }
        if (own_state == state::RunningMoveOffTheSide)
            goto next_step;
        goto think;
    }
    case 5:
        if (g_ai_self->state == state::RunningMoveOffTheSide)
            return;
        goto think;
    }
    return;
hold_pending:
    block = g_ai_cur_block;
    block->held = block->pending;
    block->stick_y = (s8)block->stick_pending;
    return;
next_step:
    block = g_ai_cur_block;
    block->step = (u16)(block->step + 1);
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x80114BA4: Modes 57 / 58, a run into the opponent's corner to climb and wait there.
// - Step 0, in the ring with the corner free (ai_corner_is_free) or on the apron (in a tag match unless rule 0x40
//   or role_flags 0x08, not with partner flags 0x03): presses C-down and holds the corner's d-pad with C-down.
// - Step 1 holds it standing (up to 30 frames); running, step 2.
// - Step 2 holds it while running (3) or in 162 / 163, the perch (10) step 3, a rebound (4) step 4.
// - Step 3 on the perch holds C-down until act_flags == 2.
// - Step 4 on the perch answers the opponent's state (below).
// - Step 5 presses the d-pad while running, but nothing sets it: after a rebound step 4 thinks (not on the perch).
// No Mercy: ai_mode_65_run_to_corner_and_climb (0x801068AC).
// - Steps check its own state, not its situation.
// - The apron branch has the tag-match / rule 0x40 / role_flags 0x08 conditions and partner flags 0x03.
// - Step 1 counts while standing and moves on when running (3); a rebound in step 2 jumps to step 4 (No Mercy:
//   stop the run).
// - act_flags are compared for equality (2, 8).
// - Step 4 picks by the opponent's state (No Mercy: situation) and mode 58 has its own branch (C-down and R
//   unless the opponent is carried, 141).
// - A step 5 exists, never reached.
// Step 4 in detail:
// - step 4, by the opponent's state: 141 carried: C-down unless its +0x58 & 2; 52 / 53: a taunt by chance
//   (trait 39 not 2, not meter_flags 0x02, down at least 31, 20 %); 121 / 122 / 158 / 159: C-down and R; else its
//   place_action_flags 0x01: C-down; else C-down and R unless within list +0x60 (perceived), beyond 160 and not running
void ai_mode_57_run_to_corner_and_climb() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if ((u32)(s32)step >= 6)
        return;
    switch (step) {  // jump table 0x80151300
    case 0: {
        block = g_ai_cur_block;
        Wrestler *self = g_ai_self;
        block->mode_timer = 0;
        u16 location = self->place_action_flags;
        if (location & place_action_flags::InRing) {
            if (!(s8)ai_corner_is_free(block->quad_opp))
                goto think;
        } else {
            if (!(location & place_action_flags::OnApron))
                return;
            if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) &&
                !(self->role_flags & role_flags::Legal) && (self->partner_hold_flags & hold_flags::InHold))
                goto think;
        }
        block = g_ai_cur_block;
        s16 quad = block->quad_opp;
        block->pressed = btn::CDown;  // 4
        u16 buttons = (u16)(mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)quad) | btn::CDown);  // No Mercy A_CORNER_DPAD
        block->step = (u16)(block->step + 1);
        block->pending = buttons;
        block->held = buttons;
        return;
    }
    case 1: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Standing) {
            block = g_ai_cur_block;
            u16 timer = (u16)(block->mode_timer + 1);
            block->mode_timer = timer;
            if (!((s16)timer < 31))
                goto think;
            u16 pending = block->pending;
            block->pressed = btn::CDown;
            block->held = pending;
            return;
        }
        if (own_state == state::Running)
            goto next_step;
        goto think;
    }
    case 2: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::TurnbucklePerch)
            goto next_step;
        if (own_state < state::IrishWhipAttacker) {
            if (own_state == state::Running)
                goto hold_pending;
            if (own_state == state::RunningRopeRebound) {  // straight to step 4
                g_ai_cur_block->step = 4;
                return;
            }
            goto think;
        }
        if (own_state < state::RunningGrappleAttacker && own_state >= state::LeapOverDownedOpponent)  // 0xA2, 0xA3
            goto hold_pending;
        goto think;
    }
    case 3: {
        Wrestler *self = g_ai_self;
        if (self->state != state::TurnbucklePerch)
            goto think;
        block = g_ai_cur_block;
        block->held = btn::CDown;
        if (self->act_flags != act_flags::Perched)
            return;
        block->step = (u16)(block->step + 1);
        return;
    }
    case 4: {
        Wrestler *self = g_ai_self;
        if (self->state != state::TurnbucklePerch)
            goto think;
        if (self->act_flags == act_flags::Taunting)
            goto hold_c_down;
        block = g_ai_cur_block;
        if (block->mode == ai_mode::RunToCornerAndClimbAlternate) {
            if (g_ai_opp->state == state::CarryDefender)  // carried
                goto carried;
            block->held = btn::CDown;
            block->pressed = btn::R;  // 16
            return;
        }
        {
            Wrestler *o = g_ai_opp;
            s16 opp_state = o->state;
            if (opp_state >= state::KnockedOverTopRope) {
                if (opp_state == state::CarryDefender)
                    goto carried;
                if (opp_state < state::CarryDefender || opp_state >= state::GrappleFromFloorToApronAttacker)
                    goto opp_other;
                if (opp_state >= state::ThroughRopesOutOfRing)  // 0x9E / 0x9F
                    goto c_down_and_r;
                goto opp_other;
            }
            if (opp_state >= state::DropDown)  // 0x79 / 0x7A
                goto c_down_and_r;
            if (opp_state >= state::OffBalance || opp_state < state::LyingDown)
                goto opp_other;
            // 52 / 53 (0x34, 0x35 dazed): a taunt by chance
            if (mem_s8(A_AI_TRAIT_39) == 2)
                return;
            if (self->meter_flags & meter_flags::Special)
                return;
            if (block->opp_down < 31)
                return;
            if (!(s8)chance_check(200))
                return;
            g_ai_cur_block->held = btn::CDown;
            ai_stick_taunt();  // a random stick push (No Mercy ai_stick_taunt)
            return;
        }
    carried:
        if (g_ai_opp->hold_flags & hold_flags::Held)
            return;
        block->held = btn::CDown;
        return;
    opp_other: {
        Wrestler *o = g_ai_opp;
        if (o->place_action_flags & place_action_flags::Busy)
            goto hold_c_down;
        block = g_ai_cur_block;
        f32 dist = block->dist_p;
        // the CPU list block (0x8016EAE0, 120 bytes a slot) +0x60: a reach
        if (!(dist < mem_f32(A_AI_RUN_ATTACK_REACH + 120u * (u32)(s32)g_ai_self->slot)))
            goto c_down_and_r;
        if (!(160.0 < (f64)dist))  // 0x80151318
            goto c_down_and_r;
        if (o->state != state::Running)
            return;
        goto c_down_and_r;
    }
    }
    case 5: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {
            g_ai_cur_block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (own_state == state::RunningRopeRebound)
            return;
        goto think;
    }
    }
    return;
hold_c_down:
    g_ai_cur_block->held = btn::CDown;
    return;
c_down_and_r:
    block = g_ai_cur_block;
    block->held = btn::CDown;
    block->pressed = btn::R;
    return;
hold_pending:
    block = g_ai_cur_block;
    block->held = block->pending;
    return;
next_step:
    block = g_ai_cur_block;
    block->step = (u16)(block->step + 1);
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)g_ai_opp->state;
}

// N64 0x801151B8: Mode 59, at an opponent in the ring from the apron (not in 0x10400 matches).
// No Mercy: ai_mode_67_vs_carried (0x80106D44). What differs:
// - it reads its own state, not its situation
// - it ends at once in 0x10400 matches (No Mercy: rule OverTheTop)
// - on the apron the tag / rule 0x40 / role_flags checks gate the partner test, and a pass goes to step 2
//   (No Mercy 3)
// - there is no d-pad-down step
// - the line-up step (2) presses on only past the opponent's place_action_flags 0x01 (No Mercy: action_flags / state
//   130)
// - a rebound in step 1 goes to step 5, and settle (51) / 158 / 121 wait
// Steps:
// - Step 0, in the ring: C-down and C-up with the d-pad away from the ring (0x8014E630 by the opponent's
//   zone), step 1.
// - Step 0, on the apron (in a tag match without rule 0x40 or role_flags 0x08, only with partner flags 0x02,
//   allowed into the ring, a partner or partner's opponent under 128 health, and a 20 % roll): step 2.
// - Step 1 holds it while running or in 162 / 163, standing on the apron step 2, rebounding step 5. By its
//   state: 51, 158, 121: wait; 3, 162, 163: hold pending; 1: on the apron step 2, else think; 4: step 5;
//   else think
// - Step 2 walks the apron until straight across (within 340 of the side's angle), then, the opponent not at
//   place_action_flags 0x01, step 3.
// - Step 3: A and the d-pad toward the ring.
// - Step 4 waits out state 130.
// - Step 5 presses the d-pad while running.
void ai_mode_59_apron_to_ring_move() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if ((u32)(s32)step >= 6)
        return;
    switch (step) {  // jump table 0x80151320
    case 0: {
        u32 match_type_bits = g_match_type;
        if (match_type_bits & (match_type::Elimination | match_type::TripleThreat))
            goto think;
        Wrestler *self = g_ai_self;
        u16 location = self->place_action_flags;
        if (!(location & (place_action_flags::InRing | place_action_flags::OnApron)))
            goto think;
        if (!(location & place_action_flags::OnApron)) {
            // in the ring: out on to the apron
            block = g_ai_cur_block;
            s16 zone = block->zone_opp;
            u16 step_now = block->step;
            u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)zone);  // No Mercy A_SIDE_DPAD: away from the ring
            block->step = (u16)(step_now + 1);
            u16 buttons = (u16)(dpad | btn::CUp | btn::CDown);  // 0x0C
            block->pending = buttons;
            block->held = buttons;
            return;
        }
        if ((match_type_bits & match_type::Tag) && !(g_match_rules & match_rules::NoTag) &&
            !(self->role_flags & role_flags::Legal)) {
            if (!(self->partner_hold_flags & hold_flags::Held))
                return;
            if (!(s8)illegal_man_may_be_in_ring(self->slot))
                return;
            // A_AI_PARTNER / A_AI_PARTNER_OPP: the partner's and the partner's opponent's records (N64 pointers)
            Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
            if (!(partner->health < 128)) {
                Wrestler *partner_opp = &g_wrestlers[(mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 1172u];
                if (!(partner_opp->health < 128))
                    return;
            }
            if (!(s8)chance_check(200))
                return;
        }
        g_ai_cur_block->step = 2;
        return;
    }
    case 1: {
        Wrestler *self = g_ai_self;
        s16 self_state = self->state;
        if (self_state == state::SettleAfterAnimation)
            return;
        if (self_state < state::LyingDown) {
            if (self_state == state::Running)
                goto hold_pending;
            if (self_state < state::RunningRopeRebound) {
                if (self_state == state::Standing) {
                    if (!(self->place_action_flags & place_action_flags::OnApron))
                        goto think;
                    goto next_step;
                }
                goto think;
            }
            if (self_state == state::RunningRopeRebound) {
                g_ai_cur_block->step = 5;
                return;
            }
            goto think;
        }
        if (self_state == state::ThroughRopesOutOfRing)  // 0x9E
            return;
        if (self_state < state::ThroughRopesIntoRing) {
            if (self_state == state::DropDown)
                return;
            goto think;
        }
        if (self_state < state::RunningGrappleAttacker && self_state >= state::LeapOverDownedOpponent)  // 0xA2 / 0xA3
            goto hold_pending;
        goto think;
    }
    case 2: {
        if (!(g_ai_self->place_action_flags & place_action_flags::OnApron))
            goto think;
        if (!(g_ai_opp->place_action_flags & place_action_flags::InRing))
            goto think;
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        f32 to_opp[4];  // sp+16: dx, xz distance, dz, then the angle as an s32
        vec_xz_offset(&self_point, &opp_point, to_opp);  // the return value is dropped
        s32 angle;
        std::memcpy(&angle, &to_opp[3], 4);  // lw 28(sp)
        // 0x8014E600: s32 angles by ring zone (No Mercy A_SIDE_IN_ANGLES)
        s32 side_angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)g_ai_cur_block->zone_self);
        if (abs_i(angle_diff(angle, side_angle)) < 341) {  // angle_diff: angle_diff
            if (g_ai_opp->place_action_flags & place_action_flags::Busy)
                return;
            goto next_step;
        }
        block = g_ai_cur_block;
        if (block->zone_self & 1) {
            if (mem_f32(A_AI_OPP_POINT + 8) < mem_f32(A_AI_SELF_POINT + 8))
                block->held = btn::DDown;  // 1024
            else
                block->held = btn::DUp;    // 2048
        } else {
            if (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT))
                block->held = btn::DLeft;  // 512
            else
                block->held = btn::DRight; // 256
        }
        return;
    }
    case 3: {
        block = g_ai_cur_block;
        s16 zone = block->zone_self;
        u16 step_now = block->step;
        u16 dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)zone);  // No Mercy A_SIDE_IN_DPAD: toward the ring
        block->pressed = btn::A;  // 0x8000
        block->step = (u16)(step_now + 1);
        block->held = dpad;
        return;
    }
    case 4:
        if (g_ai_self->state == state::ApronToRingMove)  // 0x82
            return;
        goto think;
    case 5: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            g_ai_cur_block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (self_state == state::RunningRopeRebound)
            return;
        goto think;
    }
    }
    return;
hold_pending:
    block = g_ai_cur_block;
    block->held = block->pending;
    return;
next_step:
    block = g_ai_cur_block;
    block->step = (u16)(block->step + 1);
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x801155CC: Mode 60: the run.
// No Mercy: ai_mode_68_run (0x8010711C). What differs:
// - step 1 reads the CPU's own state (+0x0A: 3 running, 1 / 51, 4) instead of its situation
// - B and the stop each advance to step 2 instead of setting a mode (B is held, not held every frame)
// - state 4 goes to step 2 too
// - step 2 is new: a state table, 0xF00 pressed while running (state 3); the quarter turn is step 3
// - the step is read as s16, the mode timer is a u16 checked as s16, and mode 0 is set inline
// The run: C-down (with the pending direction too when the mode before this one was 124); while running, B
// within 150 at run step 2, or, with run_flags 0x01 and the CPU between the opponent and the partner, the run's stop
// (0xF00 pressed); standing again (or state 51), 20 frames a quarter round the opponent; then back to
// mode 0 (think).
// By step:
// - step 0: hold C-down; if history entry 1 (0x8016ECDA + 20 x slot) is mode 124, hold pending | C-down; step 1
// - step 1: by its state: 3 (run): B at run step 2 within 150 (dist_p), else with run_flags 0x01 the angle gap
//   test against the partner, pressing 0xF00; 4: step 2; 1 / 51: pending = the d-pad a quarter round the
//   opponent, mode timer 20, step 3; else think
// - step 2: by its state: 3: press 0xF00; 4 / 6 / 7 / 42: wait; else think
// - step 3: while standing (1) with the timer, counted down, above 0, hold pending; else think
void ai_mode_60_run() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        Wrestler *self = g_ai_self;
        s16 self_state = self->state;
        if (self_state == state::Running) {
            if (self->state_step == 2 && (f64)block->dist_p < 150.0) {  // 150.0: f64 at 0x80151338
                block->held = btn::B;                                    // 16384
                block->step = (u16)(block->step + 1);
                return;
            }
            if (!(g_ai_self->run_flags & run_flags::Directed))
                return;
            // A_AI_SELF_POINT / A_AI_OPP_POINT live in RDRAM: copied to host temporaries.
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
            f32 to_opp[4];      // sp+16: dx, distance, dz, then the angle as an s32
            f32 to_partner[4];  // sp+32
            vec_xz_offset(&self_point, &opp_point, to_opp);
            // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet); +172 is point_120.
            u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
            if (partner_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER out of range (the original does not check)");
            vec_xz_offset(&self_point, &g_wrestlers[partner_index].point_120, to_partner);
            s32 angle_opp, angle_partner;
            std::memcpy(&angle_opp, &to_opp[3], 4);          // lw sp+28
            std::memcpy(&angle_partner, &to_partner[3], 4);  // lw sp+44
            if (2048 - abs_i(angle_diff(angle_opp, angle_partner)) < 227) {
                AiBlock *cur_block = g_ai_cur_block;
                cur_block->pressed = btn::DPad;  // 0xF00: the whole d-pad
                cur_block->step = (u16)(cur_block->step + 1);
            }
            return;
        }
        if (self_state == state::RunningRopeRebound) {
            block->step = (u16)(step + 1);
            return;
        }
        if (self_state == state::Standing || self_state == state::SettleAfterAnimation) {
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
            s16 dir = (s16)dir8_to(&self_point, &opp_point);  // dir8 toward the opponent
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->pending = mem_u16(A_DIR8_BUTTONS + 2u * (u32)((dir + 2) & 7));  // d-pad by dir8
            cur_block->mode_timer = 20;
            cur_block->step = 3;
            return;
        }
    } else if (step == 0) {
        block->held = btn::CDown;  // 4
        // 0x8016ECDA + 20 x slot: entry 1 of the slot's AI mode history (the mode before this one)
        if (mem_s16(0x8016ECDA + 20u * (u32)(s32)g_ai_self->slot) == ai_mode::ApronRunAndClimbIn)
            block->held = (u16)(block->pending | btn::CDown);
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (u16)(cur_block->step + 1);
        return;
    } else if (step == 2) {
        // jump table 0x80151340 on state - 3 (0-39): 0: press; 1, 3, 4, 39: wait; else think
        u32 state_index = (u32)(s32)(s16)(g_ai_self->state - state::Running);
        if (state_index < 40) {
            if (state_index == 0) {  // state 3: running
                g_ai_cur_block->pressed = btn::DPad;  // 0xF00
                return;
            }
            if (state_index == 1 || state_index == 3 || state_index == 4 || state_index == 39)  // states 4, 6, 7, 42
                return;
        }
    } else if (step == 3) {
        if (g_ai_self->state == state::Standing) {
            u16 timer = (u16)(block->mode_timer - 1);
            block->mode_timer = timer;
            if ((s16)timer > 0) {
                block->held = block->pending;
                return;
            }
        }
    } else {
        return;
    }
    // back to mode 0 (think)
    AiBlock *cur_block = g_ai_cur_block;
    cur_block->mode = ai_mode::Think;
    cur_block->step = 0;
    cur_block->sub_step = 0;
    cur_block->opp_state = (s16)(u16)g_ai_opp->state;
    cur_block->flags = (u16)(cur_block->flags & 0xFFFC);
}

// N64 0x801158C0: Mode 61: holding a caught kick: waits a time from the style tables (15 +- 7 against an
// opponent in finisher mode, meter_flags 0x04), then presses A or B at even odds; back to mode 0 (think) once
// out of state 116.
// No Mercy: ai_mode_69_kick_catch (0x8010735C). What differs:
// - the style index is trait byte 21 of attrs divided by 3 (No Mercy reads A_AI_TRAIT_35 directly)
// - the tables are u16 (lhu); the mode timer is a u16 checked as s16
// - step 2 checks the CPU's own state (116) instead of its situation (34)
// - mode 0 is set inline
// By step:
// - step 0: base / spread = 15 / 7 (opponent meter_flags 0x04), else from 0x8014DD64 / 0x8014DD70 by
//   trait / 3, 15 / 5 on a 10 % roll; timer = base + roll % (2 x spread) - spread; step 1
// - step 1: count the timer down; below 0: press A or B (50 %), step 2
// - step 2: out of state 116: think
void ai_mode_61_kick_catch() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        u16 base, spread;
        if (g_ai_opp->meter_flags & meter_flags::FinisherMode) {
            base = 15;
            spread = 7;
        } else {
            // attrs: an N64 pointer to the wrestler's attribute block; byte 21 (No Mercy's trait 35?)
            s8 trait = (s8)mem_u8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class));
            s32 table_offset = (s32)(s8)(trait / 3) * 2;
            base = mem_u16(0x8014DD64 + (u32)table_offset);
            spread = mem_u16(0x8014DD70 + (u32)table_offset);
            if ((u8)chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s16 roll = (s16)rand_pool_next();
        s32 range = (s32)(s16)spread * 2;
        s32 roll_in_range = WM_REM(roll, range);
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (u16)(cur_block->step + 1);
        cur_block->mode_timer = (u16)((u32)base + (u32)roll_in_range - (u32)spread);
    } else if (step == 1) {
        u16 timer = (u16)(block->mode_timer - 1);
        block->mode_timer = timer;
        if ((s16)timer >= 0)
            return;
        if ((u8)chance_check(500))
            g_ai_cur_block->pressed = btn::A;  // 0x8000
        else
            g_ai_cur_block->pressed = btn::B;  // 16384
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (u16)(cur_block->step + 1);
    } else if (step == 2) {
        if (g_ai_self->state == state::CaughtLegHolder)
            return;
        // back to mode 0 (think)
        u16 block_flags = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(block_flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    }
}

// N64 0x80115ABC: Mode 62: its kick caught: A or B at even odds kept as pending and held while in state 117;
// then back to mode 0 (think).
// No Mercy: ai_mode_70_leg_caught (0x801074E4). Step 1 checks the CPU's own state (117) instead of its
// situation (35); mode 0 is set inline.
// - step 0: pending = A or B (50 %); step 1
// - step 1: in state 117 hold pending; else think
void ai_mode_62_leg_caught() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        if ((u8)chance_check(500))
            g_ai_cur_block->pending = btn::A;  // 0x8000
        else
            g_ai_cur_block->pending = btn::B;  // 16384
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (u16)(cur_block->step + 1);
    } else if (step == 1) {
        if (g_ai_self->state == state::CaughtLegHeld) {
            block->held = block->pending;
            return;
        }
        // back to mode 0 (think)
        u16 block_flags = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(block_flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    }
}

// N64 0x80115C94: Mode 64: walks along its ring side toward its team's corner (slot 2 the other way): the
// side's d-pad, past 330 (-330 for slot 2) the other; back to mode 0 (think) on reaching the team's own
// quarter (0, or 2 for slot 2), still holding the d-pad that frame.
// No Mercy: ai_mode_72_walk_to_team_corner (0x80107668). What differs:
// - the zone (+0x1E) and quarter (+0x1C) are s16 reads
// - a zone outside 0-3 does not set the mode back to think: it holds whatever a1 held on entry (see below)
// - otherwise the same mapping (zones and d-pad bits taken from this game's code)
// By slot:
// - slot 2: zone 0: x < -330 down else left; 1: z < -330 left else down; 2: left, 3: down, each thinking in
//   quarter 2
// - other slots: zone 0: right, 1: up, each thinking in quarter 0; 2: x > 330 up else right; 3: z > 330 right
//   else up
// - hold the d-pad
void ai_mode_64_walk_to_team_corner() {
    // a1 is not set when the zone is not 0-3. The only caller is ai_update's g_ai_modes jalr (0x800FAF68),
    // just after ai_mode_history_push, which loads a1 = the block's mode (lh, 0x800FB094) on every path: the
    // mode being run, 64 (this handler has one table entry). So that zone holds 64.
    u16 dpad = 64;
    AiBlock *block = g_ai_cur_block;
    bool think = false;
    if (g_ai_self->slot == 2) {
        s16 zone = block->zone_self;
        if (zone == ring_side::Far) {
            // A_AI_SELF_POINT: the CPU's perceived point (RDRAM)
            dpad = ((f64)mem_f32(A_AI_SELF_POINT) < -330.0) ? btn::DDown : btn::DLeft;        // -330.0: 0x801513F0
        } else if (zone == ring_side::Right) {
            dpad = ((f64)mem_f32(A_AI_SELF_POINT + 8) < -330.0) ? btn::DLeft : btn::DDown;    // -330.0: 0x801513F8
        } else if (zone == ring_side::Near) {
            dpad = btn::DLeft;  // 512
            think = block->quad_self == ring_corner::NearLeft;
        } else if (zone == ring_side::Left) {
            dpad = btn::DDown;  // 1024
            think = block->quad_self == ring_corner::NearLeft;
        }
    } else {
        s16 zone = block->zone_self;
        if (zone == ring_side::Far) {
            dpad = btn::DRight;  // 256
            think = block->quad_self == ring_corner::FarRight;
        } else if (zone == ring_side::Right) {
            dpad = btn::DUp;     // 2048
            think = block->quad_self == ring_corner::FarRight;
        } else if (zone == ring_side::Near) {
            dpad = (330.0 < (f64)mem_f32(A_AI_SELF_POINT)) ? btn::DUp : btn::DRight;        // 330.0: 0x80151400
        } else if (zone == ring_side::Left) {
            dpad = (330.0 < (f64)mem_f32(A_AI_SELF_POINT + 8)) ? btn::DRight : btn::DUp;    // 330.0: 0x80151408
        }
    }
    if (think) {
        // back to mode 0 (think)
        u16 block_flags = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(block_flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    }
    g_ai_cur_block->held = dpad;
}

// N64 0x80116138: Modes 69-73, at a downed opponent.
// No Mercy: ai_mode_77_c_left_or_strike_at_downed_opponent (0x80107A64). What differs:
// - every situation check is a state check here (CPU state 57 / 1 / 51 / 81, the opponent's state 52, the
//   CPU's 3 / 4 / 109)
// - the C-left steps are inline (No Mercy's ai_ground_c_left_step1 / 2)
// - the opponent's down / sitting tests are place_action_flags 0x200 / 0x400
// - step 7: states 4 / 109 step on (No Mercy: the rebound goes to its mode StopRun, the running strike waits)
// - step 8 is new (0xF00 while running, else think)
// - the distance check from the centre is vec_xz_offset from a zeroed point (No Mercy: vec2_len)
// - mode 86 is set inline with the argument (+0x68)
// By mode:
// - 69: only the run.
// - 70 / 72: C-left when it lies with pose_flags 0x01; 71 / 73 when it does not (72 / 73 first set up by mode
//   86 unless the opponent has location 0x400).
// - The run: away from it (a quarter off when 150 out from the centre and heading out), past body reach + 20
//   C-down, then B within reach while running (3) or 4 / 109; the run's stop (0xF00) after.
// By step:
// - step 0: argument (+0x68) = 0; 69: step 4; 70 / 72: pose_flags 0x01: hold C-left, step + 1, else step 3;
//   71 / 73: pose_flags 0x01: step 3, else hold C-left, step + 1
// - step 1: in state 57 step + 1, else think
// - step 2: states 51 / 57 / 81 wait; 1 step + 1; else think
// - step 3: opponent not place_action_flags 0x200: think; 70 / 71: step + 1; 72 / 73: place_action_flags 0x400 step +
//   1, else mode 86 with this mode as its argument
// - step 4: pending = the d-pad of the direction from the opponent to the CPU, two off (50 % each way)
//   when 150 out from the centre and within 768 of the centre-out direction; step + 1
// - step 5: standing (1): past body reach + 20 step + 1, else +0x88 set: think, else hold pending; not
//   standing: think; then the opponent not in state 52: think
// - step 6: hold C-down; step + 1
// - step 7: state 4 / 109 step + 1; 3: within body reach press and hold B; else think
// - step 8: state 4 / 109 wait; 3 press 0xF00; else think
void ai_mode_69_c_left_or_strike_at_downed_opponent() {
    s16 step = (s16)g_ai_cur_block->step;
    // jump table 0x80151428 (steps 0-8); others return
    switch ((u32)(s32)step) {
    case 0: {
        AiBlock *block = g_ai_cur_block;
        u16 mode = (u16)block->mode;
        *(u16 *)&block->return_mode = 0;  // +0x68: the mode's argument (No Mercy AI_RETURN_MODE)
        // jump table 0x80151450 on mode - 69 (0-4)
        u32 mode_index = (u32)(s32)(s16)(mode - ai_mode::CLeftOrStrikeAtDownedOpponentVariant1);
        if (mode_index >= 5)
            return;
        if (mode_index == 0) {  // 69
            g_ai_cur_block->step = 4;
            return;
        }
        if (mode_index == 1 || mode_index == 3) {  // 70 / 72
            if (g_ai_opp->pose_flags & pose_flags::FaceDown) {
                AiBlock *cur_block = g_ai_cur_block;
                u16 cur_step = cur_block->step;
                cur_block->held = btn::CLeft;  // 2
                cur_block->step = (u16)(cur_step + 1);
            } else {
                g_ai_cur_block->step = 3;
            }
            return;
        }
        // 71 / 73
        if (g_ai_opp->pose_flags & pose_flags::FaceDown) {
            g_ai_cur_block->step = 3;
        } else {
            AiBlock *cur_block = g_ai_cur_block;
            u16 cur_step = cur_block->step;
            cur_block->held = btn::CLeft;  // 2
            cur_block->step = (u16)(cur_step + 1);
        }
        return;
    }
    case 1:
        if (g_ai_self->state == state::FlipDownedOpponentAttacker) {
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->step = (u16)(cur_block->step + 1);
            return;
        }
        break;  // think
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation || self_state == state::FlipDownedOpponentAttacker ||
            self_state == state::CrouchAfterGetUp)
            return;
        if (self_state == state::Standing) {
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->step = (u16)(cur_block->step + 1);
            return;
        }
        break;  // think
    }
    case 3: {
        Wrestler *o = g_ai_opp;
        u16 location = o->place_action_flags;
        if (!(location & place_action_flags::Down)) {
            // back to mode 0 (think)
            AiBlock *cur_block = g_ai_cur_block;
            u16 block_flags = cur_block->flags;
            cur_block->mode = ai_mode::Think;
            cur_block->step = 0;
            cur_block->sub_step = 0;
            cur_block->opp_state = (s16)(u16)o->state;
            cur_block->flags = (u16)(block_flags & 0xFFFC);
            return;
        }
        AiBlock *block = g_ai_cur_block;
        s16 mode = block->mode;
        if (mode < ai_mode::CLeftOrStrikeAtDownedOpponentVariant2)
            return;
        if (mode < ai_mode::CLeftOrStrikeAtDownedOpponentVariant4) {  // 70 / 71
            block->step = (u16)(block->step + 1);
            return;
        }
        if (mode >= ai_mode::ApproachDownedOpponentAndActVariant1)
            return;
        // 72 / 73
        if (location & place_action_flags::Sitting) {
            block->step = (u16)(block->step + 1);
            return;
        }
        // mode 86 with this mode as its argument
        block->mode = ai_mode::PickUpDownedOpponent;
        u16 block_flags = block->flags;
        block->return_mode = mode;  // +0x68: the mode's argument
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)(u16)o->state;
        block->flags = (u16)(block_flags & 0xFFFC);
        return;
    }
    case 4: {
        // A_AI_SELF_POINT / A_AI_OPP_POINT live in RDRAM: copied to host temporaries.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        // sp+16: the ring centre: x and z zeroed (sw zero sp+16 / sp+24); y (sp+20) is left unwritten,
        // vec_xz_offset and dir8_to read x and z only.
        Vec3 centre = {0.0f, 0.0f, 0.0f};
        s32 dir = dir8_to(&opp_point, &self_point);  // away from the opponent
        if (150.0 < (f64)vec_xz_offset(&centre, &self_point, nullptr)) {  // 150.0: f64 at 0x80151468
            s16 out_dir = (s16)dir8_to(&centre, &self_point);
            // 0x8014E650: the dir8 angles (s32, No Mercy's A_DIR8_ANGLES)
            s32 gap = abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + (u32)((s32)out_dir * 4)),
                                          mem_s32(A_DIR8_ANGLES + (u32)((s32)(s16)dir * 4))));
            if (gap < 768)
                dir = (dir + ((u8)chance_check(500) ? 2 : -2)) & 7;
        }
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->pending = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));  // d-pad by dir8
        cur_block->step = (u16)(cur_block->step + 1);
        return;
    }
    case 5: {
        Wrestler *self = g_ai_self;
        AiBlock *block = g_ai_cur_block;
        if (self->state == state::Standing) {
            if ((f64)block->body_dist + 20.0 < (f64)block->dist) {  // 20.0: f64 at 0x80151470
                block->step = (u16)(block->step + 1);
            } else if ((s32)self->wall_dirs != 0) {  // No Mercy's wall_dirs
                // back to mode 0 (think)
                u16 block_flags = block->flags;
                block->mode = ai_mode::Think;
                block->step = 0;
                block->sub_step = 0;
                block->flags = (u16)(block_flags & 0xFFFC);
                block->opp_state = (s16)(u16)g_ai_opp->state;
            } else {
                block->held = block->pending;
            }
        } else {
            // back to mode 0 (think)
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->mode = ai_mode::Think;
            cur_block->step = 0;
            cur_block->sub_step = 0;
            cur_block->opp_state = (s16)(u16)g_ai_opp->state;
            cur_block->flags = (u16)(cur_block->flags & 0xFFFC);
        }
        Wrestler *o = g_ai_opp;
        if (o->state == state::LyingDown)
            return;
        // back to mode 0 (think)
        AiBlock *cur_block = g_ai_cur_block;
        u16 block_flags = cur_block->flags;
        cur_block->mode = ai_mode::Think;
        cur_block->step = 0;
        cur_block->sub_step = 0;
        cur_block->opp_state = (s16)(u16)o->state;
        cur_block->flags = (u16)(block_flags & 0xFFFC);
        return;
    }
    case 6: {
        AiBlock *cur_block = g_ai_cur_block;
        u16 cur_step = cur_block->step;
        cur_block->held = btn::CDown;  // 4
        cur_block->step = (u16)(cur_step + 1);
        return;
    }
    case 7: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningGroundAttack) {
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->step = (u16)(cur_block->step + 1);
            return;
        }
        if (self_state == state::Running) {
            AiBlock *cur_block = g_ai_cur_block;
            if (cur_block->dist < cur_block->body_dist) {
                cur_block->pressed = btn::B;  // 16384
                cur_block->held = btn::B;
            }
            return;
        }
        break;  // think
    }
    case 8: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningGroundAttack)
            return;
        if (self_state == state::Running) {
            g_ai_cur_block->pressed = btn::DPad;  // 0xF00
            return;
        }
        break;  // think
    }
    default:
        return;
    }
    // back to mode 0 (think)
    AiBlock *cur_block = g_ai_cur_block;
    cur_block->mode = ai_mode::Think;
    cur_block->step = 0;
    cur_block->sub_step = 0;
    cur_block->opp_state = (s16)(u16)g_ai_opp->state;
    cur_block->flags = (u16)(cur_block->flags & 0xFFFC);
}

// N64 0x80116688: Modes 74-77, approach a downed opponent (its situation 8).
// No Mercy: ai_mode_82_approach_downed_opponent_and_act (0x80107E4C). What differs:
// - the situation is read from block +0x22 (8 here, No Mercy 15)
// - the opponent's sitting test is place_action_flags 0x400 and its face-down test pose_flags 0x01
// - the C-left steps are inline (state 57, then 51 / 57 / 81 wait, 1 advances)
// - the tail checks states instead of situations (5: 73 / 75 wait; 6: 1 / 3 hold C-down, 162 / 163 advance;
//   7: 1 back to step 4, 3 / 51 / 162 / 163 wait)
// - mode 15 is set inline with the argument (+0x68); the mode timer is a u16 checked as s16
// Overview:
// - Sitting (place_action_flags 0x400): struck first by mode 15.
// - Otherwise C-left by the mode and pose_flags 0x01, then by the angle between the CPU's angle to it (+0x4C)
//   and its facing:
//   - 74 / 77: A within 796, a run (C-down) from 1764, else the d-pad round behind its facing
//     (74 the head, face up; 77 the legs, face down)
//   - 75 / 76: A from 1252, a run under 284, else round ahead of its facing
//     (75 the head, face down; 76 the legs, face up)
// - 16 frames with +0x88 set force the A.
// By step:
// - step 0: mode timer, argument = 0; situation not 8: think; place_action_flags 0x400: mode 15 with this mode as
//   argument; else step + 1
// - step 1: 75 / 77 C-left when pose_flags 0x01 is clear, 74 / 76 when set (hold C-left, step 2); else step 4
// - step 2: state 57 step + 1, else think; step 3: 51 / 57 / 81 wait, 1 step + 1, else think
// - step 4: situation not 8: think; +0x88 set: count, at 16 hold A and step + 1; then the angle tests
// - steps 5-7: the tail, by state
void ai_mode_74_approach_downed_opponent_and_act() {
    s16 step = (s16)g_ai_cur_block->step;
    // jump table 0x80151478 (steps 0-7); others return
    switch ((u32)(s32)step) {
    case 0: {
        AiBlock *block = g_ai_cur_block;
        s16 sit_opp = block->sit_opp;
        block->mode_timer = 0;
        *(u16 *)&block->return_mode = 0;  // +0x68: the mode's argument (No Mercy AI_RETURN_MODE)
        if (sit_opp != 8) {
            // back to mode 0 (think)
            u16 block_flags = block->flags;
            block->mode = ai_mode::Think;
            block->step = 0;
            block->sub_step = 0;
            block->flags = (u16)(block_flags & 0xFFFC);
            block->opp_state = (s16)(u16)g_ai_opp->state;
            return;
        }
        Wrestler *o = g_ai_opp;
        if (o->place_action_flags & place_action_flags::Sitting) {
            // mode 15 with this mode as its argument
            u16 mode = (u16)block->mode;
            block->mode = ai_mode::StrikeDownedOpponent;
            u16 block_flags = block->flags;
            block->step = 0;
            block->sub_step = 0;
            *(u16 *)&block->return_mode = mode;
            block->flags = (u16)(block_flags & 0xFFFC);
            block->opp_state = (s16)(u16)o->state;
            return;
        }
        block->step = (u16)(block->step + 1);
        return;
    }
    case 1: {
        s16 mode = g_ai_cur_block->mode;
        bool c_left;
        if (mode == ai_mode::ApproachDownedOpponentAndActVariant2 || mode == ai_mode::ApproachDownedOpponentAndActVariant4)
            c_left = !(g_ai_opp->pose_flags & pose_flags::FaceDown);
        else if (mode == ai_mode::ApproachDownedOpponentAndActVariant1 || mode == ai_mode::ApproachDownedOpponentAndActVariant3)
            c_left = (g_ai_opp->pose_flags & pose_flags::FaceDown) != 0;
        else
            return;
        AiBlock *cur_block = g_ai_cur_block;
        if (c_left) {
            cur_block->held = btn::CLeft;  // 2
            cur_block->step = 2;
        } else {
            cur_block->step = 4;
        }
        return;
    }
    case 2:
        if (g_ai_self->state == state::FlipDownedOpponentAttacker) {
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->step = (u16)(cur_block->step + 1);
            return;
        }
        break;  // think
    case 3: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation || self_state == state::FlipDownedOpponentAttacker ||
            self_state == state::CrouchAfterGetUp)
            return;
        if (self_state == state::Standing) {
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->step = (u16)(cur_block->step + 1);
            return;
        }
        break;  // think
    }
    case 4: {
        AiBlock *block = g_ai_cur_block;
        if (block->sit_opp != 8) {
            // back to mode 0 (think)
            u16 block_flags = block->flags;
            block->mode = ai_mode::Think;
            block->step = 0;
            block->sub_step = 0;
            block->flags = (u16)(block_flags & 0xFFFC);
            block->opp_state = (s16)(u16)g_ai_opp->state;
            return;
        }
        if ((s32)g_ai_self->wall_dirs != 0) {  // No Mercy's wall_dirs
            u16 timer = (u16)(block->mode_timer + 1);
            block->mode_timer = timer;
            if ((s16)timer >= 16) {
                u16 cur_step = block->step;
                block->held = btn::A;  // 0x8000
                block->step = (u16)(cur_step + 1);
                return;
            }
        }
        s32 gap = abs_i(angle_diff(g_ai_cur_block->angle, g_ai_opp->facing));
        AiBlock *cur_block = g_ai_cur_block;
        s16 mode = cur_block->mode;
        if (mode == ai_mode::ApproachDownedOpponentAndActVariant1 || mode == ai_mode::ApproachDownedOpponentAndActVariant4) {
            if (gap < 796) {
                AiBlock *block_now = g_ai_cur_block;
                u16 cur_step = block_now->step;
                block_now->held = btn::A;  // 0x8000
                block_now->step = (u16)(cur_step + 1);
            } else if (gap >= 1764) {
                AiBlock *block_now = g_ai_cur_block;
                block_now->held = btn::CDown;  // 4
                block_now->step = 6;
            } else {
                s32 dir = angle_dir8(g_ai_opp->facing) ^ 4;  // round behind its facing
                g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(dir & 0xFFFF));  // d-pad by dir8
            }
        } else if (mode == ai_mode::ApproachDownedOpponentAndActVariant2 || mode == ai_mode::ApproachDownedOpponentAndActVariant3) {
            if (gap >= 1252) {
                u16 cur_step = cur_block->step;
                cur_block->held = btn::A;  // 0x8000
                cur_block->step = (u16)(cur_step + 1);
            } else if (gap < 284) {
                cur_block->held = btn::CDown;  // 4
                cur_block->step = 6;
            } else {
                s32 dir = angle_dir8(g_ai_opp->facing);  // round ahead of its facing
                g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(dir & 0xFFFF));  // d-pad by dir8
            }
        }
        return;
    }
    case 5: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::GroundGrappleAttacker || self_state == state::GroundHoldAttacker)
            return;
        break;  // think
    }
    case 6: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running || self_state == state::Standing) {
            g_ai_cur_block->held = btn::CDown;  // 4
            return;
        }
        if (self_state >= state::RunningRopeRebound && self_state < state::RunningGrappleAttacker &&
            self_state >= state::LeapOverDownedOpponent) {  // 162 / 163
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->step = (u16)(cur_block->step + 1);
            return;
        }
        break;  // think
    }
    case 7: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation)
            return;
        if (self_state == state::Standing) {
            g_ai_cur_block->step = 4;
            return;
        }
        if (self_state == state::Running)
            return;
        if (self_state >= state::LeapOverDownedOpponent && self_state < state::RunningGrappleAttacker)
            return;
        break;  // think
    }
    default:
        return;
    }
    // back to mode 0 (think)
    AiBlock *cur_block = g_ai_cur_block;
    cur_block->mode = ai_mode::Think;
    cur_block->step = 0;
    cur_block->sub_step = 0;
    cur_block->opp_state = (s16)(u16)g_ai_opp->state;
    cur_block->flags = (u16)(cur_block->flags & 0xFFFC);
}

// N64 0x80116B28: Mode 78: a quarter turn round the opponent's facing, either way, while standing.
// No Mercy: ai_mode_86_circle_then_block (0x80108238). What differs:
// - the skill is an s16 (+0x14), the roll's result is cut to s16 and the second roll's argument to s8
// - mode 39 and mode 0 are set inline
// - otherwise no difference found
// Overview:
// - Near (dist_p under 120) and off the apron (place_action_flags 0x10), a skill roll (skill x 0.2) then chance_check
//   of that 0 / 1 result goes to mode 39.
// - Back to mode 0 (think) when the opponent's state changes.
// By step:
// - step 0: pending = the d-pad two off the opponent's facing dir8 (+2 or -2 at 50 %); step 1
// - step 1: not standing: think; else the roll (mode 39 and out), else hold pending; then the opponent's
//   state differs from the one noted: think
void ai_mode_78_circle_then_block() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        s32 dir = angle_dir8(g_ai_opp->facing);
        if ((u8)chance_check(500))
            dir += 2;
        else
            dir -= 2;
        AiBlock *cur_block = g_ai_cur_block;
        u16 pending = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(dir & 7));  // d-pad by dir8
        u16 cur_step = cur_block->step;
        cur_block->pending = pending;
        cur_block->step = (u16)(cur_step + 1);
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing) {
        // back to mode 0 (think)
        u16 block_flags = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(block_flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    } else {
        if (!(self->place_action_flags & place_action_flags::OnApron) && (f64)block->dist_p < 120.0) {  // 120.0: f64 at 0x80151498
            s32 skill_roll = chance_check((s16)(s32)((f64)block->skill * 0.2));  // 0.2: f64 at 0x801514A0
            if ((u8)chance_check((s8)skill_roll)) {
                // mode 39
                AiBlock *cur_block = g_ai_cur_block;
                Wrestler *o = g_ai_opp;
                cur_block->mode = ai_mode::BlockDive;
                u16 block_flags = cur_block->flags;
                cur_block->step = 0;
                cur_block->sub_step = 0;
                cur_block->opp_state = (s16)(u16)o->state;
                cur_block->flags = (u16)(block_flags & 0xFFFC);
                return;
            }
        }
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->held = cur_block->pending;
    }
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    if (cur_block->opp_state == o->state)
        return;
    // back to mode 0 (think)
    u16 block_flags = cur_block->flags;
    cur_block->mode = ai_mode::Think;
    cur_block->step = 0;
    cur_block->sub_step = 0;
    cur_block->opp_state = (s16)(u16)o->state;
    cur_block->flags = (u16)(block_flags & 0xFFFC);
}

// N64 0x80116D04: Mode 79: in the opponent's ring zone: walks along the zone's axis until within 30 of it,
// then (the opponent not place_action_flags 0x01, not in state 122 / 159) A with the side's d-pad toward it, and waits
// out the leap (state 128); back to mode 0 (think) otherwise.
// No Mercy: ai_mode_87_walk_to_opponent_zone_axis (0x8010838C). What differs:
// - No Mercy's step 0 (straight to step 1) is gone: step 0 here is its walk step, with the d-pad kept as
//   pending as well as held
// - the zone is not checked for 0-3 (see below)
// - step 1 tests place_action_flags 0x01, the opponent's states 122 / 159 instead of situation 48, and has no
//   on-the-apron check
// - step 2 checks the CPU's state (128) instead of situation 26
// By step:
// - zone (+0x1E) differs from the opponent's (+0x2C): think
// - gap = |self - opponent| on x (zones 0 / 2) or z (1 / 3)
// - step 0: not standing: think; gap under 30: step 1; else pending = held = the d-pad toward it
// - step 1: opponent place_action_flags 0x01: wait; its state 122 / 159: think; else press A, hold the d-pad of its
//   zone (0x8014E630), step 2
// - step 2: state 128 waits, else think
void ai_mode_79_walk_to_opponent_zone_axis() {
    AiBlock *block = g_ai_cur_block;
    s16 zone = block->zone_self;
    if (zone != block->zone_opp) {
        // back to mode 0 (think)
        u16 block_flags = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(block_flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    // f22 / f20: its own and the opponent's coordinate on the zone's axis (A_AI_SELF_POINT / A_AI_OPP_POINT, RDRAM)
    f32 self_axis = 0.0f, opp_axis = 0.0f;
    bool axis_set = true;
    if (zone == ring_side::Far || zone == ring_side::Near) {
        self_axis = mem_f32(A_AI_SELF_POINT);
        opp_axis = mem_f32(A_AI_OPP_POINT);
    } else if (zone == ring_side::Right || zone == ring_side::Left) {
        self_axis = mem_f32(A_AI_SELF_POINT + 8);
        opp_axis = mem_f32(A_AI_OPP_POINT + 8);
    } else {
        // ? f20 / f22 are not set for a zone outside 0-3: absf works on whatever the caller left in those
        // callee-saved registers. Only step 0's 30 test reads the result.
        axis_set = false;
    }
    f32 gap = axis_set ? absf(self_axis - opp_axis) : 0.0f;
    block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        Wrestler *o = g_ai_opp;
        if (o->place_action_flags & place_action_flags::Busy)
            return;
        s16 opp_state = o->state;
        if (opp_state == state::ClimbOnto || opp_state == state::ThroughRopesIntoRing) {
            // back to mode 0 (think)
            u16 block_flags = block->flags;
            block->mode = ai_mode::Think;
            block->step = 0;
            block->sub_step = 0;
            block->opp_state = (s16)(u16)o->state;
            block->flags = (u16)(block_flags & 0xFFFC);
            return;
        }
        s16 zone_opp = block->zone_opp;
        block->pressed = btn::A;  // 0x8000
        u16 cur_step = block->step;
        u16 dpad = mem_u16(A_SIDE_DPAD + (u32)((s32)zone_opp * 2));  // d-pad by ring side
        block->step = (u16)(cur_step + 1);
        block->held = dpad;
        return;
    }
    if (step == 0) {
        if (g_ai_self->state != state::Standing) {
            // back to mode 0 (think)
            u16 block_flags = block->flags;
            block->mode = ai_mode::Think;
            block->step = 0;
            block->sub_step = 0;
            block->flags = (u16)(block_flags & 0xFFFC);
            block->opp_state = (s16)(u16)g_ai_opp->state;
            return;
        }
        if (!axis_set) WM_UNDECOMPILED("mode 79: zone outside 0-3 (the gap reads the caller's f20 / f22)");
        if ((f64)gap < 30.0) {  // 30.0: f64 at 0x801514A8
            block->step = (u16)(step + 1);
            return;
        }
        s16 zone_now = block->zone_self;
        u16 dpad;
        if (zone_now == ring_side::Far || zone_now == ring_side::Near)
            dpad = (opp_axis < self_axis) ? btn::DLeft : btn::DRight;  // 512 / 256
        else if (zone_now == ring_side::Right || zone_now == ring_side::Left)
            dpad = (opp_axis < self_axis) ? btn::DDown : btn::DUp;     // 1024 / 2048
        else
            return;
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->pending = dpad;
        cur_block->held = dpad;
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::ApronDiveMove271)  // 0x80
            return;
        // back to mode 0 (think)
        u16 block_flags = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(block_flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    }
}

// N64 0x801170AC: Mode 81: at an opponent getting up (situation 13) or dazed (9): a side to line up on
// (ai_line_up into the record at 0x8015896C: side s16, frames s8 at +2); lying with time to spare it waits,
// within 50 on the side's axis, until that many frames are left; then C-down with the side's d-pad, A
// while running (3) and the run's stop (0xF00) after.
// No Mercy: ai_mode_89_vs_lying (0x801086AC). What differs:
// - the line-up record is a global (0x8015896C) instead of a local
// - the pending d-pad is not stored at step 0: steps 1 and 2 read the side's d-pad from the record each time
// - the situation numbers are 9 / 13 (No Mercy 16 / 19) at block +0x22
// - step 3 checks states (4 / 131 advance, 3 presses A) and step 4 is new (3: 0xF00, 4 / 131 wait)
// - mode 0 is set inline
// By step:
// - step 0: no line-up: think; dazed (9): frames < opp_down (+0x28): step 2, else think; lying (13):
//   frames < its anim_frames_left: step 1, else step 2; else think
// - step 1: dazed: step + 1; lying: more than 50 off on the axis: think; its anim_frames_left down to the
//   frames: step + 1, else wait; any other situation: think
// - step 2: dazed or lying: hold the side's d-pad | C-down, step + 1; else think
// - step 3: state 4 / 131 step + 1; 3 press A; else think
// - step 4: state 4 / 131 wait; 3 press 0xF00; else think
void ai_mode_81_vs_lying() {
    s16 step = (s16)g_ai_cur_block->step;
    // jump table 0x801514B0 (steps 0-4); others return
    switch ((u32)(s32)step) {
    case 0: {
        // 0x8015896C: the CPU's line-up record (No Mercy keeps it on the stack)
        if ((s8)ai_line_up(0x8015896C) == 0)
            break;  // think
        AiBlock *block = g_ai_cur_block;
        s16 sit_opp = block->sit_opp;
        if (sit_opp == 9) {  // dazed
            if (mem_s8(0x8015896E) < block->opp_down) {
                block->step = 2;
                return;
            }
        } else if (sit_opp == 13) {  // lying
            if (mem_s8(0x8015896E) < g_ai_opp->anim_frames_left)
                block->step = 1;
            else
                block->step = 2;
            return;
        }
        // back to mode 0 (think)
        u16 block_flags = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(block_flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    case 1: {
        AiBlock *block = g_ai_cur_block;
        s16 sit_opp = block->sit_opp;
        if (sit_opp == 9) {  // dazed
            block->step = (u16)(block->step + 1);
            return;
        }
        if (sit_opp != 13) {
            // back to mode 0 (think)
            u16 block_flags = block->flags;
            block->mode = ai_mode::Think;
            block->step = 0;
            block->sub_step = 0;
            block->flags = (u16)(block_flags & 0xFFFC);
            block->opp_state = (s16)(u16)g_ai_opp->state;
            return;
        }
        u16 dpad = mem_u16(A_SIDE_DPAD + (u32)((s32)mem_s16(0x8015896C) * 2));  // d-pad by ring side
        f32 offset;
        if (dpad == btn::DLeft || dpad == btn::DRight)       // 512 / 256: the z axis
            offset = absf(mem_f32(A_AI_SELF_POINT + 8) - mem_f32(A_AI_OPP_POINT + 8));
        else if (dpad == btn::DDown || dpad == btn::DUp)     // 1024 / 2048: the x axis
            offset = absf(mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT));
        else
            // ? the test reads whatever f0 holds (no absf call): not translated
            WM_UNDECOMPILED("mode 81: side d-pad not a direction (f0 unset)");
        if (50.0 < (f64)offset)  // 50.0: f64 at 0x801514C8
            break;  // think
        if (mem_s8(0x8015896E) < g_ai_opp->anim_frames_left)
            return;
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (u16)(cur_block->step + 1);
        return;
    }
    case 2: {
        AiBlock *block = g_ai_cur_block;
        s16 sit_opp = block->sit_opp;
        if (sit_opp == 9 || sit_opp == 13) {
            u16 dpad = mem_u16(A_SIDE_DPAD + (u32)((s32)mem_s16(0x8015896C) * 2));  // d-pad by ring side
            block->step = (u16)(block->step + 1);
            block->held = (u16)(dpad | btn::CDown);
            return;
        }
        // back to mode 0 (think)
        u16 block_flags = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(block_flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    case 3: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningFlyingMove) {
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->step = (u16)(cur_block->step + 1);
            return;
        }
        if (self_state == state::Running) {
            g_ai_cur_block->pressed = btn::A;  // 0x8000
            return;
        }
        break;  // think
    }
    case 4: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningFlyingMove)
            return;
        if (self_state == state::Running) {
            g_ai_cur_block->pressed = btn::DPad;  // 0xF00
            return;
        }
        break;  // think
    }
    default:
        return;
    }
    // back to mode 0 (think)
    AiBlock *cur_block = g_ai_cur_block;
    cur_block->mode = ai_mode::Think;
    cur_block->step = 0;
    cur_block->sub_step = 0;
    cur_block->opp_state = (s16)(u16)g_ai_opp->state;
    cur_block->flags = (u16)(cur_block->flags & 0xFFFC);
}

// N64 0x801177A0: Mode 83: the aerial off the ropes (move 269) at a downed opponent (situation 8).
// Step 0 heads for the d-pad of the opponent's ring zone; step 1 walks (C-down once within its body's reach
// and lined up), and steps on once the wrestler pushes against the ropes that way; step 2 presses A when
// lined up with its own side (or after 16 frames against a side), else walks along the ropes; step 3 waits out
// state 126.
// No Mercy: ai_mode_91_walk_to (0x80108B38). What differs:
// - Steps 1 and 2 test the wrestler's own state (1 stand, 162 / 163 held on, 126 to step 3) instead of the
//   block's own situation (1, 42, 27).
// - The opponent's situation is 8 here (15 there).
// - Step 1 copies the distance to the global 0x80158974 as it steps on, and steps by + 1 (2 there).
// - The mode timer is a u16 counted as s16; mode 0 is set inline.
// Steps:
// - step 0: pending = held = the d-pad toward the opponent's zone (0x8014E630); mode timer 0; step 1
// - step 1: opponent not in situation 8: think. Standing: against a side (+0x88), the pending one: step 2
//   (another: think); against none: within the body distance and pending the dir8 toward the opponent: C-down
//   with pending held; else hold pending. State 162 / 163: hold pending. Else think.
// - step 2: state 126: step 3. Standing with the opponent in situation 8: within 341 of its side's angle
//   (0x8014E600): A with its side's d-pad; else against a side: after 16 frames the same; else along the
//   ropes toward the opponent (z on zones 1 / 3, x on 0 / 2). Else think.
// - step 3: think once out of state 126.
void ai_mode_83_walk_to() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        // 0x8014E630: the d-pad toward each ring side (No Mercy's A_SIDE_DPAD)
        u16 dpad = mem_u16(A_SIDE_DPAD + (u32)(2 * (s32)block->zone_opp));
        block->mode_timer = 0;
        block->step = (u16)(block->step + 1);
        block->pending = dpad;
        block->held = dpad;
        return;
    }
    if (step == 1) {
        if (block->sit_opp != 8)
            goto think;
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::Standing) {
            u32 wall_dirs = self->wall_dirs;  // No Mercy's wall_dirs (u16 there)
            if (wall_dirs != 0) {
                if ((wall_dirs & block->pending) == 0)
                    goto think;
                // ? 0x80158974: the distance (+0x44) copied to a global past the handler context block;
                // its reader is not known
                mem_wf32(0x80158974, block->dist);
                block->step = (u16)(block->step + 1);
                return;
            }
            if (block->dist < block->body_dist) {
                // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
                s32 dir = dir8_to(&self_point, &opp_point);
                // 0x8014E670: the d-pad buttons by dir8 (No Mercy's dir8_buttons)
                if (block->pending == mem_u16(A_DIR8_BUTTONS + (u32)(2 * (s32)(s16)dir))) {
                    AiBlock *cur_block = g_ai_cur_block;
                    cur_block->pressed = btn::CDown;  // 4
                    cur_block->held = (u16)(cur_block->pending | btn::CDown);
                    return;
                }
            }
            g_ai_cur_block->held = g_ai_cur_block->pending;
            return;
        }
        if (own_state <= state::PreBell || own_state >= state::RunningGrappleAttacker ||
            own_state < state::LeapOverDownedOpponent)
            goto think;
        // states 162 / 163 (leaping over the downed opponent): keep holding
        g_ai_cur_block->held = g_ai_cur_block->pending;
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state != state::Standing) {
            if (own_state == state::RopesAerial) {
                block->step = (u16)(step + 1);
                return;
            }
            goto think;
        }
        if (block->sit_opp != 8)
            goto think;
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        f32 rec[4];  // dx, distance, dz, angle (an s32 in the fourth word)
        vec_xz_offset(&self_point, &opp_point, rec);  // the return value (the distance) is dropped
        s32 rec_angle;
        std::memcpy(&rec_angle, &rec[3], 4);
        // 0x8014E600: each side's angle into the ring (No Mercy's A_SIDE_IN_ANGLES)
        s32 gap = abs_i(angle_diff(rec_angle, mem_s32(A_SIDE_IN_ANGLES + (u32)(4 * (s32)g_ai_cur_block->zone_self))));
        if (gap < 341) {
            AiBlock *cur_block = g_ai_cur_block;
            u16 side_dpad = mem_u16(A_SIDE_DPAD + (u32)(2 * (s32)cur_block->zone_self));
            cur_block->pressed = btn::A;  // 0x8000
            cur_block->held = side_dpad;
            return;
        }
        if (g_ai_self->wall_dirs != 0) {  // No Mercy's wall_dirs
            AiBlock *cur_block = g_ai_cur_block;
            u16 timer = (u16)(cur_block->mode_timer + 1);
            cur_block->mode_timer = timer;
            if ((s16)timer >= 16) {
                u16 side_dpad = mem_u16(A_SIDE_DPAD + (u32)(2 * (s32)cur_block->zone_self));
                cur_block->pressed = btn::A;
                cur_block->held = side_dpad;
                return;
            }
        }
        AiBlock *cur_block = g_ai_cur_block;
        if (cur_block->zone_self & 1) {
            if (mem_f32(A_AI_OPP_POINT + 8) < mem_f32(A_AI_SELF_POINT + 8))
                cur_block->held = btn::DDown;   // 1024
            else
                cur_block->held = btn::DUp;     // 2048
        } else {
            if (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT))
                cur_block->held = btn::DLeft;   // 512
            else
                cur_block->held = btn::DRight;  // 256
        }
        return;
    }
    if (step == 3) {
        if (g_ai_self->state == state::RopesAerial)
            return;
        goto think;
    }
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x8011811C: Mode 89: the reply to a running opponent. Step 0: an opponent running (state 3) within
// 250: strike (mode 3) at 30 %, else a chance by trait +35 and spirit to stay, else run away (mode 36); in
// state 8: a chance by trait +35 to stay; else think. Step 1 holds R as the opponent's state-8 strike reaches
// its hit frame (+0x430).
// No Mercy: ai_mode_95_vs_runner_reply (0x801090D4). What differs:
// - The table is 0x8014DD7C (u16 read, added to spirit x 2 and truncated to s16, in the running case).
// - Modes set inline. Otherwise no difference found.
// Steps:
// - step 0, running: dist_p (+0x38) under 250.0 (f64), else wait; chance 300: mode 3 (strike);
//   chance table[trait] + spirit x 2: step 1, else mode 36 (run away)
// - step 0, state 8: chance table[trait]: step 1, else wait; any other state: think
// - step 1: running: wait; state 8: hold R once its +0x430 less anim_frame less 1 is 0 or below; else think
void ai_mode_89_vs_runner_reply() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        s16 opp_state = g_ai_opp->state;
        if (opp_state == state::Running) {
            if (!((f64)block->dist_p < 250.0))  // 250.0: f64 at 0x80151508
                return;
            if ((s8)chance_check(300)) {
                block = g_ai_cur_block;
                block->mode = ai_mode::Strike;
                block->step = 0;
                block->sub_step = 0;
                block->opp_state = (s16)(u16)g_ai_opp->state;
                block->flags = (u16)(block->flags & 0xFFFC);
                return;
            }
            s16 spirit = g_ai_cur_block->spirit;
            s8 trait = mem_s8(A_AI_TRAIT_35);  // trait +35 (No Mercy's A_AI_TRAIT_35)
            f64 doubled_spirit = (f64)spirit;
            doubled_spirit = doubled_spirit + doubled_spirit;
            // 0x8014DD7C: s16 chances by trait (No Mercy's 0x80145F08), read as u16 here
            s32 chance = (s16)(mem_u16(0x8014DD7C + (u32)(2 * (s32)trait)) + (s32)doubled_spirit);
            if (!(s8)chance_check(chance)) {
                block = g_ai_cur_block;
                block->mode = ai_mode::RunAwayFromOpponent;
                block->step = 0;
                block->sub_step = 0;
                block->opp_state = (s16)(u16)g_ai_opp->state;
                block->flags = (u16)(block->flags & 0xFFFC);
                return;
            }
        } else if (opp_state == state::RunningWeaponStrike) {
            s8 trait = mem_s8(A_AI_TRAIT_35);  // trait +35
            if (!(s8)chance_check(mem_s16(0x8014DD7C + (u32)(2 * (s32)trait))))
                return;
        } else {
            goto think;
        }
        block = g_ai_cur_block;
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *o = g_ai_opp;
        s16 opp_state = o->state;
        if (opp_state == state::Running)
            return;
        if (opp_state != state::RunningWeaponStrike)
            goto think;
        // +0x430: the frame the strike hits from (No Mercy's anim_player[AP_HIT_FROM])
        if ((s16)((s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1) > 0)
            return;
        block->held = btn::R;  // 16
        return;
    }
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x80118338: Modes 90-93: going for a downed opponent (situation 8) by the angle it lies at. Step 0
// takes C-left to turn it (90 / 92 when it lies face down, 91 / 93 face up), else goes to step 3; steps 1-2
// wait out the turn (states 57, then 51 / 57 / 81); step 3, unless it already sits (place_action_flags 0x400), sits it
// up (mode 86, this mode kept at +0x68); step 4 lines up by the angle to its facing: A, or a run (C-down) when too far
// round; steps 5-7 wait out the move or the run.
// No Mercy: ai_mode_96_approach_downed_opponent_by_angle (0x80109244). What differs:
// - The opponent's situation is 8 (15 there).
// - Steps 1-2 and 5-7 (No Mercy's static helpers ai_ground_c_left_step1 / 2 and ai_ground_approach_tail)
//   are inline and test the wrestler's own state.
// - Step 4 reads the place_action_flags word as a 32-bit word (0x06000000: place_action_flags 0x0600).
// - Modes set inline.
// Steps:
// - step 0: mode timer 0, +0x68 0; opponent not in situation 8: think; 90 / 92 face down (pose_flags 0x01)
//   or 91 / 93 face up: hold C-left, step 1; else step 3
// - step 1: state 57 (turning it over): step 2; else think
// - step 2: states 51 / 57 / 81: wait; 1 (stand): step 3; else think
// - step 3: place_action_flags 0x200: with 0x400 step 4, else mode 86 (+0x68 = this mode); else think
// - step 4: place_action_flags 0x600 not both: think; against a side (+0x88) 16 frames: A, step 5; gap = |angle - its
//   facing|: 90 / 93: under 739 A, step 5; 1764+ C-down, step 6; else the dir8 opposite its facing.
//   91 / 92: 1309+ A, step 5; under 284 C-down, step 6; else the dir8 of its facing
// - step 5: states 73 / 75: wait; else think
// - step 6: states 1 / 3: hold C-down; 162 / 163: step 7; else think
// - step 7: states 51 / 3 / 162 / 163: wait; 1: step 4; else think
void ai_mode_90_approach_downed_opponent_by_angle() {
    AiBlock *block = g_ai_cur_block;
    switch ((s16)block->step) {  // jump table 0x80151510 (steps 0-7)
    case 0: {
        block->mode_timer = 0;
        *(u16 *)&block->return_mode = 0;  // +0x68: the mode to come back to (No Mercy's AI_RETURN_MODE)
        if (block->sit_opp != 8)
            goto think;
        s16 mode = block->mode;
        if (mode == ai_mode::ApproachDownedOpponentByAngleVariant1 || mode == ai_mode::ApproachDownedOpponentByAngleVariant3) {
            if (g_ai_opp->pose_flags & pose_flags::FaceDown) {  // face down
                AiBlock *cur_block = g_ai_cur_block;
                cur_block->held = btn::CLeft;  // 2
                cur_block->step = (u16)(cur_block->step + 1);
                return;
            }
        } else if (mode == ai_mode::ApproachDownedOpponentByAngleVariant2 || mode == ai_mode::ApproachDownedOpponentByAngleVariant4) {
            if (!(g_ai_opp->pose_flags & pose_flags::FaceDown)) {
                AiBlock *cur_block = g_ai_cur_block;
                cur_block->held = btn::CLeft;
                cur_block->step = (u16)(cur_block->step + 1);
                return;
            }
        }
        g_ai_cur_block->step = 3;
        return;
    }
    case 1:
        if (g_ai_self->state == state::FlipDownedOpponentAttacker)
            goto next_step;
        goto think;
    case 2: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::SettleAfterAnimation || own_state == state::FlipDownedOpponentAttacker ||
            own_state == state::CrouchAfterGetUp)
            return;
        if (own_state == state::Standing)
            goto next_step;
        goto think;
    }
    case 3: {
        Wrestler *o = g_ai_opp;
        u16 location = o->place_action_flags;
        if (!(location & place_action_flags::Down))
            goto think;
        if (location & place_action_flags::Sitting)
            goto next_step;
        // mode 86 (ai_mode_86_pickup; No Mercy sets PickUpDownedOpponent here), this mode kept at +0x68
        AiBlock *cur_block = g_ai_cur_block;
        u16 old_mode = (u16)cur_block->mode;
        cur_block->mode = ai_mode::PickUpDownedOpponent;
        cur_block->step = 0;
        cur_block->sub_step = 0;
        *(u16 *)&cur_block->return_mode = old_mode;
        cur_block->flags = (u16)(cur_block->flags & 0xFFFC);
        cur_block->opp_state = (s16)(u16)o->state;
        return;
    }
    case 4: {
        Wrestler *o = g_ai_opp;
        // lw +0x40: the place_action_flags word and update_flags read as one 32-bit word
        u32 flags_word = (u32)o->place_action_flags << 16 | o->update_flags;
        if ((flags_word & 0x06000000) != 0x06000000)
            goto think;
        if (g_ai_self->wall_dirs != 0) {  // No Mercy's wall_dirs
            AiBlock *cur_block = g_ai_cur_block;
            u16 timer = (u16)(cur_block->mode_timer + 1);
            cur_block->mode_timer = timer;
            if ((s16)timer >= 16) {
                cur_block->held = btn::A;
                cur_block->step = (u16)(cur_block->step + 1);
                return;
            }
        }
        s32 gap = abs_i(angle_diff(g_ai_cur_block->angle, g_ai_opp->facing));
        AiBlock *cur_block = g_ai_cur_block;
        s16 mode = cur_block->mode;
        if (mode == ai_mode::ApproachDownedOpponentByAngleVariant1 || mode == ai_mode::ApproachDownedOpponentByAngleVariant4) {
            if (gap < 739) {
                cur_block->held = btn::A;
                cur_block->step = (u16)(cur_block->step + 1);
            } else if (gap >= 1764) {
                cur_block->held = btn::CDown;  // 4
                cur_block->step = 6;
            } else {
                s32 dir = angle_dir8(g_ai_opp->facing) ^ 4;
                // 0x8014E670: the d-pad buttons by dir8
                g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(dir & 0xFFFF));
            }
        } else if (mode == ai_mode::ApproachDownedOpponentByAngleVariant2 || mode == ai_mode::ApproachDownedOpponentByAngleVariant3) {
            if (gap >= 1309) {
                cur_block->held = btn::A;
                cur_block->step = (u16)(cur_block->step + 1);
            } else if (gap < 284) {
                cur_block->held = btn::CDown;
                cur_block->step = 6;
            } else {
                s32 dir = angle_dir8(g_ai_opp->facing);
                g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(dir & 0xFFFF));
            }
        }
        return;
    }
    case 5: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::GroundGrappleAttacker || own_state == state::GroundHoldAttacker)
            return;
        goto think;
    }
    case 6: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running || own_state == state::Standing) {
            g_ai_cur_block->held = btn::CDown;
            return;
        }
        if (own_state >= state::LeapOverDownedOpponent && own_state < state::RunningGrappleAttacker)  // 0xA2 / 0xA3
            goto next_step;
        goto think;
    }
    case 7: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::SettleAfterAnimation || own_state == state::Running)
            return;
        if (own_state == state::Standing) {
            g_ai_cur_block->step = 4;
            return;
        }
        if (own_state >= state::LeapOverDownedOpponent && own_state < state::RunningGrappleAttacker)  // 0xA2 / 0xA3
            return;
        goto think;
    }
    default:
        return;
    }
next_step:
    block = g_ai_cur_block;
    block->step = (u16)(block->step + 1);
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x801189FC: Mode 95: walks toward its own side's d-pad pressing C-up (to grab a weapon from the
// crowd, state 149), turning along the barrier past z 528; gives up at an opponent in the ring (location
// 0x08) in situation 17 / 22, or on the floor (0x20) within 170. Once the grab (state 149) is over, a chance
// by the attribute +6 to go again.
// No Mercy: ai_mode_101_fetch_crowd_weapon (0x801097A8). What differs:
// - No match-rules check.
// - Steps 1-3 test the wrestler's own state (1 stand, 149 crowd_weapon_grab) instead of the situation
//   (1, 50), with a step 3 between.
// - The give-up is situation 17 / 22 only with the opponent at place_action_flags 0x08 (No Mercy: 25 / 26 anywhere),
//   the floor distance 170 (200), the barrier z 528 (560).
// - C-up pressed (C-left there); the chance table 0x8014DD84.
// Steps:
// - step 0: pending = its zone's d-pad (0x8014E630); step 1
// - step 1: state 149: step 2. Standing: the give-ups above (think); past z 528 pending d-pad right in
//   quarters 0-1, left in 2-3; press C-up, hold pending. Else think
// - step 2: still 149: step 3; else think
// - step 3: 149: wait; standing without weapon_flags 0x01 and the chance: step 1; else think
void ai_mode_95_fetch_crowd_weapon() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        block->pending = mem_u16(A_SIDE_DPAD + (u32)(2 * (s32)block->zone_self));  // its side's d-pad
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state != state::Standing) {
            if (own_state == state::CrowdWeaponGrab) {
                block->step = (u16)(step + 1);
                return;
            }
            goto think;
        }
        Wrestler *o = g_ai_opp;
        if (o->place_action_flags & place_action_flags::InRing) {
            s16 sit_opp = block->sit_opp;
            if (sit_opp == 17 || sit_opp == 22)
                goto think;
        }
        if (g_ai_opp->place_action_flags & place_action_flags::OnFloor) {
            if ((f64)g_ai_cur_block->dist_p < 170.0)  // 170.0: f64 at 0x80151538
                goto think;
        }
        if (528.0 < (f64)mem_f32(A_AI_SELF_POINT + 8)) {  // 528.0: f64 at 0x80151540
            AiBlock *cur_block = g_ai_cur_block;
            s16 quarter = cur_block->quad_self;
            if (quarter >= 0) {
                if (quarter < 2)
                    cur_block->pending = btn::DRight;  // 256
                else if (quarter < 4)
                    cur_block->pending = btn::DLeft;   // 512
            }
        }
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->pressed = btn::CUp;  // 8
        cur_block->held = cur_block->pending;
        return;
    }
    if (step == 2) {
        if (g_ai_self->state != state::CrowdWeaponGrab)
            goto think;
        block->step = (u16)(step + 1);
        return;
    }
    if (step == 3) {
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::Standing) {
            if (self->weapon_flags & weapon_flags::HoldingWeapon)
                goto think;
            // 0x8014DD84: s16 chances by the attribute +6 (No Mercy's 0x80145F10)
            if ((s8)chance_check(mem_s16(0x8014DD84 + (u32)(2 * (s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck)))))) {
                g_ai_cur_block->step = 1;
                return;
            }
            goto think;
        }
        if (own_state == state::CrowdWeaponGrab)
            return;
        goto think;
    }
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x80118CB4: Mode 96: in a lock-up as the attacker (state 84), pushes toward its own side; while the
// opponent is against that side's ropes it adds a sidestep by which side of the opponent it is on; once it is
// against them itself, C-down with its side's d-pad until the lock-up ends.
// No Mercy: ai_mode_102_lockup_direction (0x80109980). What differs:
// - Tests the wrestler's own state (84 grapple_attacker) instead of the situation 13.
// - Step 2 waits through states 51 / 11 (No Mercy's situation 28).
// - Presses C-down always (No Mercy: C-up, C-right in a cage).
// - The side's d-pad is re-read each time it is needed.
// Steps:
// - step 0: pending = its zone's d-pad (0x8014E630); step 1
// - step 1: not state 84: think. Against the pending side (+0x88): step 2. The opponent not against
//   it: hold pending. Else zones 0 / 2: d-pad | right (opponent's x below) or left; 1 / 3: | up or down
// - step 2: states 51 / 11: wait; 84: press C-down, hold its side's d-pad; else think
void ai_mode_96_lockup_direction() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        block->pending = mem_u16(A_SIDE_DPAD + (u32)(2 * (s32)block->zone_self));  // its side's d-pad
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        if (self->state != state::LockupAttacker)
            goto think;
        u16 pending = block->pending;
        if (self->wall_dirs & pending) {  // No Mercy's wall_dirs
            block->step = (u16)(step + 1);
            return;
        }
        if (!(g_ai_opp->wall_dirs & pending)) {
            block->held = pending;
            return;
        }
        s16 zone = block->zone_self;
        if (zone == ring_side::Right || zone == ring_side::Left) {
            AiBlock *cur_block = g_ai_cur_block;
            u16 toward = mem_u16(A_SIDE_DPAD + (u32)(2 * (s32)cur_block->zone_self));
            if (mem_f32(A_AI_OPP_POINT + 8) < mem_f32(A_AI_SELF_POINT + 8))
                cur_block->pending = (u16)(toward | btn::DUp);    // 0x800
            else
                cur_block->pending = (u16)(toward | btn::DDown);  // 0x400
        } else if (zone == ring_side::Far || zone == ring_side::Near) {
            AiBlock *cur_block = g_ai_cur_block;
            u16 toward = mem_u16(A_SIDE_DPAD + (u32)(2 * (s32)cur_block->zone_self));
            if (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT))
                cur_block->pending = (u16)(toward | btn::DRight);  // 0x100
            else
                cur_block->pending = (u16)(toward | btn::DLeft);   // 0x200
        }
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::SettleAfterAnimation || own_state == state::IrishWhipAttacker)
            return;
        if (own_state == state::LockupAttacker) {
            u16 side_dpad = mem_u16(A_SIDE_DPAD + (u32)(2 * (s32)block->zone_self));
            block->pressed = btn::CDown;  // 4
            block->held = side_dpad;
            return;
        }
        goto think;
    }
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x80118F4C: Mode 97: in a lock-up as the attacker (state 84), walks toward the middle of the ring
// (the dir8 from its point to (0, 0)), sidestepping while the opponent is against ropes; once it is itself, walks
// along its side until within 230 of the middle, then C-down with the side's inward d-pad until the
// lock-up ends.
// No Mercy: ai_mode_103_walk_around (0x80109BCC). What differs:
// - No arena check.
// - Tests the wrestler's own state (84) instead of the situation 13.
// - Step 3 waits through states 51 / 11 (No Mercy's situation 28).
// - The direction to the middle is dir8_to (dir8) toward (0, 0) instead of the point's own angle turned
//   half round.
// - Presses C-down (C-up there).
// Steps:
// - step 0: pending = the d-pad (0x8014E670) of the dir8 toward (0, 0); step 1
// - step 1: not state 84: think. Against a side (+0x88): step 2. The opponent against one: zones 0 / 2: inward d-pad
//   (0x8014E638) | right (opponent's x below) or left; 1 / 3: | up or down. Hold pending
// - step 2: not state 84: think. Zones 0 / 2: x past 230: left, below -230: right, else step 3; 1 / 3 the
//   same on z with down / up
// - step 3: states 51 / 11: wait; 84: press C-down, hold the inward d-pad; else think
void ai_mode_97_walk_around() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 centre;
        centre.x = 0.0f;
        centre.y = 0.0f;  // the original leaves y (sp+20) unwritten; harmless: dir8_to -> 0x8013A1A8 reads only x and z
        centre.z = 0.0f;
        s32 dir = dir8_to(&self_point, &centre);
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->pending = mem_u16(A_DIR8_BUTTONS + (u32)(2 * (s32)(s16)dir));  // the d-pad buttons by dir8
        cur_block->step = (u16)(cur_block->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        if (self->state != state::LockupAttacker)
            goto think;
        if (self->wall_dirs != 0) {  // No Mercy's wall_dirs
            block->step = (u16)(step + 1);
            return;
        }
        if (g_ai_opp->wall_dirs != 0) {
            s16 zone = block->zone_self;
            // 0x8014E638: the inward d-pad by side (No Mercy's A_SIDE_IN_DPAD)
            if (zone == ring_side::Right || zone == ring_side::Left) {
                AiBlock *cur_block = g_ai_cur_block;
                u16 inward = mem_u16(A_SIDE_IN_DPAD + (u32)(2 * (s32)cur_block->zone_self));
                if (mem_f32(A_AI_OPP_POINT + 8) < mem_f32(A_AI_SELF_POINT + 8))
                    cur_block->pending = (u16)(inward | btn::DUp);    // 0x800
                else
                    cur_block->pending = (u16)(inward | btn::DDown);  // 0x400
            } else if (zone == ring_side::Far || zone == ring_side::Near) {
                AiBlock *cur_block = g_ai_cur_block;
                u16 inward = mem_u16(A_SIDE_IN_DPAD + (u32)(2 * (s32)cur_block->zone_self));
                if (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT))
                    cur_block->pending = (u16)(inward | btn::DRight);  // 0x100
                else
                    cur_block->pending = (u16)(inward | btn::DLeft);   // 0x200
            }
        }
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->held = cur_block->pending;
        return;
    }
    if (step == 2) {
        if (g_ai_self->state != state::LockupAttacker)
            goto think;
        s16 zone = block->zone_self;
        if (zone == ring_side::Right || zone == ring_side::Left) {
            f64 z = (f64)mem_f32(A_AI_SELF_POINT + 8);
            if (230.0 < z) {  // 230.0: f64 at 0x80151558
                g_ai_cur_block->held = btn::DDown;  // 1024
                return;
            }
            if (z < -230.0) {  // -230.0: f64 at 0x80151560
                g_ai_cur_block->held = btn::DUp;    // 2048
                return;
            }
        } else if (zone == ring_side::Far || zone == ring_side::Near) {
            f64 x = (f64)mem_f32(A_AI_SELF_POINT);
            if (230.0 < x) {  // 230.0: f64 at 0x80151548
                g_ai_cur_block->held = btn::DLeft;   // 512
                return;
            }
            if (x < -230.0) {  // -230.0: f64 at 0x80151550
                g_ai_cur_block->held = btn::DRight;  // 256
                return;
            }
        } else {
            return;
        }
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (u16)(cur_block->step + 1);
        return;
    }
    if (step == 3) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::SettleAfterAnimation || own_state == state::IrishWhipAttacker)
            return;
        if (own_state == state::LockupAttacker) {
            u16 inward = mem_u16(A_SIDE_IN_DPAD + (u32)(2 * (s32)block->zone_self));
            block->pressed = btn::CDown;  // 4
            block->held = inward;
            return;
        }
        goto think;
    }
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x8011949C: Mode 99 (from ai_update on its own situation 29): a reply inside state 98. Step 0 sets a
// 3-6 frame delay; step 1, while in state 98 (state 92: wait), once the delay runs out at state_step 2:
// A by the chance ai_mode_99_a_chance gives, else ai_stick_taunt by the chance ai_mode_99_stick_chance gives, else B
// with a d-pad picked at random from the table 0x8014DB54.
// No Mercy: ai_mode_117_lockup_react (0x8010B1C4). Not the same function: that one answers a lock-up, this one is
// the attacker's side of the mount.
// - This one has two steps, tests its own state (92 / 98) and picks by three helpers and a
//   (limit, buttons) table.
// - None of No Mercy's run timing, corner distances or rope steps.
// Steps:
// - step 0: mode timer = (roll & 3) + 3; step 1
// - step 1: state 92: wait; not 98: think; count the timer down, wait while 0 or above and while
//   state_step is not 2; then the chances above. The table: (s16 limit, u16 buttons) pairs ended by -1;
//   held = the buttons of the first limit at or above a roll (s16), else 0
void ai_mode_99_ground_strikes() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        s32 roll = rand_pool_next();
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->mode_timer = (u16)((roll & 3) + 3);
        cur_block->step = (u16)(cur_block->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        s16 own_state = self->state;
        if (own_state == state::MountTackleAttacker)  // 0x5C
            return;
        if (own_state != state::MountAttacker) {  // 0x62
            // back to mode 0 (think)
            block->mode = ai_mode::Think;
            block->step = 0;
            block->sub_step = 0;
            block->flags = (u16)(block->flags & 0xFFFC);
            block->opp_state = (s16)(u16)g_ai_opp->state;
            return;
        }
        u16 timer = (u16)(block->mode_timer - 1);
        block->mode_timer = timer;
        if ((s16)timer >= 0)
            return;
        if (self->state_step != 2)
            return;
        if ((s8)chance_check((s16)ai_mode_99_a_chance())) {
            g_ai_cur_block->pressed = btn::A;  // 0x8000
            return;
        }
        if ((s8)chance_check((s16)ai_mode_99_stick_chance())) {
            ai_stick_taunt();
            return;
        }
        g_ai_cur_block->pressed = btn::B;  // 16384
        s16 roll = (s16)rand_pool_next();
        u16 held = 0;
        // 0x8014DB54: (s16 limit, u16 buttons) pairs, ended by a limit of -1
        for (u32 entry = A_AI_RANDOM_DPAD; mem_s16(entry) != -1; entry += 4) {
            if (!(mem_s16(entry) < roll)) {
                held = mem_u16(entry + 2);
                break;
            }
        }
        g_ai_cur_block->held = held;
        return;
    }
}

// N64 0x801198EC: Mode 100 (from ai_update on its own situation 24): a reply inside state 99. Step 0, once
// the opponent is at state_step 4: with its state_flags 0x200 and the skill chance, a 2-frame delay (step 1);
// else a d-pad picked at random from the table 0x8014DB54. Step 1, after the delay: the stick pushed up
// (stick_y 80) while the opponent is still at state_step 4 with state_flags 0x200, else back to step 0.
// Out of state 99 (state 93 in step 0: wait): think.
// No Mercy: ai_mode_124_walk_dir (0x8010BFC8). Not the same function (the call graph paired it): nothing in common with
// No Mercy's wall walk; it shares the button table and its pick with ai_mode_99_ground_strikes.
// Steps:
// - step 0: state 93: wait; not 99: think; the opponent's state_step not 4: wait; state_flags 0x200 and
//   chance_check(skill): mode timer 2, step 1; else the table pick into held
// - step 1: not 99: think; count the timer down, wait while 0 or above; the opponent at state_step 4 with
//   state_flags 0x200: stick_y 80; else step 0
void ai_mode_100_ground_strikes_defend() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::MountTackleDefender)  // 0x5D
            return;
        if (own_state != state::MountDefender)  // 0x63
            goto think;
        Wrestler *o = g_ai_opp;
        if (o->state_step != 4)
            return;
        if ((o->state_flags & 0x200) && (s8)chance_check(block->skill)) {
            AiBlock *cur_block = g_ai_cur_block;
            cur_block->mode_timer = 2;
            cur_block->step = (u16)(cur_block->step + 1);
            return;
        }
        s16 roll = (s16)rand_pool_next();
        u16 held = 0;
        // 0x8014DB54: (s16 limit, u16 buttons) pairs, ended by a limit of -1
        for (u32 entry = A_AI_RANDOM_DPAD; mem_s16(entry) != -1; entry += 4) {
            if (!(mem_s16(entry) < roll)) {
                held = mem_u16(entry + 2);
                break;
            }
        }
        g_ai_cur_block->held = held;
        return;
    }
    if (step == 1) {
        if (g_ai_self->state != state::MountDefender)  // 0x63
            goto think;
        u16 timer = (u16)(block->mode_timer - 1);
        block->mode_timer = timer;
        if ((s16)timer >= 0)
            return;
        Wrestler *o = g_ai_opp;
        if (o->state_step == 4 && (o->state_flags & 0x200)) {
            block->stick_y = 80;
            return;
        }
        g_ai_cur_block->step = 0;
        return;
    }
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x8011B0E8: Modes 113-115: a short move, up, down or (115) left / right by its ring_zone and the angle,
// for (roll & 0xC) frames while standing. 113 holds d-pad up until its +0x88 has 0x20, 114 down until 0x10;
// 115, while the opponent is over 140 away, holds the left / right d-pad until +0x88 has the side a table
// gives (0x80158992), then, with block flags 0x8000 and the two on different ring zones, C-right (step 2)
// and waits out state 2; closer than 140 it goes to mode 121.
// No Mercy: ai_mode_124_walk_dir (0x8010BFC8). What differs:
// - Step 0 reads ring_zone (+0x68) == 2 (No Mercy's joint_zone == Near) and also stores a d-pad from
//   0x8014DDFC / 0x8014DE04 by ring_zone into 0x80158992.
// - The end tests are +0x88's bits 0x20 / 0x10 (No Mercy's zone_info +0x26 / +0x28).
// - 115 is this game's own (No Mercy's 126 just ends).
// - Steps 2-3 differ (C-right then wait out states 2 / 51); modes set inline.
// Steps:
// - step 0: ring_zone 2: angle (+0x4C) above 0: d-pad left, else right; other zones the other way round.
//   pending right: 0x80158992 = 0x8014DDFC[ring_zone]; pending left: = 0x8014DE04[ring_zone]. Mode timer
//   roll & 0xC; step 1
// - step 1: timer counted down to 0 or not standing: think. 113 / 114 / 115 as above
// - step 2: standing: press C-right, hold pending; state 2: step 3; else think
// - step 3: states 2 / 51: wait; else think
void ai_mode_113_walk_dir() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        u16 pending;
        if (g_ai_self->ring_zone == ring_side::Near)
            pending = block->angle > 0 ? btn::DLeft : btn::DRight;  // 512 : 256
        else
            pending = block->angle > 0 ? btn::DRight : btn::DLeft;
        block->pending = pending;
        AiBlock *cur_block = g_ai_cur_block;
        // 0x80158992: a u16 past the handler context block, used only here: step 1 of mode 115 tests +0x88
        // against it. 0x8014DDFC / 0x8014DE04: u16 tables by ring_zone.
        if (cur_block->pending & btn::DRight)
            mem_w16(0x80158992, mem_u16(0x8014DDFC + (u32)(2 * (s32)g_ai_self->ring_zone)));
        if (cur_block->pending & btn::DLeft)
            mem_w16(0x80158992, mem_u16(0x8014DE04 + (u32)(2 * (s32)g_ai_self->ring_zone)));
        s32 roll = rand_pool_next();
        cur_block = g_ai_cur_block;
        cur_block->mode_timer = (u16)(roll & 0xC);
        cur_block->step = (u16)(cur_block->step + 1);
        return;
    }
    if (step == 1) {
        u16 timer = (u16)(block->mode_timer - 1);
        block->mode_timer = timer;
        if ((s16)timer <= 0)
            goto think;
        Wrestler *self = g_ai_self;
        if (self->state != state::Standing)  // (compared with the step, 1)
            goto think;
        s16 mode = block->mode;
        if (mode == ai_mode::WalkInDirectionVariant1) {
            if (self->wall_dirs & 0x20)
                goto think;
            block->held = btn::DUp;  // 2048
            return;
        }
        if (mode == ai_mode::WalkInDirectionVariant2) {
            if (self->wall_dirs & 0x10)
                goto think;
            block->held = btn::DDown;  // 1024
            return;
        }
        if (mode == ai_mode::WalkInDirectionVariant3) {
            if (140.0 < (f64)block->dist_p) {  // 140.0: f64 at 0x80151610
                if (self->wall_dirs & mem_u16(0x80158992)) {
                    if ((block->flags & ai_flags::BothOnCageWall) && self->ring_zone != g_ai_opp->ring_zone) {
                        block->step = (u16)(block->step + 1);
                        return;
                    }
                    goto think;
                }
                block->held = block->pending;
                return;
            }
            block->mode = ai_mode::StrikeFromCageWall;
            block->step = 0;
            block->sub_step = 0;
            block->flags = (u16)(block->flags & 0xFFFC);
            block->opp_state = (s16)(u16)g_ai_opp->state;
            return;
        }
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Standing) {
            block->pressed = btn::CRight;  // 1
            block->held = block->pending;
            return;
        }
        if (own_state == state::ApronCornerWalk) {
            block->step = (u16)(step + 1);
            return;
        }
        goto think;
    }
    if (step == 3) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::ApronCornerWalk || own_state == state::SettleAfterAnimation)
            return;
        goto think;
    }
    return;
think:
    // back to mode 0 (think)
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x8011B414: Modes 116-118, standing. 116 / 117 pick the d-pad toward the edge of its own ring zone (116)
// or the opponent's (117) and walk along that edge to within 180 of its middle; 118 goes straight to the
// climb with d-pad up. Then C-up with that d-pad (onto the cage wall; 118 over the top). Special (meter_flags & 2) on
// 116 / 117 goes to mode 42; leaving the standing state goes back to mode 0 (think).
// No Mercy: ai_mode_127_walk_to_edge_and_climb_out (0x8010C188). What differs:
// - Mode and step are s16 (lh).
// - Both mode changes are written inline (mode, step, timer cleared, where &= ~3, opp_state = the
//   opponent's state).
// - Step 1 does not recompute the zone or check the mode: it switches on the caller's a2, which is the AI's
//   own slot (see below), with 0 / 2 walking along x and 1 / 3 along z; any other value does nothing.
// Steps:
// - step 0: 116 / 117: special -> mode 42; else pending = side d-pad (0x8014E630) of the zone, step 1
//           118: pending = d-pad up, step 2
// - step 1: not standing -> think; |x| or |z| (by own_slot) over 180: hold the d-pad back; else step + 1
// - step 2: not standing -> think; press C-up, hold pending
void ai_mode_116_walk_to_edge_and_climb_out() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 0) {
        s16 mode = block->mode;
        s32 dpad_offset;
        if (mode == ai_mode::WalkToEdgeAndClimbOutVariant2) {
            if (g_ai_self->meter_flags & meter_flags::Special)
                goto apron_wait;
            dpad_offset = 2 * (s32)g_ai_opp->ring_zone;  // the opponent's ring zone
        } else if (mode == ai_mode::WalkToEdgeAndClimbOutVariant1) {
            if (g_ai_self->meter_flags & meter_flags::Special)
                goto apron_wait;
            dpad_offset = 2 * (s32)block->zone_self;     // its own ring zone
        } else if (mode == ai_mode::WalkToEdgeAndClimbOutVariant3) {
            block->pending = btn::DUp;                   // 2048
            block->step = 2;
            return;
        } else {
            return;
        }
        // the zone's side d-pad (No Mercy A_SIDE_DPAD)
        u16 dpad;
        dpad = mem_u16((u32)(A_SIDE_DPAD + dpad_offset));
        block->step = 1;
        block->pending = dpad;
        return;
    apron_wait:
        // mode 42 (No Mercy goes to TauntForFinisherMode here), set inline
        {
            u16 old_flags = block->flags;
            block->mode = ai_mode::TauntForFinisherMode;
            block->step = 0;
            block->sub_step = 0;
            block->flags = (u16)(old_flags & 0xFFFC);
            block->opp_state = (s16)(u16)g_ai_opp->state;
        }
        return;
    }
    if (step == 1) {
        if (g_ai_self->state != state::Standing)
            goto think;
        // ? the asm switches on (s8)a2, which this function never sets. The only caller is ai_update's
        // g_ai_modes jalr (0x800FAF68), just after ai_mode_history_push(lb A_AI_SELF+0), whose delay slot
        // 0x800FB09C sets a2 = a0 on every path: so the value is the AI's own slot (No Mercy uses the zone
        // that step 0 picked). Kept literally.
        s8 own_slot = g_ai_self->slot;
        if (own_slot == 0 || own_slot == 2) {
            f64 x = (f64)mem_f32(A_AI_SELF_POINT);
            if (180.0 < x)
                g_ai_cur_block->held = btn::DLeft;       // 512
            else if (x < -180.0)
                g_ai_cur_block->held = btn::DRight;      // 256
            else
                g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else if (own_slot == 1 || own_slot == 3) {
            f64 z = (f64)mem_f32(A_AI_SELF_POINT + 8);
            if (180.0 < z)
                g_ai_cur_block->held = btn::DDown;       // 1024
            else if (z < -180.0)
                g_ai_cur_block->held = btn::DUp;         // 2048
            else
                g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        }
        return;
    }
    if (step == 2) {
        if (g_ai_self->state != state::Standing)
            goto think;
        block->pressed = btn::CUp;                       // 8: climb out
        block->held = block->pending;
        return;
    }
    return;
think:
    // back to mode 0 (think), set inline
    {
        u16 old_flags = block->flags;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->flags = (u16)(old_flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    }
}

// N64 0x800FB11C: 1 when `mode` is among the first n (at most 10) entries of the CPU's AI mode history
// (0x8016ECD8 + 20 x slot, s16 each; ai_mode_history_push fills it), else 0. No Mercy's ai_mode_recent.
// No Mercy: ai_mode_recent (0x800F0E0C).
s32 ai_mode_recent(s16 mode, s8 n) {
    if (n >= 11)
        n = 10;
    u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
    for (s32 i = 0; i < n; i++)
        if (mem_s16(history + 2u * (u32)i) == mode)
            return 1;
    return 0;
}

// N64 0x800FB918: the CPU's decision with both in the ring (where-class 0x10, and 0x20 with the opponent on
// the apron); ai_choose_mode calls it. Built like No Mercy's ai_decide_in_ring (0x800F1740), with this
// game's own modes, situations and tail. In order:
// - The tag deciders (ai_focus_switch_check, ai_tag_help_check, ai_tag_reach_check + ai_tag_reach, under
//   match type 0x10000 ai_tag_extra); the tag-out wish: mode 53.
// - Opponent on the apron (where 0x20), without rules 0x404, a 20% roll: the trait +38 chance
//   (0x8014D308) for 28 (leave the ring) unless 25 is in the last five modes; then beyond 170: 8.
// - By the opponent's situation: 0x11 / 0x16 ai_decide_wait_or_engage; 0x0E / 0x19 ai_decide_in_ring_main; 30
//   ai_decide_vs_carried when it acts; 31: beyond 170 8, from 130 40, else the trait +37 chance (0x8014D2FC) for 7,
//   else 1.
// - Opponent on the apron and the CPU in finisher mode (meter_flags 0x04): beyond 130 40, else 2.
// - An opponent with weapon_flags 0x01 in situation 2 facing the CPU (within 170 angle units): a skill roll for
//   89, else the weighted table 0x8014D2DC.
// - Helping a grapple attempt (state 0x53, grapple_flags 0x04, neither in finisher mode) on a target in the ring
//   (place_action_flags 0x08): under match type 0x300 the teammate (type 0x100: slot ^ 2; type 0x200: the partner);
//   otherwise any loaded wrestler still in (end_flags 0x01 clear). Same opponent within 160: 1; another
//   target within 160: a skill roll (full against situations 8, 9, 13, else half) presses C-right.
// - Match type 0x20000: against situation 8, 9 or 13 with its own spirit 71+, when the s8 limit
//   0x8014D314[opp health / 50, at most 5] is below the opponent's time down: 116, unless 13 is recent.
// - ai_decide_at_distance; a finisher-mode opponent: ai_decide_change_area.
// - Within 170: with weapon_flags 0x01 and trait +38 3, a standing opponent ... (24 / 40 / 15 / 7 / 3 / 33);
//   else by situation: 6 / 10 a skill roll (x 1.2 / 0.8 against 10 by the opponent's grapple_flags 0x04) for
//   ai_decide_close (10) or ai_decide_opponent_focused, failing it the weighted table 0x8014D2A0 on a skill
//   roll, else 33;
//   8 ai_decide_vs_opponent_down; 9 / 13 / 26 / 27 ai_decide_vs_lying; 11 ai_decide_far; 12 ai_decide_far_b; 15
//   ai_decide_close_b; others 24 against an opponent at place_action_flags 0x01, else ai_decide_engage_chance.
// - Beyond: an opponent at place_action_flags 0x01: skill roll 40, else 24; with weapon_flags 0x01 and trait +38 3:
//   situation 8 40, else skill roll 8, else the table 0x8014D2C4; else on a skill roll: opponent in state 7
//   ai_decide_opponent_focused, else by situation (8 / 9 / 13: 42 in meter_flags 0x02, else ai_decide_vs_down_b or 40
//   and on; 11 / 26 / 27, 12, 15 as above; others 4 on trait StyleShoot and a 60% roll).
// - Last: under type and rule 0x400 with where 0x20: 8; else the trait +37 chance (0x8014D2F0) and a roll on
//   the skill value of the last C-right roll (when none ran, it always fails) for 8, otherwise the table
//   0x8014D2C4.
// No Mercy: ai_decide_in_ring (0x800F1740).
void ai_decide_in_ring() {
    // The first five entries of the CPU's AI mode history (0x8016ECD8 + 20 x slot); inline in the original.
    auto mode_recent = [](s16 mode) -> s32 {
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 5; i++)
            if (mem_s16(history + 2u * (u32)i) == mode)
                return 1;
        return 0;
    };
    // The skill roll for the C-right press: the full skill against situations 8, 9 and 13, else half.
    auto help_skill = []() -> s32 {
        AiBlock *block = g_ai_cur_block;
        s16 situation = block->sit_opp;
        if (situation >= 8 && (situation < 10 || situation == 13))
            return (s32)(u16)block->skill;
        return (s32)block->skill / 2;
    };
    // s1: the skill value the C-right rolls leave behind; the last roll of the function reads it. On paths
    // that never set it, it still holds 0x8014D290 from ai_update (set at 0x800FAE70 on every path to the
    // g_ai_modes jalr at 0x800FAF68; ai_mode_0_think and ai_choose_mode keep it).
    s32 skill_roll = (s32)A_AI_STUCK_MODE;

    if ((u8)ai_focus_switch_check())
        return;
    if ((u8)ai_tag_help_check())
        return;
    if ((u8)ai_tag_reach_check() && (u8)ai_tag_reach())
        return;
    if ((g_match_type & match_type::TripleThreat) && (u8)ai_tag_extra())
        return;
    if ((u8)ai_wants_tag_out(g_ai_self)) {
        ai_set_mode(ai_mode::WalkToPartnerAndTag);
        return;
    }
    if ((g_ai_cur_block->flags & ai_flags::RingVsApron) && !(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) && (u8)chance_check(200)) {
        if ((u8)chance_check(mem_s16(0x8014D308 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) && !mode_recent(ai_mode::HeadForRing)) {
            ai_set_mode(ai_mode::LeaveRingThroughRopes);
            return;
        }
        if (170.0 < (f64)g_ai_cur_block->dist_p) {
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
    }
    s16 situation = g_ai_cur_block->sit_opp;
    if (situation == 0x11 || situation == 0x16) {
        ai_decide_wait_or_engage();
        return;
    }
    if (situation == 0x0E || situation == 0x19) {
        ai_decide_in_ring_main();
        return;
    }
    if (situation == 30 && (u8)ai_decide_vs_carried())
        return;
    AiBlock *block = g_ai_cur_block;
    if (block->sit_opp == 31) {
        f64 dist = (f64)block->dist_p;
        if (170.0 < dist) {
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
        if (!(dist < 130.0)) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if ((u8)chance_check(mem_s16(0x8014D2FC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))  // trait +37
            ai_set_mode(ai_mode::StrikeThenFollowUp);
        else
            ai_set_mode(ai_mode::EngageNearbyOpponent);
        return;
    }
    if ((block->flags & ai_flags::RingVsApron) && (g_ai_self->meter_flags & meter_flags::FinisherMode)) {
        if (130.0 < (f64)block->dist_p)
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    if ((g_ai_opp->weapon_flags & weapon_flags::HoldingWeapon) && g_ai_cur_block->sit_opp == 2) {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        f32 rel[4];  // dx, distance, dz, then the angle as an s32
        vec_xz_offset(&opp_point, &self_point, rel);
        s32 angle;
        std::memcpy(&angle, &rel[3], 4);  // lw of the angle word
        if (abs_i(angle_diff(angle, g_ai_opp->facing)) < 170) {
            if ((u8)chance_check(g_ai_cur_block->skill)) {
                ai_set_mode(ai_mode::ReplyToRunner);
                return;
            }
            ai_pick_mode_weighted(0x8014D2DC);
            return;
        }
    }
    u32 type = g_match_type;
    if (type & (match_type::Singles | match_type::Tag)) {
        u8 mate_slot = 0;  // s0; one of the two bits is set here, so it is always written below
        if (type & match_type::Singles)
            mate_slot = (u8)((u8)g_ai_self->slot ^ 2);
        if (type & match_type::Tag) {
            // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
            u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
            if (partner_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER is not a wrestler record");
            mate_slot = (u8)g_wrestlers[partner_index].slot;
        }
        s8 mate_index = (s8)mate_slot;
        if ((u32)mate_index >= 4) WM_UNDECOMPILED("teammate slot out of range");  // the original does not check
        Wrestler *mate = &g_wrestlers[mate_index];
        if (mate->roster_id != -1) {
            s8 target_slot = mate->opponent;
            if ((u32)target_slot >= 4) WM_UNDECOMPILED("teammate's opponent out of range");  // the original does not check
            Wrestler *target = &g_wrestlers[target_slot];
            if ((target->place_action_flags & place_action_flags::InRing) && mate->state == state::GrappleAttempt && (mate->grapple_flags & grapple_flags::Strong) && !(mate->meter_flags & meter_flags::FinisherMode) &&
                !(g_ai_self->meter_flags & meter_flags::FinisherMode)) {  // 0x53 grapple attempt
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                if (g_ai_self->opponent == target_slot) {
                    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
                    if ((f64)vec_xz_offset(&self_point, &opp_point, nullptr) < 160.0) {
                        ai_set_mode(ai_mode::EngageNearbyOpponent);
                        return;
                    }
                } else if ((f64)vec_xz_offset(&self_point, &target->point_120, nullptr) < 160.0) {
                    skill_roll = help_skill();
                    if ((u8)chance_check((s16)skill_roll)) {
                        ai_press_focus_switch();
                        return;
                    }
                }
            }
        }
    } else {
        for (s8 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            if (other->meter_flags & meter_flags::FinisherMode)
                continue;
            if (g_ai_self->meter_flags & meter_flags::FinisherMode)
                continue;
            if (other->roster_id == -1)
                continue;
            if (other->slot == g_ai_self->slot)
                continue;
            if (other->end_flags & end_flags::Out)
                continue;
            if (other->state != state::GrappleAttempt)  // 0x53 grapple attempt
                continue;
            if (!(other->grapple_flags & grapple_flags::Strong))
                continue;
            s8 target_slot = other->opponent;
            if ((u32)target_slot >= 4) WM_UNDECOMPILED("other's opponent out of range");  // the original does not check
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            if (g_ai_self->opponent == target_slot) {
                if (!(g_wrestlers[target_slot].place_action_flags & place_action_flags::InRing))
                    continue;
                Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
                if ((f64)vec_xz_offset(&self_point, &opp_point, nullptr) < 160.0) {
                    ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
                continue;
            }
            if (!((f64)vec_xz_offset(&self_point, &g_wrestlers[target_slot].point_120, nullptr) < 160.0))
                continue;
            s8 target_again = other->opponent;  // read again
            if ((u32)target_again >= 4) WM_UNDECOMPILED("other's opponent out of range");  // the original does not check
            if (!(g_wrestlers[target_again].place_action_flags & place_action_flags::InRing))
                continue;
            skill_roll = help_skill();
            if ((u8)chance_check((s16)skill_roll)) {
                ai_press_focus_switch();
                return;
            }
        }
    }
    if (g_match_type & match_type::Cage) {
        block = g_ai_cur_block;
        s16 cage_situation = block->sit_opp;
        if (cage_situation >= 8 && (cage_situation < 10 || cage_situation == 13) && block->spirit >= 71) {
            s8 health_band = (s8)((s32)block->opp_health / 50);
            if (health_band >= 6)
                health_band = 5;
            if (mem_s8(0x8014D314 + (u32)(s32)health_band) < block->opp_down &&
                !mode_recent(ai_mode::WalkToDownedOpponentAndPickUp)) {
                ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant1);
                return;
            }
        }
    }
    if ((u8)ai_decide_at_distance())
        return;
    if ((g_ai_opp->meter_flags & meter_flags::FinisherMode) && (u8)ai_decide_change_area())
        return;
    block = g_ai_cur_block;
    if ((f64)block->dist_p < 170.0) {
        if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3) {
            if (g_ai_opp->place_action_flags & place_action_flags::Busy) {
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
            if ((u8)chance_check(block->skill)) {
                block = g_ai_cur_block;
                if (block->sit_opp == 8) {
                    if (block->body_dist < block->dist)
                        ai_set_mode(ai_mode::WalkToDownedOpponent);
                    else
                        ai_set_mode(ai_mode::StrikeDownedOpponent);
                    return;
                }
                if ((u8)chance_check(700))
                    ai_set_mode(ai_mode::StrikeThenFollowUp);
                else
                    ai_set_mode(ai_mode::Strike);
                return;
            }
            if ((u8)chance_check(g_ai_cur_block->skill))
                ai_set_mode(ai_mode::WalkTowardOpponent);
            else
                ai_set_mode(ai_mode::WaitAndWatch);
            return;
        }
        switch (g_ai_cur_block->sit_opp) {  // jump table 0x8014FD08 (situation - 6)
        case 6:
        case 10: {
            block = g_ai_cur_block;
            s16 near_situation = block->sit_opp;
            skill_roll = (s32)(u16)block->skill;  // s1
            if (near_situation == 10) {
                f64 scale = (g_ai_opp->grapple_flags & grapple_flags::Strong) ? 1.2 : 0.8;
                skill_roll = (s32)((f64)(s16)skill_roll * scale);  // trunc.w.d
            }
            if ((u8)chance_check((s16)skill_roll)) {
                if (g_ai_cur_block->sit_opp == 10)
                    ai_decide_close();
                else
                    ai_decide_opponent_focused();
                return;
            }
            if ((u8)chance_check(g_ai_cur_block->skill)) {
                ai_pick_mode_weighted(0x8014D2A0);
                return;
            }
            ai_set_mode(ai_mode::WalkTowardOpponent);
            return;
        }
        case 8:
            ai_decide_vs_opponent_down();
            return;
        case 9:
        case 13:
        case 26:
        case 27:
            ai_decide_vs_lying();
            return;
        case 11:
            ai_decide_far();
            return;
        case 12:
            ai_decide_far_b();
            return;
        case 15:
            ai_decide_close_b();
            return;
        default:
            if (g_ai_opp->place_action_flags & place_action_flags::Busy) {
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
            ai_decide_engage_chance();
            return;
        }
    }
    if (g_ai_opp->place_action_flags & place_action_flags::Busy) {
        if ((u8)chance_check(block->skill))
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        else
            ai_set_mode(ai_mode::WaitAndWatch);
        return;
    }
    if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3) {
        if (block->sit_opp == 8) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if ((u8)chance_check(block->skill))
            ai_set_mode(ai_mode::RunAndStrike);
        else
            ai_pick_mode_weighted(0x8014D2C4);
        return;
    }
    if ((u8)chance_check(g_ai_cur_block->skill)) {
        if (g_ai_opp->state == state::RunningShoulderBlock) {
            ai_decide_opponent_focused();
            return;
        }
        switch (g_ai_cur_block->sit_opp) {  // jump table 0x8014FD70 (situation - 8)
        case 8:
        case 9:
        case 13:
            if (g_ai_self->meter_flags & meter_flags::Special) {
                ai_set_mode(ai_mode::TauntForFinisherMode);  // handler ai_mode_41_taunt
                return;
            }
            if ((u8)ai_decide_vs_down_b())
                return;
            ai_set_mode(ai_mode::WalkToDownedOpponent);  // the original goes on to the last part below
            break;
        case 11:
        case 26:
        case 27:
            ai_decide_far();
            return;
        case 12:
            ai_decide_far_b();
            return;
        case 15:
            ai_decide_close_b();
            return;
        default:
            if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (u8)chance_check(600)) {
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
            break;
        }
    }
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop) && (g_ai_cur_block->flags & ai_flags::RingVsApron)) {
        ai_set_mode(ai_mode::RunAndStrike);
        return;
    }
    if ((u8)chance_check(mem_s16(0x8014D2F0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
        // The roll reads s1: the skill value of the last C-right roll above, or, when none ran, 0x8014D290 from
        // ai_update: negative as an s16, so chance_check draws its random numbers and always fails.
        if ((u8)chance_check((s16)skill_roll)) {
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
    }
    ai_pick_mode_weighted(0x8014D2C4);
}

// N64 0x800FC7A8: against an opponent in finisher mode (from ai_decide_in_ring and ai_decide_floor): on a skill
// roll, 1 after setting a mode, else 0.
// - Where 0x1000 (both on the floor), the two in different ring zones (+0x1E / +0x2C) and more than 200 apart: without
//   weapon_flags 0x01, the chance 0x8014D328[trait +38] x the f32 0x8014D340[attrs +6] (truncated) for 95 (go to
//   area); then the trait +38 chance 0x8014D334 for 25 when neither 27 nor 28 is in the last five modes.
// - Otherwise (or failing those): the trait +37 chance 0x8014D31C, then 33 at 50%, else 36; failing it 0.
// No Mercy: ai_decide_change_area (0x800F2428).
s32 ai_decide_change_area() {
    // The first five entries of the CPU's AI mode history (0x8016ECD8 + 20 x slot); inline in the original.
    auto mode_recent = [](s16 mode) -> s32 {
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 5; i++)
            if (mem_s16(history + 2u * (u32)i) == mode)
                return 1;
        return 0;
    };
    if (!(u8)chance_check(g_ai_cur_block->skill))
        return 0;
    AiBlock *block = g_ai_cur_block;
    if ((block->flags & ai_flags::BothOnFloor) && block->zone_self != block->zone_opp && 200.0 < (f64)block->dist_p) {
        Wrestler *self = g_ai_self;
        if (!(self->weapon_flags & weapon_flags::HoldingWeapon)) {
            s16 base = mem_s16(0x8014D328 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
            f32 scale = mem_f32(0x8014D340 + 4u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck)));
            s16 chance = (s16)(s32)((f32)base * scale);  // trunc.w.s
            if ((u8)chance_check(chance)) {
                ai_set_mode(ai_mode::FetchCrowdWeapon);
                return 1;
            }
        }
        if ((u8)chance_check(mem_s16(0x8014D334 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) && !mode_recent(ai_mode::DropOffApron) &&
            !mode_recent(ai_mode::LeaveRingThroughRopes)) {
            ai_set_mode(ai_mode::HeadForRing);
            return 1;
        }
    }
    if (!(u8)chance_check(mem_s16(0x8014D31C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))  // trait +37
        return 0;
    if ((u8)chance_check(500))
        ai_set_mode(ai_mode::WalkTowardOpponent);
    else
        ai_set_mode(ai_mode::RunAwayFromOpponent);
    return 1;
}

// N64 0x800FF014: the CPU's decision for where-class 0x100 (ai_choose_mode). In order:
// - Under match type and rule 0x400: 25.
// - The tag deciders (as ai_decide_in_ring's).
// - Same ring zone as the opponent:
//   - Within 170: 30% 3 (strike); at place_action_flags 0x10 under match type 0x200 without rule 0x40 and role_flags
//     0x08, ai_apron_walk then 52; a 30% roll: without rule 0x04 the trait +38 chance (0x8014D4C4) for 27
//     unless 25 is recent, else 25 when neither 27 nor 28 is recent; then a 15% roll for 48.
//   - Beyond: the trait +38 chance for 27 unless 25 is recent; a 15% roll for 48; else 25 when neither 27 nor
//     28 is recent.
// - Another zone: the trait +38 chance for 27 unless 25 is recent; else 25 with role_flags 0x08.
// ("Recent": in the first five entries of the mode history, inline in the original.)
// No Mercy: ai_decide_apron_vs_apron (0x800F473C).
void ai_decide_apron_vs_apron() {
    auto mode_recent = [](s16 mode) -> s32 {
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 5; i++)
            if (mem_s16(history + 2u * (u32)i) == mode)
                return 1;
        return 0;
    };
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if ((u8)ai_focus_switch_check())
        return;
    if ((u8)ai_tag_help_check())
        return;
    if ((u8)ai_tag_reach_check() && (u8)ai_tag_reach())
        return;
    if ((g_match_type & match_type::TripleThreat) && (u8)ai_tag_extra())
        return;
    if (g_ai_self->ring_zone == g_ai_opp->ring_zone) {
        if ((f64)g_ai_cur_block->dist_p < 170.0) {
            if ((u8)chance_check(300)) {
                ai_set_mode(ai_mode::Strike);
                return;
            }
            Wrestler *self = g_ai_self;
            if ((self->place_action_flags & place_action_flags::OnApron) && (g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) && !(self->role_flags & role_flags::Legal) &&
                (u8)ai_apron_walk()) {
                ai_set_mode(ai_mode::WalkRandomlyByZone);
                return;
            }
            if ((u8)chance_check(300)) {
                s16 chance = (s16)mem_u16(0x8014D4C4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));  // lhu here
                if (!(g_match_rules & match_rules::InRingOnly) && (u8)chance_check(chance) && !mode_recent(ai_mode::HeadForRing)) {
                    ai_set_mode(ai_mode::DropOffApron);
                    return;
                }
                if (!mode_recent(ai_mode::DropOffApron) && !mode_recent(ai_mode::LeaveRingThroughRopes)) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
            if ((u8)chance_check(150))
                ai_set_mode(ai_mode::DodgeDive);
            return;
        }
        if ((u8)chance_check(mem_s16(0x8014D4C4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) && !mode_recent(ai_mode::HeadForRing)) {
            ai_set_mode(ai_mode::DropOffApron);
            return;
        }
        if ((u8)chance_check(150)) {
            ai_set_mode(ai_mode::DodgeDive);
            return;
        }
        if (mode_recent(ai_mode::DropOffApron))
            return;
        if (mode_recent(ai_mode::LeaveRingThroughRopes))
            return;
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if ((u8)chance_check(mem_s16(0x8014D4C4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) && !mode_recent(ai_mode::HeadForRing)) {
        ai_set_mode(ai_mode::DropOffApron);
        return;
    }
    if (g_ai_self->role_flags & role_flags::Legal)
        ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x800FF50C: the CPU's decider with both on the floor (where-class 0x1000, from ai_choose_mode, also in
// state 0x8C).
// - The tag reach (ai_tag_reach_check then ai_tag_reach), and under match type 0x10000 ai_tag_extra.
// - Carrying (state 140): while the own ring quarter's corner (+0x50 + 4 x quarter) is over 130 away, holds the
//   d-pad towards that corner; nothing else.
// - ai_decide_floor_timeout, ai_focus_switch_check, ai_tag_help_check.
// - An opponent with weapon_flags 0x01 in situation 2 facing the CPU (within 170 of its facing): mode 89 on a skill
//   roll, else the weighted list 0x8014D508.
// - An opponent with meter_flags 0x04: ai_decide_change_area; then ai_decide_floor_b.
// - Near (perceived distance under 170):
//   - A CPU with weapon_flags 0x01 and trait +38 2 / 3: wait (24) against an opponent at place_action_flags 0x01; else
//     on a skill roll 40 / 15 (situation 8, by body distance against distance) or 7 / 3; when it fails 33 / 24.
//   - Otherwise by the opponent's situation:
//     - 6 / 10: a skill roll (x 1.2 / x 0.8 by the opponent's grapple_flags 0x04 in situation 10), to ai_decide_close
//       / ai_decide_opponent_focused.
//     - 8: ai_decide_vs_opponent_down. 9 / 13 / 26: ai_decide_vs_lying.
//     - 11 / 12 / 15: ai_decide_far / ai_decide_far_b / ai_decide_close_b.
//     - Others: 24 at place_action_flags 0x01, else ai_decide_engage_chance.
// - Far:
//   - Opponent at place_action_flags 0x01: 40 on a skill roll, else 24.
//   - A CPU with weapon_flags 0x01 and trait +38 2 / 3: 40 in situation 8, else 8 on a skill roll, else the list
//     0x8014D4F4.
//   - Otherwise on a skill roll: opponent in state 7 ai_decide_opponent_focused; else by situation:
//     - 8 / 9 / 13: 42 with meter_flags 0x02, else 40 and on to the last step.
//     - 11 / 26 ai_decide_far, 12 ai_decide_far_b, 15 ai_decide_close_b.
//     - Others: trait StyleShoot and a 45% roll mode 4.
//   - The last step: trait +37's chance and a 30% roll mode 8, else the list 0x8014D4F4.
// No Mercy: ai_decide_floor (0x800F49C8).
void ai_decide_floor() {
    if ((s8)ai_tag_reach_check() != 0 && (s8)ai_tag_reach() != 0)
        return;
    if ((g_match_type & match_type::TripleThreat) && (s8)ai_tag_extra() != 0)
        return;
    if (g_ai_self->state == state::CarryAttacker) {
        AiBlock *block = g_ai_cur_block;
        f32 corner_dist = ((f32 *)((u8 *)block + 0x50))[block->quad_self];  // +0x50: the corners' distances
        if (!((f64)corner_dist > 130.0))
            return;
        Vec3 corner;
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)block->quad_self);  // the ring corners, (x, z) f32 pairs
        corner.y = 0.0f;  // ? the original leaves y (sp+36) unwritten; dir8_to reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)g_ai_cur_block->quad_self);
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        s32 dir = dir8_to(&self_point, &corner);
        g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
        return;
    }
    if ((s8)ai_decide_floor_timeout() != 0)
        return;
    if ((s8)ai_focus_switch_check() != 0)
        return;
    if ((s8)ai_tag_help_check() != 0)
        return;
    if ((g_ai_opp->weapon_flags & weapon_flags::HoldingWeapon) && g_ai_cur_block->sit_opp == 2) {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        f32 offset[4];  // dx, xz distance, dz, angle (an s32 in the fourth word)
        vec_xz_offset(&opp_point, &self_point, offset);  // the return value is dropped
        s32 angle;
        std::memcpy(&angle, &offset[3], 4);
        if (abs_i(angle_diff(angle, g_ai_opp->facing)) < 170) {
            if ((s8)chance_check(g_ai_cur_block->skill) != 0)
                ai_set_mode(ai_mode::ReplyToRunner);
            else
                ai_pick_mode_weighted(0x8014D508);
            return;
        }
    }
    if ((g_ai_opp->meter_flags & meter_flags::FinisherMode) && (s8)ai_decide_change_area() != 0)
        return;
    if ((s8)ai_decide_floor_b() != 0)
        return;
    AiBlock *block = g_ai_cur_block;
    if ((f64)block->dist_p < 170.0) {
        // Near.
        if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && (u32)(mem_u8(A_AI_TRAIT_38) - 2) < 2) {  // trait +38 2 / 3
            if (g_ai_opp->place_action_flags & place_action_flags::Busy) {
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
            if ((s8)chance_check(block->skill) != 0) {
                AiBlock *cur_block = g_ai_cur_block;
                if (cur_block->sit_opp == 8) {
                    if (cur_block->body_dist < cur_block->dist)
                        ai_set_mode(ai_mode::WalkToDownedOpponent);
                    else
                        ai_set_mode(ai_mode::StrikeDownedOpponent);
                    return;
                }
                if ((s8)chance_check(700) != 0)
                    ai_set_mode(ai_mode::StrikeThenFollowUp);
                else
                    ai_set_mode(ai_mode::Strike);
                return;
            }
            if ((s8)chance_check(g_ai_cur_block->skill) != 0)
                ai_set_mode(ai_mode::WalkTowardOpponent);
            else
                ai_set_mode(ai_mode::WaitAndWatch);
            return;
        }
        switch (g_ai_cur_block->sit_opp) {  // jump table 0x8014FF00 (situation - 6)
        case 8:
            ai_decide_vs_opponent_down();
            return;
        case 9: case 13: case 26:
            ai_decide_vs_lying();
            return;
        case 6: case 10: {
            AiBlock *cur_block = g_ai_cur_block;
            s16 chance = cur_block->skill;
            if (cur_block->sit_opp == 10) {
                f64 factor = (g_ai_opp->grapple_flags & grapple_flags::Strong) ? 1.2 : 0.8;
                chance = (s16)(s32)((f64)(s16)cur_block->skill * factor);
            }
            if ((s8)chance_check(chance) != 0) {
                if (g_ai_cur_block->sit_opp == 10)
                    ai_decide_close();
                else
                    ai_decide_opponent_focused();
                return;
            }
            if ((s8)chance_check(g_ai_cur_block->skill) != 0)
                ai_pick_mode_weighted(0x8014D4D0);
            else
                ai_set_mode(ai_mode::WalkTowardOpponent);
            return;
        }
        case 11:
            ai_decide_far();
            return;
        case 12:
            ai_decide_far_b();
            return;
        case 15:
            ai_decide_close_b();
            return;
        default:
            if (g_ai_opp->place_action_flags & place_action_flags::Busy)
                ai_set_mode(ai_mode::WaitAndWatch);
            else
                ai_decide_engage_chance();
            return;
        }
    }
    // Far.
    if (g_ai_opp->place_action_flags & place_action_flags::Busy) {
        if ((s8)chance_check(block->skill) != 0)
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        else
            ai_set_mode(ai_mode::WaitAndWatch);
        return;
    }
    if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && (u32)(mem_u8(A_AI_TRAIT_38) - 2) < 2) {  // trait +38 2 / 3
        if (block->sit_opp == 8) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if ((s8)chance_check(block->skill) != 0)
            ai_set_mode(ai_mode::RunAndStrike);
        else
            ai_pick_mode_weighted(0x8014D4F4);
        return;
    }
    if ((s8)chance_check(g_ai_cur_block->skill) != 0) {
        if (g_ai_opp->state == state::RunningShoulderBlock) {
            ai_decide_opponent_focused();
            return;
        }
        switch (g_ai_cur_block->sit_opp) {  // jump table 0x8014FF68 (situation - 8)
        case 8: case 9: case 13:
            if (g_ai_self->meter_flags & meter_flags::Special) {
                ai_set_mode(ai_mode::TauntForFinisherMode);
                return;
            }
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            goto last_step;  // the original goes on after setting 40
        case 11: case 26:
            ai_decide_far();
            return;
        case 12:
            ai_decide_far_b();
            return;
        case 15:
            ai_decide_close_b();
            return;
        default:
            if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (s8)chance_check(450) != 0) {  // trait StyleShoot
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
            break;
        }
    }
last_step:
    // 0x8016F0B2: trait +37 (s8); 0x8014D51C: its chance table (s16).
    if ((s8)chance_check(mem_s16(0x8014D51C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) != 0 &&
        (s8)chance_check(300) != 0) {
        ai_set_mode(ai_mode::RunAndStrike);
        return;
    }
    ai_pick_mode_weighted(0x8014D4F4);
}

// N64 0x80100048: the CPU's decider for AI where-class 0x4000 (from ai_choose_mode).
// - +0x88 bit 0x20 on the CPU: mode 118.
// - On a skill roll, within 160 and a height difference under 180: opponent in state 83 and trait +36's chance
//   (0x8014D584): mode 4; within 130: opponent in state 176 and trait +35's chance (0x8014D57C): mode 4; the
//   opponent's situation not 8 / 9 / 11-14 and not at place_action_flags 0x05: trait +37's chance (0x8014D570) x trait
//   +34's rate (0x8014D594, f32): mode 121.
// - Then (also from a height difference of 180+ within 160): within 130 with the opponent in state 171, its
//   own spirit under 10 and a skill roll: holds 0x8000 (A).
// - Then (also when the skill roll fails or 160+ away): a height difference over 200: spirit under 25 and trait
//   +39's chance (0x8014D58C) mode 41; the opponent in situation 8 / 9 / 13 and that chance: 41; else 113.
//   A height difference of 200 or less: 113.
// No Mercy: ai_decide_cage_wall_vs_ring (0x800FBA08).
void ai_decide_cage_wall_vs_ring() {
    if (g_ai_self->wall_dirs & 0x20) {  // No Mercy's wall_dirs
        ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant3);
        return;
    }
    AiBlock *block;
    if ((s8)chance_check(g_ai_cur_block->skill) == 0)
        goto high;
    block = g_ai_cur_block;
    if (!((f64)block->dist_p < 160.0))
        goto high;
    if ((f64)block->height_diff < 180.0) {
        // 0x8016F169: trait +36 (s8); 0x8014D584: its chance table (s16).
        if (g_ai_opp->state == state::GrappleAttempt &&
            (s8)chance_check(mem_s16(0x8014D584 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36))) != 0) {
            ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
        if ((f64)g_ai_cur_block->dist_p < 130.0) {
            // 0x8016ED28: trait +35 (s8); 0x8014D57C: its chance table (s16).
            if (g_ai_opp->state == state::StrikeAtOpponentOnCageWall &&
                (s8)chance_check(mem_s16(0x8014D57C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35))) != 0) {
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
            s16 situation = g_ai_cur_block->sit_opp;
            bool skip = (situation >= 8 && situation < 10) || (situation >= 11 && situation < 15);
            if (!skip && !(g_ai_opp->place_action_flags & (place_action_flags::Busy | place_action_flags::Aerial))) {
                // trait +37's chance (0x8014D570, s16) x trait +34's rate (0x801671D8 indexes 0x8014D594, f32).
                s16 base = mem_s16(0x8014D570 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
                f32 rate = mem_f32(0x8014D594 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
                s32 chance = (s32)((f32)base * rate);
                if ((s8)chance_check((s16)chance) != 0) {
                    ai_set_mode(ai_mode::StrikeFromCageWall);
                    return;
                }
            }
        }
    }
    block = g_ai_cur_block;
    if ((f64)block->dist_p < 130.0 && g_ai_opp->state == state::CageShake && block->spirit < 10 &&
        (s8)chance_check(block->skill) != 0) {
        g_ai_cur_block->held = btn::A;
        return;
    }
high:
    block = g_ai_cur_block;
    if (!(200.0 < (f64)block->height_diff)) {
        ai_set_mode(ai_mode::WalkInDirectionVariant1);
        return;
    }
    // A_AI_TRAIT_39 (s8) indexes 0x8014D58C (s16).
    if (block->spirit < 25 && (s8)chance_check(mem_s16(0x8014D58C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) != 0) {
        ai_set_mode(ai_mode::Taunt);
        return;
    }
    s16 situation = g_ai_cur_block->sit_opp;
    if (situation < 8) {
        ai_set_mode(ai_mode::WalkInDirectionVariant1);
        return;
    }
    if (!(situation < 10) && situation != 13) {
        ai_set_mode(ai_mode::WalkInDirectionVariant1);
        return;
    }
    if ((s8)chance_check(mem_s16(0x8014D58C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) != 0)
        ai_set_mode(ai_mode::Taunt);
    else
        ai_set_mode(ai_mode::WalkInDirectionVariant1);
}

// N64 0x80100364: the CPU's decider for AI where-class 0x8000 (from ai_choose_mode), by the two wrestlers' ring
// zones (+0x68).
// - A failed skill roll: the fallback (118 with +0x88 bit 0x20, else 113).
// - Within 130 with the opponent in state 178 and trait +35's chance (0x8014D5B4): mode 4.
// - The chance: trait +37's (0x8014D5A8) x trait +34's rate (0x8014D5C4, f32); +300 against state 181, and
//   against state 172 +300 when its own spirit is 51+ or -150 when under 20.
// - Same zone: that chance, else the fallback. Within 250: within 140 and a height difference under 180 mode
//   121; spirit 20-80 the fallback; a height difference of 180 or less 115; else 113 when below the opponent
//   (point_120.y), 114 when not. 250+: not against state 181, spirit under 25 and trait +39's chance
//   (0x8014D5BC): 41, else the fallback.
// - Opposite zone (zone ^ 2): against state 181 the fallback; spirit under 20 without +0x88 0x20: 119 with
//   +0x88 0x10, else 114; spirit under 25 and trait +39's chance: 41; else the fallback.
// - Other zones: within 140 and a height difference under 180: the chance 121, else the fallback. Against
//   state 181 the fallback. Within 350: spirit 35+ the fallback, a height difference of 180 or less 115, else
//   113 / 114 by height. 350+: as the opposite zone.
// No Mercy: ai_decide_both_cage_wall (0x800FBBC0).
void ai_decide_both_cage_wall() {
    s16 mode;
    if ((s8)chance_check(g_ai_cur_block->skill) == 0)
        goto fallback;
    // 0x8016ED28: trait +35 (s8); 0x8014D5B4: its chance table (s16).
    if ((f64)g_ai_cur_block->dist_p < 130.0 && g_ai_opp->state == state::CageWallStrike &&
        (s8)chance_check(mem_s16(0x8014D5B4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35))) != 0) {
        mode = ai_mode::ShortBlockHold;
        goto set;
    }
    {
        // trait +37's chance (0x8016F0B2 indexes 0x8014D5A8, s16) x trait +34's rate (0x801671D8 indexes
        // 0x8014D5C4, f32).
        s16 base = mem_s16(0x8014D5A8 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
        f32 rate = mem_f32(0x8014D5C4 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
        s32 scaled = (s32)((f32)base * rate);
        s32 chance = scaled;
        s16 opp_state = g_ai_opp->state;
        if (opp_state == state::CageHang) {
            s16 spirit = g_ai_cur_block->spirit;
            if (spirit >= 51)
                chance = scaled + 300;
            if (spirit < 20)
                chance = chance - 150;
        } else if (opp_state == state::CageTopClimbOver) {
            chance = scaled + 300;
        }
        Wrestler *self = g_ai_self;
        Wrestler *o = g_ai_opp;
        s16 zone = self->ring_zone;
        if (zone == o->ring_zone) {
            // Same zone.
            if ((s8)chance_check((s16)chance) == 0)
                goto fallback;
            AiBlock *block = g_ai_cur_block;
            f64 dist = (f64)block->dist_p;
            if (dist < 250.0) {
                if (dist < 140.0 && (f64)block->height_diff < 180.0) {
                    mode = ai_mode::StrikeFromCageWall;
                    goto set;
                }
                block = g_ai_cur_block;
                if ((u32)((u32)(u16)block->spirit - 20) < 61)  // spirit 20-80
                    goto fallback;
                if (!(180.0 < (f64)block->height_diff)) {
                    mode = ai_mode::WalkInDirectionVariant3;
                    goto set;
                }
                mode = g_ai_self->point_120.y < g_ai_opp->point_120.y ? ai_mode::WalkInDirectionVariant1
                                                                      : ai_mode::WalkInDirectionVariant2;
                goto set;
            }
            if (g_ai_opp->state == state::CageTopClimbOver)
                goto fallback;
            if (!(block->spirit < 25))
                goto fallback;
            // A_AI_TRAIT_39 (s8) indexes 0x8014D5BC (s16).
            if ((s8)chance_check(mem_s16(0x8014D5BC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) == 0)
                goto fallback;
            mode = ai_mode::Taunt;
            goto set;
        }
        if ((s16)(zone ^ 2) == o->ring_zone) {
            // The opposite zone.
            if (o->state == state::CageTopClimbOver)
                goto fallback;
            if (g_ai_cur_block->spirit < 20) {
                u32 dpad = self->wall_dirs;
                if (!(dpad & 0x20)) {
                    mode = (dpad & 0x10) ? ai_mode::CUpWithDpadDown : ai_mode::WalkInDirectionVariant2;
                    goto set;
                }
            }
            if (!(g_ai_cur_block->spirit < 25))
                goto fallback;
            if ((s8)chance_check(mem_s16(0x8014D5BC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) == 0)
                goto fallback;
            mode = ai_mode::Taunt;
            goto set;
        }
        // Other zones.
        AiBlock *block = g_ai_cur_block;
        if ((f64)block->dist_p < 140.0 && (f64)block->height_diff < 180.0) {
            if ((s8)chance_check((s16)chance) == 0)
                goto fallback;
            mode = ai_mode::StrikeFromCageWall;
            goto set;
        }
        if (g_ai_opp->state == state::CageTopClimbOver)
            goto fallback;
        block = g_ai_cur_block;
        if ((f64)block->dist_p < 350.0) {
            if (!(block->spirit < 35))
                goto fallback;
            if (!(180.0 < (f64)block->height_diff)) {
                mode = ai_mode::WalkInDirectionVariant3;
                goto set;
            }
            mode = g_ai_self->point_120.y < g_ai_opp->point_120.y ? ai_mode::WalkInDirectionVariant1
                                                                  : ai_mode::WalkInDirectionVariant2;
            goto set;
        }
        if (block->spirit < 20) {
            u32 dpad = g_ai_self->wall_dirs;
            if (!(dpad & 0x20)) {
                mode = (dpad & 0x10) ? ai_mode::CUpWithDpadDown : ai_mode::WalkInDirectionVariant2;
                goto set;
            }
        }
        if (!(g_ai_cur_block->spirit < 25))
            goto fallback;
        if ((s8)chance_check(mem_s16(0x8014D5BC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) != 0) {
            mode = ai_mode::Taunt;
            goto set;
        }
    }
fallback:
    mode = (g_ai_self->wall_dirs & 0x20) ? ai_mode::WalkToEdgeAndClimbOutVariant3
                                             : ai_mode::WalkInDirectionVariant1;
set:
    ai_set_mode(mode);
}

// N64 0x80100848: whether the CPU should leave the tag decision to ai_tag_reach (1) or not (0).
// - Match type 0x200: 1 under rule 0x40 or when the CPU lacks role_flags 0x08.
// - Not match type 0x100: 0.
// - A ringside ally (role_flags 0x01): 1 when another present (+0x02 not -1) run-in wrestler (role_flags 0x02)
//   is fresh (entrant_flags 0x02).
// - A run-in wrestler (role_flags 0x02): 1 when itself fresh (entrant_flags 0x02), or another is (as above); else 0.
// No Mercy: ai_tag_reach_check (0x800F5614).
s8 ai_tag_reach_check() {
    if (g_match_type & match_type::Tag) {
        if (g_match_rules & match_rules::NoTag)
            return 1;
        if (!(g_ai_self->role_flags & role_flags::Legal))
            return 1;
    }
    if (!(g_match_type & match_type::Singles))
        return 0;
    Wrestler *self = g_ai_self;
    if (self->role_flags & role_flags::RingsideAlly) {
        s8 own_slot = self->slot;
        for (s8 i = 0; i < 4; i++) {
            if (i == own_slot)
                continue;
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1)
                continue;
            if (!(other->role_flags & role_flags::RunIn))
                continue;
            if (other->entrant_flags & entrant_flags::FreshRunIn)
                return 1;
        }
        self = g_ai_self;
    }
    if (!(self->role_flags & role_flags::RunIn))
        return 0;
    if (self->entrant_flags & entrant_flags::FreshRunIn)
        return 1;
    s8 own_slot = self->slot;
    for (s8 i = 0; i < 4; i++) {
        if (i == own_slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)
            continue;
        if (!(other->role_flags & role_flags::RunIn))
            continue;
        if (other->entrant_flags & entrant_flags::FreshRunIn)
            return 1;
    }
    return 0;
}

// N64 0x80100E54: whether the CPU's partner (A_AI_PARTNER) is busy.
// - State 69: 1.
// - State 73 at step 5, or states 88 / 104 / 106: 1 when its current move's record (0x8009FDDC + 0x4480 x slot
//   + 32 x move_num) has bits 0x600.
// - Else 0.
// No Mercy: ai_partner_busy (0x800F5D9C).
s8 ai_partner_busy() {
    // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
    u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
    if (partner_index >= 4) WM_UNDECOMPILED("ai_partner_busy: A_AI_PARTNER is not a wrestler record");
    Wrestler *partner = &g_wrestlers[partner_index];
    switch (partner->state) {  // jump table 0x80150060 (state - 69)
    case state::CoverFromStanding:
        return 1;
    case state::GroundGrappleAttacker:
        if (partner->state_step != 5)
            return 0;
        break;
    case state::MoveAttacker: case state::ChainMoveAttacker: case state::CarryMoveAttacker:
        break;
    default:
        return 0;
    }
    // The partner's move record: 0x8009FDDC + 17536 x slot + 32 x move_num (flags word).
    u32 flags = mem_u32(A_MOVESET_FLAGS + 17536u * (u32)(s32)partner->slot + 32u * (u32)(s32)partner->move_num);
    if (flags & 0x600)
        return 1;
    return 0;
}

// N64 0x80102838: the near decider's follow-up against an opponent in situation 10 (from ai_decide_floor
// and ai_decide_in_ring).
// - The chance: trait +36's (0x8014D6EC, s16) x trait +37's rate (0x8014D6D8, f32).
// - Over 200 away: the list 0x8014D628 on that chance, else 0x8014D604. Over 160: 0x8014D674, else 0x8014D648.
// - Closer, only against state 83: (skill + spirit) x 2.2 (CPU level 0) or x 1.2, x the rate, x trait
//   +36's table entry (as u16): the list 0x8014D6C4 on that chance, else 0x8014D6A4.
// No Mercy: ai_decide_close (0x800F6D30).
void ai_decide_close() {
    // 0x8016F169: trait +36 (s8); 0x8016F0B2: trait +37 (s8).
    s16 base = mem_s16(0x8014D6EC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36));
    f32 rate = mem_f32(0x8014D6D8 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
    AiBlock *block = g_ai_cur_block;
    f32 product = (f32)base * rate;
    f64 dist = (f64)block->dist_p;
    s32 chance = (s32)product;
    if (200.0 < dist) {
        if ((s8)chance_check((s16)chance) != 0)
            ai_pick_mode_weighted(0x8014D628);
        else
            ai_pick_mode_weighted(0x8014D604);
        return;
    }
    if (160.0 < dist) {
        if ((s8)chance_check((s16)chance) != 0)
            ai_pick_mode_weighted(0x8014D674);
        else
            ai_pick_mode_weighted(0x8014D648);
        return;
    }
    if (g_ai_opp->state != state::GrappleAttempt)
        return;
    s16 sum = (s16)((u16)block->skill + (u16)block->spirit);
    f64 factor = (block->level == 0) ? 2.2 : 1.2;
    f64 scaled = (f64)sum * factor;
    scaled = scaled * (f64)rate;
    s32 truncated = (s32)scaled;
    u16 entry = mem_u16(0x8014D6EC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36));
    s32 close_chance = (s32)((u32)truncated * (u32)entry);  // mult, low word
    if ((s8)chance_check((s16)close_chance) != 0)
        ai_pick_mode_weighted(0x8014D6C4);
    else
        ai_pick_mode_weighted(0x8014D6A4);
}

// N64 0x801029DC: the follow-up against an opponent in situation 6 (or in state 7) (from ai_decide_floor
// and ai_decide_in_ring).
// - Opponent in state 7: trait +35's chance (0x8014D748) x 1.3, x 1.15 when its perceived health is 100+:
//   mode 39, else 38.
// - Over 200 away: trait +35's chance (0x8014D748 with trait StyleShoot, else 0x8014D750) x trait +37's
//   rate (0x8014D734, f32): the list 0x8014D714, else 0x8014D6F4.
// - Closer: own health more than 100 over the opponent's and a 60% roll: wait (24). Else (skill + spirit) x
//   2.2 (CPU level 0) or x 1.2, x the rate, x 1.2 against states 35 / 38, x 1.35 against 39; when that
//   passes, trait +35's chance (0x8014D748 with attrs bit 0x04 or the opponent's weapon_flags 0x01, else
//   0x8014D750): 39, else 38.
// No Mercy: ai_decide_opponent_focused (0x800F6FA4).
void ai_decide_opponent_focused() {
    s16 mode;
    if (g_ai_opp->state == state::RunningShoulderBlock) {
        // 0x8016ED28: trait +35 (s8); 0x8014D748: its chance table (s16).
        s16 base;
        f64 factor;
        if (!(g_ai_cur_block->opp_health < 100)) {
            base = mem_s16(0x8014D748 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
            factor = 1.15;
        } else {
            base = mem_s16(0x8014D748 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
            factor = 1.3;
        }
        s32 chance = (s32)((f64)base * factor);
        mode = (s8)chance_check((s16)chance) != 0 ? ai_mode::BlockDive : ai_mode::HoldBlock;
        ai_set_mode(mode);
        return;
    }
    AiBlock *block = g_ai_cur_block;
    if (200.0 < (f64)block->dist_p) {
        s16 base;
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)  // trait StyleShoot
            base = mem_s16(0x8014D748 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
        else
            base = mem_s16(0x8014D750 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
        f32 rate = mem_f32(0x8014D734 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));  // trait +37's rate
        s32 chance = (s32)((f32)base * rate);
        if ((s8)chance_check((s16)chance) != 0)
            ai_pick_mode_weighted(0x8014D714);
        else
            ai_pick_mode_weighted(0x8014D6F4);
        return;
    }
    if (block->health - block->opp_health >= 101 && (s8)chance_check(600) != 0) {
        ai_set_mode(ai_mode::WaitAndWatch);
        return;
    }
    block = g_ai_cur_block;
    s16 sum = (s16)((u16)block->skill + (u16)block->spirit);
    f64 factor = (block->level == 0) ? 2.2 : 1.2;
    f64 scaled = (f64)sum * factor;
    scaled = scaled * (f64)mem_f32(0x8014D734 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));  // trait +37's rate
    s32 chance = (s32)scaled;
    s16 opp_state = g_ai_opp->state;
    if (opp_state == state::WeaponSwingLight)
        chance = (s32)((f64)(s16)chance * 1.2);
    else if (opp_state == state::StrongStrike)
        chance = (s32)((f64)(s16)chance * 1.2);
    else if (opp_state == state::WeaponSwingHard)
        chance = (s32)((f64)(s16)chance * 1.35);
    if ((s8)chance_check((s16)chance) == 0)
        return;
    u16 entry;
    if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) || (g_ai_opp->weapon_flags & weapon_flags::HoldingWeapon))
        entry = mem_u16(0x8014D748 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
    else
        entry = mem_u16(0x8014D750 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35));
    mode = (s8)chance_check((s16)entry) != 0 ? ai_mode::BlockDive : ai_mode::HoldBlock;
    ai_set_mode(mode);
}

// N64 0x80102D78: the follow-up against an opponent in situation 11 / 26 (from ai_decide_floor and
// ai_decide_in_ring, there also 27).
// - Over 170 away: mode 8 on a skill roll, else 40.
// - Under 160: trait +34's chance (0x8014D770) x 10: the list 0x8014D758, else 0x8014D764.
// - 160-170: 40.
// No Mercy: ai_decide_far (0x800F7318).
void ai_decide_far() {
    AiBlock *block = g_ai_cur_block;
    f64 dist = (f64)block->dist_p;
    if (170.0 < dist) {
        ai_set_mode((s8)chance_check(block->skill) != 0 ? ai_mode::RunAndStrike : ai_mode::WalkToDownedOpponent);
        return;
    }
    // 0x801671D8: trait +34 (s8); 0x8014D770: its table (read as u16, then s16).
    s16 entry = (s16)mem_u16(0x8014D770 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if (!(dist < 160.0)) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if ((s8)chance_check((s16)(entry * 10)) != 0)
        ai_pick_mode_weighted(0x8014D758);
    else
        ai_pick_mode_weighted(0x8014D764);
}

// N64 0x80102E54: the follow-up against an opponent in situation 12 (from ai_decide_floor and ai_decide_in_ring).
// - A failed skill roll: mode 40.
// - Over 170 away: mode 8 on another skill roll, else 40. Over 160: 40.
// - Closer: trait +34's chance (0x8014D794) x 10: the list 0x8014D77C, else 0x8014D788.
// No Mercy: ai_decide_far_b (0x800F7400).
void ai_decide_far_b() {
    if ((s8)chance_check(g_ai_cur_block->skill) == 0) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    AiBlock *block = g_ai_cur_block;
    f64 dist = (f64)block->dist_p;
    if (170.0 < dist) {
        ai_set_mode((s8)chance_check(block->skill) != 0 ? ai_mode::RunAndStrike : ai_mode::WalkToDownedOpponent);
        return;
    }
    if (160.0 < dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    // 0x801671D8: trait +34 (s8); 0x8014D794: its table (s16).
    s16 entry = mem_s16(0x8014D794 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if ((s8)chance_check((s16)(entry * 10)) != 0)
        ai_pick_mode_weighted(0x8014D77C);
    else
        ai_pick_mode_weighted(0x8014D788);
}

// N64 0x80102F50: the follow-up against an opponent in situation 15 (from ai_decide_floor and
// ai_decide_in_ring). Only on a skill roll:
// - Over 160 away: the list 0x8014D7A0 (trait StyleShoot) or 0x8014D7AC.
// - Closer: mode 37 (that bit) or the list 0x8014D7C0.
// No Mercy: ai_decide_close_b (0x800F7508).
void ai_decide_close_b() {
    AiBlock *block = g_ai_cur_block;
    if (160.0 < (f64)block->dist_p) {
        if ((s8)chance_check(block->skill) == 0)
            return;
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
            ai_pick_mode_weighted(0x8014D7A0);
        else
            ai_pick_mode_weighted(0x8014D7AC);
        return;
    }
    if ((s8)chance_check(block->skill) == 0)
        return;
    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
        ai_set_mode(ai_mode::BackAway);
    else
        ai_pick_mode_weighted(0x8014D7C0);
}

// N64 0x8010301C: an AI decider (called from ai_decide_in_ring, the ring-vs-ring where-classes): picks the next
// mode from the opponent's situation, the block's +0x66 plan bits, the perceived distance and the opponent's
// perceived health / down time.
// - Opponent situation 14 and own meter_flags 0x02: mode 42.
// - The per-slot byte 0x8016EEE8 set: with plan bit 0x1000 (unless the opponent has frame_flags 0x08, or plan
//   bit 0x08 without own meter_flags 0x04): 0x400 mode 43; 0x100 by distance: beyond 170 mode 32, beyond 160
//   mode 40, else mode 88 when the opponent's pose_flags 0x01 differs from plan bit 0x10, else 2 (plan 0x2000)
//   or 1. Without 0x1000 (plan bit 0x08 needing own meter_flags 0x04): beyond 170 mode 32, beyond 160 mode 40,
//   else mode 86.
// - Own weapon_flags 0x01 with trait 38 == 3: beyond 170 a skill roll picks list 0x8014D7EC, else mode 31;
//   closer than 160 list 0x8014D7D4; else mode 31.
// - Opponent situation 25: the trait-37 chance (0x8014D81C) for mode 31, else list 0x8014D7EC.
// - Own meter_flags 0x04 and no opponent frame_flags 0x08: beyond 170 mode 32, beyond 160 mode 40; else
//   (attrs +0x38 without 0x600 and a 30% roll) mode 86, else list 0x8014D7D4 with trait StyleShoot, else
//   mode 2.
// - Opponent down 91+ and its health under 40: the trait-39 chance (0x8014D834) for mode 41.
// - Beyond 160: a skill roll picks list 0x8014D7EC, else 0x8014D7F8.
// - Opponent frame_flags 0x08: down longer than the trait-37 threshold (0x8014D810) mode 7, else list
//   0x8014D7D4.
// - Else a chance (1000 with trait StyleShoot, else 0x8014D828 by trait 34): down longer than the threshold:
//   mode 7 on the roll, else 2; otherwise list 0x8014D7D4 on the roll, else 0x8014D7E0.
// No Mercy: ai_decide_in_ring_main (0x800F75A8).
void ai_decide_in_ring_main() {
    AiBlock *block = g_ai_cur_block;
    if (block->sit_opp == 14 && (g_ai_self->meter_flags & meter_flags::Special)) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    Wrestler *self = g_ai_self;
    if (mem_s8(A_AI_FINISH_PLAN + self->slot) != 0) {  // a per-slot byte (u8 x 4), indexed by the slot
        block = g_ai_cur_block;
        u16 plan = block->target_bits;
        if (plan & target_bits::InCorner) {
            Wrestler *o = g_ai_opp;
            if (!(o->frame_flags & frame_flags::HeldUpsideDown) &&
                (!(plan & target_bits::NeedsFinisherMode) || (self->meter_flags & meter_flags::FinisherMode))) {
                if (plan & 0x400) {
                    ai_set_mode(ai_mode::RunThenMove);
                    return;
                }
                if (plan & target_bits::Grapple) {
                    f64 dist = (f64)block->dist_p;
                    if (170.0 < dist) {
                        ai_set_mode(ai_mode::Run);
                        return;
                    }
                    if (160.0 < dist) {
                        ai_set_mode(ai_mode::WalkToDownedOpponent);
                        return;
                    }
                    s32 opp_face_down = o->pose_flags & pose_flags::FaceDown;
                    if ((plan & target_bits::FromBehind) ? opp_face_down == 0 : opp_face_down != 0) {
                        ai_set_mode(ai_mode::CornerSetUp);
                        return;
                    }
                    if (plan & target_bits::StrongGrapple)
                        ai_set_mode(ai_mode::GrappleApproach);
                    else
                        ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
            }
        } else if (!(plan & target_bits::NeedsFinisherMode) || (self->meter_flags & meter_flags::FinisherMode)) {
            f64 dist = (f64)block->dist_p;
            if (170.0 < dist) {
                ai_set_mode(ai_mode::Run);
                return;
            }
            if (160.0 < dist)
                ai_set_mode(ai_mode::WalkToDownedOpponent);
            else
                ai_set_mode(ai_mode::PickUpDownedOpponent);
            return;
        }
    }
    // L801031D8
    if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3) {
        block = g_ai_cur_block;
        f64 dist = (f64)block->dist_p;
        if (170.0 < dist) {
            if ((u8)chance_check(block->skill))
                ai_pick_mode_weighted(0x8014D7EC);
            else
                ai_set_mode(ai_mode::HeadForOpponent);
            return;
        }
        if (dist < 160.0)
            ai_pick_mode_weighted(0x8014D7D4);
        else
            ai_set_mode(ai_mode::HeadForOpponent);
        return;
    }
    block = g_ai_cur_block;
    if (block->sit_opp == 25) {
        // 0x8016F0B2: trait +37 (s8); 0x8014D81C: s16 per-mille by it
        if ((u8)chance_check(mem_s16(0x8014D81C + 2 * (s32)mem_s8(A_AI_TRAIT_37))))
            ai_set_mode(ai_mode::HeadForOpponent);
        else
            ai_pick_mode_weighted(0x8014D7EC);
        return;
    }
    self = g_ai_self;
    if ((self->meter_flags & meter_flags::FinisherMode) && !(g_ai_opp->frame_flags & frame_flags::HeldUpsideDown)) {
        f64 dist = (f64)block->dist_p;
        if (170.0 < dist) {
            ai_set_mode(ai_mode::Run);
            return;
        }
        if (160.0 < dist) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x600) && (u8)chance_check(300)) {
            ai_set_mode(ai_mode::PickUpDownedOpponent);
            return;
        }
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
            ai_pick_mode_weighted(0x8014D7D4);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    block = g_ai_cur_block;
    if (!(block->opp_down < 91) && block->opp_health < 40) {
        // A_AI_TRAIT_39 (s8); 0x8014D834: s16 per-mille by it
        if ((u8)chance_check(mem_s16(0x8014D834 + 2 * (s32)mem_s8(A_AI_TRAIT_39)))) {
            ai_set_mode(ai_mode::Taunt);
            return;
        }
        block = g_ai_cur_block;
    }
    if (160.0 < (f64)block->dist_p) {
        if ((u8)chance_check(block->skill))
            ai_pick_mode_weighted(0x8014D7EC);
        else
            ai_pick_mode_weighted(0x8014D7F8);
        return;
    }
    if (g_ai_opp->frame_flags & frame_flags::HeldUpsideDown) {
        // 0x8014D810: s16 down-time threshold by trait +37 (0x8016F0B2)
        if (mem_s16(0x8014D810 + 2 * (s32)mem_s8(A_AI_TRAIT_37)) < block->opp_down)
            ai_set_mode(ai_mode::StrikeThenFollowUp);
        else
            ai_pick_mode_weighted(0x8014D7D4);
        return;
    }
    s32 chance = 1000;
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot))
        chance = mem_u16(0x8014D828 + 2 * (s32)mem_s8(A_AI_TRAIT_34));  // u16 by trait +34 (0x801671D8)
    block = g_ai_cur_block;
    if (mem_s16(0x8014D810 + 2 * (s32)mem_s8(A_AI_TRAIT_37)) < block->opp_down) {
        if ((u8)chance_check((s16)chance))
            ai_set_mode(ai_mode::StrikeThenFollowUp);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    if ((u8)chance_check((s16)chance))
        ai_pick_mode_weighted(0x8014D7D4);
    else
        ai_pick_mode_weighted(0x8014D7E0);
}

// N64 0x80103568: the AI's decision against an opponent being carried (situation 30, state 0x8D). Mode 58 when:
// - the opponent is in the ring (place_action_flags 0x08) and the CPU's attrs +0x34 has 0x100000, or
// - the opponent is on the floor (place_action_flags 0x20), the CPU's attrs +0x34 has 0x200000 and it is not a match
//   with match type 0x400 and rules 0x404.
// Returns 1 when it set the mode, else 0.
// No Mercy: ai_decide_vs_carried (0x800F7AAC).
s8 ai_decide_vs_carried() {
    if ((g_ai_opp->place_action_flags & place_action_flags::InRing) && (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x100000)) {
        ai_set_mode(ai_mode::RunToCornerAndClimbAlternate);
        return 1;
    }
    if (!(g_ai_opp->place_action_flags & place_action_flags::OnFloor))
        return 0;
    if ((g_match_type & match_type::Elimination) && (g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)))
        return 0;
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200000))
        return 0;
    ai_set_mode(ai_mode::RunToCornerAndClimbAlternate);
    return 1;
}

// N64 0x80103B50: an AI decider for a far opponent (called from ai_decide_floor). After a skill roll, with the
// opponent in another zone and beyond 200 (or in the same zone and beyond 250) it tries in turn:
// - Only without own weapon_flags 0x01: mode 95 on a chance (0x8014D874 by trait 38, scaled by the f32 at
//   0x8014D8A0 by attrs +0x06), then mode 30 on the trait-39 chance (0x8014D88C).
// - Mode 25 on the trait-38 chance (0x8014D880).
// - Mode 32 on the trait-38 chance (0x8014D894).
// - Else list 0x8014D860.
// In the same zone the first three chances are halved. Returns 1 when it set a mode, else 0.
// No Mercy: ai_decide_floor_b (0x800F812C).
s32 ai_decide_floor_b() {
    if (!(u8)chance_check(g_ai_cur_block->skill))
        return 0;
    AiBlock *block = g_ai_cur_block;
    if (block->zone_self != block->zone_opp) {
        if (!(200.0 < (f64)block->dist_p))
            return 0;
        Wrestler *self = g_ai_self;
        if (!(self->weapon_flags & weapon_flags::HoldingWeapon)) {
            s8 size = mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck));
            // 0x8014D874: s16 by trait 38; 0x8014D8A0: f32 factor by attrs +0x06 (s8)
            f32 scaled = (f32)mem_s16(0x8014D874 + 2 * (s32)mem_s8(A_AI_TRAIT_38)) * mem_f32(0x8014D8A0 + 4 * (s32)size);
            if ((u8)chance_check((s16)(s32)scaled)) {
                ai_set_mode(ai_mode::FetchCrowdWeapon);
                return 1;
            }
            if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)) {
                if ((u8)chance_check(mem_s16(0x8014D88C + 2 * (s32)mem_s8(A_AI_TRAIT_39)))) {
                    ai_set_mode(ai_mode::TauntUnlessMeterMode);
                    return 1;
                }
            }
        }
        if ((u8)chance_check(mem_s16(0x8014D880 + 2 * (s32)mem_s8(A_AI_TRAIT_38)))) {
            ai_set_mode(ai_mode::HeadForRing);
            return 1;
        }
        if ((u8)chance_check(mem_s16(0x8014D894 + 2 * (s32)mem_s8(A_AI_TRAIT_38)))) {
            ai_set_mode(ai_mode::Run);
            return 1;
        }
        ai_pick_mode_weighted(0x8014D860);
        return 1;
    }
    if (!(250.0 < (f64)block->dist_p))
        return 0;
    Wrestler *self = g_ai_self;
    if (!(self->weapon_flags & weapon_flags::HoldingWeapon)) {
        s8 size = mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck));
        f32 scaled = (f32)mem_s16(0x8014D874 + 2 * (s32)mem_s8(A_AI_TRAIT_38)) * mem_f32(0x8014D8A0 + 4 * (s32)size);
        s16 chance = (s16)(s32)scaled;
        if ((u8)chance_check(chance / 2)) {
            ai_set_mode(ai_mode::FetchCrowdWeapon);
            return 1;
        }
        if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)) {
            s16 taunt_chance = (s16)mem_u16(0x8014D88C + 2 * (s32)mem_s8(A_AI_TRAIT_39));
            if ((u8)chance_check(taunt_chance / 2)) {
                ai_set_mode(ai_mode::TauntUnlessMeterMode);
                return 1;
            }
        }
    }
    s16 ring_chance = (s16)mem_u16(0x8014D880 + 2 * (s32)mem_s8(A_AI_TRAIT_38));
    if ((u8)chance_check(ring_chance / 2)) {
        ai_set_mode(ai_mode::HeadForRing);
        return 1;
    }
    if ((u8)chance_check(mem_s16(0x8014D894 + 2 * (s32)mem_s8(A_AI_TRAIT_38)))) {  // not halved
        ai_set_mode(ai_mode::Run);
        return 1;
    }
    ai_pick_mode_weighted(0x8014D860);
    return 1;
}

// N64 0x80103E5C: whether a ring side is in walking reach.
// - The side behind the CPU, not the opponent's (dir8_to from the CPU's point to the opponent's, halved, xor 2) and its
//   distance (ai_side_distance).
// - 1 when the distance is beyond 7 walking steps + 60 and under 250; then, given a record (s16 side at +0,
//   s8 frames at +2), fills it with the side and (distance - 60) / walk speed.
// - Else 0.
// No Mercy: ai_side_target (0x800F847C).
s32 ai_side_target(u32 out_addr) {
    f32 speed = walk_speed(g_ai_self, nullptr, 2);
    f32 reach = (f32)((f64)(speed * 7.0f) + 60.0);
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
    s16 angle = (s16)dir8_to(&self_point, &opp_point);
    s8 side = (s8)((angle / 2) ^ 2);
    f32 dist = ai_side_distance(side, A_AI_SELF_POINT);
    if (!(reach < dist))
        return 0;
    if (!((f64)dist < 250.0))
        return 0;
    if (out_addr == 0)
        return 1;
    f64 frames = ((f64)dist - 60.0) / (f64)speed;
    mem_w16(out_addr, (u16)(s16)side);
    mem_w8(out_addr + 2, (u8)(s32)frames);
    return 1;
}

// N64 0x801059F0: whether a third wrestler is busy with the CPU's opponent: 1 when a record other than the
// CPU and its opponent (with +0x02 not -1) has the same opponent as the CPU and is in state 10, 108-109,
// 124-130 or 132-134; else 0.
// No Mercy: ai_third_party_active (0x800F9C9C).
s32 ai_third_party_active() {
    Wrestler *self = g_ai_self;
    Wrestler *o = g_ai_opp;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // +0x02: -1 for a record not in the match
            continue;
        if (self->slot == other->slot)
            continue;
        if (o->slot == other->slot)
            continue;
        if (self->opponent != other->opponent)
            continue;
        s16 other_state = other->state;
        if (other_state >= state::RunningFlyingMove) {
            if (other_state < state::TurnbuckleDiveMove279 && other_state >= state::TurnbuckleDiveMoves256And257)
                return 1;
            continue;
        }
        if (other_state >= state::RunningMoveOffTheSide)
            return 1;
        if (other_state == state::TurnbucklePerch)
            return 1;
        if (other_state < state::TurnbucklePerch || other_state >= state::HitWhileDown)
            continue;
        if (other_state >= state::BareHandedGroundAttack)
            return 1;
    }
    return 0;
}

// N64 0x80105C0C: a ground-move plan check: both in the ring (where 0x10), the opponent's situation 8, down
// for 21+ and the CPU's attrs +0x34 with 0x2000: mode 83 and 1; else 0.
s32 ai_try_ground_move_269() {
    AiBlock *block = g_ai_cur_block;
    if (!(block->flags & ai_flags::BothInRing))
        return 0;
    if (block->sit_opp != 8)
        return 0;
    if (block->opp_down < 21)
        return 0;
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x2000))
        return 0;
    ai_set_mode(ai_mode::RopesAerialAtDownedOpponent);
    return 1;
}

// N64 0x80105C84: as ai_try_ground_move_269 with down 46+, attrs +0x34 0x4000 and mode 84.
s32 ai_try_ground_move_270() {
    AiBlock *block = g_ai_cur_block;
    if (!(block->flags & ai_flags::BothInRing))
        return 0;
    if (block->sit_opp != 8)
        return 0;
    if (block->opp_down < 46)
        return 0;
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x4000))
        return 0;
    ai_set_mode(ai_mode::GoToCorner);
    return 1;
}

// N64 0x80105CFC: as ai_try_ground_move_269 with down 16+, attrs +0x34 0x40000 and mode 59.
s32 ai_try_ground_move_274() {
    AiBlock *block = g_ai_cur_block;
    if (!(block->flags & ai_flags::BothInRing))
        return 0;
    if (block->sit_opp != 8)
        return 0;
    if (block->opp_down < 16)
        return 0;
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x40000))
        return 0;
    ai_set_mode(ai_mode::ApronToRingMove);
    return 1;
}

// N64 0x80107338: builds a slot's list of usable moves from `n` 8-byte pairs {u32 attrs mask, s16 move}: a
// pair with mask 0, or whose mask meets the wrestler's attrs +0x34, adds a 4-byte entry {u16 move, u8 flag}
// to `out`, the flag being bit 0x8000 of the slot's move-table word (0x8009FDDC + move * 32, 0x4480 bytes a
// slot). Returns the count (s8); with none, the first entry's move is -1.
// No Mercy: ai_list_build (0x800FB184).
s32 ai_list_build(s32 slot, s32 n, u32 out, u32 pairs) {
    s8 wrestler_slot = (s8)slot;
    s8 count = 0;
    for (s8 i = 0; i < (s8)n; i++) {
        u32 pair = pairs + 8 * (s32)i;
        u32 mask = mem_u32(pair);
        if (mask != 0) {
            if ((u32)wrestler_slot >= 4)  // the original does not check
                WM_UNDECOMPILED("g_wrestlers[slot] with an unchecked slot");
            if (!(mem_u32(g_wrestlers[wrestler_slot].attrs + offsetof(WrestlerAttrs, has_move_a)) & mask))
                continue;
        }
        u32 entry = out + 4 * (s32)count;
        mem_w16(entry, mem_u16(pair + 4));
        s16 move = mem_s16(pair + 4);
        // 0x8009FDDC: a word per move (32-byte entries), 0x4480 bytes per slot
        mem_w8(entry + 2,
               (mem_u32(A_MOVESET_FLAGS + 32 * (s32)move + 0x4480 * (s32)wrestler_slot) & 0x8000) ? 1 : 0);
        count++;
    }
    if (count == 0)
        mem_w16(out, 0xFFFF);
    return count;
}

// N64 0x80107474: as ai_list_build, but a pair is taken when the slot's move-table word for its move has
// bit 0x200 (the mask word is not read).
s32 ai_list_build_moveset(s32 slot, s32 n, u32 out, u32 pairs) {
    s8 wrestler_slot = (s8)slot;
    s8 count = 0;
    for (s8 i = 0; i < (s8)n; i++) {
        u32 pair = pairs + 8 * (s32)i;
        s16 move = mem_s16(pair + 4);
        if (!(mem_u32(A_MOVESET_FLAGS + 32 * (s32)move + 0x4480 * (s32)wrestler_slot) & 0x200))
            continue;
        u32 entry = out + 4 * (s32)count;
        mem_w16(entry, (u16)move);
        s16 move_reread = mem_s16(pair + 4);
        mem_w8(entry + 2,
               (mem_u32(A_MOVESET_FLAGS + 32 * (s32)move_reread + 0x4480 * (s32)wrestler_slot) & 0x8000) ? 1 : 0);
        count++;
    }
    if (count == 0)
        mem_w16(out, 0xFFFF);
    return count;
}

// N64 0x8010AB48: sets the CPU AI's mode as ai_set_mode does (mode, step 0, sub-step 0, the opponent's state
// noted, where bits 0x03 cleared), then sets bit 0x01 of its own update_flags.
// No Mercy: ai_set_mode_now (0x800FCF44).
void ai_set_mode_now(s16 mode) {
    AiBlock *block = g_ai_cur_block;
    block->mode = mode;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)(u16)g_ai_opp->state;  // lhu, sh
    block->flags = (u16)(block->flags & 0xFFFC);
    g_ai_self->update_flags = (u16)(g_ai_self->update_flags | update_flags::RunAgain);
}

// N64 0x8010AB90: sets the CPU AI's mode as ai_set_mode does, but only when it is not already that mode.
// No Mercy: ai_set_mode_if_new (0x800FCF74).
void ai_set_mode_if_new(s16 mode) {
    AiBlock *block = g_ai_cur_block;
    if (block->mode == mode)
        return;
    block->mode = mode;
    block->step = 0;
    block->sub_step = 0;
    block->flags = (u16)(block->flags & 0xFFFC);
    block->opp_state = (s16)(u16)g_ai_opp->state;  // lhu, sh
}

// N64 0x8010B208: a weighted pick from a table in RDRAM of {s16 threshold, s16 value} pairs ended by a
// threshold of -1: draws rand_pool_next and returns the value of the first entry whose threshold is not
// below the roll; 0 when the roll passes every entry.
// No Mercy: ai_pick_dpad (0x800FD7C0).
s16 ai_pick_dpad(u32 table) {
    s16 roll = (s16)rand_pool_next();
    while (mem_s16(table) != -1) {
        if (!(mem_s16(table) < roll))
            return mem_s16(table + 2);
        table += 4;
    }
    return 0;
}

// N64 0x8010B280: the decision for a ringside ally (role_flags 0x01) or a run-in wrestler (0x02) that is not fresh,
// from ai_choose_mode.
// - Only while standing (state 1).
// - With role_flags 0x01 and its opponent byte not its partner byte: farther than 200 from the opponent it
//   switches its opponent (+0x41B) to the partner byte (+0x41D) and stops. Otherwise, with the A_AI_PARTNER
//   record in state 27 or meter_flags 0x20, or the A_AI_PARTNER_OPP record with meter_flags 0x20:
//   ai_stick_taunt, stop.
// - Then, outside the ring (place_action_flags 0x20): at z 528 or more, mode 63; else slot 2 goes to mode 64 when its
//   zone is below 2, any other slot when its zone is 2 or more.
// No Mercy: ai_decide_ring_simple (0x800FD828).
void ai_decide_ring_simple() {
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing)
        return;
    if (self->role_flags & role_flags::RingsideAlly) {
        s8 partner_slot = self->partner;  // lb +0x41D
        if (self->opponent != partner_slot && (f64)g_ai_cur_block->dist > 200.0) {
            self->opponent = partner_slot;  // sb +0x41B
            return;
        }
        // A_AI_PARTNER / A_AI_PARTNER_OPP: N64 pointers to wrestler records (no host mirrors yet).
        const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
        const Wrestler *partner_opp = &g_wrestlers[(mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 1172u];
        if (partner->state == state::Taunt || (partner->meter_flags & meter_flags::HitFlash) ||
            (partner_opp->meter_flags & meter_flags::HitFlash)) {
            ai_stick_taunt();
            return;
        }
    }
    self = g_ai_self;
    if (!(self->place_action_flags & place_action_flags::OnFloor))
        return;
    // A_AI_SELF_POINT + 8: the CPU's own z, copied from point_120 by ai_update (RDRAM).
    if (528.0 <= (f64)mem_f32(A_AI_SELF_POINT + 8)) {
        ai_set_mode(ai_mode::WalkDownTheRing);  // inlined in the asm: mode, step, sub-step, opp_state, where &= 0xFFFC
        return;
    }
    if (self->slot == 2) {
        if (!(g_ai_cur_block->zone_self < 2))
            return;
    } else {
        if (g_ai_cur_block->zone_self < 2)
            return;
    }
    ai_set_mode(ai_mode::WalkToTeamCorner);  // inlined in the asm
}

// N64 0x8010B610: AI mode 2, a grapple attempt: first a check for something better to do against a dazed or
// cornered opponent (modes 94 / 88, which return to this mode through the return mode at +0x68), then A,
// then, once it stands again after the attempt, mode 1 (at its step 1).
// - Step 0, opponent situation 9 (dazed):
//   - with where-class 0x1010 and finisher mode (meter_flags 0x04), facing the opponent's back (within 1024 of
//     its facing) and the move set's bits at attrs +0x38 (0x0C == 4 with meter_flags 0x08, else 0x03 == 1):
//     mode 94; facing its front: step 1;
//   - else with where-class 0x80: facing its back mode 0, else step 1.
// - Step 0, opponent situation 14 (corner slump / held upside down):
//   - in finisher mode: attrs +0x38 & 0x600 == 0x200 (opponent pose_flags 0x01) or 0x400: mode 88;
//   - out of it: without the slot's weak-opponent byte (0x8016EEE8) and a 15% roll: mode 88.
// - Step 0, anything else: step 1.
// - Step 1: the return mode (+0x68) cleared, hold A, step 2.
// - Step 2: its own state 0x33 or 1: mode 1, step 1; 0x53 (the grapple attempt): hold A; else mode 0.
// No Mercy: ai_mode_2_grapple_approach (0x800FDA7C).
void ai_mode_2_grapple_approach() {
    // Entering a mode, as the original writes it each time: mode, step 0, sub-step 0, the opponent's state,
    // where-class bits 0x03 cleared.
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    // Entering a mode that returns here: as set_mode, with this mode kept at +0x68 (the return mode).
    auto push_mode = [](s16 mode) {
        AiBlock *block = g_ai_cur_block;
        u16 prev_mode = (u16)block->mode;
        block->mode = mode;
        block->step = 0;
        block->sub_step = 0;
        *(u16 *)&block->return_mode = prev_mode;  // +0x68: the return mode
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    // Whether the CPU is behind the opponent: its angle to the opponent within 1024 of the opponent's facing.
    auto behind_opponent = []() -> bool {
        Wrestler *o = g_ai_opp;
        f32 rel[4];  // sp+16: dx, distance, dz, then the angle as an s32
        vec_xz_offset(&g_ai_self->point_120, &o->point_120, rel);
        s32 angle;
        std::memcpy(&angle, &rel[3], 4);  // lw sp+28
        return abs_i(angle_diff(angle, o->facing)) < 1024;  // angle_diff
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        *(u16 *)&block->return_mode = 0;  // +0x68: the return mode
        block->held = btn::A;  // 0x8000
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::SettleAfterAnimation || own_state == state::Standing) {  // 0x33, 1 stand
            set_mode(ai_mode::EngageNearbyOpponent);  // ai_mode_1_engage
            g_ai_cur_block->step = 1;  // stored between sub_step and opp_state in the original
            return;
        }
        if (own_state == state::GrappleAttempt) {  // 0x53 grapple attempt
            block->held = btn::A;  // 0x8000
            return;
        }
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (step != 0)
        return;
    if (block->sit_opp == 9) {  // dazed
        if ((block->flags & (ai_flags::BothInRing | ai_flags::BothOnFloor)) && (g_ai_self->meter_flags & meter_flags::FinisherMode)) {  // finisher mode
            if (!behind_opponent()) {
                g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
                return;
            }
            Wrestler *self = g_ai_self;
            if (self->meter_flags & meter_flags::FinisherTauntBoost) {
                if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC) == 4) {
                    push_mode(ai_mode::SpinDazedOpponent);  // ai_mode_94_spin_dazed_opponent
                    return;
                }
            } else if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x3) == 1) {
                push_mode(ai_mode::SpinDazedOpponent);  // ai_mode_94_spin_dazed_opponent
                return;
            }
        }
        if (g_ai_cur_block->flags & ai_flags::ApronVsRing) {
            if (behind_opponent())
                set_mode(ai_mode::Think);  // think
            else
                g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
    }
    block = g_ai_cur_block;
    if (block->sit_opp != 14) {  // not corner slump / held upside down
        block->step = (u16)(block->step + 1);
        return;
    }
    Wrestler *self = g_ai_self;
    if (self->meter_flags & meter_flags::FinisherMode) {  // finisher mode
        u32 wanted_bits = (g_ai_opp->pose_flags & pose_flags::FaceDown) ? 512 : 1024;
        if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x600) != wanted_bits) {
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        push_mode(ai_mode::CornerSetUp);  // ai_mode_88_corner_set_up
        return;
    }
    // the slot's weak-opponent byte (No Mercy 0x8016B718); slot not checked by the original
    if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0 || !(u8)chance_check(150)) {
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    push_mode(ai_mode::CornerSetUp);  // ai_mode_88_corner_set_up
}

// N64 0x8010C190: AI modes 5 and 6, against a lying opponent (situation 8): walk toward it while the
// distance (+0x44) is above body_dist (+0x60), then press L once and go back to mode 0.
// - Step 0: the return mode (+0x68) cleared; opponent not lying: mode 0. Farther than body_dist: hold the
//   d-pad toward the opponent (dir8_to's dir8 through the table at 0x8014E670); else step 1.
// - Step 1: hold L, step 2.
// - Step 2: mode 0.
// No Mercy: ai_mode_8_go_pin (0x800FEB14).
void ai_mode_5_go_pin() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        block->held = btn::L;  // 32
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 2) {
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (step != 0)
        return;
    *(u16 *)&block->return_mode = 0;  // +0x68: the return mode
    if (block->sit_opp != 8) {  // lying
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (block->body_dist < block->dist) {
        // dir8_to on host copies of the RDRAM points (A_AI_SELF_POINT, A_AI_OPP_POINT)
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 dir = (s16)dir8_to(&self_point, &opp_point);
        g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir);  // d-pad bits by dir8
        return;
    }
    block->step = (u16)(block->step + 1);
}

// N64 0x8010CDD4: picks an entry from one of two RDRAM tables of {s16 move, s16 result} (kind 0:
// 0x8014DBE4, kind 1: 0x8014DC00), returning the result.
// - With meter_flags 0x04: with the slot's byte at 0x8016EEE8 set, 12 when its 0x8016ECCA value is 102; without
//   it, 12 when its attrs record's word +0x38 has bit 0x10.
// - The count: 7 entries when the CPU's distance to the ring side behind it, away from the opponent (230 minus /
//   plus its perceived x or z), is under 210, else 3.
// - With the 0x8016EEE8 byte set: the first of those entries whose move is the slot's 0x8016ECCA value.
// - In a match type and rules with bit 0x400, an 85% roll with 7 entries: a 50% roll, 101 or 102.
// - A 40% roll: the first entry whose move record (0x8009FDDC + 0x4480 x slot + 32 x move) has 0x8000.
// - Otherwise a random entry of the count.
// No Mercy: ai_meet_runner_mode (0x800FFE6C).
s16 ai_meet_runner_mode(s32 kind) {
    Wrestler *self = g_ai_self;
    if (self->meter_flags & meter_flags::FinisherMode) {
        s8 slot = self->slot;
        if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)slot) != 0) {  // the weak-opponent byte (No Mercy 0x8016B718)
            // the slot's planned finisher move (0x8016ECCA)
            if (mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)slot) == 102)
                return 12;
        } else if (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x10) {
            return 12;
        }
    }
    // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
    s32 side = ((s32)(s16)dir8_to(&self_point, &opp_point) / 2) ^ 2;
    // the original leaves f20 unset for a side outside 0-3; dir8_to returns 0-7 (& 7), so it cannot happen
    f32 room = 0.0f;
    switch (side) {
    case 0: room = (f32)(230.0 - (f64)self_point.z); break;
    case 1: room = (f32)(230.0 - (f64)self_point.x); break;
    case 2: room = (f32)((f64)self_point.z + 230.0); break;
    case 3: room = (f32)((f64)self_point.x + 230.0); break;
    }
    s32 count = ((f64)room < 210.0) ? 7 : 3;
    s8 kind_byte = (s8)kind;
    // the original leaves s1 (the table) unset for a kind other than 0 / 1; its one caller
    // (ai_mode_9_after_whip, 0x8010CD88) passes only 0 or 1
    u32 table = 0;
    if (kind_byte == 0)
        table = 0x8014DBE4;
    if (kind_byte == 1)
        table = 0x8014DC00;
    s8 slot = g_ai_self->slot;
    if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)slot) != 0 && count != 0) {
        s16 plan = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)slot);  // the planned finisher move
        for (s8 i = 0; i < count; i++) {
            u32 entry = table + 4u * (u32)(s32)i;
            if (plan == mem_s16(entry))
                return mem_s16(entry + 2);
        }
    }
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop) && (s8)chance_check(850) != 0 &&
        count == 7) {
        if ((s8)chance_check(500) != 0)
            return 101;
        return 102;
    }
    if ((s8)chance_check(400) != 0 && count != 0) {
        s8 own_slot = g_ai_self->slot;
        u32 moves = A_MOVESET_FLAGS + 0x4480u * (u32)(s32)own_slot;  // ? the slot's move records, 32 bytes a move
        for (s8 i = 0; i < count; i++) {
            u32 entry = table + 4u * (u32)(s32)i;
            if (mem_u32(moves + 32u * (u32)(s32)mem_s16(entry)) & 0x8000)
                return mem_s16(entry + 2);
        }
    }
    s32 roll = (s16)rand_pool_next();
    u32 entry = table + 4u * (u32)WM_REM(roll, count);
    return mem_s16(entry + 2);
}

// N64 0x8010D3C8: AI mode 13, against a lying opponent (situation 8): walk toward it while farther than
// body_dist, then press R and keep holding it through the first steps of its own state 0x3B.
// - Step 0: opponent not lying: mode 0. Farther than body_dist: hold the d-pad toward the opponent
//   (0x8014E670 by dir8_to's dir8); else step 1.
// - Step 1: hold R, step 2.
// - Step 2: in state 0x3B hold R while its step is below 4; any other state mode 0.
// No Mercy: ai_mode_19_pick_up (0x80100398).
void ai_mode_13_pick_up() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        block->held = btn::R;  // 16
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 2) {
        Wrestler *self = g_ai_self;
        if (self->state != state::PickUpDownedOpponentAttacker) {  // 0x3B
            set_mode(ai_mode::Think);  // think
            return;
        }
        if (self->state_step < 4)
            block->held = btn::R;  // 16
        return;
    }
    if (step != 0)
        return;
    if (block->sit_opp != 8) {  // lying
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (block->body_dist < block->dist) {
        // dir8_to on host copies of the RDRAM points (A_AI_SELF_POINT, A_AI_OPP_POINT)
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 dir = (s16)dir8_to(&self_point, &opp_point);
        g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir);  // d-pad bits by dir8
        return;
    }
    block->step = (u16)(step + 1);
}

// N64 0x8010D4F4: AI mode 86: press R, wait while its own state is 0x3B, then back to the return mode (+0x68).
// - Step 0: hold R, step 1.
// - Step 1: in state 0x3B step 2; else the return mode cleared and mode 0.
// - Step 2: while in state 0x3B nothing; then the return mode (+0x68) entered.
// No Mercy: ai_mode_20_pickup (0x80100478).
void ai_mode_86_pickup() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        if (g_ai_self->state == state::PickUpDownedOpponentAttacker) {  // 0x3B
            block->step = (u16)(step + 1);
            return;
        }
        *(u16 *)&block->return_mode = 0;  // +0x68: the return mode
        block->mode = ai_mode::Think;  // think
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::PickUpDownedOpponentAttacker)  // 0x3B
            return;
        block->step = 0;
        block->sub_step = 0;
        block->mode = (s16)*(u16 *)&block->return_mode;  // +0x68: the return mode
        block->flags = (u16)(block->flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    if (step != 0)
        return;
    block->held = btn::R;  // 16
    block->step = (u16)(block->step + 1);
}

// N64 0x8010D7B0: AI mode 15, against a lying opponent (situation 8): press B, wait while its own state is
// 0x28 or 0x6C, then back to the return mode (+0x68).
// - Step 0: opponent lying: hold B, step 1; else the return mode cleared and mode 0.
// - Step 1: in state 0x28 / 0x6C step 2; else the return mode cleared and mode 0.
// - Step 2: while in state 0x28 / 0x6C nothing; then the return mode (+0x68) entered.
// No Mercy: ai_mode_22_strike (0x80100624).
void ai_mode_15_strike() {
    // Mode 0 with the return mode (+0x68) cleared.
    auto to_think = []() {
        AiBlock *block = g_ai_cur_block;
        *(u16 *)&block->return_mode = 0;  // +0x68: the return mode
        block->mode = ai_mode::Think;  // think
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::WeaponGroundAttack || own_state == state::BareHandedGroundAttack) {  // 0x28, 0x6C
            block->step = (u16)(step + 1);
            return;
        }
        to_think();
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::WeaponGroundAttack || own_state == state::BareHandedGroundAttack)  // 0x28, 0x6C
            return;
        block->step = 0;
        block->sub_step = 0;
        block->mode = (s16)*(u16 *)&block->return_mode;  // +0x68: the return mode
        block->flags = (u16)(block->flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    if (step != 0)
        return;
    if (block->sit_opp != 8) {  // lying
        to_think();
        return;
    }
    block->held = btn::B;  // 0x4000
    block->step = (u16)(block->step + 1);
}

// N64 0x8010D8C8: AI mode 16, a ground grapple: step 0 hands over to mode 13 when ai_ground_move_needs_pickup
// says so, else step 1 holds A while standing (A+B against an opponent under 10 spirit with meter_flags 0x04)
// until the CPU is in state 0x49 / 0x4B; step 2 presses R in those states when out of the ring (place_action_flags
// 0x20) with count-outs on (no rule 0x100) and under 3 counts left. Any other state: mode 0.
// - Step 0: ai_ground_move_needs_pickup: mode 13, else step 1.
// - Step 1: state 0x49 / 0x4B: step 2; standing (1): held A or A+B; anything else: mode 0.
// - Step 2: state 0x49 / 0x4B: R when outside with count-outs; anything else: mode 0.
// No Mercy: ai_mode_23_grapple (0x801006E0).
void ai_mode_16_grapple() {
    // Entering a mode, as the original writes it each time: mode, step 0, sub-step 0, the opponent's state,
    // where-class bits 0x03 cleared.
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::GroundGrappleAttacker || own_state == state::GroundHoldAttacker) {  // 0x49 ground grapple approach, 0x4B hold
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        if (own_state == state::Standing) {  // stand
            if (block->opp_spirit < 10 && (g_ai_self->meter_flags & meter_flags::FinisherMode))
                block->held = btn::A | btn::B;  // 0xC000
            else
                g_ai_cur_block->held = btn::A;  // 0x8000
            return;
        }
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (step == 0) {
        if ((u8)ai_ground_move_needs_pickup()) {
            set_mode(ai_mode::WalkToDownedOpponentAndPickUp);  // ai_mode_13_pick_up
            return;
        }
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::GroundGrappleAttacker || own_state == state::GroundHoldAttacker) {  // 0x49 ground grapple approach, 0x4B hold
            // Outside the ring, count-outs on: 0x8016ECC0 is the count-out counts left (s8).
            if ((g_ai_self->place_action_flags & place_action_flags::OnFloor) && !(g_match_rules & match_rules::FallsCountAnywhere) &&
                mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 3)
                block->pressed = btn::R;  // 16
        } else {
            set_mode(ai_mode::Think);  // think
        }
    }
}

// N64 0x8010DAB8: whether the CPU's ground move at a lying opponent starts from a pick-up (mode 16 then goes to 13).
// - With the opponent's place_action_flags 0x200 set, picks a move from the s16 table at 0x8014DC1C by whether the CPU
//   faces the opponent's facing within 1024, the opponent's pose_flags 0x01 and place_action_flags 0x400.
// - Returns 1 when the slot's move record has bit 0x200, else whether the move's animation maps to 2507 in
//   the table at 0x80168440.
// - 0 without place_action_flags 0x200.
// No Mercy: ai_ground_move_needs_pickup (0x80100850).
s32 ai_ground_move_needs_pickup() {
    Wrestler *o = g_ai_opp;
    if (!(o->place_action_flags & place_action_flags::Down))
        return 0;
    s32 near = abs_i(angle_diff(g_ai_cur_block->angle, o->facing)) < 1024;
    o = g_ai_opp;
    u32 table_index;
    if (o->pose_flags & pose_flags::FaceDown) {
        if (near)
            table_index = ((o->place_action_flags & place_action_flags::Sitting) ? 7u : 0u) | 3u;
        else
            table_index = ((o->place_action_flags & place_action_flags::Sitting) ? 5u : 0u) | 1u;
    } else {
        if (near)
            table_index = (u32)(o->place_action_flags >> 8) & 4u;
        else
            table_index = ((o->place_action_flags & place_action_flags::Sitting) ? 6u : 0u) | 2u;
    }
    s16 move = mem_s16(0x8014DC1C + 2u * table_index);
    s8 slot = g_ai_self->slot;
    // ? the slot's move records at 0x8009FDDC (0x4480 bytes a slot, 32 a move)
    if (mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)slot + 32u * (u32)(s32)move) & 0x200)
        return 1;
    s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)(s32)slot + 2u * (u32)(s32)move);
    // ? an s16 table at 0x80168440 by animation (No Mercy A_MOVE_ANIM_BASES)
    return (s32)mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 6619 == 0x23A6;
}

// N64 0x8010E6F0: one step of a CPU's press sequence, by its AI block flag bits (+0x64 where, +0x66): queues
// a direction (the tables at 0x8014E630 / 0x8014E640, with bit 0x04) or 0xC000 into pending, or 80 into
// stick_pending, and advances the step; or presses 0x20 and sets step 3; or sets mode 18. Returns 1 when it
// did something, 0 otherwise.
// - Nothing with grapple_flags 0x600, with +0x66 0x08 unless meter_flags 0x04, or without where 0x10.
// - +0x66 0x800: not with grapple_flags 0x180, and only when the opponent's attrs word +0x30 has 0x1000. With
//   +0x66 0x08 (needs meter_flags 0x04), +0x66 0x2000 (needs grapple_flags 0x04) or neither (needs no grapple_flags
//   0x04): the direction from ai_lockup_dir_move.
// - +0x66 0x1000: with grapple_flags 0x100: without +0x66 0x08 mode 18; with it (grapple_flags 0x05 both set) the
//   slot's 0x8016ECCA value: 138 / 128 (grapple_flags 0x80 set / clear) stick 80, 139 / 129 0xC000. Without
//   grapple_flags 0x100 (and none of 0x680 / 0x04): a random entry of 0x8014E640.
// - +0x66 0x08 (grapple_flags 0x105 == 0x05): with +0x66 0x10, without grapple_flags 0x80 the 0x20 press; with it 82
//   (grapple_flags 0x02) / 81 stick 80, 83 0xC000. Without +0x66 0x10 (and no grapple_flags 0x80): 71 (grapple_flags
//   0x02) / 70 stick 80, 72 0xC000.
// - Otherwise (+0x66 0x2000 needs grapple_flags 0x04, else no grapple_flags 0x04): with +0x66 0x10 the 0x20 press
//   unless grapple_flags 0x80 (mode 18); without it mode 18 unless grapple_flags 0x80.
// No Mercy: ai_lockup_special (0x801011E4).
s8 ai_lockup_special() {
    Wrestler *self = g_ai_self;
    if (self->grapple_flags & grapple_flags::AcrossRopes)
        return 0;
    if ((g_ai_cur_block->target_bits & target_bits::NeedsFinisherMode) && !(self->meter_flags & meter_flags::FinisherMode))
        return 0;
    AiBlock *block = g_ai_cur_block;
    if (!(block->flags & ai_flags::BothInRing))
        return 0;
    u16 bits = block->target_bits;
    if (bits & 0x800) {
        self = g_ai_self;
        u32 flags = self->grapple_flags;
        if (flags & (grapple_flags::Rear | grapple_flags::CornerSlumped))
            return 0;
        // the opponent's attrs record (RDRAM), word +0x30
        if (!(mem_u32(g_ai_opp->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
            return 0;
        if (bits & target_bits::NeedsFinisherMode) {
            if (!(self->meter_flags & meter_flags::FinisherMode))
                return 0;
        } else if (bits & target_bits::StrongGrapple) {
            if (!(flags & grapple_flags::Strong))
                return 0;
        } else {
            if (flags & grapple_flags::Strong)
                return 0;
        }
        s8 dir = ai_lockup_dir_move();
        block = g_ai_cur_block;
        u16 press = (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)dir) | btn::CDown);  // ? a u16 table by direction
        u16 step = block->step;
        block->pending = press;
        block->step = (u16)(step + 1);
        return 1;
    }
    if (bits & target_bits::InCorner) {
        self = g_ai_self;
        u32 flags = self->grapple_flags;
        if (flags & grapple_flags::CornerSlumped) {
            if (!(bits & target_bits::NeedsFinisherMode))
                goto set_mode_18;
            if ((flags & (grapple_flags::FinisherMode | grapple_flags::Strong)) != (grapple_flags::FinisherMode | grapple_flags::Strong))
                return 0;
            // the slot's planned finisher move (0x8016ECCA)
            s16 finisher = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot);
            if (flags & grapple_flags::Rear) {
                if (finisher == 138) {
                    block->stick_pending = 80;
                    goto step_up;
                }
                if (finisher != 139)
                    return 0;
                goto press_c000;
            } else {
                if (finisher == 128) {
                    block->stick_pending = 80;
                    goto step_up;
                }
                if (finisher != 129)
                    return 0;
                goto press_c000;
            }
        }
        if (flags & (grapple_flags::Rear | grapple_flags::AcrossRopes))
            return 0;
        if (flags & grapple_flags::Strong)
            return 0;
        s16 roll = (s16)rand_pool_next();
        s16 pick = (s16)(roll % 4);
        block = g_ai_cur_block;
        u16 press = (u16)(mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)pick) | btn::CDown);  // ? a u16 table of four
        u16 step = block->step;
        block->pending = press;
        block->step = (u16)(step + 1);
        return 1;
    }
    if (bits & target_bits::NeedsFinisherMode) {
        self = g_ai_self;
        u32 flags = self->grapple_flags;
        if ((flags & (grapple_flags::CornerSlumped | grapple_flags::Strong | grapple_flags::FinisherMode)) !=
            (grapple_flags::FinisherMode | grapple_flags::Strong))
            return 0;
        if (bits & target_bits::FromBehind) {
            if (!(flags & grapple_flags::Rear))
                goto press_20;
            if (flags & grapple_flags::FinisherTauntBoost) {
                if (mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot) == 82) {
                    block->stick_pending = 80;
                    goto step_up;
                }
            }
            s16 finisher = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)g_ai_self->slot);
            if (finisher == 81)
                goto stick_80;
            if (finisher != 83)
                return 0;
            block = g_ai_cur_block;
            goto press_c000;
        } else {
            if (flags & grapple_flags::Rear)
                return 0;
            if (flags & grapple_flags::FinisherTauntBoost) {
                if (mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)self->slot) == 71) {
                    block->stick_pending = 80;
                    goto step_up;
                }
            }
            s16 finisher = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)g_ai_self->slot);
            if (finisher == 70)
                goto stick_80;
            if (finisher != 72)
                return 0;
            block = g_ai_cur_block;
            goto press_c000;
        }
    }
    if (bits & target_bits::StrongGrapple) {
        if (!(g_ai_self->grapple_flags & grapple_flags::Strong))
            return 0;
    } else {
        if (g_ai_self->grapple_flags & grapple_flags::Strong)
            return 0;
    }
    block = g_ai_cur_block;
    if (block->target_bits & target_bits::FromBehind) {
        if (g_ai_self->grapple_flags & grapple_flags::Rear)
            goto set_mode_18;
        goto press_20;
    }
    if (g_ai_self->grapple_flags & grapple_flags::Rear)
        return 0;
    goto set_mode_18;

stick_80:
    g_ai_cur_block->stick_pending = 80;
step_up:
    block = g_ai_cur_block;
    block->step = (u16)(block->step + 1);
    return 1;
press_c000: {
        u16 step = block->step;
        block->pending = (btn::A | btn::B);
        block->step = (u16)(step + 1);
        return 1;
    }
press_20:
    block->pressed = btn::L;
    block->held = btn::L;
    block->step = 3;
    return 1;
set_mode_18:
    ai_set_mode(ai_mode::LockupPressMove);  // inlined in the asm: mode, step, timer, opp_state, where &= 0xFFFC
    return 1;
}

// N64 0x8010EF1C: the ring side (0-3) to whip the opponent toward from the lock-up.
// - Notes the 8-way directions to up to two other wrestlers present (not itself or its opponent) that share
//   a place_action_flags bit 0xB8 with it.
// - Then takes the three sides listed for its own facing (the s8 x3 table at 0x8014DCD4):
//   - the first when its room is more than the second's and above 0 and no noted wrestler lies that way;
//   - else the second when its room is above 0 and no noted wrestler lies that way (the third's room is not
//     measured: 0 stands for it, or a stale f24 when the third is -1);
//   - else the third, or a random side when the third is -1.
// No Mercy: ai_lockup_dir_move (0x80101BDC).
s8 ai_lockup_dir_move() {
    s8 dirs[2];  // sp+16 / sp+17: the directions to the wrestlers found
    dirs[0] = -1;
    dirs[1] = -1;
    s8 found = 0;
    for (s8 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // No Mercy's roster_id: an empty slot
            continue;
        if (other->slot == g_ai_self->slot)
            continue;
        if (other->slot == g_ai_opp->slot)
            continue;
        if (!((g_ai_self->place_action_flags & other->place_action_flags) & place_action_flags::AnyPlace))
            continue;
        // A_AI_SELF_POINT: the CPU's perceived point (RDRAM), copied to a host temporary.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        f32 rel[4];  // sp+24: dx, distance, dz, then the angle as an s32
        vec_xz_offset(&self_point, &other->point_120, rel);  // the return value is dropped
        s32 angle;
        std::memcpy(&angle, &rel[3], 4);  // lw sp+36
        s32 dir = angle_dir8(angle);
        dirs[found] = (s8)dir;
        found++;
        if (!(found < 2))
            break;
    }
    s8 facing_dir = (s8)angle_dir8(g_ai_self->facing);
    u32 row = 0x8014DCD4 + 3u * (u32)(s32)facing_dir;  // ? three sides per facing direction
    s8 side_a = mem_s8(row);
    u8 side_b = mem_u8(row + 1);
    u8 side_c = mem_u8(row + 2);
    f32 self_x = mem_f32(A_AI_SELF_POINT);
    f32 self_z = mem_f32(A_AI_SELF_POINT + 8);
    // f20 / f22 are left unset for a side outside 0-3; the table's first two columns are all 0-3 (ROM: rows
    // 2,1,3 / 3,2,-1 / 3,0,2 / 3,0,-1 / 0,1,3 / 1,0,-1 / 1,0,2 / 1,2,-1), so the 0 defaults are never used
    f32 room_a = 0.0f;
    switch (side_a) {
    case 0: room_a = (f32)(230.0 - (f64)self_z); break;
    case 1: room_a = (f32)(230.0 - (f64)self_x); break;
    case 2: room_a = (f32)((f64)self_z + 230.0); break;
    case 3: room_a = (f32)((f64)self_x + 230.0); break;
    }
    f32 room_b = 0.0f;
    switch ((s8)side_b) {
    case 0: room_b = (f32)(230.0 - (f64)self_z); break;
    case 1: room_b = (f32)(230.0 - (f64)self_x); break;
    case 2: room_b = (f32)((f64)self_z + 230.0); break;
    case 3: room_b = (f32)((f64)self_x + 230.0); break;
    }
    // ? the third side's room is 0, or, when the third side is -1 (every odd facing direction), f24, which
    // this function never sets: callee-saved and untouched by every caller up to match_main (lockup_choose,
    // ai_update, wrestler_tick, wrestlers_update_all, match_tick, 0x800E1BC0), so it is the main thread's
    // f24 at match_main's entry; unknown statically, written 0 here
    f32 f24_unset = 0.0f;  // ? f24: never set in this function
    f32 room_c = 0.0f;
    if ((s8)side_c == -1)
        room_c = f24_unset;  // ? mov.s f4, f24
    if (room_b < room_a && room_c < room_a) {
        s8 side = side_a;
        if (dirs[0] != side * 2 && dirs[1] != side * 2)
            return side;
    }
    if (room_c < room_b) {
        s8 side = (s8)side_b;
        if (dirs[0] != side * 2 && dirs[1] != side * 2)
            return side;
    }
    if ((s8)side_c != -1)
        return (s8)side_c;
    s16 roll = (s16)rand_pool_next();
    return (s8)(roll % 4);
}

// N64 0x8010F4D4: CPU AI check for the hold from behind (mode 106, L) when grapple_flags 0x80 is set.
// - Needs the CPU inside (place_action_flags 0x08), not a match-type 0x100 match.
// - In a 0x200 (tag) match the partner must be inside and in state 1.
// - In a 0x10400 match some third wrestler (not the CPU, not its opponent, slot in use) must be in state 1,
//   inside, without entrant_flags 0x01.
// - Then the CPU's spirit edge (ai_advantage(1)) must be 81 or more, neither the CPU nor the opponent may
//   have meter_flags 0x04, and a 150 per mille roll must pass.
// - Returns 1 when all hold, else 0.
// No Mercy: ai_lockup_rear_hold_check (0x80101FE8).
s8 ai_lockup_rear_hold_check() {
    if (!(g_ai_self->place_action_flags & place_action_flags::InRing))
        return 0;
    u32 type = g_match_type;
    if (type & match_type::Singles)
        return 0;
    if (type & match_type::Tag) {
        // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
        Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
        if (!(partner->place_action_flags & place_action_flags::InRing))
            return 0;
        if (partner->state != state::Standing)
            return 0;
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        Wrestler *self = g_ai_self;
        Wrestler *o = g_ai_opp;
        s8 i = 0;
        for (; i < 4; i = (s8)(i + 1)) {
            Wrestler *rec = &g_wrestlers[i];
            // roster_id -1: the slot is unused
            if (rec->roster_id == -1)
                continue;
            if (rec->slot == self->slot)
                continue;
            if (rec->slot == o->slot)
                continue;
            s16 rec_state = rec->state;
            if (rec_state == state::RunIn)
                continue;
            if (rec->entrant_flags & entrant_flags::NextEntrantPending)
                continue;
            if (rec_state != state::Standing)
                continue;
            if (rec->place_action_flags & place_action_flags::InRing)
                break;
        }
        if (i == 4)
            return 0;
    }
    if (ai_advantage(1) < 81)
        return 0;
    if (g_ai_self->meter_flags & meter_flags::FinisherMode)
        return 0;
    if (g_ai_opp->meter_flags & meter_flags::FinisherMode)
        return 0;
    if ((s8)chance_check(150))
        return 1;
    return 0;
}

// N64 0x8010F6B4: CPU AI check for the carry (mode 107, C-up), tried after
// ai_lockup_rear_hold_check.
// - Not a match-type 0x100 match.
// - In a 0x200 (tag) match the partner must be inside (place_action_flags 0x08) and in state 1, and its attrs record's
//   +0x34 word must have 0x100000 when the CPU is inside and 0x200000 when the CPU has place_action_flags 0x20.
// - In a 0x10400 match some third wrestler (slot in use, not the CPU or its opponent) in state 1, inside,
//   without entrant_flags 0x01, must have the same attrs bit (0x100000 while the CPU is inside, else 0x200000
//   while the CPU has place_action_flags 0x20).
// - Then ai_advantage(2) must be 101 or more, neither the CPU nor the opponent may have meter_flags 0x04, and a
//   150 per mille roll must pass.
// - Returns 1 when all hold, else 0.
// No Mercy: ai_lockup_carry_check (0x80102120).
s8 ai_lockup_carry_check() {
    u32 type = g_match_type;
    if (type & match_type::Singles)
        return 0;
    if (type & match_type::Tag) {
        // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
        Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];
        if (!(partner->place_action_flags & place_action_flags::InRing))
            return 0;
        if (partner->state != state::Standing)
            return 0;
        // attrs: an N64 pointer to the attribute record; +0x34 a flag word there.
        if ((g_ai_self->place_action_flags & place_action_flags::InRing) && !(mem_u32(partner->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x100000))
            return 0;
        if (g_ai_self->place_action_flags & place_action_flags::OnFloor) {
            partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u];  // reloaded
            if (!(mem_u32(partner->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200000))
                return 0;
        }
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        Wrestler *self = g_ai_self;
        Wrestler *o = g_ai_opp;
        s8 i = 0;
        for (; i < 4; i = (s8)(i + 1)) {
            Wrestler *rec = &g_wrestlers[i];
            // roster_id -1: the slot is unused
            if (rec->roster_id == -1)
                continue;
            if (rec->slot == self->slot)
                continue;
            if (rec->slot == o->slot)
                continue;
            s16 rec_state = rec->state;
            if (rec_state == state::RunIn)
                continue;
            if (rec->entrant_flags & entrant_flags::NextEntrantPending)
                continue;
            if (rec_state != state::Standing)
                continue;
            if (!(rec->place_action_flags & place_action_flags::InRing))
                continue;
            u16 self_location = self->place_action_flags;
            if ((self_location & place_action_flags::InRing) && (mem_u32(rec->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x100000))
                break;
            if ((self_location & place_action_flags::OnFloor) && (mem_u32(rec->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200000))
                break;
        }
        if (i == 4)
            return 0;
    }
    if (ai_advantage(2) < 101)
        return 0;
    if (g_ai_self->meter_flags & meter_flags::FinisherMode)
        return 0;
    if (g_ai_opp->meter_flags & meter_flags::FinisherMode)
        return 0;
    if ((s8)chance_check(150))
        return 1;
    return 0;
}

// N64 0x8010F930: the CPU's edge for the lock-up press checks: (base + own spirit / 2) less (opponent's health
// + opponent's spirit / 4), halved, from the AI block's perceived values. base is 200 for kind 1, 300 for
// kind 2.
// No Mercy: ai_advantage (0x80102360).
s16 ai_advantage(s8 kind) {
    s32 base = 0;  // ? the original leaves the base (a2) unset for any kind but 1 / 2; both callers pass 1 or 2
    if (kind == 1)
        base = 200;
    if (kind == 2)
        base = 300;
    AiBlock *block = g_ai_cur_block;
    s32 own = base + (s16)block->spirit / 2;
    s32 theirs = (s32)(u16)block->opp_health + (s16)block->opp_spirit / 4;  // opp_health read lhu
    s32 diff = (s32)(s16)own - (s32)(s16)theirs;
    return (s16)(diff / 2);
}

// N64 0x8010F9B4: AI mode 19, the CPU attacking in the strike exchange (state 0x5A / 0x5E; 0x5C waits): after a
// 3-6 frame wait, either a struggle choice (with grapple_flags 0x01: a roll against a table by the CPU's own
// blows left, grapple_strikes_blows_left) or a skill chance by the opponent's guard count
// (strikes_defender_guard_count) for mode 18; failing those, B pressed and held a d-pad direction from the
// five-entry table 0x8014DD04 (the planned move's, a move with record flag 0x8000, or a random one). Any
// other state: mode 0.
// - Step 0: mode_timer = 3 + (rand & 3); step 1.
// - Step 1, states 0x5A / 0x5E, after the timer runs out:
//   - grapple_flags 0x01: a roll under 0x8014DD18[10 - grapple_strikes_blows_left(self)]:
//     - with the weak-opponent plan (0x8016EEE8[slot]): plan 72: A+B; 70: stick y 80; else mode 18;
//     - without: opponent spirit under 10 and a 10% chance: A+B; attrs +56 bit 0x01: stick y 80; else
//       mode 18;
//     - a failed roll: B (below).
//   - else: strikes_defender_guard_count(opponent) 2: half skill, 3+: skill, else 0 as a chance for mode 18, else B.
//   - B: pressed B; held: with the plan and a 30% chance the entry whose move is the plan; else a 30%
//     chance the first entry whose move record has flag 0x8000; else a random entry.
void ai_mode_19_grapple_strikes() {
    // Entering a mode, inlined as in the original.
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 0) {
        s32 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)((roll & 3) + 3);
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state == state::MountTackleAttacker)  // 0x5C: wait
        return;
    if (own_state != state::StrikeExchangeAttacker && own_state != state::TackleStrikeExchangeAttacker) {  // not 0x5A / 0x5E
        set_mode(ai_mode::Think);  // think
        return;
    }
    block->mode_timer = (u16)(block->mode_timer - 1);
    if ((s16)block->mode_timer >= 0)
        return;
    if (g_ai_self->grapple_flags & grapple_flags::FinisherMode) {
        s32 roll = rand_pool_next();
        s16 blows_left = (s16)grapple_strikes_blows_left(g_ai_self->slot);
        // 0x8014DD18: s16 chances, indexed 10 - blows_left (unchecked; blows_left is -1 outside 0x5A / 0x5E)
        if ((s16)roll < mem_s16(0x8014DD18 + 2u * (u32)(10 - (s32)blows_left))) {
            s8 slot = g_ai_self->slot;
            // the weak-opponent plan flag (No Mercy 0x8016B718)
            if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)slot) != 0) {
                s16 plan = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)slot);  // the planned move
                if (plan == 72) {
                    g_ai_cur_block->pressed = btn::A | btn::B;  // 0xC000
                    return;
                }
                if (plan == 70) {
                    g_ai_cur_block->stick_y = 80;
                    return;
                }
                set_mode(ai_mode::LockupPressMove);  // ai_mode_18_lockup_press_move
                return;
            }
            if (g_ai_cur_block->opp_spirit < 10 && (u8)chance_check(100)) {
                g_ai_cur_block->pressed = btn::A | btn::B;  // 0xC000
                return;
            }
            if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1) {  // attribute record word +0x38, bit 0x01
                g_ai_cur_block->stick_y = 80;
                return;
            }
            set_mode(ai_mode::LockupPressMove);  // ai_mode_18_lockup_press_move
            return;
        }
    } else {
        s16 chance = 0;
        s16 guard_count = (s16)strikes_defender_guard_count(g_ai_opp->slot);
        if (guard_count == 2)
            chance = (s16)((s16)g_ai_cur_block->skill / 2);  // read lhu, divided as s16
        if (guard_count >= 3)
            chance = (s16)g_ai_cur_block->skill;
        if ((u8)chance_check(chance)) {
            set_mode(ai_mode::LockupPressMove);  // ai_mode_18_lockup_press_move
            return;
        }
    }
    // B pressed and a d-pad direction held from the table 0x8014DD04 (5 entries: s16 move, u16 buttons).
    g_ai_cur_block->pressed = btn::B;  // 0x4000
    if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) != 0 && (u8)chance_check(300)) {
        s16 plan = mem_s16(A_AI_FINISHER_B + 2u * (u32)(s32)g_ai_self->slot);
        for (s8 i = 0; i < 5; i++) {
            if (plan == mem_s16(0x8014DD04 + 4u * (u32)(s32)i)) {
                g_ai_cur_block->held = mem_u16(0x8014DD06 + 4u * (u32)(s32)i);
                return;
            }
        }
    }
    if ((u8)chance_check(300)) {
        // the slot's move records (0x4480 bytes a slot, 32 bytes a move), flag 0x8000
        u32 slot_moves = 0x4480u * (u32)(s32)g_ai_self->slot;
        for (s8 i = 0; i < 5; i++) {
            s16 move = mem_s16(0x8014DD04 + 4u * (u32)(s32)i);
            if (mem_u32(A_MOVESET_FLAGS + 32u * (u32)(s32)move + slot_moves) & 0x8000) {
                g_ai_cur_block->held = mem_u16(0x8014DD06 + 4u * (u32)(s32)i);
                return;
            }
        }
    }
    s16 roll = (s16)rand_pool_next();
    s8 i = (s8)(roll % 5);
    g_ai_cur_block->held = mem_u16(0x8014DD06 + 4u * (u32)(s32)i);
}

// N64 0x801100C4: AI mode 20, against an opponent slumped in the corner (state 0x18): step 0 holds C-down
// (else mode 0) and goes to step 1; step 1 waits for its own situation (+0x16) to leave 2; step 2 sets mode
// 2 when the situation is 1, while the opponent stays in 0x18; otherwise mode 0.
// - Step 0: opponent in 0x18: held C-down; else mode 0. Then step + 1 either way.
// - Step 1: own situation not 2: step 2.
// - Step 2: opponent in 0x18: own situation 1: mode 2; else mode 0.
void ai_mode_20_run_at_corner_slump() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    // +0x16: its own situation (No Mercy AI_SIT_SELF), s16
    if (step == 1) {
        if (*(s16 *)((u8 *)block + 0x16) != 2)
            block->step = (u16)(step + 1);
        return;
    }
    if (step == 0) {
        if (g_ai_opp->state == state::SlumpedInCorner)  // 0x18 corner slump
            block->held = btn::CDown;  // 4
        else
            set_mode(ai_mode::Think);  // think
        // ? the step goes up after set_mode too: mode 0 starts at step 1
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 2) {
        if (g_ai_opp->state == state::SlumpedInCorner) {  // 0x18 corner slump
            if (*(s16 *)((u8 *)block + 0x16) == 1)
                set_mode(ai_mode::GrappleApproach);  // ai_mode_2_grapple_approach
        } else {
            set_mode(ai_mode::Think);  // think
        }
    }
}

// N64 0x80110E3C: AI mode 27, off the apron: mode 0 in match type 0x400 with rule 0x400, with count-outs on
// and under 4 counts left, or with the opponent at place_action_flags 0x08; else C-up pressed and the d-pad of its
// own ring zone held (0x8014E630), and mode 0 unless standing (1) or in 0x79 (drop down).
// No Mercy: ai_mode_35_drop_off_apron (0x80103120). Medium confidence.
void ai_mode_27_drop_off_apron() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    // 0x8016ECC0: the count-out counts left (s8).
    if (((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop)) ||
        (mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 4)) {
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (g_ai_opp->place_action_flags & place_action_flags::InRing) {
        set_mode(ai_mode::Think);  // think
        return;
    }
    AiBlock *block = g_ai_cur_block;
    s16 zone = block->zone_self;
    block->pressed = btn::CUp;  // 8
    block->held = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)zone);  // the side d-pad bits by ring zone
    s16 own_state = g_ai_self->state;
    if (own_state == state::Standing || own_state == state::DropDown)  // stand, 0x79 drop down
        return;
    set_mode(ai_mode::Think);  // think
}

// N64 0x8011179C: AI mode 30: ai_stick_taunt unless it has meter_flags 0x02 (special) or trait +39 is 2, then
// mode 0.
// No Mercy: ai_mode_38_evade_unless_special (0x80103A5C).
void ai_mode_30_taunt() {
    if (!(g_ai_self->meter_flags & meter_flags::Special) && mem_s8(A_AI_TRAIT_39) != 2)
        ai_stick_taunt();
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // think
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)(u16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x80111810: AI mode 31, walk at the opponent for up to 15 frames: step 0 (standing) clears held and
// draws the timer (rand & 15); step 1, standing, holds the d-pad toward the opponent (or, with where-class
// 0x1000 and different zones, the opponent's zone's side), and ends (mode 0) when the timer runs out. Mode
// 0 also once within 180 (perceived), when the opponent's state changes, outside with +0x88 set, or when
// it stops standing.
// - Step 0: not standing: mode 0. Held 0; mode_timer = rand & 15; step 1.
// - Step 1:
//   - not standing: mode 0;
//   - within 180: mode 0 (no return); the opponent's state not the noted one: mode 0 (no return);
//   - location 0x20 with +0x88 set: mode 0;
//   - held the d-pad by dir8 to the opponent (A_AI_SELF_POINT to A_AI_OPP_POINT); where-class 0x1000 with
//     zone_self != zone_opp: the opponent zone's side bits instead;
//   - the timer counts down: below 0, mode 0.
// No Mercy: ai_mode_39_walk_to_opponent (0x80103AA8). Medium confidence.
void ai_mode_31_walk_to_opponent() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 0) {
        if (g_ai_self->state != state::Standing) {  // not standing
            set_mode(ai_mode::Think);  // think
            return;
        }
        block->held = 0;
        s32 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->mode_timer = (u16)(roll & 0xF);
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != state::Standing) {  // not standing
        set_mode(ai_mode::Think);  // think
        return;
    }
    if ((f64)block->dist_p < 180.0)  // f64 at 0x801510C8
        set_mode(ai_mode::Think);  // think, and go on
    block = g_ai_cur_block;
    if (block->opp_state != g_ai_opp->state)
        set_mode(ai_mode::Think);  // think, and go on
    if ((g_ai_self->place_action_flags & place_action_flags::OnFloor) && g_ai_self->wall_dirs != 0) {  // No Mercy's wall_dirs
        set_mode(ai_mode::Think);  // think
        return;
    }
    // A_AI_SELF_POINT / A_AI_OPP_POINT live in RDRAM: copied into host temporaries.
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
    s32 dir = dir8_to(&self_point, &opp_point);
    block = g_ai_cur_block;
    block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir);  // the d-pad by dir8
    if ((block->flags & ai_flags::BothOnFloor) && block->zone_self != block->zone_opp)
        block->held = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)block->zone_opp);  // the side d-pad bits by ring zone
    block = g_ai_cur_block;
    block->mode_timer = (u16)(block->mode_timer - 1);
    if ((s16)block->mode_timer >= 0)
        return;
    set_mode(ai_mode::Think);  // think
}

// N64 0x80111A24: AI mode 32, run at the opponent: step 0 holds C-down (with where-class 0x1000 and
// different zones the opponent zone's side bits | C-down); step 1 waits while running (3) for 180 (perceived)
// then presses the whole d-pad (0xF00), or goes on at the rebound (4); step 2 presses the d-pad while
// running and waits at the rebound. Any other state: mode 0.
// - Step 0: held C-down (or side bits | C-down); step 1.
// - Step 1: run (3) within 180: pressed 0xF00, step 2; rebound (4): step 2; else mode 0.
// - Step 2: run: pressed 0xF00; rebound: wait; else mode 0.
// No Mercy: ai_mode_40_run (0x80103F4C).
void ai_mode_32_run() {
    auto set_mode = [](s16 mode) {
        g_ai_cur_block->mode = mode;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)(u16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // run
            if ((f64)block->dist_p < 180.0) {  // f64 at 0x801510D0
                block->pressed = btn::DPad;  // 0xF00
                block->step = (u16)(block->step + 1);
            }
            return;
        }
        if (own_state == state::RunningRopeRebound) {  // run rebound
            block->step = (u16)(step + 1);
            return;
        }
        set_mode(ai_mode::Think);  // think
        return;
    }
    if (step == 0) {
        block->held = btn::CDown;  // 4
        if ((block->flags & ai_flags::BothOnFloor) && block->zone_self != block->zone_opp)
            block->held = (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)block->zone_opp) | btn::CDown);  // side bits by zone
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 2) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // run
            block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (own_state == state::RunningRopeRebound)  // run rebound: wait
            return;
        set_mode(ai_mode::Think);  // think
    }
}

// N64 0x80111F94: AI mode 34, a late L: step 0 sets the wait from ai_evade_timer (the frames left of an
// opponent's grapple attempt, after a skill roll); step 1 counts it down and holds L; step 2 waits out the
// grapple evade (0x76), then mode 0.
// - Step 0: mode_timer = ai_evade_timer(); step 1.
// - Step 1: the timer down to 0 or below: held L, step 2.
// - Step 2: state 0x76: wait; else mode 0.
// No Mercy: ai_mode_42_evade_grapple (0x801042F4).
void ai_mode_34_evade_grapple() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // read lh
    if (step == 1) {
        block->mode_timer = (u16)(block->mode_timer - 1);
        if ((s16)block->mode_timer > 0)
            return;
        block->held = btn::L;  // 32
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 0) {
        s16 wait_frames = ai_evade_timer();
        block = g_ai_cur_block;
        block->mode_timer = (u16)wait_frames;
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::GrappleEvade)  // 0x76 grapple evade: wait
            return;
        block->mode = ai_mode::Think;  // think
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    }
}

// N64 0x80112078: the wait for a late L (AI mode 34): against an opponent in its grapple attempt (state 83)
// that passes a skill roll, the opponent's +0x430 frame less his animation frame less 1, not below 0; else 0.
// No Mercy: ai_evade_timer (0x801043B4).
s16 ai_evade_timer() {
    s32 wait = 0;
    if (g_ai_opp->state == state::GrappleAttempt) {
        if ((s8)chance_check(g_ai_cur_block->skill)) {
            Wrestler *o = g_ai_opp;
            // +0x430: a frame of the opponent's animation (No Mercy anim_player[AP_HIT_FROM]), read lbu
            s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;
            wait = (s16)frames_left < 0 ? 0 : frames_left;
        }
    }
    return (s16)wait;
}

// N64 0x801120FC: AI mode 35, a late A: step 0 sets the wait (ai_evade_timer's body, inlined: against an
// opponent in its grapple attempt (0x53) that passes a skill roll, its +0x430 frame less the animation frame
// less 1, not below 0; else 0); step 1 counts it down, then holds A and enters mode 1 at step 1.
// - Step 0: mode_timer = the wait; step 1.
// - Step 1: the timer down to 0 or below: held A; mode 1 (step 0, sub-step 0, opponent's state noted,
//   where-class bits 0x03 cleared), then step 1.
// No Mercy: ai_mode_43_wait_then_grapple (0x80104428).
void ai_mode_35_wait_then_grapple() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;  // read lh
    if (step == 0) {
        s16 wait = 0;
        if (g_ai_opp->state == state::GrappleAttempt && (u8)chance_check(b->skill)) {  // 0x53 grapple attempt
            Wrestler *o = g_ai_opp;
            // +0x430: a frame of the opponent's animation (No Mercy anim_player[AP_HIT_FROM]), read lbu
            s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;
            wait = (s16)frames_left < 0 ? (s16)0 : (s16)frames_left;
        }
        b = g_ai_cur_block;
        b->mode_timer = (u16)wait;
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    b->mode_timer = (u16)(b->mode_timer - 1);
    if ((s16)b->mode_timer > 0)
        return;
    b->held = btn::A;  // 0x8000
    b->mode = ai_mode::EngageNearbyOpponent;  // ai_mode_1_engage
    b->step = 0;
    b->sub_step = 0;
    b->flags = (u16)(b->flags & 0xFFFC);
    b->step = 1;
    b->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x8011260C: AI mode 38: hold R while the CPU is blocking.
// - Step 0: holds R (16) and steps on.
// - Step 1: while the CPU is in state 79 / 80 (block / block_hit), keeps holding R as long as the opponent is
//   still in the state the mode was set in and his anim_frame has not passed his +0x42C byte less 3.
// - Otherwise (or out of those states) the mode ends: mode 0, step 0, sub-step 0, opp_state from the opponent,
//   where bits 0x03 cleared.
// No Mercy: ai_mode_46_hold_block (0x801047C4).
void ai_mode_38_hold_block() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::R;
        b->step++;
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state < state::CrouchAfterGetUp && !(self_state < state::Blocking)) {  // 79 block, 80 block_hit
        Wrestler *o = g_ai_opp;
        if (b->opp_state == o->state) {
            // anim_player[4]: the frames of the opponent's animation; keep blocking until his frame passes it - 3.
            if (!((s32)o->anim_player[4] - 3 < (s32)o->anim_frame)) {
                b->held = btn::R;
                return;
            }
        }
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)o->state;
        b->flags = (u16)(where & 0xFFFC);
        return;
    }
    b = g_ai_cur_block;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->sub_step = 0;
    b->opp_state = (s16)g_ai_opp->state;
    b->flags = (u16)(b->flags & 0xFFFC);
}

// N64 0x801126FC: AI mode 39: wait, then block.
// - Step 0: asks ai_block_timer for a wait (0 unless the opponent's situation is 6 / 0x16 / 0xB2 / 0x11 and a
//   skill roll passes) and keeps it in mode_timer; no wait switches to mode 38 (block) at once, else steps on.
// - Step 1: counts mode_timer down; at 0 it holds R (16) and steps on.
// - Step 2: ends the mode (mode 0) once the CPU is out of state 79 (block).
// No Mercy: ai_mode_47_block_dive (0x80104860). Medium confidence.
void ai_mode_39_block_dive() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 1) {
        u16 timer = (u16)(b->mode_timer - 1);
        b->mode_timer = timer;
        if ((s16)timer > 0)
            return;
        b->held = btn::R;
        b->step++;
        return;
    }
    if (step == 0) {
        s16 wait = ai_block_timer();
        b = g_ai_cur_block;
        b->mode_timer = (u16)wait;
        if (wait == 0) {
            u16 where = b->flags;
            b->mode = ai_mode::HoldBlock;  // block (ai_mode_38_hold_block)
            b->step = 0;
            b->sub_step = 0;
            b->flags = (u16)(where & 0xFFFC);
            b->opp_state = (s16)g_ai_opp->state;
            return;
        }
        b->step++;
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state == state::Blocking)  // block
        return;
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->sub_step = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)g_ai_opp->state;
}

// N64 0x80112814: the wait for AI mode 39's block: when the opponent's situation (sit_opp) is 6, 22, 178 or 17
// (178 never occurs: it is the state number of the cage wall strike, 0xB2, not a situation)
// and a skill roll passes, the opponent's +0x430 frame less his animation frame less 1, not below 0; else 0.
// No Mercy: ai_block_timer (0x80104B2C).
s16 ai_block_timer() {
    AiBlock *block = g_ai_cur_block;
    s32 wait = 0;
    s16 situation = block->sit_opp;
    if (situation == 6 || situation == 22 || situation == 178 || situation == 17) {
        if ((s8)chance_check(block->skill)) {
            Wrestler *o = g_ai_opp;
            // +0x430: a frame of the opponent's animation (No Mercy anim_player[AP_HIT_FROM]), read lbu
            s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;
            wait = (s16)frames_left < 0 ? 0 : frames_left;
        }
    }
    return (s16)wait;
}

// N64 0x80112A64: AI modes 41 and 42.
// - Step 0: clears mode_timer. Mode 41 ends at once (mode 0) when the CPU's meter_flags has 0x02 or trait 39 is
//   2; mode 42 ends at once when meter_flags lacks 0x02. Otherwise mode 42 sets stick_y to 80 and any other mode
//   calls ai_stick_taunt, and the step goes on (step++).
// - Step 1: in mode 42, unless the CPU's roster_id is 514, mode_timer counts up and the mode ends past 60 frames.
// - Step 1, either mode: the mode ends when the opponent has left the state the mode was set in (opp_state
//   check), or when the CPU is not in state 27 (taunt).
// No Mercy: ai_mode_49_taunt (0x80104CDC).
void ai_mode_41_taunt() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->mode_timer = 0;
        bool end = false;
        if (b->mode == ai_mode::Taunt && ((g_ai_self->meter_flags & meter_flags::Special) || mem_s8(A_AI_TRAIT_39) == 2)) {
            end = true;
        } else {
            b = g_ai_cur_block;
            if (b->mode == ai_mode::TauntForFinisherMode) {
                if (!(g_ai_self->meter_flags & meter_flags::Special)) {
                    end = true;
                } else {
                    b->stick_y = 80;
                }
            } else {
                ai_stick_taunt();
            }
        }
        if (end) {
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->sub_step = 0;
            b->flags = (u16)(where & 0xFFFC);
            b->opp_state = (s16)g_ai_opp->state;
            return;
        }
        g_ai_cur_block->step++;
        return;
    }
    if (step != 1)
        return;
    // The 60-frame limit does not hold for roster id 514 (0x202).
    if (b->mode == ai_mode::TauntForFinisherMode && g_ai_self->roster_id != 514) {
        u16 timer = (u16)(b->mode_timer + 1);
        b->mode_timer = timer;
        if (!((s16)timer < 61)) {
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->sub_step = 0;
            b->flags = (u16)(where & 0xFFFC);
            b->opp_state = (s16)g_ai_opp->state;
        }
    }
    b = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    if (b->opp_state != o->state) {
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)o->state;
        b->flags = (u16)(where & 0xFFFC);
    }
    if (g_ai_self->state == state::Taunt)  // taunt
        return;
    b = g_ai_cur_block;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->sub_step = 0;
    b->opp_state = (s16)g_ai_opp->state;
    b->flags = (u16)(b->flags & 0xFFFC);
}

// N64 0x80112FAC: AI mode 44: step 0 holds C-left (2) and steps on; step 1 ends the mode (mode 0) once the CPU
// is out of state 57 (0x39 FlipDownedOpponentAttacker: turning a downed opponent over).
// No Mercy: ai_mode_52_c_left (0x801050D0).
void ai_mode_44_c_left() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::CLeft;
        b->step++;
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::FlipDownedOpponentAttacker)  // turning the downed opponent over
        return;
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->sub_step = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)g_ai_opp->state;
}

// N64 0x8011385C: AI mode 47: wait up to 150 frames.
// - Step 0: sets mode_timer 150 and steps on.
// - Step 1: ends the mode (mode 0) when the opponent's situation becomes 9, its own situation is not 1, or the
//   opponent has left the state the mode was set in.
// - Otherwise it counts mode_timer down and ends the mode once it goes negative.
// No Mercy: ai_mode_55_wait_long (0x801057BC).
void ai_mode_47_wait_long() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->mode_timer = 150;
        b->step++;
        return;
    }
    if (step != 1)
        return;
    // sit_self: its own situation, compared with 1, standing (the step's value in the asm's register).
    if (b->sit_opp != 9 && b->sit_self == step) {
        Wrestler *o = g_ai_opp;
        if (b->opp_state == o->state) {
            u16 timer = (u16)(b->mode_timer - 1);
            b->mode_timer = timer;
            if ((s16)timer >= 0)
                return;
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->sub_step = 0;
            b->opp_state = (s16)o->state;
            b->flags = (u16)(where & 0xFFFC);
            return;
        }
    }
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->sub_step = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)g_ai_opp->state;
}

// N64 0x80113934: AI mode 48: walk away from the opponent.
// - Step 0: takes the direction from the opponent's point to the CPU's (dir8_to), looks up its d-pad bits
//   (0x8014E670) and holds them (held and pending), then steps on.
// - Step 1: ends the mode (mode 0) unless the CPU is in state 1 (stand), the block's +0x50 distance for the
//   opponent's dir is at most 380 and the opponent's situation is 17; then it holds the pending d-pad again.
// No Mercy: ai_mode_56_dodge_dive (0x80105854).
void ai_mode_48_dodge_dive() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        // A_AI_OPP_POINT / A_AI_SELF_POINT (RDRAM), copied to host temporaries for dir8_to.
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        s32 direction = dir8_to(&opp_point, &self_point);
        b = g_ai_cur_block;
        // 0x8014E670: the d-pad bits of the eight directions (u16), indexed by the s16 of the direction unchecked.
        u16 dpad = mem_u16((u32)(A_DIR8_BUTTONS + 2 * (s32)(s16)direction));
        b->pending = dpad;
        b->held = dpad;
        b->step++;
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != step) {  // 1: stand
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->flags = (u16)(where & 0xFFFC);
        b->opp_state = (s16)g_ai_opp->state;
        return;
    }
    Wrestler *o = g_ai_opp;
    // AiBlock +0x50: four f32 distances (the ring corners, No Mercy's AI_CORNERS), by the opponent's dir.
    // The original does not check the index.
    s16 dir = o->dir;
    if ((u32)dir >= 4) WM_UNDECOMPILED("ai_mode_48_dodge_dive: corner index out of range");
    f32 corner_dist;
    std::memcpy(&corner_dist, &b->corners[dir], 4);
    if (!(380.0 < (f64)corner_dist) && b->sit_opp == 17) {
        b->held = b->pending;
        return;
    }
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->sub_step = 0;
    b->opp_state = (s16)o->state;
    b->flags = (u16)(where & 0xFFFC);
}

// N64 0x80113A64: AI modes 49 and 50: go for the opponent on the turnbuckle.
// - Step 0: looks up the d-pad bits for the opponent's dir (0x8014E640); mode 49 holds them (held and
//   pending), mode 50 holds them with C-down and clears pending.
// - Step 1 (CPU in state 3 run, or state 1 stand in mode 49, which re-holds pending): with the opponent in
//   state 10 (turnbuckle_perch) with act_flags 1 / 2 / 8, waits until the corner distance for his dir is
//   under 160, then from a stand switches to mode 1, else presses the d-pad (0x0F00) and steps on.
// - Step 1, opponent elsewhere: a running CPU presses the d-pad and steps on.
// - Step 2: presses the d-pad while running, waits in state 4 (run_rebound).
// - Step 1 also waits in state 4. Other CPU states, and a stand in mode 50, end the mode (mode 0).
// No Mercy: ai_mode_57_move_to_corner (0x80105934).
void ai_mode_49_move_to_corner() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        // 0x8014E640: d-pad bits by the opponent's dir (u16), the index unchecked.
        if (b->mode == ai_mode::WalkToPerchedOpponent) {
            u16 dpad = mem_u16((u32)(A_CORNER_DPAD + 2 * (s32)g_ai_opp->dir));
            b->pending = dpad;
            b->held = dpad;
        } else {
            u16 dpad = mem_u16((u32)(A_CORNER_DPAD + 2 * (s32)g_ai_opp->dir));
            b->pending = 0;
            b->held = (u16)(dpad | btn::CDown);
        }
        g_ai_cur_block->step++;
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state != state::Running) {  // run
            if (self_state == state::RunningRopeRebound)  // run_rebound
                return;
            if (self_state != step) {  // not 1 (stand)
                b = g_ai_cur_block;
                b->mode = ai_mode::Think;
                b->step = 0;
                b->sub_step = 0;
                b->opp_state = (s16)g_ai_opp->state;
                b->flags = (u16)(b->flags & 0xFFFC);
                return;
            }
            if (b->mode == ai_mode::RunToPerchedOpponent) {
                u16 where = b->flags;
                b->mode = ai_mode::Think;
                b->step = 0;
                b->sub_step = 0;
                b->flags = (u16)(where & 0xFFFC);
                b->opp_state = (s16)g_ai_opp->state;
                return;
            }
            b->held = b->pending;
        }
        Wrestler *o = g_ai_opp;
        if (o->state == state::TurnbucklePerch) {  // turnbuckle_perch
            u8 opp_act = o->act_flags;
            if ((u32)(opp_act - 1) < 2u || opp_act == 8) {
                b = g_ai_cur_block;
                // AiBlock +0x50: the corner distances by the opponent's dir. The original does not check the index.
                s16 dir = o->dir;
                if ((u32)dir >= 4) WM_UNDECOMPILED("ai_mode_49_move_to_corner: corner index out of range");
                f32 corner_dist;
                std::memcpy(&corner_dist, &b->corners[dir], 4);
                if (!((f64)corner_dist < 160.0))
                    return;
                if (g_ai_self->state == state::Standing) {  // stand
                    u16 where = b->flags;
                    b->mode = ai_mode::EngageNearbyOpponent;
                    b->step = 0;
                    b->sub_step = 0;
                    b->opp_state = (s16)o->state;
                    b->flags = (u16)(where & 0xFFFC);
                    return;
                }
                b->pressed = btn::DPad;
                b->step++;
                return;
            }
        }
        if (g_ai_self->state != state::Standing) {  // not stand
            b = g_ai_cur_block;
            b->pressed = btn::DPad;
            b->step++;
            return;
        }
        b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
        return;
    }
    if (step != 2)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // run
        b->pressed = btn::DPad;
        return;
    }
    if (self_state == state::RunningRopeRebound)  // run_rebound
        return;
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->sub_step = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)g_ai_opp->state;
}

// N64 0x80113FB8: AI mode 53: walk to the tag partner on the apron.
// - First: the mode ends (mode 0) when illegal_man_may_be_in_ring says so for the partner's slot or the partner is not
//   on the apron (place_action_flags 0x10).
// - Step 0: sets mode_timer 48 and keeps the d-pad bits (0x8014E670) for the direction from the CPU's point to
//   the partner's in pending.
// - Step 1: holds them while mode_timer counts down (at 0, back to step 0); within 80 of the partner it
//   presses C-up (8) if the partner is in state 1 (stand) or 153 (apron_partner), else ends the mode.
// - Whenever the CPU is not in state 1 afterwards, the mode ends.
// No Mercy: ai_mode_61_walk_to_partner (0x80105D14).
void ai_mode_53_walk_to_partner() {
    // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
    u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
    if (partner_index >= 4) WM_UNDECOMPILED("ai_mode_53_walk_to_partner: A_AI_PARTNER is not a wrestler record");
    Wrestler *partner = &g_wrestlers[partner_index];
    bool end = false;
    if ((u8)illegal_man_may_be_in_ring(partner->slot) != 0 || !(partner->place_action_flags & place_action_flags::OnApron)) {
        end = true;
    } else {
        AiBlock *b = g_ai_cur_block;
        s16 step = (s16)b->step;
        if (step == 0) {
            b->mode_timer = 48;
            // A_AI_SELF_POINT (RDRAM), copied to a host temporary.
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            s32 direction = dir8_to(&self_point, &partner->point_120);
            b = g_ai_cur_block;
            // 0x8014E670: the d-pad bits of the eight directions, indexed by the s16 of the direction unchecked.
            b->pending = mem_u16((u32)(A_DIR8_BUTTONS + 2 * (s32)(s16)direction));
            b->step++;
            return;
        }
        if (step != 1)
            return;
        u16 timer = (u16)(b->mode_timer - 1);
        u16 dpad = b->pending;
        b->mode_timer = timer;
        b->held = dpad;
        if ((s16)timer <= 0) {
            b->step = 0;
        } else {
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            f32 distance = vec_xz_offset(&self_point, &partner->point_120, nullptr);
            if ((f64)distance < 80.0) {
                s16 partner_state = partner->state;
                if (!(partner_state == state::Standing || partner_state == state::ApronPartnerWaiting)) {  // stand / apron_partner
                    end = true;
                } else {
                    g_ai_cur_block->pressed = btn::CUp;
                }
            }
        }
        if (!end && g_ai_self->state == state::Standing)  // stand
            return;
        end = true;
    }
    if (end) {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    }
}

// N64 0x8011413C: AI mode 54: get to the opponent outside the ring. A six-step switch on the step.
// - step 0: ends the mode (mode 0) unless the opponent is outside (place_action_flags 0x20) and not in state 122
//   (climb_onto) / 159. With the CPU's attrs record +0x34 bit 0x04, hands over to ai_go_outside_steps (mode ends
//   when it returns 0). Else measures the room past the opponent's zone side (230 -/+ the CPU's x or z by
//   zone_opp 0..3): more than 260 steps on, else holds the zone's d-pad bits (0x8014E638).
// - step 1: holds C-down (4) and steps on.
// - step 2: state 3 (run) holds A; state 4 (run_rebound) jumps to step 4; state 124 (running_target_move)
//   steps on; else the mode ends.
// - step 3: waits in state 124, else the mode ends.
// - step 4: by the CPU's state: 3 holds and presses R (16); 4 waits; 6 / 51 call ai_stick_taunt unless trait 39
//   is 2 or meter_flags has 0x02; 27 steps on; else the mode ends.
// - step 5: waits in state 27 (taunt), else the mode ends.
// No Mercy: ai_mode_62_go_outside (0x80105FC8).
void ai_mode_54_go_outside() {
    s16 step = (s16)g_ai_cur_block->step;
    bool end = false;
    switch (step) {
    case 0: {
        Wrestler *o = g_ai_opp;
        if (!(o->place_action_flags & place_action_flags::OnFloor) || o->state == state::ClimbOnto || o->state == state::ThroughRopesIntoRing) {  // 122 climb_onto
            AiBlock *b = g_ai_cur_block;
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->sub_step = 0;
            b->opp_state = (s16)o->state;
            b->flags = (u16)(where & 0xFFFC);
            return;
        }
        // attrs: an N64 pointer to the CPU's attribute record; +0x34 a flag word there.
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x4) {
            if ((u8)ai_go_outside_steps() == 0)
                end = true;
            else
                return;
            break;
        }
        f32 room;
        switch (g_ai_cur_block->zone_opp) {
        case 0:
            room = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT + 8));
            break;
        case 1:
            room = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT));
            break;
        case 2:
            room = (f32)((f64)mem_f32(A_AI_SELF_POINT + 8) + 230.0);
            break;
        case 3:
            room = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0);
            break;
        default:
            // ? Any other zone_opp compares whatever f0 held on entry; not expressible.
            WM_UNDECOMPILED("ai_mode_54_go_outside: zone_opp outside 0..3 compares a stale f0");
        }
        if (260.0 < (f64)room) {
            g_ai_cur_block->step++;
            return;
        }
        AiBlock *b = g_ai_cur_block;
        // 0x8014E638: d-pad bits by zone_opp (u16), the index unchecked.
        b->held = mem_u16((u32)(A_SIDE_IN_DPAD + 2 * (s32)b->zone_opp));
        return;
    }
    case 1: {
        AiBlock *b = g_ai_cur_block;
        b->held = btn::CDown;
        b->step++;
        return;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run_rebound
            g_ai_cur_block->step = 4;
            return;
        }
        if (self_state < state::RunnerBump) {
            if (self_state == state::Running) {  // run
                g_ai_cur_block->held = btn::A;
                return;
            }
            end = true;
        } else {
            if (self_state == state::RunningMoveOffTheSide) {  // running_target_move
                g_ai_cur_block->step++;
                return;
            }
            end = true;
        }
        break;
    }
    case 3:
        if (g_ai_self->state == state::RunningMoveOffTheSide)  // running_target_move
            return;
        end = true;
        break;
    case 4: {
        s16 state_index = (s16)(u16)(g_ai_self->state - state::Running);
        if ((u32)(s32)state_index >= 49u) {
            end = true;
            break;
        }
        // Jump table 0x801511E0, by state - 3.
        switch (state_index) {
        case 0: {  // state 3 run
            AiBlock *b = g_ai_cur_block;
            b->held = btn::R;
            b->pressed = btn::R;
            return;
        }
        case 1:  // state 4 run_rebound
            return;
        case 3:   // state 6 run_r_move
        case 48:  // state 51 settle
            if (mem_s8(A_AI_TRAIT_39) == 2)
                return;
            if (g_ai_self->meter_flags & meter_flags::Special)
                return;
            ai_stick_taunt();
            return;
        case 24:  // state 27 taunt
            g_ai_cur_block->step++;
            return;
        default:
            end = true;
            break;
        }
        break;
    }
    case 5:
        if (g_ai_self->state == state::Taunt)  // taunt
            return;
        end = true;
        break;
    default:
        return;
    }
    if (end) {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    }
}

// N64 0x80114470: AI mode 54's way out to an opponent outside, for a CPU whose attrs record has +0x34 bit 0x04:
// a sub-step switch on the block's sub-step (+0x04). Returns 0 to end the mode, 1 to go on.
// - sub-step 0: of the two ring corners across from the opponent's side (zone_opp + 1, wrapping 4 to 0, and
//   zone_opp ^ 2; corners at 0x8014E5B0), measures from each the distance to its side point toward the
//   opponent's point; holds that corner's d-pad bits (0x8014E640) with C-down (0x04): the first corner when the
//   second's distance is smaller, else the second. sub-step 1.
// - sub-step 1: CPU state 3 (run): sub-step 2; state 4 (run_rebound): sub-step 3; else 0.
// - sub-step 2: state 3: go on; state 1 or 51: step + 1; state 4: sub-step 3; else 0.
// - sub-step 3: state 3: presses 0x0F00; state 4: go on; else 0.
// - Any other sub-step: 1.
// No Mercy: ai_go_outside_steps (0x80106210).
u8 ai_go_outside_steps() {
    AiBlock *block = g_ai_cur_block;
    s16 sub_step = block->sub_step;
    switch (sub_step) {
    case 0: {
        // The first corner: zone_opp's low byte (lbu +0x2D) + 1, 4 wrapping to 0.
        s8 first = (s8)(u8)((u8)block->zone_opp + 1);
        if (first == 4)
            first = 0;
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        Vec3 corner;  // sp+32
        corner.y = 0.0f;  // ? the original leaves y (sp+36) unwritten; vec_xz_offset reads only x and z
        f32 rel[4];       // sp+16: dx, xz distance, dz, then the angle as an s32
        Vec3 side;        // sp+16 again in the original (side_point writes over rel)
        s32 angle;
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)first);  // the ring corners, (x, z) f32 pairs
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)first);
        vec_xz_offset(&corner, &opp_point, rel);
        std::memcpy(&angle, &rel[3], 4);  // lw sp+28
        side_point(&corner, angle, &side);
        f32 first_dist = vec_xz_offset(&corner, &side, nullptr);
        // The second corner: zone_opp's low byte ^ 2 (re-read).
        s8 second = (s8)(u8)((u8)g_ai_cur_block->zone_opp ^ 2);
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)second);
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)second);
        vec_xz_offset(&corner, &opp_point, rel);
        std::memcpy(&angle, &rel[3], 4);  // lw sp+28
        side_point(&corner, angle, &side);
        f32 second_dist = vec_xz_offset(&corner, &side, nullptr);
        s8 pick = second;
        if (second_dist < first_dist)
            pick = first;
        // 0x8014E640: d-pad bits by corner (u16); the index is not range-checked by the original.
        u16 pad = mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)pick);
        g_ai_cur_block->held = (u16)(pad | btn::CDown);  // with C-down
        g_ai_cur_block->sub_step = (s16)(g_ai_cur_block->sub_step + 1);
        return 1;
    }
    case 1: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            block->sub_step = 2;
            return 1;
        }
        if (self_state == state::RunningRopeRebound) {
            block->sub_step = 3;
            return 1;
        }
        return 0;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running)
            return 1;
        if (self_state == state::RunningRopeRebound) {
            block->sub_step = 3;
            return 1;
        }
        if (self_state == state::Standing || self_state == state::SettleAfterAnimation) {
            AiBlock *current = g_ai_cur_block;
            current->step = (u16)(current->step + 1);
            return 1;
        }
        return 0;
    }
    case 3: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            block->pressed = btn::DPad;
            return 1;
        }
        if (self_state == state::RunningRopeRebound)
            return 1;
        return 0;
    }
    default:
        return 1;
    }
}

// N64 0x8011505C: whether the CPU's corner on quadrant `quad` is free.
// - 0 when another wrestler (slot in use, not the CPU) whose dir is `quad` is in state 24 at a step below 5,
//   or in state 10 / 28, or has frame_flags 0x08, or is in state 3 (run) with run_flags 0x08.
// - Else 1.
// No Mercy: ai_corner_is_free (0x80106C7C).
s8 ai_corner_is_free(s16 quad) {
    Wrestler *self = g_ai_self;
    for (s8 i = 0; i < 4; i = (s8)(i + 1)) {
        Wrestler *rec = &g_wrestlers[i];
        // roster_id is -1 when the slot is unused
        if (rec->roster_id == -1)
            continue;
        if (rec->slot == self->slot)
            continue;
        if (rec->dir != quad)
            continue;
        if (rec->state == state::SlumpedInCorner && rec->state_step < 5)
            return 0;
        s16 rec_state = rec->state;
        if (rec_state == state::TurnbucklePerch)
            return 0;
        if (rec_state == state::CornerTaunt)
            return 0;
        if (rec->frame_flags & frame_flags::HeldUpsideDown)
            return 0;
        if (rec_state != state::Running)
            continue;
        if (rec->run_flags & run_flags::ToCorner)
            return 0;
    }
    return 1;
}

// N64 0x80115C2C: AI mode 63: ends the mode (mode 0) once the CPU's point z (A_AI_SELF_POINT + 8) is under
// 330, then holds d-pad down (1024) either way.
// No Mercy: ai_mode_71_walk_down (0x8010761C).
void ai_mode_63_walk_down() {
    if ((f64)mem_f32(A_AI_SELF_POINT + 8) < 330.0) {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    }
    g_ai_cur_block->held = btn::DDown;
}

// N64 0x80115E70: AI modes 65-68, a strike plan on a downed opponent (ai_decide_finisher sets them for
// plans 209 / 210 / 213 / 214). Step 0 clears the block's +0x68 and presses C-left (the turn-over) when the
// opponent's pose_flags bit 0x01 is set (modes 65 / 67) or clear (66 / 68), else skips to step 3; step 1 waits
// for its own state 0x39; step 2 for standing again; step 3, with the opponent's place_action_flags bit 0x200, goes on
// (modes 67 / 68 without place_action_flags 0x400 go to mode 86 returning to this mode); step 4 presses B with
// place_action_flags 0x200; step 5 waits out state 0x6C. Any other turn of events goes back to mode 0.
// - Step 0: +0x68 = 0; 65 / 67: pose_flags 0x01 C-left and step 1, else step 3; 66 / 68 the other way round.
// - Step 1: state 0x39 step 2, else mode 0.
// - Step 2: state 1 step 3; states 0x33 / 0x39 / 0x51 wait; else mode 0.
// - Step 3: opponent without place_action_flags 0x200 mode 0; 65 / 66 step 4; 67 / 68: place_action_flags 0x400 step 4,
//   else mode 86 with +0x68 = this mode.
// - Step 4: opponent place_action_flags 0x200: B and step 5; else mode 0.
// - Step 5: state 0x6C waits; else mode 0.
// No Mercy: ai_mode_73_c_left_at_downed_opponent (0x80107854).
void ai_mode_65_c_left_at_downed_opponent() {
    // Entering mode 0, as the original writes it inline: mode, step and sub-step 0, the opponent's state,
    // +0x64 bits 0x03 cleared.
    auto set_mode_0 = [] {
        AiBlock *b = g_ai_cur_block;
        u16 where = b->flags;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(where & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    switch ((s16)b->step) {
    case 0: {
        s16 mode = b->mode;
        b->return_mode = 0;  // +0x68: the mode's argument (the return mode)
        bool flip_when_set;
        if (mode == ai_mode::CLeftAtDownedOpponentVariant1 || mode == ai_mode::CLeftAtDownedOpponentVariant3)
            flip_when_set = true;
        else if (mode == ai_mode::CLeftAtDownedOpponentVariant2 || mode == ai_mode::CLeftAtDownedOpponentVariant4)
            flip_when_set = false;
        else
            return;
        bool face_down = (g_ai_opp->pose_flags & pose_flags::FaceDown) != 0;
        if (face_down == flip_when_set) {
            b = g_ai_cur_block;
            b->held = btn::CLeft;  // 2
            b->step = (u16)(b->step + 1);
        } else {
            g_ai_cur_block->step = 3;
        }
        return;
    }
    case 1:
        if (g_ai_self->state == state::FlipDownedOpponentAttacker) {  // 0x39: turning the downed opponent over
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        set_mode_0();
        return;
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation || self_state == state::FlipDownedOpponentAttacker || self_state == state::CrouchAfterGetUp)  // 0x33 settle, 0x39, 0x51: wait
            return;
        if (self_state == state::Standing) {  // stand
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        set_mode_0();
        return;
    }
    case 3: {
        Wrestler *o = g_ai_opp;
        u16 opp_location = o->place_action_flags;
        if (!(opp_location & place_action_flags::Down)) {
            set_mode_0();
            return;
        }
        b = g_ai_cur_block;
        s16 mode = b->mode;
        if (mode < ai_mode::CLeftAtDownedOpponentVariant1)
            return;
        if (mode < ai_mode::CLeftAtDownedOpponentVariant3) {  // 65 / 66
            b->step = (u16)(b->step + 1);
            return;
        }
        if (mode >= ai_mode::CLeftOrStrikeAtDownedOpponentVariant1)
            return;
        // 67 / 68
        if (opp_location & place_action_flags::Sitting) {
            b->step = (u16)(b->step + 1);
            return;
        }
        u16 where = b->flags;
        b->mode = ai_mode::PickUpDownedOpponent;                       // ai_mode_86_pickup
        b->return_mode = mode;       // +0x68: return to this mode
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)(u16)o->state;
        b->flags = (u16)(where & 0xFFFC);
        return;
    }
    case 4:
        if (g_ai_opp->place_action_flags & place_action_flags::Down) {
            b = g_ai_cur_block;
            b->held = btn::B;  // 0x4000
            b->step = (u16)(b->step + 1);
            return;
        }
        set_mode_0();
        return;
    case 5:
        if (g_ai_self->state == state::BareHandedGroundAttack)  // 0x6C state_28_weapon_ground_attack: wait
            return;
        set_mode_0();
        return;
    default:
        return;
    }
}

// N64 0x80116F8C: AI mode 80: C-down, then while running (state 3) within the CPU's reach (the CPU list
// block's f32 at 0x8016EB40 + 120 x slot) either the d-pad (opponent in state 0x7A / 0x9F) or A pressed and
// held; then waits out state 0x81. Leaving state 3 (step 1) or 0x81 (step 2) goes to mode 0.
// - Step 0: C-down, step 1.
// - Step 1: not running mode 0; within reach: opponent state 0x7A / 0x9F pressed d-pad, else A pressed
//   and held and step 2.
// - Step 2: state 0x81 waits, else mode 0.
// No Mercy: ai_mode_88_run_attack (0x801085D8).
void ai_mode_80_run_attack() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::CDown;  // 4
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        if (self->state == state::Running) {  // run
            // the CPU list block (0x8016EAE0, 120 bytes a slot) +0x60: a reach
            if (!(b->dist_p < mem_f32(A_AI_RUN_ATTACK_REACH + 120u * (u32)(s32)self->slot)))
                return;
            s16 opp_state = g_ai_opp->state;
            if (opp_state == state::ClimbOnto || opp_state == state::ThroughRopesIntoRing) {  // 0x7A climb_onto, 0x9F
                b->pressed = btn::DPad;  // 0xF00
                return;
            }
            b->pressed = btn::A;  // 0x8000
            b->held = btn::A;
            b->step = (u16)(b->step + 1);
            return;
        }
    } else if (step == 2) {
        if (g_ai_self->state == state::ApronDiveMove272)  // 0x81 state_80_apron_dive_move271: wait
            return;
    } else {
        return;
    }
    // mode 0, written inline
    u16 where = b->flags;
    b->mode = ai_mode::Think;
    b->step = 0;
    b->sub_step = 0;
    b->flags = (u16)(where & 0xFFFC);
    b->opp_state = (s16)(u16)g_ai_opp->state;
}

// N64 0x801173C8: AI mode 82: when ai_side_target finds a side in reach (its record at 0x80158970: side
// s16 at +0, frames s8 at +2), waits ai_counter_run_wait_frames's frame count while the opponent's situation is
// 5, then holds that side's d-pad bits (0x8014E630) with C-down; then presses A (situation 5) or the d-pad in
// state 3, and waits out states 4 / 0x83.
// - Step 0: ai_side_target(0x80158970) fails: mode 0; else mode_timer = ai_counter_run_wait_frames(frames), step 1.
// - Step 1: situation not 5: mode 0; timer above 0 counts down; else the side's d-pad | C-down held, step 2.
// - Step 2: states 4 / 0x83 step 3; state 3: A pressed (situation 5) else d-pad pressed; else mode 0.
// - Step 3: states 4 / 0x83 wait; state 3 d-pad pressed; else mode 0.
// No Mercy: ai_mode_90_run_to (0x801088EC).
void ai_mode_82_run_to() {
    auto set_mode_0 = [] {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        // 0x80158970: ai_side_target's out record (side s16 at +0, frames s8 at +2)
        if (!(u8)ai_side_target(0x80158970)) {
            set_mode_0();
            return;
        }
        s16 frames = ai_counter_run_wait_frames(mem_s8(0x80158972));
        b = g_ai_cur_block;
        b->mode_timer = (u16)frames;
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 1) {
        if (b->sit_opp != 5) {
            set_mode_0();
            return;
        }
        s16 timer = (s16)b->mode_timer;
        if (timer > 0) {
            b->mode_timer = (u16)(timer - 1);
            return;
        }
        // 0x8014E630: the d-pad bits by side (u16)
        u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(0x80158970));
        b->step = (u16)(b->step + 1);
        b->held = (u16)(dpad | btn::CDown);
        return;
    }
    if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningFlyingMove) {  // 4 run_rebound, 0x83 running_move
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        if (self_state == state::Running) {  // run
            if (b->sit_opp == 5)
                b->pressed = btn::A;  // 0x8000
            else
                b->pressed = btn::DPad;  // 0xF00
            return;
        }
        set_mode_0();
        return;
    }
    if (step == 3) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningFlyingMove)  // wait
            return;
        if (self_state == state::Running) {  // the asm compares the state with the step (3)
            b->pressed = btn::DPad;  // 0xF00
            return;
        }
        set_mode_0();
        return;
    }
}

// N64 0x801175D4: mode 82's wait in frames before the CPU's own run (`frames` from 0x80158972):
// the room between the opponent and the ring side beyond him from the CPU (230 - / + his x or z by the side
// dir8_to(self point, opp point) / 2 gives, 0..3) less 100, over his run speed (walk_speed mode 2), truncated, plus
// 18, plus (460 - (the CPU's reach + 30)) over the same speed, truncated, less (frames + the CPU's list-block
// halfword at 0x8016EB4C).
// No Mercy: ai_run_time (0x80108A34).
s16 ai_counter_run_wait_frames(s8 frames) {
    // 0x8016EB4C + 120 x slot: a halfword of the slot's list block (next to its reach at 0x8016EB48).
    s32 base = (s32)frames + (s32)mem_u16(0x8016EB4C + 120u * (u32)(s32)g_ai_self->slot);
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
    s32 angle = dir8_to(&self_point, &opp_point);
    s8 side = (s8)((s16)angle / 2);
    f32 room = 0.0f;  // ? the original leaves f20 (the caller's value) for any side but 0..3
    switch (side) {
    case 0:
        room = (f32)(230.0 - (f64)mem_f32(A_AI_OPP_POINT + 8));
        break;
    case 1:
        room = (f32)(230.0 - (f64)mem_f32(A_AI_OPP_POINT));
        break;
    case 2:
        room = (f32)((f64)mem_f32(A_AI_OPP_POINT + 8) + 230.0);
        break;
    case 3:
        room = (f32)((f64)mem_f32(A_AI_OPP_POINT) + 230.0);
        break;
    }
    f32 speed = walk_speed(g_ai_opp, nullptr, 2);
    f64 run_frames = ((f64)room - 100.0) / (f64)speed;
    // 0x8016EB48 + 120 x slot: the reach of the slot's list block (No Mercy's list block +0x68).
    f32 reach = (f32)((f64)mem_f32(A_AI_MOVE_REACH_13 + 120u * (u32)(s32)g_ai_self->slot) + 30.0);
    f32 back = (f32)(460.0 - (f64)reach);
    f32 back_frames = back / speed;
    s16 lead = (s16)((s32)run_frames + 18);
    s32 total = (s32)((f32)lead + back_frames);
    return (s16)(total - base);
}

// N64 0x80117B44: AI mode 84: heads for the corner the opponent is in (quad_opp): holds that corner's d-pad
// bits (0x8014E640) with C-down (also kept as pending), and while the opponent's situation stays 8 and it
// stands, goes on once within 60 of the corner (0x8014E5B0); then presses A when its own +0x88 (the sides it
// was pushed off) has one of the corner's bits, and after state 0x7F waits for state 3 to press the d-pad.
// - Step 0: held = pending = corner d-pad | C-down, step 1.
// - Step 1: situation not 8: mode 0; state 4 step 3; state 1: within 60 of the corner step 2, else held =
//   pending; states 3 / 0x33 wait; states 0xA2 / 0xA3 held = pending; else mode 0.
// - Step 2: state 1: situation not 8 mode 0, else held = corner d-pad and A pressed once against it (+0x88);
//   state 0x7F step 3; else mode 0.
// - Step 3: states 4 / 0x7F wait; state 3 d-pad pressed; else mode 0.
// No Mercy: ai_mode_92_go_to_corner (0x80108E28).
void ai_mode_84_go_to_corner() {
    auto set_mode_0 = [] {
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    s16 corner = b->quad_opp;  // lhu, used as s16
    // 0x8014E640: the d-pad bits by ring corner (u16)
    u32 corner_dpad_addr = A_CORNER_DPAD + 2u * (u32)(s32)corner;
    if (step == 0) {
        u16 buttons = (u16)(mem_u16(corner_dpad_addr) | btn::CDown);
        b->pending = buttons;
        b->held = buttons;
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 1) {
        if (b->sit_opp != 8) {
            set_mode_0();
            return;
        }
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run_rebound
            b->step = 3;
            return;
        }
        if (self_state < state::RunnerBump) {
            if (self_state == state::Standing) {  // stand (the asm compares the state with the step, 1)
                Vec3 corner_point;  // sp+16: y is not written by the original (vec_xz_offset reads x / z)
                corner_point.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)corner);  // the ring corners, (x, z) f32 pairs
                corner_point.y = 0.0f;
                corner_point.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)corner);
                // A_AI_SELF_POINT: the CPU's perceived point (RDRAM), copied to a host temporary.
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
                f32 dist = vec_xz_offset(&corner_point, &self_point, nullptr);
                if ((f64)dist < 60.0) {  // 0x801514F8
                    g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
                    return;
                }
                g_ai_cur_block->held = g_ai_cur_block->pending;
                return;
            }
            if (self_state == state::Running)  // run: wait
                return;
            set_mode_0();
            return;
        }
        if (self_state == state::SettleAfterAnimation)  // 0x33 settle: wait
            return;
        if (self_state < state::LeapOverDownedOpponent || self_state >= state::RunningGrappleAttacker) {  // the asm tests < 51, >= 164, < 162 in turn
            set_mode_0();
            return;
        }
        // 0xA2 / 0xA3: leaping over a downed wrestler, from standing or on the run
        g_ai_cur_block->held = g_ai_cur_block->pending;
        return;
    }
    if (step == 2) {
        Wrestler *self = g_ai_self;
        s16 self_state = self->state;
        if (self_state == state::Standing) {  // stand
            if (b->sit_opp != 8) {
                set_mode_0();
                return;
            }
            b->held = mem_u16(corner_dpad_addr);
            u16 dpad = mem_u16(corner_dpad_addr);
            if (self->wall_dirs & dpad)  // +0x88: No Mercy's wall_dirs
                b->pressed = btn::A;  // 0x8000
            return;
        }
        if (self_state == state::AerialAttackAtDownedOpponent) {  // 0x7F state_7E_ropes_aerial
            b->step = (u16)(step + 1);
            return;
        }
        set_mode_0();
        return;
    }
    if (step == 3) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::AerialAttackAtDownedOpponent)  // wait
            return;
        if (self_state == state::Running) {  // the asm compares the state with the step (3)
            b->pressed = btn::DPad;  // 0xF00
            return;
        }
        set_mode_0();
        return;
    }
}

// N64 0x80117DE8: AI mode 85: with meter_flags 0x04 pushes the stick up (stick_y 80) into state 0x1B (taunt);
// once meter_flags 0x08 is set there, within 130 goes to mode 2, else mode 0.
// - Step 0: meter_flags 0x04: stick_y 80, step 1; else mode 0.
// - Step 1: stick_y 80; not in state 0x1B mode 0; meter_flags 0x08: within 130 mode 2, else mode 0.
void ai_mode_85_finisher_taunt() {
    auto set_mode = [](s16 mode) {
        AiBlock *b = g_ai_cur_block;
        b->mode = mode;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
    };
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        if (!(g_ai_self->meter_flags & meter_flags::FinisherMode)) {
            set_mode(ai_mode::Think);
            return;
        }
        b->stick_y = 80;
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    b->stick_y = 80;
    Wrestler *self = g_ai_self;
    if (self->state != state::Taunt) {  // 0x1B taunt
        set_mode(ai_mode::Think);
        return;
    }
    if (!(self->meter_flags & meter_flags::FinisherTauntBoost))
        return;
    if ((f64)g_ai_cur_block->dist_p < 130.0) {  // 0x80151500
        set_mode(ai_mode::GrappleApproach);  // ai_mode_2_grapple_approach
        return;
    }
    set_mode(ai_mode::Think);
}

// N64 0x80117F28: AI mode 87: in states 0x5B / 0x5F holds the buttons of the first entry of the table at
// 0x8014DB54 ({s16 threshold, u16 buttons}: up, down, left, right, none; no -1 end, though the loop tests for one)
// whose threshold the random roll does not pass; state 0x5D waits; any other state goes to mode 0.
void ai_mode_87_held_random_buttons() {
    s16 self_state = g_ai_self->state;
    if (self_state == state::MountTackleDefender)  // 0x5D: wait
        return;
    if (self_state != state::StrikeExchangeDefender && self_state != state::TackleStrikeExchangeDefender) {  // 0x5B, 0x5F
        AiBlock *b = g_ai_cur_block;
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->opp_state = (s16)(u16)g_ai_opp->state;
        b->flags = (u16)(b->flags & 0xFFFC);
        return;
    }
    u32 entry = A_AI_RANDOM_DPAD;  // {s16 threshold, u16 buttons}
    s32 roll = rand_pool_next();
    u16 buttons = 0;
    if (mem_s16(entry) != -1) {
        s16 low_roll = (s16)roll;
        for (;;) {
            if (!(mem_s16(entry) < low_roll)) {
                buttons = mem_u16(entry + 2);
                break;
            }
            entry += 4;
            if (mem_s16(entry) == -1)
                break;
        }
    }
    g_ai_cur_block->held = buttons;
}

// N64 0x80118020: AI mode 88: presses L, then waits out state 0x3F (the corner turn); then returns to the mode
// kept in +0x68 (step 1 when that is mode 2). Not reaching state 0x3F goes to mode 0 with +0x68 cleared.
// - Step 0: L, step 1.
// - Step 1: state 0x3F step 2; else +0x68 = 0 and mode 0.
// - Step 2: state 0x3F waits; else the +0x68 mode (step 1 if it is 2).
// No Mercy: ai_mode_94_corner_set_up (0x80109008).
void ai_mode_88_corner_set_up() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        b->held = btn::L;  // 32
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state == state::CornerTurnRoundAttacker) {  // 0x3F, the corner turn
            b->step = (u16)(step + 1);
            return;
        }
        u16 where = b->flags;
        b->return_mode = 0;  // +0x68: the return mode
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->flags = (u16)(where & 0xFFFC);
        b->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::CornerTurnRoundAttacker)  // wait
            return;
        u16 next_mode = *(u16 *)&b->return_mode;  // +0x68: the return mode
        b->step = 0;
        b->sub_step = 0;
        b->mode = (s16)next_mode;
        b->flags = (u16)(b->flags & 0xFFFC);
        b->opp_state = (s16)(u16)g_ai_opp->state;
        if (b->return_mode == step)  // the asm compares with the step (2): returning to mode 2
            b->step = 1;
    }
}

// N64 0x8011884C: AI mode 94: walks at the opponent (the d-pad toward it, 0x8014E670 by direction) until
// within 90 (step 1; a change in the opponent's state resets the mode to 0 but the d-pad is still set), then
// presses L and waits out state 0x9B (spin_dazed); then returns to the mode kept in +0x68 (step 1 when that
// is mode 2). Not reaching state 0x9B goes to mode 0 with +0x68 cleared.
// - Step 0: within 90 step 1; the opponent's state changed: mode 0; held = the d-pad toward the opponent.
// - Step 1: L, step 2.
// - Step 2: state 0x9B step 3; else +0x68 = 0 and mode 0.
// - Step 3: state 0x9B waits; else the +0x68 mode (step 1 if it is 2).
// No Mercy: ai_mode_100_spin_dazed_opponent (0x80109650).
void ai_mode_94_spin_dazed_opponent() {
    AiBlock *b = g_ai_cur_block;
    s16 step = (s16)b->step;
    if (step == 0) {
        if ((f64)b->dist < 90.0)  // 0x80151530
            b->step = (u16)(step + 1);
        b = g_ai_cur_block;
        Wrestler *o = g_ai_opp;
        if (b->opp_state != o->state) {
            u16 where = b->flags;
            b->mode = ai_mode::Think;
            b->step = 0;
            b->sub_step = 0;
            b->opp_state = (s16)(u16)o->state;
            b->flags = (u16)(where & 0xFFFC);
        }
        // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 direction = dir8_to(&self_point, &opp_point);
        // 0x8014E670: the d-pad bits by direction (u16)
        g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)direction);
        return;
    }
    if (step == 1) {
        b->held = btn::L;  // 32
        b->step = (u16)(b->step + 1);
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::SpinDazedOpponentAttacker) {  // 0x9B spin_dazed
            b->step = (u16)(step + 1);
            return;
        }
        u16 where = b->flags;
        b->return_mode = 0;  // +0x68: the return mode
        b->mode = ai_mode::Think;
        b->step = 0;
        b->sub_step = 0;
        b->flags = (u16)(where & 0xFFFC);
        b->opp_state = (s16)(u16)g_ai_opp->state;
        return;
    }
    if (step == 3) {
        if (g_ai_self->state == state::SpinDazedOpponentAttacker)  // wait
            return;
        u16 next_mode = *(u16 *)&b->return_mode;  // +0x68: the return mode
        b->step = 0;
        b->sub_step = 0;
        b->mode = (s16)next_mode;
        b->flags = (u16)(b->flags & 0xFFFC);
        b->opp_state = (s16)(u16)g_ai_opp->state;
        if (b->return_mode == ai_mode::GrappleApproach)  // returning to mode 2
            b->step = 1;
    }
}

// N64 0x8011964C: a chance (per mille) for AI mode's A press: the table value at 0x8014DD8C for the opponent's
// tier (strikes_defender_guard_count, capped at 5), scaled by the CPU's perceived health / 50 over the opponent's
// perceived health / 50 (each at least 1).
s32 ai_mode_99_a_chance() {
    s16 tier = strikes_defender_guard_count(g_ai_opp->slot);
    if (tier >= 6)
        tier = 5;
    AiBlock *block = g_ai_cur_block;
    s16 own = (s16)((s16)block->health / 50);
    if (own == 0)
        own = 1;
    s16 theirs = (s16)((s16)block->opp_health / 50);
    if (theirs == 0)
        theirs = 1;
    f32 ratio = (f32)own / (f32)theirs;
    // 0x8014DD8C: s16 chances by tier; a negative tier is not checked by the original.
    f32 chance = (f32)mem_s16(0x8014DD8C + 2u * (u32)(s32)tier) * ratio;
    return (s16)(s32)chance;
}

// N64 0x8011975C: a chance (per mille) for AI mode's ai_stick_taunt branch: (250 - the opponent's perceived
// health, capped at 250) / 25, scaled by the trait-39 factor (f32 table at 0x8014DD98), truncated, times 10.
s32 ai_mode_99_stick_chance() {
    AiBlock *block = g_ai_cur_block;
    u16 health = (u16)block->opp_health;
    if (!(block->opp_health < 251))
        health = 250;
    s16 left = (s16)(250 - (s32)health);
    s16 steps = (s16)(left / 25);
    // 0x8014DD98: f32 factors by trait 39; the index is not range-checked by the original.
    f32 factor = mem_f32(0x8014DD98 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_39));
    s16 scaled = (s16)(s32)((f32)steps * factor);
    return (s16)(scaled * 5 * 2);
}

// N64 0x80119804: pushes the CPU's stick for a taunt: a random direction from rand_pool_next % 4: up (0, 80),
// down (0, -80), right (80, 0) or left (-80, 0) into the AI block's stick_x / stick_y.
// No Mercy: ai_stick_taunt (0x8010A084). No 40% pick of a favourite taunt (the 0x8000 move flag scan of the
// four taunt moves): the direction is always random.
void ai_stick_taunt() {
    s16 roll = (s16)rand_pool_next();
    s16 pick = (s16)(roll % 4);
    switch (pick) {
    case 0:
        g_ai_cur_block->stick_x = 0;
        g_ai_cur_block->stick_y = 80;
        return;
    case 1:
        g_ai_cur_block->stick_x = 0;
        g_ai_cur_block->stick_y = -80;
        return;
    case 2:
        g_ai_cur_block->stick_x = 80;
        g_ai_cur_block->stick_y = 0;
        return;
    case 3:
        g_ai_cur_block->stick_x = -80;
        g_ai_cur_block->stick_y = 0;
        return;
    default:
        return;
    }
}

// N64 0x80119AA8: AI modes 101-104: a run-in move.
// - Step 0 looks the mode up in the table at 0x8014DDA4 ({s16 mode, s16 list entry, u16 buttons},
//   4 entries): the buttons go to pending and the CPU list block's f32 for that entry
//   (0x8016EAE0 + 120 x slot + 8 x entry) to 0x80158978 (a reach). Modes 101 / 102 then hold C-down and go
//   to step 3; 103 / 104 go to step 3 when already running, else hold the d-pad away from the opponent's
//   side (0x8014E638) with C-down, to come back off the ropes, and go to step 1.
// - Steps 1 / 2 follow the run (states 3 / 4). Step 1: state 3 waits, 4 step 2, else mode 0. Step 2:
//   state 3 step 3, 4 waits, else mode 0.
// - Step 3: state 4 step 4. Running (state 3) in state step 2, it either answers a striker / grappler
//   (situation 6 / 10) within 170 after a skill roll with R or L (50%) and step 4, or within the reach + 100
//   holds pending (held = pending), step 4. Other states mode 0.
// - Step 4: states 4 / 7 wait; state 3 presses the d-pad; else mode 0.
// - Any other state goes to mode 0.
// No Mercy: ai_mode_105_running (0x8010A1D0).
void ai_mode_101_running() {
    auto set_mode_0 = [] {
        AiBlock *block = g_ai_cur_block;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)(u16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    AiBlock *block = g_ai_cur_block;
    switch ((s16)block->step) {
    case 0: {
        s16 mode = block->mode;
        for (s8 i = 0; i < 4; i++) {
            u32 entry = 0x8014DDA4 + 6u * (u32)(s32)i;  // {s16 mode, s16 list entry, u16 buttons}
            if (mem_s16(entry) != mode)
                continue;
            s32 slot = g_ai_self->slot;
            s16 list_entry = mem_s16(entry + 2);
            // the CPU list block (0x8016EAE0, 120 bytes a slot), 8 bytes an entry: its f32
            u32 reach = mem_u32(A_AI_MOVE_REACH + 8u * (u32)(15 * slot + list_entry));
            block->pending = mem_u16(entry + 4);
            mem_w32(0x80158978, reach);  // ? an f32 global (the reach for step 3), copied with lwc1 / swc1
            break;
        }
        block = g_ai_cur_block;
        mode = block->mode;
        if (mode < ai_mode::RunWithMoveVariant1)
            return;
        if (mode < ai_mode::RunWithMoveVariant3) {  // 101 / 102
            block->held = btn::CDown;  // 4
            block->step = 3;
            return;
        }
        if (mode >= ai_mode::CLeftTurningAway)
            return;
        // 103 / 104
        if (g_ai_self->state == state::Running) {  // run
            block->step = 3;
            return;
        }
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 side = (s16)dir8_to(&self_point, &opp_point) / 2;
        // ? 0x8014E638: d-pad bits by side (u16), the table after 0x8014E630's
        u16 dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)side);
        block = g_ai_cur_block;
        block->held = (u16)(dpad | btn::CDown);
        block->step = 1;
        return;
    }
    case 1: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running)  // run: wait
            return;
        if (self_state == state::RunningRopeRebound) {  // run_rebound
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        set_mode_0();
        return;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        if (self_state == state::RunningRopeRebound)  // wait
            return;
        set_mode_0();
        return;
    }
    case 3: {
        Wrestler *self = g_ai_self;
        s16 self_state = self->state;
        if (self_state == state::RunningRopeRebound) {
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        if (self_state != state::Running) {
            set_mode_0();
            return;
        }
        if (self->state_step != 2)
            return;
        block = g_ai_cur_block;
        if ((f64)block->dist_p < 170.0 && (u8)chance_check(block->skill)) {  // 0x80151580
            s16 opp_situation = g_ai_cur_block->sit_opp;
            if (opp_situation == 6 || opp_situation == 10) {
                if ((u8)chance_check(500))
                    g_ai_cur_block->held = btn::R;  // 16
                else
                    g_ai_cur_block->held = btn::L;  // 32
                g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
                return;
            }
        }
        block = g_ai_cur_block;
        // dist < reach + 100.0 (0x80151588), the reach from 0x80158978
        if ((f64)block->dist < (f64)mem_f32(0x80158978) + 100.0) {
            u16 step_next = (u16)(block->step + 1);
            block->held = block->pending;
            block->step = step_next;
        }
        return;
    }
    case 4: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound || self_state == state::RunningShoulderBlock)  // run_rebound, running_shoulder_block: wait
            return;
        if (self_state == state::Running) {
            g_ai_cur_block->pressed = btn::DPad;  // 0xF00
            return;
        }
        set_mode_0();
        return;
    }
    default:
        return;
    }
}

// N64 0x80119E3C: AI mode 105, before a ground grapple or a pin; returns to the mode kept in +0x68 (5, the pin, or
// 74-77 / 90-93, looked up in the table at 0x8014DDBC: {s16 move, s16 mode}, 8 entries).
// - Step 0 measures itself and the opponent against the ring centre (0x80158980, a point the mode keeps,
//   set to (0, 0)). Return mode 5 and ai_tag_corner_check: step 4.
// - Step 0, the move table pass: a move whose record has bit 0x200 tries ai_tag_corner_check (step 4) or,
//   with the opponent beyond 75 of the centre, step 1.
// - Step 0, then: the opponent within 75 returns at once; return mode 74 with anim table value 2507 goes on
//   (step 1); with +0x64 bit 0x10, rule 0x02 and +0x12 set, the opponent closer to the centre than itself
//   returns, else a roll (0 / 50 / 150 / 200 / 300 / 1000 by the weak-opponent byte, the traits and the
//   slot's plan) goes on.
// - Step 1, standing (else return), sets the centre (0, 0) and holds C-left and the d-pad from the opponent
//   to the centre (C-left | d-pad opponent->centre); step 2.
// - Step 2 (states 0x49 / 0x4B, else return) keeps C-left | d-pad up until the opponent is within 75 of the
//   point (step 3).
// - Step 3 waits out the hold: states 0x49 / 0x4B / 0x33 / 0x51 wait; else return.
// - Step 4, standing (else return), aims at the partner's zone point (0x8014DDDC): step 1 when the partner's
//   ring_zone bit 0x2 matches the slot's bit 0x2; the point from the partner's zone; C-left | d-pad
//   self->point; step + 1.
// - Step 5 (states 0x49 / 0x4B, else return) keeps C-left and the d-pad toward it (self->point) until within
//   60 or +0x88 holds the d-pad of the side the point lies on, next to the partner's (zone ^ 1) (step 3).
// - Anything else returns.
// No Mercy: ai_mode_110_c_left_turn (0x8010A474).
void ai_mode_105_c_left_turn() {
    // Returning to the mode kept in +0x68, as the original writes it inline.
    auto set_return_mode = [] {
        AiBlock *block = g_ai_cur_block;
        u16 back_mode = *(u16 *)&block->return_mode;  // +0x68: the return mode
        block->step = 0;
        block->sub_step = 0;
        block->mode = (s16)back_mode;
        block->flags = (u16)(block->flags & 0xFFFC);
        block->opp_state = (s16)(u16)g_ai_opp->state;
    };
    // 0x80158980: the mode's target point (x at +0, z at +8; y is not written here), in RDRAM.
    auto target_point = [] {
        Vec3 point = {mem_f32(0x80158980), mem_f32(0x80158984), mem_f32(0x80158988)};
        return point;
    };
    auto self_point_now = [] {
        Vec3 point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        return point;
    };
    auto opp_point_now = [] {
        Vec3 point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        return point;
    };
    // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
    auto partner_rec = [] { return &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u]; };
    // 0x8014E670: the d-pad bits by direction (u16)
    auto dir_dpad = [](s32 dir) { return mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)(s16)dir); };

    AiBlock *block = g_ai_cur_block;
    switch ((s16)block->step) {
    case 0: {
        mem_w32(0x80158980, 0);  // the ring centre: x 0
        mem_w32(0x80158988, 0);  // z 0
        Vec3 self_point = self_point_now();
        Vec3 target = target_point();
        f32 self_dist = vec_xz_offset(&self_point, &target, nullptr);
        Vec3 opp_point = opp_point_now();
        target = target_point();
        f32 opp_dist = vec_xz_offset(&opp_point, &target, nullptr);
        if (g_ai_cur_block->return_mode == ai_mode::GoPinDownedOpponent && (u8)ai_tag_corner_check()) {
            g_ai_cur_block->step = 4;
            return;
        }
        for (s8 i = 0; i < 8; i++) {
            u32 entry = 0x8014DDBC + 4u * (u32)(s32)i;  // {s16 move, s16 return mode}
            if (g_ai_cur_block->return_mode != mem_s16(entry + 2))
                continue;
            s16 move = mem_s16(entry);
            // the move's record flags (moveset records, 32 bytes, 0x4480 bytes a slot)
            if (!(mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)g_ai_self->slot + 32u * (u32)(s32)move) & 0x200))
                continue;
            if ((u8)ai_tag_corner_check()) {
                g_ai_cur_block->step = 4;
                return;
            }
            if (75.0 < (f64)opp_dist) {  // 0x801515A8
                g_ai_cur_block->step = 1;
                return;
            }
            break;
        }
        if ((f64)opp_dist < 75.0) {  // 0x801515B0
            set_return_mode();
            return;
        }
        block = g_ai_cur_block;
        if (block->return_mode == ai_mode::ApproachDownedOpponentAndActVariant1) {
            s32 slot = g_ai_self->slot;
            s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)slot + 2u * 236u);  // move 236's animation
            // ? an s16 table at 0x80168440 by animation (No Mercy A_MOVE_ANIM_BASES): +6619 == 9126, i.e. 2507
            if (mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 6619 == 9126) {
                block->step = (u16)(block->step + 1);
                return;
            }
        }
        if (!(block->flags & ai_flags::BothInRing) || !(g_match_rules & match_rules::RopeBreak) ||
            *(s16 *)((u8 *)block + 0x12) == cpu_level::Easy) {  // +0x12: the CPU level
            set_return_mode();
            return;
        }
        if (opp_dist < self_dist) {  // the opponent nearer the centre (c.lt.s)
            set_return_mode();
            return;
        }
        s32 chance = 0;
        if (!(block->opp_down < 31)) {
            Wrestler *self = g_ai_self;
            s16 back_mode = block->return_mode;
            // the weak-opponent byte by slot (No Mercy 0x8016B718)
            if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0) {
                if (back_mode == ai_mode::GoPinDownedOpponent) {
                    chance = 300;
                } else {
                    for (s8 i = 0; i < 8; i++) {
                        u32 entry = 0x8014DDBC + 4u * (u32)(s32)i;
                        if (back_mode != mem_s16(entry + 2))
                            continue;
                        s16 move = mem_s16(entry);
                        if (!(mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)self->slot + 32u * (u32)(s32)move) & 0x1E00))
                            continue;
                        // the slot's finish plan (0x8016EA72, s16 by slot) being this move
                        chance = (mem_s16(A_AI_FINISHER + 2u * (u32)(s32)self->slot) == move) ? 1000 : 150;
                        break;
                    }
                }
            } else {
                if (back_mode == ai_mode::GoPinDownedOpponent) {
                    chance = 150;
                } else {
                    s8 trait_30 = mem_s8(A_AI_TRAIT_30);
                    s8 trait_31 = mem_s8(A_AI_TRAIT_31);
                    for (s8 i = 0; i < 8; i++) {
                        u32 entry = 0x8014DDBC + 4u * (u32)(s32)i;
                        if (back_mode != mem_s16(entry + 2))
                            continue;
                        s16 move = mem_s16(entry);
                        if (!(mem_u32(A_MOVESET_FLAGS + 0x4480u * (u32)(s32)self->slot + 32u * (u32)(s32)move) & 0x1E00))
                            continue;
                        if (trait_30 == 1)
                            chance = 200;
                        else if (trait_31 != 1)
                            chance = 50;
                        else
                            chance = 200;
                        break;
                    }
                }
            }
        }
        if (!(u8)chance_check(chance)) {
            set_return_mode();
            return;
        }
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    case 1: {
        if (g_ai_self->state != state::Standing) {  // stand
            set_return_mode();
            return;
        }
        block = g_ai_cur_block;
        mem_w32(0x80158980, 0);  // the ring centre
        mem_w32(0x80158988, 0);
        block->held = btn::CLeft;  // 2
        Vec3 opp_point = opp_point_now();
        Vec3 target = target_point();
        s32 dir = dir8_to(&opp_point, &target);
        block = g_ai_cur_block;
        u16 step_next = (u16)(block->step + 1);
        block->held = (u16)(block->held | dir_dpad(dir));
        block->step = step_next;
        return;
    }
    case 2: {
        s16 self_state = g_ai_self->state;
        if (self_state != state::GroundGrappleAttacker && self_state != state::GroundHoldAttacker) {  // 0x49 ground_grapple_approach, 0x4B hold
            set_return_mode();
            return;
        }
        Vec3 opp_point = opp_point_now();
        Vec3 target = target_point();
        f32 dist = vec_xz_offset(&opp_point, &target, nullptr);
        if ((f64)dist < 75.0) {  // 0x801515B8
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
            return;
        }
        g_ai_cur_block->held = btn::CLeft;  // 2
        opp_point = opp_point_now();
        target = target_point();
        s32 dir = dir8_to(&opp_point, &target);
        block = g_ai_cur_block;
        block->held = (u16)(block->held | dir_dpad(dir));
        return;
    }
    case 3: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::GroundGrappleAttacker || self_state == state::GroundHoldAttacker || self_state == state::SettleAfterAnimation || self_state == state::CrouchAfterGetUp)  // 0x49, 0x4B, 0x33 settle, 0x51: wait
            return;
        set_return_mode();
        return;
    }
    case 4: {
        Wrestler *self = g_ai_self;
        if (self->state != state::Standing) {  // stand
            set_return_mode();
            return;
        }
        // ? +0x68 of the partner's record is ring_zone (s16), tested here as a bit word (lhu, 0x2)
        if ((u8)self->slot & 0x2) {
            if (partner_rec()->ring_zone & 0x2)
                g_ai_cur_block->step = 1;
        } else {
            if (!(partner_rec()->ring_zone & 0x2))
                g_ai_cur_block->step = 1;
        }
        Wrestler *partner = partner_rec();
        // 0x8014DDDC: a point by zone ((x, z) f32 pairs), copied with lwc1 / swc1
        mem_w32(0x80158980, mem_u32(0x8014DDDC + 8u * (u32)(s32)partner->ring_zone));
        block = g_ai_cur_block;
        mem_w32(0x80158988, mem_u32(0x8014DDE0 + 8u * (u32)(s32)partner->ring_zone));
        block->held = btn::CLeft;  // 2
        Vec3 self_point = self_point_now();
        Vec3 target = target_point();
        s32 dir = dir8_to(&self_point, &target);
        block = g_ai_cur_block;
        u16 step_next = (u16)(block->step + 1);  // after a step = 1 above this is 2
        block->held = (u16)(block->held | dir_dpad(dir));
        block->step = step_next;
        return;
    }
    case 5: {
        s16 self_state = g_ai_self->state;
        if (self_state != state::GroundGrappleAttacker && self_state != state::GroundHoldAttacker) {  // 0x49, 0x4B
            set_return_mode();
            return;
        }
        Vec3 self_point = self_point_now();
        Vec3 target = target_point();
        f32 dist = vec_xz_offset(&self_point, &target, nullptr);
        bool arrived = (f64)dist < 60.0;  // 0x801515C0
        if (!arrived) {
            // 0x8014E630: the d-pad bits by side (u16), for the partner's ring_zone ^ 1
            s16 side = (s16)((u16)partner_rec()->ring_zone ^ 0x1);
            u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)side);
            if (g_ai_self->wall_dirs & dpad)  // +0x88: No Mercy's wall_dirs
                arrived = true;
        }
        if (arrived) {
            g_ai_cur_block->step = 3;
            return;
        }
        g_ai_cur_block->held = btn::CLeft;  // 2
        self_point = self_point_now();
        target = target_point();
        s32 dir = dir8_to(&self_point, &target);
        block = g_ai_cur_block;
        block->held = (u16)(block->held | dir_dpad(dir));
        return;
    }
    default:
        return;
    }
}

// N64 0x8011A5E4: a CPU AI test for a tag match (match type 0x200, not rule 0x40); 1 when all of these hold,
// else 0:
// - the opponent's ring quarter (quad_opp) is 0 for an opponent in slots 2-3, or 2 for one in slots 0-1;
// - the partner's place_action_flags has 0x10;
// - and so has the location of the opponent's own partner (slot ^ 1).
// No Mercy: ai_tag_side_check (0x8010A94C).
s32 ai_tag_corner_check() {
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (g_match_rules & match_rules::NoTag)
        return 0;
    if ((u8)g_ai_opp->slot & 0x2) {
        if (g_ai_cur_block->quad_opp != 0)
            return 0;
    } else {
        if (g_ai_cur_block->quad_opp != 2)
            return 0;
    }
    // A_AI_PARTNER: an N64 pointer to the partner's record (no host mirror yet).
    // The CPU's frame (0x800FA644) stores A_WRESTLERS + 1172 x partner slot here; the original does not check.
    u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 1172u;
    if (partner_index >= 4) WM_UNDECOMPILED("ai_tag_corner_check: A_AI_PARTNER is not a wrestler record");
    const Wrestler *partner = &g_wrestlers[partner_index];
    if (!(partner->place_action_flags & place_action_flags::OnApron))
        return 0;
    s32 opp_partner_slot = (s8)((u8)g_ai_opp->slot ^ 1);  // the opponent's partner's slot
    if ((u32)opp_partner_slot >= 4)
        WM_UNDECOMPILED("ai_tag_corner_check: opponent's slot ^ 1 out of range");  // the original does not check
    return (g_wrestlers[opp_partner_slot].place_action_flags & place_action_flags::OnApron) ? 1 : 0;
}

// N64 0x8011A6C8: AI mode 106: while the CPU is the grapple attacker (state 0x54) with grapple_flags 0x80 set, it
// holds and presses L; otherwise it goes back to mode 0 (think).
// No Mercy: ai_mode_111_lockup_rear_hold (0x8010A9F4).
void ai_mode_106_rear_lockup_l() {
    Wrestler *self = g_ai_self;
    if (self->state == state::LockupAttacker && (self->grapple_flags & grapple_flags::Rear)) {  // state 0x54: grapple attacker
        AiBlock *block = g_ai_cur_block;
        block->pressed = btn::L;  // 32
        block->held = btn::L;
        return;
    }
    // Back to mode 0 (think): step 0, sub-step 0, the opponent's state, where-class bits 0x03 cleared.
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x8011A73C: AI mode 107: as mode 106 with C-up in place of L: while the CPU is the grapple attacker
// (state 0x54) with grapple_flags 0x80 set, it holds and presses C-up; otherwise back to mode 0 (think).
// No Mercy: ai_mode_111_lockup_rear_hold (0x8010A9F4).
void ai_mode_107_rear_lockup_c_up() {
    Wrestler *self = g_ai_self;
    if (self->state == state::LockupAttacker && (self->grapple_flags & grapple_flags::Rear)) {  // state 0x54: grapple attacker
        AiBlock *block = g_ai_cur_block;
        block->pressed = btn::CUp;  // 8
        block->held = btn::CUp;
        return;
    }
    // Back to mode 0 (think).
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x8011A7B0: AI mode 108: run at a corner.
// - Step 0: meter_flags 0x02 or trait 39 (A_AI_TRAIT_39) == 2 end the mode (mode 0). Otherwise it presses
//   C-down and holds C-down with the d-pad from the opponent's corner back across the ring (0x8014E648), toward
//   the corner across from it (quarter ^ 2); when that one is not beyond 100 (block +0x50) it takes the entry of
//   quarter ^ 1, toward quarter ^ 3; step 1.
// - Step 1 waits for the run: on the rebound (state 4) step 2; running (3) sets stick_y 80; states
//   0x1C / 0x33 (28 / 51) do nothing; anything else ends the mode (mode 0).
// - Step 2: running (state 3) presses the d-pad (0xF00); the rebound (state 4) waits; else the mode ends
//   (mode 0).
// No Mercy: ai_mode_113_special_move (0x8010AA5C).
void ai_mode_108_special_move() {
    AiBlock *block = g_ai_cur_block;
    auto to_think = [&]() {
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        if ((g_ai_self->meter_flags & meter_flags::Special) || mem_s8(A_AI_TRAIT_39) == 2) {
            to_think();
            return;
        }
        u16 opp_quarter = (u16)block->quad_opp;  // lhu
        block->pressed = btn::CDown;             // 4
// +0x50: the distances to the four ring corners (f32[4], No Mercy's AI_CORNERS); the corner across
        // from the opponent's quarter. ? The index is not range-checked by the original.
        s16 across_quarter = (s16)(opp_quarter ^ 2);
        f32 across_dist;
        std::memcpy(&across_dist, (u8 *)block + 0x50 + 4 * across_quarter, 4);
        s16 run_quarter = (s16)(opp_quarter ^ 1);
        if (100.0 < (f64)across_dist)  // 0x801515C8
            run_quarter = (s16)opp_quarter;
        // 0x8014E648: the corner d-pad by quarter (u16; No Mercy A_CORNER_DPAD + 2 x (zone + 4))
        block->held = (u16)(mem_u16(A_CORNER_IN_DPAD + 2u * (u32)(s32)run_quarter) | btn::CDown);
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            block->step = (u16)(step + 1);
            return;
        }
        if (self_state < state::RunnerBump) {
            if (self_state == state::Running) {  // run
                block->stick_y = 80;
                return;
            }
        } else if (self_state == state::CornerTaunt || self_state == state::SettleAfterAnimation) {  // states 0x1C (corner taunt), 0x33 (settle)
            return;
        }
        to_think();
        return;
    }
    if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {  // run
            block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (self_state == state::RunningRopeRebound)  // run rebound
            return;
        to_think();
    }
}

// N64 0x8011A984: AI mode 109: L at a runner coming in (the duck, state 0x1D), backing off until then at times.
// - Step 0 takes the side behind the CPU, away from the opponent (dir8_to / 2, ^ 2), its distance from that side's edge
//   (230 less the point's x or z, or the point's x or z plus 230), and stores that side's d-pad (0x8014E630)
//   in a scratch halfword (0x80158990). In a match type with bits 0x20400, under 200 from the edge and on a
//   70% roll the d-pad is kept pending (pending = it), else pending is cleared (0); step 1.
// - Step 1: not standing (state 1): mode 0. Facing each other (facings over 1024 apart) and under 260
//   (perceived) holds L, L | the d-pad by attrs word +48 bit 0x80000, and ORs in the d-pad by bit 0x200000
//   on a 50% roll; step 2. Otherwise (not facing, or not that near) ends the mode unless the opponent's
//   situation is 5 or 2 (which keep the mode), and holds pending (held = pending) unless the CPU's +0x88 word
//   has its bits (pending & self +0x88 is 0).
// - Step 2 waits for state 0x1D (29): step 3; else mode 0.
// - Step 3 waits for it to end: states 51 / 29 / 81 wait; else mode 9.
// No Mercy: ai_mode_114_l_vs_runner (0x8010AC3C).
void ai_mode_109_l_vs_runner() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
        s32 side = ((s16)dir8_to(&self_point, &opp_point) / 2) ^ 2;
        // ? For a side outside 0-3 (dir8_to's 0-7 cannot give one) the original leaves f20 as its caller
        // had it; the decomp starts it at 0.
        f32 edge_dist = 0.0f;
        switch (side) {
        case ring_side::Far:
            edge_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT + 8));  // 0x801515D0
            break;
        case ring_side::Right:
            edge_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT));
            break;
        case ring_side::Near:
            edge_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT + 8) + 230.0);  // 0x801515D8
            break;
        case ring_side::Left:
            edge_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0);
            break;
        default:
            break;
        }
        // 0x8014E630: the side d-pad bits by ring zone (u16); 0x80158990: a scratch halfword holding it
        mem_w16(0x80158990, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)(s16)side));
        if ((g_match_type & (match_type::Cage | match_type::Elimination)) && (f64)edge_dist < 200.0 && (s8)chance_check(700)) {  // 0x801515E0
            AiBlock *cur = g_ai_cur_block;
            cur->pending = mem_u16(0x80158990);
            cur->step = (u16)(cur->step + 1);
            return;
        }
        AiBlock *cur = g_ai_cur_block;
        cur->pending = 0;
        cur->step = (u16)(cur->step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        if (self->state != state::Standing) {  // not standing
            block->mode = ai_mode::Think;
            block->step = 0;
            block->sub_step = 0;
            block->opp_state = (s16)g_ai_opp->state;
            block->flags = (u16)(block->flags & 0xFFFC);
            return;
        }
        s32 facing_diff = angle_diff(self->facing, g_ai_opp->facing);
        if (!(abs_i(facing_diff) < 1025)) {
            AiBlock *cur = g_ai_cur_block;
            if ((f64)cur->dist_p < 260.0) {  // 0x801515E8
                cur->held = btn::L;  // 32
                // the attrs record's word at +48 (RDRAM)
                if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::LeapRunner)
                    cur->held = (u16)(mem_u16(0x80158990) | btn::L);
                if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::LeapOrDropRunner) && (s8)chance_check(500)) {
                    AiBlock *again = g_ai_cur_block;
                    again->held = (u16)(again->held | mem_u16(0x80158990));
                }
                AiBlock *again = g_ai_cur_block;
                again->step = (u16)(again->step + 1);
                return;
            }
        }
        AiBlock *cur = g_ai_cur_block;
        s16 opp_situation = cur->sit_opp;
        if (opp_situation != 5 && opp_situation != 2) {
            cur->mode = ai_mode::Think;
            cur->step = 0;
            cur->sub_step = 0;
            cur->opp_state = (s16)g_ai_opp->state;
            cur->flags = (u16)(cur->flags & 0xFFFC);
            cur = g_ai_cur_block;
        }
        u16 pending = cur->pending;
        // self +0x88: the sides it was pushed off mask the pending d-pad
        if ((pending & g_ai_self->wall_dirs) == 0)
            cur->held = pending;
        return;
    }
    if (step == 2) {
        if (g_ai_self->state == state::DuckingRunner) {  // state 0x1D
            block->step = (u16)(step + 1);
            return;
        }
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
        return;
    }
    if (step == 3) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation)  // state 0x33 (settle)
            return;
        if (self_state < state::LyingDown) {
            if (self_state == state::DuckingRunner)  // state 0x1D
                return;
        } else if (self_state == state::CrouchAfterGetUp) {  // state 0x51
            return;
        }
        AiBlock *cur = g_ai_cur_block;
        cur->mode = ai_mode::AfterWhipDecision;  // line up and run in with a strike
        cur->step = 0;
        cur->sub_step = 0;
        cur->opp_state = (s16)g_ai_opp->state;
        cur->flags = (u16)(cur->flags & 0xFFFC);
    }
}

// N64 0x8011AD74: AI modes 110 and 111: run toward the opponent's side.
// - Step 0 presses C-down and holds C-down with the side d-pad for the opponent's ring zone (0x8014E630);
//   step 1.
// - Step 1: on the rebound (state 4) step on; running (3) holds and presses C-up in mode 110, C-right in
//   mode 111; state 0x79 waits; else the mode ends.
// - Step 2: running presses the d-pad; the rebound waits; else the mode ends.
// No Mercy: ai_mode_121_cage_climb (0x8010BCC4).
void ai_mode_110_cage_climb() {
    AiBlock *block = g_ai_cur_block;
    auto to_think = [](AiBlock *cur) {
        cur->mode = ai_mode::Think;
        cur->step = 0;
        cur->sub_step = 0;
        cur->opp_state = (s16)g_ai_opp->state;
        cur->flags = (u16)(cur->flags & 0xFFFC);
    };
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        Wrestler *o = g_ai_opp;
        block->pressed = btn::CDown;  // 4
        u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)o->ring_zone);  // the side d-pad by ring zone
        block->step = (u16)(block->step + 1);
        block->held = (u16)(dpad | btn::CDown);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            block->step = (u16)(step + 1);
            return;
        }
        if (self_state < state::RunnerBump) {
            if (self_state == state::Running) {  // run
                if (block->mode == ai_mode::CageClimbFromRun) {
                    block->pressed = btn::CUp;  // 8
                    block->held = btn::CUp;
                }
                AiBlock *cur = g_ai_cur_block;
                if (cur->mode == ai_mode::CageClimbFromRunAlternate) {
                    cur->pressed = btn::CRight;  // 1
                    cur->held = btn::CRight;
                }
                return;
            }
        } else if (self_state == state::DropDown) {  // state 0x79
            return;
        }
        to_think(g_ai_cur_block);
        return;
    }
    if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {  // run
            block->pressed = btn::DPad;  // 0xF00
            return;
        }
        if (self_state == state::RunningRopeRebound)  // run rebound
            return;
        to_think(block);
    }
}

// N64 0x8011AF0C: AI mode 112: from standing, get within 180 of the middle along the opponent's side, then C-right.
// - Step 0, standing (state 1): for the opponent in ring zone 0 / 2 holds d-pad left beyond x 180, right
//   below x -180; in zone 1 / 3 d-pad down beyond z 180, up below z -180; within those limits steps on
//   (another zone: nothing).
// - Step 1, standing: presses C-right and holds C-right with the side d-pad for the opponent's zone
//   (0x8014E630); state 0xAB waits; else the mode ends.
// No Mercy: ai_mode_123_walk_to_edge_then_c_right (0x8010BE00).
void ai_mode_112_walk_to_edge_then_c_right() {
    AiBlock *block = g_ai_cur_block;
    auto to_think = [&]() {
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    };
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        if (g_ai_self->state != state::Standing) {  // not standing
            to_think();
            return;
        }
        s16 zone = g_ai_opp->ring_zone;
        if (zone == ring_side::Right || zone == ring_side::Left) {
            f32 z = mem_f32(A_AI_SELF_POINT + 8);
            if (180.0 < (f64)z) {  // 0x80151600
                g_ai_cur_block->held = btn::DDown;  // 1024
                return;
            }
            if ((f64)z < -180.0) {  // 0x80151608
                g_ai_cur_block->held = btn::DUp;  // 2048
                return;
            }
        } else if (zone == ring_side::Far || zone == ring_side::Near) {
            f32 x = mem_f32(A_AI_SELF_POINT);
            if (180.0 < (f64)x) {  // 0x801515F0
                g_ai_cur_block->held = btn::DLeft;  // 512
                return;
            }
            if ((f64)x < -180.0) {  // 0x801515F8
                g_ai_cur_block->held = btn::DRight;  // 256
                return;
            }
        } else {
            return;
        }
        AiBlock *cur = g_ai_cur_block;
        cur->step = (u16)(cur->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Standing) {  // standing
            block->pressed = btn::CRight;  // 1
            block->held = (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)g_ai_opp->ring_zone) | btn::CRight);
            return;
        }
        if (self_state == state::CageShake)  // state 0xAB
            return;
        to_think();
    }
}

// N64 0x8011B6B8: AI mode 119: standing (state 1), presses C-up and holds d-pad down; in state 0x7A it waits;
// otherwise back to mode 0 (think).
// No Mercy: ai_mode_130_c_up_down (0x8010C434).
void ai_mode_119_c_up_down() {
    s16 self_state = g_ai_self->state;
    if (self_state == state::Standing) {  // standing
        AiBlock *block = g_ai_cur_block;
        block->pressed = btn::CUp;  // 8
        block->held = btn::DDown;   // 1024
        return;
    }
    if (self_state == state::ClimbOnto)  // state 0x7A
        return;
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;
    block->step = 0;
    block->sub_step = 0;
    block->opp_state = (s16)g_ai_opp->state;
    block->flags = (u16)(block->flags & 0xFFFC);
}

// N64 0x8011B72C: AI mode 120: step 0 waits until the height difference to the opponent (block +0x3C) is
// under 40, then holds R and steps on; step 1 ends the mode unless the CPU is in state 0x4F.
// No Mercy: ai_mode_131_block_when_level (0x8010C48C).
void ai_mode_120_block_when_level() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        if ((f64)block->height_diff < 40.0) {  // 0x80151638
            block->held = btn::R;  // 16
            block->step = (u16)(block->step + 1);
        }
        return;
    }
    if (step == 1) {
        if (g_ai_self->state == state::Blocking)  // state 0x4F
            return;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    }
}

// N64 0x8011B7D0: AI mode 121: step 0 holds B and steps on; step 1 ends the mode unless the CPU is in state
// 0xB2.
// No Mercy: ai_mode_132_strike_from_cage_wall (0x8010C51C).
void ai_mode_121_strike_from_cage_wall() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        block->held = btn::B;  // 0x4000
        block->step = (u16)(block->step + 1);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state == state::CageWallStrike)  // state 0xB2
            return;
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)g_ai_opp->state;
        block->flags = (u16)(block->flags & 0xFFFC);
    }
}

// N64 0x8011B854: AI mode 122: answer the opponent going over the ropes (state 0x7B).
// - Step 0: with the opponent in state 0x7B, the mode timer is set to the frames left in his animation less 6
//   less the CPU's count at 0x8016EAE4 (120 bytes a slot), step 1; otherwise the mode ends.
// - Step 1 counts the timer down; when it goes negative it holds B and steps on; until then, beyond 130
//   (block +0x44) it holds the d-pad toward the opponent (0x8014E670 by dir8_to's direction).
// - Step 2: state 0x22 holds B; state 0x23 / 0x27 wait; else the mode ends.
// No Mercy: ai_mode_115_timed_follow_up_strike (0x8010AEDC).
void ai_mode_122_timed_follow_up_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = (s16)block->step;  // lh
    if (step == 0) {
        Wrestler *o = g_ai_opp;
        if (o->state == state::KnockedOverTopRope) {  // state 0x7B: over the ropes
            u16 frames = (u16)o->anim_frames_left;  // lhu
            block->mode_timer = frames;  // ? stored here and again below, as the asm does
            Wrestler *self = g_ai_self;
            // 0x8016EAE4: the CPU list block (0x8016EAE0, 120 bytes a slot) +4, u16
            u16 reach_frames = mem_u16(A_AI_MOVE_REACH_FRAMES + 120u * (u32)(s32)self->slot);
            block->step = (u16)(block->step + 1);
            block->mode_timer = (u16)(frames - 6 - reach_frames);
            return;
        }
        block->mode = ai_mode::Think;
        block->step = 0;
        block->sub_step = 0;
        block->opp_state = (s16)o->state;
        block->flags = (u16)(block->flags & 0xFFFC);
        return;
    }
    if (step == 1) {
        u16 timer = (u16)(block->mode_timer - 1);
        block->mode_timer = timer;
        if ((s16)timer < 0) {
            block->held = btn::B;  // 0x4000
            block->step = (u16)(block->step + 1);
            return;
        }
        if (130.0 < (f64)block->dist) {  // 0x80151640
            // A_AI_SELF_POINT / A_AI_OPP_POINT: the perceived points (RDRAM), copied to host temporaries.
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
            s16 dir = (s16)dir8_to(&self_point, &opp_point);
            // 0x8014E670: the d-pad by direction (u16 per dir8_to's 0-7)
            g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)dir);
        }
        return;
    }
    if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::StrongStrike)  // state 0x23
            return;
        if (self_state < state::StrikeAtRunner) {
            if (self_state == state::Strike) {  // state 0x22
                block->held = btn::B;  // 0x4000
                return;
            }
        } else if (self_state == state::WeaponSwingHard) {  // state 0x27
            return;
        }
        AiBlock *cur = g_ai_cur_block;
        cur->mode = ai_mode::Think;
        cur->step = 0;
        cur->sub_step = 0;
        cur->opp_state = (s16)g_ai_opp->state;
        cur->flags = (u16)(cur->flags & 0xFFFC);
    }
}

// N64 0x8011BA28: AI mode 123: a run off the ropes into a running B attack. The CPU holds C-down while
// running (state 3) and counts its rope rebounds (state 4) through the steps; on the third run, with the
// opponent within body distance, it presses and holds B, and waits out the attack (state 0x6D) and what
// follows it. Any state it does not expect drops it back to mode 0.
// - Step 0: rebound -> step 1; running or state 0xBA (run to side) -> hold C-down.
// - Steps 1 / 3: running -> hold C-down, next step; rebound -> wait.
// - Step 2: rebound -> step 3; running or states 0xA2 / 0xA3 (leaps over a downed wrestler) -> hold C-down.
// - Step 4: rebound -> step 5; running with dist < body_dist -> B pressed and held; state 0x6D -> step 6.
// - Step 5: running -> press the whole d-pad (0xF00); rebound -> wait.
// - Step 6: states 0x33 / 0x51 / 0x6D wait; standing (1) waits while ai_finisher_check says so.
// No Mercy: ai_mode_116_run_ropes (0x8010B004).
void ai_mode_123_run_ropes() {
    // Back to mode 0, as the original writes it: mode, step 0, sub-step 0, the opponent's state, where bits
    // 0x03 cleared.
    auto reset_mode = []() {
        g_ai_cur_block->mode = ai_mode::Think;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)g_ai_opp->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
    };
    s16 self_state;
    // The step is read signed (lh) and range-checked unsigned against 7: only 0..6 dispatch.
    switch ((s16)g_ai_cur_block->step) {
    case 0:
        self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else if (self_state == state::Running || self_state == state::RunToSidePoint) {  // run / run to side
            g_ai_cur_block->held = btn::CDown;
        } else {
            reset_mode();
        }
        return;
    case 1:
    case 3:
        self_state = g_ai_self->state;
        if (self_state == state::Running) {  // run
            g_ai_cur_block->held = btn::CDown;
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else if (self_state != state::RunningRopeRebound) {  // not a run rebound
            reset_mode();
        }
        return;
    case 2:
        self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else if (self_state == state::Running ||
                   (self_state >= state::LeapOverDownedOpponent && self_state < state::RunningGrappleAttacker)) {  // run / leaps
            g_ai_cur_block->held = btn::CDown;
        } else {
            reset_mode();
        }
        return;
    case 4:
        self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {  // run rebound
            g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        } else if (self_state < state::RunnerBump) {
            if (self_state != state::Running) {  // not running
                reset_mode();
                return;
            }
            // Running and the opponent within body distance (f32 compare): B, pressed and held.
            if (g_ai_cur_block->dist < g_ai_cur_block->body_dist) {
                g_ai_cur_block->pressed = btn::B;
                g_ai_cur_block->held = btn::B;
            }
        } else if (self_state == state::RunningGroundAttack) {  // 0x6D: the running ground attack
            g_ai_cur_block->step = 6;
        } else {
            reset_mode();
        }
        return;
    case 5:
        self_state = g_ai_self->state;
        if (self_state == state::Running) {  // run
            g_ai_cur_block->pressed = btn::DPad;  // ? all four d-pad bits at once (0xF00), as the original writes
        } else if (self_state != state::RunningRopeRebound) {  // not a run rebound
            reset_mode();
        }
        return;
    case 6:
        self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation || self_state == state::CrouchAfterGetUp || self_state == state::RunningGroundAttack)  // 0x33 settle, 0x51 crouch after get-up, 0x6D attack
            return;
        if (self_state == state::Standing && (s8)ai_finisher_check() != 0)  // standing: the finisher check took over
            return;
        reset_mode();
        return;
    default:
        return;
    }
}

// N64 0x8011BC94: AI mode 124: run along the apron to a point on the CPU's side, then climb into
// the ring (state 0x7A) with the d-pad and C-up. The target point is written to 0x80158998 (x) /
// 0x801589A0 (z): 150 past the partner's opponent (A_AI_PARTNER_OPP) the way it runs, 265 out on the other axis.
// - Step 0: pending = 0x8014E638[ring_zone], held = 0x8014DE0C[ring_zone] | C-down (run); the target
//   point by ring_zone 0..3; next step.
// - Step 1: running: within 50 of the point, press the d-pad; mode_timer = 100; next step. Else mode 0.
// - Step 2: running: the same d-pad press within 50. Standing: count mode_timer down (below 0: mode 0);
//   while illegal_man_may_be_in_ring says so, press C-up and hold 0x8014E638[ring_zone]. State 0x33 waits, 0x7A ->
//   step 3; anything else mode 0.
// - Step 3: states 0x33 / 0x7A wait. Standing: with the opponent's role_flags 0x08, ai_press_focus_switch;
//   else mode 60 (run) when dist_p > 170, otherwise mode 0. Anything else mode 0.
// No Mercy: ai_mode_118_apron_walk_to_tag (0x8010B544).
void ai_mode_124_apron_run_and_climb_in() {
    auto reset_mode = []() {
        g_ai_cur_block->mode = ai_mode::Think;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
        g_ai_cur_block->opp_state = (s16)g_ai_opp->state;
    };
    // 0x80158998 / 0x801589A0: the target point's x and z (a Vec3 at 0x80158998, y not written here).
    const u32 kTargetX = 0x80158998;
    const u32 kTargetZ = 0x801589A0;
    s16 step = (s16)g_ai_cur_block->step;  // read signed (lh)
    s16 self_state;
    if (step == 0) {
        Wrestler *self = g_ai_self;
        // Per ring_zone u16 tables (RDRAM): the pending and held buttons.
        g_ai_cur_block->pending = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)self->ring_zone);
        g_ai_cur_block->held = (u16)(mem_u16(0x8014DE0C + 2u * (u32)(s32)self->ring_zone) | btn::CDown);
        // A_AI_PARTNER_OPP: an N64 pointer into the wrestler records.
        u32 partner_opp_index = (mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 1172u;
        switch (self->ring_zone) {
        case ring_side::Far: {
            if (partner_opp_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER_OPP outside g_wrestlers");  // the original does not check
            Wrestler *partner_opp = &g_wrestlers[partner_opp_index];
            f64 x = (f64)partner_opp->point_120.x - 150.0;
            mem_wf32(kTargetZ, 265.0f);
            mem_wf32(kTargetX, (f32)x);
            break;
        }
        case ring_side::Right: {
            if (partner_opp_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER_OPP outside g_wrestlers");  // the original does not check
            Wrestler *partner_opp = &g_wrestlers[partner_opp_index];
            mem_wf32(kTargetX, 265.0f);
            f64 z = (f64)partner_opp->point_120.z - 150.0;
            mem_wf32(kTargetZ, (f32)z);
            break;
        }
        case ring_side::Near: {
            if (partner_opp_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER_OPP outside g_wrestlers");  // the original does not check
            Wrestler *partner_opp = &g_wrestlers[partner_opp_index];
            f64 x = (f64)partner_opp->point_120.x + 150.0;
            mem_wf32(kTargetZ, -265.0f);
            mem_wf32(kTargetX, (f32)x);
            break;
        }
        case ring_side::Left: {
            if (partner_opp_index >= 4) WM_UNDECOMPILED("A_AI_PARTNER_OPP outside g_wrestlers");  // the original does not check
            Wrestler *partner_opp = &g_wrestlers[partner_opp_index];
            mem_wf32(kTargetX, -265.0f);
            f64 z = (f64)partner_opp->point_120.z + 150.0;
            mem_wf32(kTargetZ, (f32)z);
            break;
        }
        default:
            break;
        }
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        if (g_ai_self->state != state::Running) {  // not running
            reset_mode();
            return;
        }
        // A_AI_SELF_POINT and the target point (RDRAM), copied to host temporaries.
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
        Vec3 target = {mem_f32(kTargetX), mem_f32(kTargetX + 4), mem_f32(kTargetZ)};
        f32 distance = vec_xz_offset(&self_point, &target, nullptr);
        if ((f64)distance < 50.0)
            g_ai_cur_block->pressed = btn::DPad;  // ? all four d-pad bits (0xF00), as the original writes
        g_ai_cur_block->mode_timer = 100;
        g_ai_cur_block->step = (u16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 2) {
        Wrestler *self = g_ai_self;
        self_state = self->state;
        if (self_state == state::Running) {  // run
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
            Vec3 target = {mem_f32(kTargetX), mem_f32(kTargetX + 4), mem_f32(kTargetZ)};
            f32 distance = vec_xz_offset(&self_point, &target, nullptr);
            if ((f64)distance < 50.0)
                g_ai_cur_block->pressed = btn::DPad;  // ? 0xF00, as above
            return;
        }
        if (self_state < state::RunningRopeRebound) {
            if (self_state != state::Standing) {  // not standing
                reset_mode();
                return;
            }
            // Standing: give up when mode_timer runs out (the decremented value, signed, below 0).
            g_ai_cur_block->mode_timer = (u16)(g_ai_cur_block->mode_timer - 1);
            if ((s16)g_ai_cur_block->mode_timer < 0) {
                reset_mode();
                return;
            }
            if ((s8)illegal_man_may_be_in_ring(self->slot) == 0)
                return;
            g_ai_cur_block->pressed = btn::CUp;
            g_ai_cur_block->held = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)g_ai_self->ring_zone);
            return;
        }
        if (self_state == state::SettleAfterAnimation)  // 0x33 settle
            return;
        if (self_state == state::ClimbOnto) {  // 0x7A climb onto
            g_ai_cur_block->step = (u16)(step + 1);
            return;
        }
        reset_mode();
        return;
    }
    if (step == 3) {
        self_state = g_ai_self->state;
        if (self_state == state::SettleAfterAnimation || self_state == state::ClimbOnto)  // 0x33 settle / 0x7A climb onto
            return;
        if (self_state != state::Standing) {  // not standing
            reset_mode();
            return;
        }
        Wrestler *o = g_ai_opp;
        if (o->role_flags & role_flags::Legal) {
            ai_press_focus_switch();
            return;
        }
        // Far from the opponent: run (mode 60); else mode 0.
        if (170.0 < (f64)g_ai_cur_block->dist_p)
            g_ai_cur_block->mode = ai_mode::RunInDirection;  // ai_mode_60_run
        else
            g_ai_cur_block->mode = ai_mode::Think;
        g_ai_cur_block->step = 0;
        g_ai_cur_block->sub_step = 0;
        g_ai_cur_block->opp_state = (s16)o->state;
        g_ai_cur_block->flags = (u16)(g_ai_cur_block->flags & 0xFFFC);
        return;
    }
}
}  // namespace wm2000
