// vp_stand.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_stand.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F3F64: state 0x01, standing.
// - Sets flags8a 0x100.
// - After the match (0x80175791 bit 0x40): with end_flags 0x04 the post-match exits (in the ring 0x1B;
//   on the apron dir = ring_zone and 0x78; then on the floor / +0x5C 0x40 0x87, or 0x1B under rule
//   0x100), else turn to the opponent and walk_step.
// - During the match: the fall-over exits (0x98 in the ring, 0x77 off the apron), the run-in check
//   (end_flags 0x100 and sound 1), the illegal man (0x94), rule 0x04 on the floor (0x87), a spare slot
//   that may not stay (0xA8 / 0x77), the input locks, the per-frame resets, regen / spirit /
//   tag_reach_flags_update, walk_step and the input handlers.
// No Mercy: state_01_stand (0x800E5EB8).
// - Post-match: no CageFallOff, and the end_flags 0x04 exits do not return between checks (in the ring
//   0x1B, then apron 0x78, then floor 0x87 / 0x1B can all run in one frame).
// - The off-apron exit copies ring_zone into +0x84 instead of a zone_info table read.
// - No weapon_release before 0x98.
// - A new rule-0x04 check (floor, tag / 0x10200 types) into 0x87 after the illegal-man return.
// - walk_step takes (ctx, buttons, 0, ctx->+0x30), mode 0 not 2, and returns two 16-bit masks: the low
//   one gates four handlers (the first also called with 0 when it is 0, result ignored), the high one
//   five more; dpad_held is stored only after the first handler declines.
// - A new call point_rule_caption_check before walk_step; no ladder-climb handler at the end.
void state_01_stand(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u32 walk_result, dpad_low, dpad_high;  // declared here: the off_apron jumps pass over their use
    w->flags8a |= flags8a::HeadLook;
    if (mem_u8(0x80175791) & match_flags1::MatchOver) {  // match flags byte (No Mercy's g_match_flags[1]): the match is over
        w = ctx->self;
        if (w->end_flags & end_flags::WonFall) {
            // ? the three exits below do not return between them: the original can set several states
            // in one frame (translated literally).
            if (w->flags5c & flags5c::InRing)  // in the ring
                wrestler_set_state_now(w, state::Taunt);  // 0x1B taunt
            w = ctx->self;
            if (w->flags5c & flags5c::OnApron) {  // on the apron
                w->dir = w->ring_zone;  // ? +0x84 (types.h: dir) takes the ring zone here
                wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78
            }
            w = ctx->self;
            if (!(w->flags5c & (flags5c::OnFloor | flags5c::RaisedPlace)))
                return;
            if (!(g_match_rules & match_rules::FallsCountAnywhere)) {
                wrestler_set_state_now(w, state::WalkToClimb);  // 0x87 walk_to_climb
                return;
            }
            wrestler_set_state_now(w, state::Taunt);  // 0x1B taunt
            return;
        }
        if (w->flags5c & (flags5c::InRing | flags5c::OnFloor | flags5c::RaisedPlace))
            wrestler_turn_toward(w, ctx->facing_to_opponent, 341, flags8a::FaceOpponent);
        walk_step(ctx, 0, 0, ctx->opp_distance);
        return;
    }
    w = ctx->self;
    if (w->end_flags & end_flags::Out) {
        w->end_flags |= end_flags::OutSettled;
        w = ctx->self;
    }
    if (opponent_switch_nearest(w, ctx->pressed))  // No Mercy's opponent_switch_nearest in this place
        return;
    w = ctx->self;
    if (w->end_flags & end_flags::Out) {  // lost a fall
        if (w->flags5c & flags5c::InRing) {
            wrestler_set_state_now(w, state::LeaveAfterFall);  // 0x98 leave_after_fall
            return;
        }
        if (w->flags5c & flags5c::OnApron)
            goto off_apron;
    }
    w = ctx->self;
    if (w->flags_f1 & flags_f1::EliminationEntry) {
        w->flags_f1 &= (u8)~flags_f1::EliminationEntry;
        s32 self_slot = ctx->self->slot;
        s32 i;
        for (i = 0; i < 4; i++) {
            if (i == self_slot)
                continue;
            const Wrestler *o = &g_wrestlers[i];
            if (!(o->flags5c & flags5c::OnFloor) || !(o->end_flags & end_flags::Out) || (o->flags_f1 & flags_f1::NextEntrantPending) || o->state == state::RunIn)  // 0xA7 run_in
                break;
        }
        if (!(i < 4)) {
            // Every other wrestler is on the floor, out of the fall and not running in.
            ctx->self->end_flags |= end_flags::LastStanding;
            host_sfx(1);
            return;
        }
    }
    if (stand_flags_update(ctx->self)) {
        wrestler_set_state_now(ctx->self, state::IllegalManReturn);  // 0x94 illegal_return
        return;
    }
    if (g_match_rules & match_rules::InRingOnly) {
        w = ctx->self;
        if (w->flags5c & flags5c::OnFloor) {  // on the floor
            if (((g_match_type & match_type::Singles) && (w->flags_e9 & flags_e9::Legal)) || (g_match_type & (match_type::Tag | match_type::TripleThreat))) {
                wrestler_set_state_now(ctx->self, state::WalkToClimb);  // 0x87 walk_to_climb
                return;
            }
        }
    }
    w = ctx->self;
    if ((w->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn)) && !illegal_check(w)) {
        w = ctx->self;
        if (w->flags5c & flags5c::InRing) {
            wrestler_set_state_now(w, state::IllegalManLeave);  // 0xA8 illegal_leave
            return;
        }
        if (w->flags5c & flags5c::OnApron)
            goto off_apron;
    }
    if (ctx->self->flags_f1 & flags_f1::NextEntrantPending) {
        ctx->buttons = 0;
        ctx->pressed = 0;
        ctx->in_byte = 0;
    }
    if ((g_match_rules & match_rules::OverTheTop) && (ctx->self->flags5c & flags5c::OnFloor) && !(ctx->self->end_flags & end_flags::Out)) {
        w = ctx->self;
        w->flags5c |= flags5c::Busy;
        ctx->self->end_flags |= end_flags::OverTheTop;
        ctx->buttons = 0;
        ctx->pressed = 0;
        ctx->in_byte = 0;
    }
    ctx->self->down_count = 0;
    ctx->self->run_timer = 0;
    ctx->self->runner_slot = -1;
    ctx->self->run_counter = -1;
    w = ctx->self;
    if (w->flags5c & (flags5c::InRing | flags5c::OnFloor | flags5c::RaisedPlace))
        wrestler_turn_toward(w, ctx->facing_to_opponent, 341, flags8a::FaceOpponent);
    health_regen(ctx->self, 1);
    spirit_update(ctx->self, 1);
    tag_reach_flags_update(ctx->self);
    point_rule_caption_check(ctx->self);
    walk_result = walk_step(ctx, ctx->buttons, 0, ctx->opp_distance);
    if (input_apron_to_place40(ctx))  // No Mercy's input_apron_dpad in this place
        return;
    dpad_low = walk_result & 0xFFFF;
    ctx->self->dpad_held = (s32)walk_result;
    if (dpad_low) {
        if (input_apron_dpad(ctx, dpad_low, 1) || input_climb_turnbuckle(ctx, dpad_low) ||
            input_apron_moves(ctx, dpad_low) || input_c_up(ctx, dpad_low))
            return;
    } else {
        input_apron_dpad(ctx, 0, 0);  // result not used
    }
    dpad_high = walk_result >> 16;
    if (dpad_high) {
        if (input_place40_to_apron(ctx, dpad_high) || input_c_up_drop_down(ctx, dpad_high) ||
            input_floor_climb_side(ctx, dpad_high) || input_place40_dive(ctx, dpad_high) ||
            input_weapon_grab(ctx, dpad_high))
            return;
    }
    if (input_run(ctx) || input_r(ctx) || input_a(ctx) || input_cup_opponent(ctx) || input_l(ctx) ||
        input_c_left_held(ctx) || input_tag(ctx))
        return;
    input_stick(ctx);
    return;

off_apron:
    w = ctx->self;
    w->dir = w->ring_zone;  // ? +0x84 (types.h: dir) takes the ring zone here
    wrestler_set_state_now(ctx->self, state::DropDown);  // 0x77 climb_onto
}

// N64 0x800F4508: state 0x09, on the apron, dodging back while holding the ropes (6958), then
// standing; kept in bounds (scale 2) and the illegal-man bits every frame.
// No Mercy: state_09_apron_dodge (0x800E638C). No difference found beyond the animation id.
void state_09_apron_dodge(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
    tag_reach_flags_update(ctx->self);
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 6958, 2);
        ctx->self->state_step++;
    } else if (w->state_step == 1) {
        if (w->anim_frames_left <= 0)
            wrestler_set_state_now(w, state::Standing);  // standing
    }
}

// N64 0x800F45A0: state 0x1B, taunts, the apron wait and the post-match pose.
// - Step 0: keeps the stick angle per slot (0x8015D9C0) and turns it into a side.
//   - After the match: weapon_release and step 4 (match flag 0x20).
//   - In the ring / floor with the stick down (side 2): step 7.
//   - With spirit_update 5 (state_counter 0x03): move 234 on the apron or 230, taunt_hold_opponent and
//     the opponent's down_count 0.
//   - Else 234 / 230 with flags_ee 0x04, 234 on the apron, 229 / 228 / 227 by the side (up / left-right
//     / none), and a partner (rec_b) in this state on the same move within 10 frames makes it a double
//     taunt from the partner.
// - Step 1: on the apron flags8a 0x800; pushing the stick 1537 or more off the start angle in the first
//   7 frames (not with state_counter 0x01, the opponent's flags_e9 0x01 or on the apron) switches to 230
//   or a random 227-229 / 231; the inputs; slide and bounds at 4; at the end flags8c 0x80, apply_damage,
//   taunt_stir_check, anim_end_apply, spirit_update 6 (without state_counter 0x02), then standing (with
//   6843 from wrestler_snap_to_rope_line).
// - Steps 2 / 3: move 231 (speed 1), ending through move_event.
// - Steps 4-6: the post-match pose (move 235), count_timer 30 sets frame bit 0x04 for the winner; at its
//   end a 195 - length (or 15) countdown with anim_pick 7, reaching 0 with frame bit 0x100 sets frame
//   bit 0x01 and clears match flag 0x20, floored at -30.
// - Steps 7 / 8: 7567 (flags5c 0x01), then step 2.
// No Mercy: state_1B_taunt (0x800E67F0).
// - No call_flags (guest referee) d-pad taunt in step 0 or input_stick in step 1; no weapon (flags_ef
//   0x01) branch.
// - Spirit path: set_anim right after start_move, no state_counter 0x10 for 230, no counter 0x04 /
//   aux_timer / move_anim2 bookkeeping anywhere (no move +0x20 0x1000000 test, no 90% restore, no
//   "animation + 1" second part).
// - Step 1's stick switch tests state_counter 0x01 and the apron instead of call_flags / 0x29.
// - keep_in_bounds scale always 4.
// - The end of step 1 calls one apply_damage(w, w, o) (No Mercy hit_move_copy + spirit_exchange) skipped
//   only when w is on the floor (+0x5C 0x20) and o is not, always calls taunt_stir_check, calls
//   anim_end_apply after them, then spirit_update 6 (new).
// - Step 3 ends on move_event(ctx, 0) with no anim_end_apply and no state change (No Mercy 0x30).
// - Step 5 has no counter-0x04 branch and anim_end_apply follows the countdown set-up.
// - Animation 6843 / 7567 for 11745 / 12168.
void state_1B_taunt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    tag_reach_flags_update(w);
    switch ((u32)(s32)w->state_step) {
    case 0: {
        w->flags8c &= (u16)~flags8c::TauntDone;
        // ctx +0x18 / +0x1C: the stick x / y (s32; No Mercy's in_s16_a / in_s16_b)
        mem_w32(0x8015D9C0 + 4u * (u32)ctx->slot,
                (u32)vec_xz_angle((f32) * (s32 *)ctx->_unk18, (f32)ctx->in_s16_b));
        s32 side = angle_to_side(mem_s32(0x8015D9C0 + 4u * (u32)ctx->slot));
        if (mem_u8(0x80175791) & match_flags1::MatchOver) {  // the match is over
            weapon_release(w);  // No Mercy's weapon_release(w, 0) in this place
            w->state_step = 4;
            mem_w8(0x80175791, mem_u8(0x80175791) | match_flags1::PostMatchPose);
            return;
        }
        if (!(w->flags5c & flags5c::OnApron) && side == 2) {  // stick down, not on the apron
            w->state_step = 7;
            return;
        }
        if (spirit_update(w, 5)) {
            w->state_counter |= 3;
            if (w->flags5c & flags5c::OnApron)
                wrestler_start_move(w, ctx->slot, 234);
            else
                wrestler_start_move(w, ctx->slot, 230);
            wrestler_set_anim(w, anim_style(w, 0), 3);
            taunt_hold_opponent(ctx);
            o->down_count = 0;
            w->state_step = w->state_step + 1;
            return;
        }
        s32 move_id;
        if (w->flags_ee & flags_ee::FinisherMode) {
            move_id = (w->flags5c & flags5c::OnApron) ? 234 : 230;
        } else if (w->flags5c & flags5c::OnApron) {
            move_id = 234;
        } else if (side == 1) {
            move_id = 229;
        } else if (side == 3) {
            move_id = 228;
        } else {
            move_id = 227;
        }
        wrestler_start_move(w, ctx->slot, move_id);
        s32 anim = anim_style(w, 0);
        if (!(w->flags5c & flags5c::OnApron)) {
            Wrestler *partner = ctx->rec_b;
            if (w->slot != partner->slot && !(partner->flags_e9 & flags_e9::RingsideAlly) &&
                partner->state == state::Taunt && partner->anim_frame < 10 && partner->move_num == move_id) {
                wrestler_start_move(w, w->partner, move_id);  // the double taunt, from the partner
                anim = anim_style(w, 0);
            }
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = w->state_step + 1;
        return;
    }
    case 1:
        if (w->flags5c & flags5c::OnApron)
            w->flags8a |= flags8a::ApronLine;
        if (!(o->flags_e9 & flags_e9::RingsideAlly) && !(w->state_counter & 1) && !(w->flags5c & flags5c::OnApron) && w->anim_frame < 7 &&
            ctx->in_byte != 0) {
            s32 stick_angle = vec_xz_angle((f32) * (s32 *)ctx->_unk18, (f32)ctx->in_s16_b);
            if (abs_i(angle_diff(mem_s32(0x8015D9C0 + 4u * (u32)ctx->slot), stick_angle)) >= 1537) {
                s32 move_id = 230;
                if (!(o->flags_ee & flags_ee::FinisherMode)) {
                    move_id = rand_pool_next() & 3;
                    if (move_id == 3)
                        move_id = 4;
                    move_id += 227;
                }
                wrestler_start_move(w, o->slot, move_id);
                wrestler_set_anim(w, anim_style(w, 0), 3);
                w->state_counter |= 1;
            }
        }
        if (input_run(ctx) || input_r(ctx)) {
            wrestler_snap_to_rope_line(w);
            return;
        }
        if (input_a(ctx))
            return;
        if (input_cup_opponent(ctx) || input_l(ctx) || input_c_left_held(ctx)) {
            wrestler_snap_to_rope_line(w);
            return;
        }
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        w->flags8c |= flags8c::TauntDone;
        if (!(w->flags5c & flags5c::OnFloor) || (o->flags5c & flags5c::OnFloor))
            apply_damage(w, w, o);
        taunt_stir_check(w, o);
        anim_end_apply(w);
        if (!(w->state_counter & 2))
            spirit_update(w, 6);
        if (wrestler_snap_to_rope_line(w)) {
            wrestler_set_state(w, state::Standing);  // standing
            wrestler_set_anim(w, 6843, 2);
        } else {
            wrestler_set_state_now(w, state::Standing);  // standing
        }
        return;
    case 2:
        wrestler_start_move(w, ctx->slot, 231);
        wrestler_set_anim(w, anim_style(w, 0), 1);
        if (spirit_update(w, 5)) {
            w->state_counter |= 3;
            taunt_hold_opponent(ctx);
        }
        w->state_step = w->state_step + 1;
        return;
    case 3:
        if (input_run(ctx))
            return;
        if ((ctx->pressed & btn::R) && input_r(ctx))
            return;
        if (input_a(ctx) || input_cup_opponent(ctx) || input_l(ctx) || input_c_left_held(ctx))
            return;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (!move_event(ctx, 0))
            return;
        w->flags8c |= flags8c::TauntDone;
        if (!(w->flags5c & flags5c::OnFloor) || (o->flags5c & flags5c::OnFloor))
            apply_damage(w, w, o);
        taunt_stir_check(w, o);
        return;
    case 4:
        wrestler_start_move(w, w->slot, 235);  // the post-match pose
        wrestler_set_anim(w, anim_style(w, 0), 3);
        w->count_timer = 0;
        w->state_step = w->state_step + 1;
        return;
    case 5: {
        w->count_timer = (u16)(w->count_timer + 1);
        // 0x80174EF8: the fall's winner (No Mercy's A_FALL_WINNER); 0x80174EF4: the frame bits
        // (No Mercy's g_frame_bits)
        if ((s16)w->count_timer == 30 && w->slot == mem_s32(A_FALL_WINNER))
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | frame_bits::RecordStopped);
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        s32 anim_length = w->anim_player[4];
        s32 countdown = (anim_length < 181) ? 195 - anim_length : 15;
        w->count_timer = (u16)countdown;
        if (w->slot == mem_s32(A_FALL_WINNER))
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | frame_bits::RecordStopped);
        anim_end_apply(w);
        wrestler_set_anim(w, anim_pick(ctx, 7, 0), 3);
        w->state_step = w->state_step + 1;
        return;
    }
    case 6:
        w->count_timer = (u16)(w->count_timer - 1);
        if (w->count_timer == 0 && w->slot == mem_s32(A_FALL_WINNER) && (mem_u32(A_FRAME_BITS) & frame_bits::EndReplay)) {
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | frame_bits::ReplayRequest);  // start the replay
            mem_w8(0x80175791, mem_u8(0x80175791) & (u8)~match_flags1::PostMatchPose);
        }
        if ((s16)w->count_timer < -29)
            w->count_timer = (u16)-30;
        return;
    case 7:
        w->flags5c |= flags5c::Busy;
        wrestler_set_anim(w, 7567, 3);
        w->state_step = w->state_step + 1;
        return;
    case 8:
        w->flags5c |= flags5c::Busy;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x800F9DC0: after a taunt, an opponent sharing the ring or floor (+0x5C 0x28 in both) that is
// not in a move (0x01), is down (0x200) and not 0x400 is sent with chance 300 into state 0x34 step 4
// (wrestler_set_state_now inlined).
// No Mercy: taunt_stir_check (0x800EC238). The place mask is 0x28 (No Mercy 0x3C5), the down / not
// sitting bits are flags5c 0x200 / 0x400 (No Mercy flags80 0x08 / 0x10); the target state is 0x34.
void taunt_stir_check(Wrestler *w, Wrestler *o) {
    if (!(w->flags5c & o->flags5c & (flags5c::InRing | flags5c::OnFloor)))
        return;
    u16 o_flags = o->flags5c;
    if (!(o_flags & flags5c::Busy) && (o_flags & flags5c::Down) && !(o_flags & flags5c::Sitting) && chance_check(300)) {
        wrestler_set_state_now(o, state::LyingDown);  // 0x34 down (inlined in the original, same stores)
        o->state_step = 4;
    }
}

// N64 0x80130730: adds to health (capped by +0x28, the maximum; floored at 0).
// - At 0 in a slot 0 / 1 with match type 0x100: the run-in roll for its side (chance 500; under 0x1000
//   once only, chance 250).
// - Mode 0 and 2 also remember the amount (+0x3A) and flash on a loss; mode 2 changes nothing else.
// No Mercy: wrestler_add_health (0x8011CD60). No difference found beyond the masks (0x100 / 0x1000
// for No Mercy's 0x1000 / 0x400000) and addresses.
void wrestler_add_health(Wrestler *w, s32 amount, s32 mode) {
    if (mode != 2) {
        w->health = (s16)(w->health + amount);
        s16 max = w->health_max;  // health maximum (No Mercy's health_max)
        if (max < w->health)
            w->health = max;
        if (!(w->health > 0)) {
            w->health = 0;
            if ((g_match_type & match_type::Singles) && w->slot < 2) {
                // 0x80175848: the run-in flags (No Mercy's A_RUNIN_FLAGS); 0x80153900 / 0x80153904:
                // per-slot u16 bits, armed / rolled once
                if (g_match_type & match_type::Championship) {
                    if (!(mem_u16(0x80153904 + 2 * w->slot) & mem_u16(A_RUNIN_FLAGS))) {
                        if (chance_check(250))
                            mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | mem_u16(0x80153900 + 2 * w->slot));
                        mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | mem_u16(0x80153904 + 2 * w->slot));
                    }
                } else if (chance_check(500)) {
                    mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | mem_u16(0x80153900 + 2 * w->slot));
                }
            }
        }
    }
    if (mode == 0 || mode == 2) {
        w->finisher_heat = (s16)abs_i(amount);
        if (amount < 0) {
            w->hit_flash_timer = 30;
            w->flags_ee |= flags_ee::HitFlash;
        }
    }
}

// N64 0x801308E0: op 0 restarts, op 1 the regen tick: every 60 frames (90 with bonus_flags 0x02)
// adds the attribute record's regen (+3, or +4 with the bit) with wrestler_add_health mode 1.
// No Mercy: health_regen (0x8011CF14). No difference found.
void health_regen(Wrestler *w, s32 op) {
    if (op == 0) {
        w->regen_timer = 0;
        return;
    }
    if (op != 1)
        return;
    s32 every, amount;
    if (w->bonus_flags & bonus_flags::Bled) {
        every = 90;
        amount = mem_s8(w->attrs + 4);
    } else {
        every = 60;
        amount = mem_s8(w->attrs + 3);
    }
    w->regen_timer = (s16)(w->regen_timer + 1);
    if (w->regen_timer < every)
        return;
    w->regen_timer = 0;
    wrestler_add_health(w, amount, 1);
}

// N64 0x80133A6C: whether a spare slot (flags_e9 & 3) is allowed in now.
// - Under match types 0x10400: only an in-play wrestler (flags_e9 0x08).
// - Under 0x100: counts the in-play wrestlers on the floor (+0x5C 0x20) and the fresh run-ins (flags_f1
//   0x02); flags_e9 0x01 passes with partner_flags80 & 3 or a count, 0x02 also when fresh, 0x08 always.
// - Then in tag (0x200): in play, or on the floor not running, or idle_check.
// No Mercy: illegal_check (0x801203D0). Masks only: types 0x10400 / 0x100 / 0x200 (No Mercy 0xC000 /
// 0x21000 / 0x2000), in play flags_e9 0x08 (No Mercy 0x10; the first test 0x14), floor flags5c 0x20
// (No Mercy location 0x04), partner_flags80 0x03 (No Mercy 0xC0), state 3 running.
s32 illegal_check(Wrestler *w) {
    u32 type = g_match_type;
    if (type & (match_type::Elimination | match_type::TripleThreat))
        return (w->flags_e9 & flags_e9::Legal) != 0;
    if (type & match_type::Singles) {
        s32 in_play = 0;
        for (s32 i = 0; i < 4; i++) {
            Wrestler *o = &g_wrestlers[i];
            if (o->roster_id == -1)  // empty slot (No Mercy's roster_id)
                continue;
            if (o->flags_e9 & flags_e9::Legal)
                in_play += (o->flags5c & flags5c::OnFloor) != 0;
            else if (o->flags_e9 & flags_e9::RunIn)
                in_play += (o->flags_f1 & flags_f1::FreshRunIn) != 0;
        }
        if ((w->flags_e9 & flags_e9::RingsideAlly) && ((w->partner_flags80 & flags_72::InHold) != 0 || in_play != 0))
            return 1;
        if (w->flags_e9 & flags_e9::RunIn) {
            if (w->flags_f1 & flags_f1::FreshRunIn)
                return 1;
            if ((w->partner_flags80 & flags_72::InHold) != 0 || in_play != 0)
                return 1;
        }
        if (w->flags_e9 & flags_e9::Legal)
            return 1;
    }
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (w->flags_e9 & flags_e9::Legal)
        return 1;
    if ((w->flags5c & flags5c::OnFloor) && w->state != state::Running)  // on the floor, not running
        return 1;
    return idle_check(w) ? 1 : 0;
}

// N64 0x80148610: whether a wrestler may act: 1 except in tag matches (0x200) without rule 0x40, for
// a wrestler not in play (flags_e9 0x08 clear) unless its partner_flags80 has 0x03 without 0x20, when
// no in-play wrestler who has not lost a fall is on the floor (+0x5C 0x20); then 0.
// No Mercy: wrestler_may_act (0x80137D90).
// - No arena check (No Mercy: arena < 10 only).
// - Type 0x200 (No Mercy 0x2000); in play flags_e9 0x08 (0x10).
// - partner_flags80 is a byte tested 0x03 / 0x20 (No Mercy 0xC0 / 0x400).
// - The loop returns 1 when one is on the floor (No Mercy: when one is not in the ring or on the apron,
//   location & 3 clear).
s32 wrestler_may_act(Wrestler *w) {
    if (!(g_match_type & match_type::Tag))
        return 1;
    if (g_match_rules & match_rules::NoTag)
        return 1;
    if (w->flags_e9 & flags_e9::Legal)
        return 1;
    u8 partner_flags = w->partner_flags80;
    if ((partner_flags & flags_72::InHold) && !(partner_flags & flags_72::NoPartnerSave))
        return 1;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1 || (o->end_flags & end_flags::Out) || !(o->flags_e9 & flags_e9::Legal))
            continue;
        if (o->flags5c & flags5c::OnFloor)
            return 1;
    }
    return 0;
}

// N64 0x801486E0: the idle flags of a wrestler who may not act; non-zero sends it to state 0x94.
// - Returns 0 (idle_flags 0x05 cleared) when it may act, or with act_flags 0x0E clear:
//   - on the apron in its side's corner zone (0x80154500 by slot & 2);
//   - or with +0x5C 0x40 in a slot with bit 0x02 and point_120.z below 300.
// - Else sets idle_flags 0x01 and returns idle_flags 0x02.
// No Mercy: stand_flags_update (0x80137E74). New: the +0x5C 0x40 branch (slot & 2, point_120.z <
// 300.0 compared in f64) when not on the apron; the corner table is 0x80154500.
s32 stand_flags_update(Wrestler *w) {
    if (wrestler_may_act(w)) {
        w->idle_flags &= (u8)~(idle_flags::OutOfPlace | idle_flags::TaggedOut);
        return 0;
    }
    if (!(w->act_flags & (act_flags::Perched | act_flags::ClimbingDown | act_flags::Taunting))) {
        u16 place = w->flags5c;
        if (place & flags5c::OnApron) {  // on the apron
            s32 side_offset = (u16)w->slot & 2;
            if (w->ring_zone == mem_s8(0x80154500 + side_offset) || w->ring_zone == mem_s8(0x80154501 + side_offset)) {
                w->idle_flags &= (u8)~(idle_flags::OutOfPlace | idle_flags::TaggedOut);
                return 0;
            }
        } else if (place & flags5c::RaisedPlace) {
            if (((u16)w->slot & 2) && (f64)w->point_120.z < 300.0) {
                w->idle_flags &= (u8)~(idle_flags::OutOfPlace | idle_flags::TaggedOut);
                return 0;
            }
        }
    }
    w->idle_flags |= idle_flags::OutOfPlace;
    return (w->idle_flags & idle_flags::OutOfPlaceTooLong) != 0;
}

// N64 0x80148884: in tag matches (0x200, not rule 0x40), the illegal partner's idle bits (0x08 /
// 0x10) by state:
// - standing on the apron / +0x5C 0x40;
// - running on the apron before step 4;
// - the apron dodge;
// - the turnbuckle perch with act_flags 0x0A (0x10);
// - the taunt's step 1 on the apron;
// - the apron partner (0x08 before step 2, else 0x10).
// No Mercy: tag_reach_flags_update (0x80137FD0). Masks and states only: tag type 0x200 (No Mercy 0x2000);
// on the apron flags5c 0x10 (No Mercy location 0x02), standing also with 0x40 (mask 0x50); states 1,
// 3, 9, 10, 27, 151.
void tag_reach_flags_update(Wrestler *w) {
    if (!(g_match_type & match_type::Tag))
        return;
    if (g_match_rules & match_rules::NoTag)
        return;
    if (w->partner == w->slot)
        return;
    u8 bits = 0;
    switch (w->state) {
    case state::Standing:  // standing
        if (w->flags5c & (flags5c::OnApron | flags5c::RaisedPlace))
            bits = idle_flags::TagReachSide;
        break;
    case state::Running:  // run
        if ((w->flags5c & flags5c::OnApron) && w->state_step < 4)
            bits = idle_flags::TagReachSide;
        break;
    case state::ApronDodge:  // apron dodge
        bits = idle_flags::TagReachSide;
        break;
    case state::TurnbucklePerch:  // 0x0A turnbuckle perch
        if (w->act_flags & (act_flags::Perched | act_flags::Taunting))
            bits = idle_flags::TagReachCorner;
        break;
    case state::Taunt:  // 0x1B taunt
        if (w->state_step == 1 && (w->flags5c & flags5c::OnApron))
            bits = idle_flags::TagReachSide;
        break;
    case state::ApronPartnerWaiting:  // 0x97 apron partner
        bits = w->state_step < 2 ? idle_flags::TagReachSide : idle_flags::TagReachCorner;
        break;
    default:
        break;
    }
    w->idle_flags = (u8)((w->idle_flags & (u8)~(idle_flags::TagReachSide | idle_flags::TagReachCorner)) | bits);
}

// N64 0x8014C050: the apron grapple / springboard move at `o` (0 for none) by w's trait word attrs
// +0x34.
// - At an opponent with byte +0x72 bits 0x03 set (in a hold or carry): 274 for states 0x47 / 0x48 and
//   0x60 / 0x61, 273 / 274 for 0x4B-0x4E by the move record's flag 0x800000 (set: 273), 273 for 0x88 /
//   0x89, 281 for 0x8B before step 3 with flags5c 0x48, else 273.
// - Otherwise 275 when move 275 is allowed (returned without the trait test), else 274 at a downed one
//   (flags5c 0x200), 273 at a standing one.
// - 273 needs traits 0x20000, 274 0x40000, 281 0x400000.
// No Mercy: apron_grapple_start (0x8013B884).
// - The hold / carry test is the byte at +0x72 (bits 0x03, bit 0x01 picking o's own move record) where
//   No Mercy tests flags80 0xC0 / 0x40.
// - The state numbers are shifted (0x44/0x45 -> 0x47/0x48, 0x48-0x4B -> 0x4B-0x4E, 0x7F/0x80 ->
//   0x88/0x89, 0x82 -> 0x8B).
// - States 0x60 / 0x61 (the place of No Mercy's ChainMove pair 0x5D / 0x5E by the +3 shift) also give
//   274, a case No Mercy does not have.
// - The move record's flag word is at +0x1C (No Mercy +0x20).
// - The carry case tests flags5c 0x48 (No Mercy location 1).
// - The downed test is flags5c 0x200 (No Mercy flags80 0x08).
// - The trait word is attrs +0x34 (No Mercy +0x38).
s32 apron_grapple_start(const Wrestler *w, const Wrestler *o) {
    s32 move_id = 273;
    if (((Wrestler *)o)->flags_72 & flags_72::InHold) {  // in a hold or carry (No Mercy's flags80 0xC0)
        switch (o->state) {
        case state::PinAttacker: case state::PinDefender:  // 0x47 / 0x48 (No Mercy's pin pair 0x44 / 0x45 here)
        case state::MountAttacker: case state::MountDefender:  // 0x60 / 0x61
            move_id = 274;
            break;
        case state::GroundHoldAttacker: case state::GroundHoldDefender: case state::PinFromMoveAttacker:
        case state::PinFromMoveDefender: {  // 0x4B-0x4E (No Mercy's ground hold / pin-from-move pairs 0x48-0x4B)
            // the move record: o's own with +0x72 bit 0x01, else its opponent's
            u32 move_rec;
            if (((Wrestler *)o)->flags_72 & flags_72::Holding) {
                move_rec = o->move;
            } else {
                if ((u32)o->opponent >= 4)  // the original does not check the slot
                    VP_UNDECOMPILED("apron_grapple_start: opponent slot out of range");
                move_rec = g_wrestlers[o->opponent].move;
            }
            move_id = (mem_u32(move_rec + 0x1C) & 0x800000) ? 273 : 274;
            break;
        }
        case state::RearLiftAttacker: case state::RearLiftDefender:  // 0x88 / 0x89 (No Mercy's RearLift pair 0x7F / 0x80 here)
            move_id = 273;
            break;
        case state::CarryDefender:  // 0x8B (No Mercy's CarryDefender here)
            if (o->state_step < 3 && (o->flags5c & (flags5c::InRing | flags5c::RaisedPlace)))
                move_id = 281;
            break;
        default:
            break;
        }
    } else {
        if (move_allowed(w, o, 275))  // move 275 allowed (No Mercy's move_allowed)
            return 275;
        move_id = (o->flags5c & flags5c::Down) ? 274 : 273;  // downed / standing
    }
    u32 trait_bit = move_id == 273 ? 0x20000 : (move_id == 274 ? 0x40000 : 0x400000);
    return (mem_u32(w->attrs + 0x34) & trait_bit) ? move_id : 0;
}

// N64 0x8014DC30: A on the apron (or at the ropes). `dpad` is the low half of walk_step's result
// (state_01_stand).
// - Unless rules 0x404:
//   - in the ring (flags5c 0x08) at an opponent outside (0x20): dir from the d-pad (0x800F9CA4) and
//     state 0x7B, weapon dropped (with the global byte 0x800B5D14 == 4 only when dir is not 0 or
//     |x| > 160);
//   - on the apron (0x10) at an opponent outside, trait 0x8000 and the buttons on the ring zone's first
//     table (0x80153C50): state 0x7E (the same 0x800B5D14 / dir 0 / |x| test, without a dir update).
// - Then, from 0x50 at an opponent in the ring (0x08) with `dpad` on the zone's second table
//   (0x80153C58), when w may act: apron_grapple_start's move into 0x80 (weapon dropped, +0x58 bit 0x01
//   with flags5c 0x40).
// - From the ring at an opponent with flags5c 0x40, d-pad up in `dpad` and |x| < 160: the same with
//   +0x58 bit 0x02.
// - Last, at a downed opponent (0x200) sharing flags5c 0x48, trait 0x2000 and a straight d-pad: weapon
//   dropped, dir from the d-pad, state 0x7C.
// No Mercy: input_apron_moves (0x8013D630).
// - Takes `dpad` as a second argument (No Mercy reads the buttons and zone_info).
// - The rules mask is 0x404 (No Mercy 0x400).
// - Nothing reads the zone record (+0x26 / +0x28 sides): the tests are flags5c bits of both wrestlers
//   and the ring-zone d-pad tables 0x80153C50 / 0x80153C58.
// - No facing-to-wall test (No Mercy's 0xC0 dive with vec_cos_angle).
// - The first two branches test the global byte 0x800B5D14 == 4 with dir 0 / ring_zone 0 and
//   |pos.x| > 160; the first branch sets dir (0x800F9CA4) and drops the weapon after the state change;
//   the second has no weapon drop.
// - The apron-grapple test calls wrestler_may_act before apron_grapple_start (No Mercy after) and
//   stores move_num before testing it.
// - A second apron-grapple branch (from the ring at an opponent with flags5c 0x40, d-pad up,
//   |x| < 160) is new; both set +0x58 (state_counter) bits.
// - The last branch sets dir from 0x800F9CA4 (No Mercy joint_zone) and needs the opponent downed by
//   flags5c 0x200 with a shared 0x48 bit.
// - States are No Mercy's +9 (0x72 -> 0x7B, 0x75 -> 0x7E, 0x77 -> 0x80, 0x73 -> 0x7C).
s32 input_apron_moves(WrestlerCtx *ctx, u16 dpad) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (!(ctx->pressed & btn::A))
        return 0;
    if (!(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop))) {
        if ((w->flags5c & flags5c::InRing) && (o->flags5c & flags5c::OnFloor)) {
            s16 side = (s16)dpad_side_for_facing(w, dpad);  // the direction the d-pad points, 0-3
            w->dir = side;
            // ? 0x800B5D14: a global byte (an arena / ring kind?); with 4, dir 0 needs |x| > 160
            if (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar || side != ring_side::Far ||
                160.0 < (f64)absf(w->pos.x)) {
                wrestler_set_state_now(w, state::RopeTaunt);  // 0x7B (No Mercy's RopeTaunt here)
                weapon_release(w);  // drops the weapon
                return 1;
            }
        }
        if ((w->flags5c & flags5c::OnApron) && (o->flags5c & flags5c::OnFloor) && (mem_u32(w->attrs + 0x34) & 0x8000)) {
            s16 zone = w->ring_zone;
            if (mem_u16(A_SIDE_DPAD + 2 * (s32)zone) & ctx->buttons) {
                if (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar || zone != ring_side::Far ||
                    160.0 < (f64)absf(w->pos.x)) {
                    wrestler_set_state_now(w, state::ApronDiveMove271);  // 0x7E (No Mercy's ApronDiveMove271 here)
                    return 1;
                }
            }
        }
    }
    if ((w->flags5c & (flags5c::OnApron | flags5c::RaisedPlace)) && (o->flags5c & flags5c::InRing) && (mem_u16(A_SIDE_IN_DPAD + 2 * (s32)w->ring_zone) & dpad) &&
        wrestler_may_act(w)) {
        w->move_num = (s16)apron_grapple_start(w, o);
        if (w->move_num != 0) {
            wrestler_set_state_now(w, state::ApronToRingMove);  // 0x80 (No Mercy's ApronToRingMove here)
            weapon_release(w);
            if (w->flags5c & flags5c::RaisedPlace)
                w->state_counter |= 1;  // ? +0x58 used as flag bits
            return 1;
        }
    }
    if ((w->flags5c & flags5c::InRing) && (o->flags5c & flags5c::RaisedPlace) && (dpad & btn::DUp) && (f64)absf(w->pos.x) < 160.0) {
        w->move_num = (s16)apron_grapple_start(w, o);
        if (w->move_num != 0) {
            wrestler_set_state_now(w, state::ApronToRingMove);  // 0x80
            weapon_release(w);
            w->state_counter |= 2;  // ? +0x58 used as flag bits
            return 1;
        }
    }
    u16 o_flags = o->flags5c;
    if (!(w->flags5c & o_flags & (flags5c::InRing | flags5c::RaisedPlace)))
        return 0;
    if (!(o_flags & flags5c::Down))  // the opponent is down
        return 0;
    if (!(mem_u32(w->attrs + 0x34) & 0x2000))
        return 0;
    u16 buttons = ctx->buttons;
    if (!(buttons & btn::DPad))
        return 0;
    if (dpad_diagonal_quadrant(buttons) != -1)
        return 0;
    weapon_release(w);
    w->dir = (s16)dpad_side_for_facing(w, dpad);
    wrestler_set_state_now(w, state::ApronMove);  // 0x7C (No Mercy's ApronMove here)
    return 1;
}

// N64 0x8014E100: 1 when the wrestler may act (wrestler_may_act), or else when `dpad` has no bit
// pointing toward its own team's side: ring zone 0 / 1 for slots with bit 0x02 (0x200 / 0x400), 2 / 3
// for the others (0x100 / 0x800); other zones count as clear.
// No Mercy: may_act_b (0x8013D9FC). The d-pad comes in as the second argument (No Mercy reads
// w->dpad_held).
s32 may_act_b(const Wrestler *w, u16 dpad) {
    if (wrestler_may_act((Wrestler *)w))  // declared without const where it is defined
        return 1;
    u32 mask = 0;
    if (w->slot & 2) {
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
    return (mask & dpad) == 0;
}

// N64 0x8014E6C8: C-up with d-pad left / right (both in the buttons and in `dpad_hi`, the high half of
// walk_step's result) by a wrestler with flags5c 0x40, at pos.z < 528, when 0x80133A34 allows it (no
// rules 0x404, or flags_e9 bits 0x03, or end_flags 0x01): dir 1 (right) or 3 (left) and state 0x77.
// No Mercy: input_weapon_grab_zone (0x80143060). A different action: No Mercy tests C-left at a wall
// with weapons (zone_info +0x28 0x40, +0x26 sides) and starts the pickup 0x91 / 0x8E / 0x8D by what w
// holds; this tests C-up (pressed 0x08), d-pad 0x300 in buttons & `dpad_hi`, flags5c 0x40, pos.z <
// 528 and 0x80133A34, sets dir 1 / 3 and starts 0x77 (the place of No Mercy's DropDown 0x6E by the +9
// shift of this state range).
s32 input_c_up_drop_down(WrestlerCtx *ctx, u16 dpad_hi) {
    Wrestler *w = ctx->self;
    if (!(w->flags5c & flags5c::RaisedPlace))
        return 0;
    if (!(ctx->pressed & btn::CUp))  // C-up
        return 0;
    if (!(ctx->buttons & dpad_hi & (btn::DLeft | btn::DRight)))  // d-pad left / right
        return 0;
    if (!((f64)w->pos.z < 528.0))
        return 0;
    if (!may_leave_ring(w))
        return 0;
    ctx->self->dir = (ctx->buttons & btn::DRight) ? ring_side::Right : ring_side::Left;
    wrestler_set_state_now(ctx->self, state::DropDown);  // 0x77
    return 1;
}

// N64 0x8014EABC: corner climbs.
// - In the ring (flags5c 0x08), at the corner 0x8013E200 finds (dir; -1 none):
//   - C-down with the d-pad at it (0x801547D0 by corner), the corner free and a dive available
//     (climb_check): climbs up for it (0x0A, move_num);
//   - A with the d-pad at it, an opponent down in the ring (flags5c 0x208), trait 0x4000 and the corner
//     free: weapon dropped, 0x7D;
//   - the stay-down input (in_byte) with the d-pad at a free corner, unless flags_e9 0x01: weapon
//     dropped, the corner taunt 0x1C.
// - On the apron (0x10), C-down with a dive available and `dpad` & buttons along the ring zone
//   (0x801547D8): climbs the corner ahead (dir the zone, or zone - 1 with flags8a 0x04 by
//   side_input_check) when it is free.
// No Mercy: input_climb_turnbuckle (0x8013E280).
// - Takes `dpad` as a second argument (No Mercy reads w->dpad_held).
// - The corner search 0x8013E200 takes w and a null point (No Mercy nearest_corner(&point_120, 1)).
// - In the ring each input repeats the d-pad / corner_free test itself (No Mercy tests them once before
//   all three).
// - The opponent test reads +0x5C as one 32-bit word (flags5c 0x208, No Mercy location 1 and flags80
//   0x08) and is made before the trait test.
// - The corner taunt always drops the weapon and is 0x1C (No Mercy 0x1B with a weapon, else 0x1C).
// - The A move is 0x7D (No Mercy 0x74); the tables are 0x801547D0 / 0x801547D8.
s32 input_climb_turnbuckle(WrestlerCtx *ctx, u16 dpad) {
    Wrestler *w = ctx->self;
    if (w->flags5c & flags5c::InRing) {
        w->dir = (s16)nearest_corner(w, 0, 1);  // the corner w is at (No Mercy's nearest_corner)
        if (w->dir != ring_corner::None) {
            if (ctx->pressed & btn::CDown) {  // C-down
                if ((ctx->buttons & btn::DPad) == mem_u16(0x801547D0 + 2 * (s32)ctx->self->dir) && corner_free(ctx->self)) {
                    s32 move_id = climb_check(ctx->self, ctx->rec_a);
                    if (move_id) {
                        ctx->self->move_num = (s16)move_id;
                        wrestler_set_state_now(ctx->self, state::TurnbucklePerch);  // 0x0A (No Mercy's TurnbucklePerch)
                        return 1;
                    }
                }
            }
            if (ctx->pressed & btn::A) {  // A
                w = ctx->self;
                const Wrestler *o = ctx->rec_a;
                if ((ctx->buttons & btn::DPad) == mem_u16(0x801547D0 + 2 * (s32)w->dir) &&
                    (((u32)o->flags5c << 16 | o->flags88) & 0x2080000) == 0x2080000 &&  // flags5c 0x208: down in the ring
                    (mem_u32(w->attrs + 0x34) & 0x4000) && corner_free(w)) {
                    weapon_release(ctx->self);
                    wrestler_set_state_now(ctx->self, state::AerialAttackAtDownedOpponent);  // 0x7D (No Mercy's AerialAttackAtDownedOpponent here)
                    return 1;
                }
            }
            if (ctx->in_byte != 0) {
                w = ctx->self;
                if ((ctx->buttons & btn::DPad) != mem_u16(0x801547D0 + 2 * (s32)w->dir))
                    goto apron;
                if (!corner_free(w))
                    goto apron;
                if (ctx->self->flags_e9 & flags_e9::RingsideAlly)
                    goto apron;
                weapon_release(ctx->self);
                wrestler_set_state_now(ctx->self, state::CornerTaunt);  // 0x1C (No Mercy's CornerTaunt)
                return 1;
            }
        }
    }
apron:
    w = ctx->self;
    if (!(w->flags5c & flags5c::OnApron))
        return 0;
    if (!(ctx->pressed & btn::CDown))
        return 0;
    s32 move_id = climb_check(w, ctx->rec_a);
    if (!move_id)
        return 0;
    w = ctx->self;
    if (!(ctx->buttons & (dpad & mem_u16(0x801547D8 + 2 * (s32)w->ring_zone))))
        return 0;
    w->flags8a &= (u16)~flags8a::CounterClockwise;
    s32 corner = ctx->self->ring_zone;
    if (side_input_check(ctx->self, dpad) == 1) {
        corner = (corner - 1) & 3;
        ctx->self->flags8a |= flags8a::CounterClockwise;
    }
    ctx->self->dir = (s16)corner;
    if (!corner_free(ctx->self))
        return 0;
    ctx->self->move_num = (s16)move_id;
    wrestler_set_state_now(ctx->self, state::TurnbucklePerch);  // 0x0A
    return 1;
}

// N64 0x8014EFE4: A held from standing.
// - Clears flags8a 0x80.
// - The stir / ground move (input_stir), with the weapon dropped after it.
// - Then, with A held: sets flags8a 0x80 from the taunt (0x1B), and on the apron (flags5c 0x10) with
//   trait attrs +0x30 bit 0x04 the strike across the ropes, otherwise the grapple attempt 0x53.
// No Mercy: input_a (0x8013E798).
// - No cage branch (location 0x400, 0xCF) and no weapon branch (0x8B) before input_stir.
// - The weapon is dropped here after input_stir succeeds (No Mercy drops it inside input_stir).
// - The apron branch to apron_strike_start (flags5c 0x10, attrs +0x30 0x04) is new.
// - The grapple attempt is 0x53 (No Mercy 0x50).
s32 input_a(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags8a &= (u16)~flags8a::FromTaunt;
    if (input_stir(ctx->self, ctx->rec_a, ctx->buttons)) {
        weapon_release(ctx->self);
        return 1;
    }
    if (!(ctx->buttons & btn::A))
        return 0;
    w = ctx->self;
    if (w->state == state::Taunt)  // 0x1B, the taunt
        w->flags8a |= flags8a::FromTaunt;
    w = ctx->self;
    if ((w->flags5c & flags5c::OnApron) && (mem_u32(w->attrs + 0x30) & 4)) {
        apron_strike_start(ctx);
        return 1;
    }
    wrestler_set_state_now(ctx->self, state::GrappleAttempt);  // 0x53 (No Mercy's GrappleAttempt here)
    return 1;
}

// N64 0x8014F0B8: the ground move at a lying opponent.
// - Needs A held (bit 15), or C-left with a d-pad.
// - At an opponent down and not flags5c 0x01 (one word read of +0x5C: flags5c 0x200 without 0x001),
//   sharing a flags5c 0x68 bit, within 100 (running_ground_attack_check): starts the pair 0x49 / 0x4A,
//   ground_side 0 (A) or 0x20 (C-left), plus 0x10 with A+B and flags_ee 0x04.
// - With flags_e9 0x01 only C-left works, and the A bit is ignored.
// No Mercy: input_stir (0x8013E870).
// - No place test on the C-left path (No Mercy location 0x85).
// - The opponent test is one 32-bit read of +0x5C (flags5c 0x201 == 0x200; No Mercy flags80 9 == 8).
// - The shared place mask is flags5c 0x68 (No Mercy location 0x3C5).
// - No weapon drop here (input_a drops it after).
// - The pair is 0x49 / 0x4A (No Mercy 0x46 / 0x47).
s32 input_stir(Wrestler *w, Wrestler *o, u16 held) {
    if (!(held & btn::A)) {
        if (!(held & btn::CLeft))
            return 0;
        if (!(held & btn::DPad))
            return 0;
    }
    if ((((u32)o->flags5c << 16 | o->flags88) & 0x2010000) != 0x2000000)  // flags5c 0x200 without 0x001
        return 0;
    if (!(w->flags5c & o->flags5c & (flags5c::InRing | flags5c::OnFloor | flags5c::RaisedPlace)))
        return 0;
    if (!running_ground_attack_check(w, o, 100.0f, nullptr, 0))
        return 0;
    u16 buttons = held;
    if (w->flags_e9 & flags_e9::RingsideAlly) {
        if (!(held & btn::CLeft))
            return 0;
        buttons = held & (u16)~btn::A;
    }
    w->flags8a &= (u16)~flags8a::FromCrouch;
    wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);  // the pair 0x49 / 0x4A (No Mercy's wrestler_pair_set_state_move, GroundGrapple pair)
    w->ground_side = (buttons & btn::A) ? 0 : (s32)ground_side::Reposition;
    if ((buttons & (btn::A | btn::B)) == (btn::A | btn::B) && (w->flags_ee & flags_ee::FinisherMode))
        w->ground_side |= ground_side::FinisherGrab;
    return 1;
}

// N64 0x8014F1F0: R held from standing.
// - On the apron (flags5c 0x10): state 9.
// - At a downed opponent (flags5c 0x200 without 0x001) sharing a 0x68 bit within 100: the pick-up pair
//   0x3B / 0x3C.
// - At an opponent slumped in the corner (frame_flags 0x01, not 0x02) both in the ring (shared 0x08)
//   within 120: the pair 0x3D / 0x3E.
// - At one with frame_flags 0x08 likewise: the pair 0x43 / 0x44.
// - Else the block 0x4F.
// - Every result but the apron one drops the weapon first.
// No Mercy: input_r (0x8013E9C4).
// - No cage test (location 0x400) and no weapon branch (0x8B): the weapon is dropped before each pair
//   move and the block instead.
// - Place masks are flags5c 0x10 (apron), 0x68 (shared, No Mercy 0x3C5) and 0x08 (ring, No Mercy 1),
//   tested by each corner case itself (No Mercy tests the ring once and blocks when it fails, which
//   comes to the same result).
// - The downed test is flags5c 0x200 / 0x001 (No Mercy flags80 0x08 / 0x01).
// - running_ground_attack_check gets a null angle pointer (No Mercy &angle).
// - The distance is the context's +0x30 (No Mercy the record's opp_distance).
// - States are No Mercy's +3 (0x38 -> 0x3B, 0x3A -> 0x3D, 0x40 -> 0x43, 0x4C -> 0x4F).
s32 input_r(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::R))
        return 0;
    Wrestler *w = ctx->self;
    u16 place = w->flags5c;
    if (place & flags5c::OnApron) {
        wrestler_set_state_now(w, state::ApronDodge);  // 0x09 (No Mercy's ApronDodge)
        return 1;
    }
    u16 o_place = ctx->rec_a->flags5c;
    if ((o_place & flags5c::Down) && !(o_place & flags5c::Busy) &&
        (place & o_place & (flags5c::InRing | flags5c::OnFloor | flags5c::RaisedPlace))) {
        if (running_ground_attack_check(ctx->self, ctx->rec_a, 100.0f, nullptr, 0)) {
            weapon_release(ctx->self);
            wrestler_pair_set_state_move(ctx->self, state::PickUpDownedOpponentAttacker, ctx->rec_a,
                                         state::PickUpDownedOpponentDefender);  // 0x3B / 0x3C (No Mercy's PickUpDownedOpponent pair here)
            return 1;
        }
    }
    Wrestler *o = ctx->rec_a;
    u8 o_frame_flags = o->frame_flags;
    if ((o_frame_flags & frame_flags::CornerSlumped) && !(o_frame_flags & frame_flags::CornerSlumpRising)) {
        w = ctx->self;
        if ((w->flags5c & o->flags5c & flags5c::InRing) && (f64)ctx->opp_distance < 120.0) {
            weapon_release(w);
            wrestler_pair_set_state_move(ctx->self, state::CornerPullDownAttacker, ctx->rec_a, state::CornerPullDownDefender);  // 0x3D / 0x3E (No Mercy's CornerPullDown pair here)
            return 1;
        }
    }
    o = ctx->rec_a;
    if (o->frame_flags & frame_flags::HeldUpsideDown) {
        w = ctx->self;
        if ((w->flags5c & o->flags5c & flags5c::InRing) && (f64)ctx->opp_distance < 120.0) {
            weapon_release(w);
            wrestler_pair_set_state_move(ctx->self, state::YankDownAttacker, ctx->rec_a, state::YankDownDefender);  // 0x43 / 0x44 (No Mercy's YankDown pair here)
            return 1;
        }
    }
    weapon_release(ctx->self);
    wrestler_set_state_now(ctx->self, state::Blocking);  // 0x4F (No Mercy's Blocking here)
    return 1;
}

// N64 0x8014F3AC: L held from standing.
// - With traits attrs +0x30 0x700000 at an opponent in the ring (shared flags5c 0x08) with flags5c 0x800
//   and flags86 0x20, when |0x8013F67C(o's facing, the angle to it)| is below 113 or above 1935
//   (unsigned (angle_gap - 113) >= 1823): 0x1D.
// - At a dazed opponent (0x35) sharing a 0x68 bit within 85: the pair 0x99 / 0x9A.
// - Under rules 0x100 or in the ring, unless flags_e9 0x03, at a downed opponent (0x200 without 0x001)
//   sharing 0x68 within 100: the cover pair 0x5E / 0x5F with trait attrs +0x30 0x4000, else 0x45 / 0x46.
// - In the ring at a corner-slumped opponent (frame_flags 0x01, not 0x02) within 120: the pair
//   0x3F / 0x40.
// - In the ring at one with frame_flags 0x08: the pair 0x43 / 0x44.
// - Else, at a 0x68 place and not flags_e9 0x01, the L evade 0x74; on the apron 9.
// - All but the apron state drop the weapon first.
// No Mercy: input_l (0x8013EB58).
// - No weapon branch (0x8B): the weapon is dropped before every result but the apron one.
// - The trait word is attrs +0x30 (No Mercy +0x34), the opponent tests flags5c 0x800 (No Mercy flags80
//   0x20).
// - The angle difference is 0x8013F67C (No Mercy angle_diff) with the context's angle to the opponent
//   (+0x38).
// - The cover needs rules 0x100 or w in the ring (flags5c 0x08), a test No Mercy does not have, and
//   picks 0x5E / 0x5F with trait 0x4000, a choice No Mercy does not have (else 0x45 / 0x46, No Mercy
//   0x42 / 0x43).
// - The corner cases test the ring (shared 0x08) each, and the yank-down is the same pair input_r uses.
// - The dazed pair is 0x99 / 0x9A (No Mercy 0x97 / 0x98).
// - The evade is 0x74 (No Mercy 0x6B), at flags5c 0x68 (No Mercy location 0x3C5).
// - Other states No Mercy's +3.
s32 input_l(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (!(ctx->buttons & btn::L))
        return 0;
    if ((mem_u32(w->attrs + 0x30) & 0x700000) && (w->flags5c & o->flags5c & flags5c::InRing) && (o->flags5c & flags5c::Running) &&
        (o->flags86 & flags86::Whipped)) {
        s32 angle_gap = abs_i(angle_diff(o->facing, ctx->facing_to_opponent));
        if ((u32)(angle_gap - 113) >= 1823) {
            weapon_release(w);
            wrestler_set_state_now(w, state::DuckingRunner);  // 0x1D (No Mercy's DuckingRunner)
            return 1;
        }
    }
    if (o->state == state::Dazed && (w->flags5c & o->flags5c & (flags5c::InRing | flags5c::OnFloor | flags5c::RaisedPlace)) && (f64)ctx->opp_distance < 85.0) {  // 0x35, dazed
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::SpinDazedOpponentAttacker, o, state::SpinDazedOpponentDefender);  // 0x99 / 0x9A (No Mercy's SpinDazedOpponent pair here)
        return 1;
    }
    if ((g_match_rules & match_rules::FallsCountAnywhere) || (w->flags5c & flags5c::InRing)) {
        if (!(w->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn)) && (w->flags5c & o->flags5c & (flags5c::InRing | flags5c::OnFloor | flags5c::RaisedPlace)) && (o->flags5c & flags5c::Down) && !(o->flags5c & flags5c::Busy) &&
            running_ground_attack_check(w, o, 100.0f, nullptr, 0)) {
            w->flags8a &= (u16)~flags8a::FromCrouch;
            weapon_release(w);
            if (mem_u32(w->attrs + 0x30) & 0x4000)
                wrestler_pair_set_state_move(w, state::MountFromSideAttacker, o, state::MountFromSideDefender);  // 0x5E / 0x5F
            else
                wrestler_pair_set_state_move(w, state::CoverFromStanding, o, state::PinStartDefender);  // 0x45 / 0x46 (No Mercy's CoverFromStanding / PinStartDefender here)
            return 1;
        }
    }
    u8 o_frame_flags = o->frame_flags;
    if ((o_frame_flags & frame_flags::CornerSlumped) && !(o_frame_flags & frame_flags::CornerSlumpRising) &&
        (w->flags5c & o->flags5c & flags5c::InRing) && (f64)ctx->opp_distance < 120.0) {
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::CornerPlaceOnTopAttacker, o, state::CornerPlaceOnTopDefender);  // 0x3F / 0x40 (No Mercy's CornerPlaceOnTop pair here)
        return 1;
    }
    if ((o->frame_flags & frame_flags::HeldUpsideDown) && (w->flags5c & o->flags5c & flags5c::InRing) && (f64)ctx->opp_distance < 120.0) {
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::YankDownAttacker, o, state::YankDownDefender);  // 0x43 / 0x44 (No Mercy's YankDown pair here)
        return 1;
    }
    if ((w->flags5c & (flags5c::InRing | flags5c::OnFloor | flags5c::RaisedPlace)) && !(w->flags_e9 & flags_e9::RingsideAlly)) {
        weapon_release(w);
        wrestler_set_state_now(w, state::GrappleEvade);  // 0x74 (No Mercy's GrappleEvade here)
        return 1;
    }
    if (w->flags5c & flags5c::OnApron) {
        wrestler_set_state_now(w, state::ApronDodge);  // 0x09 (No Mercy's ApronDodge)
        return 1;
    }
    return 0;
}

// N64 0x8014F820: the stay-down / taunt input (in_byte; 1 when it acted): the weapon is dropped; with
// move 102 allowed the grapple attempt 0x53 starts at step 3 with flags78 0x400000 (the taunt as a
// move), otherwise the taunt state 0x1B.
// No Mercy: input_stick (0x8013F538). No cage test (location 0x400); the weapon is dropped before the
// move test, so also on the taunt path (No Mercy drops it only for the move); the move is 102 (No Mercy
// 94); the grapple attempt is 0x53 (No Mercy 0x50).
s32 input_stick(WrestlerCtx *ctx) {
    if (ctx->in_byte == 0)
        return 0;
    weapon_release(ctx->self);
    if (move_allowed(ctx->self, ctx->rec_a, 102)) {  // move 102 allowed (No Mercy's move_allowed)
        wrestler_set_state_now(ctx->self, state::GrappleAttempt);  // 0x53 (No Mercy's GrappleAttempt here)
        ctx->self->state_step = 3;
        ctx->self->flags78 = flags78::FinisherCalled;
        return 1;
    }
    wrestler_set_state_now(ctx->self, state::Taunt);  // 0x1B (No Mercy's Taunt)
    return 1;
}

// N64 0x8014F914: whether no wrestler in an occupied slot (+0x18 not -1) is using the corner w->dir
// names: 0 if one is slumped in it (state 0x18, step under 5), perched on it (0x0A), taunting on it
// (0x1C), in state 0x7D, or has frame_flags bit 0x08 set; else 1. The scan includes w's own slot.
// No Mercy: corner_free (0x8013F820). No difference found.
s32 corner_free(const Wrestler *w) {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // empty slot (No Mercy's roster_id)
            continue;
        if (o->dir != w->dir)
            continue;
        if (o->state == state::SlumpedInCorner && o->state_step < 5)  // slumped in the corner, early steps
            return 0;
        if (o->state == state::TurnbucklePerch   // turnbuckle perch
            || o->state == state::CornerTaunt   // corner taunt
            || o->state == state::AerialAttackAtDownedOpponent)  // No Mercy's AerialAttackAtDownedOpponent (0x74 there)
            return 0;
        if (o->frame_flags & frame_flags::HeldUpsideDown)
            return 0;
    }
    return 1;
}

// N64 0x800F4E44: state 0x1C, a taunt on the corner: flags5c bit 0 every frame.
// - Step 0: clears flags8c 0x80, starts move 232, clears flags8a 0x01, plays the style animation (mode 2) and
//   places the pair.
// - Then the slide into place, and at the move event 0x2000 flags8c 0x80.
// No Mercy: state_1C_corner_taunt (0x800E7380).
// - No spirit_update(w, 5) or taunt_hold_opponent in step 0, and no hit_move_copy / spirit_exchange at the
//   event; the event mask is 0x2000 (No Mercy 0).
// - The flag set every frame is flags5c 0x01 (No Mercy flags80 0x01).
// - pair_scripted_place takes a third argument, 0.
void state_1C_corner_taunt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags5c |= flags5c::Busy;
    if (w->state_step == 0) {
        w->flags8c &= (u16)~flags8c::TauntDone;
        wrestler_start_move(w, w->slot, 232);
        w->flags8a &= (u16)~flags8a::FaceDown;
        wrestler_set_anim(w, anim_style(w, 0), 2);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
    } else if (w->state_step != 1) {
        return;
    }
    pair_slide_step(w, nullptr);
    if (move_event(ctx, 0x2000))
        w->flags8c |= flags8c::TauntDone;
}

// N64 0x80131E54: state 0x77, climbing in or up (flags5c 0x100 every frame).
// - Step 0: from the apron (flags5c 0x10) into the ring, 7483, dir from ring_zone, step 4. Otherwise
//   state_counter 0x01 when eliminated (end_flags 0x01), when may_leave_ring allows it or a legal man (not
//   illegal_check) has flags_e9 0x03; else state_counter 0x04 on side 0 with 0x800B5D14 == 4 and |x| below
//   160; else the weapon is dropped. Then anim_pick's 1 and the slide into place.
// - Step 1 (flags5c 0x01), once there:
//   - Already in the 0x40 place: 8206 and step 4.
//   - For state_counter 0x04 (or side 0 / 0x800B5D14 4 / |x| < 160): flags5c 0x40 and the climb by build
//     (8211 / 8213 / 8215 / 8209), step 3.
//   - For state_counter 0x01 with flags_ef 0x01: 7811 and state_counter 0x02, step 3.
//   - Else the climb onto the apron by build (7470 / 7484 / 7464 below 128 health / 7467 or 7464), step 2.
// - Step 2: bounds (8.0, as in the ring); at the end + 2 (end_flags 0x01, may_leave_ring with C-up held, or
//   a legal man with flags_e9 0x03) or + 1 to the animation and step.
// - Step 3: the slide toward the side (768 / 3072 by dir) and bounds (8.0 in the 0x40 place, else 4.0 as in
//   the ring); with state_counter 0x02 step + 1 from frame 33; the events.
// - Step 4: the slide and bounds (4.0, as on the floor), the events.
// No Mercy: state_6F_climb_onto (0x8011EBC0). Rewritten:
// - No Mercy's places (steps, announce table, raised places, cage wall, corner steps, ladders) and its
//   weapon / illegal-man climb are not here.
// - The steps are 0-4 (No Mercy 0-5) and every mask, animation and test is this game's (see differences).
void state_77_drop_down(WrestlerCtx *ctx) {
    ctx->self->flags5c |= flags5c::BetweenPlaces;
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        if (w->flags5c & flags5c::OnApron) {  // on the apron: in through the ropes
            wrestler_set_anim(w, 7483, 2);
            w->dir = w->ring_zone;
            w->state_step = 4;
            return;
        }
        if ((w->end_flags & end_flags::Out) || may_leave_ring(w) || (!illegal_check(w) && (w->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn)))) {
            w->state_counter |= 1;
        } else if (w->dir == ring_side::Far && mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && (f64)absf(w->pos.x) < 160.0) {
            w->state_counter |= 4;  // ? 0x800B5D14: a global byte (see vp_aerial / vp_ai), not known
        } else {
            weapon_release(w);  // drops its weapon (No Mercy weapon_release(w, 0))
        }
        wrestler_set_anim(w, anim_pick(ctx, 1, 0), 2);
        pair_scripted_place(w, ctx->rec_a, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->flags5c |= flags5c::Busy;
        if (!pair_slide_step(w, nullptr))
            return;
        if (w->flags5c & flags5c::RaisedPlace) {
            wrestler_set_anim(w, 8206, 2);
            w->state_step = 4;
            return;
        }
        if ((w->dir == ring_side::Far && mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && (f64)absf(w->pos.x) < 160.0) ||
            (w->state_counter & 4)) {
            w->flags5c &= (u16)~flags5c::AnyPlace;
            w->flags5c |= flags5c::RaisedPlace;
            u32 build = mem_u32(w->attrs + 0x30);
            s32 anim;
            if (build & 0x68000)
                anim = 8211;
            else if (build & 0x10000)
                anim = 8213;
            else
                anim = (s32)((-(s32)((build >> 19) & 1) & 0x2017) | 0x2011);  // 8215 with 0x80000, else 8209
            wrestler_set_anim(w, anim, 2);
            w->state_step = 3;
            return;
        }
        if ((w->flags_ef & flags_ef::HoldingWeapon) && (w->state_counter & 1)) {
            wrestler_set_anim(w, 7811, 2);
            w->state_counter |= 2;
            w->state_step = 3;
            return;
        }
        u32 build = mem_u32(w->attrs + 0x30);
        s32 anim;
        if (build & 0x10000) {
            anim = 7470;
        } else if (build & 0x80000) {
            anim = 7484;
        } else if (wrestler_health_eff(w) < 128) {
            anim = 7464;
        } else {
            u32 build_masked = mem_u32(w->attrs + 0x30) & 0x38000;
            anim = (s32)((-(s32)(build_masked != 0) & 0x1D2B) | 0x1D28);  // 7467 with any of 0x38000, else 7464
        }
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
        return;
    }
    case 2: {
        u16 mask = (w->dir & 1) ? 3072 : 768;
        u16 saved_flags = w->flags5c;
        w->flags5c = saved_flags & (u16)~flags5c::AnyPlace;
        w->flags5c |= flags5c::InRing;  // bounded as in the ring
        keep_in_bounds_self(w, 8.0f, mask, 0xFFFFE);
        w->flags5c = saved_flags;
        if (w->anim_frames_left > 0)
            return;
        s32 anim_step;
        if ((w->end_flags & end_flags::Out) || (may_leave_ring(w) && (ctx->buttons & btn::CUp)) ||
            (!illegal_check(w) && (w->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn)))) {
            w->state_step += 2;
            anim_step = 2;
        } else {
            w->state_step += 1;
            anim_step = 1;
        }
        wrestler_set_anim(w, w->anim_id + anim_step, 0);
        return;
    }
    case 3: {
        u16 mask = (w->dir & 1) ? 3072 : 768;
        wrestler_move_step_b(w, mask, 4.0f);
        if (w->flags5c & flags5c::RaisedPlace) {
            keep_in_bounds_self(w, 8.0f, mask, 2);
        } else {
            u16 saved_flags = w->flags5c;
            w->flags5c = saved_flags & (u16)~flags5c::AnyPlace;
            w->flags5c |= flags5c::InRing;  // bounded as in the ring
            keep_in_bounds_self(w, 4.0f, mask, 2);
            w->flags5c = saved_flags;
        }
        if ((w->state_counter & 2) && !(w->anim_frame < 33))
            w->state_step++;
        move_event(ctx, 0);
        return;
    }
    case 4: {
        u16 mask = (w->dir & 1) ? 3072 : 768;
        wrestler_move_step_b(w, mask, 4.0f);
        u16 saved_flags = w->flags5c;
        w->flags5c = saved_flags & (u16)~flags5c::AnyPlace;
        w->flags5c |= flags5c::OnFloor;  // bounded as on the floor
        keep_in_bounds_self(w, 4.0f, mask, 2);
        w->flags5c = saved_flags;
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x8014E948: C-down held:
// - turn_step from the d-pad (the facing with none).
// - Then the leapfrog (state 0xA0) over a wrestler running at w (flags5c 0x200, sharing a 0x68 place bit)
//   that w's step would push into and that lies within 910 of turn_step.
// - Otherwise the run (state 3).
// No Mercy: input_run (0x8013E108).
// - No location 0x400 check before the d-pad.
// - An extra vec_from_angle(turn_step, 5.0) into a local that is never read.
// - The shared place mask is flags5c 0x68 (No Mercy location 0x3C5) and the runner test flags5c 0x200 (No
//   Mercy flags80 0x08).
// - The d-pad table is 0x80153C6C; the weapon drop is weapon_release(w) (No Mercy weapon_release(w, 0)).
s32 input_run(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::CDown))
        return 0;
    s32 dir = dpad_dir8(ctx->buttons);
    if (dir == 0)
        ctx->self->turn_step = ctx->self->facing;
    else
        ctx->self->turn_step = mem_s32(A_DPAD_ANGLES + 4u * (u32)dir);  // the d-pad's direction
    Vec3 ahead;  // ? written, never read here
    vec_from_angle(ctx->self->turn_step, 5.0f, &ahead);
    for (s32 i = 0; i < 4; i++) {
        Wrestler *self = ctx->self;
        if (i == self->slot || i == self->runner_slot)
            continue;
        Wrestler *o = &g_wrestlers[i];
        if (!(self->flags5c & o->flags5c & (flags5c::InRing | flags5c::OnFloor | flags5c::RaisedPlace)))
            continue;
        if (!(o->flags5c & flags5c::Down))  // o is running
            continue;
        if (wrestler_probe_contact(self, &self->step_vec, -1) != o->slot)
            continue;
        struct { f32 dx, dist, dz; s32 angle; } segment;  // line_xz's out record
        line_xz(&ctx->self->point_120, &o->point_120, &segment);
        if (abs_i(angle_diff(segment.angle, ctx->self->turn_step)) < 910) {  // angle_diff
            ctx->self->runner_slot = o->slot;
            wrestler_set_state_now(ctx->self, state::LeapfrogRunner);  // 0xA0 leapfrog (No Mercy LeapfrogRunner)
            weapon_release(ctx->self);  // drops the weapon (No Mercy weapon_release(w, 0))
            return 1;
        }
    }
    wrestler_set_state_now(ctx->self, state::Running);  // run
    return 1;
}

// N64 0x800F3E88: state 0x00, every wrestler before the bell.
// - Step 0: plays the waiting pose (6808 on the apron, flags5c 0x10, else 6807) and applies the two
//   per-wrestler stamps by bonus_flags bits 0x01 (face_texture_restore) and 0x02 (blood_stamp_apply, No Mercy's
//   blood_stamp_apply).
// - Step 1: waits for the bell (0x80175790 bit 0), then the bounding box and standing.
// No Mercy: state_00_pre_bell (0x800E5DA0).
// - The pose is 6808 / 6807 by flags5c 0x10 where No Mercy plays 11745 (location 0x02) or
//   anim_pick(ctx, 7, 0).
// - bonus_flags 0x01 calls face_texture_restore (No Mercy has no such call).
// - No corner start (No Mercy's flags_e9 0x04 into 0x1B with 12959).
void state_00_pre_bell(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_anim_invalidate(w);
        wrestler_set_anim(w, (w->flags5c & flags5c::OnApron) ? 6808 : 6807, 0);
        if (w->bonus_flags & bonus_flags::RegionBrokenInHold)
            face_texture_restore(w->slot);
        if (w->bonus_flags & bonus_flags::Bled)
            blood_stamp_apply(w->slot);  // No Mercy's blood_stamp_apply
        w->state_step++;
    } else if (w->state_step == 1) {
        if (mem_u8(A_MATCH_FLAGS) & match_flags0::BellRung) {  // the bell has rung (No Mercy's g_match_flags[0] 0x01)
            wrestler_bbox(w);
            wrestler_set_state(w, state::Standing);  // standing
        }
    }
}

// N64 0x800FB90C: a taunt over an opponent in state 0x34 or 0x35 adds the taunt's length (anim_player[4])
// to the opponent's escape time, so it gives no free time.
// No Mercy: taunt_hold_opponent (0x800EDA98). The states are 0x34 / 0x35 (No Mercy 0x31 / 0x32), read as
// an unsigned halfword.
void taunt_hold_opponent(WrestlerCtx *ctx) {
    Wrestler *o = ctx->rec_a;
    if ((u32)((u16)o->state - state::LyingDown) < 2)
        o->escape = (s16)(o->escape + ctx->self->anim_player[4]);
}

}  // namespace vpw2
