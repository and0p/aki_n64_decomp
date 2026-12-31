// vp_down.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_down.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x800F5C34: state 0x34, lying down.
// - Step 0: counts the knockdown, clears hits_taken / hop_overs / rebounds_left, sets the time down
//   (escape_time op 0; 15 after an end_flags 0x279 result without 0x02); misc_flags 0x200 turns into a
//   stay-down (misc_flags 0x100, +0x58 bit 0x02); resets the mash counter; and unless staying,
//   match_play_stopped, eliminated with the next entrant still to come (entrant_flags 0x01) or place_action_flags
//   0x400, with down_count_allowed a passed roll of kind 9 toggles misc_flags 0x100; turned on (+0x58 bit
//   0x01) the wrestler gets up at once (steps 4-6).
// - Step 1: place_action_flags 0x201, the lying animation of the end pose (46 / 47 by pose_flags 0x01 when not
//   lying), end_flags 0x02 after 0x01.
// - Step 2: the get-up at once (+0x58 bit 0x01) goes to step 4; else the long lying animation (8139 /
//   8140, mode 6), and under rule 0x400 with place_action_flags 0x20 the elimination (end_flags 0x10,
//   place_action_flags 0x01).
// - Step 3: bounds; with the match flag 0x40 end_flags 0x04 gets up at once; else the time counts down
//   (recover_tick) and it gets up (0x52) unless the stick is pushed or a dive at it is in the air
//   (wait_for_diver; the time is then held at 0), or rolls to the ring side (0x9B) after end_flags
//   0x01 with place_action_flags 0x08.
// - Steps 4-6 (the get-up at once, also from taunt_stir_check): lying_anim_settle, 7561 / 7562 (by
//   pose_flags 0x01), bounds and move_event 512.
// - Steps 7-8: 7463 (pose_flags 0x01), else 7461 / 7462 by the attacker's move record +0x1C bit 0x10;
//   bounds and move_event 129.
// No Mercy: state_31_down (0x800E7FC0).
// - The 15-frame time is set for end_flags 0x279 (No Mercy 0x79).
// - The misc_flags 0x100 roll is kind 9 (No Mercy 7) and has no misc_flags 0x800 test.
// - Step 3 has no wait while the opponent is in a taunt with +0x58 0x10.
// - The attacker's move record bit is read at +0x1C (No Mercy +0x20).
// - The flag words and animation ids are this game's.
void state_34_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        u16 downs = w->down_count;
        w->hits_taken = 0;
        w->hop_overs = 0;
        w->rebounds_left = -1;
        w->down_count = (s16)(downs + 1);
        w->escape = (s16)escape_time(w, ctx->rec_a, 0);  // No Mercy's escape_time: the time down
        if ((w->end_flags & (end_flags::Out | end_flags::Pinned | end_flags::OverTheTop | end_flags::Submitted |
                             end_flags::Tko | end_flags::OutOfPoints)) &&
            !(w->end_flags & end_flags::OutSettled))
            w->escape = 15;
        if (w->misc_flags & misc_flags::ForcedStayDown) {
            w->misc_flags = (w->misc_flags & (u16)~misc_flags::ForcedStayDown) | misc_flags::StayDown;
            w->scratch_flags |= 2;  // ? +0x58 used as flag bits: staying down
        }
        mash_count(w, 0, 0);
        if (!(w->scratch_flags & 2) && !match_play_stopped() && !(w->entrant_flags & entrant_flags::NextEntrantPending) &&
            !(w->place_action_flags & place_action_flags::Sitting) && down_count_allowed(w) && chance_roll(w, nullptr, 9)) {
            if (w->misc_flags & misc_flags::StayDown) {
                w->misc_flags &= (u16)~misc_flags::StayDown;
            } else {
                w->misc_flags |= misc_flags::StayDown;
                w->scratch_flags |= 1;
            }
        }
        w->state_step++;
        [[fallthrough]];
    }
    case 1:
        w->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
        if (!((u32)(w->end_pose - 20) < 28))
            w->end_pose = (w->pose_flags & pose_flags::FaceDown) ? 47 : 46;
        // the lying animation of the end pose (the get-up / crouch idles by pose)
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2 * (s32)(s8)w->end_pose), 1);
        if (w->end_flags & end_flags::Out)
            w->end_flags |= end_flags::OutSettled;
        w->state_step++;
        return;
    case 2:
        w->place_action_flags |= place_action_flags::Down;
        if (w->scratch_flags & 1) {
            w->state_step = 4;
            return;
        }
        if ((u32)(w->end_pose - 46) < 2)
            wrestler_set_anim(w, (s8)w->end_pose == 46 ? 8139 : 8140, 6);
        // elimination rule, on the floor (place_action_flags 0x20, No Mercy's location 0x04 here)
        if ((g_match_rules & match_rules::OverTheTop) && (w->place_action_flags & place_action_flags::OnFloor) &&
            !(w->end_flags & end_flags::Out)) {
            w->place_action_flags |= place_action_flags::Busy;
            w->end_flags |= end_flags::OverTheTop;
            return;
        }
        w->state_step++;
        return;
    case 3:
        w->place_action_flags |= place_action_flags::Down;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (mem_u8(0x80175791) & match_flags1::MatchOver) {  // No Mercy's g_match_flags[1] 0x40: the match is over
            if (w->end_flags & end_flags::WonFall)
                wrestler_set_state_now(w, state::GetUp);  // 0x52 get up
            if (w->end_flags & end_flags::Out)
                return;
            if (!recover_tick(w, ctx->pressed))
                return;
            if (ctx->stick_pushed) {
                w->escape = 0;
                return;
            }
            if (wait_for_diver(w)) {
                w->escape = 0;
                return;
            }
            wrestler_set_state_now(w, state::GetUp);  // 0x52 get up
            return;
        }
        if (w->scratch_flags & 2) {
            // staying down while the opponent keeps place_action_flags 0x800 (No Mercy's action_flags 0x20)
            if (!(ctx->rec_a->place_action_flags & place_action_flags::Running))
                w->scratch_flags &= 0xFFFD;
            return;
        }
        if (!recover_tick(w, ctx->pressed))
            return;
        if (ctx->stick_pushed && !(w->entrant_flags & entrant_flags::NextEntrantPending)) {
            w->escape = 0;
            return;
        }
        if (wait_for_diver(w)) {
            w->escape = 0;
            return;
        }
        // after a lost fall, in the ring (place_action_flags 0x08, No Mercy's location 0x01 here)
        if ((w->end_flags & end_flags::Out) && (w->place_action_flags & place_action_flags::InRing)) {
            wrestler_set_state_now(w, state::RollToRingSide);  // 0x9B roll to the ring side
            return;
        }
        wrestler_set_state_now(w, state::GetUp);  // 0x52 get up
        return;
    case 4:
        lying_anim_settle(w);  // No Mercy's lying_anim_settle
        w->state_step++;
        return;
    case 5:
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 7562 : 7561, 6);
        w->state_step++;
        return;
    case 6:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        move_event(ctx, 512);
        return;
    case 7: {
        s32 anim;
        if (w->pose_flags & pose_flags::FaceDown)
            anim = 7463;
        else
            anim = (mem_u32(ctx->rec_a->move + 0x1C) & 0x10) ? 7461 : 7462;
        wrestler_set_anim(w, anim, 6);
        w->state_step++;
        [[fallthrough]];
    }
    case 8:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        move_event(ctx, 129);
        return;
    default:
        return;
    }
}

// N64 0x800F60D8: state 0x35, dazed on its feet, walkable and timed-pressable: slides 4 and is kept
// in bounds every frame.
// - Step 0: place_action_flags 0x01; on the apron (place_action_flags 0x10) 7865 facing in (the 0x80153C20 facing by
//   ring_zone), else 7863.
// - Step 1: off the apron walk_step mode 1 and timed_press_check; the match flag 0x40 with end_flags
//   0x04, or the time down running out (recover_tick; the stick holds it at 0), ends it: 7866 on the
//   apron, else 7864.
// - Step 2: the timed press off the apron and the events.
// No Mercy: state_32_dazed (0x800E848C).
// - walk_step is called with mode 1 and ctx->opp_distance as its f32 fourth argument (No Mercy mode 4,
//   three arguments).
// - The facing table index is the signed ring_zone.
// - The flag words and animation ids are this game's.
void state_35_dazed(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 2);
    switch (w->state_step) {
    case 0:
        w->place_action_flags |= place_action_flags::Busy;
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
            wrestler_set_anim(w, 7865, 0);
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);  // the facing into the ring by zone
        } else {
            wrestler_set_anim(w, 7863, 1);
        }
        w->state_step++;
        return;
    case 1:
        if (!(w->place_action_flags & place_action_flags::OnApron)) {
            walk_step(ctx, ctx->buttons, 1, ctx->opp_distance);
            timed_press_check(w, ctx->buttons, ctx->pressed, 1);
        }
        if (!((mem_u8(0x80175791) & match_flags1::MatchOver) && (w->end_flags & end_flags::WonFall))) {  // No Mercy's g_match_flags[1] 0x40
            if (!recover_tick(w, ctx->pressed))
                return;
            if (ctx->stick_pushed) {
                w->escape = 0;
                return;
            }
        }
        if (w->place_action_flags & place_action_flags::OnApron)
            wrestler_set_anim(w, 7866, 0);
        else
            wrestler_set_anim(w, 7864, 3);
        w->state_step++;
        return;
    case 2:
        if (!(w->place_action_flags & place_action_flags::OnApron))
            timed_press_check(w, ctx->buttons, ctx->pressed, 1);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F71E4: state 0x6C, hit while lying: place_action_flags 0x201 every frame.
// - Step 0: the damage (apply_damage by rec_c) adds to the down-hit total (+0x80) and count (+0x7A);
//   lying_anim_settle.
// - Step 1: one sitting up (place_action_flags 0x400) hit by an attacker in 0x6A (the bare-handed ground attack)
//   with fewer than 5 hits so far rolls the chance of the total's band (0x80152408: s16 threshold, s16
//   chance) to stay sitting (+0x58 bit 0x01). Unless staying the total and count are cleared. The animation:
//   - with place_action_flags 0x400, staying 7617 / 7642 (pose_flags 0x01), else 7603 / 7628, +1 when the facing is
//     1025 or more off ctx's facing to the opponent;
//   - without, 8163 / 8164 (pose_flags 0x01).
//   Then pose_lying_set_flags.
// - Step 2: kept in bounds; at the animation's end down again (0x34 at step 1), the time down 15 less
//   and move_aftermath_check (one that stayed too: the scratch_flags 0x01 test here never holds, as
//   wrestler_set_state_now has just cleared it).
// No Mercy: state_63_hit_while_down (0x800E97B8).
// - The damage call passes (rec_c, rec_c, self).
// - The facing-away test uses ctx+0x38 (No Mercy the wrestler's facing_to_opponent).
// - One not sitting (place_action_flags 0x400 clear) has one animation pair, not a choice of three by last_damage.
// - At the end the escape time is always 15 less, before move_aftermath_check, whose result is not
//   used (No Mercy returns on it and with misc_flags 0x4000 sets escape_time anew instead).
void state_6C_hit_while_down(WrestlerCtx *ctx) {
    ctx->self->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 damage = apply_damage(ctx->rec_c, ctx->rec_c, w);  // No Mercy's apply_damage
        wf<u16>(w, 0x80) = (u16)((u16)w->down_damage + damage);  // No Mercy's down_damage
        w->down_hits = (u8)(w->down_hits + 1);     // No Mercy's down_hits
        lying_anim_settle(w);  // No Mercy's lying_anim_settle
        w->state_step++;
        return;
    }
    case 1: {
        if ((w->place_action_flags & place_action_flags::Sitting) && ctx->rec_a->state == state::BareHandedGroundAttack && (s8)w->down_hits < 5) {  // 0x6A ground attack
            s32 i = 0;
            while (mem_s16(0x80152408 + 4 * i) < (s16)(u16)w->down_damage)
                i++;
            if (chance_check(mem_s16(0x8015240A + 4 * i)))
                w->scratch_flags |= 1;  // +0x58 as flag bits: stays sitting
        }
        if (!(w->scratch_flags & 1)) {
            wf<u16>(w, 0x80) = 0;
            w->down_hits = 0;
        }
        s32 anim;
        if (w->place_action_flags & place_action_flags::Sitting) {
            if (w->scratch_flags & 1)
                anim = (w->pose_flags & pose_flags::FaceDown) ? 7642 : 7617;
            else
                anim = (w->pose_flags & pose_flags::FaceDown) ? 7628 : 7603;
            anim += abs_i(angle_diff(w->facing, ctx->facing_to_opponent)) >= 1025 ? 1 : 0;
        } else {
            anim = (w->pose_flags & pose_flags::FaceDown) ? 8164 : 8163;
        }
        wrestler_set_anim(w, anim, 6);
        pose_lying_set_flags(w);
        w->state_step++;
        return;
    }
    case 2:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::LyingDown);  // 0x34 lying down
        w->state_step = 1;
        if (w->scratch_flags & 1)
            return;
        w->escape = (s16)(w->escape - 15);
        move_aftermath_check(ctx->rec_c, ctx->rec_c, w, 1);
        return;
    default:
        return;
    }
}

// N64 0x800F863C: state 0x99, spinning a dazed opponent: bounds with it every frame.
// - Step 0: gives the opponent a facing to end on (ctx's facing to it, or that turned round when it is
//   within 1024 of the opponent's facing); the way round picks 7867 / 7868 (7868 when the turn is 0 or
//   more); the attacker's turn per frame is a sixth of the way to face it.
// - Then for 6 frames it turns, and the events.
// No Mercy: state_97_spin_dazed (0x800EAAE4). The facing to the opponent is read from ctx+0x38 (No
// Mercy the wrestler's facing_to_opponent); otherwise no difference found.
void state_99_spin_dazed(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        Wrestler *o = ctx->rec_a;
        s32 end_facing;
        if (abs_i(angle_diff(ctx->facing_to_opponent, o->facing)) < 1024)
            end_facing = angle_add(ctx->facing_to_opponent, 2048);
        else
            end_facing = ctx->facing_to_opponent;
        o->turn_step = end_facing;
        wrestler_set_anim(w, angle_diff(o->turn_step, o->facing) >= 0 ? 7868 : 7867, 3);
        w->turn_step = angle_diff(ctx->facing_to_opponent, w->facing) / 6;
        w->count_timer = 0;
        w->state_step++;
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7)
            w->facing = angle_add(w->facing, w->turn_step);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800F878C: state 0x9A, the dazed one spun: bounds with the spinner; it turns 1/20 of the way to
// the facing 0x99 set each frame, for 21 frames, so it ends one step past it; if it was shaking the
// daze off (7864) to its end, anim_pick 1. After the 21 frames dazed again (0x35) if it was in the
// dazed idle (7863), else standing.
// No Mercy: state_98_spun (0x800EAC40). No difference found.
void state_9A_spun(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->count_timer = 0;
        w->turn_step = angle_diff(w->turn_step, w->facing) / 20;
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->facing = angle_add(w->facing, w->turn_step);
        if (w->anim_id == 7864 && !(w->anim_frames_left > 0))
            wrestler_set_anim(w, anim_pick(ctx, 1, 0), 2);
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 21)
            return;
        wrestler_set_state_now(w, w->anim_id == 7863 ? state::Dazed : state::Standing);  // 0x35 dazed / standing
        return;
    default:
        return;
    }
}

// N64 0x800F964C: which side of a lying wrestler `angle` (the approacher's facing to it) comes from.
// - 0 from behind (within 512 of its facing).
// - 2 from in front (1537 or more off).
// - Else 3 / 1 by the sign.
// - The sides swap by two for a wrestler lying face down (pose_flags 0x01).
// No Mercy: cover_side_pick (0x800EBCA8). No difference found.
s32 cover_side_pick(const Wrestler *rec, s32 angle) {
    s32 diff = angle_diff(rec->facing, angle);
    s32 side;
    if (abs_i(diff) < 1537) {
        if (abs_i(diff) < 512)
            side = 0;
        else
            side = (((~diff) >> 31) & 3) | 1;
    } else {
        side = 2;
    }
    if (rec->pose_flags & pose_flags::FaceDown)
        side = (side + 2) & 3;
    return side;
}

// N64 0x800FB838: whether a downed wrestler's get-up roll (misc_flags 0x100, kind 9) may run: not under
// match type 0x400 and rule 0x400 for one with role_flags 0x08 on the floor (place_action_flags 0x20); with
// end_flags 0x41 only when 0x02 is set.
// No Mercy: down_count_allowed (0x800ED954). Same shape; the masks are this game's (match type 0x400
// where No Mercy has 0x4000, role_flags 0x08 where it has 0x10, place_action_flags 0x20 for location 0x04).
s32 down_count_allowed(const Wrestler *w) {
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop) &&
        (w->role_flags & role_flags::Legal) && (w->place_action_flags & place_action_flags::OnFloor))
        return 0;
    if (w->end_flags & (end_flags::Out | end_flags::Tko))
        return (w->end_flags & end_flags::OutSettled) != 0;
    return 1;
}

// N64 0x80121198: the receiver of the small paired moves (states 0x3E, 0x40, 0x44): the attacker's
// animation + 1, then its events (512).
// No Mercy: state_3B_pair_receiver (0x8010E660). No difference found.
void state_3E_pair_receiver(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, ctx->rec_a->anim_id + 1, 2);
        w->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 512);
    }
}

// N64 0x8012132C: state 0x42, the opponent's side of the corner hang flip.
// - Either the attacker's animation + 1 with its grapple_flags copied, then at the animation's last frame
//   hung upside down (0x37).
// - Or, with its own reversal_flags 0x06, the reversal (7311): the pair swap roles, it takes 0x41 at step 1
//   and the attacker 0x42 at step 2 (the events 512, then the time down, escape_time op 2, and
//   fall_chance 0).
// No Mercy: state_3F_corner_reversal (0x8010E7F4). Step 2's move_event bits are 512 (No Mercy 0x25D).
void state_42_corner_reversal(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        if (w->reversal_flags & (reversal_flags::MoveReversal | reversal_flags::LockupReversal)) {
            wrestler_set_anim(w, 7311, 3);
            wrestler_pair_set_state_move(ctx->self, state::LockupCornerHangFlipAttacker, ctx->rec_a, state::LockupCornerHangFlipDefender);  // 0x41 hang flip attacker / 0x42 this state
            ctx->self->state_step = 1;
            ctx->rec_a->state_step = 2;
        } else {
            wrestler_set_anim(w, ctx->rec_a->anim_id + 1, 3);
            ctx->self->grapple_flags = ctx->rec_a->grapple_flags;
            ctx->self->state_step++;
        }
        return;
    case 1:
        if (w->anim_frames_left == 1) {
            anim_end_apply(w);
            wrestler_set_state_now(ctx->self, state::HeldUpsideDown);  // 0x37 held upside down
        }
        return;
    case 2:
        if (move_event(ctx, 512)) {
            ctx->self->escape = (s16)escape_time(ctx->self, nullptr, 2);  // No Mercy's escape_time
            ctx->self->fall_chance = 0;
        }
        return;
    default:
        return;
    }
}

// N64 0x80121AA4: state 0x37, hung upside down in the corner.
// - Step 0: the escape time (escape_time op 7), fall_chance 0 and the mash count reset.
// - Step 1: placed by dir (x, z from 0x80153500, facing from 0x80153C40) with 7305.
// - Step 2: frame_flags 0x08 every frame until recover_tick (held at 0 while stick_pushed), or once the
//   match is over if it won the fall (0x80175791 0x40 with end_flags 0x04), then dropped off (7310,
//   mode 2).
// - Step 3: the events.
// No Mercy: state_34_held_upside_down (0x8010ED30). The placement table holds x and z only (8 bytes a
// side; pos.y is not written, No Mercy sets x, y, z from a 12-byte entry).
void state_37_held_upside_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        ctx->self->escape = (s16)escape_time(w, nullptr, 7);  // the escape time (No Mercy's escape_time)
        ctx->self->fall_chance = 0;
        mash_count(ctx->self, 0, 0);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        Wrestler *self = ctx->self;
        u32 spot = 0x80153500 + 8u * (u32)(s32)self->dir;  // the corner spot by side: x, z
        self->pos.x = mem_f32(spot);
        self->pos.z = mem_f32(spot + 4);
        self->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)self->dir);
        wrestler_set_anim(ctx->self, 7305, 0);
        ctx->self->fall_chance++;
        ctx->self->state_step++;
    }
        [[fallthrough]];
    case 2:
        ctx->self->frame_flags |= frame_flags::HeldUpsideDown;
        if ((mem_u8(0x80175791) & match_flags1::MatchOver) && (ctx->self->end_flags & end_flags::WonFall)) {  // the winner (No Mercy's g_match_flags[1])
            wrestler_set_anim(ctx->self, 7310, 2);
            ctx->self->state_step++;
        } else if (recover_tick(ctx->self, ctx->pressed)) {
            if (ctx->stick_pushed) {
                ctx->self->escape = 0;
            } else {
                wrestler_set_anim(ctx->self, 7310, 2);
                ctx->self->state_step++;
            }
        }
        return;
    case 3:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80125160: state 0x39, stepping to the side of a downed opponent to flip it (0x3A).
// - Step 0: place_action_flags 0x01, pose_flags 0x100, the walk (anim_pick 0).
// - Step 1: the side (cover_side_pick -> dir), the spot (x, z at 0x80153590 per side, 12 bytes, with
//   the facing offset at +8), mirrored with + 2048 when the opponent's pose_flags 0x01, and the walk plan.
// - Step 2: walks the curve and turns (113 a frame), crouching (7567, mode 2) when both are done.
// - Step 3: at the end, the side again and the flip 7765 + 2 x dir (7757 when the opponent's pose_flags
//   0x01), state_flags 0x01.
// - Step 4: bounds, events.
// No Mercy: state_36_flip_downed_opponent_attacker (0x80111AF0). The offset's y and the target's y are not written
// (No Mercy sets the offset y to 0 and the target y to the wrestler's pos.y before the plan).
void state_39_flip_downed_opponent_attacker(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        ctx->self->place_action_flags |= place_action_flags::Busy;
        ctx->self->pose_flags |= pose_flags::HeadLook;
        wrestler_set_anim(ctx->self, anim_pick(ctx, 0, 0), 3);
        break;
    case 1: {
        s16 side = (s16)cover_side_pick(ctx->rec_a, ctx->facing_to_opponent);
        ctx->self->dir = side;
        u32 entry = 0x80153590 + 12u * (u32)(s32)side;
        // ? offset.y and target.y are left unwritten by the original (stack garbage); point_at_offset
        // reads and writes x and z only, so only target.y could reach ground_approach_plan.
        Vec3 offset, target;
        offset.x = mem_f32(entry);
        offset.z = mem_f32(entry + 4);
        ctx->self->lockup_facing = angle_add(mem_s32(entry + 8), ctx->rec_a->facing);
        if (ctx->rec_a->pose_flags & pose_flags::FaceDown) {
            offset.x = -offset.x;
            offset.z = -offset.z;
            ctx->self->lockup_facing = angle_add(ctx->self->lockup_facing, 2048);
        }
        point_at_offset(&ctx->rec_a->pos, &offset, ctx->rec_a->facing, &target);
        ground_approach_plan(ctx, &target, 0);
        ctx->self->state_step++;
    }
        [[fallthrough]];
    case 2: {
        ctx->self->place_action_flags |= place_action_flags::Busy;
        ctx->self->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(ctx->self, ctx->rec_a, 2.0f, (Vec3 *)ctx->self->approach_pts, 2);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(ctx->self, ctx->self->lockup_facing, 113, 0);
        if (done != 2)
            return;
        wrestler_set_anim(ctx->self, 7567, 2);
        break;
    }
    case 3: {
        if (ctx->self->anim_frames_left > 0)
            return;
        ctx->self->dir = (s16)cover_side_pick(ctx->rec_a, ctx->facing_to_opponent);
        s32 anim_offset = 2 * (s32)ctx->self->dir;
        wrestler_set_anim(ctx->self,
                          (ctx->rec_a->pose_flags & pose_flags::FaceDown) ? anim_offset + 7757 : anim_offset + 7765, 0);
        ctx->self->state_flags |= 1;
        break;
    }
    case 4:
        state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
    ctx->self->state_step++;
}

// N64 0x80125404: state 0x3A, flipped over by 0x39.
// - Step 0: lying_anim_settle (No Mercy's lying_anim_settle).
// - Step 1: place_action_flags 0x201 every frame; on the attacker's state_flags 0x01 its animation + 1 (mode 6).
// - Step 2: place_action_flags 0x01, bounds, and 3 frames from the end lying again (0x34 step 1).
// No Mercy: state_37_flipped (0x80111DA8). No difference found beyond offsets and numbers.
void state_3A_flipped(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);  // No Mercy's lying_anim_settle
        ctx->self->state_step++;
        [[fallthrough]];
    case 1:
        ctx->self->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
        if (!(ctx->rec_a->state_flags & 1))
            return;
        wrestler_set_anim(ctx->self, ctx->rec_a->anim_id + 1, 6);
        ctx->self->state_step++;
        return;
    case 2:
        w->place_action_flags |= place_action_flags::Busy;
        state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
        if (!(ctx->self->anim_frames_left < 3))
            return;
        anim_end_apply(ctx->self);
        wrestler_set_state_now(ctx->self, state::LyingDown);  // 0x34 (No Mercy's LyingDown, 0x31)
        ctx->self->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x80126820: the cover from standing (paired with 0x46).
// - Step 0: the walk (anim_pick 0, with place_action_flags 0x01 and pose_flags 0x100), or 7572 under pose_flags 0x08.
// - Step 1: the side (cover_side_pick -> dir), the spot beside the opponent (x, z at 0x80153740 per
//   side, 8 bytes, mirrored for pose_flags 0x01) and the facing (0x80153C10 per side plus the opponent's
//   facing, + 2048 mirrored), and the walk plan.
// - Step 2: walks and turns (113); both done: 7567 (mode 2) unless pose_flags 0x08.
// - Step 3: at the end (at once under pose_flags 0x08) an opponent lying face down (pose_flags 0x01) is
//   first turned over (7757 + 2 x dir, its state_flags 0x01), else step 5.
// - Step 4: at the end wrestler_set_step -1.
// - Step 5: the opponent's state_flags 0x02, the cover 7655 + 10 x dir.
// - Step 6: bounds; on the last frame the opponent's state_flags 0x04.
// No Mercy: state_42_cover_from_standing (0x80112FE0).
// - Step 6 has no move_table_break call.
// - The offset's y and the target's y are not written (No Mercy sets 0 and the wrestler's pos.y).
void state_45_cover_from_standing(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (w->pose_flags & pose_flags::FromCrouch) {
            anim = 7572;
        } else {
            w->place_action_flags |= place_action_flags::Busy;
            w->pose_flags |= pose_flags::HeadLook;
            anim = anim_pick(ctx, 0, 0);
        }
        wrestler_set_anim(w, anim, 3);
        break;
    }
    case 1: {
        s16 side = (s16)cover_side_pick(o, ctx->facing_to_opponent);
        w->dir = side;
        // ? offset.y and target.y are left unwritten by the original (stack garbage); point_at_offset
        // reads and writes x and z only.
        Vec3 offset, target;
        offset.x = mem_f32(0x80153740 + 8u * (u32)(s32)side);
        offset.z = mem_f32(0x80153744 + 8u * (u32)(s32)w->dir);
        w->lockup_facing = angle_add(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), o->facing);
        if (o->pose_flags & pose_flags::FaceDown) {
            offset.x = -offset.x;
            offset.z = -offset.z;
            w->lockup_facing = angle_add(w->lockup_facing, 2048);
        }
        point_at_offset(&o->pos, &offset, o->facing, &target);
        ground_approach_plan(ctx, &target, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 2: {
        w->place_action_flags |= place_action_flags::Busy;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 4.0f, (Vec3 *)w->approach_pts, 0xFFFFE);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(w, w->lockup_facing, 113, 0);
        if (done != 2)
            return;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            wrestler_set_anim(w, 7567, 2);
        break;
    }
    case 3:
        if (w->anim_frames_left > 0 && !(w->pose_flags & pose_flags::FromCrouch))
            return;
        if (o->pose_flags & pose_flags::FaceDown) {
            wrestler_set_anim(w, 2 * (s32)w->dir + 7757, 0);
            o->state_flags |= 1;
            break;
        }
        wrestler_set_step(w, 5);
        return;
    case 4:
        if (w->anim_frames_left <= 0)
            wrestler_set_step(w, -1);
        return;
    case 5:
        o->state_flags |= 2;
        wrestler_set_anim(w, 10 * (s32)w->dir + 7655, 0);
        break;
    case 6:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        if (w->anim_frames_left == 1)
            o->state_flags |= 4;
        return;
    default:
        return;
    }
    w->state_step++;
}

// N64 0x80126B30: the lying wrestler being covered from standing (paired with 0x45); place_action_flags 0x201
// every frame.
// - Step 0: lying_anim_settle (No Mercy's lying_anim_settle).
// - Step 1: state_flags 0x02 (the cover starts) -> step 3; 0x01 (being turned over, it lies face down)
//   the attacker's animation + 1 (mode 6).
// - Step 2: at its end pose_lying_set_flags, anim_end_apply, wrestler_set_step -1.
// - Step 3: once the cover starts (0x02) the attacker's animation + 1 (mode 1 when it was turned over
//   first, 0x01, else 6).
// - Step 4: bounds; state_flags 0x04 pairs the attacker into 0x47 and itself into 0x48 (the pin).
// No Mercy: state_43_pin_start (0x80113308). Step 4 has no move_table_break call.
void state_46_pin_start(WrestlerCtx *ctx) {
    ctx->self->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
    switch (ctx->self->state_step) {
    case 0:
        lying_anim_settle(ctx->self);  // No Mercy's lying_anim_settle
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        Wrestler *w = ctx->self;
        u16 flags = w->state_flags;
        if (flags & 2) {
            wrestler_set_step(w, 3);
            return;
        }
        if (!(flags & 1))
            return;
        wrestler_set_anim(w, ctx->rec_a->anim_id + 1, 6);
        ctx->self->state_step++;
        return;
    }
    case 2: {
        Wrestler *w = ctx->self;
        if (w->anim_frames_left > 0)
            return;
        pose_lying_set_flags(w);
        anim_end_apply(ctx->self);
        wrestler_set_step(ctx->self, -1);
        return;
    }
    case 3: {
        Wrestler *w = ctx->self;
        u16 flags = w->state_flags;
        if (!(flags & 2))
            return;
        wrestler_set_anim(w, ctx->rec_a->anim_id + 1, (flags & 1) ? 1 : 6);
        ctx->self->state_step++;
        return;
    }
    case 4:
        keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
        if (ctx->self->state_flags & 4)
            wrestler_pair_set_state_move(ctx->rec_a, state::PinAttacker, ctx->self, state::PinDefender);  // No Mercy's wrestler_pair_set_state_move: 0x47 pin / 0x48 pinned
        return;
    default:
        return;
    }
}

// N64 0x80126C90: holding a pin (states 0x47 and 0x4D); bounds every frame.
// - Step 0: in 0x47 the animation + 2; else the pin move 292 plus the move's pin variant (0x800A1BA0,
//   548 bytes a slot, by move_num) with its style animation (mode 1).
// - Step 1: +0x72 bits 0x05 every frame. After the first frame (state_flags 0x80) a lost fall (the
//   defender's end_flags 0x01 without 0x02) ends the count (state_flags 8, the defender's cleared); R
//   or match_play_stopped (No Mercy's match_play_stopped) lets go (0x01, the defender 0x40). With an
//   outcome set (bits 0x1F), at once when let go, kicked out or broken up (0x13), else (counted, rope
//   break) when the animation ends, the end animation: + 6 broken up by a third wrestler (0x10), + 4
//   counted (0x08), + 2 otherwise (let go, kicked out, rope break), mode 6, state_flags 0x20.
// - Step 2: at the end unpaired into the end pose (broken up) or 0x33.
// - Step 3 (the diver; its dive ends in a pin): follows the defender's +0xD8 point; at the end the defender's
//   fall_move from 0x800906B0, facing turned for a move with record flag 0x100000 (+0x1C), the side
//   (dir 3 / 1) and 7697 / 7667 into step 1.
// No Mercy: state_44_pin_attacker (0x80113474).
// - The every-frame bits go to the byte +0x72 (5) where No Mercy sets action_flags 0x140.
// - Step 2 has no sound at the event-2 frame and no move_table_break.
// - Step 3 keeps the delta's y (No Mercy zeroes it) and has no move_table_break.
// - The record flag is at move +0x1C (No Mercy +0x20).
void state_47_pin_attacker(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        if (w->state == state::PinAttacker) {  // 0x47 (No Mercy's PinAttacker)
            wrestler_set_anim(w, w->anim_id + 2, 0);
        } else {
            s32 slot = (s8)w->move_slot;
            wrestler_start_move(w, slot,
                                mem_u8(A_MOVE_FOLLOWUP + 548u * (u32)slot + (u32)(s32)w->move_num) + 292);  // the move's pin variant
            wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 1);
        }
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        ctx->self->hold_flags |= (hold_flags::Holding | hold_flags::BreakUpTarget);  // ? the byte +0x72 (No Mercy's action_flags 0x140 here)
        Wrestler *self = ctx->self;
        if (self->state_flags & state_flags::PinStarted) {
            u16 defender_end = ctx->rec_a->end_flags;
            if ((defender_end & end_flags::Out) && !(defender_end & end_flags::OutSettled)) {
                self->state_flags = state_flags::Defeated;
                ctx->rec_a->state_flags = 0;
            }
            if (!(ctx->self->state_flags & state_flags::Outcome) && ((ctx->pressed & btn::R) || match_play_stopped())) {
                ctx->self->state_flags |= state_flags::LetGo;
                ctx->rec_a->state_flags |= state_flags::Released;
            }
        }
        ctx->self->state_flags |= state_flags::PinStarted;
        self = ctx->self;
        if (self->anim_frames_left > 0 && !(self->state_flags & (state_flags::LetGo | state_flags::Escaped | state_flags::BrokenUp)))
            return;
        u16 flags = self->state_flags;
        if (!(flags & state_flags::Outcome))
            return;
        self->state_flags = flags | state_flags::Ending;
        flags = ctx->self->state_flags;
        s32 anim_offset;
        if (flags & state_flags::BrokenUp)
            anim_offset = 6;
        else
            anim_offset = (flags & state_flags::Defeated) ? 4 : 2;
        s32 anim;
        if (ctx->self->state == state::PinAttacker)
            anim = anim_offset + ctx->self->anim_id;
        else
            anim = move_anim_id(ctx->self, anim_offset);
        wrestler_set_anim(ctx->self, anim, 6);
        ctx->self->state_step++;
        return;
    }
    case 2:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_unpair(ctx->self);
        if (ctx->self->state_flags & state_flags::BrokenUp)
            wrestler_settle_pose(ctx->self);
        else
            wrestler_set_state_now(ctx->self, state::SettleAfterAnimation);  // 0x33 settle (No Mercy's SettleAfterAnimation)
        return;
    case 3: {
        // ? +0xD8: a point of the record (No Mercy's joints[0] by its use here)
        Vec3 delta;
        vec_sub(&wf<Vec3>(w, 0xD8), &wf<Vec3>(ctx->rec_a, 0xD8), &delta);  // the defender's minus ours
        wrestler_translate(ctx->self, &delta);
        Wrestler *self = ctx->self;
        if (self->anim_frames_left > 0)
            return;
        ctx->rec_a->fall_move =
            (s16)mem_u16(A_MOVE_ANIMS + 1096u * (u32)(s32)(s8)self->move_slot + 2u * (u32)(s32)self->move_num);
        anim_end_apply(ctx->self);
        if (mem_u32(ctx->self->move + 0x1C) & 0x100000)
            ctx->self->facing = angle_add(ctx->self->facing, 2048);
        ctx->self->dir = (angle_diff(ctx->rec_a->facing, ctx->self->facing) >= 0) ? 3 : 1;
        s32 anim;
        // ? the original leaves the animation unset (a stale register) for a dir other than 1 / 3,
        // which cannot happen here.
        if (ctx->self->dir == 1)
            anim = 7667;
        else
            anim = 7697;
        wrestler_set_anim(ctx->self, anim, 1);
        wrestler_set_step(ctx->self, 1);
        return;
    }
    default:
        return;
    }
}

// N64 0x8012705C: being pinned (states 0x48 and 0x4E).
// - Step 0: +0x72 bits 0x06, the attacker's animation + 1 in 0x48 (fall_move -1 unless +0x58 bit
//   0x01) or its style animation 1, the 0x4E damage clock (0x8015DB80 by slot) cleared, escape 15. Under rule
//   0x20 for a legal pin (rule 0x100 or place_action_flags 0x08) when both have role_flags 0x08: +0x36 + 1, the
//   escape time (escape_time op 1), pose_flags 0x400, + 1000 under rule 0x08 on chance_roll 8, at least 15.
// - Step 1: mashing and the count down.
//   - Past it the kick-out (held at 0 while stick_pushed): the attacker's state_flags 0x02, generic move 19
//     and apply_damage(w, w, attacker).
//   - In 0x4E apply_damage(attacker, attacker, w) every 31 frames (61 under rule 0x80000).
//   - A rope (bounds) under rule 0x02 off the 0x20 / 0x40 places: the attacker's state_flags 0x04 and,
//     when both have role_flags 0x08 and not rule 0x10000, the HUD message.
//   - The attacker's 0x20 starts the end animation (+ 7 broken up, 0x10; + 5 counted; + 3 let go,
//     kicked out or a rope break; mode 6).
// - Step 2: at the end the end pose when out of the fall (end_flags 0x01) in 0x48; in 0x4E also on the
//   floor (place_action_flags 0x20), after a move with record flag 0x04 or let go (0x40); else 0x33 with pose_flags
//   0x10.
// - Step 3 (landed on by a dive that ends in a pin): 8163, the diver's hit, apply_damage(rec_c, rec_c, w).
// - Step 4: a quarter turn from the attacker's facing, then step 0 with +0x58 bit 0x01.
// No Mercy: state_45_pin_defender (0x80113860).
// - Escape is 15 unless the legal-pin test passes, and pin_count (+0x36), the escape time, the 1000
//   bonus (new: rule 0x08 and chance_roll) and the clamp are all inside that test (No Mercy computes
//   the escape time always, counts every pin, and sets only pose_flags 0x400 under the test).
// - The legal test is rule 0x100 or place_action_flags 0x08 (No Mercy rule 0x4000 or location 0x01) with
//   role_flags 0x08 (No Mercy 0x10).
// - The damage calls are one apply_damage each (No Mercy hit_move_copy + spirit_exchange /
//   apply_damage).
// - The hold damage interval is 61 frames under rule 0x80000 (No Mercy always 31).
// - The rope break tests place_action_flags 0x60 clear (No Mercy location 0x01), has no guest-referee
//   case (match type 0x80000: state_flags 0x100), and the HUD message also needs rule 0x10000 clear.
// - Step 2 has no move_table_break and no rule 0x80000 branch, its place test is place_action_flags 0x20 (No
//   Mercy location 0x3C4), its record flag at move +0x1C (No Mercy +0x20).
// - Step 3 has no x 1.25 for the diver's dive_flags 0x80.
void state_48_pin_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *attacker = ctx->rec_a;
    u32 bounds = state_bounds(w, attacker, nullptr, 0);
    switch (w->state_step) {
    case 0: {
        w->hold_flags |= (hold_flags::Held | hold_flags::BreakUpTarget);  // ? the byte +0x72 (No Mercy's action_flags 0x180 here)
        s32 anim;
        if (w->state == state::PinDefender) {  // 0x48 (No Mercy's PinDefender)
            anim = attacker->anim_id + 1;
            if (!(w->scratch_flags & 1))
                w->fall_move = -1;
        } else {
            anim = move_anim_id(attacker, 1);
        }
        wrestler_set_anim(w, anim, 1);
        mem_w32(0x8015DB80 + 4u * (u32)ctx->slot, 0);  // 0x4E's damage clock (No Mercy's A_PIN_HOLD_TICK)
        w->escape = 15;
        u32 rules = g_match_rules;
        if ((rules & match_rules::Pin) && ((rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing)) &&
            (w->role_flags & attacker->role_flags & role_flags::Legal)) {
            wf<u16>(w, 0x36) = (u16)((u16)w->pin_count + 1);  // No Mercy's pin_count
            w->escape = (s16)escape_time(w, attacker, 1);  // the escape time (No Mercy's escape_time)
            w->pose_flags |= pose_flags::PinCount;
            if ((g_match_rules & match_rules::Knockout) && chance_roll(w, nullptr, 8))
                w->escape = (s16)(w->escape + 1000);
            if (w->escape < 15)
                w->escape = 15;
        }
        mash_count(w, 0, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        w->hold_flags |= (hold_flags::Held | hold_flags::BreakUpTarget);
        s32 mash = mash_count(w, ctx->pressed, 1);
        if (mash != 0) {
            if (mash == 1)
                w->escape = (s16)(w->escape - 1);
            if (mash == 3)
                w->escape = (s16)(w->escape - 2);
            if (mash == 4)
                w->escape = (s16)(w->escape - 3);
        }
        w->escape = (s16)(w->escape - 1);
        if (w->escape < 0) {
            if (ctx->stick_pushed)
                w->escape = 0;
            if (w->escape < 0 && !(attacker->state_flags & state_flags::Outcome)) {
                attacker->state_flags |= state_flags::Escaped;
                wrestler_set_generic_move(w, 19);
                apply_damage(w, w, attacker);  // No Mercy: hit_move_copy(w, w) + spirit_exchange(attacker, w, w)
            }
        }
        if (w->state == state::PinFromMoveDefender) {  // 0x4E (No Mercy's PinFromMoveDefender)
            u32 clock = 0x8015DB80 + 4u * (u32)ctx->slot;
            mem_w32(clock, (u32)(mem_s32(clock) + 1));
            s32 limit = (g_match_rules & match_rules::SlowCount) ? 60 : 30;
            if (limit < mem_s32(clock)) {
                // No Mercy: hit_move_copy(attacker, w) + apply_damage(attacker, w)
                apply_damage(attacker, attacker, w);
                mem_w32(clock, 0);
            }
        }
        if (bounds && !(attacker->state_flags & state_flags::Outcome)) {
            u32 rules = g_match_rules;
            if ((rules & match_rules::RopeBreak) && !(w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace))) {  // the rope break
                attacker->state_flags |= state_flags::RopeBreak;
                if ((w->role_flags & attacker->role_flags & role_flags::Legal) && !(rules & match_rules::PointRule))
                    hud_rope_break_message();  // the HUD message (No Mercy's host_hud "submission_message")
            }
        }
        if (attacker->state_flags & state_flags::Outcome)
            w->pose_flags &= (u16)~pose_flags::PinCount;
        u16 flags = attacker->state_flags;
        if (!(flags & state_flags::Ending))
            return;
        s32 anim;
        if (w->state == state::PinDefender) {
            anim = attacker->anim_id + 1;
        } else {
            s32 anim_offset;
            if (flags & state_flags::BrokenUp)
                anim_offset = 7;
            else
                anim_offset = (flags & state_flags::Defeated) ? 5 : 3;
            anim = move_anim_id(attacker, anim_offset);
        }
        wrestler_set_anim(w, anim, 6);
        w->state_step++;
        return;
    }
    case 2:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state == state::PinDefender) {
            if (w->end_flags & end_flags::Out) {
                wrestler_settle_pose(w);
                return;
            }
        } else if ((w->place_action_flags & place_action_flags::OnFloor) || (mem_u32(attacker->move + 0x1C) & 4) ||
                   (w->state_flags & state_flags::Released) || (w->end_flags & end_flags::Out)) {
            wrestler_settle_pose(w);
            return;
        }
        w->pose_flags |= pose_flags::SettleGetUp;
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle (No Mercy's SettleAfterAnimation)
        return;
    case 3:
        w->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
        wrestler_set_anim(w, 8163, 1);
        apply_damage(ctx->rec_c, ctx->rec_c, w);  // No Mercy: hit_move_copy(rec_c, w) + apply_damage(rec_c, w)
        w->state_step++;
        return;
    case 4: {
        w->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
        s32 diff = angle_diff(w->facing, attacker->facing);  // No Mercy's angle_diff
        s32 target = angle_add(attacker->facing, diff < 0 ? -1024 : 1024);
        wrestler_turn_toward(w, target, 22, 0);
        if (w->anim_frames_left <= 0 && attacker->state_step != 3) {
            wrestler_set_step(w, 0);
            w->scratch_flags |= 1;
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80131840: state 0x79, knocked over the top rope.
// - Step 0, off the apron (place_action_flags 0x10; the place bits 0x78 become 0x20, facing the side's angle from
//   0x80153C20, on the apron line): 8169 with hit_flags 0x1000, else 8166 with 0x400, else 8167.
// - Step 0, from the ring, after the slide to the ropes (pair_scripted_place):
//   - 20% (chance_check 200) out: from the ring (place_action_flags 0x08), on arena kind 4 (0x800B5D14) at side 0
//     within 140 of the middle (|point_120.x|) to the 0x40 place (8243 / 8244 by hit_flags 0x800000),
//     else to the floor 0x20 (7530 / 7532); else (not 0x08) into the ring 0x08 (8245 / 8246).
//   - The other 80%: from the ring, on arena kind 4 at side 0 near the middle to 0x40 (8247 / 8248),
//     else onto the apron 0x10 (7533 / 7534); else into the ring 0x08 (8249 / 8250).
//   Mode 2.
// - Step 1, every frame:
//   - The apron falls (8166 / 8167 / 8169): on arena kind 4 at ring side 0 move (768, 8.0) and bounds
//     (4.0, 768), else from frame 22 slide (8.0, pose_flags 0x6000) and bounds (2.0).
//   - The falls 7530 / 7532-7534 / 8245 / 8246 / 8249 / 8250: the slide with bounds by dir (768 /
//     3072, place_action_flags 0x08 for that while).
//   - 8243 / 8244 / 8247 / 8248: the slide with bounds (4.0, 768).
// - Step 1, at the end: on the apron generic move 18, the damage, 0x33 and the escape time and mash
//   reset; else generic move 33 / 34 / 17 (8166 / 8167 / else) and the damage, then below 25 health, when
//   down_count_allowed, the get-up at once (7561, 7562 face down, step 2), else wrestler_settle_pose.
// - Step 2: the slide (8.0), bounds, and at the end of the events (0x200) the escape time and mash
//   count.
// No Mercy: state_70_over_ropes (0x8011E2F0).
// - No cage-escape branch (scratch_flags 0x01).
// - The apron fall picks by hit_flags only (No Mercy also by ring side 0 and pos.x within 140).
// - The over-the-ropes branch has four outcomes by the place (place_action_flags 0x08) and an arena-kind / side 0
//   / |point_120.x| < 140 test giving the 0x40 place, where No Mercy has two (floor / apron) by chance.
// - The from-behind pick is hit_flags 0x800000 (No Mercy 0x2000000).
// - Step 1 has an arena-kind branch for the apron falls (wrestler_move_step_b and bounds 4.0 / 768)
//   and a third fall group (bounds 4.0 / 768, no place bit).
// - The damage is one apply_damage(w, rec_a, w) (No Mercy hit_move_copy + apply_damage).
// - The floor generic moves are 33 / 34 / 17 (No Mercy 23 / 24 / 17).
// - The get-up test has no place test (No Mercy location 0x04).
// - On the apron the escape time is stored after the state change in the shared tail with the step-2
//   reset.
void state_79_over_ropes(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        u16 flags = w->place_action_flags;
        if (flags & place_action_flags::OnApron) {  // on the apron
            w->place_action_flags = flags & (u16)~place_action_flags::AnyPlace;
            ctx->self->place_action_flags |= place_action_flags::OnFloor;
            ctx->self->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)ctx->self->ring_zone);
            apron_line_pos(ctx->self, &ctx->self->pos);
            u32 hit = ctx->self->hit_flags;
            if (hit & hit_flags::OffApronByFloorStrike)
                anim = 8169;
            else
                anim = (hit & hit_flags::OffApron) ? 8166 : 8167;
        } else {
            pair_scripted_place(w, nullptr, 0);
            Wrestler *self;
            if (chance_check(200)) {
                self = ctx->self;
                u16 place_flags = self->place_action_flags;
                if (place_flags & place_action_flags::InRing) {
                    // ? 0x800B5D14: a byte the original tests for 4 (an arena kind, by its use with ring side 0)
                    if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && self->dir == ring_side::Far &&
                        (f64)absf(self->point_120.x) < 140.0) {
                        ctx->self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                        ctx->self->place_action_flags |= place_action_flags::RaisedPlace;
                        anim = (ctx->self->hit_flags & hit_flags::FromBehind) ? 8243 : 8244;
                    } else {
                        ctx->self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                        ctx->self->place_action_flags |= place_action_flags::OnFloor;
                        anim = (ctx->self->hit_flags & hit_flags::FromBehind) ? 7530 : 7532;
                    }
                } else {
                    self->place_action_flags = place_flags & (u16)~place_action_flags::AnyPlace;
                    ctx->self->place_action_flags |= place_action_flags::InRing;
                    anim = (ctx->self->hit_flags & hit_flags::FromBehind) ? 8245 : 8246;
                }
            } else {
                self = ctx->self;
                u16 place_flags = self->place_action_flags;
                if (place_flags & place_action_flags::InRing) {
                    if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && self->dir == ring_side::Far &&
                        (f64)absf(self->point_120.x) < 140.0) {
                        ctx->self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                        ctx->self->place_action_flags |= place_action_flags::RaisedPlace;
                        anim = (ctx->self->hit_flags & hit_flags::FromBehind) ? 8247 : 8248;
                    } else {
                        ctx->self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                        ctx->self->place_action_flags |= place_action_flags::OnApron;
                        anim = (ctx->self->hit_flags & hit_flags::FromBehind) ? 7533 : 7534;
                    }
                } else {
                    self->place_action_flags = place_flags & (u16)~place_action_flags::AnyPlace;
                    ctx->self->place_action_flags |= place_action_flags::InRing;
                    anim = (ctx->self->hit_flags & hit_flags::FromBehind) ? 8249 : 8250;
                }
            }
        }
        wrestler_set_anim(ctx->self, anim, 2);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        s32 anim = w->anim_id;
        if (anim == 8166 || anim == 8167 || anim == 8169) {  // the falls off the apron
            Wrestler *self = ctx->self;
            if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && self->ring_zone == ring_side::Far) {  // ? arena kind 4, ring side 0
                self->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
                wrestler_move_step_b(ctx->self, 768, 8.0f);
                keep_in_bounds_self(ctx->self, 4.0f, 768, 0xFFFFE);
            } else if (self->anim_frame >= 22) {
                self->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
                wrestler_slide(ctx->self, 8.0f);
                keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
            }
        } else if (anim == 7530 || (anim >= 7532 && anim < 7535) || anim == 8245 || anim == 8246 || anim == 8249 ||
                   anim == 8250) {
            pair_slide_step(ctx->self, nullptr);
            Wrestler *self = ctx->self;
            u16 mask = (self->dir & 1) ? 3072 : 768;
            self->place_action_flags |= place_action_flags::InRing;
            keep_in_bounds_self(ctx->self, 2.0f, mask, 0xFFFFE);
            ctx->self->place_action_flags &= (u16)~place_action_flags::InRing;
        } else if (anim == 8243 || anim == 8244 || anim == 8247 || anim == 8248) {  // to the 0x40 place
            pair_slide_step(ctx->self, nullptr);
            keep_in_bounds_self(ctx->self, 4.0f, 768, 0xFFFFE);
        }
        Wrestler *self = ctx->self;
        if (self->anim_frames_left > 0)
            return;
        anim_end_apply(self);
        self = ctx->self;
        if (self->place_action_flags & place_action_flags::OnApron) {  // landed on the apron
            wrestler_set_generic_move(self, 18);
            apply_damage(ctx->self, ctx->rec_a, ctx->self);  // No Mercy: hit_move_copy(w, w) + apply_damage(rec_a, w)
            wrestler_set_state_now(ctx->self, state::SettleAfterAnimation);  // 0x33 settle (No Mercy's SettleAfterAnimation)
            ctx->self->count_timer = (u16)escape_time(ctx->self, ctx->rec_a, 0);  // the escape time
            mash_count(ctx->self, 0, 0);
            return;
        }
        anim = self->anim_id;
        wrestler_set_generic_move(ctx->self, anim == 8166 ? 33 : (anim == 8167 ? 34 : 17));
        apply_damage(ctx->self, ctx->rec_a, ctx->self);
        if (wrestler_health_eff(ctx->self) < 25 && down_count_allowed(ctx->self)) {
            pose_lying_set_flags(ctx->self);
            Wrestler *fallen = ctx->self;
            wrestler_set_anim(fallen, (fallen->pose_flags & pose_flags::FaceDown) ? 7562 : 7561, 1);
            ctx->self->state_step++;
            return;
        }
        wrestler_settle_pose(ctx->self);
        return;
    }
    case 2:
        w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        wrestler_slide(ctx->self, 8.0f);
        keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
        if (move_event(ctx, 0x200)) {
            ctx->self->count_timer = (u16)escape_time(ctx->self, ctx->rec_a, 0);  // the escape time
            mash_count(ctx->self, 0, 0);
        }
        return;
    default:
        return;
    }
}

// N64 0x80136FDC: state 0x25, the get-up attack (move 217, its style animation, mode 3).
// No Mercy: state_25_getup_attack (0x80123A78).
// - No turning toward the opponent before the hit frame (No Mercy turns 22 then 11 a frame).
// - strike_hit_test takes (w, kind) here (No Mercy (w, obj, kind)).
// - strike_land takes the target's record, not its slot.
// - Step 1: the slot's bit cleared from 0x80174EF4, strike_hit_test kind 1, and strike_land
//   (flags 0x100) on a hit.
// - Steps 1 and 2: the slide (2.0), strike_keep_in_bounds (No Mercy's strike_keep_in_bounds) and the
//   events.
void state_25_getup_attack(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        wrestler_start_move(ctx->self, ctx->slot, 217);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 3);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        // the frame's slot bits (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 target_slot = strike_hit_test(ctx->self, 1);
        if (target_slot != -1) {
            ctx->self->state_step++;
            if ((u32)target_slot >= 4)
                VP_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            strike_land(ctx->self, &g_wrestlers[target_slot], 256);
        }
        break;
    }
    case 2:
        break;
    default:
        return;
    }
    wrestler_slide(ctx->self, 2.0f);
    strike_keep_in_bounds(ctx->self);  // No Mercy's strike_keep_in_bounds
    move_event(ctx, 0);
}

// N64 0x8013EC30: keep_in_bounds for a wrestler walking an approach curve: curve_pts are its three
// control points (moved with it).
// No Mercy: keep_in_bounds_pair_c (0x8012CA34). No difference found but the 32-bit result.
u32 keep_in_bounds_pair_c(Wrestler *w, Wrestler *other, f32 scale, Vec3 *curve_pts, u32 joints) {
    return keep_in_bounds(w, other, nullptr, scale, nullptr, curve_pts, nullptr, 0, joints, 1);
}

// N64 0x801437E0: the walk to a spot beside a lying opponent as a quadratic curve through the three
// control points approach_pts.
// No Mercy: ground_approach_plan (0x80132374).
// - The control points' y is never set (No Mercy copies the walker's height into each; only x and z
//   are read or written here).
// - The distance helper line_xz fills a 16-byte record {dx, dist, dz, angle} (No Mercy's
//   segment_distance 9 floats), and the offset vector passed to point_at_offset shares that record
//   (its y is the last distance, which point_at_offset does not read).
// - Planning (`advance` 0): with the opponent at O, the walker at W and the spot at T, the middle
//   point B lies at the mean of |OW| and |OT| from O along the angle half-way between them; A at |BW|
//   beyond W along B -> W, C at |BT| beyond T along B -> T. The step per frame (+0x2A0) is
//   1 / ((|BW| + |BT|) * the factor at 0x80154440 per 113 units of turn / 6); returns the frame count.
// - Advancing (`advance` 1): pos = (1-t)^2/2 A + ((1-t) t + 1/2) B + t^2/2 C with t at +0x29C, then
//   t steps; returns 1 once t has reached 1.
s32 ground_approach_plan(WrestlerCtx *ctx, const Vec3 *target, s32 advance) {
    struct SegOut { f32 dx, dist, dz; s32 angle; };  // line_xz's out record
    Wrestler *w = ctx->self;
    Vec4 *pts = w->approach_pts;  // the points are 16 bytes apart (+0x24C / +0x25C / +0x26C; No Mercy's are 12)
    f32 &curve_t = w->approach_t;   // the curve parameter t (No Mercy's approach_t, +0x2BC there)
    f32 &curve_step = w->approach_dt;  // its step per frame (No Mercy's approach_dt, +0x2C0 there)
    if (advance) {
        if (1.0 <= (f64)curve_t)
            curve_t = 1.0f;
        f64 t_double = (f64)curve_t;
        f32 weight_a = (f32)((1.0 - t_double) * (1.0 - t_double) * 0.5);
        t_double = (f64)curve_t;
        f32 weight_b = (f32)((1.0 - t_double) * t_double + 0.5);
        f32 weight_c = (f32)((f64)(curve_t * curve_t) * 0.5);
        w->pos.x = weight_a * pts[0].x + weight_b * pts[1].x + weight_c * pts[2].x;
        w->pos.z = weight_a * pts[0].z + weight_b * pts[1].z + weight_c * pts[2].z;
        if (1.0 <= (f64)curve_t)
            return 1;
        curve_t = curve_t + curve_step;
        return 0;
    }
    Wrestler *o = ctx->rec_a;
    SegOut seg;
    line_xz(&o->pos, &w->pos, &seg);  // O -> W
    f32 walker_dist = seg.dist;
    s32 walker_angle = seg.angle;
    line_xz(&o->pos, target, &seg);  // O -> T
    // The offset vector is the same stack record: x 0, y whatever the helper left there (unread), z set.
    Vec3 offset;
    offset.x = 0.0f;
    offset.y = seg.dist;
    offset.z = (f32)((f64)(walker_dist + seg.dist) * 0.5);
    s32 half_turn = angle_diff(walker_angle, seg.angle) / 2;  // angle_diff
    point_at_offset(&o->pos, &offset, angle_add(seg.angle, half_turn), (Vec3 *)&pts[1]);  // B
    line_xz((Vec3 *)&pts[1], &w->pos, &seg);  // B -> W
    f32 path_len = seg.dist;
    s32 back_angle = angle_add(seg.angle, 2048);
    offset.x = 0.0f;
    offset.y = seg.dist;
    offset.z = seg.dist;
    point_at_offset(&w->pos, &offset, seg.angle, (Vec3 *)&pts[0]);  // A
    line_xz((Vec3 *)&pts[1], target, &seg);  // B -> T
    path_len = path_len + seg.dist;
    s32 turn_index = abs_i(angle_diff(back_angle, seg.angle)) / 113;  // angle_diff
    offset.x = 0.0f;
    offset.y = seg.dist;
    offset.z = seg.dist;
    point_at_offset(target, &offset, seg.angle, (Vec3 *)&pts[2]);  // C
    // the speed factor by how far the walker must turn (No Mercy's T_APPROACH_SPEED; [0] = 0.95)
    f32 walk_frames = (f32)((f64)(path_len * mem_f32(0x80154440 + 4u * (u32)turn_index)) * (1.0 / 6.0));
    f64 walk_frames_double = (f64)walk_frames;
    curve_step = (f32)(1.0 / walk_frames_double);
    s32 frames = (s32)(walk_frames_double + 1.0);
    curve_t = 0.0f;
    return (s16)frames;
}

// N64 0x80144020: the mash counter (per slot: presses 0x8016BE80, raw presses 0x8016BE90, the
// cooldown 0x8016BEA0).
// No Mercy: mash_count (0x80132C30). In the pin with a referee count other than 0, 1 or 2 the
// threshold is not set: the original compares with whatever its caller left in register a3 (No
// Mercy uses 4); that path stops here.
// - op 0 resets.
// - op 1 counts a press of A / B / L / R once the cooldown is 2 or more (presses at least 3 frames
//   apart: the two frames after a counted one are ignored), toward a threshold by state: 8 in 0x4A;
//   in the pins 0x48 / 0x4E by the referee's count: 2 at 0, 1 at 1, and at 2 every press (threshold
//   0, or -1 once the count's clock is 16 or more). Returns 2 below it, else 1 (3 at threshold 0, 4
//   at -1) with the count reset.
// - op 2 counts raw presses (returns 2 on one).
// - op 3 returns them.
s32 mash_count(Wrestler *w, u16 pressed, s32 op) {
    s32 slot = w->slot;
    if (op == 1) {
        s32 cooldown = mem_s32(0x8016BEA0 + 4 * slot);
        if (cooldown < 2) {
            mem_w32(0x8016BEA0 + 4 * slot, (u32)(cooldown + 1));
            return 0;
        }
        if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
            return 0;
        mem_w32(0x8016BEA0 + 4 * slot, 0);
        mem_w32(0x8016BE80 + 4 * slot, (u32)(mem_s32(0x8016BE80 + 4 * slot) + 1));
        s32 threshold;
        s32 state_id = w->state;
        if (state_id == state::GroundGrappleDefender) {  // 0x4A ground grappled (No Mercy's GroundGrappleDefender)
            threshold = 8;
        } else if (state_id == state::PinDefender || state_id == state::PinFromMoveDefender) {  // 0x48 / 0x4E (No Mercy's PinDefender / PinFromMoveDefender)
            // the referee's pin count per slot (12 bytes a slot at 0x80175A78: +4 the count, +8 its clock)
            s32 pin_count = mem_s32(0x80175A7C + 12 * slot);
            if (pin_count == 1) {
                threshold = 1;
            } else if (pin_count == 0) {
                threshold = 2;
            } else if (pin_count == 2) {
                threshold = -(mem_s32(0x80175A80 + 12 * slot) >= 16);
            } else {
                // ? the original leaves the threshold in a3 unset here: it is the caller's register.
                VP_UNDECOMPILED("pin count outside 0-2: the threshold is the caller's a3 register");
            }
        } else {
            threshold = 4;
        }
        if (mem_s32(0x8016BE80 + 4 * slot) < threshold)
            return 2;
        mem_w32(0x8016BE80 + 4 * slot, 0);
        if (threshold == 0)
            return 3;
        if (threshold == -1)
            return 4;
        return 1;
    }
    if (op < 2) {
        if (op == 0) {
            mem_w32(0x8016BE80 + 4 * slot, 0);
            mem_w32(0x8016BE90 + 4 * slot, 0);
            mem_w32(0x8016BEA0 + 4 * slot, 2);
        }
        return 0;
    }
    if (op == 2) {
        if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
            return 0;
        mem_w32(0x8016BE90 + 4 * slot, (u32)(mem_s32(0x8016BE90 + 4 * slot) + 1));
        return 2;
    }
    if (op == 3)
        return mem_s32(0x8016BE90 + 4 * slot);
    return 0;
}

// N64 0x80144214: the time down (escape) counts down one, and one more when the mash counter reaches
// its threshold (every 4 counted presses, 8 in 0x4A). Returns 1 once it is below 0.
// No Mercy: recover_tick (0x80132E24). No difference found.
s32 recover_tick(Wrestler *w, u16 pressed) {
    w->escape = (s16)(w->escape - 1);
    if (mash_count(w, pressed, 1) == 1)
        w->escape = (s16)(w->escape - 1);
    return w->escape < 0 ? 1 : 0;
}

// N64 0x8014426C: recover_tick for one held down: 3 times in 4 the time down gets its frame back.
// Returns 1 once it is out, unless the stay-down input (`stay`) holds it at 0.
// No Mercy: recover_tick_ground (0x80132E7C). No difference found (recover_tick's body is inlined
// here rather than called; same effect).
s32 recover_tick_ground(Wrestler *w, u16 pressed, s32 stay) {
    w->escape = (s16)(w->escape - 1);
    if (mash_count(w, pressed, 1) == 1)
        w->escape = (s16)(w->escape - 1);
    if (chance_check(750))
        w->escape = (s16)(w->escape + 1);
    if (w->escape > 0)
        return 0;
    if (stay) {
        w->escape = 0;
        return 0;
    }
    return 1;
}

// N64 0x80145110: state 0x3B, picking a downed opponent up (paired with 0x3C; place_action_flags 0x01, pose_flags
// 0x100).
// No Mercy: state_38_pickup_attacker (0x80133CC0).
// - The side test reads the context's angle to the opponent (ctx +0x38) where No Mercy reads the
//   record's facing_to_opponent.
// - The target's y is not set (No Mercy copies the walker's height; ground_approach_plan here reads
//   only x and z).
// - Step 0: anim_pick's walk over.
// - Step 1, the plan: to the side of it the wrestler already is on (80 out; 9 along, 0 for one
//   sitting (place_action_flags 0x400) not face down, -9 for one face down (pose_flags 0x01) not sitting), facing a
//   quarter turn in from it; pickup_anims the row (0x801544B0, 10 bytes a row; 0x801544D8, 6 bytes,
//   for one sitting; row = side + 2 when face down).
// - Step 2: walks there (ground_approach_plan, turning 56 a frame) and starts the first animation
//   (state_flags 0x01 tells 0x3C; one sitting skips to step 4, state_flags 0x08).
// - Step 3, at its end: with R still held goes on; otherwise step 7 (state_flags 0x04) with the
//   row's let-go animation.
// - Step 4, at its end: the row's finish, or with state_flags 0x02 the one after it (and face down,
//   state_flags 0x10).
// - Step 5, at its end: state_flags 0x10 plays 7006 then waits in step 6; state_flags 0x02 settles
//   (wrestler_settle_pose); else 0x33 (settle). Both unpair.
// - Step 6: the opponent's style 1.
// - Step 7: the events.
void state_3B_pickup_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch ((u32)(s32)w->state_step) {
    case 0:
        w->place_action_flags |= place_action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 3);
        w->state_step++;
        return;
    case 1: {
        Vec3 offset, target;
        s32 turn, row;
        if (angle_diff(o->facing, ctx->facing_to_opponent) < 0) {  // angle_diff
            offset.x = -80.0f;
            turn = 1024;
            row = 0;
        } else {
            offset.x = 80.0f;
            turn = -1024;
            row = 1;
        }
        offset.y = 0.0f;  // not set by the original (point_at_offset reads only x and z)
        if (o->pose_flags & pose_flags::FaceDown) {  // lying face down
            row += 2;
            offset.z = (o->place_action_flags & place_action_flags::Sitting) ? 9.0f : -9.0f;
        } else {
            offset.z = (o->place_action_flags & place_action_flags::Sitting) ? 0.0f : 9.0f;
        }
        target.y = 0.0f;  // not set by the original (unread)
        point_at_offset(&o->point_120, &offset, o->facing, &target);
        ground_approach_plan(ctx, &target, 0);
        w->lockup_facing = angle_add(o->facing, turn);
        w->pickup_anims = (o->place_action_flags & place_action_flags::Sitting) ? 0x801544D8u + 6u * (u32)row : 0x801544B0u + 10u * (u32)row;
        w->state_step++;
    }
        [[fallthrough]];
    case 2: {
        w->place_action_flags |= place_action_flags::Busy;
        w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 2.0f, (Vec3 *)ctx->self->approach_pts, 2);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(w, w->lockup_facing, 56, 0);
        if (done != 2)
            return;
        if (o->place_action_flags & place_action_flags::Sitting) {  // sitting
            w->state_step = 4;
            w->state_flags |= 8;
        } else {
            w->state_step++;
        }
        u32 anim_entry = w->pickup_anims;
        w->pickup_anims = anim_entry + 2;
        wrestler_set_anim(w, mem_s16(anim_entry), 2);
        w->state_flags |= 1;
        return;
    }
    case 3: {
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        if (ctx->buttons & btn::R) {  // R still held
            w->state_step++;
        } else {
            w->state_step = 7;
            w->pickup_anims += 6;
            w->state_flags |= 4;
        }
        u32 anim_entry = w->pickup_anims;
        w->pickup_anims = anim_entry + 2;
        wrestler_set_anim(w, mem_s16(anim_entry), 0);
        return;
    }
    case 4: {
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        if (w->state_flags & 2) {
            if (o->pose_flags & pose_flags::FaceDown)
                w->state_flags |= 0x10;
            w->pickup_anims += 2;
        }
        u32 anim_entry = w->pickup_anims;
        w->pickup_anims = anim_entry + 2;
        wrestler_set_anim(w, mem_s16(anim_entry), 0);
        w->state_step++;
        return;
    }
    case 5:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_flags & 0x10) {
            wrestler_set_anim(w, 7006, 1);
            w->state_step++;
            return;
        }
        if (w->state_flags & 2)
            wrestler_settle_pose(w);
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle (No Mercy's SettleAfterAnimation)
        wrestler_unpair(w);
        return;
    case 6:
        wrestler_set_anim(w, move_anim_id(o, 1), 1);
        return;
    case 7:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80145558: state 0x3C, being picked up.
// No Mercy: state_39_pickup_defender (0x80134114).
// - No finisher-mode test before the reversal roll (No Mercy skips it when only the attacker has
//   meter_flags 0x04).
// - The roll is chance_roll kind 13 (No Mercy 11).
// - Step 0: lying_anim_settle.
// - Step 1 (place_action_flags 0x01): waits for 0x3B's state_flags 0x01, then plays the animation one on from
//   the attacker's. Unless role_flags 0x01, with health below 129, chance_roll kind 13 is the reversal
//   (state_flags 0x02 on the attacker). One sitting (the attacker's 0x08) goes to step 3.
// - Step 2, at its end: the attacker's next + 1 (step 6 on its let-go, 0x04).
// - Step 3, at its end: the same; on the attacker's 0x10 the move 0x54 (750 in 1000) or else 0x55.
// - Step 4, at its end: on 0x10 plays 7007 and takes the attacker's facing; reversed 0x33 (settle);
//   else settles.
// - Step 5: own style 0, the pair goes to 0x68 / 0x69 (grapple_flags 0x880, 0x884 for move 85).
// - Step 6, at its end: back to lying (0x34 step 1).
void state_3C_pickup_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch ((u32)(s32)w->state_step) {
    case 0:
        lying_anim_settle(w);  // No Mercy's lying_anim_settle
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->place_action_flags |= place_action_flags::Busy;
        if (!(o->state_flags & 1))
            return;
        wrestler_set_anim(w, o->anim_id + 1, 6);
        if (!(w->role_flags & role_flags::RingsideAlly) && wrestler_health_eff(w) < 129 && chance_roll(w, nullptr, 13))
            o->state_flags |= 2;  // reversed
        w->state_step = (o->state_flags & 8) ? 3 : w->state_step + 1;
        return;
    case 2:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        w->state_step = (o->state_flags & 4) ? 6 : w->state_step + 1;
        return;
    case 3:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        if (o->state_flags & 0x10)
            wrestler_start_move(w, ctx->slot, chance_check(750) ? 0x54 : 0x55);
        w->state_step++;
        return;
    case 4:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (o->state_flags & 0x10) {
            wrestler_set_anim(w, 7007, 1);
            w->facing = o->facing;
            w->state_step++;
            return;
        }
        if (o->state_flags & 2)
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle (No Mercy's SettleAfterAnimation)
        else
            wrestler_settle_pose(w);
        return;
    case 5:
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        // 0x68 / 0x69 (No Mercy's CarryMoveAttacker / CarryMoveDefender); No Mercy's wrestler_pair_set_state_move
        wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);
        w->grapple_flags = (grapple_flags::Rear | grapple_flags::Lockup);
        if (w->move_num == 85)
            w->grapple_flags = (grapple_flags::Strong | grapple_flags::Rear | grapple_flags::Lockup);
        o->grapple_flags = w->grapple_flags;
        return;
    case 6:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::LyingDown);  // 0x34 lying (No Mercy's LyingDown)
        w->state_step = 1;
        return;
    default:
        return;
    }
}

// N64 0x80146CB0: state 0x49, a ground grapple on a downed opponent (0x4A). With pose_flags 0x08
// (FromCrouch: straight from the get-up crouch, 0x51) it is crouched already.
// No Mercy: state_46_ground_grapple_approach (0x80136240).
// - Step 1: the leg-side distance is always 150 (No Mercy 110 / 140 for a sitting opponent unless
//   ground_side 0x20), the sitting test is place_action_flags 0x400, its centre comes from lying_body_axis (a
//   32-byte record, centre at +16), the angle is line_xz's, and the target's y is not set.
// - Step 2 turns toward the context's angle to the opponent (ctx +0x38).
// - Step 3 takes the drag on C-left alone (No Mercy also needs location 0x05), and keeps line_xz's
//   record {dx, dist, dz, angle} as is (No Mercy 0, 0, dist, angle in 24 bytes at 0x80159460).
// - Step 5 has no move_table_break.
// - Step 7 writes the attacker's pos x / z directly with point_at_offset (offset 0, -, record dist)
//   where No Mercy translates the wrestler to the point; the d-pad direction table is 0x80153C6C.
// - Step 0: the walk's animation (7572 with pose_flags 0x08).
// - Step 1, the place: ground_side 0x01 if at its head side, 0x02 if it lies face down; 80 or 130 out
//   at the head, 150 at the legs. The head is behind its facing face up and ahead of it face down.
// - Step 2: walks there and crouches (7567) unless pose_flags 0x08.
// - Step 3 (ground_side 0x20: a drag): C-left held takes the hold (step 6; the xz offset, distance
//   and angle to keep in the 16-byte record per slot at 0x8016BEC0); else 0x39 / 0x3A at step 3 / 1
//   (flipping it over). Otherwise the next step at once (set_step -1), the move.
// - Step 4: ground_grapple_start: the answer (state_flags 0x02) or the move (0x01).
// - Step 5: follows, events 9344.
// - Step 6, the lift: 7725 (ground_side 0x01) or 7733, + 16 face down (0x02); then + 2.
// - Step 7, the drag: the pair turns by the d-pad, 14 a frame, and the attacker is put at the kept
//   distance and angle from the opponent; releasing C-left, or it escaping (0x10), ends it
//   (state_flags 0x20) with animation + 4.
// - Step 8: the events.
void state_49_ground_grapple_approach(WrestlerCtx *ctx) {
    struct SegOut { f32 dx, dist, dz; s32 angle; };  // line_xz's out record
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 drag_rec = 0x8016BEC0 + 16u * (u32)ctx->slot;  // the drag's kept offset, per slot: {dx, dist, dz, angle}
    switch ((u32)(s32)w->state_step) {
    case 0: {
        s32 anim = 7572;
        if (!(w->pose_flags & pose_flags::FromCrouch)) {
            w->place_action_flags |= place_action_flags::Busy;
            w->pose_flags |= pose_flags::HeadLook;
            anim = anim_pick(ctx, 0, 0);
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step++;
        return;
    }
    case 1: {
        if (o->pose_flags & pose_flags::FaceDown)  // face down
            w->ground_side |= ground_side::FaceDown;
        Vec3 center;
        if (o->place_action_flags & place_action_flags::Sitting) {  // sitting
            Body body;  // lying_body_axis's 32-byte record (No Mercy's Body; the centre is at +16 here)
            lying_body_axis(o, &body, 0);
            // ? the original copies 16 bytes (+16..+31); the fourth word is never read.
            center.x = body.center.x;
            center.y = body.center.y;
            center.z = body.center.z;
        } else {
            // ? the original copies 16 bytes from +0xC8 (point_120 and the word at +0xD4); the fourth is never read.
            center = o->point_120;
        }
        SegOut seg;
        line_xz(&w->point_120, &center, &seg);
        s32 facing_gap = abs_i(angle_diff(o->facing, seg.angle));  // angle_diff
        if ((o->pose_flags & pose_flags::FaceDown) ? !(facing_gap < 1025) : facing_gap < 1024)
            w->ground_side |= ground_side::AtHead;  // at its head side
        Vec3 offset;
        offset.x = 0.0f;
        offset.y = 0.0f;  // not set by the original (point_at_offset reads only x and z)
        u8 side_bits = w->ground_side;
        if (side_bits & ground_side::AtHead) {
            if ((side_bits & ground_side::Reposition) || !(o->place_action_flags & place_action_flags::Sitting) || (o->pose_flags & pose_flags::FaceDown))
                offset.z = -130.0f;
            else
                offset.z = -80.0f;
        } else {
            offset.z = 150.0f;
        }
        if (o->pose_flags & pose_flags::FaceDown)
            offset.z = -offset.z;
        Vec3 target;
        target.y = 0.0f;  // not set by the original (unread)
        point_at_offset(&o->pos, &offset, o->facing, &target);
        ground_approach_plan(ctx, &target, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 2: {
        w->place_action_flags |= place_action_flags::Busy;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            w->pose_flags |= pose_flags::HeadLook;
        keep_in_bounds_pair_c(w, o, 4.0f, (Vec3 *)ctx->self->approach_pts, 0xFFFFE);
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(w, ctx->facing_to_opponent, 341, 512);
        if (done != 2)
            return;
        if (!(w->pose_flags & pose_flags::FromCrouch))
            wrestler_set_anim(w, 7567, 2);
        w->state_step++;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0 && !(w->pose_flags & pose_flags::FromCrouch))
            return;
        if (!(w->ground_side & ground_side::Reposition)) {
            wrestler_set_step(w, -1);
            return;
        }
        if (ctx->buttons & btn::CLeft) {  // C-left: take the drag
            // The original passes the per-slot record itself as line_xz's out.
            SegOut seg;
            line_xz(&o->pos, &w->pos, &seg);
            mem_wf32(drag_rec, seg.dx);
            mem_wf32(drag_rec + 4, seg.dist);
            mem_wf32(drag_rec + 8, seg.dz);
            mem_w32(drag_rec + 12, (u32)seg.angle);
            wrestler_set_step(w, 6);
            return;
        }
        // 0x39 / 0x3A (No Mercy's FlipDownedOpponentAttacker / Defender); No Mercy's wrestler_pair_set_state_now
        wrestler_pair_set_state_now(w, state::FlipDownedOpponentAttacker, o, state::FlipDownedOpponentDefender);
        w->state_step = 3;
        o->state_step = 1;
        return;
    case 4:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (ground_grapple_start(w, o)) {  // No Mercy's ground_grapple_start
            w->state_flags |= 2;
            wrestler_set_anim(w, move_anim_id(o, 1), 2);
            return;
        }
        w->state_flags |= 1;
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        w->state_step++;
        return;
    case 5:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 9344);
        return;
    case 6: {
        w->state_flags |= 4;
        s32 anim = (w->ground_side & ground_side::AtHead) ? 7725 : 7733;
        if (w->ground_side & ground_side::FaceDown)
            anim += 16;
        wrestler_set_anim(w, anim, 0);
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, w->anim_id + 2, 0);
        w->state_step++;
        return;
    }
    case 7:
        if (!(o->state_flags & 0x10)) {
            s32 moved = 0;
            s32 dpad_dir = dpad_dir8(ctx->buttons);
            if (dpad_dir) {
                s32 turn_diff = angle_diff(w->facing, mem_s32(A_DPAD_ANGLES + 4 * dpad_dir));  // angle_diff to the d-pad's direction
                if (abs_i(turn_diff) < 1536) {
                    s32 turn = turn_diff >= 0 ? 14 : -14;
                    w->facing = angle_add(w->facing, turn);
                    o->facing = angle_add(o->facing, turn);
                    mem_w32(drag_rec + 12, (u32)angle_add(mem_s32(drag_rec + 12), turn));
                    moved = 1;
                }
            }
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;  // not set by the original (point_at_offset reads only x and z)
            offset.z = mem_f32(drag_rec + 4);  // the kept distance
            point_at_offset(&o->pos, &offset, mem_s32(drag_rec + 12), &w->pos);
            if (moved) {
                Vec3 step;
                vec_from_angle(w->facing, 2.0f, &step);
                wrestler_translate(w, &step);
                wrestler_translate(o, &step);
            }
        }
        if (!(w->anim_frames_left > 0)) {
            if (!(ctx->buttons & btn::CLeft))  // C-left let go
                o->state_flags |= 8;
            if (o->state_flags & 0x18) {
                w->state_flags |= 0x20;
                wrestler_set_anim(w, w->anim_id + 4, 1);
                w->state_step++;
            } else {
                wrestler_restart_anim(w, w->anim_id, 1);  // No Mercy's wrestler_restart_anim
            }
        }
        w->wall_dirs = keep_in_bounds_pair(w, o, nullptr, 1.0f, 0xFFFFE);
        return;
    case 8:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80147414: state 0x4A, taken in a ground grapple (place_action_flags 0x201).
// No Mercy: state_47_ground_grappled (0x80136AA8).
// - Step 2 has no move_table_break.
// - stats_count is called with the wrestler and the kind only (No Mercy also passes the opponent).
// - Step 0: lying_anim_settle.
// - Step 1: the one try (ground_grapple_defend), then by the attacker's state_flags: 0x01 its
//   animation, step 2; 0x02 reversed, the pair goes the other way (0x49 / 0x4A, step 5 / 2, stats
//   kind 1); 0x04 the drag, step 3, its animation + 1.
// - Step 2: follows, events 6656.
// - Step 3, at its end: the attacker's animation + 1.
// - Step 4, being dragged: recover_tick_ground gets it free (state_flags 0x10).
// - Step 5, at the end: state_flags 0x08 lying (0x34 step 1), else pose_flags 0x10 and 0x33.
void state_4A_ground_grappled(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->place_action_flags |= (place_action_flags::Busy | place_action_flags::Down);
    switch ((u32)(s32)w->state_step) {
    case 0:
        lying_anim_settle(w);  // No Mercy's lying_anim_settle
        w->state_step++;
        [[fallthrough]];
    case 1:
        ground_grapple_defend(w, o, ctx->pressed);
        if (o->state_flags & 1) {
            wrestler_set_anim(w, move_anim_id(o, 1), 6);
            w->state_step++;
        } else if (o->state_flags & 2) {
            wrestler_set_anim(w, move_anim_id(w, 0), 6);
            // 0x49 / 0x4A the other way round; No Mercy's wrestler_pair_set_state_move
            wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);
            w->state_step = 5;
            o->state_step = 2;
            stats_count(w, 1);
        } else if (o->state_flags & 4) {
            wrestler_set_anim(w, o->anim_id + 1, 6);
            w->state_step = 3;
        }
        return;
    case 2:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 6656);
        return;
    case 3:
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        w->state_step++;
        return;
    case 4:
        if (recover_tick_ground(w, ctx->pressed, ctx->stick_pushed))
            w->state_flags |= 0x10;
        if (!(w->anim_frames_left > 0)) {
            if (o->state_flags & 0x20) {
                wrestler_set_anim(w, o->anim_id + 1, 1);
                w->state_step++;
            } else {
                wrestler_restart_anim(w, w->anim_id, 1);  // No Mercy's wrestler_restart_anim
            }
        }
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        return;
    case 5:
        state_bounds(w, o, nullptr, 0);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_flags & 8) {
            wrestler_set_state_now(w, state::LyingDown);  // 0x34 lying (No Mercy's LyingDown)
            w->state_step = 1;
        } else {
            w->pose_flags |= pose_flags::SettleGetUp;
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle (No Mercy's SettleAfterAnimation)
        }
        return;
    default:
        return;
    }
}

// N64 0x801477A8: a press of A, B, L or R by one being taken (not when only the attacker is in
// finisher mode, nor for a ringside ally, role_flags 0x01) gets one try, ground_side 0x04 on the
// attacker: chance_roll kind 0 is a reversal, 0x08.
// No Mercy: ground_grapple_defend (0x80136FBC). No difference found.
void ground_grapple_defend(Wrestler *w, Wrestler *o, u16 pressed) {
    if (!(w->meter_flags & meter_flags::FinisherMode) && (o->meter_flags & meter_flags::FinisherMode))
        return;
    if (w->role_flags & role_flags::RingsideAlly)
        return;
    if ((o->ground_side & ground_side::ReversalTried) || !(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return;
    o->ground_side |= ground_side::ReversalTried;
    if (chance_roll(w, nullptr, 0))
        o->ground_side |= ground_side::Reversed;
}

// N64 0x801497D0: 1 when another wrestler whose opponent this is is diving at it: a dive state
// 0x82-0x84 (state_82_dive) in its flight (step 2-3), a dive_flags 0x02 dive not cut short (0x01);
// that diver gets dive_flags 0x10.
// No Mercy: wait_for_diver (0x80138E90). No difference found.
s32 wait_for_diver(const Wrestler *w) {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1 || o->opponent != w->slot)  // +0x18: an empty slot (No Mercy's roster_id)
            continue;
        if (o->state >= state::TurnbuckleDiveMove279 || o->state < state::TurnbuckleDiveMoves256And257)  // 0x82-0x84 the dives
            continue;
        if (!(o->dive_flags & dive_flags::DownedTargetDive))
            continue;
        if ((u32)(u16)o->state_step - 2u >= 2u)
            continue;
        if (!(o->dive_flags & dive_flags::ReachCut)) {
            o->dive_flags |= dive_flags::TargetKeptDown;
            return 1;
        }
    }
    return 0;
}

// N64 0x8014FDB0: getting up (state 0x52).
// No Mercy: state_4F_get_up (0x8013FBB8). Different ids and states.
// - keep_in_bounds_self runs at the start of every frame (No Mercy: at the end, and skipped by step
//   2's early returns).
// - Step 1's crouch also needs wrestler_may_act or place_action_flags 0x20.
// - Step 2 calls point_rule_caption_check before the opponent switch, reads the angle to the opponent
//   from ctx +0x38, and A / B are gated by wrestler_may_act or no place_action_flags 0x08 (else step 3).
// - Step 3's angle difference is angle_diff.
// - Every frame first keeps the wrestler in bounds.
// - Step 0: starts the get-up animation (get_up_anim, mode 6) and a 60-frame crouch allowance.
// - Step 1: slides (8) with pose_flags 0x6000 until the animation ends, then R held (no
//   match_play_stopped, and the wrestler may act or has place_action_flags 0x20) goes into the crouch 7570
//   (step 2), else step 3.
// - Step 2 (the crouch): point_rule_caption_check, the opponent switch, turning toward the opponent
//   (113 a frame); the stick goes to the taunt 0x1B step 2, L (not role_flags 0x01) the crouch roll
//   7571 (step 5); while R is held the allowance counts down (past it, step 3); when the wrestler may
//   act or lacks place_action_flags 0x08, A starts 0x53 at step 7 and B 0x25, otherwise (place_action_flags 0x08) step
//   3; releasing R goes to step 3.
// - Step 3: standing up (7539) turning toward the opponent over the animation's frames.
// - Step 4: turns by that.
// - Steps 4-5: slide (4) and at the end get_up_finish.
// - Animation ids 7539 / 7570 / 7571 are untagged.
void state_52_get_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, get_up_anim(w), 6);
        w->count_timer = 60;  // frames R may hold the crouch
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        wrestler_slide(w, 8.0f);
        w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        if (!match_play_stopped() && (ctx->buttons & btn::R) &&
            (wrestler_may_act(w) || (w->place_action_flags & place_action_flags::OnFloor))) {
            wrestler_set_anim(w, 7570, 1);  // the crouch
            w->state_step = w->state_step + 1;
            break;
        }
        wrestler_set_step(w, 3);
        break;
    case 2: {
        point_rule_caption_check(ctx->self);
        opponent_switch_nearest(w, ctx->pressed);  // opponent switch (No Mercy's opponent_switch_nearest)
        wrestler_turn_toward(w, ctx->facing_to_opponent, 113, 512);
        if (ctx->stick_pushed) {
            wrestler_set_state_now(w, state::Taunt);  // 0x1B taunt
            w->state_step = 2;
            break;
        }
        if ((ctx->buttons & btn::L) && !(w->role_flags & role_flags::RingsideAlly)) {
            wrestler_set_anim(w, 7571, 1);  // roll out of the crouch
            w->state_step = 5;
            break;
        }
        s16 frames_left = (s16)(w->count_timer - 1);
        w->count_timer = (u16)frames_left;
        if (!(ctx->buttons & btn::R) || frames_left < 0) {
            w->state_step = w->state_step + 1;
            break;
        }
        if (!wrestler_may_act(w) && (w->place_action_flags & place_action_flags::InRing)) {
            w->state_step = w->state_step + 1;
            break;
        }
        if (ctx->buttons & btn::A) {
            wrestler_set_state_now(w, state::GrappleAttempt);  // 0x53 (No Mercy's GrappleAttempt here)
            w->state_step = 7;
            break;
        }
        if (ctx->buttons & btn::B)
            wrestler_set_state_now(w, state::GetUpAttack);  // 0x25 (No Mercy's GetUpAttack here)
        break;
    }
    case 3:
        wrestler_set_anim(w, 7539, 1);  // standing up from the crouch
        {
            // the angle still to turn, spread over the animation's frames (anim_player[4], u8)
            s32 turn_left = angle_diff(ctx->facing_to_opponent, w->facing);
            s32 frames = w->anim_player[4];
            w->state_step = w->state_step + 1;
            w->turn_step = VP_DIV(turn_left, frames);  // the original traps on a zero divisor (break)
        }
        break;
    case 4:
        w->facing = angle_add(w->facing, w->turn_step);
        [[fallthrough]];
    case 5:
        wrestler_slide(w, 4.0f);
        if (w->anim_frames_left > 0)
            break;
        get_up_finish(ctx);
        break;
    default:
        break;
    }
}

// N64 0x80150084: the end of the get-up: when the wrestler may act (or has place_action_flags 0x20), B held
// becomes 0x22 at step 1 and A held 0x53 at step 1 (the get-up attack); else the settle 0x33.
// No Mercy: get_up_finish (0x8013FE48). The second condition is place_action_flags 0x20 (No Mercy location 4);
// different states.
void get_up_finish(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags &= (u16)~pose_flags::FromTaunt;
    anim_end_apply(w);
    if (wrestler_may_act(w) || (w->place_action_flags & place_action_flags::OnFloor)) {
        if (ctx->buttons & btn::B) {
            wrestler_set_state_now(w, state::Strike);  // 0x22 (No Mercy's Strike here)
            w->state_step = 1;
            return;
        }
        if (ctx->buttons & btn::A) {
            wrestler_set_state_now(w, state::GrappleAttempt);  // 0x53 (No Mercy's GrappleAttempt here)
            w->state_step = 1;
            return;
        }
    }
    wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
}

// N64 0x80150130: the get-up animation: 7535 face up / 7545 face down (pose_flags 0x01).
// No Mercy: get_up_anim (0x8013FEF4). Same logic; the slouch bit is place_action_flags 0x400 and the ids differ.
// - With place_action_flags 0x400 (No Mercy's slouched action_flags 0x10): 7619 / 7644.
// - With meter_flags 0x04: 7565 / 7566 (not with place_action_flags 0x400).
// - From state 0x52, a variant by the last hit's damage (+0x3A) and health: + 2 (3 without place_action_flags
//   0x400) at 30 or more, + 2 at 22-29; below 22: + 1 with 15 or more and health 64 or more, else + 2 below
//   64 health, + 1 below 128, else + 0.
// - All these ids are untagged.
s32 get_up_anim(const Wrestler *w) {
    s32 variant = 0;
    s32 base;
    if (w->place_action_flags & place_action_flags::Sitting)
        base = (w->pose_flags & pose_flags::FaceDown) ? 7644 : 7619;
    else
        base = (w->pose_flags & pose_flags::FaceDown) ? 7545 : 7535;
    if (w->meter_flags & meter_flags::FinisherMode) {
        if (!(w->place_action_flags & place_action_flags::Sitting))
            base = (w->pose_flags & pose_flags::FaceDown) ? 7566 : 7565;
    } else if (w->state == state::GetUp) {  // 0x52, this get-up state
        s32 heat = w->last_damage;
        s32 health = w->health;
        if (!(heat < 30)) {
            variant = ((w->place_action_flags & place_action_flags::Sitting) == 0 ? 3 : 0) | 2;
        } else if (!(heat < 22)) {
            variant = 2;
        } else if (!(heat < 15) && !(health < 64)) {
            variant = 1;
        } else if (health < 128) {
            variant = (health < 64) ? 2 : 1;
        } else {
            variant = 0;
        }
    }
    return base + variant;
}

// N64 0x800F7EDC: state 0x74, the L evade: bounds (1.0, mask 0, joints 2) every frame.
// No Mercy: state_6B_grapple_evade (0x800EA3CC).
// - Bounds scale 1.0 (No Mercy 2.0).
// - Three animations picked from attrs +0x30 bits 0x01 / 0x02 / 0x04 (No Mercy two, from attrs +0x34
//   bit 0x01).
// - Step 0: the dodge animation by the attrs word +0x30 (bit 0x01: 6959, 0x02: 6960, 0x04: 6961; the
//   last set bit wins), mode 3, count_timer from 0, step 1.
// - Step 1: count_timer counts the frames, move_event.
void state_74_grapple_evade(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        u32 bits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
        // ? with none of bits 0x01 / 0x02 / 0x04 set the original passes s1 unset (whatever the
        // caller left in it) as the animation id
        if (!(bits & 7))
            VP_UNDECOMPILED("state 0x74 with attrs +0x30 & 7 == 0: animation id is the caller's s1");
        s32 anim = 0;
        if (bits & 1)
            anim = 6959;
        if (bits & 2)
            anim = 6960;
        if (bits & 4)
            anim = 6961;
        wrestler_set_anim(w, anim, 3);
        ctx->self->count_timer = 0;
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    }
    if (w->state_step == 1) {
        w->count_timer = (u16)(w->count_timer + 1);
        move_event(ctx, 0);
    }
}

// The attacker's side of the small paired corner moves (states 0x3D, 0x3F, 0x43): step 0 the
// animation (mode 2) and the scripted place against the opponent (d-pad 0), step 1; every step-0/1
// frame the slide step and the events. No address of its own: each state inlines it.
static void small_pair_attacker(WrestlerCtx *ctx, s32 anim) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(ctx->self, ctx->rec_a, 0);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step != 1) {
        return;
    }
    pair_slide_step(ctx->self, nullptr);
    move_event(ctx, 0);
}

// N64 0x80121100: state 0x3D, R at an opponent slumped in the corner, pulling it out: 7267, or 7269
// with the opponent's pose_flags 0x01.
// No Mercy: state_3A_pull_down (0x8010E5C8). No difference found.
void state_3D_pull_down(WrestlerCtx *ctx) {
    small_pair_attacker(ctx, (ctx->rec_a->pose_flags & pose_flags::FaceDown) ? 7269 : 7267);
}

// N64 0x80121208: state 0x3F, L at an opponent slumped in the corner, turning it round there:
// 7271, or 7273 with the opponent's pose_flags 0x01. The opponent's 7272 ends in pose 8 and 7274 in 7, the slump again with
// pose_flags 0x01 set or cleared.
// No Mercy: state_3C_corner_turn_round (0x8010E6D0). No difference found.
void state_3F_corner_turn_round(WrestlerCtx *ctx) {
    small_pair_attacker(ctx, (ctx->rec_a->pose_flags & pose_flags::FaceDown) ? 7273 : 7271);
}

// N64 0x801212A0: state 0x41, L in a front lock-up in the corner: the flip (7303, mode 3, step 1,
// then the events); with the opponent's reversal_flags 0x06 it is flipped into the corner instead (7312,
// replayed at step 0 until the opponent's reversal, state 0x42, moves it on).
// No Mercy: state_3E_corner_hang_flip (0x8010E768). No difference found.
void state_41_corner_hang_flip(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        if (ctx->rec_a->reversal_flags & (reversal_flags::MoveReversal | reversal_flags::LockupReversal)) {
            wrestler_set_anim(w, 7312, 3);
            return;
        }
        wrestler_set_anim(w, 7303, 3);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
    } else if (w->state_step != 1) {
        return;
    }
    move_event(ctx, 0);
}

// N64 0x8012145C: state 0x43, yanking an opponent hung upside down in the corner (0x37) down and
// throwing it to the mat (7306).
// No Mercy: state_40_yank_down (0x8010E928). No difference found.
void state_43_yank_down(WrestlerCtx *ctx) {
    small_pair_attacker(ctx, 7306);
}

// N64 0x8013397C: not a state handler: pushes a wrestler out of other bodies (wrestler_move_step_b at
// 4.0) and keeps it in bounds at `scale`, both along one axis only: the mask is 3072 (z) with dir bit
// 0x01, else 768 (x). Bounds with joints 2 when place_action_flags 0x40 is set, otherwise with place_action_flags 0x08
// set for the call (restored after) and joints 0xFFFFE.
// Called by state_78_climb_onto steps 2 and 3 (6.0) and state_9C_climb step 2 (2.0).
void wrestler_push_bounds_along_side(WrestlerCtx *ctx, f32 scale) {
    u16 mask = (ctx->self->dir & 1) ? 3072 : 768;  // the axis: z or x
    wrestler_move_step_b(ctx->self, mask, 4.0f);
    Wrestler *w = ctx->self;
    u16 saved_flags = w->place_action_flags;
    if (saved_flags & place_action_flags::RaisedPlace) {
        keep_in_bounds_self(w, scale, mask, 2);
        return;
    }
    w->place_action_flags = (u16)(saved_flags | place_action_flags::InRing);
    keep_in_bounds_self(ctx->self, scale, mask, 0xFFFFE);
    ctx->self->place_action_flags = saved_flags;  // the word read before the call, not after
}

// N64 0x8014FAD4: state 0x51, getting up after an animation that ends crouched or lying (from
// state_33_settle without pose_flags 0x10), as the attacker after a grapple move.
// No Mercy: state_4E (0x8013F9DC).
// - The slide and bounds come first and run every frame (No Mercy after the switch, skipped when
//   step 3 leaves early).
// - No C-left referee call (No Mercy input_c_left).
// - The angle to the opponent is the context's facing_to_opponent (+0x38).
// - Every frame first: the slide (4.0) and bounds (2.0, mask 0, joints 0xFFFFE).
// - Step 0: the get-up animation (mode 6), step 1.
// - Step 1: at its last frame the ready crouch 7570 and step 3.
// - Step 2: goes on to 3.
// - Step 3, a one-frame window: unless match_play_stopped, the ground grapple on the opponent
//   (input_stir, 0x49 / 0x4A, inlined here; pose_flags 0x08 on success) or the stick (stick_pushed) to state 27 step 2;
//   else standing up from the crouch (7539, turning toward the opponent over the animation's
//   frames), step 4.
// - Step 4: the turn and move_event.
void state_51_crouch_after_get_up(WrestlerCtx *ctx) {
    wrestler_slide(ctx->self, 4.0f);
    keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(ctx->self, get_up_anim(ctx->self), 6);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    case 1:
        if (w->anim_frames_left != 1)
            return;
        anim_end_apply(w);
        wrestler_set_anim(ctx->self, 7570, 1);
        ctx->self->state_step = 3;
        return;
    case 2:
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 3:
        if (!match_play_stopped()) {  // No Mercy's match_play_stopped
            // The asm inlines input_stir (0x8014F0B8) here, instruction for instruction.
            if (input_stir(ctx->self, ctx->rec_a, ctx->buttons)) {
                ctx->self->pose_flags |= pose_flags::FromCrouch;
                return;
            }
            if (ctx->stick_pushed) {
                wrestler_set_state_now(ctx->self, state::Taunt);  // 0x1B, the stick (No Mercy's Taunt)
                ctx->self->state_step = 2;
                return;
            }
        }
        wrestler_set_anim(ctx->self, 7539, 1);
        {
            s32 turn_left = angle_diff(ctx->facing_to_opponent, ctx->self->facing);  // angle_diff
            Wrestler *self_rec = ctx->self;
            // ? the original's div traps (break) on a frame count of 0
            self_rec->turn_step = VP_DIV(turn_left, (s32)self_rec->anim_player[4]);  // the animation's frame count
        }
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    case 4:
        ctx->self->facing = angle_add(ctx->self->facing, ctx->self->turn_step);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80014594: with the match rule bit 0x800 (blood on), stamps the blood marks (colour 0xF801) into slot
// `slot`'s textures: part 20 with the mask 0x8003FFB0, part 4 with 0x800400B0, and part 3 with 0x800402B0 when that
// part's texture is 64 wide (byte 0, the width - 1, is 63), else 0x800401B0.
void blood_stamp_apply(s16 slot) {
    if ((g_match_rules & 0x800) == 0)
        return;
    u32 off = 1300 * slot;  // the slot's 25 part records of 52 bytes
    texture_stamp_mask(0x800A0B50 + off, 0x8003FFB0, 0xF801);  // part 20
    texture_stamp_mask(0x800A0810 + off, 0x800400B0, 0xF801);  // part 4
    if (mem_u8(mem_u32(0x800A07FC + off)) == 63)          // part 3's texture width - 1
        texture_stamp_mask(0x800A07DC + off, 0x800402B0, 0xF801);
    else
        texture_stamp_mask(0x800A07DC + off, 0x800401B0, 0xF801);
}

// N64 0x800F57EC: state 0x32, a cut: staggering from a blow that made the wrestler bleed.
// No Mercy: state_2F_bleeding (0x800E7AD4) (the group file lists no counterpart; this is it).
// - The cut flags are +0x66 (No Mercy tko_flags +0x92) and step 2 tests their 0x100 (No Mercy 0x80).
// - place_action_flags 0x01 is set where No Mercy sets action_flags 0x01.
// - The stamp is blood_stamp_apply((s16)ctx->slot) (No Mercy blood_stamp_apply(ctx->slot)).
// - Animations 7917 / 7916 / 7919 / 7918 (No Mercy 12622 / 12621 / 12624 / 12623) and the pose table
//   0x801542D8 (No Mercy 0x8014DA98).
// - No guest-referee flag (misc_flags 0x800) after the events.
// - Step 0: place_action_flags 0x01 and bonus_flags 0x02 (one cut a match), the blood stamp (blood_stamp_apply). The
//   reaction by the cut flags (+0x66): 0x04, or pose_flags 0x02, 7917, else 7916, straight to step 2; with
//   0x08 the end pose's animation (0x801542D8 by end_pose) and step 1.
// - Step 1: the next animation, 7919 (pose_flags 0x01) or 7918.
// - Step 2: with +0x66 0x100 sound 1 two frames before the end and end_flags 0xC0 on the last frame; the
//   events.
void state_32_bleeding(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0:
        w->place_action_flags |= place_action_flags::Busy;
        w->bonus_flags |= bonus_flags::Bled;
        blood_stamp_apply((s16)ctx->slot);  // No Mercy's blood_stamp_apply
        if (w->tko_flags & tko_flags::FromSlump) {
            wrestler_set_anim(w, 7917, 3);
        } else if (w->tko_flags & tko_flags::FromLyingPose) {
            wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2 * (s32)(s8)w->end_pose), 1);  // the pose's animation
            w->state_step++;
            return;
        } else {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FromBehind) ? 7917 : 7916, 3);
        }
        w->state_step = 2;
        return;
    case 1:
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 7919 : 7918, 6);
        w->state_step++;
        return;
    case 2:
        if (w->tko_flags & tko_flags::FirstBlood) {
            if (w->anim_frame == w->anim_player[4] - 2)  // anim_player[4]: the frame count
                host_sfx(1);
            if (w->anim_frames_left == 1)
                w->end_flags |= (end_flags::Tko | end_flags::FirstBlood);
        }
        move_event(ctx, 0x200);
        return;
    default:
        return;
    }
}

// N64 0x800F90F0: puts w and other into their paired states (wrestler_pair_set_state), then sets update_flags
// 0x01 on both.
void wrestler_pair_set_state_now(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    wrestler_pair_set_state(w, state_a, other, state_b);
    w->update_flags |= update_flags::RunAgain;
    other->update_flags |= update_flags::RunAgain;
}

// N64 0x80125630: sums the damage history's 30 (hits, damage) pairs: *hits, and *ratio the damage per
// hit (0 with no hits); returns the ratio (0 with no hits).
// (No counterpart given; it is No Mercy's damage_history_ratio (0x80111FE0).)
s32 damage_history_ratio(const Wrestler *w, s32 *hits, s32 *ratio) {
    *hits = 0;
    s32 damage = 0;
    s32 total_hits = 0;
    for (s32 i = 0; i < 30; i++) {
        total_hits = *hits + mem_u8(w->damage_history + 2u * (u32)i);
        *hits = total_hits;
        damage += mem_u8(w->damage_history + 2u * (u32)i + 1);
    }
    if (total_hits == 0) {
        *ratio = 0;
        return 0;  // (v0 holds the loop's last slti, 0)
    }
    s32 per_hit = VP_DIV(damage, total_hits);
    *ratio = per_hit;
    return per_hit;
}

// N64 0x80125B08: how long a wrestler stays down, pinned or held, by `op`.
// - Ops 0 / 2 / 4-7 are 0 in finisher mode.
// - Op 0 (down): 180 + 3 x last_damage - (health + spirit) / 2 - 80 x down_count (minus 2 under
//   other's misc_flags 0x04), x 1.5 at place_action_flags 0x20 in a tag match (type 0x200), x 0.65 at
//   place_action_flags 0x10.
// - Op 1: the pin (doubled under rule 0x80000).
// - Op 2: 100 - spirit / 2 - health / 4.
// - Op 3: 60 in finisher mode, else op 6.
// - Op 4: 180 - spirit / 2 - health / 4, 0 with the count-out on and under 6 counts left.
// - Op 5 / 6: (200 / 300 + other.spirit / 2 - (spirit / 4 + health)) / 2.
// - Op 7: op 2's x 8 with grapple_flags 0x04, else x 4.
// - Op 8: (256 - health) / 3 + (100 - spirit) / 2 + 5 x +0x310.
// - Never below 0.
// No Mercy: escape_time (0x8011241C). Op 0 has no Beaten case (last damage set to 180), op 1 adds the
// rule 0x80000 branch, op 8 is new (No Mercy's sets nothing), and there are no ops 9 and 10.
s32 escape_time(Wrestler *w, Wrestler *other, s32 op) {
    s32 duration;
    switch (op) {
    case 0: {
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        s32 base = 3 * w->last_damage + 180;
        s32 condition = (w->health + w->spirit) / 2;
        s32 downs = (other->misc_flags & misc_flags::GrappleFinisher) ? w->down_count - 2 : w->down_count;
        s32 down_cut = downs * 80;
        duration = base - condition - down_cut;
        if ((g_match_type & match_type::Tag) && (w->place_action_flags & place_action_flags::OnFloor))
            duration = (s32)((f64)duration * 1.5);
        if (w->place_action_flags & place_action_flags::OnApron)
            duration = (s32)((f64)duration * 0.65);
        break;
    }
    case 1: {
        // The pin: 95 plus the band of last_damage (s16 pairs at 0x801535E8) plus the pinner's
        // spirit / 5, plus 2 x +0x36, minus spirit / 3 and health / 2, plus the damage history ratio
        // over 15; under rule 0x80000 doubled, cut to 175 when 180+ with 90+ spirit; else a time of
        // 90+ with 90+ spirit is cut to 87.
        s32 heat = w->last_damage;
        s32 band = 0;
        if (mem_s16(0x801535E8) < heat) {
            u32 offset = 0;
            do {
                offset += 4;
                band++;
            } while (mem_s16(0x801535E8 + offset) < heat);
        }
        s32 base = (s16)(other->spirit / 5) + (mem_s16(0x801535EA + 4u * (u32)band) + 95);
        s32 pins = w->pin_count * 2;  // No Mercy's pin_count
        s32 condition = (s16)(w->spirit / 3) + w->health / 2;
        // damage_history_ratio, inlined
        s32 hits = 0, damage = 0;
        for (s32 i = 0; i < 30; i++) {
            hits += mem_u8(w->damage_history + 2u * (u32)i);
            damage += mem_u8(w->damage_history + 2u * (u32)i + 1);
        }
        s32 ratio = (hits == 0) ? 0 : VP_DIV(damage, hits);
        s32 ratio_extra = ratio - 15;
        if (ratio_extra < 0)
            ratio_extra = 0;
        duration = base + pins - condition + ratio_extra;
        if (g_match_rules & match_rules::SlowCount) {
            duration = (s32)((f64)duration + (f64)duration);
            if (duration < 180)
                break;
            if (w->spirit < 90)
                break;
            duration = 175;
        } else {
            if (duration < 90)
                break;
            if (w->spirit < 90)
                break;
            duration = 87;
        }
        break;
    }
    case 2:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        duration = 100 - (w->spirit / 2 + w->health / 4);
        break;
    case 3:
        // The ground hold: a fixed 60 in finisher mode, else op 6's time.
        if (w->meter_flags & meter_flags::FinisherMode) {
            duration = 60;
            break;
        }
        duration = (300 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 4:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        duration = 180 - (w->spirit / 2 + w->health / 4);
        if (mem_s8(A_COUNTOUT_OPTION) != countout::Off)  // the count-out on (No Mercy A_COUNTOUT)
            if (mem_s32(A_COUNTOUT_LEFT) < 6)  // g_countout_left
                duration = 0;
        break;
    case 5:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        duration = (200 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 6:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        duration = (300 + other->spirit / 2 - (w->spirit / 4 + w->health)) / 2;
        break;
    case 7:
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        duration = 100 - (w->spirit / 2 + w->health / 4);
        duration = (w->grapple_flags & grapple_flags::Strong) ? duration * 8 : duration * 4;
        break;
    case 8:
        // No finisher-mode test here.
        duration = (256 - w->health) / 3 + (100 - w->spirit) / 2 + 5 * w->tko_count;
        break;
    default:
        // Ops 9 and up: the original returns whatever its caller left in a3 (clamped at 0).
        VP_UNDECOMPILED("op above 8: the result is the caller's leftover a3");
    }
    if (duration < 0)
        duration = 0;
    return duration;
}

// N64 0x8014158C: at the end of an animation:
// - If the current animation is in the zero-ended s16 list at 0x80154300, update_flags |= 0x01 (run
//   again) and nothing else.
// - Otherwise the end bookkeeping (end_pose, the turn, pose_lying_set_flags, anim_end_height, as
//   anim_end_apply but inlined here) and, lying (end pose 18-47, pose_lying_set_flags again,
//   inlined), that pose's lying animation from the s16 table at 0x801542D8 at mode 1.
void lying_anim_settle(Wrestler *w) {
    s32 found = 0;
    for (u32 entry = A_LYING_ANIM_LIST;; entry += 2) {
        s16 id = mem_s16(entry);
        if (id == 0)
            break;
        if (w->anim_id == id) {
            found = 1;
            break;
        }
    }
    if (found) {
        w->update_flags |= update_flags::RunAgain;
        return;
    }
    // inlined anim_end_apply (0x8014133C): end pose, facing += the turn word at anim_player +0
    w->end_pose = w->anim_player[7];
    u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
               (u32)w->anim_player[2] << 8 | w->anim_player[3];
    w->facing = angle_add(w->facing, (s32)turn);
    pose_lying_set_flags(w);
    anim_end_height(w);
    // inlined pose_lying_set_flags (0x801414A0) again, its result used
    if (pose_lying_set_flags(w))
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)w->anim_player[7]), 1);
}

// N64 0x801476EC: starts the ground grapple move: the move from the s16 table at 0x801544F0, indexed
// by ground_side 0x01 (+8 bytes), the opponent lying slouched (place_action_flags 0x400: +4) and ground_side 0x02
// (+2), from the opponent's slot when ground_side 0x10 is set, else the wrestler's own. With
// ground_side 0x08 or the opponent's state_flags 0x10, the opponent starts the next move (move_num + 1)
// from its own slot and the answer is 1; else 0.
s32 ground_grapple_start(Wrestler *w, Wrestler *o) {
    u8 side = w->ground_side;
    u32 entry = 0x801544F0;
    if (side & ground_side::AtHead)
        entry += 8;
    if (o->place_action_flags & place_action_flags::Sitting)
        entry += 4;
    if (side & ground_side::FaceDown)
        entry += 2;
    s32 from_slot = (side & ground_side::FinisherGrab) ? o->slot : w->slot;
    wrestler_start_move(w, from_slot, mem_s16(entry));
    if ((w->ground_side & ground_side::Reversed) || (o->state_flags & 0x10)) {
        wrestler_start_move(o, o->slot, w->move_num + 1);
        return 1;
    }
    return 0;
}
}  // namespace vpw2
