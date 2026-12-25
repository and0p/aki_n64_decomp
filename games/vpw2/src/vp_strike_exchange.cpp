// vp_strike_exchange.cpp: the standing strike exchange out of a grapple (states 0x5A / 0x5B) and the strikes on a downed
// opponent from the mount (0x5C to 0x61), with their helpers. VPW2 has these; No Mercy does not.
// See README.md. Checked against the machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8010AC90: state 0x5A, the attacker of the standing strike exchange out of a grapple (the
// defender in 0x5B).
// - Every frame: pose_flags 0x2000 and the pair's bounds.
// - Step 0 loads generic moves 284, 285 and 286 and keeps each one's two animation styles per slot
//   (0x8015D9D0 / D9D8, D9E0 / D9E8, D9F0 / D9F8), plays the first, and sets the blow count (aux_timer)
//   to 10 with grapple_flags 0x01, else 6.
// - Step 1 waits for the last frame.
// - Step 2 plays the guard (D9E0).
// - Step 3 waits for the blow (state_flags 0x01, set in step 5) or grapple_strikes_attacker_next_blow,
//   and with the events puts the defender at step 3.
// - Step 4 starts the blow (grapple_strikes_move_pick): with grapple_flags 0x100000 the finishing move (D9F0,
//   step 6, defender step 7), else the blow's animation, one blow used, the defender at step 4.
// - Step 5: up to the hit frame (anim_player[9]) it closes on 130 in front of the defender and turns to
//   face it. On the hit frame it flags the defender (state_flags 0x04); a blocked or countered blow
//   (defender's 0x02) that ends the exchange (no blows left or a counter, 0x08) without grapple_flags 0x800000
//   plays the defender's reaction style; a blow that lands is counted (stats_count 0). From 4 frames
//   before the end grapple_strikes_attacker_next_blow may queue the next blow. At the end: blows left
//   with the defender still in 0x5B and no grapple_flags 0x800000 back to step 2, else settle (0x33).
// - Step 6: the finishing move's slide, then state 0x66.
void state_5A_grapple_strikes_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    s32 slot = ctx->slot;
    w->pose_flags |= pose_flags::InMove;
    state_bounds(w, o, nullptr, 0);
    switch ((u32)(s32)w->state_step) {
    case 0: {
        // per slot, two s16 animation styles of each of the three moves
        wrestler_start_move(w, slot, 284);
        mem_w16(0x8015D9D0 + 2 * slot, (u16)move_anim_id(w, 0));
        mem_w16(A_GRAPPLE_STRIKES_OPEN_DEF_ANIM + 2 * slot, (u16)move_anim_id(w, 1));
        wrestler_start_move(w, slot, 285);
        mem_w16(0x8015D9E0 + 2 * slot, (u16)move_anim_id(w, 0));
        mem_w16(A_GRAPPLE_STRIKES_GUARD_DEF_ANIM + 2 * slot, (u16)move_anim_id(w, 1));
        wrestler_start_move(w, slot, 286);
        mem_w16(0x8015D9F0 + 2 * slot, (u16)move_anim_id(w, 0));
        mem_w16(A_GRAPPLE_STRIKES_FINISH_DEF_ANIM + 2 * slot, (u16)move_anim_id(w, 1));
        wrestler_set_anim(w, mem_s16(0x8015D9D0 + 2 * slot), 3);
        w->aux_timer = (w->grapple_flags & grapple_flags::FinisherMode) ? 10 : 6;  // the blows in the exchange
        w->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left != 1)
            return;
        w->state_step++;
        return;
    case 2:
        wrestler_set_anim(w, mem_s16(0x8015D9E0 + 2 * slot), 3);
        w->state_step++;
        [[fallthrough]];
    case 3:
        if (w->state_flags & 1) {  // the next blow is queued
            w->state_flags &= 0xFFFE;
            w->state_step++;
            return;
        }
        if (grapple_strikes_attacker_next_blow(ctx))
            w->state_step++;
        if (move_event(ctx, 0))
            o->state_step = 3;
        return;
    case 4:
        grapple_strikes_move_pick(ctx);
        if (w->grapple_flags & grapple_flags::ExchangeFinish) {  // the finishing move
            pair_scripted_place(w, o, 0);
            wrestler_set_anim(w, mem_s16(0x8015D9F0 + 2 * slot), 2);
            w->state_step = 6;
            w->aux_timer = (u16)(w->aux_timer - 1);
            o->state_step = 7;
        } else {
            wrestler_move_pos_to_pelvis(w);
            wrestler_restart_anim(w, move_anim_id(w, 0), 2);
            w->aux_timer = (u16)(w->aux_timer - 1);
            w->state_step++;
            o->state_step = 4;
            o->state_flags &= 0xFFFD;
        }
        return;
    case 5: {
        if (!(w->anim_player[9] < w->anim_frame)) {
            // closing in on 130 in front of the defender and turning to face it by the hit frame
            s32 frames = w->anim_player[9] - w->anim_frame + 1;
            Vec3 off;
            off.x = 0.0f;
            off.y = 0.0f;  // ? not written by the original (stack); point_at_offset reads only x / z
            off.z = 130.0f;
            Vec3 goal;
            goal.y = 0.0f;  // ? not written by the original or its callees; only x / z are used
            point_at_offset(&o->point_120, &off, o->facing, &goal);
            step_xz_over_frames(&w->pos, &goal, frames, &w->step_vec);
            wrestler_translate(w, &w->step_vec);
            s32 turn = angle_diff(angle_add(o->facing, 2048), w->facing);
            w->facing = angle_add(w->facing, VP_DIV(turn, frames));
        }
        if (w->anim_frame == w->anim_player[9]) {  // the hit frame
            u16 defender_flags = (u16)(o->state_flags | 4);
            o->state_flags = defender_flags;
            if (defender_flags & 2) {  // blocked or countered
                if ((w->aux_timer == 0 || (defender_flags & 8)) && !(w->grapple_flags & grapple_flags::ExchangeLastBlow)) {
                    if (mem_s16(o->move + 4) != 0) {
                        wrestler_move_pos_to_pelvis(w);
                        wrestler_set_anim(w, move_anim_id(o, 1), 2);
                    } else {
                        wrestler_set_anim(w, move_anim_id(o, 1), 1);
                    }
                }
            } else {
                stats_count(ctx->self, 0);
            }
        }
        if (!(w->anim_frame < w->anim_player[4] - 4)) {
            if (grapple_strikes_attacker_next_blow(ctx))
                w->state_flags |= 1;
        }
        if (w->anim_frames_left > 0)
            return;
        if ((s16)w->aux_timer != 0 && o->state == state::StrikeExchangeDefender && !(w->grapple_flags & grapple_flags::ExchangeLastBlow)) {  // 0x5B
            wrestler_set_step(w, 2);
        } else {
            anim_end_apply(w);
            wrestler_unpair(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33, settle
        }
        return;
    }
    case 6:
        pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        wrestler_set_state(w, state::ChainMoveAttacker);  // 0x66
        return;
    default:
        return;
    }
}

// N64 0x8010B1B8: state 0x5B, the defender of the standing strike exchange (the attacker in 0x5A,
// ctx slot_a).
// - Every frame: pose_flags 0x2000 and the pair's bounds.
// - Steps 0-2 hold the two guard animations the attacker stored for its slot (0x8015D9D8, then
//   0x8015D9E8 looped), the block count +0x8A cleared at step 0.
// - Step 3: the end of the animation and the settle pose.
// - Step 4, each blow: the guard looped; grapple_strikes_defender_block reads the d-pad (1: block,
//   state_flags 0x02; 2: counter, 0x0A). When the attacker flags the hit frame (state_flags 0x04):
//   - not blocked takes the blow (apply_damage) and, unless move_aftermath_check takes over (pose_flags
//     0x02 cleared), plays the attacker's reaction style, step 5;
//   - blocked with blows left plays the block and hits back (apply_damage(w, w, o)), step 5;
//   - a counter (or the last blow blocked) without the attacker's grapple_flags 0x800000 is counted
//     (stats_count 1) and by the counter move's number (+4 of the move record) either sound 300 and
//     move_chain_check, or its animation (and the pair placed, step 6).
// - Step 5 goes back to the guard (step 2) while the attacker has blows left and is still in 0x5A; else
//   (as at step 3) the end of the animation and the settle pose.
// - Step 6: the counter move's slide, then this wrestler 0x68 and the attacker 0x69, unpaired.
// - Steps 7 / 8 the attacker's finishing move (0x8015D9F8), with a last chance to reverse it
//   (grapple_strikes_defender_reverse), then 0x67.
void state_5B_grapple_strikes_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::InMove;
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    s32 attacker_slot = ctx->slot_a;  // the attacker's slot: its stored animations
    switch ((u32)(s32)w->state_step) {
    case 0:
        wrestler_set_anim(w, mem_s16(A_GRAPPLE_STRIKES_OPEN_DEF_ANIM + 2 * attacker_slot), 3);
        w->slide_frames = 0;  // ? +0x8A here counts the defender's blocks (grapple_strikes_defender_block)
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, mem_s16(A_GRAPPLE_STRIKES_GUARD_DEF_ANIM + 2 * attacker_slot), 3);
        w->state_step++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_restart_anim(w, mem_s16(A_GRAPPLE_STRIKES_GUARD_DEF_ANIM + 2 * attacker_slot), 3);
        return;
    case 3:
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    case 4: {
        Wrestler *o = ctx->rec_a;
        if (!(w->anim_frames_left > 0))
            wrestler_restart_anim(w, mem_s16(A_GRAPPLE_STRIKES_GUARD_DEF_ANIM + 2 * attacker_slot), 3);
        s32 block_result = grapple_strikes_defender_block(ctx);
        if (block_result == 1)
            w->state_flags |= 2;  // block
        else if (block_result == 2)
            w->state_flags |= 0xA;  // counter
        u16 flags = w->state_flags;
        if (!(flags & 4))  // the attacker's hit frame
            return;
        w->state_flags = flags & 0xFFFB;
        flags = w->state_flags;
        if (flags & 2) {
            if ((o->aux_timer == 0 || (flags & 8)) && !(o->grapple_flags & grapple_flags::ExchangeLastBlow)) {
                stats_count(w, 1);
                s16 counter_move = mem_s16(w->move + 4);
                bool chain;
                if (counter_move == 0) {
                    wrestler_restart_anim(w, move_anim_id(w, 0), 1);
                    chain = false;
                    w->state_step = 6;
                } else {
                    // jump table 0x80155E98 on counter_move - 180 (0..23); outside it the animation branch
                    switch ((u32)(s32)(s16)(counter_move - 180)) {
                    case 0: case 1: case 2: case 3: case 4: case 5:
                    case 7: case 9: case 11: case 13: case 15: case 17: case 19: case 21: case 23:
                        chain = true;
                        break;
                    default:
                        chain = false;
                        break;
                    }
                    if (chain) {
                        sfx_play_slot(w->slot, 300);
                        move_chain_check(ctx);
                        return;
                    }
                    wrestler_restart_anim(w, move_anim_id(w, 0), 2);
                    // ? ctx +0x30 (opp_distance) copied to +0x290 (dive_target.y)
                    w->dive_target.y = ctx->opp_distance;
                    pair_scripted_place(w, ctx->rec_a, 0);
                    w->state_step = 6;
                }
            } else {
                wrestler_restart_anim(w, move_anim_id(w, 0), 1);
                apply_damage(w, w, o);
                w->state_step++;
            }
        } else {
            apply_damage(o, o, w);
            if (move_aftermath_check(o, o, w, 0)) {
                w->pose_flags &= (u16)~pose_flags::FromBehind;
                return;
            }
            wrestler_restart_anim(w, move_anim_id(o, 1), 1);
            w->state_step++;
        }
        w->state_flags &= 0xFFFD;
        w->update_flags |= update_flags::RunAgain;
        return;
    }
    case 5: {
        if (w->anim_frames_left > 0)
            return;
        Wrestler *o = ctx->rec_a;
        if ((s16)o->aux_timer != 0 && o->state == state::StrikeExchangeAttacker && !(o->grapple_flags & grapple_flags::ExchangeLastBlow)) {  // 0x5A
            wrestler_set_anim(w, mem_s16(A_GRAPPLE_STRIKES_GUARD_DEF_ANIM + 2 * attacker_slot), 3);
            w->state_step = 2;
            w->update_flags |= update_flags::RunAgain;
        } else {
            anim_end_apply(w);
            wrestler_settle_pose(w);
        }
        return;
    }
    case 6:
        if (mem_s16(w->move + 4) != 0) {
            if (!pair_slide_step(w, nullptr))
                return;
        }
        wrestler_set_state(w, state::CarryMoveAttacker);              // 0x68
        wrestler_set_state(ctx->rec_a, state::CarryMoveDefender);     // 0x69
        wrestler_unpair(ctx->rec_a);
        w->update_flags |= update_flags::PairLeader;
        w->pair_slot = ctx->slot_a;
        ctx->rec_a->pair_other = ctx->slot;
        return;
    case 7:
        w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
        wrestler_set_anim(w, mem_s16(A_GRAPPLE_STRIKES_FINISH_DEF_ANIM + 2 * attacker_slot), 3);
        w->state_step++;
        [[fallthrough]];
    case 8:
        grapple_strikes_defender_reverse(ctx);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, move_anim_id(ctx->rec_a, 1), 1);
        wrestler_set_state(w, state::ChainMoveDefender);  // 0x67
        return;
    default:
        return;
    }
}

// N64 0x8010B698: state 0x5C, the attacker tackling a standing opponent into the mount (a strong
// grapple attempt by a wrestler with trait StyleShoot, grapple_start_pair). Step 0 snaps the position to
// the pelvis and plays 7965, or 8000 from behind (its own grapple_flags 0x80); counts frames at count_timer, keeps the
// pair in bounds (6.0, joints 0x8F1FE) and hands on through move_event(1024) from step 0 on.
void state_5C_ground_strikes_start_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::Rear) ? 8000 : 7965, 2);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        keep_in_bounds_pair(w, ctx->rec_a, nullptr, 6.0f, 0x8F1FE);
        move_event(ctx, 1024);
        break;
    default:
        break;
    }
}

// N64 0x8010B750: state 0x5D, the partner of 0x5C.
// - Step 0 slides into place under the attacker over 6 frames (slide_vector_from_point toward the
//   attacker's pos + (-5, 63.5) turned by its facing, or (5, 73.5) with the attacker's grapple_flags 0x80),
//   turning to face it (its facing + 0x800, or the same way with 0x80) by turn_step = the difference / 6
//   a frame, and plays the attacker's animation + 1 (8001, getting tackled from behind, after 8000).
// - Frames 1-6 move by step_vec and turn.
// - Every frame from step 0 on keeps the pair in bounds (6.0, joints 0x8F1FE).
void state_5D_ground_strikes_start_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *attacker = ctx->rec_a;
    switch (w->state_step) {
    case 0: {
        s32 goal_facing = angle_add(attacker->facing, 2048);
        // off.y is never written (stack leftover); point_at_offset reads x / z only
        Vec3 off = {-5.0f, 0.0f, 63.5f};
        if (attacker->grapple_flags & grapple_flags::Rear) {
            off.x = 5.0f;
            off.z = 73.5f;
            goal_facing = attacker->facing;
        }
        Vec3 goal = {0.0f, 0.0f, 0.0f};  // goal.y is never written; slide_vector_from_point reads x / z only
        point_at_offset(&attacker->pos, &off, attacker->facing, &goal);
        slide_vector_from_point(w, &goal, 6);  // step_vec toward goal over 6 frames
        w->turn_step = angle_diff(goal_facing, w->facing) / 6;  // angle_diff, a sixth a frame
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, attacker->anim_id + 1, 2);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
    }
        [[fallthrough]];
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7) {
            wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
        }
        keep_in_bounds_pair(w, attacker, nullptr, 6.0f, 0x8F1FE);
        break;
    default:
        break;
    }
}

// N64 0x8010B8D0: state 0x5E, the other way into the ground strikes: walks to the downed opponent's
// side and turns across it.
// - Step 0 (place_action_flags 0x01, pose_flags 0x100) plays anim_pick 0.
// - Step 1 picks the side by the angle to the opponent against its facing (x 90 and aux_timer 1,
//   turning to its facing - 0x400; or x -90, aux_timer 0, facing + 0x400), z 5 and aux_timer + 2 with
//   the opponent face down (pose_flags 0x01) else z -5, plans the walk to that point off the opponent's
//   point_120 (ground_approach_plan) and the facing to turn to (lockup_facing).
// - Step 2 walks and turns (56 a frame); with both done plays the 0x80152DFC animation by aux_timer and
//   sets state_flags 0x01 for the partner in 0x5F.
// - Step 3 keeps the pair in bounds (4.0, 0xFFFFE) and hands on (move_event 1024).
void state_5E_ground_strikes_approach_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        w->place_action_flags |= place_action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1: {
        // off.y is never written (stack leftover); point_at_offset reads x / z only
        Vec3 off = {0.0f, 0.0f, 0.0f};
        s32 turn;
        if (angle_diff(o->facing, ctx->facing_to_opponent) < 0) {  // angle_diff
            off.x = -90.0f;
            turn = 1024;
            w->aux_timer = 0;
        } else {
            off.x = 90.0f;
            turn = -1024;
            w->aux_timer = 1;
        }
        if (o->pose_flags & pose_flags::FaceDown) {  // the opponent lies face down
            off.z = 5.0f;
            w->aux_timer = (u16)(w->aux_timer + 2);
        } else {
            off.z = -5.0f;
        }
        Vec3 goal = {0.0f, 0.0f, 0.0f};  // goal.y is never written; ground_approach_plan reads x / z only
        point_at_offset(&o->point_120, &off, o->facing, &goal);
        ground_approach_plan(ctx, &goal, 0);
        w->lockup_facing = angle_add(o->facing, turn);
        w->state_step = (s16)(w->state_step + 1);
    }
        [[fallthrough]];
    case 2: {
        w->place_action_flags |= place_action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 2.0f, (Vec3 *)ctx->self->approach_pts, 2);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(w, w->lockup_facing, 56, 0);
        if (done != 2)
            break;
        // ? aux_timer (u16 in types.h) is read with lh here: the table index 0-3
        wrestler_set_anim(w, mem_s16(0x80152DFC + 2 * (s32)(s16)w->aux_timer), 2);  // the four approach animations
        w->state_flags |= 1;  // tells the partner (state 0x5F) to follow
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 3:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        move_event(ctx, 1024);
        break;
    default:
        break;
    }
}

// N64 0x8010BB2C: state 0x5F, the partner of 0x5E: place_action_flags 0x201 every frame; step 0 runs
// lying_anim_settle, then lies there until the attacker's state_flags 0x01 and plays the attacker's
// animation + 1 (mode 6); step 2 keeps the pair in bounds (4.0, 0xFFFFE).
void state_5F_ground_strikes_approach_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1: {
        Wrestler *attacker = ctx->rec_a;
        if (!(attacker->state_flags & 1))
            break;
        wrestler_set_anim(w, attacker->anim_id + 1, 6);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 2:
        keep_in_bounds_pair(w, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
        break;
    default:
        break;
    }
}

// N64 0x8010BC00: state 0x60, the attacker sitting on a downed opponent (the mount) and striking.
// - Every frame: state_bounds.
// - Animations 7967 and up with the opponent face up, 8002 (in top mount, struggling for control) and up
//   face down (the opponent's pose_flags 0x01).
// - Step 0 clears the counters (aux_timer: blows, +0x8C: blows since the last reversal, +0x64: the sides
//   hit, the opponent's slide_frames).
// - Step 1 plays the mount idle (mode 6 once state_flags 0x01 is set, else 1) and sets the wait, 60
//   frames (90 with meter_flags 0x0C).
// - Step 2, the wait (state_flags 0x01): ground_strikes_check_broken_up first.
//   - Time out: step 7 with state_flags 0x2C, whose 0x20 makes it the defender's reversal (move 253 / 255).
//   - A rope break (state_flags 0x1000, set by 0x61) under rule 0x02 in the ring (place_action_flags 0x08) costs
//     the opponent a point under rule 0x10000 (point_rule_deduct 0, and the HUD message when
//     0x800A4048 is 4) or shows the message with both role_flags 0x08, and gets off as R does (7969 /
//     8004, state_flags 0x02).
//   - Else ground_strikes_attacker_buttons reads the strike buttons: B a blow on the side the d-pad
//     gives (7971 / 8006 + 2 x side, generic move 45 / 54 + side, stats), A the attacker's move 252 / 254 (step 7);
//     the stick alone a taunt from on top (7991 / 8022 + side, generic move 53, state_flags 0x200; 7993
//     cut-throat, 7994 pointing at the cheek, 8022 / 8023 taunts).
// - Step 4, the blow: at frame anim_player[8] state_flags 0x100; past anim_player[9]
//   ground_strikes_attacker_buttons again; at the last frame apply_damage lands it:
//   - the defender's 0x20 / 0x40 turn it into a reversal (7981 / 8014, +2 and generic move + 1 with
//     0x40, which is passed to the defender);
//   - a taunt (0x200) goes back to step 1;
//   - else the side is kept in +0x64, and four sides or more with the opponent's +0x2A4 at or under 5.0,
//     a 50% roll, rule 0x10, both role_flags 0x08 and rule 0x100 or place_action_flags 0x08 start the finish (7987 /
//     8018, state_flags 0x400, step 9); ten blows on a face-up opponent play 7985 (0x80, step 6), else
//     back to step 1.
// - Step 5 the reversal.
// - Step 6 the ten-blow animation, then remounts (8002, generic move 52, apply_damage).
// - Steps 7-10 end through move_event.
void state_60_ground_strikes_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        // ? aux_timer (+0x88) and the opponent's slide_frames (+0x8A) are counters here (blows,
        // guards), not their No Mercy meanings
        w->aux_timer = 0;
        w->ground_blow_count = 0;   // blows since the last reversal
        w->saved_end_flags = 0;   // the sides hit, as bits
        o->slide_frames = 0;
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        w->hold_flags |= hold_flags::Holding;
        wrestler_set_anim(w, (o->pose_flags & pose_flags::FaceDown) ? 8002 : 7967, (w->state_flags & 1) ? 6 : 1);
        w->count_timer = (w->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)) ? 90 : 60;
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 2: {
        w->state_flags |= 1;
        if (ground_strikes_check_broken_up(ctx))
            break;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer < 0) {  // the time ran out: the defender's reversal (step 7 with 0x20)
            w->state_step = 7;
            w->state_flags |= 0x2C;
            break;
        }
        u16 flags = w->state_flags;
        if ((flags & 0x1000) && (g_match_rules & match_rules::RopeBreak) && (w->place_action_flags & place_action_flags::InRing)) {  // a rope break
            if (g_match_rules & match_rules::PointRule) {
                w->state_flags = flags | 2;
                point_rule_deduct(o, 0);  // the point rule's rope-break deduction
                if (mem_s8(A_ROPE_BREAK_OPTION) == rope_break_rule::FreeWithMessage)
                    hud_rope_break_message();  // the HUD message
            } else {
                w->state_flags = flags | 2;
                if (w->role_flags & o->role_flags & role_flags::Legal)
                    hud_rope_break_message();
            }
        }
        if ((ctx->pressed & btn::R) || (w->state_flags & 2)) {  // R (or the rope break): get off
            w->state_flags |= 2;
            wrestler_set_anim(w, (o->pose_flags & pose_flags::FaceDown) ? 8004 : 7969, 6);
            w->state_step = (s16)(w->state_step + 1);
            break;
        }
        ground_strikes_attacker_buttons(ctx);  // A / B: state_flags 0x04, the side at +0x7B, A also 0x08
        flags = w->state_flags;
        if (flags & 4) {
            if (flags & 8) {  // A: the move
                w->state_step = 7;
                break;
            }
            s32 anim, move;
            if (o->pose_flags & pose_flags::FaceDown) {
                anim = 8006;
                move = 54;
            } else {
                anim = 7971;
                move = 45;
            }
            wrestler_set_anim(w, anim + 2 * (s32)w->side_index, 6);
            wrestler_set_generic_move(w, move + (s32)w->side_index);
            stats_count(w, 0);
        } else {
            if (ctx->stick_pushed == 0)  // no stick
                break;
            w->state_flags = flags | 0x200;  // a taunt
            // ctx +0x18 / +0x1C: the stick x / y (s32)
            s32 side = angle_to_side(vec_xz_angle((f32)ctx->stick_x, (f32)ctx->stick_y));
            w->side_index = (s8)side;
            wrestler_set_anim(w, ((o->pose_flags & pose_flags::FaceDown) ? 8022 : 7991) + (s32)(s8)side, 6);
            wf<u8>(w, 0x7B) = (u8)((u8)w->side_index + 1);
            wrestler_set_generic_move(w, 53);
        }
        w->state_step = 4;
        break;
    }
    case 3:
        move_event(ctx, 0);
        break;
    case 4: {
        if (ground_strikes_check_broken_up(ctx))
            break;
        if (w->anim_frame == w->anim_player[8])  // the blow is marked; the damage comes at the last frame
            w->state_flags |= 0x100;
        else
            w->state_flags &= 0xFEFF;
        if ((s32)w->anim_player[9] < w->anim_frame)
            ground_strikes_attacker_buttons(ctx);
        s32 frames_left = w->anim_frames_left;
        if (frames_left != 1)
            break;
        apply_damage(w, w, o);  // the blow lands
        u16 flags = w->state_flags;
        if (flags & 0x60) {  // the defender guarded it: the reversal
            w->state_flags = flags & 0xFDFF;
            s32 anim, move;
            if (o->pose_flags & pose_flags::FaceDown) {
                anim = 8014;
                move = 59;
            } else {
                anim = 7981;
                move = 50;
            }
            if (w->state_flags & 0x40) {
                anim += 2;
                move += 1;
                o->state_flags |= 0x40;
            }
            wrestler_set_anim(w, anim, 6);
            wrestler_set_generic_move(w, move);
            w->ground_blow_count = 0;
            w->saved_end_flags = 0;
            w->state_step = (s16)(w->state_step + 1);
            break;
        }
        if (flags & 0x200) {  // a taunt: back to the wait
            w->state_flags = flags & 0xFDFF;
            w->state_step = 1;
            break;
        }
        w->aux_timer = (u16)(w->aux_timer + 1);
        // ? sllv: the shift count is the side's low 5 bits; frames_left is 1 here
        u32 sides_hit = (u32)w->saved_end_flags | ((u32)frames_left << ((u32)(s32)w->side_index & 31));
        w->saved_end_flags = (u16)sides_hit;
        s32 n = 0;  // the sides hit (the bits of the low half)
        u32 bits = sides_hit;
        if (bits & 0xFFFF) {
            u32 low_bit = bits & 1;
            do {
                n += (s32)low_bit;
                bits = (bits & 0xFFFF) >> 1;
                low_bit = bits & 1;
            } while (bits != 0);
        }
        if (n >= 4 && (f64)o->region[0] <= 5.0 && chance_check(500) && (g_match_rules & match_rules::Submission) &&
            (w->role_flags & o->role_flags & role_flags::Legal) && ((g_match_rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing))) {
            w->state_flags |= 0x400;  // the finish
            wrestler_set_anim(w, (o->pose_flags & pose_flags::FaceDown) ? 8018 : 7987, 6);
            w->state_step = 9;
            break;
        }
        w->ground_blow_count = (s16)(w->ground_blow_count + 1);
        if (w->ground_blow_count < 10 || (o->pose_flags & pose_flags::FaceDown)) {
            w->state_step = 1;
            break;
        }
        w->state_flags |= 0x80;  // ten blows on a face-up opponent
        wrestler_set_anim(w, 7985, 6);
        w->saved_end_flags = 0;
        w->state_step = 6;
        break;
    }
    case 5:
        if (!(w->state_flags & 0x40) && ground_strikes_check_broken_up(ctx))
            break;
        if (w->anim_frames_left != 1)
            break;
        apply_damage(w, o, w);  // the reversal lands on the attacker
        if (w->state_flags & 0x40) {
            move_event(ctx, 512);
        } else {
            w->state_flags &= 0xFF9F;
            w->state_step = 1;
        }
        break;
    case 6:
        w->hold_flags |= hold_flags::Holding;
        if (w->anim_frames_left > 0)
            break;
        w->state_flags &= 0xFF7F;
        anim_end_apply(w);
        wrestler_set_anim(w, 8002, 1);  // back in top mount
        wrestler_set_generic_move(w, 52);
        apply_damage(w, w, o);
        w->state_step = 1;
        break;
    case 7: {
        s32 anim;
        if (w->state_flags & 0x20) {
            anim = move_anim_id(o, 1);
        } else {
            wrestler_start_move(w, ctx->slot, (o->pose_flags & pose_flags::FaceDown) ? 254 : 252);
            anim = move_anim_id(w, 0);
        }
        wrestler_set_anim(w, anim, 6);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 8:
        move_event(ctx, (w->state_flags & 0x20) ? 512 : 9344);
        break;
    case 9:
        move_event(ctx, 0);
        break;
    case 10:
        move_event(ctx, 512);
        break;
    default:
        break;
    }
}

// N64 0x8010C2DC: state 0x61, the partner of 0x60 (mounted, struggling), following the attacker's
// animation + 1.
// - Every frame: any of A / B / C / L / R pressed: ground_hold_crawl with the held buttons. state_bounds into
//   wall_dirs; on the ropes, unless rule 0x10000 wants a C button pressed, sets the attacker's
//   state_flags 0x1000 (the rope break).
// - Step 1 at the attacker's flags: ground_strikes_check_broken_up first.
//   - Getting off (0x02) follows.
//   - A blow (0x04, cleared) follows into step 3, or for the A move (0x08) the guard test
//     ground_strikes_defender_guard (or 0x20 already set) sets 0x20 and starts move 253 / 255 (face
//     down) into step 6.
//   - A taunt (0x200) plays 7995 / 8026 (mounted, struggling), clears the attacker's 0x800 and keeps
//     whether the stick is pushed (+0x64) for step 3.
// - Step 2: once let go, pose_flags 0x10 and state 0x33.
// - Step 3: pushing or letting go of the stick sets the attacker's 0x800;
//   at the hit frame (0x100) during a taunt with a
//   change both stats and 0x60 (turned), else the guard test both stats, 0x20 and slide_frames + 1; at
//   the last frame with 0x4E0 the attacker's animation + 1 into step 5 (0x80), 8 (0x400) or 4, else
//   step 0.
// - Step 4: move_event with its own 0x40, else back to step 0 at the last frame.
// - Step 5 remounts (the attacker's animation + 1) into step 0.
// - Steps 6-8 end through move_event (step 8 also marks end_flags 0x20 by the attacker's kind-2 events).
void state_61_ground_strikes_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *attacker = ctx->rec_a;
    if (ctx->pressed & (btn::A | btn::B | btn::L | btn::R | btn::CButtons))
        ground_hold_crawl(w, attacker, ctx->buttons);
    u32 rope_dirs = state_bounds(w, attacker, nullptr, 0);
    w->wall_dirs = rope_dirs;
    if (rope_dirs != 0) {
        if (!(g_match_rules & match_rules::PointRule) || (ctx->pressed & btn::CButtons))
            attacker->state_flags |= 0x1000;  // the rope break
    }
    switch (w->state_step) {
    case 0:
        w->hold_flags |= hold_flags::Held;
        wrestler_set_anim(w, attacker->anim_id + 1, (attacker->state_flags & 1) ? 6 : 1);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1: {
        if (ground_strikes_check_broken_up(ctx))
            break;
        u16 attacker_flags = attacker->state_flags;
        if (attacker_flags & 2) {  // the attacker gets off
            wrestler_set_anim(w, attacker->anim_id + 1, 6);
            w->state_step = (s16)(w->state_step + 1);
            break;
        }
        if (attacker_flags & 4) {  // a blow
            attacker->state_flags = attacker_flags & 0xFFFB;
            if (attacker_flags & 8) {  // the A move
                if (ground_strikes_defender_guard(ctx) || (attacker->state_flags & 0x20)) {
                    stats_count(w, 1);
                    attacker->state_flags |= 0x20;
                    wrestler_start_move(w, ctx->slot, (w->pose_flags & pose_flags::FaceDown) ? 255 : 253);
                }
                w->state_step = 6;
                break;
            }
            wrestler_set_anim(w, attacker->anim_id + 1, 6);
            w->state_step = 3;
            break;
        }
        if (!(attacker_flags & 0x200))  // not a taunt
            break;
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 8026 : 7995, 6);
        attacker->state_flags &= 0xF7FF;
        w->state_step = 3;
        w->saved_end_flags = (u16)ctx->stick_pushed;  // stick pushed (0 / 1) when the taunt started
        break;
    }
    case 2:
        if (ctx->self->anim_frames_left > 0)
            break;
        w->pose_flags |= pose_flags::SettleGetUp;
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        break;
    case 3: {
        if (ground_strikes_check_broken_up(ctx))
            break;
        // ? the asm reads ctx +0x16 as a u16: the low half of stick_pushed
        if (w->saved_end_flags != (u16)ctx->stick_pushed)
            attacker->state_flags |= 0x800;  // the stick was pushed or let go
        w->saved_end_flags = (u16)ctx->stick_pushed;
        u16 attacker_flags = attacker->state_flags;
        if (attacker_flags & 0x100) {  // the attacker's hit frame
            if (attacker_flags & 0x200) {  // a taunt
                if (attacker_flags & 0x800) {
                    stats_count(w, 0);
                    stats_count(w, 1);
                    attacker->state_flags |= 0x60;
                }
            } else if (ground_strikes_defender_guard(ctx)) {  // the guard test
                stats_count(w, 0);
                stats_count(w, 1);
                attacker->state_flags |= 0x20;
                w->slide_frames = (s16)(w->slide_frames + 1);  // ? a guard count here
            }
        }
        if (w->anim_frames_left != 1)
            break;
        if (!(attacker->state_flags & 0x4E0)) {
            w->state_step = 0;
            break;
        }
        wrestler_set_anim(w, attacker->anim_id + 1, 6);
        u16 final_flags = attacker->state_flags;
        if (final_flags & 0x80)
            w->state_step = 5;
        else if (final_flags & 0x400)
            w->state_step = 8;
        else
            w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 4:
        if (w->state_flags & 0x40) {
            move_event(ctx, 0);
            break;
        }
        if (ground_strikes_check_broken_up(ctx))
            break;
        if (w->anim_frames_left != 1)
            break;
        w->state_step = 0;
        break;
    case 5:
        w->hold_flags |= hold_flags::Held;
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_anim(w, attacker->anim_id + 1, 1);
        w->state_step = 0;
        break;
    case 6:
        if (attacker->state_flags & 0x20) {
            w->state_flags |= 0x20;
            wrestler_set_anim(w, move_anim_id(w, 0), 6);
        } else {
            wrestler_set_anim(w, attacker->anim_id + 1, 6);
        }
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 7:
        if ((w->state_flags | attacker->state_flags) & 0x20)
            move_event(ctx, 9344);
        else
            move_event(ctx, 512);
        break;
    case 8: {
        // The attacker's animation's 8 (frame, kind) event pairs; a kind-2 event at this frame marks
        // end_flags 0x20. Frame 0 entries are skipped.
        u32 event = anim_events_ptr(attacker->anim_id);
        for (s32 k = 0; k < 8; k++, event += 2) {
            u8 frame = mem_u8(event);
            if (frame != 0 && frame == w->anim_frame && mem_u8(event + 1) == 2)
                w->end_flags |= end_flags::Submitted;
        }
        if (move_event(ctx, 512))
            w->end_flags |= end_flags::Submitted;
        break;
    }
    default:
        break;
    }
}

// N64 0x8010C78C: the mount attacker's strike buttons (state 0x60). Once per blow (state_flags 0x04
// not yet set): A or B pressed sets state_flags 0x04 and keeps the d-pad's side + 1 at +0x7B; A also
// sets 0x08 (the attacker's move 252 / 254).
void ground_strikes_attacker_buttons(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u16 flags = w->state_flags;
    if (flags & 4)
        return;
    if (!(ctx->pressed & (btn::A | btn::B)))  // A / B
        return;
    w->state_flags = flags | 4;
    s32 side = dpad_to_side(ctx->buttons);
    wf<u8>(ctx->self, 0x7B) = (u8)(side + 1);  // the side of the blow
    if (ctx->pressed & btn::A)  // A
        ctx->self->state_flags |= 8;
}

// N64 0x8010C808: whether a third wrestler broke the mount up (1 when it happened).
// - The attacker (state 96, 0x60): +0x72 |= 0x05; with its state_flags 0x10 (BrokenUp, set by
//   state_29_break_up, dive_land_hit or state_82_dive) it comes off,
//   7989 (8004 with the opponent face down, pose_flags 0x01), step 10.
// - The defender (0x61): +0x72 |= 0x06; with the attacker's state_flags 0x10 it plays the attacker's
//   animation + 1, step 2.
s32 ground_strikes_check_broken_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state == state::MountAttacker) {  // 0x60: the mount attacker
        w->hold_flags |= hold_flags::Holding | hold_flags::BreakUpTarget;
        if (!(ctx->self->state_flags & 0x10))
            return 0;
        wrestler_set_anim(ctx->self, (ctx->rec_a->pose_flags & pose_flags::FaceDown) ? 8004 : 7989, 6);
        ctx->self->state_step = 10;
        return 1;
    }
    w->hold_flags |= hold_flags::Held | hold_flags::BreakUpTarget;
    Wrestler *attacker = ctx->rec_a;
    if (!(attacker->state_flags & 0x10))
        return 0;
    wrestler_set_anim(ctx->self, (s32)attacker->anim_id + 1, 6);
    ctx->self->state_step = 2;
    return 1;
}

// N64 0x8010C8D8: the mount defender's guard test (state 0x61; 1 when it guards).
// - Against the attacker's A move (its state_flags 0x08): a roll of 1000 / (attacker's blows
//   (aux_timer) + 8 - own guards (+0x8A), at least 1).
// - Otherwise, not for a ringside ally (role_flags 0x01), the d-pad must match the table 0x80152DF0 entry for
//   the attacker's side (+0x7B): face down (pose_flags 0x01) it sets the attacker's state_flags 0x40 at
//   once; then by the guards so far (0-2) the chance 0x80152E04 sets it too.
// - Returns 1 whenever the d-pad matched.
s32 ground_strikes_defender_guard(WrestlerCtx *ctx) {
    Wrestler *attacker = ctx->rec_a;
    u16 attacker_flags = attacker->state_flags;
    if (attacker_flags & 8) {
        Wrestler *self = ctx->self;
        if (self->role_flags & role_flags::RingsideAlly)
            return 0;
        s32 n = (s32)(s16)attacker->aux_timer + 8 - (s32)self->slide_frames;  // ? lh on aux_timer
        if (n <= 0)
            n = 1;
        f64 guard_chance = 1.0 / (f64)n * 1000.0;
        return chance_check((s32)guard_chance);  // trunc.w.d
    }
    Wrestler *self = ctx->self;
    if (self->role_flags & role_flags::RingsideAlly)
        return 0;
    if ((u32)(ctx->buttons & btn::DPad) != (u32)mem_u16(A_MOUNT_GUARD_DPAD + 2u * (u32)(s32)attacker->side_index))
        return 0;
    if (self->pose_flags & pose_flags::FaceDown)  // face down
        attacker->state_flags = attacker_flags | 0x40;  // the flags read on entry
    s32 n = ctx->self->slide_frames;
    if (n >= 3)
        n = 2;
    if (!chance_check(mem_s16(0x80152E04u + 2u * (u32)n)))
        return 1;
    ctx->rec_a->state_flags |= 0x40;
    return 1;
}

// N64 0x8010CFD0: a wrestler's +0x8A count while it is the defender of the standing strike exchange
// (state 0x5B, where +0x8A counts the blows it guarded) or the mounted wrestler (0x61); else 0.
s32 strikes_defender_guard_count(s32 slot) {
    // The original indexes the records with the slot unchecked.
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("strikes_defender_guard_count slot outside g_wrestlers");
    const Wrestler *w = &g_wrestlers[slot];
    if (w->state == state::StrikeExchangeDefender || w->state == state::MountDefender)  // exchange defender / mounted wrestler
        return w->slide_frames;                 // +0x8A, read signed (lh)
    return 0;
}

// N64 0x8010CA04: the standing strike exchange attacker's next-blow test (state 0x5A; 1 to queue
// it).
// - Never while match_play_stopped holds (0).
// - The finishing move: with grapple_flags 0x01 and attrs +0x38 bit 0x01, or grapple_flags 0x02 and attrs +0x38
//   bit 0x04, and ctx +0x14 set, grapple_flags 0x400000 and 1.
// - Else 1 when A or B is pressed.
s32 grapple_strikes_attacker_next_blow(WrestlerCtx *ctx) {
    if (match_play_stopped())
        return 0;
    Wrestler *w = ctx->self;
    u32 flags = w->grapple_flags;
    if (((flags & grapple_flags::FinisherMode) && (mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 1)) ||
        ((flags & grapple_flags::FinisherTauntBoost) && (mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 4))) {
        if (ctx->stick_pushed != 0) {
            ctx->self->grapple_flags |= grapple_flags::FinisherCalled;
            return 1;
        }
    }
    return (ctx->pressed & (btn::A | btn::B)) ? 1 : 0;  // A / B
}

// N64 0x8010CAAC: the strike exchange attacker's move pick (state 0x5A step 4), by the buttons.
// - grapple_flags 0x400000: move 0x47 with grapple_flags 0x02, else 0x46, on itself (sets grapple_flags 0x100000).
// - grapple_flags 0x01 with A+B (pressed2 0xC000): move 72 on slot_a (grapple_flags 0x100000).
// - A (pressed2 0x8000): grapple_flags 0x100000 and by the d-pad held 35 (up) / 40 (down) / 30 (left or right)
//   / 25, the direction index 1 / 3 / 2 / 0 to +0x7B; then move 159 when the opponent's attrs +0x30
//   has 0x1000 and the move record +0x1C lacks 0x2000.
// - Else (B): 45, 50 up, 65 right, 55 down, 60 left (the last held wins), index 0-4 to +0x7B; a move
//   record with +0x1C 0x80000 sets grapple_flags 0x800000 instead of restarting, else the move again (+2
//   with aux_timer 1).
// No Mercy: ground_grapple_start (0x80136D90). Not the same function: No Mercy's takes two records and
// picks a ground grapple from a table; this one takes ctx and is shaped like the lock-up branch of No
// Mercy's lockup_input (0x8012888C): the 0x46 finisher on grapple_flags 0x400000, A+B on slot_a, the d-pad
// pick by A / B and move 159 by the opponent's attrs.
void grapple_strikes_move_pick(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u32 flags = w->grapple_flags;
    u16 pressed2 = ctx->pressed2;
    if (flags & grapple_flags::FinisherCalled) {
        w->grapple_flags = flags | grapple_flags::ExchangeFinish;
        wrestler_start_move(ctx->self, ctx->slot, (flags & grapple_flags::FinisherTauntBoost) ? 0x47 : 0x46);
        return;
    }
    if ((flags & grapple_flags::FinisherMode) && (pressed2 & (btn::A | btn::B)) == (btn::A | btn::B)) {
        w->grapple_flags = flags | grapple_flags::ExchangeFinish;
        wrestler_start_move(ctx->self, ctx->slot_a, 72);
        return;
    }
    if (pressed2 & btn::A) {  // A
        ctx->self->grapple_flags |= grapple_flags::ExchangeFinish;
        u16 held = ctx->buttons;
        s32 move, dir;
        if (held & btn::DUp) {
            move = 35;
            dir = 1;
        } else if (held & btn::DDown) {
            move = 40;
            dir = 3;
        } else if (held & (btn::DLeft | btn::DRight)) {
            move = 30;
            dir = 2;
        } else {
            move = 25;
            dir = 0;
        }
        wrestler_start_move(ctx->self, ctx->slot, move);
        wf<u8>(ctx->self, 0x7B) = (u8)dir;
        if ((mem_u32(ctx->rec_a->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) && !(mem_u32(ctx->self->move + 0x1C) & 0x2000))
            wrestler_start_move(ctx->self, ctx->slot, 159);
        return;
    }
    u16 held = ctx->buttons;
    s32 move = 45, dir = 0;
    if (held & btn::DUp) {
        move = 50;
        dir = 1;
    }
    if (held & btn::DRight) {
        move = 65;
        dir = 2;
    }
    if (held & btn::DDown) {
        move = 55;
        dir = 3;
    }
    if (held & btn::DLeft) {
        move = 60;
        dir = 4;
    }
    wrestler_start_move(ctx->self, ctx->slot, move);
    wf<u8>(ctx->self, 0x7B) = (u8)dir;
    Wrestler *self = ctx->self;
    if (mem_u32(self->move + 0x1C) & 0x80000) {
        self->grapple_flags |= grapple_flags::ExchangeLastBlow;
        return;
    }
    if ((s16)self->aux_timer == 1)
        move += 2;
    wrestler_start_move(self, ctx->slot, move);
}

// N64 0x8010CCC0: the standing strike exchange defender's d-pad (state 0x5B; 0 nothing, 1 block, 2
// counter).
// - Only on the frame before the hit window opens (anim_frame == anim_player[8] - 1; the blow itself lands
//   at anim_player[9], state 0x5A step 5), when the
//   attacker's move record +0x1C bit 0x01 allows it, not for a ringside ally (role_flags 0x01), and the d-pad
//   matching the table 0x80152DF0 entry for the attacker's side (+0x7B): counts a block (+0x8A).
// - With blows left (attacker's aux_timer) and no grapple_flags 0x800000, and either no grapple_flags 0x01 or own
//   meter_flags 0x0C: the chance 0x80152E0C by the blocks (up to 5) counters with the attacker's move's
//   offset (move_anim_offset of move_num): 2.
// - Blows left or 0x800000: the block move (move_num + 1), 1.
// - The last blow: the counter of move_num - 2, 2.
s32 grapple_strikes_defender_block(WrestlerCtx *ctx) {
    Wrestler *attacker = ctx->rec_a;
    s32 hit_frame = attacker->anim_player[8];  // the hit window's first frame (u8)
    s32 frame = attacker->anim_frame;
    if (frame < hit_frame - 1)
        return 0;
    if (!(frame < hit_frame))
        return 0;
    if (!(mem_u32(attacker->move + 0x1C) & 1))
        return 0;
    Wrestler *self = ctx->self;
    if (self->role_flags & role_flags::RingsideAlly)
        return 0;
    if ((u32)(ctx->buttons & btn::DPad) != (u32)mem_u16(A_MOUNT_GUARD_DPAD + 2u * (u32)(s32)attacker->side_index))
        return 0;
    self->slide_frames = (s16)(self->slide_frames + 1);  // ? +0x8A: the blocks
    s32 move_id;
    bool counter = false;
    attacker = ctx->rec_a;
    if ((s16)attacker->aux_timer != 0) {  // blows left (lh)
        u32 flags = attacker->grapple_flags;
        if (!(flags & grapple_flags::ExchangeLastBlow) &&
            (!(flags & grapple_flags::FinisherMode) || (ctx->self->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)))) {
            s32 n = ctx->self->slide_frames;
            if (n >= 5)
                n = 5;
            if (chance_check(mem_s16(0x80152E0Cu + 2u * (u32)n)))
                counter = true;
        }
    }
    if (counter) {
        Wrestler *rec = ctx->rec_a;
        move_id = move_anim_offset(rec, ctx->self, rec->move_num);
    } else if ((s16)ctx->rec_a->aux_timer != 0 || (ctx->rec_a->grapple_flags & grapple_flags::ExchangeLastBlow)) {
        Wrestler *rec = ctx->rec_a;
        wrestler_start_move(ctx->self, rec->slot, (s32)rec->move_num + 1);  // the block
        return 1;
    } else {
        Wrestler *rec = ctx->rec_a;
        move_id = move_anim_offset(rec, ctx->self, (s32)rec->move_num - 2);
    }
    wrestler_start_move(ctx->self, ctx->rec_a->slot, move_id);  // the counter
    return 2;
}

// N64 0x8010CE50: the strike exchange defender's last chance to reverse the attacker's finishing
// move (state 0x5B steps 7 / 8).
// - Clears the low nibble of reversal_flags every frame.
// - Not for moves 0x46 / 0x48, only when the move record +0x1C bit 0x01 allows it, and not when only
//   the attacker is in finisher mode (meter_flags 0x04).
// - With trait WeightSuperHeavy: a chance_roll kind 10.
// - Else, not for a ringside ally (role_flags 0x01), the d-pad (left read as right) must match the table
//   0x80152DF0 entry for the attacker's side (+0x7B), then 50%.
// - On success reversal_flags 0x02 and the move at offset 0 of the attacker's, from ctx slot_a.
void grapple_strikes_defender_reverse(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal |
                         reversal_flags::ReversalTried);
    Wrestler *attacker = ctx->rec_a;
    s32 attacker_move = attacker->move_num;
    if (attacker_move == 0x46 || attacker_move == 0x48)
        return;
    if (!(mem_u32(attacker->move + 0x1C) & 1))
        return;
    if ((attacker->meter_flags & meter_flags::FinisherMode) && !(ctx->self->meter_flags & meter_flags::FinisherMode))
        return;
    Wrestler *self = ctx->self;
    s32 reversed;
    if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) {
        reversed = chance_roll(self, attacker, 10);
    } else {
        if (self->role_flags & role_flags::RingsideAlly)
            return;
        u16 buttons = ctx->buttons;
        u32 dpad = buttons & btn::DPad;
        if (buttons & btn::DLeft)  // d-pad left: taken as right
            dpad = (u32)(buttons & (btn::DUp | btn::DDown | btn::DRight)) | btn::DRight;
        if (dpad != (u32)mem_u16(A_MOUNT_GUARD_DPAD + 2u * (u32)(s32)attacker->side_index))
            return;
        reversed = chance_check(500);
    }
    if (!reversed)
        return;
    ctx->self->reversal_flags |= reversal_flags::MoveReversal;
    s32 move_id = move_anim_offset(ctx->rec_a, ctx->self, 0);
    wrestler_start_move(ctx->self, ctx->slot_a, move_id);
}

// N64 0x8010CF88: a wrestler's strike exchange count: its aux_timer (read signed) in state 90 (0x5A,
// the exchange attacker: the blows left), else -1.
s32 grapple_strikes_blows_left(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("slot out of range");  // the original does not check it
    if (g_wrestlers[slot].state != state::StrikeExchangeAttacker)
        return -1;
    return (s16)g_wrestlers[slot].aux_timer;
}

}  // namespace vpw2
