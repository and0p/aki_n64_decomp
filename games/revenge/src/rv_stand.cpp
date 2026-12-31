// rv_stand.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_stand.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x8009DD60: state 0x01, standing: the head look, the match-over exits, the lost-fall, illegal-man and
// in-ring-only (rule 0x04) exits, then health and spirit upkeep, the walk and the standing inputs in order.
// No Mercy: state_01_standing (0x800E5EB8).
// - Match over (0x800FADCF 0x40): flags_lo 0x4000 goes to the taunt (0x17) with 0x40, then (no return)
//   from the apron into the ring (0x61) with 0x80, and on the floor to 0x17 (rule 0x100) or 0x70; else the turn
//   (flags_lo 0x140) and walk_step with no buttons.
// - No elimination-entry scan, no weapon release, no cage or ladder inputs, no weapon grab but the
//   crowd's (input_crowd_weapon); C-left is input_flip_opponent.
// - flags_lo 0x8000 sets 0x10000 before opponent_switch_nearest (No Mercy's opponent_switch_nearest).
// - Rule 0x04 with the floor (0x100) leaves to 0x70 (singles with 0x200, or teams).
// - flags_lo 0x03 without illegal_check leaves the ring (0x90) or the apron.
// - The inputs at the ropes / apron and the crowd-weapon input are gated by walk_step's two halves.
// In order:
// - flags_hi 0x1000 (head look); the match-over branch (above).
// - flags_lo 0x8000 (out): 0x10000 too; opponent_switch_nearest(w, pressed) ends the frame.
// - Out: in the ring 0x82 (leave after the fall); on the apron off it (dir = ring_zone, 0x60).
// - stand_flags_update: 0x7E. Rule 0x04 on the floor: 0x70.
// - flags_lo 0x03 without illegal_check: in the ring 0x90, on the apron off it (0x60).
// - flags_lo 0x10: the inputs cleared. Rule 0x400 on the floor without 0x8000: flags_hi 0x10, flags_lo
//   0x800, the inputs cleared.
// - Turn toward the opponent (flags_lo 0x140), the counters reset, health_regen, spirit_update,
//   tag_reach_flags_update, walk_step; pushed off a side (low half): input_apron_dpad, climb, apron moves, C-up;
//   off the barrier (high half): the crowd weapon; then run, R, A, B, L, flip, tag, stick.
void state_01_standing() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::HeadLook;  // head look (flags_lo or 0)
    if (mem_u8(0x800FADCF) & match_flags1::MatchOver) {  // the match is over (No Mercy's g_match_flags[1] 0x40)
        if (w->flags_lo & flags_lo::WonFall) {
            if (w->flags_lo & flags_lo::InRing)  // in the ring
                wrestler_set_state_now(w, state::Taunt);  // 0x17
            // ? no return after the taunt: the apron and floor tests below still run on the re-read flags.
            w = g_cur_wrestler;
            if (w->flags_lo & flags_lo::OnApron) {  // on the apron
                w->dir = w->ring_zone;
                wrestler_set_state_now(w, state::ClimbOnto);  // 0x61
                w = g_cur_wrestler;
            }
            if (!(w->flags_lo & flags_lo::OnFloor))  // not on the floor
                return;
            // lhu of the upper half of g_match_rules
            if ((u16)(g_match_rules >> 16) & (match_rules::FallsCountAnywhere >> 16)) {
                wrestler_set_state_now(w, state::Taunt);  // 0x17
                return;
            }
            wrestler_set_state_now(w, state::WalkToClimb);  // 0x70
            return;
        }
        if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // in the ring or on the floor
            // the angle to the opponent; on arrival flags_hi 0x1
            wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_hi::FaceOpponent << 32);
        // 0x800F9B0C: the f32 distance to the opponent, passed as walk_step's 5th parameter (an f32 in the
        // original, forwarded to anim_pick, which moves it to f20; rv_walk declares it s32, so its
        // bits are passed).
        walk_step(g_cur_wrestler, g_cur_opponent, 0, 0, mem_s32(A_OPP_DISTANCE));
        return;
    }
    if (w->flags_lo & flags_lo::Out)  // out (No Mercy's end_flags Out)
        w->flags_lo |= flags_lo::OutSettled;
    if (opponent_switch_nearest(g_cur_wrestler, g_cur_pressed))  // No Mercy's opponent_switch_nearest
        return;
    w = g_cur_wrestler;
    if (w->flags_lo & flags_lo::Out) {
        if (w->flags_lo & flags_lo::InRing) {  // in the ring
            wrestler_set_state_now(w, state::LeaveAfterFall);  // 0x82
            return;
        }
        if (w->flags_lo & flags_lo::OnApron)  // on the apron
            goto off_apron;
    }
    if (stand_flags_update(g_cur_wrestler)) {
        wrestler_set_state_now(g_cur_wrestler, state::IllegalManReturn);  // 0x7E
        return;
    }
    if ((u16)(g_match_rules >> 16) & (match_rules::InRingOnly >> 16)) {
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::OnFloor) {  // on the floor
            u16 type_upper = (u16)(g_match_type >> 16);  // lhu of the upper half of g_match_type
            if ((type_upper & (match_type::Singles >> 16)) && (w->flags_lo & flags_lo::Legal)) {  // singles
                wrestler_set_state_now(w, state::WalkToClimb);  // 0x70
                return;
            }
            if ((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) {  // teams (read again)
                wrestler_set_state_now(g_cur_wrestler, state::WalkToClimb);  // 0x70
                return;
            }
        }
    }
    w = g_cur_wrestler;
    if ((w->flags_lo & flags_lo::Spare) && !illegal_check(w)) {
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::InRing) {  // in the ring
            wrestler_set_state_now(w, state::IllegalManLeave);  // 0x90
            return;
        }
        if (w->flags_lo & flags_lo::OnApron)  // on the apron
            goto off_apron;
    }
    if (g_cur_wrestler->flags_lo & flags_lo::NextEntrantPending) {  // no inputs this frame
        g_cur_buttons = 0;
        g_cur_pressed = 0;
        mem_w8(A_CUR_STICK_PUSHED, 0);  // the s8 input byte (No Mercy's ctx->stick_pushed)
    }
    if ((u16)(g_match_rules >> 16) & (match_rules::OverTheTop >> 16)) {  // over the top
        w = g_cur_wrestler;
        if ((w->flags_lo & flags_lo::OnFloor) && !(w->flags_lo & flags_lo::Out)) {  // on the floor, not out
            w->flags_hi |= flags_hi::Busy;          // busy
            w->flags_lo |= flags_lo::OverTheTop;  // over the top
            g_cur_buttons = 0;
            g_cur_pressed = 0;
            mem_w8(A_CUR_STICK_PUSHED, 0);
        }
    }
    w = g_cur_wrestler;
    if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // in the ring or on the floor
        wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_hi::FaceOpponent << 32);
    w = g_cur_wrestler;
    wf<u16>(w, 0x40) = 0;  // the down count (No Mercy's down_count)
    // s16 per slot at 0x800F9D08 (No Mercy's hop_overs); the slot is not checked.
    mem_w16(A_HOP_COUNT + 2 * (s32)(s8)g_cur_slot, 0);
    w->runner_slot = -1;  // No Mercy's leap_over_slot
    health_regen(g_cur_wrestler, 1);
    spirit_update(g_cur_wrestler, g_cur_opponent, 1);
    tag_reach_flags_update(g_cur_wrestler);
    {
        // walk_step returns keep_in_bounds' sides, as d-pad bits: the ones the wrestler was pushed off this
        // frame. Low half: the ropes, the apron's edges, or on the floor the ring's side. High half: on the
        // floor, the barrier's sides (the crowd weapon).
        u32 walked = walk_step(g_cur_wrestler, g_cur_opponent, g_cur_buttons, 0, mem_s32(A_OPP_DISTANCE));
        u16 walls = (u16)(walked & 0xFFFF);
        if (walls != 0) {
            if ((u8)input_apron_dpad(g_cur_wrestler, g_cur_buttons, walls, 1))
                return;
            if (input_climb_turnbuckle(g_cur_wrestler, g_cur_opponent, g_cur_pressed, g_cur_buttons, mem_s8(A_CUR_STICK_PUSHED), walls))
                return;
            if (input_apron_moves(g_cur_wrestler, g_cur_opponent, g_cur_buttons, g_cur_pressed, walls))
                return;
            if (input_c_up(g_cur_wrestler, g_cur_buttons, g_cur_pressed, walls))
                return;
        }
        if ((walked >> 16) != 0) {
            if (input_crowd_weapon(g_cur_wrestler, g_cur_buttons, g_cur_pressed, (u16)(walked >> 16)))
                return;
        }
    }
    if (input_run(g_cur_wrestler, g_cur_buttons))
        return;
    // the distance to the opponent
    if (input_r(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)))
        return;
    // 0x800F9B08: the opponent record (dx, distance, dz, angle at 0x800F9B08..0x800F9B14), by address.
    if (input_a(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_b(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_l(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_flip_opponent(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_tag(g_cur_wrestler, g_cur_buttons, g_cur_pressed))
        return;
    input_stick(g_cur_wrestler, g_cur_opponent, mem_s8(A_CUR_STICK_PUSHED));
    return;

off_apron:
    // The original reads ring_zone / dir through g_cur_wrestler and passes g_cur_wrestler_b (0x800FAF5C),
    // the second copy of the same pointer.
    w = g_cur_wrestler;
    w->dir = w->ring_zone;
    wrestler_set_state_now(w, state::DropDown);  // 0x60 (off the apron)
}

// N64 0x8009F774: on the apron, dodging back while holding the ropes (4253), then standing.
// No Mercy: state_09_apron_dodge (0x800E638C). No difference found (animation 4253 here).
void state_09_apron_dodge() {
    Wrestler *w = g_cur_wrestler;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    tag_reach_flags_update(g_cur_wrestler);
    w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 4253, 2);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_state_now(w, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800A01B0: state 0x17, taunts and the post-match pose.
// No Mercy: state_1B_taunt (0x800E67F0).
// - Revenge has no weapon taunt, no call_flags dpad taunt, no spirit_update roll, no random switch and
//   no apron-line slide scale.
// - The moves are 189 / 190 (the special taunt) / 193 (double) / 194 (apron) / 191 / 195, chosen by
//   flags_lo 0x40000 (start the special: scratch_flags 0x01, flags_lo 0x80000, taunt_stir_check on the
//   opponent), 0x80000 and 0x01 and the partner's flags_hi 0x10000000.
// - The stick-down crouch is tested before the moves (and on the apron skipped) with
//   |angle_diff(2048, stick)| < 170.
// - The animation comes from move_anim_id, move_stat_count(w, 63 / 0) replaces aux_timer,
//   taunt_hold_opponent and taunt_stir_check are No Mercy's functions of the same names.
// - The end of a taunt: apply_damage(w, w, o) (No Mercy's hit_move_copy / spirit_exchange) unless self
//   is on the floor and the opponent is not, taunt_stir_check, then move_use_count; no anim+1 second part.
// By step:
// - Step 0: match over: weapon_release, 0x800FADCF 0x20, step 4. Off the apron the stick pointing
//   down (2048, within 169) goes to step 7. flags_lo 0x40000: the special taunt (194 apron / 190), counter
//   0x01, move_stat_count 63, taunt_hold_opponent, step 1. Else the move (190 / 194 with 0x80000; with
//   flags_lo 0x01 194 on the apron, else 190 / 189 by the partner's and its opponent's flags_hi 0x10000000;
//   else 194 / 189), a tag partner in the taunt on the same move within 10 frames makes it a double taunt
//   (193 with flags_lo 0x01, else the partner's move from the partner); the stick angle kept per slot
//   (0x800EB3F0), move_stat_count 0, step 1.
// - Step 1: on the apron flags_hi 0x08000000. Off it, in the first 7 frames with the stick pushed 1537 or
//   more off the start angle (not with counter 0x01 or an opponent with flags_lo 0x01): the opponent's own
//   taunt, its 190 / 189 by its 0x80000, counter 0x01. Inputs (run, R, A, B, L; all but A then
//   apron_line_snap). The slide and bounds (4.0); at the animation's end the hit, taunt_stir_check,
//   anim_end_apply, stand (4237 from the apron line), move_use_count.
// - Steps 2 / 3: move 191 (posing mode 1) the same way (R on pressed), ending in 0x2B.
// - Steps 4-6: the post-match pose (move 195); count_timer 30 sets 0x800FABD8 0x04 for the fall winner
//   (0x800FABDC); at its end a 195 - length (or 15) countdown with anim_pick 12; reaching 0 with
//   0x800FABD8 0x100 sets 0x01 and clears 0x800FADCF 0x20; floored at -30.
// - Steps 7 / 8: 4025 (flags_hi 0x10), then back to step 2.
void state_17_taunt() {
    tag_reach_flags_update(g_cur_wrestler);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if (mem_u8(0x800FADCF) & match_flags1::MatchOver) {  // the match is over
            weapon_release(g_cur_wrestler);
            // the post-match pose (No Mercy's PostMatchPose)
            mem_w8(0x800FADCF, (u8)(mem_u8(0x800FADCF) | match_flags1::PostMatchPose));
            g_cur_wrestler->state_step = 4;
            return;
        }
        w = g_cur_wrestler;
        if (!(w->flags_lo & flags_lo::OnApron)) {  // not on the apron
            // The stick (s16 at 0x800FABD4 / 0x800FAF9E, No Mercy's stick_x / stick_y) pointing down.
            s32 stick = vec_xz_angle((f32)mem_s16(A_CUR_STICK_X), (f32)mem_s16(A_CUR_STICK_Y));
            if (abs_i(angle_diff(2048, stick)) < 170) {
                g_cur_wrestler->state_step = 7;
                return;
            }
        }
        w = g_cur_wrestler;
        s32 move_id;
        if (w->flags_lo & flags_lo::Special) {  // start the special taunt
            w->flags_lo = (w->flags_lo & ~flags_lo::Special) | flags_lo::FinisherMode;
            w->scratch_flags |= 1;
            s16 anim;
            if (w->flags_lo & flags_lo::OnApron) {  // on the apron
                wrestler_start_move(w, (s8)g_cur_slot, 194);
                anim = move_anim_id(g_cur_wrestler, 0);
            } else {
                wrestler_start_move(w, (s8)g_cur_slot, 190);
                anim = move_anim_id(g_cur_wrestler, 0);
                taunt_stir_check(g_cur_wrestler, g_cur_opponent);  // No Mercy's taunt_stir_check
            }
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            move_stat_count(g_cur_wrestler, 63);
            taunt_hold_opponent(g_cur_wrestler, g_cur_opponent);  // No Mercy's taunt_hold_opponent
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        if (w->flags_lo & flags_lo::FinisherMode) {  // the special taunt on
            move_id = (w->flags_lo & flags_lo::OnApron) ? 194 : 190;
        } else if (w->flags_lo & flags_lo::RingsideAlly) {
            if (w->flags_lo & flags_lo::OnApron) {
                move_id = 194;
            } else {
                Wrestler *partner = g_cur_partner;
                move_id = (partner->flags_hi & flags_hi::HitFlash) ? 190 : 189;
                s8 partner_opponent = g_cur_partner->opponent;
                // the original does not check
                if ((u32)(s32)partner_opponent >= 4) RV_UNDECOMPILED("state_17_taunt: partner's opponent out of range");
                if (g_wrestlers[partner_opponent].flags_hi & flags_hi::HitFlash)
                    move_id = 189;
            }
        } else {
            move_id = (w->flags_lo & flags_lo::OnApron) ? 194 : 189;
        }
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, (s16)move_id);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        w = g_cur_wrestler;
        if (!(w->flags_lo & flags_lo::OnApron)) {  // not on the apron: a tag partner taunting the same move
            Wrestler *partner = g_cur_partner;
            if ((s8)w->slot != (s8)partner->slot && !(partner->flags_lo & flags_lo::RingsideAlly) && partner->state == state::Taunt &&
                partner->anim_frame < 10) {
                if (w->flags_lo & flags_lo::RingsideAlly) {
                    wrestler_start_move(w, (s8)w->slot, 193);  // the double taunt
                    anim = move_anim_id(g_cur_wrestler, 0);
                } else if (partner->move_num == move_id) {
                    wrestler_start_move(w, w->partner, partner->move_num);
                    anim = move_anim_id(g_cur_wrestler, 0);
                }
            }
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        // The stick angle the taunt started with, s32 per slot at 0x800EB3F0 (No Mercy's A_TAUNT_ANGLE).
        s32 stick = vec_xz_angle((f32)mem_s16(A_CUR_STICK_X), (f32)mem_s16(A_CUR_STICK_Y));
        mem_w32(0x800EB3F0 + 4 * (s32)(s8)g_cur_slot, (u32)stick);
        move_stat_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1: {
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::OnApron)  // on the apron
            w->flags_hi |= flags_hi::ApronLine;  // on the apron line (No Mercy's pose_flags ApronLine)
        Wrestler *o = g_cur_opponent;
        w = g_cur_wrestler;
        if (!(o->flags_lo & flags_lo::RingsideAlly) && !(w->scratch_flags & 1) && !(w->flags_lo & flags_lo::OnApron) && w->anim_frame < 7 &&
            mem_s8(A_CUR_STICK_PUSHED) != 0) {
            s32 stick = vec_xz_angle((f32)mem_s16(A_CUR_STICK_X), (f32)mem_s16(A_CUR_STICK_Y));
            if (abs_i(angle_diff(mem_s32(0x800EB3F0 + 4 * (s32)(s8)g_cur_slot), stick)) >= 1537) {
                s32 move_id = (g_cur_opponent->flags_lo & flags_lo::FinisherMode) ? 190 : 189;
                wrestler_start_move(g_cur_wrestler, (s8)g_cur_opponent->slot, (s16)move_id);
                s16 anim = move_anim_id(g_cur_wrestler, 0);
                wrestler_set_anim(g_cur_wrestler, anim, 3);
                g_cur_wrestler->scratch_flags |= 1;
            }
        }
        if (input_run(g_cur_wrestler, g_cur_buttons) ||
            input_r(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE))) {
            apron_line_snap(g_cur_wrestler);
            return;
        }
        if (input_a(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
            return;
        if (input_b(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) ||
            input_l(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL)) {
            apron_line_snap(g_cur_wrestler);
            return;
        }
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        // The hit unless self is on the floor (flags_lo 0x100) and the opponent is not.
        if (!(w->flags_lo & flags_lo::OnFloor) || (g_cur_opponent->flags_lo & flags_lo::OnFloor))
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        taunt_stir_check(g_cur_wrestler, g_cur_opponent);  // No Mercy's taunt_stir_check
        anim_end_apply(g_cur_wrestler);
        if (apron_line_snap(g_cur_wrestler)) {
            wrestler_set_state(g_cur_wrestler, state::Standing);
            wrestler_set_anim(g_cur_wrestler, 4237, 2);
        } else {
            wrestler_set_state_now(g_cur_wrestler, state::Standing);
        }
        move_use_count(g_cur_wrestler);
        return;
    }
    case 2: {
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 191);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        move_stat_count(g_cur_wrestler, 0);
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::Special) {  // start the special taunt
            w->flags_lo = (w->flags_lo & ~flags_lo::Special) | flags_lo::FinisherMode;
            taunt_hold_opponent(w, g_cur_opponent);  // No Mercy's taunt_hold_opponent
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        if (input_run(g_cur_wrestler, g_cur_buttons))
            return;
        if (input_r(g_cur_wrestler, g_cur_opponent, g_cur_pressed, mem_f32(A_OPP_DISTANCE)))  // pressed, not held
            return;
        if (input_a(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
            return;
        if (input_b(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
            return;
        if (input_l(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
            return;
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        if (!(w->flags_lo & flags_lo::OnFloor) || (g_cur_opponent->flags_lo & flags_lo::OnFloor))
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B
        taunt_stir_check(g_cur_wrestler, g_cur_opponent);  // No Mercy's taunt_stir_check
        move_use_count(g_cur_wrestler);
        return;
    case 4: {
        w = g_cur_wrestler;
        wrestler_start_move(w, (s8)w->slot, 195);  // the post-match pose
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        w = g_cur_wrestler;
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 5: {
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer + 1);
        // 0x800FABDC: the s8 fall winner (No Mercy's A_FALL_WINNER); 0x800FABD8: No Mercy's g_frame_bits.
        if ((s16)w->count_timer == 30 && (s8)w->slot == mem_s8(A_FALL_WINNER))
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | frame_bits::RecordStopped);  // the recording stops
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s32 length = w->anim_player[4];  // lbu +0x36C: the animation's length
        s32 countdown = (length < 181) ? 195 - length : 15;
        w = g_cur_wrestler;
        w->count_timer = (u16)countdown;
        if ((s8)w->slot == mem_s8(A_FALL_WINNER))
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | frame_bits::RecordStopped);
        anim_end_apply(w);
        s16 anim = anim_pick(g_cur_wrestler, 12, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 6:
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if (w->count_timer == 0 && (s8)w->slot == mem_s8(A_FALL_WINNER)) {
            u32 bits = mem_u32(A_FRAME_BITS);
            if (bits & frame_bits::EndReplay) {  // No Mercy's frame_bits EndReplay
                mem_w32(A_FRAME_BITS, bits | frame_bits::ReplayRequest);  // the replay request
                // the post-match pose off
                mem_w8(0x800FADCF, (u8)(mem_u8(0x800FADCF) & (u8)~match_flags1::PostMatchPose));
            }
        }
        w = g_cur_wrestler;
        if ((s16)w->count_timer < -29)
            w->count_timer = (u16)-30;
        return;
    case 7:
        w = g_cur_wrestler;
        w->flags_hi |= flags_hi::Busy;  // busy
        wrestler_set_anim(w, 4025, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 8:
        w = g_cur_wrestler;
        w->flags_hi |= flags_hi::Busy;  // busy
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        g_cur_wrestler->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x800A7828: after a taunt, an opponent in the same place that is down and not busy gets up dazed.
// - The opponent: in the same place (both flags_lo 0x140), down (flags_lo 0x400000), not busy (flags_hi
//   0x10).
// - With taunt scratch_flags 0x01, or else chance_check(300): it is put straight into 0x2C (written, not
//   through wrestler_set_state_now), input_apron_dpad(o, 0, 0, 0), and step 4 (the dazed get-up),
//   flags_lo 0x10000000.
// No Mercy: taunt_stir_check (0x800EC238). What differs:
// - The taunt's scratch_flags 0x01 skips the roll; no sitting test.
// - The state is written directly with step / counter / state_flags 0, flags_hi 0x108 cleared and 0x10
//   set, flags_lo 0x10000000 cleared, then input_apron_dpad, step 4 and flags_lo 0x10000000 set.
void taunt_stir_check(Wrestler *w, Wrestler *o) {
    // The 64-bit flag pairs anded with a high-word mask of 0: only flags_lo counts.
    // not both in the ring or both on the floor
    if (!(w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)))
        return;
    if (o->flags_hi & flags_hi::Busy)  // busy
        return;
    if (!(o->flags_lo & flags_lo::Down))  // not down
        return;
    if (!(w->scratch_flags & 1) && !chance_check(300))
        return;
    o->state = state::LyingDown;  // 0x2C
    o->state_step = 0;
    o->scratch_flags = 0;
    o->state_flags = 0;
    o->flags_hi = (o->flags_hi & ~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    o->flags_lo = o->flags_lo & ~flags_lo::RunAgain;
    input_apron_dpad(o, 0, 0, 0);
    o->state_step = 4;  // the dazed get-up
    o->flags_lo |= flags_lo::RunAgain;
}

// N64 0x800BF338: adds to health (capped by health_max); at 0 in singles (type 0x100) the run-in roll for
// slots 0 / 1.
// - health += amount, capped at health_max; at 0 or below it is 0, and in singles for slot 0 / 1: under
//   type 0x1000 once per slot (0x800E3AA4) a chance_check(250) arms the run-in (0x800E3AA0), else
//   chance_check(500) arms it.
// - Mode 0 keeps |amount| per slot (0x800FAF50) and on a loss flashes (flags_hi 0x10000000, 30 frames at
//   0x800EB4B8).
// - Mode 2 zeroes the per-slot word.
// - Mode 1 neither.
// No Mercy: wrestler_add_health (0x8011CD60).
// - Mode 2 also changes health here (No Mercy's mode 2 skips it) and zeroes the per-slot amount instead
//   of keeping it.
// - The amount and flash timer are per-slot RDRAM tables (No Mercy: last_damage / hit_flash_timer in
//   the record).
void wrestler_add_health(Wrestler *w, s16 amount, s16 mode) {
    w->health = (s16)((u16)w->health + (u16)amount);
    if (w->health_max < w->health)
        w->health = w->health_max;
    if (!(w->health > 0)) {
        u16 type_upper = (u16)(g_match_type >> 16);  // lhu of the upper half of g_match_type
        w->health = 0;
        if ((type_upper & (match_type::Singles >> 16)) && (s8)w->slot < 2) {  // singles
            if (type_upper & (match_type::Championship >> 16)) {
                // u16 per slot at 0x800E3AA4: the slot's run-in already rolled; 0x800E3AA0: the run-in armed.
                if (!(mem_u16(0x800E3AA4 + 2 * (s32)(s8)w->slot) & mem_u16(A_RUNIN_FLAGS))) {
                    if (chance_check(250))
                        mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) | mem_u16(0x800E3AA0 + 2 * (s32)(s8)w->slot)));
                    mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) | mem_u16(0x800E3AA4 + 2 * (s32)(s8)w->slot)));
                }
            } else if (chance_check(500)) {
                mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) | mem_u16(0x800E3AA0 + 2 * (s32)(s8)w->slot)));
            }
        }
    }
    if (mode == 0) {
        // s16 per slot at 0x800FAF50: the last health change (No Mercy's last_damage); the slot is not checked.
        mem_w16(A_LAST_HEALTH_CHANGE + 2 * (s32)(s8)w->slot, (u16)abs_i(amount));
        if (amount < 0) {
            w->flags_hi |= flags_hi::HitFlash;  // hit flash
            // the flash timer per slot (No Mercy's hit_flash_timer)
            mem_w16(A_HIT_FLASH_TIMER + 2 * (s32)(s8)w->slot, 30);
        }
    } else if (mode == 2) {
        mem_w16(A_LAST_HEALTH_CHANGE + 2 * (s32)(s8)w->slot, 0);
    }
}

// N64 0x800D8DF0: whether a wrestler may act.
// - Yes outside tag matches (match type 0x200), under the tag rule 0x40, for the legal man (flags_lo
//   0x200) or while the partner is in a pin / hold / carry, either side (its flags_hi 0x6000).
// - Otherwise yes only while a legal wrestler still in the fall (not flags_lo 0x8000) is on the floor
//   (flags_lo 0x100).
// No Mercy: wrestler_may_act (0x80137D90).
// - No backstage-arena test.
// - The partner test is any of the partner's flags_hi 0x6000 (No Mercy: InHold without NoPartnerSave).
// - The loop answers yes for a legal wrestler on the floor (No Mercy: one neither in the ring nor on the
//   apron).
u8 wrestler_may_act(const Wrestler *w) {
    // lhu of the upper halves of g_match_type (0x8007E280) and g_match_rules (0x8007F0A0).
    if (!((u16)(g_match_type >> 16) & (match_type::Tag >> 16)))  // not a tag match
        return 1;
    if ((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16))
        return 1;
    // 64-bit tests: the flags_hi half is masked with 0.
    if (w->flags_lo & flags_lo::Legal)  // the legal man
        return 1;
    if (w->partner_flags[0] & flags_hi::InHold)  // the partner's flags_hi: holding or held
        return 1;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // the slot is empty (No Mercy's roster_id)
            continue;
        if (o->flags_lo & flags_lo::Out)  // lost the fall
            continue;
        if (!(o->flags_lo & flags_lo::Legal))  // not legal
            continue;
        if (o->flags_lo & flags_lo::OnFloor)  // on the floor
            return 1;
    }
    return 0;
}

// N64 0x800D93DC: in tag matches (type 0x200, not rule 0x40), for a wrestler with a partner, ORs the
// tag-reach bits into frame_flags2 (+0x38) from its state: 0x01 on the apron side, 0x02 at the corner.
// No Mercy: tag_reach_flags_update (0x80137FD0).
// - The bits are only ORed in (wrestler_update clears frame_flags2 0x03 every frame; No Mercy clears and
//   sets tag_place_flags here).
// - States:
//   - stand (0x01) on the apron;
//   - the run (0x03) on the apron before step 4;
//   - the apron dodge (0x09) always;
//   - the turnbuckle (0x0A) at steps 4 / 7 (corner bit; No Mercy tests act_flags);
//   - the taunt (0x17) at step 1 on the apron;
//   - the apron partner (0x81) side bit before step 2, corner bit after.
void tag_reach_flags_update(Wrestler *w) {
    if (!((u16)(g_match_type >> 16) & (match_type::Tag >> 16)))  // not a tag match
        return;
    if ((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16))
        return;
    if (w->partner == (s8)w->slot)  // no partner (lb of both)
        return;
    u8 bits = 0;
    switch (w->state) {
    case state::ApronDodge:
        bits = frame_flags2::TagReachSide;
        break;
    case state::Standing:
        if (w->flags_lo & flags_lo::OnApron)  // on the apron (64-bit test, flags_hi masked with 0)
            bits = frame_flags2::TagReachSide;
        break;
    case state::Running:
        if ((w->flags_lo & flags_lo::OnApron) && w->state_step < 4)
            bits = frame_flags2::TagReachSide;
        break;
    case state::Taunt:  // 0x17
        if (w->state_step == 1 && (w->flags_lo & flags_lo::OnApron))
            bits = frame_flags2::TagReachSide;
        break;
    case state::TurnbucklePerch:  // 0x0A
        if (w->state_step == 4 || w->state_step == 7)
            bits = frame_flags2::TagReachCorner;
        break;
    case state::ApronPartnerWaiting:  // 0x81
        bits = w->state_step < 2 ? frame_flags2::TagReachSide : frame_flags2::TagReachCorner;
        break;
    default:
        break;
    }
    w->frame_flags2 |= bits;
}

// N64 0x800DE9C0: A pressed (0x8000) with a move to make between the ring and the floor.
// No Mercy: input_apron_moves (0x8013D630). Takes (w, o, buttons, pressed, walk_bits) instead of a
// context; no zone record: the side tests are this game's per-ring_zone d-pad tables (0x800E3CD0 against
// the buttons, 0x800E3CD8 against walk_bits) and wall-normal angle test is gone. The moves differ:
// - Unless rules 0x404 (upper half of g_match_rules):
//   - In the ring (flags_lo 0x40) at an opponent on the floor (0x100): dir from dpad_to_side_any(w,
//     walk_bits), state 0x64, weapon flags cleared (after the state; no trait test).
//   - On the apron (0x80) at an opponent on the floor, header trait 0x100000 and the d-pad toward the
//     floor (0x800E3CD0): state 0x67.
// - On the apron at an opponent in the ring (0x40), trait 0x2000000, walk_bits toward the ring
//   (0x800E3CD8) and wrestler_may_act: state 0x69 (No Mercy sets move_num from apron_grapple_start).
// - Both in the ring, the opponent down (flags_lo 0x400000), trait 0x80000, a d-pad held that is not a
//   diagonal: weapon flags cleared, dir from dpad_to_side_any, state 0x65.
u8 input_apron_moves(Wrestler *w, Wrestler *o, u16 buttons, u16 pressed, u16 walk_bits) {
    if (!(pressed & btn::A))  // A
        return 0;
    // 64-bit flag tests throughout: the flags_hi halves are masked with 0.
    if (!((u16)(g_match_rules >> 16) & ((match_rules::InRingOnly | match_rules::OverTheTop) >> 16))) {
        if ((w->flags_lo & flags_lo::InRing) && (o->flags_lo & flags_lo::OnFloor)) {  // w in the ring, o on the floor
            w->dir = dpad_to_side_any(w, walk_bits);
            wrestler_set_state_now(w, state::RopeTaunt);  // 0x64
            weapon_release(w);
            return 1;
        }
        if ((w->flags_lo & flags_lo::OnApron) && (o->flags_lo & flags_lo::OnFloor) &&  // w on the apron, o on the floor
            (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x100000) &&  // header trait (low word; the high word masked with 0)
            // u16 per ring_zone at 0x800E3CD0: the d-pad toward the floor from that side
            (mem_u16(A_SIDE_DPAD + 2 * (s32)w->ring_zone) & buttons)) {
            wrestler_set_state_now(w, state::ApronDiveMove271);  // 0x67
            return 1;
        }
    }
    if ((w->flags_lo & flags_lo::OnApron) && (o->flags_lo & flags_lo::InRing) &&  // w on the apron, o in the ring
        (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x2000000) &&
        // u16 per ring_zone at 0x800E3CD8: the d-pad toward the ring from that side
        (mem_u16(A_SIDE_IN_DPAD + 2 * (s32)w->ring_zone) & walk_bits) &&
        wrestler_may_act(w)) {
        wrestler_set_state_now(w, state::ApronToRingMove);  // 0x69
        return 1;
    }
    if (!(w->flags_lo & o->flags_lo & flags_lo::InRing))  // both in the ring
        return 0;
    if (!(o->flags_lo & flags_lo::Down))  // the opponent down
        return 0;
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x80000))
        return 0;
    if (!(buttons & btn::DPad))  // no d-pad
        return 0;
    if (dpad_diagonal_quadrant(buttons) != -1)  // a diagonal
        return 0;
    weapon_release(w);
    w->dir = dpad_to_side_any(w, walk_bits);
    wrestler_set_state_now(w, state::RopesAerial);  // 0x65
    return 1;
}

// N64 0x800DF214: C-down (buttons 0x4) from standing: the run, or the leapfrog over a down wrestler
// right ahead.
// No Mercy: input_run (0x8013E108).
// - Takes (w, buttons); no cage-wall test.
// - The d-pad angle is not kept in turn_step but goes into a probe of length 5 (vec_from_angle) that
//   wrestler_probe_contact tests.
// - The candidate must share the ring / floor (flags_lo 0x140) with w, be down (flags_lo 0x400000) and
//   not have flags_hi 0x10.
// - The angle test is the angle to it against w's facing (< 512; No Mercy: against the d-pad turn, < 910).
// - The weapon flags are cleared after the state change.
u8 input_run(Wrestler *w, u16 buttons) {
    if (!(buttons & btn::CDown))  // C-down
        return 0;
    s16 dpad_dir = dpad_dir8(buttons);
    s32 angle;
    if (dpad_dir == 0)
        angle = w->facing;
    else
        angle = mem_s32(A_DPAD_ANGLES + 4 * dpad_dir);  // s32 per d-pad direction (No Mercy's A_DPAD_ANGLES)
    Vec3 probe;  // sp+0x10
    vec_from_angle(angle, 5.0f, &probe);
    for (s16 i = 0; i < 4; i++) {
        if (i == (s8)w->slot)  // lb
            continue;
        if (i == w->runner_slot)  // No Mercy's leap_over_slot
            continue;
        Wrestler *o = &g_wrestlers[i];
        // 64-bit tests: the flags_hi halves are masked with 0 except where noted.
        if (!(w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)))  // the same place: ring or floor
            continue;
        if (!(o->flags_lo & flags_lo::Down))  // down
            continue;
        if (o->flags_hi & flags_hi::Busy)
            continue;
        if (wrestler_probe_contact(w, &probe, -1) != (s8)o->slot)  // lb
            continue;
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // vec_xz_dist_angle's out record (sp+0x20; the angle at +0x0C)
        vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);
        if (abs_i(angle_diff(toward.angle, w->facing)) < 512) {
            w->runner_slot = (s8)o->slot;
            wrestler_set_state_now(w, state::LeapOverDownedOpponent);  // 0x89
            weapon_release(w);
            return 1;
        }
    }
    wrestler_set_state_now(w, state::Running);
    return 1;
}

// N64 0x800DF3E4: R held (buttons 0x10) from standing.
// - On the apron: the apron dodge.
// - At a down opponent in the same place within reach: the pick-up pair.
// - At an opponent slumped in the corner (frame_flags 0x01) in the ring within 80: the pull-down pair.
// - Else the block.
// No Mercy: input_r (0x8013E9C4).
// - Takes (w, o, buttons, distance); no cage-wall or weapon (0x8B) case: every state but the apron dodge
//   clears the weapon flags first.
// - The pick-up reach is body_radius_toward + 100 (No Mercy: body_in_reach at 100) and needs
//   the opponent without flags_hi 0x10.
// - The corner case has no frame_flags 0x02 test and reaches 80 (No Mercy 120); no frame_flags 0x08 case.
// - The block is the same outside the ring.
u8 input_r(Wrestler *w, Wrestler *o, u16 buttons, f32 distance) {
    if (!(buttons & btn::R))  // R
        return 0;
    // 64-bit flag tests throughout: the flags_hi halves are masked with 0 except where noted.
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        wrestler_set_state_now(w, state::ApronDodge);
        return 1;
    }
    if (o->flags_lo & flags_lo::Down) {  // the opponent down
        f32 reach = body_radius_toward(&o->pos, &w->point_120, o->facing);
        // 0x800E76A0: f64 100.0
        if ((f64)distance < (f64)reach + 100.0 && !(o->flags_hi & flags_hi::Busy) &&
            (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))) {  // the same place: ring or floor
            weapon_release(w);
            wrestler_pair_set_state_move(w, state::PickUpDownedOpponentAttacker, o,
                                         state::PickUpDownedOpponentDefender);  // 0x32 / 0x33
            return 1;
        }
    }
    // 0x800E76A8: f64 80.0
    if ((o->frame_flags & frame_flags::CornerSlumped) && (w->flags_lo & o->flags_lo & flags_lo::InRing) && (f64)distance < 80.0) {
        weapon_release(w);
        // 0x34 / 0x35
        wrestler_pair_set_state_move(w, state::CornerPullDownAttacker, o, state::CornerPullDownDefender);
        return 1;
    }
    weapon_release(w);
    wrestler_set_state_now(w, state::Blocking);  // 0x40
    return 1;
}

// N64 0x800DF5C4: the turnbuckle inputs from standing.
// No Mercy: input_climb_turnbuckle (0x8013E280).
// - Takes (w, o, pressed, buttons, stick_pushed, walk_bits); the corner comes from nearest_corner(w, 0, 1).
// - In the ring C-down (pressed 0x4) with the d-pad matching any bit of the corner's mask climbs (0x0A
//   step 1, no move_num) when can_climb_turnbuckle, else state 0x18 unless flags_lo 0x01 (No Mercy:
//   nothing).
// - The A case needs the d-pad equal to the corner's mask, the opponent in the ring and down (flags_lo
//   0x40 / 0x400000) and header trait 0x400000 (No Mercy 0x4000), state 0x66.
// - The stick_pushed case is 0x18 always (No Mercy picks by weapon) and clears the weapon flags.
// - The apron case tests can_climb_turnbuckle before the d-pad, keeps the side bit in flags_hi 0x80
//   (No Mercy pose_flags), and sets state_step 1 instead of move_num.
// In order:
// - In the ring (flags_lo 0x40): dir = the corner w is at (nearest_corner), -1 none.
//   - C-down, the d-pad touching the corner's mask (u16 per corner at 0x800E4000), corner free:
//     can_climb_turnbuckle: up (0x0A, step 1); else without flags_lo 0x01 state 0x18.
//   - A, the d-pad exactly the corner's mask, the opponent in the ring and down, trait 0x400000: 0x66.
//   - stick_pushed, the d-pad exactly the corner's mask, corner free, not flags_lo 0x01: 0x18.
// - On the apron (0x80) with C-down and can_climb_turnbuckle: the d-pad and walk_bits along the side
//   (u16 per ring_zone at 0x800E4008); side_input_check picks the corner (side - 1 with flags_hi 0x80,
//   else the side); free: up (0x0A, step 1).
u8 input_climb_turnbuckle(Wrestler *w, Wrestler *o, u16 pressed, u16 buttons, u8 stick_pushed, u16 walk_bits) {
    // 64-bit flag tests throughout: the flags_hi halves are masked with 0 except where noted.
    if (w->flags_lo & flags_lo::InRing) {  // in the ring
        w->dir = (s16)nearest_corner(w, nullptr, 1);  // the corner w is at, or -1
        s16 corner = w->dir;
        if (corner != -1) {
            if ((pressed & btn::CDown) &&  // C-down
                (mem_u16(0x800E4000 + 2 * (s32)corner) & buttons) && corner_free(w)) {
                if (can_climb_turnbuckle(w, o)) {
                    wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x0A
                    w->state_step = 1;
                    return 1;
                }
                if (!(w->flags_lo & flags_lo::RingsideAlly)) {
                    wrestler_set_state_now(w, state::CornerTaunt);  // 0x18 (weapon flags not cleared on this path)
                    return 1;
                }
            }
            // The corner's mask is re-read through w->dir (lh +0x3E) from here on.
            if ((pressed & btn::A) &&  // A
                (buttons & btn::DPad) == mem_u16(0x800E4000 + 2 * (s32)w->dir) &&
                (o->flags_lo & flags_lo::InRing) && (o->flags_lo & flags_lo::Down) &&  // the opponent in the ring, down
                (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x400000)) {  // header trait (low word)
                weapon_release(w);
                wrestler_set_state_now(w, state::AerialAttackAtDownedOpponent);  // 0x66
                return 1;
            }
            if (stick_pushed != 0 && (buttons & btn::DPad) == mem_u16(0x800E4000 + 2 * (s32)w->dir) &&
                corner_free(w) && !(w->flags_lo & flags_lo::RingsideAlly)) {
                weapon_release(w);
                wrestler_set_state_now(w, state::CornerTaunt);  // 0x18
                return 1;
            }
        }
    }
    if (!(pressed & btn::CDown))  // C-down
        return 0;
    if (!(w->flags_lo & flags_lo::OnApron))  // on the apron
        return 0;
    if (!can_climb_turnbuckle(w, o))
        return 0;
    // u16 per ring_zone at 0x800E4008: the d-pad along that side.
    if (!(buttons & (walk_bits & mem_u16(0x800E4008 + 2 * (s32)w->ring_zone))))
        return 0;
    u16 side = (u16)w->ring_zone;  // lhu
    w->flags_hi &= ~flags_hi::CounterClockwise;  // 64-bit and: flags_lo kept
    if (side_input_check(w, walk_bits) == 1) {
        side = (u16)((side - 1) & 3);
        w->flags_hi |= flags_hi::CounterClockwise;  // the corner before the side
        w->dir = (s16)side;
    } else {
        w->dir = (s16)side;
    }
    if (!corner_free(w))
        return 0;
    wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x0A
    w->state_step = 1;
    return 1;
}

// N64 0x800E022C: L held (buttons 0x20) from standing. `toward` is the stand state's record of the
// opponent at 0x800F9B08 (distance at +4, angle to it at +0x0C), an N64 address.
// - Both in the ring, the opponent running (flags_lo 0x100000) whipped (run_flags 0x20) and its facing
//   within 112 of the angle to it (straight away) or 1936 or more off (straight at w): the duck (0x19).
// - At a dazed opponent (0x2D) in the same place (ring / floor) within 85: the spin pair 0x83 / 0x84.
// - cover_try at the distance.
// - In the ring or on the floor and not flags_lo 0x09: the grapple evade (0x5F).
// No Mercy: input_l (0x8013EB58).
// - Takes (w, o, buttons, toward); no weapon (0x8B) case (each state change clears the weapon flags
//   instead).
// - The duck has no trait test.
// - The cover / corner / upside-down cases are gone (cover_try stands in for the cover).
// - No apron dodge at the end.
u8 input_l(Wrestler *w, Wrestler *o, u16 buttons, u32 toward) {
    if (!(buttons & btn::L))  // L
        return 0;
    // 64-bit flag tests throughout: the flags_hi halves are masked with 0.
    if ((w->flags_lo & o->flags_lo & flags_lo::InRing) &&  // both in the ring
        (o->flags_lo & flags_lo::Running) &&  // running
        (o->run_flags & run_flags::Whipped)) {  // whipped
        s32 facing_diff = abs_i(angle_diff(o->facing, mem_s32(toward + 0xC)));
        if (!((u32)(facing_diff - 113) < 1823)) {
            weapon_release(w);
            wrestler_set_state_now(w, state::DuckingRunner);  // 0x19
            return 1;
        }
    }
    // 0x800E76C8: f64 85.0
    if (o->state == state::Dazed &&  // 0x2D
        (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) && (f64)mem_f32(toward + 4) < 85.0) {
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::SpinDazedOpponentAttacker, o,
                                     state::SpinDazedOpponentDefender);  // 0x83 / 0x84
        return 1;
    }
    if (cover_try(w, o, mem_f32(toward + 4))) {
        weapon_release(w);
        return 1;
    }
    if (!(w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)))  // in the ring or on the floor
        return 0;
    if (w->flags_lo & flags_lo::Noncombatant)
        return 0;
    weapon_release(w);
    wrestler_set_state_now(w, state::GrappleEvade);  // 0x5F
    return 1;
}

// N64 0x800E07DC: whether the corner w->dir names is free: no wrestler (w included) at the same dir
// slumped in it before step 4 (0x14), on the turnbuckle (0x0A) or in state 0x18.
// No Mercy: corner_free (0x8013F820). The slump test ends before step 4 (No Mercy 5); no third
// corner state (No Mercy's aerial at a downed opponent) and no frame_flags 0x08 test.
u8 corner_free(const Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // the slot is empty (No Mercy's roster_id)
            continue;
        if (o->dir != w->dir)
            continue;
        if (o->state == state::SlumpedInCorner && o->state_step < 4)  // 0x14
            return 0;
        if (o->state == state::TurnbucklePerch)  // 0x0A
            return 0;
        if (o->state == state::CornerTaunt)  // 0x18
            return 0;
    }
    return 1;
}

// N64 0x800A4E84: handler of state 0x61 ClimbOnto (climbing in): calls its body.
// No Mercy: state_6F_climb_onto (0x8011EBC0). Revenge's handler is only a call to state_61_climb_onto_body
// (0x800C129C), which holds the code No Mercy's handler pairs with.
void state_61_climb_onto() {
    state_61_climb_onto_body();
}

// N64 0x800BF548: health regeneration.
// - Op 0 restarts the slot's timer.
// - Op 1 counts it and every 60 frames (90 with flags_hi 0x04) adds the attribute record's regen byte
//   (+1, or +2 with the bit) as health (wrestler_add_health mode 1).
// No Mercy: health_regen (0x8011CF14).
// - The timer is an s16 in a per-slot table at 0x800EB490 (by the s8 slot), not a record field.
// - The slow bit is flags_hi 0x04 (No Mercy: bonus_flags Bled).
// - The amounts are attrs +1 / +2 (No Mercy +3 / +4); the op is an s16.
void health_regen(Wrestler *w, s16 op) {
    if (op == 0) {
        mem_w16(0x800EB490 + 2 * (s32)(s8)w->slot, 0);  // the slot's regen timer
        return;
    }
    if (op != 1)
        return;
    u32 timer = 0x800EB490 + 2 * (s32)(s8)w->slot;
    mem_w16(timer, (u16)(mem_u16(timer) + 1));
    s32 every;
    u8 amount;
    if (w->flags_hi & flags_hi::Bled) {  // (flags_hi & 4) || (flags_lo & 0)
        every = 90;
        amount = mem_u8(w->attrs + offsetof(WrestlerAttrs, regen_bled));  // attrs is the N64 address of the attribute record
    } else {
        every = 60;
        amount = mem_u8(w->attrs + offsetof(WrestlerAttrs, regen));
    }
    timer = 0x800EB490 + 2 * (s32)(s8)w->slot;  // re-read by the original
    if (mem_s16(timer) < every)
        return;
    mem_w16(timer, 0);
    wrestler_add_health(w, (s8)amount, 1);
}

// N64 0x800E06C0: the control-stick input from stand (1 when it acted): the weapon flags cleared, then
// the grapple attempt 0x44 at step 3 with grapple_flags 0x200000 when move_allowed(w, o, 86) allows it, else
// the taunt 0x17.
// No Mercy: input_stick (0x8013F538). No cage-wall test; the weapon flags are cleared before the test
// (No Mercy drops the weapon only on the move path); the test is move_allowed with 86 (No Mercy
// move_allowed 94).
u8 input_stick(Wrestler *w, Wrestler *o, s8 stick_pushed) {
    if (stick_pushed == 0)
        return 0;
    weapon_release(w);
    if (move_allowed(w, o, 86)) {
        wrestler_set_state_now(w, state::GrappleAttempt);
        w->state_step = 3;
        w->grapple_flags = grapple_flags::FinisherCalled;
        return 1;
    }
    wrestler_set_state_now(w, state::Taunt);
    return 1;
}

// N64 0x800E2400: outside the ring (flags_lo 0x100), pressing 0x08 with the d-pad held toward the
// crowd barrier starts the crowd-weapon grab 0x7D facing that side. `dpad` is not the held pad but the barrier
// sides the bounds code pushed w off (walk_step's high half; 0x2000 marks floor zone 11): their bit of
// 0x800E3CEE by dpad_dir8 must be in `buttons` too. dir = the side, | 0x2000 on sides 1 / 3 in zone 11. 1 when
// it acted.
// No Mercy: input_apron_dpad (0x8013D8BC). Not the same function: No Mercy's walks along the apron; this one takes a
// weapon from the crowd (World Tour's input_crowd_weapon).
u8 input_crowd_weapon(Wrestler *w, u16 buttons, u16 pressed, u16 dpad) {
    if (!(w->flags_lo & flags_lo::OnFloor))  // flags_hi & 0 is tested too (always 0)
        return 0;
    if (!(pressed & btn::CUp))
        return 0;
    if ((dpad & 0x2800) == 0x2800)
        return 0;
    s16 dpad_dir = dpad_dir8(dpad);
    if (!(mem_u16(A_DPAD_BUTTONS + (u32)((s32)dpad_dir * 2)) & (buttons & dpad)))  // u16 by d-pad direction
        return 0;
    s32 side = dpad_to_side(dpad);
    w->dir = (s16)side;
    if ((s16)side == ring_side::Right || (s16)side == ring_side::Left) {
        if (dpad & 0x2000)
            w->dir = (s16)(side | 0x2000);
    }
    wrestler_set_state_now(w, state::CrowdWeaponGrab);
    return 1;
}

// N64 0x8009DC18: handler of state 0x00 (the match-start pose).
// - Step 0: clears the animation and plays 4225 (flags_lo 0x80, on the apron) or anim_pick kind 1, then
//   applies torn_mask_apply (flags_hi 0x40000) and blood (flags_hi 0x4) to the wrestler's slot.
// - Step 1: waits for the bell (0x800FADCE 0x01), then calls wrestler_bbox and goes to stand.
// No Mercy: state_00_pre_bell (0x800E5DA0).
void state_00_pre_bell() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        wrestler_anim_invalidate(w);
        w = g_cur_wrestler;
        // The original tests the 64-bit flag pair against 0x00000000'00000080.
        s32 anim;
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {
            anim = 4225;
        } else {
            // ? anim_pick moves a2 into f20 (mtc1): its third argument is an f32. The asm passes
            // f32 400.0 (0x43C80000) in a2; with the s32 declaration the raw bits are passed here.
            anim = anim_pick(w, 1, (s32)0x43C80000);
        }
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        w = g_cur_wrestler;
        // The original tests the 64-bit flag pair against 0x00040000'00000000.
        if ((w->flags_hi & flags_hi::MaskTorn) || (w->flags_lo & 0)) {
            torn_mask_apply((s16)(s8)w->slot);  // lb: the slot read as a signed byte
            w = g_cur_wrestler;
        }
        // The original tests the 64-bit flag pair against 0x00000004'00000000.
        if ((w->flags_hi & flags_hi::Bled) || (w->flags_lo & 0))
            blood_apply((s16)(s8)w->slot);  // lb: the slot read as a signed byte
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 1:
        if (mem_u8(A_MATCH_FLAGS) & match_flags0::BellRung) {  // 0x800FADCE: match flags byte 0; 0x01 the bell
            wrestler_bbox(w);
            wrestler_set_state(g_cur_wrestler, state::Standing);
        }
        break;
    }
}

// N64 0x800A7B38: switches w's target on button bit 0x0001: the nearest other wrestler (wrestler_dist_list from
// point_120, no flag filter) that is neither w's partner (+0x355) nor its current opponent (+0x353) becomes the
// opponent; returns 1 when it switched, else 0.
// No Mercy: opponent_switch_nearest (0x800EC484).
u8 opponent_switch_nearest(Wrestler *w, u16 pressed) {
    if (!(pressed & btn::CRight))
        return 0;
    struct {
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    } nearest[4];  // sp+24: wrestler_dist_list's entries, 12 bytes each
    // The 64-bit filter (sp+16 / sp+20) is 0; a3 is skipped by the u64's alignment.
    wrestler_dist_list(w, &w->point_120, nearest, 0);
    for (s16 i = 0; i < 4; i++) {
        if (nearest[i].slot == w->partner)
            nearest[i].slot = -1;
        if (nearest[i].slot == w->opponent)
            nearest[i].slot = -1;
    }
    for (s16 i = 0; i < 4; i++) {
        s8 slot = nearest[i].slot;
        if (slot != -1) {
            w->opponent = slot;
            nullsub_3((s8)w->slot, slot);
            return 1;
        }
    }
    return 0;
}

// N64 0x800A9128: for the taunt state: when flags_hi has 0x08000000, copies point_120's x and z into pos and puts
// pos on the apron line of the ring side ring_zone names (0: z 265, 1: x 265, 2: z -265, 3: x -265), returning 1;
// returns 0 otherwise.
// No Mercy: apron_line_snap (0x800ED924).
u8 apron_line_snap(Wrestler *w) {
    if ((w->flags_hi & flags_hi::ApronLine) == 0 && (w->flags_lo & 0) == 0)
        return 0;
    f32 x = w->point_120.x;
    f32 z = w->point_120.z;
    w->pos.x = x;
    w->pos.z = z;
    switch (w->ring_zone) {
    case ring_side::Far:
        w->pos.z = 265.0f;  // 0x43848000
        break;
    case ring_side::Right:
        w->pos.x = 265.0f;
        break;
    case ring_side::Near:
        w->pos.z = -265.0f;  // 0xC3848000
        break;
    case ring_side::Left:
        w->pos.x = -265.0f;
        break;
    default:
        break;
    }
    return 1;
}

// N64 0x800A9488: while the opponent is in state 44 or 45, adds the wrestler's byte +0x36C to the
// opponent's escape counter (+0x18).
// No Mercy: taunt_hold_opponent (0x800EDA98).
void taunt_hold_opponent(Wrestler *w, Wrestler *o) {
    // lhu of the state, minus 44, unsigned compare below 2.
    if ((u32)((u32)(u16)o->state - (u32)state::LyingDown) < 2u)
        o->escape = (s16)((u16)o->escape + w->anim_player[4]);  // lhu / sh
}

// N64 0x800C129C: body of state 0x61, climbing in (World Tour's state_55_climb_onto_body): from the floor onto the
// apron and, with C-up held, on through the ropes into the ring, or from the apron into the ring. Step 1 slides w
// into place, step 2 is the climb onto the apron, step 3 the end of the climb, then recover.
// - Step 0 with flags_lo 0x80: flags_lo 0x80 -> 0x40, anim by the attribute record's flag pair at +0x38 (lo word
//   0x4000: 4228; none of 0x1E000 or effective health < 128: 4226; else 4227 / 4229 / 4230 by 0x2000 / 0x8000 /
//   0x10000, the last set winning), mode 2, step 3.
// - Step 0 otherwise: flags_lo 0x100 -> 0x80, weapon_release unless illegal_check, anim base 1 (the bits of
//   0x800F9B0C), pair_scripted_place, then on into step 1.
// - Step 1: flags_hi |= 0x10; when pair_slide_step is done: flags_hi 0x10000 and illegal_check: anim 4132, step 3;
//   else anim 3866 and the next step.
// - Step 2: ropes_step_through 6.0; at the animation's end, anim_id + 1 (or, holding 0x8 and illegal_check,
//   flags_lo 0x80 -> 0x40 and anim_id + 14 / + 2 by the attribute lo bit 0x4000), and the next step.
// - Step 3: ropes_step_through 6.0, then wrestler_to_recover.
// No Mercy: state_6F_climb_onto (0x8011EBC0).
void state_61_climb_onto_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {
            u32 attrs = w->attrs;  // N64 address of the wrestler's attribute record
            w->flags_lo = (w->flags_lo & ~flags_lo::OnApron) | flags_lo::InRing;
            s16 anim;
            if ((mem_u32(attrs + offsetof(WrestlerAttrs, traits_hi)) & 0) || (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & 0x4000)) {
                anim = 4228;
            } else if (!(mem_u32(attrs + offsetof(WrestlerAttrs, traits_hi)) & 0) && !(mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & 0x1E000)) {
                anim = 4226;
            } else if (wrestler_health_eff(w) < 128) {
                anim = 4226;
            } else {
                // ? s0 is not set before these tests; one of the three bits is always set here (0x1E000 without
                // 0x4000), unless the record changed during wrestler_health_eff. The decomp starts at 0.
                anim = 0;
                attrs = g_cur_wrestler->attrs;
                if ((mem_u32(attrs + offsetof(WrestlerAttrs, traits_hi)) & 0) || (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & 0x2000))
                    anim = 4227;
                attrs = g_cur_wrestler->attrs;
                if ((mem_u32(attrs + offsetof(WrestlerAttrs, traits_hi)) & 0) || (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & 0x8000))
                    anim = 4229;
                attrs = g_cur_wrestler->attrs;
                if ((mem_u32(attrs + offsetof(WrestlerAttrs, traits_hi)) & 0) || (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & 0x10000))
                    anim = 4230;
            }
            wrestler_set_anim(g_cur_wrestler, anim, 2);
            g_cur_wrestler->state_step = 3;
            return;
        }
        w->flags_lo = (w->flags_lo & ~flags_lo::OnFloor) | flags_lo::OnApron;
        if (!illegal_check(w))
            weapon_release(g_cur_wrestler);
        // The word at 0x800F9B0C (an f32) is loaded with lw and passed in a2, as in rv_down.cpp.
        wrestler_set_anim(g_cur_wrestler, anim_pick(g_cur_wrestler, 1, (s32)mem_u32(A_OPP_DISTANCE)), 0);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        // fall through
    case 1:
        w = g_cur_wrestler;
        w->flags_hi |= flags_hi::Busy;
        if (!(u8)pair_slide_step(w, nullptr))
            return;
        w = g_cur_wrestler;
        if (((w->flags_hi & flags_hi::HoldingWeapon) || (w->flags_lo & 0)) && illegal_check(w)) {
            wrestler_set_anim(g_cur_wrestler, 4132, 2);
            g_cur_wrestler->state_step = 3;
            return;
        }
        wrestler_set_anim(g_cur_wrestler, 3866, 2);
        break;
    case 2: {
        ropes_step_through(w, 6.0f);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s16 anim_step = 1;
        if (g_cur_buttons & btn::CUp) {
            if (illegal_check(w)) {
                w = g_cur_wrestler;
                u32 attrs = w->attrs;
                w->flags_lo = (w->flags_lo & ~flags_lo::OnApron) | flags_lo::InRing;
                anim_step = 14;
                if (!(mem_u32(attrs + offsetof(WrestlerAttrs, traits_hi)) & 0) && !(mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & 0x4000))
                    anim_step = 2;
            }
            w = g_cur_wrestler;
        }
        wrestler_set_anim(w, (s16)(u16)((u16)w->anim_id + anim_step), 0);  // lhu anim_id + s0, sign-extended
        break;
    }
    case 3:
        ropes_step_through(w, 6.0f);
        wrestler_to_recover(g_cur_wrestler);
        return;
    default:
        return;
    }
    g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
}

// N64 0x800C2870: whether the wrestler counts as "in the match" for the current match type (1) or not (0).
// - Match type bit 0x400: flags_lo 0x200.
// - Bit 0x100: counts the present wrestlers (+0x02 != -1) with flags_lo 0x200 and 0x100, or 0x2 and 0x20. With
//   flags_lo 0x1: 1 when partner_flags[0] & 0x6000 or the count is not 0. With flags_lo 0x2: 1 when flags_lo 0x20,
//   or partner_flags[0] & 0x6000, or the count. Otherwise flags_lo 0x200.
// - Bit 0x200: 1 with flags_lo 0x200, or 0x100 out of state 3 (run); else tag_may_be_in_ring.
// - Otherwise 0.
// No Mercy: illegal_check (0x801203D0).
u8 illegal_check(Wrestler *w) {
    u16 type_bits = (u16)(g_match_type >> 16);  // lhu of the upper half
    if (type_bits & (match_type::Elimination >> 16))
        return (w->flags_lo & flags_lo::Legal) ? 1 : 0;
    if (type_bits & (match_type::Singles >> 16)) {
        s32 count = 0;
        for (s16 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1)  // empty slot
                continue;
            u32 other_flags = other->flags_lo;
            if (other_flags & flags_lo::Legal) {
                if (other_flags & flags_lo::OnFloor)
                    count++;
            } else if (other_flags & flags_lo::RunIn) {
                if (other_flags & flags_lo::FreshRunIn)
                    count++;
            }
        }
        if (w->flags_lo & flags_lo::RingsideAlly) {
            s32 partner_bit = (w->partner_flags[0] & flags_hi::InHold) ? 1 : 0;
            if (partner_bit | ((u16)count != 0))
                return 1;
        }
        if (!(w->flags_lo & flags_lo::RunIn))
            return (w->flags_lo & flags_lo::Legal) ? 1 : 0;
        if (w->flags_lo & flags_lo::FreshRunIn)
            return 1;
        s32 partner_bit = (w->partner_flags[0] & flags_hi::InHold) ? 1 : 0;
        if (partner_bit | ((u16)count != 0))
            return 1;
        return (w->flags_lo & flags_lo::Legal) ? 1 : 0;
    }
    if (!(type_bits & (match_type::Tag >> 16)))
        return 0;
    if (w->flags_lo & flags_lo::Legal)
        return 1;
    if (w->flags_lo & flags_lo::OnFloor) {
        if (w->state != state::Running)  // run
            return 1;
    }
    if ((u8)tag_may_be_in_ring(w) != 0)
        return 1;
    return 0;
}

// N64 0x800D33C4: the ring corner (0-3) whose post is within a reach of a point, or -1.
// - The reach is picked by `size`: 0 43.84, 1 56.57, 2 73.54, 3 98.99.
// - The point is `point`, or the wrestler's point_120 when it is null.
// - The corners are the (x, z) pairs at 0x800E3C50 (8 bytes each); the test is point_in_reach (x / z).
// No Mercy: nearest_corner (0x8012BE50).
s32 nearest_corner(Wrestler *w, const Vec3 *point, s16 size) {
    f32 reach;  // f20
    switch (size) {
    case 0: reach = 43.84062194824219f; break;  // 0x422F5CCC
    case 1: reach = 56.56854248046875f; break;  // 0x42624630
    case 2: reach = 73.53910827636719f; break;  // 0x42931406
    case 3: reach = 98.99494934082031f; break;  // 0x42C5FD6A
    default:
        // the original leaves f20 as the caller's value for any other size; unreachable: every caller
        // (all nine jal sites in the overlay) passes a constant 0..3
        RV_UNDECOMPILED("nearest_corner: size outside 0..3 uses the caller's f20 as the reach");
    }
    // sp+16 (the original copies 16 bytes: the Vec3 and the word after it, which point_in_reach does not read)
    Vec3 at;
    if (point == nullptr)
        at = w->point_120;
    else
        at = *point;
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+32
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i);
        corner.y = 0.0f;  // ? the original leaves y (sp+36) unwritten; point_in_reach reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)i);
        if ((u8)point_in_reach(&corner, &at, reach, nullptr) != 0)
            return i;
    }
    return -1;
}

// N64 0x800D8F44: whether an illegal tag wrestler should be sent out of the ring. Returns 1 when
// flags_hi 0x100000 (the special-timer overrun bit) is set after setting flags_hi 0x80000 (the timer
// running).
// - A wrestler that may act (wrestler_may_act): flags_hi 0x280000 cleared, returns 0.
// - State 10 at step 4 or later: flags_hi |= 0x80000, returns flags_hi 0x100000.
// - flags_lo 0x80 and ring_zone one of the two s16 at 0x800E3FA0 + (slot & 2) x 2: flags_hi 0x280000
//   cleared, returns 0.
// - Otherwise flags_hi |= 0x80000, returns flags_hi 0x100000.
// No Mercy: stand_flags_update (0x80137E74).
u8 stand_flags_update(Wrestler *w) {
    if (wrestler_may_act(w)) {
        w->flags_hi &= (u32)~(flags_hi::OutOfPlace | flags_hi::TaggedOut);
        return 0;
    }
    if (w->state == state::TurnbucklePerch && w->state_step >= 4) {
        w->flags_hi |= flags_hi::OutOfPlace;
        return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
    }
    if (w->flags_lo & flags_lo::OnApron) {
        u32 zones_addr = 0x800E3FA0 + (((u32)w->slot << 1) & 0x4);  // the team's two zones
        if (w->ring_zone == mem_s16(zones_addr) || w->ring_zone == mem_s16(zones_addr + 2)) {
            w->flags_hi &= (u32)~(flags_hi::OutOfPlace | flags_hi::TaggedOut);
            return 0;
        }
    }
    w->flags_hi |= flags_hi::OutOfPlace;
    return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
}

// N64 0x800DECAC: walking along the apron.
// - `mode` 0: zeroes this slot's hold counter (0x800F98D0) and returns 0.
// - `mode` 1, on the apron (flags_lo 0x80), with `dpad` (walk_step's result, the sides
//   the bounds code pushed w off, not the held pad) holding an end of the side (side_input_check), a bit of it
//   held in `buttons` and may_act_b: counts the hold; from the 13th frame on, when no other wrestler is in
//   state 2 with the same dir, the dir (ring_zone, or ring_zone - 1 & 3 counter-clockwise, side 1) and flags_hi
//   0x80 (set counter-clockwise, else cleared) are set and the wrestler goes to state 2; returns 1.
// - Not pushed off an end, or no bit of `dpad` held: the counter is zeroed.
// - Otherwise 0.
// No Mercy: input_apron_dpad (0x8013D8BC).
s32 input_apron_dpad(Wrestler *w, s32 buttons, s32 dpad, s32 mode) {
    u8 slot = w->slot;  // lbu
    // 0x800F98D0: s16 per slot, the frames the walk has been held.
    u32 hold_counter = 0x800F98D0u + 2u * (u32)(s32)(s8)slot;
    s16 call_mode = (s16)mode;
    if (call_mode == 0) {
        mem_w16(hold_counter, 0);
        return 0;
    }
    if (call_mode != 1)
        return 0;
    // The original also tests flags_hi & 0 (never set).
    if (!(w->flags_lo & flags_lo::OnApron))  // on the apron
        return 0;
    s32 side = side_input_check(w, (u16)dpad);
    if ((s16)side == 0 || (u16)(buttons & dpad) == 0) {
        mem_w16(hold_counter, 0);
        return 0;
    }
    if (!may_act_b(w, (u16)dpad))
        return 0;
    u16 held = (u16)(mem_u16(hold_counter) + 1);
    mem_w16(hold_counter, held);
    if ((s16)held < 13)
        return 0;
    u16 dir = (u16)w->ring_zone;  // lhu
    if ((s16)side == call_mode)  // 1: counter-clockwise
        dir = (u16)((dir - 1) & 3);
    s16 i;
    for (i = 0; i < 4; i = (s16)(i + 1)) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot (the roster word)
            continue;
        if (other->state != state::ApronCornerWalk)
            continue;
        if (other->dir == (s16)dir)
            break;
    }
    if (i != 4)  // someone is already walking that stretch
        return 0;
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;  // the original also ands flags_lo with -1
    if ((s16)side == 1)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ors 0 into flags_lo
    w->dir = (s16)dir;
    wrestler_set_state_now(w, state::ApronCornerWalk);  // 0x02 (state_02_apron_corner_walk, the apron walk)
    return 1;
}

// N64 0x800DEEE8: whether input_apron_dpad may start: 1 when wrestler_may_act; otherwise 1 unless `dpad` (the
// sides the bounds code pushed w off, not the held pad) has the way off its team's two sides:
// slot bit 0x02 set, zone 0 -> 0x200, zone 1 -> 0x400; slot bit 0x02 clear,
// zone 2 -> 0x100, zone 3 -> 0x800 (any other zone: 1).
// No Mercy: may_act_b (0x8013D9FC).
u8 may_act_b(Wrestler *w, u16 dpad) {
    if (wrestler_may_act(w))
        return 1;
    u16 mask = 0;
    if (w->slot & 0x2) {
        if (w->ring_zone == ring_side::Far)
            mask = btn::DLeft;
        else if (w->ring_zone == ring_side::Right)
            mask = btn::DDown;
    } else {
        if (w->ring_zone == ring_side::Near)
            mask = btn::DRight;
        else if (w->ring_zone == ring_side::Left)
            mask = btn::DUp;
    }
    return (mask & dpad) == 0 ? 1 : 0;
}

// N64 0x800DEF84: C-up at the ropes. Returns 1 when it started a state (or a tag), 0 when not.
// `dpad` is walk_step's result, the sides the bounds code pushed w off, not the held pad (that is `buttons`).
// - In the ring (flags_lo 0x40) with pressed 0x08 and the bit of dpad's 8-way direction (table 0x800E3CEE)
//   in buttons & dpad: dir = dpad_to_side; a tag (tag_try_partner) or state 96 (0x60, out through the ropes).
// - On the apron (flags_lo 0x80): dir = ring_zone_of(point_120). With pressed 0x08 and the bit toward the ring
//   (table 0x800E3CD8) in buttons & dpad: in a tag match a tag (tag_try_partner), else partner_in_move when
//   illegal_check, else apron_partner_start (1 if it acts); then illegal_check -> state 97 (0x61, into the ring).
//   Otherwise, with the bit away from the ring (table 0x800E3CD0) and may_leave_ring: dir =
//   dpad_to_side_any, state 96 (down to the floor).
// - On the floor (flags_lo 0x100) with pressed 0x08: dir = ring_zone_of(point_120); with the bit toward the ring
//   (0x800E3CD8) in buttons & dpad and illegal_check: state 97 (up onto the apron).
// No Mercy: input_c_up (0x8013DA8C).
u8 input_c_up(Wrestler *w, u16 buttons, u16 pressed, u16 dpad) {
    // The original also tests flags_hi & 0 (never set) with each flags_lo test.
    if ((w->flags_lo & flags_lo::InRing) && (pressed & btn::CUp)) {
        u16 toward = (u16)(buttons & dpad);
        s16 direction = dpad_dir8(dpad);
        // 0x800E3CEE: u16 per 8-way direction, the d-pad bits that count as C-up toward the ropes.
        if (mem_u16(A_DPAD_BUTTONS + (u32)((s32)direction * 2)) & toward) {
            w->dir = (s16)dpad_to_side(toward);
            if (tag_try_partner(w, buttons))
                return 1;
            wrestler_set_state_now(w, state::DropDown);  // 0x60 out through the ropes
            return 1;
        }
    }
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        s32 zone = ring_zone_of(&w->point_120);
        w->dir = (s16)zone;
        if (pressed & btn::CUp) {
            // 0x800E3CD8: u16 per side, the d-pad bit toward the ring.
            if (mem_u16(A_SIDE_IN_DPAD + (u32)((s32)(s16)zone * 2)) & (u16)(buttons & dpad)) {
                // tag match (lhu: the high half of the match type)
                if ((u16)(g_match_type >> 16) & (u16)(match_type::Tag >> 16)) {
                    if (tag_try_partner(w, buttons))
                        return 1;
                    if (illegal_check(w)) {
                        partner_in_move(w);
                    } else if ((u8)apron_partner_start(w)) {
                        return 1;
                    }
                }
                if (illegal_check(w)) {
                    wrestler_set_state_now(w, state::ClimbOnto);  // 0x61 into the ring
                    return 1;
                }
            }
            // 0x800E3CD0: u16 per side, the d-pad bit away from the ring.
            if (mem_u16(A_SIDE_DPAD + (u32)((s32)w->dir * 2)) & (u16)(buttons & dpad)) {
                if (may_leave_ring(w)) {
                    w->dir = dpad_to_side_any(w, dpad);
                    wrestler_set_state_now(w, state::DropDown);  // 0x60 down to the floor
                    return 1;
                }
            }
        }
    }
    if (!(w->flags_lo & flags_lo::OnFloor))  // on the floor
        return 0;
    if (!(pressed & btn::CUp))
        return 0;
    s32 zone = ring_zone_of(&w->point_120);
    w->dir = (s16)zone;
    if (!(mem_u16(A_SIDE_IN_DPAD + (u32)((s32)(s16)zone * 2)) & (u16)(buttons & dpad)))
        return 0;
    if (illegal_check(w)) {
        wrestler_set_state_now(w, state::ClimbOnto);  // 0x61 up onto the apron
        return 1;
    }
    return 0;
}

// N64 0x800DFDD4: with button 0x8000 held, starts w's action against o; rec is the opponent record
// (N64 address: +4 f32 distance, +12 s32 angle). Returns 1 when it handled the press, 0 without the
// button.
// - Clears flags_hi 0x200; without buttons 0x8000 returns 0. Clears flags_hi 0x1000000.
// - input_stir (the ground grapple) succeeds: weapon_release, 1.
// - In state 23: flags_hi |= 0x200.
// - Without flags_lo 0x9: state 68, 1.
// - weapon_release; grapple_floor_reach: state 68 at step 4, 1.
// - flags_hi |= 0x1000000. Not on the apron: state 30. On the apron: by ring_zone, the button tables
//   at 0x800E3CD8 (state 27) / 0x800E3CD0 (state 28); else o in the ring 27, o on the floor 28; else o
//   on the apron: flags_hi 0x80 set when w's facing is not past the record's angle, state 29;
//   otherwise 1 with no new state.
// No Mercy: input_a (0x8013E798). There:
// - The cage-top dive (0xCF) and the weapon drop (0x8B) come first, and input_stir runs before the A
//   test (it reads the buttons itself).
// - No strike for a wrestler who cannot grapple, no reach from the floor and no apron strikes here.
// (Until 2026-12-20 an old call-graph match paired No Mercy's input_a with taunt_stir_check, 0x800A7828.)
u8 input_a(Wrestler *w, Wrestler *o, u16 buttons, u32 rec) {
    w->flags_hi &= (u32)~flags_hi::FromTaunt;
    if (!(buttons & btn::A))
        return 0;
    w->flags_hi &= (u32)~flags_hi::StrikeFromA;
    if (input_stir(w, o, buttons, mem_f32(rec + 4))) {
        weapon_release(w);
        return 1;
    }
    if (w->state == state::Taunt)
        w->flags_hi |= flags_hi::FromTaunt;
    if (!(w->flags_lo & flags_lo::Noncombatant)) {  // (flags_hi & 0 is tested too)
        wrestler_set_state_now(w, state::GrappleAttempt);
        return 1;
    }
    weapon_release(w);
    if (grapple_floor_reach(w, o, rec)) {
        wrestler_set_state_now(w, state::GrappleAttempt);
        w->state_step = 4;
        return 1;
    }
    w->flags_hi |= flags_hi::StrikeFromA;
    if (!(w->flags_lo & flags_lo::OnApron)) {  // not on the apron
        wrestler_set_state_now(w, state::Strike);
        return 1;
    }
    s32 new_state;
    // u16 tables of button masks indexed by ring_zone (s16, not checked)
    u32 zone_offset = 2u * (u32)(s32)w->ring_zone;
    if (mem_u16(A_SIDE_IN_DPAD + zone_offset) & buttons) {
        new_state = state::ApronStrikeIntoRing;
    } else if (mem_u16(A_SIDE_DPAD + zone_offset) & buttons) {
        new_state = state::ApronStrikeDownToFloor;
    } else if (o->flags_lo & flags_lo::InRing) {  // o in the ring
        new_state = state::ApronStrikeIntoRing;
    } else if (o->flags_lo & flags_lo::OnFloor) {  // o on the floor
        new_state = state::ApronStrikeDownToFloor;
    } else if (!(o->flags_lo & flags_lo::OnApron)) {  // o not on the apron
        return 1;
    } else {
        w->flags_hi &= (u32)~flags_hi::CounterClockwise;
        if (angle_diff(w->facing, mem_s32(rec + 12)) <= 0)
            w->flags_hi |= flags_hi::CounterClockwise;
        new_state = state::ApronStrikeAlongApron;
    }
    wrestler_set_state_now(w, new_state);
    return 1;
}

// N64 0x800E0088: w starts the ground grapple on a lying o. Returns 1 when it did, otherwise 0.
// - Needs: o not in flags_hi 0x10, o lying (flags_lo 0x400000), `dist` under body_radius_toward + 100,
//   both in the ring or both on the floor (flags_lo 0x140 in common), and, when w has flags_lo 0x9,
//   one of buttons 0xF00.
// - Then wrestler_pair_set_state_move(w 58, o 59), ground_side 0 (16 with buttons 0xC000 both and w's
//   flags_lo 0x80000), 1.
// No Mercy: input_stir (0x8013E870).
u8 input_stir(Wrestler *w, Wrestler *o, u16 buttons, f32 dist) {
    if (o->flags_hi & flags_hi::Busy)  // (flags_lo & 0 is tested too)
        return 0;
    if (!(o->flags_lo & flags_lo::Down))
        return 0;
    f32 body_reach = body_radius_toward(&o->pos, &w->point_120, o->facing);
    if (!((f64)dist < (f64)body_reach + 100.0))
        return 0;
    if (!((w->flags_lo & o->flags_lo) & (flags_lo::InRing | flags_lo::OnFloor)))
        return 0;
    if ((w->flags_lo & flags_lo::Noncombatant) && !(buttons & btn::DPad))
        return 0;
    w->flags_hi &= (u32)~flags_hi::FromCrouch;
    wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);
    w->ground_side = 0;
    if ((buttons & (btn::A | btn::B)) == (btn::A | btn::B) && (w->flags_lo & flags_lo::FinisherMode))
        w->ground_side = 16;
    return 1;
}

// N64 0x800A7418: lists the other wrestlers by xz distance from *point, nearest first. list holds four 12-byte
// entries {s8 slot; f32 distance; s32 angle}; unused entries keep slot -1.
// - All four slots set to -1.
// - Each record i (0..3): skipped when its s16 +0x02 is -1, when i is w's slot, when need_flags is nonzero and
//   the record has none of those flag bits, or when its flags_hi has 0x800; otherwise appended with the distance
//   and angle from *point to its point_120.
// - Then sorted by distance ascending (an exchange sort: entry j swaps with entry i when j's distance < i's).
void wrestler_dist_list(Wrestler *w, const Vec3 *point, void *list, u64 need_flags) {
    struct Entry {
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    };
    Entry *entries = (Entry *)list;
    u32 need_hi = (u32)(need_flags >> 32);  // sp+96
    u32 need_lo = (u32)need_flags;          // sp+100
    for (s16 i = 0; i < 4; i++)
        entries[i].slot = -1;
    s16 count = 0;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // ? the record is not in the match
            continue;
        if (i == (s8)w->slot)  // lb: the slot read signed
            continue;
        if (need_hi != 0 || need_lo != 0) {
            if ((other->flags_hi & need_hi) == 0 && (other->flags_lo & need_lo) == 0)
                continue;
        }
        if ((other->flags_hi & flags_hi::Airborne) != 0 || (other->flags_lo & 0) != 0)
            continue;
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } offset;  // sp+16: vec_xz_dist_angle's out record
        vec_xz_dist_angle((Vec3 *)point, &other->point_120, &offset);
        Entry *entry = &entries[count];
        entry->slot = (s8)i;
        entry->distance = offset.distance;
        entry->angle = offset.angle;
        count++;
    }
    for (s16 i = 0; i < count - 1; i++) {
        for (s16 j = i + 1; j < count; j++) {
            if (entries[j].distance < entries[i].distance) {  // c.lt.s
                Entry swap = entries[i];
                entries[i] = entries[j];
                entries[j] = swap;
            }
        }
    }
}

// N64 0x80096E2C: does nothing (jr ra). opponent_switch_nearest calls it with the wrestler's slot and its new
// opponent after switching targets; neither argument is read.
// No Mercy: nullsub_hud_a (0x800E144C).
void nullsub_3(s32 slot, s32 opponent) {
    (void)slot;
    (void)opponent;
}

}  // namespace revenge
