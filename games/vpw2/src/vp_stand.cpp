// vp_stand.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_stand.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F3F64: state 0x01, standing.
// - Sets pose_flags 0x100.
// - After the match (0x80175791 bit 0x40): with end_flags 0x04 the post-match exits (in the ring 0x1B;
//   on the apron dir = ring_zone and 0x78; then on the floor / +0x5C 0x40 0x87, or 0x1B under rule
//   0x100), else turn to the opponent and walk_step.
// - During the match: the exits after a lost fall (end_flags 0x01: 0x98 in the ring, 0x77 off the apron),
//   the last-standing check of one who came in under elimination (entrant_flags 0x10; end_flags 0x100 and
//   sound 1), the illegal man (0x94), rule 0x04 on the floor (0x87), a spare slot
//   that may not stay (0xA8 / 0x77), the input locks, the per-frame resets, regen / spirit /
//   tag_reach_flags_update, walk_step and the input handlers.
// No Mercy: state_01_stand (0x800E5EB8).
// - Post-match: no CageFallOff, and the end_flags 0x04 exits do not return between checks (in the ring
//   0x1B, then apron 0x78, then floor 0x87 / 0x1B can all run in one frame).
// - The off-apron exit copies ring_zone into +0x84 instead of a zone_info table read.
// - No weapon_release before 0x98.
// - A new rule-0x04 check (floor; types 0x10200, or 0x100 for one in play) into 0x87 after the illegal-man return.
// - walk_step takes (ctx, buttons, 0, ctx->+0x30), mode 0 not 2, and returns the walls it was kept
//   off as d-pad bits, two 16-bit masks: the low one gates four handlers (the first also called with 0
//   when it is 0, result ignored), the high one five more; wall_dirs is stored only after the first handler declines.
// - A new call point_rule_caption_check before walk_step; no ladder-climb handler at the end.
void state_01_stand(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u32 walk_result, dpad_low, dpad_high;  // declared here: the off_apron jumps pass over their use
    w->pose_flags |= pose_flags::HeadLook;
    if (mem_u8(0x80175791) & match_flags1::MatchOver) {  // match flags byte (No Mercy's g_match_flags[1]): the match is over
        w = ctx->self;
        if (w->end_flags & end_flags::WonFall) {
            // ? the three exits below do not return between them: the original can set several states
            // in one frame (translated literally).
            if (w->place_action_flags & place_action_flags::InRing)  // in the ring
                wrestler_set_state_now(w, state::Taunt);  // 0x1B taunt
            w = ctx->self;
            if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
                w->dir = w->ring_zone;  // ? +0x84 (types.h: dir) takes the ring zone here
                wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78
            }
            w = ctx->self;
            if (!(w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
                return;
            if (!(g_match_rules & match_rules::FallsCountAnywhere)) {
                wrestler_set_state_now(w, state::WalkToClimb);  // 0x87 walk_to_climb
                return;
            }
            wrestler_set_state_now(w, state::Taunt);  // 0x1B taunt
            return;
        }
        if (w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace))
            wrestler_turn_toward(w, ctx->facing_to_opponent, 341, pose_flags::FaceOpponent);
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
        if (w->place_action_flags & place_action_flags::InRing) {
            wrestler_set_state_now(w, state::LeaveAfterFall);  // 0x98 leave_after_fall
            return;
        }
        if (w->place_action_flags & place_action_flags::OnApron)
            goto off_apron;
    }
    w = ctx->self;
    if (w->entrant_flags & entrant_flags::EliminationEntry) {
        w->entrant_flags &= (u8)~entrant_flags::EliminationEntry;
        s32 self_slot = ctx->self->slot;
        s32 i;
        for (i = 0; i < 4; i++) {
            if (i == self_slot)
                continue;
            const Wrestler *o = &g_wrestlers[i];
            if (!(o->place_action_flags & place_action_flags::OnFloor) || !(o->end_flags & end_flags::Out) || (o->entrant_flags & entrant_flags::NextEntrantPending) || o->state == state::RunIn)  // 0xA7 run_in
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
        if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
            if (((g_match_type & match_type::Singles) && (w->role_flags & role_flags::Legal)) || (g_match_type & (match_type::Tag | match_type::TripleThreat))) {
                wrestler_set_state_now(ctx->self, state::WalkToClimb);  // 0x87 walk_to_climb
                return;
            }
        }
    }
    w = ctx->self;
    if ((w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) && !illegal_check(w)) {
        w = ctx->self;
        if (w->place_action_flags & place_action_flags::InRing) {
            wrestler_set_state_now(w, state::IllegalManLeave);  // 0xA8 illegal_leave
            return;
        }
        if (w->place_action_flags & place_action_flags::OnApron)
            goto off_apron;
    }
    if (ctx->self->entrant_flags & entrant_flags::NextEntrantPending) {
        ctx->buttons = 0;
        ctx->pressed = 0;
        ctx->stick_pushed = 0;
    }
    if ((g_match_rules & match_rules::OverTheTop) && (ctx->self->place_action_flags & place_action_flags::OnFloor) && !(ctx->self->end_flags & end_flags::Out)) {
        w = ctx->self;
        w->place_action_flags |= place_action_flags::Busy;
        ctx->self->end_flags |= end_flags::OverTheTop;
        ctx->buttons = 0;
        ctx->pressed = 0;
        ctx->stick_pushed = 0;
    }
    ctx->self->down_count = 0;
    ctx->self->hop_overs = 0;
    ctx->self->runner_slot = -1;
    ctx->self->rebounds_left = -1;
    w = ctx->self;
    if (w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace))
        wrestler_turn_toward(w, ctx->facing_to_opponent, 341, pose_flags::FaceOpponent);
    health_regen(ctx->self, 1);
    spirit_update(ctx->self, 1);
    tag_reach_flags_update(ctx->self);
    point_rule_caption_check(ctx->self);
    walk_result = walk_step(ctx, ctx->buttons, 0, ctx->opp_distance);
    if (input_apron_to_place40(ctx))  // No Mercy's input_apron_dpad in this place
        return;
    dpad_low = walk_result & 0xFFFF;
    ctx->self->wall_dirs = (s32)walk_result;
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
    if (input_run(ctx) || input_r(ctx) || input_a(ctx) || input_b(ctx) || input_l(ctx) ||
        input_c_left_held(ctx) || input_tag(ctx))
        return;
    input_stick(ctx);
    return;

off_apron:
    w = ctx->self;
    w->dir = w->ring_zone;  // ? +0x84 (types.h: dir) takes the ring zone here
    wrestler_set_state_now(ctx->self, state::DropDown);  // 0x77 drop_down
}

// N64 0x800F4508: state 0x09, on the apron, dodging back while holding the ropes (6958), then
// standing; kept in bounds (scale 2) and the ready-to-be-tagged bits updated every frame.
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

// N64 0x800F45A0: state 0x1B, the taunts (on the apron too, move 234) and the post-match pose.
// - Step 0: keeps the stick angle per slot (0x8015D9C0) and turns it into a side.
//   - After the match: weapon_release and step 4 (match flag 0x20).
//   - Off the apron with the stick down (side 2): step 7.
//   - With spirit_update 5 (scratch_flags 0x03): move 234 on the apron or 230, taunt_hold_opponent and
//     the opponent's down_count 0.
//   - Else 234 / 230 with meter_flags 0x04, 234 on the apron, 229 / 228 / 227 by the stick (right / left
//     / up), and a partner (rec_b) in this state on the same move within 10 frames makes it a double
//     taunt from the partner.
// - Step 1: on the apron pose_flags 0x800; pushing the stick 1537 or more off the start angle in the first
//   7 frames (not with scratch_flags 0x01, the opponent's role_flags 0x01 or on the apron) switches to the
//   opponent's own taunt, its 230 in finisher mode, else its 227-229 / 231 at random; the inputs; slide and bounds at 4; at the end misc_flags 0x80, apply_damage,
//   taunt_stir_check, anim_end_apply, spirit_update 6 (without scratch_flags 0x02), then standing (with
//   6843 from wrestler_snap_to_rope_line).
// - Steps 2 / 3: move 231 (speed 1), ending through move_event.
// - Steps 4-6: the post-match pose (move 235), count_timer 30 sets frame bit 0x04 for the winner; at its
//   end a 195 - length (or 15) countdown with anim_pick 7, reaching 0 with frame bit 0x100 sets frame
//   bit 0x01 and clears match flag 0x20, floored at -30.
// - Steps 7 / 8: 7567 (place_action_flags 0x01), then step 2.
// No Mercy: state_1B_taunt (0x800E67F0).
// - No call_flags (guest referee) d-pad taunt in step 0 or input_stick in step 1; no weapon (weapon_flags
//   0x01) branch.
// - Spirit path: set_anim right after start_move, no scratch_flags 0x10 for 230, no counter 0x04 /
//   aux_timer / move_record_id bookkeeping anywhere (no move +0x20 0x1000000 test, no 90% restore, no
//   "animation + 1" second part).
// - Step 1's stick switch tests scratch_flags 0x01 and the apron instead of call_flags / 0x29.
// - keep_in_bounds scale always 4.
// - The end of step 1 calls one apply_damage(w, w, o) (No Mercy hit_move_copy + spirit_exchange) skipped
//   only when w is on the floor (+0x5C 0x20) and o is not, always calls taunt_stir_check, calls
//   anim_end_apply after them, then spirit_update 6 (new).
// - Step 3 ends on move_event(ctx, 0), which does the anim_end_apply and sets 0x33 before the damage and
//   taunt_stir_check (No Mercy sets its 0x30 after them).
// - Step 5 has no counter-0x04 branch and anim_end_apply follows the countdown set-up.
// - Animation 6843 / 7567 for 11745 / 12168.
void state_1B_taunt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    tag_reach_flags_update(w);
    switch ((u32)(s32)w->state_step) {
    case 0: {
        w->misc_flags &= (u16)~misc_flags::TauntDone;
        // ctx +0x18 / +0x1C: the stick x / y (s32; No Mercy's stick_x / stick_y)
        mem_w32(0x8015D9C0 + 4u * (u32)ctx->slot,
                (u32)vec_xz_angle((f32)ctx->stick_x, (f32)ctx->stick_y));
        s32 side = angle_to_side(mem_s32(0x8015D9C0 + 4u * (u32)ctx->slot));
        if (mem_u8(0x80175791) & match_flags1::MatchOver) {  // the match is over
            weapon_release(w);  // No Mercy's weapon_release(w, 0) in this place
            w->state_step = 4;
            mem_w8(0x80175791, mem_u8(0x80175791) | match_flags1::PostMatchPose);
            return;
        }
        if (!(w->place_action_flags & place_action_flags::OnApron) && side == 2) {  // stick down, not on the apron
            w->state_step = 7;
            return;
        }
        if (spirit_update(w, 5)) {
            w->scratch_flags |= 3;
            if (w->place_action_flags & place_action_flags::OnApron)
                wrestler_start_move(w, ctx->slot, 234);
            else
                wrestler_start_move(w, ctx->slot, 230);
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
            taunt_hold_opponent(ctx);
            o->down_count = 0;
            w->state_step = w->state_step + 1;
            return;
        }
        s32 move_id;
        if (w->meter_flags & meter_flags::FinisherMode) {
            move_id = (w->place_action_flags & place_action_flags::OnApron) ? 234 : 230;
        } else if (w->place_action_flags & place_action_flags::OnApron) {
            move_id = 234;
        } else if (side == 1) {
            move_id = 229;
        } else if (side == 3) {
            move_id = 228;
        } else {
            move_id = 227;
        }
        wrestler_start_move(w, ctx->slot, move_id);
        s32 anim = move_anim_id(w, 0);
        if (!(w->place_action_flags & place_action_flags::OnApron)) {
            Wrestler *partner = ctx->rec_b;
            if (w->slot != partner->slot && !(partner->role_flags & role_flags::RingsideAlly) &&
                partner->state == state::Taunt && partner->anim_frame < 10 && partner->move_num == move_id) {
                wrestler_start_move(w, w->partner, move_id);  // the double taunt, from the partner
                anim = move_anim_id(w, 0);
            }
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = w->state_step + 1;
        return;
    }
    case 1:
        if (w->place_action_flags & place_action_flags::OnApron)
            w->pose_flags |= pose_flags::ApronLine;
        if (!(o->role_flags & role_flags::RingsideAlly) && !(w->scratch_flags & 1) && !(w->place_action_flags & place_action_flags::OnApron) && w->anim_frame < 7 &&
            ctx->stick_pushed != 0) {
            s32 stick_angle = vec_xz_angle((f32)ctx->stick_x, (f32)ctx->stick_y);
            if (abs_i(angle_diff(mem_s32(0x8015D9C0 + 4u * (u32)ctx->slot), stick_angle)) >= 1537) {
                s32 move_id = 230;
                if (!(o->meter_flags & meter_flags::FinisherMode)) {
                    move_id = rand_pool_next() & 3;
                    if (move_id == 3)
                        move_id = 4;
                    move_id += 227;
                }
                wrestler_start_move(w, o->slot, move_id);
                wrestler_set_anim(w, move_anim_id(w, 0), 3);
                w->scratch_flags |= 1;
            }
        }
        if (input_run(ctx) || input_r(ctx)) {
            wrestler_snap_to_rope_line(w);
            return;
        }
        if (input_a(ctx))
            return;
        if (input_b(ctx) || input_l(ctx) || input_c_left_held(ctx)) {
            wrestler_snap_to_rope_line(w);
            return;
        }
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        w->misc_flags |= misc_flags::TauntDone;
        if (!(w->place_action_flags & place_action_flags::OnFloor) || (o->place_action_flags & place_action_flags::OnFloor))
            apply_damage(w, w, o);
        taunt_stir_check(w, o);
        anim_end_apply(w);
        if (!(w->scratch_flags & 2))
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
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        if (spirit_update(w, 5)) {
            w->scratch_flags |= 3;
            taunt_hold_opponent(ctx);
        }
        w->state_step = w->state_step + 1;
        return;
    case 3:
        if (input_run(ctx))
            return;
        if ((ctx->pressed & btn::R) && input_r(ctx))
            return;
        if (input_a(ctx) || input_b(ctx) || input_l(ctx) || input_c_left_held(ctx))
            return;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (!move_event(ctx, 0))
            return;
        w->misc_flags |= misc_flags::TauntDone;
        if (!(w->place_action_flags & place_action_flags::OnFloor) || (o->place_action_flags & place_action_flags::OnFloor))
            apply_damage(w, w, o);
        taunt_stir_check(w, o);
        return;
    case 4:
        wrestler_start_move(w, w->slot, 235);  // the post-match pose
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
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
        w->place_action_flags |= place_action_flags::Busy;
        wrestler_set_anim(w, 7567, 3);
        w->state_step = w->state_step + 1;
        return;
    case 8:
        w->place_action_flags |= place_action_flags::Busy;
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
// sitting bits are place_action_flags 0x200 / 0x400 (No Mercy action_flags 0x08 / 0x10); the target state is 0x34.
void taunt_stir_check(Wrestler *w, Wrestler *o) {
    if (!(w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))
        return;
    u16 o_flags = o->place_action_flags;
    if (!(o_flags & place_action_flags::Busy) && (o_flags & place_action_flags::Down) && !(o_flags & place_action_flags::Sitting) && chance_check(300)) {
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
        w->last_damage = (s16)abs_i(amount);
        if (amount < 0) {
            w->hit_flash_timer = 30;
            w->meter_flags |= meter_flags::HitFlash;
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
        amount = mem_s8(w->attrs + offsetof(WrestlerAttrs, regen_bled));
    } else {
        every = 60;
        amount = mem_s8(w->attrs + offsetof(WrestlerAttrs, regen));
    }
    w->regen_timer = (s16)(w->regen_timer + 1);
    if (w->regen_timer < every)
        return;
    w->regen_timer = 0;
    wrestler_add_health(w, amount, 1);
}

// N64 0x80133A6C: whether the wrestler is allowed in the ring now (1) or not (0).
// - Under match types 0x10400: only an in-play wrestler (role_flags 0x08).
// - Under 0x100: counts the in-play wrestlers on the floor (+0x5C 0x20) and the fresh run-ins (entrant_flags
//   0x02); role_flags 0x01 passes with partner_hold_flags & 3 or a count, 0x02 also when fresh, 0x08 always.
// - Then in tag (0x200): in play, or on the floor not running, or tag_may_be_in_ring.
// No Mercy: illegal_check (0x801203D0). Masks only: types 0x10400 / 0x100 / 0x200 (No Mercy 0xC000 /
// 0x21000 / 0x2000), in play role_flags 0x08 (No Mercy 0x10; the first test 0x14), floor place_action_flags 0x20
// (No Mercy location 0x04), partner_hold_flags 0x03 (No Mercy 0xC0), state 3 running.
s32 illegal_check(Wrestler *w) {
    u32 type = g_match_type;
    if (type & (match_type::Elimination | match_type::TripleThreat))
        return (w->role_flags & role_flags::Legal) != 0;
    if (type & match_type::Singles) {
        s32 in_play = 0;
        for (s32 i = 0; i < 4; i++) {
            Wrestler *o = &g_wrestlers[i];
            if (o->roster_id == -1)  // empty slot (No Mercy's roster_id)
                continue;
            if (o->role_flags & role_flags::Legal)
                in_play += (o->place_action_flags & place_action_flags::OnFloor) != 0;
            else if (o->role_flags & role_flags::RunIn)
                in_play += (o->entrant_flags & entrant_flags::FreshRunIn) != 0;
        }
        if ((w->role_flags & role_flags::RingsideAlly) && ((w->partner_hold_flags & hold_flags::InHold) != 0 || in_play != 0))
            return 1;
        if (w->role_flags & role_flags::RunIn) {
            if (w->entrant_flags & entrant_flags::FreshRunIn)
                return 1;
            if ((w->partner_hold_flags & hold_flags::InHold) != 0 || in_play != 0)
                return 1;
        }
        if (w->role_flags & role_flags::Legal)
            return 1;
    }
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (w->role_flags & role_flags::Legal)
        return 1;
    if ((w->place_action_flags & place_action_flags::OnFloor) && w->state != state::Running)  // on the floor, not running
        return 1;
    return tag_may_be_in_ring(w) ? 1 : 0;
}

// N64 0x80148610: whether a wrestler may act: 1 except in tag matches (0x200) without rule 0x40, for
// a wrestler not in play (role_flags 0x08 clear) unless its partner_hold_flags has 0x03 without 0x20, when
// no in-play wrestler who has not lost a fall is on the floor (+0x5C 0x20); then 0.
// No Mercy: wrestler_may_act (0x80137D90).
// - No arena check (No Mercy: arena < 10 only).
// - Type 0x200 (No Mercy 0x2000); in play role_flags 0x08 (0x10).
// - partner_hold_flags is a byte tested 0x03 / 0x20 (No Mercy 0xC0 / 0x400).
// - The loop returns 1 when one is on the floor (No Mercy: when one is not in the ring or on the apron,
//   location & 3 clear).
s32 wrestler_may_act(Wrestler *w) {
    if (!(g_match_type & match_type::Tag))
        return 1;
    if (g_match_rules & match_rules::NoTag)
        return 1;
    if (w->role_flags & role_flags::Legal)
        return 1;
    u8 partner_flags = w->partner_hold_flags;
    if ((partner_flags & hold_flags::InHold) && !(partner_flags & hold_flags::NoPartnerSave))
        return 1;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1 || (o->end_flags & end_flags::Out) || !(o->role_flags & role_flags::Legal))
            continue;
        if (o->place_action_flags & place_action_flags::OnFloor)
            return 1;
    }
    return 0;
}

// N64 0x801486E0: the tag place flags of a wrestler who may not act; non-zero sends it to state 0x94.
// - Returns 0 (tag_place_flags 0x05 cleared) when it may act, or with act_flags 0x0E clear:
//   - on the apron in its side's corner zone (0x80154500 by slot & 2);
//   - or with +0x5C 0x40 in a slot with bit 0x02 and point_120.z below 300.
// - Else sets tag_place_flags 0x01 and returns tag_place_flags 0x02.
// No Mercy: stand_flags_update (0x80137E74). New: the +0x5C 0x40 branch (slot & 2, point_120.z <
// 300.0 compared in f64) when not on the apron; the corner table is 0x80154500.
s32 stand_flags_update(Wrestler *w) {
    if (wrestler_may_act(w)) {
        w->tag_place_flags &= (u8)~(tag_place_flags::OutOfPlace | tag_place_flags::TaggedOut);
        return 0;
    }
    if (!(w->act_flags & (act_flags::Perched | act_flags::ClimbingDown | act_flags::Taunting))) {
        u16 place = w->place_action_flags;
        if (place & place_action_flags::OnApron) {  // on the apron
            s32 side_offset = (u16)w->slot & 2;
            if (w->ring_zone == mem_s8(0x80154500 + side_offset) || w->ring_zone == mem_s8(0x80154501 + side_offset)) {
                w->tag_place_flags &= (u8)~(tag_place_flags::OutOfPlace | tag_place_flags::TaggedOut);
                return 0;
            }
        } else if (place & place_action_flags::RaisedPlace) {
            if (((u16)w->slot & 2) && (f64)w->point_120.z < 300.0) {
                w->tag_place_flags &= (u8)~(tag_place_flags::OutOfPlace | tag_place_flags::TaggedOut);
                return 0;
            }
        }
    }
    w->tag_place_flags |= tag_place_flags::OutOfPlace;
    return (w->tag_place_flags & tag_place_flags::OutOfPlaceTooLong) != 0;
}

// N64 0x80148884: in tag matches (0x200, not rule 0x40), the ready-to-be-tagged bits (0x08 / 0x10) of a
// wrestler with a partner (legal or not) by state, cleared in any other case:
// - standing on the apron / +0x5C 0x40;
// - running on the apron before step 4;
// - the apron dodge;
// - the turnbuckle perch with act_flags 0x0A (0x10);
// - the taunt's step 1 on the apron;
// - the apron partner (0x08 before step 2, else 0x10).
// No Mercy: tag_reach_flags_update (0x80137FD0). Masks and states only: tag type 0x200 (No Mercy 0x2000);
// on the apron place_action_flags 0x10 (No Mercy location 0x02), standing also with 0x40 (mask 0x50); states 1,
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
        if (w->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace))
            bits = tag_place_flags::TagReachSide;
        break;
    case state::Running:  // run
        if ((w->place_action_flags & place_action_flags::OnApron) && w->state_step < 4)
            bits = tag_place_flags::TagReachSide;
        break;
    case state::ApronDodge:  // apron dodge
        bits = tag_place_flags::TagReachSide;
        break;
    case state::TurnbucklePerch:  // 0x0A turnbuckle perch
        if (w->act_flags & (act_flags::Perched | act_flags::Taunting))
            bits = tag_place_flags::TagReachCorner;
        break;
    case state::Taunt:  // 0x1B taunt
        if (w->state_step == 1 && (w->place_action_flags & place_action_flags::OnApron))
            bits = tag_place_flags::TagReachSide;
        break;
    case state::ApronPartnerWaiting:  // 0x97 apron partner
        bits = w->state_step < 2 ? tag_place_flags::TagReachSide : tag_place_flags::TagReachCorner;
        break;
    default:
        break;
    }
    w->tag_place_flags = (u8)((w->tag_place_flags & (u8)~(tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner)) | bits);
}

// N64 0x8014C050: the apron grapple / springboard move at `o` (0 for none) by w's trait word attrs
// +0x34.
// - At an opponent with byte +0x72 bits 0x03 set (in a hold or carry): 274 for states 0x47 / 0x48 and
//   0x60 / 0x61, 273 / 274 for 0x4B-0x4E by the move record's flag 0x800000 (set: 273), 273 for 0x88 /
//   0x89, 281 for 0x8B before step 3 with place_action_flags 0x48, else 273.
// - Otherwise 275 when move 275 is allowed (returned without the trait test), else 274 at a downed one
//   (place_action_flags 0x200), 273 at a standing one.
// - 273 needs traits 0x20000, 274 0x40000, 281 0x400000.
// No Mercy: apron_grapple_start (0x8013B884).
// - The hold / carry test is the byte at +0x72 (bits 0x03, bit 0x01 picking o's own move record) where
//   No Mercy tests action_flags 0xC0 / 0x40.
// - The state numbers are shifted (0x44/0x45 -> 0x47/0x48, 0x48-0x4B -> 0x4B-0x4E, 0x7F/0x80 ->
//   0x88/0x89, 0x82 -> 0x8B).
// - States 0x60 / 0x61 (the place of No Mercy's ChainMove pair 0x5D / 0x5E by the +3 shift) also give
//   274, a case No Mercy does not have.
// - The move record's flag word is at +0x1C (No Mercy +0x20).
// - The carry case tests place_action_flags 0x48 (No Mercy location 1).
// - The downed test is place_action_flags 0x200 (No Mercy action_flags 0x08).
// - The trait word is attrs +0x34 (No Mercy +0x38).
s32 apron_grapple_start(const Wrestler *w, const Wrestler *o) {
    s32 move_id = 273;
    if (((Wrestler *)o)->hold_flags & hold_flags::InHold) {  // in a hold or carry (No Mercy's action_flags 0xC0)
        switch (o->state) {
        case state::PinAttacker: case state::PinDefender:  // 0x47 / 0x48 (No Mercy's pin pair 0x44 / 0x45 here)
        case state::MountAttacker: case state::MountDefender:  // 0x60 / 0x61
            move_id = 274;
            break;
        case state::GroundHoldAttacker: case state::GroundHoldDefender: case state::PinFromMoveAttacker:
        case state::PinFromMoveDefender: {  // 0x4B-0x4E (No Mercy's ground hold / pin-from-move pairs 0x48-0x4B)
            // the move record: o's own with +0x72 bit 0x01, else its opponent's
            u32 move_rec;
            if (((Wrestler *)o)->hold_flags & hold_flags::Holding) {
                move_rec = o->move;
            } else {
                if ((u32)o->opponent >= 4)  // the original does not check the slot
                    VP_UNDECOMPILED("apron_grapple_start: opponent slot out of range");
                move_rec = g_wrestlers[o->opponent].move;
            }
            move_id = (mem_u32(move_rec + 0x1C) & 0x800000) ? 273 : 274;
            break;
        }
        case state::RearHoldAttacker: case state::RearHoldDefender:  // 0x88 / 0x89 (No Mercy's RearHold pair 0x7F / 0x80 here)
            move_id = 273;
            break;
        case state::CarryDefender:  // 0x8B (No Mercy's CarryDefender here)
            if (o->state_step < 3 && (o->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace)))
                move_id = 281;
            break;
        default:
            break;
        }
    } else {
        if (move_allowed(w, o, 275))  // move 275 allowed (No Mercy's move_allowed)
            return 275;
        move_id = (o->place_action_flags & place_action_flags::Down) ? 274 : 273;  // downed / standing
    }
    u32 trait_bit = move_id == 273 ? 0x20000 : (move_id == 274 ? 0x40000 : 0x400000);
    return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & trait_bit) ? move_id : 0;
}

// N64 0x8014DC30: A at the ropes (from in the ring), on the apron or in the 0x40 place. `dpad` is the low
// half of walk_step's result (state_01_stand): the walls it was kept off, as d-pad bits.
// - Unless rules 0x404:
//   - in the ring (place_action_flags 0x08) at an opponent outside (0x20): dir from the d-pad (0x800F9CA4) and
//     state 0x7B, weapon dropped (with the global byte 0x800B5D14 == 4 only when dir is not 0 or
//     |x| > 160);
//   - on the apron (0x10) at an opponent outside, trait 0x8000 and the buttons on the ring zone's first
//     table (0x80153C50): state 0x7E (the same 0x800B5D14 / dir 0 / |x| test, without a dir update).
// - Then, from 0x50 at an opponent in the ring (0x08) with `dpad` on the zone's second table
//   (0x80153C58), when w may act: apron_grapple_start's move into 0x80 (weapon dropped, +0x58 bit 0x01
//   with place_action_flags 0x40).
// - From the ring at an opponent with place_action_flags 0x40, d-pad up in `dpad` and |x| < 160: the same with
//   +0x58 bit 0x02.
// - Last, at a downed opponent (0x200) sharing place_action_flags 0x48, trait 0x2000 and a straight d-pad: weapon
//   dropped, dir from the d-pad, state 0x7C.
// No Mercy: input_apron_moves (0x8013D630).
// - Takes `dpad` as a second argument (No Mercy reads the buttons and zone_info).
// - The rules mask is 0x404 (No Mercy 0x400).
// - Nothing reads the zone record (+0x26 / +0x28 sides): the tests are place_action_flags bits of both wrestlers
//   and the ring-zone d-pad tables 0x80153C50 / 0x80153C58.
// - No facing-to-wall test (No Mercy's 0xC0 dive with vec_cos_angle).
// - The first two branches test the global byte 0x800B5D14 == 4 with dir 0 / ring_zone 0 and
//   |pos.x| > 160; the first branch sets dir (0x800F9CA4) and drops the weapon after the state change;
//   the second has no weapon drop.
// - The apron-grapple test calls wrestler_may_act before apron_grapple_start (No Mercy after) and
//   stores move_num before testing it.
// - A second apron-grapple branch (from the ring at an opponent with place_action_flags 0x40, d-pad up,
//   |x| < 160) is new; both set +0x58 (scratch_flags) bits.
// - The last branch sets dir from 0x800F9CA4 (No Mercy joint_zone) and needs the opponent downed by
//   place_action_flags 0x200 with a shared 0x48 bit.
// - States are No Mercy's +9 (0x72 -> 0x7B, 0x75 -> 0x7E, 0x77 -> 0x80, 0x73 -> 0x7C).
s32 input_apron_moves(WrestlerCtx *ctx, u16 dpad) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (!(ctx->pressed & btn::A))
        return 0;
    if (!(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop))) {
        if ((w->place_action_flags & place_action_flags::InRing) && (o->place_action_flags & place_action_flags::OnFloor)) {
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
        if ((w->place_action_flags & place_action_flags::OnApron) && (o->place_action_flags & place_action_flags::OnFloor) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x8000)) {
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
    if ((w->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) && (o->place_action_flags & place_action_flags::InRing) && (mem_u16(A_SIDE_IN_DPAD + 2 * (s32)w->ring_zone) & dpad) &&
        wrestler_may_act(w)) {
        w->move_num = (s16)apron_grapple_start(w, o);
        if (w->move_num != 0) {
            wrestler_set_state_now(w, state::ApronToRingMove);  // 0x80 (No Mercy's ApronToRingMove here)
            weapon_release(w);
            if (w->place_action_flags & place_action_flags::RaisedPlace)
                w->scratch_flags |= 1;  // ? +0x58 used as flag bits
            return 1;
        }
    }
    if ((w->place_action_flags & place_action_flags::InRing) && (o->place_action_flags & place_action_flags::RaisedPlace) && (dpad & btn::DUp) && (f64)absf(w->pos.x) < 160.0) {
        w->move_num = (s16)apron_grapple_start(w, o);
        if (w->move_num != 0) {
            wrestler_set_state_now(w, state::ApronToRingMove);  // 0x80
            weapon_release(w);
            w->scratch_flags |= 2;  // ? +0x58 used as flag bits
            return 1;
        }
    }
    u16 o_flags = o->place_action_flags;
    if (!(w->place_action_flags & o_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace)))
        return 0;
    if (!(o_flags & place_action_flags::Down))  // the opponent is down
        return 0;
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x2000))
        return 0;
    u16 buttons = ctx->buttons;
    if (!(buttons & btn::DPad))
        return 0;
    if (dpad_diagonal_quadrant(buttons) != -1)
        return 0;
    weapon_release(w);
    w->dir = (s16)dpad_side_for_facing(w, dpad);
    wrestler_set_state_now(w, state::RopesAerial);  // 0x7C (No Mercy's RopesAerial here)
    return 1;
}

// N64 0x8014E100: 1 when the wrestler may act (wrestler_may_act), or else when `dpad` has no bit
// leading off its own team's two sides: ring zone 0 / 1 for slots with bit 0x02 (0x200 / 0x400), 2 / 3
// for the others (0x100 / 0x800); other zones count as clear.
// No Mercy: may_act_b (0x8013D9FC). The bits come in as the second argument, the low half of walk_step's
// result (the directions of the walls it was kept off; No Mercy reads w->wall_dirs).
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
// walk_step's result) by a wrestler with place_action_flags 0x40, at pos.z < 528, when 0x80133A34 allows it (no
// rules 0x404, or role_flags bits 0x03, or end_flags 0x01): dir 1 (right) or 3 (left) and state 0x77.
// No Mercy: input_weapon_grab_zone (0x80143060). A different action: No Mercy tests C-left at a wall
// it can reach over (zone_info +0x28 0x40, +0x26 sides) and starts the pickup 0x91 / 0x8E / 0x8D by what w
// holds; this tests C-up (pressed 0x08), d-pad 0x300 in buttons & `dpad_hi`, place_action_flags 0x40, pos.z <
// 528 and 0x80133A34, sets dir 1 / 3 and starts 0x77 (the place of No Mercy's DropDown 0x6E by the +9
// shift of this state range).
s32 input_c_up_drop_down(WrestlerCtx *ctx, u16 dpad_hi) {
    Wrestler *w = ctx->self;
    if (!(w->place_action_flags & place_action_flags::RaisedPlace))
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
// - In the ring (place_action_flags 0x08), at the corner 0x8013E200 finds (dir; -1 none):
//   - C-down with the d-pad at it (0x801547D0 by corner), the corner free and a dive available
//     (climb_check): climbs up for it (0x0A, move_num);
//   - A with the d-pad at it, an opponent down in the ring (place_action_flags 0x208), trait 0x4000 and the corner
//     free: weapon dropped, 0x7D;
//   - the control stick pushed (stick_pushed) with the d-pad at a free corner, unless role_flags 0x01: weapon
//     dropped, the corner taunt 0x1C.
// - On the apron (0x10), C-down with a dive available and `dpad` & buttons along the ring zone
//   (0x801547D8): climbs the corner ahead (dir the zone, or zone - 1 with pose_flags 0x04 by
//   side_input_check) when it is free.
// No Mercy: input_climb_turnbuckle (0x8013E280).
// - Takes `dpad` as a second argument (No Mercy reads w->wall_dirs).
// - The corner search 0x8013E200 takes w and a null point (No Mercy nearest_corner(&point_120, 1)).
// - In the ring each input repeats the d-pad / corner_free test itself (No Mercy tests them once before
//   all three).
// - The opponent test reads +0x5C as one 32-bit word (place_action_flags 0x208, No Mercy location 1 and action_flags
//   0x08) and is made before the trait test.
// - The corner taunt always drops the weapon and is 0x1C (No Mercy 0x1B with a weapon, else 0x1C).
// - The A move is 0x7D (No Mercy 0x74); the tables are 0x801547D0 / 0x801547D8.
s32 input_climb_turnbuckle(WrestlerCtx *ctx, u16 dpad) {
    Wrestler *w = ctx->self;
    if (w->place_action_flags & place_action_flags::InRing) {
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
                    (((u32)o->place_action_flags << 16 | o->update_flags) & 0x2080000) == 0x2080000 &&  // place_action_flags 0x208: down in the ring
                    (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x4000) && corner_free(w)) {
                    weapon_release(ctx->self);
                    wrestler_set_state_now(ctx->self, state::AerialAttackAtDownedOpponent);  // 0x7D (No Mercy's AerialAttackAtDownedOpponent here)
                    return 1;
                }
            }
            if (ctx->stick_pushed != 0) {
                w = ctx->self;
                if ((ctx->buttons & btn::DPad) != mem_u16(0x801547D0 + 2 * (s32)w->dir))
                    goto apron;
                if (!corner_free(w))
                    goto apron;
                if (ctx->self->role_flags & role_flags::RingsideAlly)
                    goto apron;
                weapon_release(ctx->self);
                wrestler_set_state_now(ctx->self, state::CornerTaunt);  // 0x1C (No Mercy's CornerTaunt)
                return 1;
            }
        }
    }
apron:
    w = ctx->self;
    if (!(w->place_action_flags & place_action_flags::OnApron))
        return 0;
    if (!(ctx->pressed & btn::CDown))
        return 0;
    s32 move_id = climb_check(w, ctx->rec_a);
    if (!move_id)
        return 0;
    w = ctx->self;
    if (!(ctx->buttons & (dpad & mem_u16(0x801547D8 + 2 * (s32)w->ring_zone))))
        return 0;
    w->pose_flags &= (u16)~pose_flags::CounterClockwise;
    s32 corner = ctx->self->ring_zone;
    if (side_input_check(ctx->self, dpad) == 1) {
        corner = (corner - 1) & 3;
        ctx->self->pose_flags |= pose_flags::CounterClockwise;
    }
    ctx->self->dir = (s16)corner;
    if (!corner_free(ctx->self))
        return 0;
    ctx->self->move_num = (s16)move_id;
    wrestler_set_state_now(ctx->self, state::TurnbucklePerch);  // 0x0A
    return 1;
}

// N64 0x8014EFE4: A held from standing.
// - Clears pose_flags 0x80.
// - The ground grapple (input_stir), with the weapon dropped after it.
// - Then, with A held: sets pose_flags 0x80 from the taunt (0x1B), and on the apron (place_action_flags 0x10) with
//   trait StyleShoot the strike across the ropes, otherwise the grapple attempt 0x53.
// No Mercy: input_a (0x8013E798).
// - No cage branch (location 0x400, 0xCF) and no weapon branch (0x8B) before input_stir.
// - The weapon is dropped here after input_stir succeeds (No Mercy drops it inside input_stir).
// - The apron branch to apron_strike_start (place_action_flags 0x10, trait StyleShoot) is new.
// - The grapple attempt is 0x53 (No Mercy 0x50).
s32 input_a(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags &= (u16)~pose_flags::FromTaunt;
    if (input_stir(ctx->self, ctx->rec_a, ctx->buttons)) {
        weapon_release(ctx->self);
        return 1;
    }
    if (!(ctx->buttons & btn::A))
        return 0;
    w = ctx->self;
    if (w->state == state::Taunt)  // 0x1B, the taunt
        w->pose_flags |= pose_flags::FromTaunt;
    w = ctx->self;
    if ((w->place_action_flags & place_action_flags::OnApron) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {
        apron_strike_start(ctx);
        return 1;
    }
    wrestler_set_state_now(ctx->self, state::GrappleAttempt);  // 0x53 (No Mercy's GrappleAttempt here)
    return 1;
}

// N64 0x8014F0B8: the ground move at a lying opponent.
// - Needs A held (bit 15), or C-left with a d-pad.
// - At an opponent down and not place_action_flags 0x01 (one word read of +0x5C: place_action_flags 0x200 without
//   0x001), sharing a place_action_flags 0x68 bit, within 100 (body_in_reach): starts the pair 0x49 / 0x4A,
//   ground_side 0 (A) or 0x20 (C-left), plus 0x10 with A+B and meter_flags 0x04.
// - With role_flags 0x01 only C-left works, and the A bit is ignored.
// No Mercy: input_stir (0x8013E870).
// - No place test on the C-left path (No Mercy location 0x85).
// - The opponent test is one 32-bit read of +0x5C (place_action_flags 0x201 == 0x200; No Mercy action_flags 9 == 8).
// - The shared place mask is place_action_flags 0x68 (No Mercy location 0x3C5).
// - No weapon drop here (input_a drops it after).
// - The pair is 0x49 / 0x4A (No Mercy 0x46 / 0x47).
s32 input_stir(Wrestler *w, Wrestler *o, u16 held) {
    if (!(held & btn::A)) {
        if (!(held & btn::CLeft))
            return 0;
        if (!(held & btn::DPad))
            return 0;
    }
    if ((((u32)o->place_action_flags << 16 | o->update_flags) & 0x2010000) != 0x2000000)  // place_action_flags 0x200 without 0x001
        return 0;
    if (!(w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
        return 0;
    if (!body_in_reach(w, o, 100.0f, nullptr, 0))
        return 0;
    u16 buttons = held;
    if (w->role_flags & role_flags::RingsideAlly) {
        if (!(held & btn::CLeft))
            return 0;
        buttons = held & (u16)~btn::A;
    }
    w->pose_flags &= (u16)~pose_flags::FromCrouch;
    wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);  // the pair 0x49 / 0x4A (No Mercy's wrestler_pair_set_state_move, GroundGrapple pair)
    w->ground_side = (buttons & btn::A) ? 0 : (s32)ground_side::Reposition;
    if ((buttons & (btn::A | btn::B)) == (btn::A | btn::B) && (w->meter_flags & meter_flags::FinisherMode))
        w->ground_side |= ground_side::FinisherGrab;
    return 1;
}

// N64 0x8014F1F0: R held from standing.
// - On the apron (place_action_flags 0x10): state 9.
// - At a downed opponent (place_action_flags 0x200 without 0x001) sharing a 0x68 bit within 100: the pick-up pair
//   0x3B / 0x3C.
// - At an opponent slumped in the corner (frame_flags 0x01, not 0x02) both in the ring (shared 0x08)
//   within 120: the pair 0x3D / 0x3E.
// - At one with frame_flags 0x08 likewise: the pair 0x43 / 0x44.
// - Else the block 0x4F.
// - Every result but the apron one drops the weapon first.
// No Mercy: input_r (0x8013E9C4).
// - No cage test (location 0x400) and no weapon branch (0x8B): the weapon is dropped before each pair
//   move and the block instead.
// - Place masks are place_action_flags 0x10 (apron), 0x68 (shared, No Mercy 0x3C5) and 0x08 (ring, No Mercy 1),
//   tested by each corner case itself (No Mercy tests the ring once and blocks when it fails, which
//   comes to the same result).
// - The downed test is place_action_flags 0x200 / 0x001 (No Mercy action_flags 0x08 / 0x01).
// - body_in_reach gets a null angle pointer (No Mercy &angle).
// - The distance is the context's +0x30 (No Mercy the record's opp_distance).
// - States are No Mercy's +3 (0x38 -> 0x3B, 0x3A -> 0x3D, 0x40 -> 0x43, 0x4C -> 0x4F).
s32 input_r(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::R))
        return 0;
    Wrestler *w = ctx->self;
    u16 place = w->place_action_flags;
    if (place & place_action_flags::OnApron) {
        wrestler_set_state_now(w, state::ApronDodge);  // 0x09 (No Mercy's ApronDodge)
        return 1;
    }
    u16 o_place = ctx->rec_a->place_action_flags;
    if ((o_place & place_action_flags::Down) && !(o_place & place_action_flags::Busy) &&
        (place & o_place & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace))) {
        if (body_in_reach(ctx->self, ctx->rec_a, 100.0f, nullptr, 0)) {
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
        if ((w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (f64)ctx->opp_distance < 120.0) {
            weapon_release(w);
            wrestler_pair_set_state_move(ctx->self, state::CornerPullDownAttacker, ctx->rec_a, state::CornerPullDownDefender);  // 0x3D / 0x3E (No Mercy's CornerPullDown pair here)
            return 1;
        }
    }
    o = ctx->rec_a;
    if (o->frame_flags & frame_flags::HeldUpsideDown) {
        w = ctx->self;
        if ((w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (f64)ctx->opp_distance < 120.0) {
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
// - With traits attrs +0x30 0x700000 at an opponent in the ring (shared place_action_flags 0x08) with
//   place_action_flags 0x800 and run_flags 0x20, when |0x8013F67C(o's facing, the angle to it)| is below 113 or above
//   1935 (unsigned (angle_gap - 113) >= 1823): 0x1D.
// - At a dazed opponent (0x35) sharing a 0x68 bit within 85: the pair 0x99 / 0x9A.
// - Under rules 0x100 or in the ring, unless role_flags 0x03, at a downed opponent (0x200 without 0x001)
//   sharing 0x68 within 100: the cover pair 0x5E / 0x5F with trait MountOnDowned, else 0x45 / 0x46.
// - In the ring at a corner-slumped opponent (frame_flags 0x01, not 0x02) within 120: the pair
//   0x3F / 0x40.
// - In the ring at one with frame_flags 0x08: the pair 0x43 / 0x44.
// - Else, at a 0x68 place and not role_flags 0x01, the L evade 0x74; on the apron 9.
// - All but the apron state drop the weapon first.
// No Mercy: input_l (0x8013EB58).
// - No weapon branch (0x8B): the weapon is dropped before every result but the apron one.
// - The trait word is attrs +0x30 (No Mercy +0x34), the opponent tests place_action_flags 0x800 (No Mercy action_flags
//   0x20).
// - The angle difference is 0x8013F67C (No Mercy angle_diff) with the context's angle to the opponent
//   (+0x38).
// - The cover needs rules 0x100 or w in the ring (place_action_flags 0x08), a test No Mercy does not have, and
//   picks 0x5E / 0x5F with trait 0x4000, a choice No Mercy does not have (else 0x45 / 0x46, No Mercy
//   0x42 / 0x43).
// - The corner cases test the ring (shared 0x08) each, and the yank-down is the same pair input_r uses.
// - The dazed pair is 0x99 / 0x9A (No Mercy 0x97 / 0x98).
// - The evade is 0x74 (No Mercy 0x6B), at place_action_flags 0x68 (No Mercy location 0x3C5).
// - Other states No Mercy's +3.
s32 input_l(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (!(ctx->buttons & btn::L))
        return 0;
    if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & (trait::LeapRunner | trait::DropUnderRunner | trait::LeapOrDropRunner)) && (w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (o->place_action_flags & place_action_flags::Running) &&
        (o->run_flags & run_flags::Whipped)) {
        s32 angle_gap = abs_i(angle_diff(o->facing, ctx->facing_to_opponent));
        if ((u32)(angle_gap - 113) >= 1823) {
            weapon_release(w);
            wrestler_set_state_now(w, state::DuckingRunner);  // 0x1D (No Mercy's DuckingRunner)
            return 1;
        }
    }
    if (o->state == state::Dazed && (w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && (f64)ctx->opp_distance < 85.0) {  // 0x35, dazed
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::SpinDazedOpponentAttacker, o, state::SpinDazedOpponentDefender);  // 0x99 / 0x9A (No Mercy's SpinDazedOpponent pair here)
        return 1;
    }
    if ((g_match_rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing)) {
        if (!(w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) && (w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && (o->place_action_flags & place_action_flags::Down) && !(o->place_action_flags & place_action_flags::Busy) &&
            body_in_reach(w, o, 100.0f, nullptr, 0)) {
            w->pose_flags &= (u16)~pose_flags::FromCrouch;
            weapon_release(w);
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::MountOnDowned)
                wrestler_pair_set_state_move(w, state::MountFromSideAttacker, o, state::MountFromSideDefender);  // 0x5E / 0x5F
            else
                wrestler_pair_set_state_move(w, state::CoverFromStanding, o, state::PinStartDefender);  // 0x45 / 0x46 (No Mercy's CoverFromStanding / PinStartDefender here)
            return 1;
        }
    }
    u8 o_frame_flags = o->frame_flags;
    if ((o_frame_flags & frame_flags::CornerSlumped) && !(o_frame_flags & frame_flags::CornerSlumpRising) &&
        (w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (f64)ctx->opp_distance < 120.0) {
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::CornerTurnRoundAttacker, o, state::CornerTurnRoundDefender);  // 0x3F / 0x40 (No Mercy's CornerTurnRound pair here)
        return 1;
    }
    if ((o->frame_flags & frame_flags::HeldUpsideDown) && (w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (f64)ctx->opp_distance < 120.0) {
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::YankDownAttacker, o, state::YankDownDefender);  // 0x43 / 0x44 (No Mercy's YankDown pair here)
        return 1;
    }
    if ((w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && !(w->role_flags & role_flags::RingsideAlly)) {
        weapon_release(w);
        wrestler_set_state_now(w, state::GrappleEvade);  // 0x74 (No Mercy's GrappleEvade here)
        return 1;
    }
    if (w->place_action_flags & place_action_flags::OnApron) {
        wrestler_set_state_now(w, state::ApronDodge);  // 0x09 (No Mercy's ApronDodge)
        return 1;
    }
    return 0;
}

// N64 0x8014F820: the control stick (stick_pushed; 1 when it acted): the weapon is dropped; with move 102
// allowed the grapple attempt 0x53 starts at step 3 with grapple_flags 0x400000 (the finisher grab at a
// whipped runner), otherwise the taunt state 0x1B.
// No Mercy: input_stick (0x8013F538). No cage test (location 0x400); the weapon is dropped before the
// move test, so also on the taunt path (No Mercy drops it only for the move); the move is 102 (No Mercy
// 94); the grapple attempt is 0x53 (No Mercy 0x50).
s32 input_stick(WrestlerCtx *ctx) {
    if (ctx->stick_pushed == 0)
        return 0;
    weapon_release(ctx->self);
    if (move_allowed(ctx->self, ctx->rec_a, 102)) {  // move 102 allowed (No Mercy's move_allowed)
        wrestler_set_state_now(ctx->self, state::GrappleAttempt);  // 0x53 (No Mercy's GrappleAttempt here)
        ctx->self->state_step = 3;
        ctx->self->grapple_flags = grapple_flags::FinisherCalled;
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

// N64 0x800F4E44: state 0x1C, a taunt on the corner: place_action_flags bit 0 every frame.
// - Step 0: clears misc_flags 0x80, starts move 232, clears pose_flags 0x01, plays the style animation (mode 2) and
//   places the pair.
// - Then the slide into place, and at the move event 0x2000 misc_flags 0x80.
// No Mercy: state_1C_corner_taunt (0x800E7380).
// - No spirit_update(w, 5) or taunt_hold_opponent in step 0, and no hit_move_copy / spirit_exchange at the
//   event; the event mask is 0x2000 (No Mercy 0).
// - The flag set every frame is place_action_flags 0x01 (No Mercy action_flags 0x01).
// - pair_scripted_place takes a third argument, 0.
void state_1C_corner_taunt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->place_action_flags |= place_action_flags::Busy;
    if (w->state_step == 0) {
        w->misc_flags &= (u16)~misc_flags::TauntDone;
        wrestler_start_move(w, w->slot, 232);
        w->pose_flags &= (u16)~pose_flags::FaceDown;
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
    } else if (w->state_step != 1) {
        return;
    }
    pair_slide_step(w, nullptr);
    if (move_event(ctx, 0x2000))
        w->misc_flags |= misc_flags::TauntDone;
}

// N64 0x80131E54: state 0x77, getting out of the ring or down: off the apron, out through the ropes, or onto / off
// the raised place (place_action_flags 0x40). place_action_flags 0x100 every frame.
// - Step 0 on the apron (place_action_flags 0x10): down to the floor, 7483, dir from ring_zone, step 4.
// - Step 0 elsewhere: scratch_flags 0x01 for one who may leave the ring (may_leave_ring, which already covers the
//   end_flags 0x01 and role_flags 0x03 tests made beside it); else scratch_flags 0x04 on side 0 with 0x800B5D14 == 4
//   and |x| below 160; else the weapon is dropped. Then anim_pick's 1 and the slide into place.
// - Step 1 (place_action_flags 0x01), once there:
//   - Already on the raised place: down off it, 8206 and step 4.
//   - On side 0 with 0x800B5D14 == 4 and |x| below 160, or with scratch_flags 0x04: place_action_flags 0x40 and the
//     climb onto the raised place by build (8211 / 8213 / 8215 / 8209), step 3.
//   - Holding a weapon (weapon_flags 0x01) with scratch_flags 0x01: 7811 and scratch_flags 0x02, step 3.
//   - Else the way through the ropes by build and health (7470 / 7484 / 7467 / 7464), step 2.
// - Step 2: bounds (8.0, as in the ring); at the end + 2 (end_flags 0x01, may_leave_ring with C-up held, or
//   a ringside ally / run-in, role_flags 0x03, that illegal_check does not allow in the ring) or + 1 to
//   the animation and step.
// - Step 3: the push out of others (4.0) and bounds (8.0 on the raised place, else 4.0 as in the ring), both only
//   along the side (mask 768 / 3072 by dir); with scratch_flags 0x02 step + 1 from frame 33; the events.
// - Step 4: the same push and bounds (4.0, as on the floor), the events.
// No Mercy: state_6E_drop_down (0x8011E748), the same state (DropDown).
// No Mercy: state_6F_climb_onto (0x8011EBC0). Not the same function (the call graph paired it): it is VPW2's 0x78.
// Against 0x6E:
// - The build bits are attrs +0x30 (No Mercy +0x34). The between bit is place_action_flags 0x100, always set (No Mercy
//   location 0x1000, not on the cage wall).
// - Off the apron: 7483 into step 4 (No Mercy 12128 into step 3); no run down the corner steps (No Mercy
//   scratch_flags 0x0C, 11827 / 11828).
// - From the ring onto the raised place (scratch_flags 0x04, 8209-8215, the weapon kept) is not in No Mercy's 0x6E;
//   off it is 8206 into step 4 (No Mercy 13017 into step 3).
// - No cage wall (No Mercy 12803 and 10 spirit off).
// - With a weapon 7811, going on to step 4 from frame 33 (No Mercy 12474 + the weapon's family, staying in step 3).
// - The ropes: 7470 / 7484 / 7467 / 7464 (No Mercy 12115 / 12129 / 12112 / 12109), chosen by the same tests.
// - Step 2's + 2 also skips to step 4 (No Mercy always goes to step 3).
// - Bounds are box limits: the mask comes from dir and, off the raised place, the place bits are swapped for the
//   call (No Mercy wall_push_dirs from the wall's normal and bounds_override).
// - Step 3 always pushes and has 8.0 on the raised place (No Mercy no push at location 0x200, 4.0 everywhere);
//   step 4 pushes and bounds too (No Mercy only the events).
void state_77_drop_down(WrestlerCtx *ctx) {
    ctx->self->place_action_flags |= place_action_flags::BetweenPlaces;
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron: down to the floor
            wrestler_set_anim(w, 7483, 2);
            w->dir = w->ring_zone;
            w->state_step = 4;
            return;
        }
        if ((w->end_flags & end_flags::Out) || may_leave_ring(w) || (!illegal_check(w) && (w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)))) {
            w->scratch_flags |= 1;
        } else if (w->dir == ring_side::Far && mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && (f64)absf(w->pos.x) < 160.0) {
            w->scratch_flags |= 4;  // step 1 climbs onto the raised place
        } else {
            weapon_release(w);  // drops its weapon (No Mercy weapon_release(w, 0))
        }
        wrestler_set_anim(w, anim_pick(ctx, 1, 0), 2);
        pair_scripted_place(w, ctx->rec_a, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->place_action_flags |= place_action_flags::Busy;
        if (!pair_slide_step(w, nullptr))
            return;
        if (w->place_action_flags & place_action_flags::RaisedPlace) {
            wrestler_set_anim(w, 8206, 2);
            w->state_step = 4;
            return;
        }
        if ((w->dir == ring_side::Far && mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && (f64)absf(w->pos.x) < 160.0) ||
            (w->scratch_flags & 4)) {
            w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
            w->place_action_flags |= place_action_flags::RaisedPlace;
            u32 build = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
            s32 anim;
            if (build & (trait::EntryJump | trait::EntryLeapFrog | trait::EntryFlipOver))
                anim = 8211;
            else if (build & trait::EntryOverTop)
                anim = 8213;
            else
                anim = (s32)((-(s32)((build >> 19) & 1) & 0x2017) | 0x2011);  // 8215 with 0x80000, else 8209
            wrestler_set_anim(w, anim, 2);
            w->state_step = 3;
            return;
        }
        if ((w->weapon_flags & weapon_flags::HoldingWeapon) && (w->scratch_flags & 1)) {
            wrestler_set_anim(w, 7811, 2);
            w->scratch_flags |= 2;
            w->state_step = 3;
            return;
        }
        u32 build = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
        s32 anim;
        if (build & trait::EntryOverTop) {
            anim = 7470;
        } else if (build & trait::EntryWomen) {
            anim = 7484;
        } else if (wrestler_health_eff(w) < 128) {
            anim = 7464;
        } else {
            u32 build_masked = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & (trait::EntryJump | trait::EntryOverTop | trait::EntryLeapFrog);
            anim = (s32)((-(s32)(build_masked != 0) & 0x1D2B) | 0x1D28);  // 7467 with any of 0x38000, else 7464
        }
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
        return;
    }
    case 2: {
        u16 mask = (w->dir & 1) ? 3072 : 768;
        u16 saved_flags = w->place_action_flags;
        w->place_action_flags = saved_flags & (u16)~place_action_flags::AnyPlace;
        w->place_action_flags |= place_action_flags::InRing;  // bounded as in the ring
        keep_in_bounds_self(w, 8.0f, mask, 0xFFFFE);
        w->place_action_flags = saved_flags;
        if (w->anim_frames_left > 0)
            return;
        s32 anim_step;
        if ((w->end_flags & end_flags::Out) || (may_leave_ring(w) && (ctx->buttons & btn::CUp)) ||
            (!illegal_check(w) && (w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)))) {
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
        if (w->place_action_flags & place_action_flags::RaisedPlace) {
            keep_in_bounds_self(w, 8.0f, mask, 2);
        } else {
            u16 saved_flags = w->place_action_flags;
            w->place_action_flags = saved_flags & (u16)~place_action_flags::AnyPlace;
            w->place_action_flags |= place_action_flags::InRing;  // bounded as in the ring
            keep_in_bounds_self(w, 4.0f, mask, 2);
            w->place_action_flags = saved_flags;
        }
        if ((w->scratch_flags & 2) && !(w->anim_frame < 33))
            w->state_step++;
        move_event(ctx, 0);
        return;
    }
    case 4: {
        u16 mask = (w->dir & 1) ? 3072 : 768;
        wrestler_move_step_b(w, mask, 4.0f);
        u16 saved_flags = w->place_action_flags;
        w->place_action_flags = saved_flags & (u16)~place_action_flags::AnyPlace;
        w->place_action_flags |= place_action_flags::OnFloor;  // bounded as on the floor
        keep_in_bounds_self(w, 4.0f, mask, 2);
        w->place_action_flags = saved_flags;
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x8014E948: C-down held:
// - turn_step from the d-pad (the facing with none).
// - Then the leapfrog (state 0xA0) over a downed wrestler (place_action_flags 0x200, sharing a 0x68 place bit)
//   that w's step would push into and that lies within 910 of turn_step.
// - Otherwise the run (state 3).
// No Mercy: input_run (0x8013E108).
// - No location 0x400 check before the d-pad.
// - An extra vec_from_angle(turn_step, 5.0) into a local that is never read.
// - The shared place mask is place_action_flags 0x68 (No Mercy location 0x3C5) and the down test place_action_flags
//   0x200 (No Mercy action_flags 0x08).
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
        if (!(self->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
            continue;
        if (!(o->place_action_flags & place_action_flags::Down))  // o is down
            continue;
        if (wrestler_probe_contact(self, &self->step_vec, -1) != o->slot)
            continue;
        struct { f32 dx, dist, dz; s32 angle; } segment;  // line_xz's out record
        line_xz(&ctx->self->point_120, &o->point_120, &segment);
        if (abs_i(angle_diff(segment.angle, ctx->self->turn_step)) < 910) {  // angle_diff
            ctx->self->runner_slot = o->slot;
            wrestler_set_state_now(ctx->self, state::LeapOverDownedOpponent);  // 0xA0 leapfrog (No Mercy LeapOverDownedOpponent)
            weapon_release(ctx->self);  // drops the weapon (No Mercy weapon_release(w, 0))
            return 1;
        }
    }
    wrestler_set_state_now(ctx->self, state::Running);  // run
    return 1;
}

// N64 0x800F3E88: state 0x00, every wrestler before the bell.
// - Step 0: plays the waiting pose (6808 on the apron, place_action_flags 0x10, else 6807) and applies the two
//   per-wrestler stamps by bonus_flags bits 0x01 (torn_mask_apply) and 0x02 (blood_stamp_apply, No Mercy's
//   blood_stamp_apply).
// - Step 1: waits for the bell (0x80175790 bit 0), then the bounding box and standing.
// No Mercy: state_00_pre_bell (0x800E5DA0).
// - The pose is 6808 / 6807 by place_action_flags 0x10 where No Mercy plays 11745 (location 0x02) or
//   anim_pick(ctx, 7, 0).
// - bonus_flags 0x01 calls torn_mask_apply (No Mercy has no such call).
// - No guest-referee start (No Mercy's role_flags 0x04 into 0x1B with 12959).
void state_00_pre_bell(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_anim_invalidate(w);
        wrestler_set_anim(w, (w->place_action_flags & place_action_flags::OnApron) ? 6808 : 6807, 0);
        if (w->bonus_flags & bonus_flags::MaskTorn)
            torn_mask_apply(w->slot);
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

// N64 0x800FA04C: the opponent switch, with bit 0 of `pressed`.
// - wrestlers_by_distance lists the other wrestlers round the wrestler's point_120 (four entries of
//   three words, the first the slot, -1 for none).
// - The partner and the current opponent are struck off and the first one left becomes the
//   opponent (opponent_changed_stub is told).
// - Returns 1 when the opponent changed.
s32 opponent_switch_nearest(Wrestler *w, u16 pressed) {
    if (!(pressed & btn::CRight))
        return 0;
    s32 list[12];  // 4 x {slot, ?, ?}
    wrestlers_by_distance(w, &w->point_120, list, 0);
    for (s32 i = 0; i < 4; i++) {
        if (list[3 * i] == w->partner)
            list[3 * i] = -1;
        if (list[3 * i] == w->opponent)
            list[3 * i] = -1;
    }
    for (s32 i = 0; i < 4; i++) {
        s32 candidate = list[3 * i];
        if (candidate != -1) {
            w->opponent = candidate;
            opponent_changed_stub((s8)w->slot, (s8)candidate);  // lb of the slot's low byte, the new opponent as a byte
            return 1;
        }
    }
    return 0;
}

// N64 0x80132428: state 0x78, climbing in through the ropes, or up onto the apron or the raised place
// (place_action_flags 0x40).
// - Step 0, on the apron (place_action_flags 0x10): place_action_flags 0x78 cleared and 0x08 set, the animation by the
//   attrs record's +0x30 bits (0x10000 7479, 0x80000 7482, none of 0x78000 or health_eff under 128 7477,
//   else the last of 0x8000 7478 / 0x20000 7480 / 0x40000 7481) and step 3.
// - Step 0, off the apron: unless place_action_flags 0x40, 0x78 cleared and 0x40 (scratch_flags 0x01) or 0x10 set;
//   without illegal_check weapon_release; anim_pick 1 mode 0, pair_scripted_place with no other, and on.
// - Step 1: place_action_flags 0x01; when pair_slide_step ends:
//   - scratch_flags 0x01, up from the floor onto the raised place: 8205;
//   - from the raised place (place_action_flags 0x40) into the ring: 0x78 cleared, 0x08 set and 8212 (attrs 0x68000) /
//     8214 (0x10000) / 8216 (0x80000) / 8210;
//   - holding a weapon (weapon_flags 0x01) and allowed in the ring (illegal_check): 7810;
//   - those mode 2 into step 3; else 7487 (attrs 0x80000) / 7474 mode 2, on.
// - Step 2: wrestler_push_bounds_along_side (6.0); when the animation ends its id + 1, or + 2 / - 1
//   (attrs bit 0x10000) with C-up held and illegal_check (place_action_flags 0x10 cleared, 0x08 set), on.
// - Step 3: wrestler_push_bounds_along_side (6.0) and the events.
// No Mercy: state_6F_climb_onto (0x8011EBC0), the same state (ClimbOnto).
// - The places are place_action_flags bits (No Mercy sets the whole location word) and the build bits attrs +0x30 (No
//   Mercy +0x34).
// - The apron animations are 7479 / 7482 / 7477 / 7478 / 7480 / 7481 (No Mercy 12124 / 12127 / 12122 / 12123 /
//   12125 / 12126), chosen by the same tests.
// - One raised place, by scratch_flags 0x01 with 8205, and its bit is set in step 0. No Mercy has four
//   (scratch_flags 0x01 / 0x02 / 0x10 / 0x20, 13016), set in step 1, and goes back to standing if the table is gone.
// - The way from the raised place into the ring (8210-8216) is here; No Mercy gets down off one in 0x6E.
// - Not starting on the apron, the weapon is dropped whenever illegal_check does not allow him in the ring (No Mercy
//   drops only a ladder on the way onto a raised place, and always drops on the corner steps).
// - The climb with a weapon is 7810 and leaves place_action_flags at the apron (No Mercy 12470 + the weapon's family,
//   location 0x01 at once); without, 7474 / 7487 (No Mercy 12119 / 12132).
// - No cage wall (12805), no corner steps (scratch_flags 0x0C, steps 4 and 5) and no fall through a table at the end.
// - Steps 2 and 3 share one push (4.0) and bounds (6.0) helper, masked by dir (No Mercy wall_push_dirs and
//   bounds_override, bounds 4.0 in step 2, 8.0 or 4.0 in step 3).
void state_78_climb_onto(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        u16 place_flags = w->place_action_flags;
        if (place_flags & place_action_flags::OnApron) {  // on the apron
            w->place_action_flags = place_flags & (u16)~place_action_flags::AnyPlace;
            w->place_action_flags |= place_action_flags::InRing;
            u32 attr_bits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
            s32 anim = 0;  // ? the original leaves s0 as it was if none of the cases below sets it
            if (attr_bits & trait::EntryOverTop) {
                anim = 7479;
            } else if (attr_bits & trait::EntryWomen) {
                anim = 7482;
            } else if (!(attr_bits & (trait::EntryJump | trait::EntryOverTop | trait::EntryLeapFrog | trait::EntryFlipOver))) {
                anim = 7477;
            } else if (wrestler_health_eff(w) < 128) {
                anim = 7477;
            } else {
                attr_bits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));  // read again after the call
                if (attr_bits & trait::EntryJump)
                    anim = 7478;
                if (attr_bits & trait::EntryLeapFrog)
                    anim = 7480;
                if (attr_bits & trait::EntryFlipOver)
                    anim = 7481;
            }
            wrestler_set_anim(w, anim, 2);
            w->state_step = 3;
            return;
        }
        if (!(place_flags & place_action_flags::RaisedPlace)) {
            w->place_action_flags = place_flags & (u16)~place_action_flags::AnyPlace;
            if (w->scratch_flags & 1)
                w->place_action_flags |= place_action_flags::RaisedPlace;
            else
                w->place_action_flags |= place_action_flags::OnApron;
        }
        if (!illegal_check(w))
            weapon_release(w);
        wrestler_set_anim(w, anim_pick(ctx, 1, 0), 0);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        w->place_action_flags |= place_action_flags::Busy;
        if (!pair_slide_step(w, nullptr))
            return;
        s32 anim;
        if (w->scratch_flags & 1) {
            anim = 8205;
        } else if (w->place_action_flags & place_action_flags::RaisedPlace) {
            w->place_action_flags = w->place_action_flags & (u16)~place_action_flags::AnyPlace;
            w->place_action_flags |= place_action_flags::InRing;
            u32 attr_bits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
            if (attr_bits & (trait::EntryJump | trait::EntryLeapFrog | trait::EntryFlipOver))
                anim = 8212;
            else if (attr_bits & trait::EntryOverTop)
                anim = 8214;
            else if (attr_bits & trait::EntryWomen)
                anim = 8216;
            else
                anim = 8210;
        } else if ((w->weapon_flags & weapon_flags::HoldingWeapon) && illegal_check(w)) {  // holding a weapon
            anim = 7810;
        } else {
            wrestler_set_anim(w, (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::EntryWomen) ? 7487 : 7474, 2);  // 0x1D3F / 0x1D32
            w->state_step++;
            return;
        }
        wrestler_set_anim(w, anim, 2);
        w->state_step = 3;
        return;
    }
    case 2: {
        wrestler_push_bounds_along_side(ctx, 6.0f);
        if (w->anim_frames_left > 0)
            return;
        s32 anim_offset = 1;
        if ((ctx->buttons & btn::CUp) && illegal_check(w)) {
            w->place_action_flags &= (u16)~place_action_flags::OnApron;
            w->place_action_flags |= place_action_flags::InRing;
            anim_offset = (mem_u16(w->attrs + offsetof(WrestlerAttrs, traits)) & (trait::EntryOverTop >> 16)) ? -1 : 2;  // the upper half of the word
        }
        wrestler_set_anim(w, w->anim_id + anim_offset, 0);
        w->state_step++;
        return;
    }
    case 3:
        wrestler_push_bounds_along_side(ctx, 6.0f);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8013E200: which of the four ring corners (x / z table at 0x80153BF0, 8 bytes each, 230.0
// out) the point `pos` (w's point_120 when pos is null) is within reach of: the radius by kind, 0-3:
// 31, 40, 52 or 70 times sqrt 2. The first corner's index, or -1.
s32 nearest_corner(Wrestler *w, const Vec3 *pos, s32 kind) {
    f32 radius;
    switch (kind) {
    case 0: radius = 0x1.5eb998p+5f; break;  // 43.840622 (0x422F5CCC)
    case 1: radius = 0x1.c48c6p+5f; break;   // 56.568542 (0x42624630)
    case 2: radius = 0x1.26280cp+6f; break;  // 73.539108 (0x42931406)
    case 3: radius = 0x1.8bfad4p+6f; break;  // 98.994949 (0x42C5FD6A)
    default:
        // ? the original leaves the radius as the caller's f20
        VP_UNDECOMPILED("kind outside 0-3: radius is the caller's f20");
    }
    // The original copies 16 bytes (point_120 and the word after it, or pos's 16 bytes); only x and z
    // are read by vec_xz_within.
    Vec3 point = pos ? *pos : w->point_120;
    for (s32 i = 0; i < 4; i++) {
        Vec3 corner;
        corner.x = mem_f32(A_RING_CORNERS + 8 * i);
        corner.y = 0.0f;  // ? not written in the original (stack); vec_xz_within does not read it
        corner.z = mem_f32(A_RING_CORNERS_Z + 8 * i);
        if (vec_xz_within(&corner, &point, radius, nullptr))
            return i;
    }
    return ring_corner::None;
}

// N64 0x8014DF78: on the apron (place_action_flags 0x10), walking along it into the next corner (state 0x02).
// - Mode 1: with `dpad` (the walls it was kept off) along the apron (side_input_check 1 or 2), also in the buttons,
//   and may_act_b, for 9 frames (+0x300). The corner is the ring zone (one back, mod 4, for side 1,
//   which sets pose_flags 0x04).
// - Mode 0, or any failed test, clears the count and gives 0.
// - Any other mode gives 0 and leaves the count.
// No Mercy: input_apron_dpad (0x8013D8BC).
// - Takes the wall bits and a mode (No Mercy reads wall_dirs and has no mode): mode 0 only clears the
//   count, a mode other than 0 / 1 returns 0 without clearing it.
// - The test against the buttons uses the full `dpad` word.
// - The search for a wrestler already walking to that corner (state 2, same dir) is made but its
//   result is not used (No Mercy returns 0 then).
// - The count is not cleared when the walk starts (No Mercy clears it).
s32 input_apron_dpad(WrestlerCtx *ctx, u32 dpad, s32 mode) {
    if (mode != 0) {
        if (mode != 1)
            return 0;
        Wrestler *w = ctx->self;
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
            s32 along = side_input_check(w, (u16)dpad);
            if (along && (ctx->buttons & dpad) && may_act_b(ctx->self, (u16)dpad)) {
                if (++ctx->self->apron_hold < 9)  // the hold count (No Mercy's apron_hold)
                    return 0;
                s32 corner = ctx->self->ring_zone;
                if (along == mode)  // mode is 1 here
                    corner = (corner - 1) & 3;
                // ? the original looks for a wrestler (roster +0x18 not -1) walking to this corner
                // (state 2, dir == corner) but goes on the same way whether it finds one or not.
                for (s32 i = 0; i < 4; i++) {
                    const Wrestler *other = &g_wrestlers[i];
                    if (((Wrestler *)other)->roster_id == -1)
                        continue;
                    if (other->state != state::ApronCornerWalk)
                        continue;
                    if (other->dir == corner)
                        break;
                }
                ctx->self->pose_flags &= (u16)~pose_flags::CounterClockwise;
                if (along == 1)
                    ctx->self->pose_flags |= pose_flags::CounterClockwise;
                ctx->self->dir = (s16)corner;
                wrestler_set_state_now(ctx->self, state::ApronCornerWalk);
                return 1;
            }
        }
    }
    ctx->self->apron_hold = 0;
    return 0;
}

// N64 0x8014E198: C-up with the d-pad held toward a side in `dpad` (the low half of walk_step's result: the sides
// keep_in_bounds stopped the wrestler at).
// - In the ring: the d-pad's direction allowed (0x80153C8E by dpad_dir8) takes dir from it
//   (dpad_to_side), then the tag (tag_try_partner) or out (119).
// - On the apron: dir = the ring zone; the zone's way in (0x80153C58) in a tag match tries the tag,
//   then one illegal_check keeps out of the ring tries apron_partner_start, one it allows re-targets
//   (partner_in_move); then one it allows climbs in (120); the zone's way out
//   (0x80153C50) with may_leave_ring gets down (119, dir from dpad_side_for_facing).
// - On the floor (place_action_flags 0x20): dir = the ring zone; the way in climbs onto the apron (120) for one
//   who may.
// - At the 0x40 place: the d-pad 0x400 with dpad bit 0x01 (its ring edge) sets dir 2, then the same tag / illegal-man
//   steps as the apron and 120.
// No Mercy: input_c_up (0x8013DA8C) has this place in the input order but is built on zone_info
// walls; this one goes by place_action_flags and the zone tables, and is not a line-by-line counterpart.
s32 input_c_up(WrestlerCtx *ctx, u32 dpad) {
    if ((ctx->self->place_action_flags & place_action_flags::InRing) && (ctx->pressed & btn::CUp)) {  // in the ring, C-up
        u32 held = ctx->buttons & dpad;
        if (mem_u16(A_DPAD_BUTTONS + 2u * (u32)dpad_dir8((u16)dpad)) & held) {
            ctx->self->dir = (s16)dpad_to_side((u16)held);
            if (tag_try_partner(ctx))
                return 1;
            wrestler_set_state_now(ctx->self, state::DropDown);  // 0x77, the way out
            return 1;
        }
    }
    if (ctx->self->place_action_flags & place_action_flags::OnApron) {  // on the apron
        ctx->self->dir = (s16)ring_zone_of(&ctx->self->point_120);
        if (ctx->pressed & btn::CUp) {
            if (mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)ctx->self->dir) & ctx->buttons & dpad) {  // the way in
                if (g_match_type & match_type::Tag) {  // tag match
                    if (tag_try_partner(ctx))
                        return 1;
                    if (!illegal_check(ctx->self)) {
                        if (apron_partner_start(ctx->self))
                            return 1;
                    } else {
                        partner_in_move(ctx->self);  // No Mercy's partner_in_move
                    }
                }
                if (illegal_check(ctx->self)) {
                    wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78 climbing in
                    return 1;
                }
            }
            if (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)ctx->self->dir) & ctx->buttons & dpad) {  // the way out
                if (may_leave_ring(ctx->self)) {
                    ctx->self->dir = (s16)dpad_side_for_facing(ctx->self, (u16)dpad);
                    wrestler_set_state_now(ctx->self, state::DropDown);  // 0x77 down off the apron
                    return 1;
                }
            }
        }
    }
    if ((ctx->self->place_action_flags & place_action_flags::OnFloor) && (ctx->pressed & btn::CUp)) {  // on the floor, C-up
        ctx->self->dir = (s16)ring_zone_of(&ctx->self->point_120);
        if (mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)ctx->self->dir) & ctx->buttons & dpad) {
            if (illegal_check(ctx->self)) {
                wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78 climbing in
                return 1;
            }
        }
    }
    if (!(ctx->self->place_action_flags & place_action_flags::RaisedPlace))  // ? the 0x40 place
        return 0;
    if (!(ctx->pressed & btn::CUp))
        return 0;
    if (!(ctx->buttons & dpad & 0x400))
        return 0;
    if (!(dpad & 1))  // bit 0x01: at the raised place's ring edge (keep_in_bounds)
        return 0;
    ctx->self->dir = ring_side::Near;
    if (g_match_type & match_type::Tag) {  // tag match
        if (tag_try_partner(ctx))
            return 1;
        if (!illegal_check(ctx->self)) {
            if (apron_partner_start(ctx->self))
                return 1;
        } else {
            partner_in_move(ctx->self);
        }
    }
    if (!illegal_check(ctx->self))
        return 0;
    wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78
    return 1;
}

// N64 0x8014E4A0: on the apron (place_action_flags 0x10) with the byte 0x800B5D14 equal to 4, at ring zone 0 and
// |x| below 160: pose_flags 0x04 for x below 0 (cleared otherwise), into state 0xAB; 1 when it does.
s32 input_apron_to_place40(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(w->place_action_flags & place_action_flags::OnApron))
        return 0;
    if (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar)  // ? a byte set outside the match
        return 0;
    if (w->ring_zone != ring_side::Far)
        return 0;
    if (!((f64)absf(w->pos.x) < 160.0))
        return 0;
    w = ctx->self;
    if ((f64)w->pos.x < 0.0)
        w->pose_flags |= pose_flags::CounterClockwise;
    else
        w->pose_flags &= (u16)~pose_flags::CounterClockwise;
    wrestler_set_state_now(ctx->self, state::ApronToRaisedPlace);  // 0xAB
    return 1;
}

// N64 0x8014E570: at the 0x40 place (place_action_flags 0x40) with `mask` in the buttons and mask bit 0x04:
// unless a wrestler (any of the four, roster +0x18 not -1) on the apron at ring zone 0 is beyond x
// 160 (mask 0x100) / below -160 (without), sets pose_flags 0x04 by mask 0x100, state 0xAA and
// weapon_release; 1 when it does.
s32 input_place40_to_apron(WrestlerCtx *ctx, u32 mask) {
    if (!(ctx->self->place_action_flags & place_action_flags::RaisedPlace))
        return 0;
    if (!(ctx->buttons & mask))
        return 0;
    if (!(mask & 4))
        return 0;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in the slot
            continue;
        if (!(other->place_action_flags & place_action_flags::OnApron))
            continue;
        if (other->ring_zone != ring_side::Far)
            continue;
        if (mask & 0x100) {
            if (160.0 < (f64)other->pos.x)
                return 0;
        } else {
            if ((f64)other->pos.x < -160.0)
                return 0;
        }
    }
    if (mask & 0x100)
        ctx->self->pose_flags |= pose_flags::CounterClockwise;
    else
        ctx->self->pose_flags &= (u16)~pose_flags::CounterClockwise;
    wrestler_set_state_now(ctx->self, state::RaisedPlaceToApron);  // 0xAA
    weapon_release(ctx->self);
    return 1;
}

// N64 0x8014E784: on the floor (place_action_flags 0x20), C-up with `mask` (the high half of walk_step's result)
// holding both bits of 0x108 or of 0x202, which keep_in_bounds sets beside the raised place: dir 1 (mask 0x08) or 3,
// state 0x78 with scratch_flags 0x01 (onto the raised place, place_action_flags 0x40); 1 when it does.
s32 input_floor_climb_side(WrestlerCtx *ctx, u32 mask) {
    Wrestler *w = ctx->self;
    if (!(w->place_action_flags & place_action_flags::OnFloor))
        return 0;
    if (!(ctx->pressed & btn::CUp))
        return 0;
    if ((mask & 0x108) != 0x108 && (mask & 0x202) != 0x202)
        return 0;
    w->dir = (mask & 8) ? ring_side::Right : ring_side::Left;
    wrestler_set_state_now(ctx->self, state::ClimbOnto);  // 0x78 climbing in
    ctx->self->scratch_flags |= 1;
    return 1;
}

// N64 0x8014E81C: from standing (state_01_stand's input chain), a dive from the 0x40 place at the
// opponent on the floor. It needs:
// - self's place_action_flags 0x40 and the opponent's place_action_flags 0x20;
// - A just pressed (pressed 0x8000) and the held d-pad (buttons & mask) on 0x100 or 0x200;
// - self's z under 528;
// - the held 0x100 / 0x200 bit on the side of the opponent's x (0x100 with x > 0, 0x200 with x < 0);
// - may_leave_ring(self) agreeing.
// Then dir 1 (0x100) / 3 (else) and state 0xAE (the apron-dive handler shared with 0x7E / 0x7F).
// Returns 1 when it started it.
s32 input_place40_dive(WrestlerCtx *ctx, u32 mask) {
    Wrestler *w = ctx->self;
    if (!(w->place_action_flags & place_action_flags::RaisedPlace))
        return 0;
    Wrestler *o = ctx->rec_a;
    if (!(o->place_action_flags & place_action_flags::OnFloor))
        return 0;
    if (!(ctx->pressed & btn::A))
        return 0;
    u16 buttons = ctx->buttons;
    if (((buttons & mask) & 0x300) == 0)
        return 0;
    if (!((f64)w->pos.z < 528.0))
        return 0;
    // the side tests read the held buttons unmasked
    bool toward = false;
    if ((buttons & btn::DRight) && 0.0 < (f64)o->pos.x)
        toward = true;
    else if ((buttons & btn::DLeft) && (f64)o->pos.x < 0.0)
        toward = true;
    if (!toward)
        return 0;
    if (!may_leave_ring(ctx->self))
        return 0;
    ctx->self->dir = (ctx->buttons & btn::DRight) ? ring_side::Right : ring_side::Left;
    wrestler_set_state_now(ctx->self, state::ApronDiveGenericMove87);  // 0xAE (handler shared with the apron dives 0x7E / 0x7F)
    return 1;
}

// N64 0x80150F8C: from standing or running (state_01_stand, run_step). It needs:
// - self's place_action_flags 0x60 (and, with 0x40, z not under 528 and no mask 0x800);
// - mask (the sides keep_in_bounds stopped it at: the high half of walk_step's or run_step's bounds result) not
//   holding both of 0x2800, 0x108 or 0x202;
// - in state 1 (stand) pressed 0x08 and the 0x80153C8E bit of dpad_dir8(mask) in buttons & mask, or in
//   state 3 (run) buttons 0x08 and that bit in mask.
// Then dir = dpad_to_side(mask) and state 0x93; a dir of 1 or 3 takes 0x2000 from mask and, with
// place_action_flags 0x40, sets scratch_flags 0x01. Returns 1 when it started the state.
s32 input_weapon_grab(WrestlerCtx *ctx, u32 mask) {
    Wrestler *w = ctx->self;
    u16 place = w->place_action_flags;
    if (!(place & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
        return 0;
    u16 raised = place & place_action_flags::RaisedPlace;
    if (raised) {
        if ((f64)w->pos.z < 528.0)
            return 0;
    }
    if ((mask & 0x2800) == 0x2800)
        return 0;
    if (raised && (mask & 0x800))
        return 0;
    if ((mask & 0x108) == 0x108)
        return 0;
    if ((mask & 0x202) == 0x202)
        return 0;
    bool from_stand = false;
    if (w->state == state::Standing && (ctx->pressed & btn::CUp)) {
        s32 direction = dpad_dir8((u16)mask);
        if (mem_u16(A_DPAD_BUTTONS + 2 * direction) & (ctx->buttons & mask))
            from_stand = true;
    }
    if (!from_stand) {
        if (ctx->self->state != state::Running)
            return 0;
        if (!(ctx->buttons & btn::CUp))
            return 0;
        s32 direction = dpad_dir8((u16)mask);
        if (!(mem_u16(A_DPAD_BUTTONS + 2 * direction) & mask))
            return 0;
    }
    ctx->self->dir = (s16)dpad_to_side((u16)mask);
    wrestler_set_state_now(ctx->self, state::CrowdWeaponGrab);  // 0x93
    Wrestler *self = ctx->self;
    s16 dir = self->dir;
    if (dir != ring_side::Right && dir != ring_side::Left)
        return 1;
    if (mask & 0x2000)
        self->dir = (s16)(dir | 0x2000);
    if (!(ctx->self->place_action_flags & place_action_flags::RaisedPlace))
        return 1;
    ctx->self->scratch_flags |= 1;
    return 1;
}

// N64 0x800EF3B4: an empty function (jr ra).
void opponent_changed_stub(s32, s32) {  // a caller passes the slot and its new opponent
}

// N64 0x800F96D0: lists the other live wrestlers by distance from `from`, nearest first, into four
// 12-byte entries {slot, angle, dist} (unused: slot -1).
// - A wrestler counts when its slot index is not w's slot, it has a bit of `mask` in update_flags (any wrestler when
//   mask is 0) and no pose_flags 0x40.
// - The angle and distance are line_xz from `from` to its point_120.
void wrestlers_by_distance(Wrestler *w, const Vec3 *from, void *out, u16 mask) {
    // One entry of the list (a stack record of the caller, no address of its own).
    struct Near {
        s32 slot;   // +0x00: the wrestler's slot, -1 unused
        s32 angle;  // +0x04: the angle from `from` (line_xz)
        f32 dist;   // +0x08: the distance from `from` (line_xz)
    };
    static_assert(sizeof(Near) == 12, "Near size");
    Near *entries = (Near *)out;
    for (s32 k = 3; k >= 0; k--)
        entries[k].slot = -1;
    s32 n = 0;
    Near *next = entries;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // an empty slot
            continue;
        if (i == w->slot)  // the index against w's slot (not o->slot)
            continue;
        if (mask != 0 && !(mask & o->update_flags))
            continue;
        if (o->pose_flags & pose_flags::Airborne)
            continue;
        struct { f32 dx, dist, dz; s32 angle; } seg;
        line_xz(from, &o->point_120, &seg);
        next->slot = i;
        next->dist = seg.dist;
        next->angle = seg.angle;
        n++;
        next++;
    }
    // Selection sort, nearest first: swaps when a later entry is strictly nearer.
    for (s32 i = 0; i < n - 1; i++) {
        for (s32 j = i + 1; j < n; j++) {
            if (entries[j].dist < entries[i].dist) {
                Near held = entries[i];
                entries[i] = entries[j];
                entries[j] = held;
            }
        }
    }
}

// N64 0x800F9CA4: the side (0-3) the d-pad points to.
// - A diagonal (dpad_diagonal_quadrant not -1): exactly 0x900 / 0x500 / 0x600 / 0xA00 give
//   0 / 1 / 2 / 3, kept when the side's angle (0x80153C10) is within -512..1536 of w's facing
//   (angle_diff), else the next side round ((side + 1) & 3).
// - A straight one: exactly 0x800 / 0x100 / 0x400 / 0x200 give 0 / 1 / 2 / 3.
s32 dpad_side_for_facing(Wrestler *w, u16 dpad) {
    u32 bits = dpad;
    s32 side = 0;
    bool set = false;
    if (dpad_diagonal_quadrant((u16)bits) != -1) {
        if (bits == (btn::DUp | btn::DRight)) { side = ring_side::Far; set = true; }
        if (bits == (btn::DDown | btn::DRight)) { side = ring_side::Right; set = true; }
        if (bits == (btn::DDown | btn::DLeft)) { side = ring_side::Near; set = true; }
        if (bits == (btn::DUp | btn::DLeft)) { side = ring_side::Left; set = true; }
        // ? any other value keeps the caller's s1 register (never initialised here)
        if (!set)
            VP_UNDECOMPILED("diagonal d-pad with other bits: the result is the caller's s1 register");
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)side), w->facing);  // angle_diff to the side's angle
        if ((u32)(diff + 512) < 2049u)
            return side;
        return (side + 1) & 3;
    }
    if (bits == btn::DUp) { side = ring_side::Far; set = true; }
    if (bits == btn::DRight) { side = ring_side::Right; set = true; }
    if (bits == btn::DDown) { side = ring_side::Near; set = true; }
    if (bits == btn::DLeft) { side = ring_side::Left; set = true; }
    // ? any other value (0, or several straight bits) returns the caller's s1 register
    if (!set)
        VP_UNDECOMPILED("d-pad not one straight direction: the result is the caller's s1 register");
    return side;
}

// N64 0x800FB76C: with pose_flags 0x800, puts the wrestler's pos on its point_120 (x and z) and then on
// the rope line of its ring zone: zone 0 z = 265, 1 x = 265, 2 z = -265, 3 x = -265 (other zones keep
// the point). 1 when it did, else 0.
s32 wrestler_snap_to_rope_line(Wrestler *w) {
    if (!(w->pose_flags & pose_flags::ApronLine))
        return 0;
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: w->pos.z = 265.0f; break;
    case ring_side::Right: w->pos.x = 265.0f; break;
    case ring_side::Near: w->pos.z = -265.0f; break;
    case ring_side::Left: w->pos.x = -265.0f; break;
    }
    return 1;
}
}  // namespace vpw2
