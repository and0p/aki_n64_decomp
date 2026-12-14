// rv_stand.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_stand.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x8009DD60: state 0x01, standing: the head look, the match-over exits, the illegal-man / cage /
// over-the-top exits, then health and spirit upkeep, the walk and the standing inputs in order.
// No Mercy: state_01_standing (0x800E5EB8).
// - Match over (0x800FADCF 0x40): flags_lo 0x4000 goes to the taunt (0x17) with 0x40, then (no return)
//   off the apron to 0x61 with 0x80, and on the floor to 0x17 (rule 0x100) or 0x70; else the turn
//   (flags_lo 0x140) and walk_step with no buttons.
// - No elimination-entry scan, no weapon release, no input_apron_dpad / weapon-grab / cage / ladder /
//   c-left inputs.
// - flags_lo 0x8000 sets 0x10000 before opponent_switch_nearest (No Mercy's opponent_switch_nearest).
// - Rule 0x04 with the floor (0x100) leaves to 0x70 (singles with 0x200, or teams).
// - flags_lo 0x03 without illegal_check leaves the ring (0x90) or the apron.
// - The turn, the slide checks and the crowd-weapon input are gated by walk_step's two halves.
// In order:
// - flags_hi 0x1000 (head look); the match-over branch (above).
// - flags_lo 0x8000 (out): 0x10000 too; opponent_switch_nearest(w, pressed) ends the frame.
// - Out: in the ring 0x82 (leave after the fall); on the apron off it (dir = ring_zone, 0x60).
// - stand_flags_update: 0x7E. Rule 0x04 on the floor: 0x70.
// - flags_lo 0x03 without illegal_check: in the ring 0x90, on the apron off it (0x60).
// - flags_lo 0x10: the inputs cleared. Rule 0x400 on the floor without 0x8000: flags_hi 0x10, flags_lo
//   0x800, the inputs cleared.
// - Turn toward the opponent (flags_lo 0x140), the counters reset, health_regen, spirit_update,
//   tag_reach_flags_update, walk_step; with a d-pad (low half) input_apron_dpad, climb, apron moves, c-up ropes;
//   with the high half the crowd weapon; then run, R, input_a, c-up opponent, L, flip, tag, stick.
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
            if ((u16)(g_match_rules >> 16) & (match_rules::FallsCountAnywhere >> 16)) {  // lhu of the upper half of g_match_rules
                wrestler_set_state_now(w, state::Taunt);  // 0x17
                return;
            }
            wrestler_set_state_now(w, state::WalkToClimb);  // 0x70
            return;
        }
        if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // in the ring or on the floor
            wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_hi::FaceOpponent << 32);  // the angle to the opponent; on arrival flags_hi 0x1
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
        mem_w8(A_CUR_IN_BYTE, 0);  // the s8 input byte (No Mercy's ctx->in_byte)
    }
    if ((u16)(g_match_rules >> 16) & (match_rules::OverTheTop >> 16)) {  // over the top
        w = g_cur_wrestler;
        if ((w->flags_lo & flags_lo::OnFloor) && !(w->flags_lo & flags_lo::Out)) {  // on the floor, not out
            w->flags_hi |= flags_hi::Busy;          // busy
            w->flags_lo |= flags_lo::OverTheTop;  // over the top
            g_cur_buttons = 0;
            g_cur_pressed = 0;
            mem_w8(A_CUR_IN_BYTE, 0);
        }
    }
    w = g_cur_wrestler;
    if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // in the ring or on the floor
        wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_hi::FaceOpponent << 32);
    w = g_cur_wrestler;
    wf<u16>(w, 0x40) = 0;  // the down count (No Mercy's down_count)
    // s16 per slot at 0x800F9D08 (No Mercy's run_timer); the slot is not checked.
    mem_w16(A_TRIP_COUNT + 2 * (s32)(s8)g_cur_slot, 0);
    w->runner_slot = -1;  // No Mercy's runner_slot
    health_regen(g_cur_wrestler, 1);
    spirit_update(g_cur_wrestler, g_cur_opponent, 1);
    tag_reach_flags_update(g_cur_wrestler);
    {
        // ? walk_step's result as a word: the low half is the d-pad gate, the high half the crowd-weapon
        // gate. keep_in_bounds (0x800D2CAC) returns 32 bits (zones 11 / 12 put bits in the high half) and
        // keep_in_bounds_self / walk_step pass v0 through untouched, so the high half is live in the
        // original; rv_bounds / rv_funcs declare keep_in_bounds_self u16, which truncates it on the host.
        u32 walked = walk_step(g_cur_wrestler, g_cur_opponent, g_cur_buttons, 0, mem_s32(A_OPP_DISTANCE));
        u16 dpad = (u16)(walked & 0xFFFF);
        if (dpad != 0) {
            if ((u8)input_apron_dpad(g_cur_wrestler, g_cur_buttons, dpad, 1))
                return;
            if (input_climb_turnbuckle(g_cur_wrestler, g_cur_opponent, g_cur_pressed, g_cur_buttons, mem_s8(A_CUR_IN_BYTE), dpad))
                return;
            if (input_apron_moves(g_cur_wrestler, g_cur_opponent, g_cur_buttons, g_cur_pressed, dpad))
                return;
            if (input_c_up(g_cur_wrestler, g_cur_buttons, g_cur_pressed, dpad))
                return;
        }
        if ((walked >> 16) != 0) {
            if (input_crowd_weapon(g_cur_wrestler, g_cur_buttons, g_cur_pressed, (u16)(walked >> 16)))  // a3: the open sides crossed
                return;
        }
    }
    if (input_run(g_cur_wrestler, g_cur_buttons))
        return;
    if (input_r(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)))  // the distance to the opponent
        return;
    // 0x800F9B08: the opponent record (dx, distance, dz, angle at 0x800F9B08..0x800F9B14), by address.
    if (input_a(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_cup_opponent(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_l(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_flip_opponent(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
        return;
    if (input_tag(g_cur_wrestler, g_cur_buttons, g_cur_pressed))
        return;
    input_stick(g_cur_wrestler, g_cur_opponent, mem_s8(A_CUR_IN_BYTE));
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
//   flags_lo 0x40000 (start the special: state_counter 0x01, flags_lo 0x80000, taunt_stir_check on the
//   opponent), 0x80000 and 0x01 and the partner's flags_hi 0x10000000.
// - The stick-down crouch is tested before the moves (and on the apron skipped) with
//   |angle_diff(2048, stick)| < 170.
// - The animation comes from anim_style, move_stat_count(w, 63 / 0) replaces aux_timer,
//   turnbuckle_spirit_bonus is No Mercy's taunt_hold_opponent and input_a is its taunt_stir_check.
// - The end of a taunt: move_apply_hit(w, w, o) (No Mercy's hit_move_copy / spirit_exchange) unless self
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
//   more off the start angle (not with counter 0x01 or an opponent with flags_lo 0x01): 190 / 189 by the
//   opponent's 0x80000, counter 0x01. Inputs (run, R, input_a, c-up, L; all but input_a then
//   apron_line_snap). The slide and bounds (4.0); at the animation's end the hit, taunt_stir_check,
//   anim_end_apply, stand (4237 from the apron line), move_use_count.
// - Steps 2 / 3: move 191 (speed 1) the same way (R on pressed), ending in 0x2B.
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
            mem_w8(0x800FADCF, (u8)(mem_u8(0x800FADCF) | match_flags1::PostMatchPose));  // the post-match pose (No Mercy's PostMatchPose)
            g_cur_wrestler->state_step = 4;
            return;
        }
        w = g_cur_wrestler;
        if (!(w->flags_lo & flags_lo::OnApron)) {  // not on the apron
            // The stick (s16 at 0x800FABD4 / 0x800FAF9E, No Mercy's in_s16_a / in_s16_b) pointing down.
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
            w->state_counter |= 1;
            s16 anim;
            if (w->flags_lo & flags_lo::OnApron) {  // on the apron
                wrestler_start_move(w, (s8)g_cur_slot, 194);
                anim = anim_style(g_cur_wrestler, 0);
            } else {
                wrestler_start_move(w, (s8)g_cur_slot, 190);
                anim = anim_style(g_cur_wrestler, 0);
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
                if ((u32)(s32)partner_opponent >= 4) RV_UNDECOMPILED("state_17_taunt: partner's opponent out of range");  // the original does not check
                if (g_wrestlers[partner_opponent].flags_hi & flags_hi::HitFlash)
                    move_id = 189;
            }
        } else {
            move_id = (w->flags_lo & flags_lo::OnApron) ? 194 : 189;
        }
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, (s16)move_id);
        s16 anim = anim_style(g_cur_wrestler, 0);
        w = g_cur_wrestler;
        if (!(w->flags_lo & flags_lo::OnApron)) {  // not on the apron: a tag partner taunting the same move
            Wrestler *partner = g_cur_partner;
            if ((s8)w->slot != (s8)partner->slot && !(partner->flags_lo & flags_lo::RingsideAlly) && partner->state == state::Taunt &&
                partner->anim_frame < 10) {
                if (w->flags_lo & flags_lo::RingsideAlly) {
                    wrestler_start_move(w, (s8)w->slot, 193);  // the double taunt
                    anim = anim_style(g_cur_wrestler, 0);
                } else if (partner->move_num == move_id) {
                    wrestler_start_move(w, w->partner, partner->move_num);
                    anim = anim_style(g_cur_wrestler, 0);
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
            w->flags_hi |= flags_hi::ApronLine;  // on the apron line (No Mercy's flags8a ApronLine)
        Wrestler *o = g_cur_opponent;
        w = g_cur_wrestler;
        if (!(o->flags_lo & flags_lo::RingsideAlly) && !(w->state_counter & 1) && !(w->flags_lo & flags_lo::OnApron) && w->anim_frame < 7 &&
            mem_s8(A_CUR_IN_BYTE) != 0) {
            s32 stick = vec_xz_angle((f32)mem_s16(A_CUR_STICK_X), (f32)mem_s16(A_CUR_STICK_Y));
            if (abs_i(angle_diff(mem_s32(0x800EB3F0 + 4 * (s32)(s8)g_cur_slot), stick)) >= 1537) {
                s32 move_id = (g_cur_opponent->flags_lo & flags_lo::FinisherMode) ? 190 : 189;
                wrestler_start_move(g_cur_wrestler, (s8)g_cur_opponent->slot, (s16)move_id);
                s16 anim = anim_style(g_cur_wrestler, 0);
                wrestler_set_anim(g_cur_wrestler, anim, 3);
                g_cur_wrestler->state_counter |= 1;
            }
        }
        if (input_run(g_cur_wrestler, g_cur_buttons) ||
            input_r(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE))) {
            apron_line_snap(g_cur_wrestler);
            return;
        }
        if (input_a(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
            return;
        if (input_cup_opponent(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) ||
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
        s16 anim = anim_style(g_cur_wrestler, 0);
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
        if (input_cup_opponent(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL))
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
        s16 anim = anim_style(g_cur_wrestler, 0);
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
                mem_w8(0x800FADCF, (u8)(mem_u8(0x800FADCF) & (u8)~match_flags1::PostMatchPose));  // the post-match pose off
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

// N64 0x800A7828: after a taunt, an opponent in the same place that is down and not busy is kept down.
// - The opponent: in the same place (both flags_lo 0x140), down (flags_lo 0x400000), not busy (flags_hi
//   0x10).
// - With taunt state_counter 0x01, or else chance_check(300): it is put straight into 0x2C (written, not
//   through wrestler_set_state_now), input_apron_dpad(o, 0, 0, 0), and step 4 (the stay-down path),
//   flags_lo 0x10000000.
// No Mercy: input_a (0x8013E798). Wrong pairing: this is No Mercy's taunt_stir_check (0x800EC238).
// Against that:
// - The taunt's state_counter 0x01 skips the roll; no sitting test.
// - The state is written directly with step / counter / state_flags 0, flags_hi 0x108 cleared and 0x10
//   set, flags_lo 0x10000000 cleared, then input_apron_dpad, step 4 and flags_lo 0x10000000 set.
void taunt_stir_check(Wrestler *w, Wrestler *o) {
    // The 64-bit flag pairs anded with a high-word mask of 0: only flags_lo counts.
    if (!(w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)))  // not both in the ring or both on the floor
        return;
    if (o->flags_hi & flags_hi::Busy)  // busy
        return;
    if (!(o->flags_lo & flags_lo::Down))  // not down
        return;
    if (!(w->state_counter & 1) && !chance_check(300))
        return;
    o->state = state::LyingDown;  // 0x2C
    o->state_step = 0;
    o->state_counter = 0;
    o->state_flags = 0;
    o->flags_hi = (o->flags_hi & ~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    o->flags_lo = o->flags_lo & ~flags_lo::RunAgain;
    input_apron_dpad(o, 0, 0, 0);
    o->state_step = 4;  // the stay-down path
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
// - The amount and flash timer are per-slot RDRAM tables (No Mercy: finisher_heat / hit_flash_timer in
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
        // s16 per slot at 0x800FAF50: the last health change (No Mercy's finisher_heat); the slot is not checked.
        mem_w16(A_LAST_HEALTH_CHANGE + 2 * (s32)(s8)w->slot, (u16)abs_i(amount));
        if (amount < 0) {
            w->flags_hi |= flags_hi::HitFlash;  // hit flash
            mem_w16(A_HIT_FLASH_TIMER + 2 * (s32)(s8)w->slot, 30);  // the flash timer per slot (No Mercy's hit_flash_timer)
        }
    } else if (mode == 2) {
        mem_w16(A_LAST_HEALTH_CHANGE + 2 * (s32)(s8)w->slot, 0);
    }
}

// N64 0x800D8DF0: whether a wrestler may act.
// - Yes outside tag matches (match type 0x200), under the tag rule 0x40, for the legal man (flags_lo
//   0x200) or while the partner pins / holds / carries (partner's flags_hi 0x6000).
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
    if (w->partner_flags[0] & flags_hi::InHold)  // the partner's flags_hi: pinning / holding / carrying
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
//   sets idle_flags here).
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
            (mem_u32(w->attrs + 0x3C) & 0x100000) &&  // header trait (low word; the high word masked with 0)
            // u16 per ring_zone at 0x800E3CD0: the d-pad toward the floor from that side
            (mem_u16(A_SIDE_DPAD + 2 * (s32)w->ring_zone) & buttons)) {
            wrestler_set_state_now(w, state::ApronDiveMove271);  // 0x67
            return 1;
        }
    }
    if ((w->flags_lo & flags_lo::OnApron) && (o->flags_lo & flags_lo::InRing) &&  // w on the apron, o in the ring
        (mem_u32(w->attrs + 0x3C) & 0x2000000) &&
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
    if (!(mem_u32(w->attrs + 0x3C) & 0x80000))
        return 0;
    if (!(buttons & btn::DPad))  // no d-pad
        return 0;
    if (dpad_diagonal_quadrant(buttons) != -1)  // a diagonal
        return 0;
    weapon_release(w);
    w->dir = dpad_to_side_any(w, walk_bits);
    wrestler_set_state_now(w, state::ApronMove);  // 0x65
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
        if (i == w->runner_slot)  // No Mercy's runner_slot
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
            wf<u8>(w, 0x354) = o->slot;  // lbu / sb
            wrestler_set_state_now(w, state::LeapfrogRunner);  // 0x89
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
// - The pick-up reach is lying_body_dist + 100 (No Mercy: running_ground_attack_check at 100) and needs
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
        f32 reach = lying_body_dist(&o->pos, &w->point_120, o->facing);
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
        wrestler_pair_set_state_move(w, state::CornerPullDownAttacker, o, state::CornerPullDownDefender);  // 0x34 / 0x35
        return 1;
    }
    weapon_release(w);
    wrestler_set_state_now(w, state::Blocking);  // 0x40
    return 1;
}

// N64 0x800DF5C4: the turnbuckle inputs from standing.
// No Mercy: input_climb_turnbuckle (0x8013E280).
// - Takes (w, o, pressed, buttons, in_byte, walk_bits); the corner comes from nearest_corner(w, 0, 1).
// - In the ring C-down (pressed 0x4) with the d-pad matching any bit of the corner's mask climbs (0x0A
//   step 1, no move_num) when can_climb_turnbuckle, else state 0x18 unless flags_lo 0x01 (No Mercy:
//   nothing).
// - The A case needs the d-pad equal to the corner's mask, the opponent in the ring and down (flags_lo
//   0x40 / 0x400000) and header trait 0x400000 (No Mercy 0x4000), state 0x66.
// - The in_byte case is 0x18 always (No Mercy picks by weapon) and clears the weapon flags.
// - The apron case tests can_climb_turnbuckle before the d-pad, keeps the side bit in flags_hi 0x80
//   (No Mercy flags8a), and sets state_step 1 instead of move_num.
// In order:
// - In the ring (flags_lo 0x40): dir = the corner w is at (nearest_corner), -1 none.
//   - C-down, the d-pad touching the corner's mask (u16 per corner at 0x800E4000), corner free:
//     can_climb_turnbuckle: up (0x0A, step 1); else without flags_lo 0x01 state 0x18.
//   - A, the d-pad exactly the corner's mask, the opponent in the ring and down, trait 0x400000: 0x66.
//   - in_byte, the d-pad exactly the corner's mask, corner free, not flags_lo 0x01: 0x18.
// - On the apron (0x80) with C-down and can_climb_turnbuckle: the d-pad and walk_bits along the side
//   (u16 per ring_zone at 0x800E4008); side_input_check picks the corner (side - 1 with flags_hi 0x80,
//   else the side); free: up (0x0A, step 1).
u8 input_climb_turnbuckle(Wrestler *w, Wrestler *o, u16 pressed, u16 buttons, u8 in_byte, u16 walk_bits) {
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
                (mem_u32(w->attrs + 0x3C) & 0x400000)) {  // header trait (low word)
                weapon_release(w);
                wrestler_set_state_now(w, state::AerialAttackAtDownedOpponent);  // 0x66
                return 1;
            }
            if (in_byte != 0 && (buttons & btn::DPad) == mem_u16(0x800E4000 + 2 * (s32)w->dir) &&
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
// - Both in the ring, the opponent running (flags_lo 0x100000) whipped (flags86 0x20) and its facing
//   not within 112 of the angle to it nor further than 1935 off: the trip (0x19).
// - At a dazed opponent (0x2D) in the same place (ring / floor) within 85: the spin pair 0x83 / 0x84.
// - cover_try at the distance.
// - In the ring or on the floor and not flags_lo 0x09: the grapple evade (0x5F).
// No Mercy: input_l (0x8013EB58).
// - Takes (w, o, buttons, toward); no weapon (0x8B) case (each state change clears the weapon flags
//   instead).
// - The trip has no trait test.
// - The cover / corner / upside-down cases are gone (cover_try stands in for the cover).
// - No apron dodge at the end.
u8 input_l(Wrestler *w, Wrestler *o, u16 buttons, u32 toward) {
    if (!(buttons & btn::L))  // L
        return 0;
    // 64-bit flag tests throughout: the flags_hi halves are masked with 0.
    if ((w->flags_lo & o->flags_lo & flags_lo::InRing) &&  // both in the ring
        (o->flags_lo & flags_lo::Running) &&  // running
        (o->flags86 & flags86::Whipped)) {  // whipped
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
// No Mercy: state_6E_drop_down (0x8011E748). Revenge's handler is only a call to state_61_climb_onto_body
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
        amount = mem_u8(w->attrs + 2);  // attrs is the N64 address of the attribute record
    } else {
        every = 60;
        amount = mem_u8(w->attrs + 1);
    }
    timer = 0x800EB490 + 2 * (s32)(s8)w->slot;  // re-read by the original
    if (mem_s16(timer) < every)
        return;
    mem_w16(timer, 0);
    wrestler_add_health(w, (s8)amount, 1);
}

// N64 0x800E06C0: the control-stick input from stand (1 when it acted): the weapon flags cleared, then
// the grapple attempt 0x44 at step 3 with flags78 0x200000 when move_allowed(w, o, 86) allows it, else
// the taunt 0x17.
// No Mercy: input_stick (0x8013F538). No cage-wall test; the weapon flags are cleared before the test
// (No Mercy drops the weapon only on the move path); the test is move_allowed with 86 (No Mercy
// move_allowed 94).
u8 input_stick(Wrestler *w, Wrestler *o, s8 in_byte) {
    if (in_byte == 0)
        return 0;
    weapon_release(w);
    if (move_allowed(w, o, 86)) {
        wrestler_set_state_now(w, state::GrappleAttempt);
        w->state_step = 3;
        w->flags78 = flags78::FinisherCalled;
        return 1;
    }
    wrestler_set_state_now(w, state::Taunt);
    return 1;
}

// N64 0x800E2400: outside the ring (flags_lo 0x100), pressing 0x08 with the d-pad held toward the
// crowd (the bit of 0x800E3CEE by dpad_dir8, also in buttons) starts the crowd-weapon grab 0x7D
// facing the side the d-pad gives (dir; | 0x2000 on sides 1 / 3 with d-pad 0x2000). 1 when it acted.
// No Mercy: input_apron_dpad (0x8013D8BC). A different function (pairing wrong): No Mercy's walks
// along the apron; this one takes a weapon from the crowd (World Tour's input_crowd_weapon).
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

}  // namespace revenge
