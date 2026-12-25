// vp_grapple.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_grapple.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F69AC: a grapple move's attacker (state 0x58).
// No Mercy: state_55_move_attacker (0x800E8F1C).
// - The across-the-ropes follow is inline here (No Mercy calls move_across_ropes_follow) and writes
//   the place bits 0x08 / 0x10 / 0x20 of place_action_flags under the mask 0xFF87 (No Mercy: location 1 / 2 / 4
//   under 0xF800), saving and restoring the whole place_action_flags word around the 4.0 pair_follow (No Mercy
//   saves action_flags).
// - No move_table_break call; the move record's flag word is at +0x1C (No Mercy +0x20).
// - The follow-up (move_follow_up) first; when it takes over, nothing else.
// - The bounds: across the ropes (grapple_flags 0x600) the place bits of place_action_flags by the move's end place,
//   then pair_follow against the opponent, 4.0 with place_action_flags place 0x08 for the frames before
//   anim_player[0x15], else 6.0; otherwise state_bounds.
// - The defender's reversal (its reversal_flags 0x02 at the player's frame 0x10) switches to the
//   opponent's style animation (reversal_flags 0x01).
// - misc_flags 0x400 on the opponent at the last frame of a move with record flag 0x80000 (+0x1C).
// - The thrown object, the texture stamp, then move_event 0x2480.
void state_58_move_attacker(WrestlerCtx *ctx) {
    if (move_follow_up(ctx))
        return;
    Wrestler *w = ctx->self;
    if (!(w->grapple_flags & grapple_flags::CornerSlumped)) {
        if (w->grapple_flags & grapple_flags::AcrossRopes) {
            // across the ropes: the place bits by the move's end place (anim_player[6])
            u8 place = w->anim_player[6];
            if (place == 1) {
                w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::InRing;
                w = ctx->self;
                place = w->anim_player[6];
            }
            if (place == 3) {
                w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::OnApron;
            }
            w = ctx->self;
            if (w->anim_player[6] == 2) {
                w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::OnFloor;
                w = ctx->self;
            }
            u16 rope_mask = (w->dir & 1) ? 0xC00 : 0x300;  // the attacker's own dir
            if (w->anim_frame < w->anim_player[0x15]) {
                u16 saved_place_action_flags = w->place_action_flags;
                w->place_action_flags = saved_place_action_flags & (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::InRing;
                pair_follow(ctx->self, ctx->rec_a, nullptr, 4.0f, rope_mask, 0xFFFFE);
                ctx->self->place_action_flags = saved_place_action_flags;
            } else {
                pair_follow(ctx->self, ctx->rec_a, nullptr, 6.0f, rope_mask, 0xFFFFE);
            }
        } else {
            state_bounds(w, ctx->rec_a, nullptr, 0);
        }
    }
    Wrestler *o = ctx->rec_a;
    u8 defender_flags = o->reversal_flags;
    if (!(defender_flags & reversal_flags::ReversalPlayed)) {
        w = ctx->self;
        if (w->anim_frame == w->anim_player[0x10] && (defender_flags & reversal_flags::MoveReversal)) {
            // the defender reverses: the opponent's style animation
            w->reversal_flags |= reversal_flags::ReversalPlayed;
            wrestler_set_anim(ctx->self, move_anim_id(ctx->rec_a, 1), 1);
            return;
        }
    }
    w = ctx->self;
    if (w->anim_frames_left == 1 && (mem_u32(w->move + 0x1C) & 0x80000))
        ctx->rec_a->misc_flags |= misc_flags::NoAftermath;  // the move leaves no aftermath for the defender
    object_spawn_for_move(ctx->self, ctx->rec_a, 0);
    move_texture_stamp(ctx->self, ctx->rec_a);
    move_event(ctx, 0x2480);
}

// N64 0x800F6BF4: a grapple move's defender (state 0x59).
// No Mercy: state_56_move_defender (0x800E9174).
// - The across-the-ropes follow is inline (as in state_58_move_attacker: place_action_flags place bits
//   0x08 / 0x10 / 0x20 under 0xFF87, the whole place_action_flags saved around the 4.0 pair_follow).
// - No move_table_break call; stats_count takes two arguments here (No Mercy passes the opponent
//   too).
// - The bounds as the attacker's (across the ropes the defender's own place bits and frames, the
//   attacker's dir for the mask).
// - When the attacker took the reversal (its reversal_flags 0x01) the defender becomes the attacker: its
//   own style animation, the attacker's grapple_flags, statistic 1, and the pair 0x58 / 0x59 the other
//   way round.
// - Else, when the animation ends: the time down (escape_time op 2) into escape, the end pose, and
//   the aftermath (move_aftermath_check) unless misc_flags 0x400, which is cleared.
void state_59_move_defender(WrestlerCtx *ctx) {
    Wrestler *a = ctx->rec_a;
    if (!(a->grapple_flags & grapple_flags::CornerSlumped)) {
        if (a->grapple_flags & grapple_flags::AcrossRopes) {
            Wrestler *w = ctx->self;
            u8 place = w->anim_player[6];
            if (place == 1) {
                w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::InRing;
                w = ctx->self;
                place = w->anim_player[6];
            }
            if (place == 3) {
                w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::OnApron;
            }
            w = ctx->self;
            if (w->anim_player[6] == 2) {
                w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::OnFloor;
            }
            u16 rope_mask = (ctx->rec_a->dir & 1) ? 0xC00 : 0x300;  // the attacker's dir
            w = ctx->self;
            if (w->anim_frame < w->anim_player[0x15]) {
                u16 saved_place_action_flags = w->place_action_flags;
                w->place_action_flags = saved_place_action_flags & (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::InRing;
                pair_follow(ctx->self, ctx->rec_a, nullptr, 4.0f, rope_mask, 0xFFFFE);
                ctx->self->place_action_flags = saved_place_action_flags;
            } else {
                pair_follow(ctx->self, ctx->rec_a, nullptr, 6.0f, rope_mask, 0xFFFFE);
            }
        } else {
            state_bounds(ctx->self, a, nullptr, 0);
        }
    }
    if (ctx->rec_a->reversal_flags & reversal_flags::ReversalPlayed) {
        // the attacker took the reversal: swap roles
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 1);
        ctx->self->grapple_flags = ctx->rec_a->grapple_flags;
        stats_count(ctx->self, hit_stat::Reversal);
        wrestler_pair_set_state_move(ctx->self, state::MoveAttacker, ctx->rec_a, state::MoveDefender);
        return;
    }
    Wrestler *w = ctx->self;
    if (w->anim_frames_left <= 0) {
        ctx->self->escape = (s16)escape_time(w, nullptr, 2);  // the time down (No Mercy's escape_time)
        ctx->self->fall_chance = 0;
        anim_end_apply(ctx->self);
        wrestler_settle_pose(ctx->self);
        Wrestler *d = ctx->self;
        if (!(d->misc_flags & misc_flags::NoAftermath))
            move_aftermath_check(ctx->rec_a, ctx->rec_a, d, 2);
        ctx->self->misc_flags &= (u16)~misc_flags::NoAftermath;
    }
}

// N64 0x800F6EE4: state 0x65, the runner caught.
// No Mercy: state_5C_runner_countered (0x800E9480).
// - state_bounds runs at the start here (No Mercy: at the end, after the step).
// - No move_table_break call; pair_scripted_place takes a third argument, 0.
// - The pair's bounds first.
// - Step 0: the catcher's move as the defender (move_anim_id 1, mode 2) and the slide to it
//   (pair_scripted_place), then step 1.
// - Step 1 (and step 0 after it, the same frame): the slide and the events (0x1A00).
void state_65_runner_countered(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    switch (ctx->self->state_step) {
    case 0:
        wrestler_set_anim(ctx->self, move_anim_id(ctx->rec_a, 1), 2);
        pair_scripted_place(ctx->self, ctx->rec_a, 0);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(ctx->self, nullptr);
        move_event(ctx, 0x1A00);
        break;
    default:
        break;
    }
}

// N64 0x800F7030: state 0x67, the receiver of a chain move.
// No Mercy: state_5E_chain_move_defender (0x800E95E0). No move_table_break call; stats_count takes
// two arguments here (No Mercy passes the opponent too).
// - The pair's bounds.
// - When the attacker took the reversal (its reversal_flags 0x01): its own style animation, statistic 1
//   and the pair 0x66 / 0x67 the other way round.
// - Then the events (0x1A00) either way.
void state_67_chain_move_defender(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    if (ctx->rec_a->reversal_flags & reversal_flags::ReversalPlayed) {
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 1);
        stats_count(ctx->self, hit_stat::Reversal);
        wrestler_pair_set_state_move(ctx->self, state::ChainMoveAttacker, ctx->rec_a, state::ChainMoveDefender);
    }
    move_event(ctx, 0x1A00);
}

// N64 0x800F70C0: state 0x68, the attacker (paired with 0x69) of a reversal out of a pick-up or carry
// (by the one who was held: 0x3C / 0x8B), of the lock-up struggle's move 153 (0x56 / 0x57), of a counter
// in the strike exchange (by its defender, 0x5B), or of a follow-up from move_chain_check:
// 73-80 or its reversal, or any other when the opponent lacks trait WeightSuperHeavy.
// No Mercy: state_5F_carry_move (0x800E9680). No move_table_break call; the move record's flag word
// is at +0x1C (No Mercy +0x20).
// - Unless a follow-up move takes over (move_follow_up):
//   - Kept in bounds against the opponent.
//   - On the last frame a move with record flag 0x80000 (+0x1C) gives the opponent misc_flags 0x400.
//   - The move's objects and texture stamp, and the animation's events (0x2480).
void state_68_carry_move(WrestlerCtx *ctx) {
    if (move_follow_up(ctx))
        return;
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    if (w->anim_frames_left == 1 && (mem_u32(w->move + 0x1C) & 0x80000))
        ctx->rec_a->misc_flags |= misc_flags::NoAftermath;
    object_spawn_for_move(ctx->self, ctx->rec_a, 0);
    move_texture_stamp(ctx->self, ctx->rec_a);
    move_event(ctx, 0x2480);
}

// N64 0x800F715C: state 0x69, the receiver of a move from a carry or pick-up (paired with 0x68):
// kept in bounds against the attacker; on the last frame the end pose, settled, and (unless the move
// gave misc_flags 0x400) the move's aftermath; misc_flags 0x400 cleared.
// No Mercy: state_60_carry_move_defender (0x800E9724). No move_table_break call.
void state_69_carry_move_defender(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    if (w->anim_frames_left != 1)
        return;
    anim_end_apply(w);
    wrestler_settle_pose(ctx->self);
    Wrestler *d = ctx->self;
    if (!(d->misc_flags & misc_flags::NoAftermath))
        move_aftermath_check(ctx->rec_a, ctx->rec_a, d, 2);
    ctx->self->misc_flags &= (u16)~misc_flags::NoAftermath;
}

// N64 0x800F8240: state 0x8D, the double-team's partner.
// No Mercy: state_84_double_team_b (0x800EA6E4).
// - The side: grapple_flags 0x3000 sets it from 0x8000, then 0x4000 (not "else") overrides it from 0x80;
//   with neither the original leaves it unset (No Mercy: 0x3000 ? 0x8000 : 0x80).
// - Step 0 falls straight into the slide without re-reading the step.
// - No move_table_break call; stats_count takes two arguments here (No Mercy passes rec_a too).
// - pose_flags 0x2000 every frame.
// - Step 0: the place (double_team_place), the lead's (rec_d) style animation by the grapple_flags side
//   bits, statistic 0, then step 1 the same frame.
// - Step 1: the slide (double_team_slide) until it returns nonzero, then step 2.
// - Step 2: the bounds against rec_a and rec_d and the move's events (0), with spirit by the lead's
//   move record +7 when move_event returns nonzero.
void state_8D_double_team_b(WrestlerCtx *ctx) {
    ctx->self->pose_flags |= pose_flags::InMove;
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        double_team_place(ctx);
        u32 flags = ctx->self->grapple_flags;
        // ? the original keeps the side in s1 and sets it only when grapple_flags has 0x3000 or 0x4000;
        // with neither, s1 is whatever the caller left in it. 0 is assumed here.
        s32 side = 0;
        if (flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear))
            side = (flags & grapple_flags::DoubleTeamSide1) != 0;
        if (flags & grapple_flags::DoubleTeamOneRear)
            side = (flags & grapple_flags::Rear) != 0;
        wrestler_set_anim(ctx->self, move_anim_id(ctx->rec_d, side), 2);
        stats_count(ctx->self, hit_stat::Landed);
        ctx->self->state_step++;
    }
        [[fallthrough]];
    case 1:
        if (double_team_slide(ctx))
            ctx->self->state_step++;
        break;
    case 2:
        state_bounds(w, ctx->rec_a, ctx->rec_d, 0);
        if (move_event(ctx, 0))
            wrestler_add_spirit(ctx->self, mem_s8(ctx->rec_d->move + 7));
        break;
    default:
        break;
    }
}

// N64 0x800F8378: state 0x8E, the double-team's victim.
// No Mercy: state_85_double_team_victim (0x800EA814).
// - The pelvis move is inline (vec_sub + wrestler_translate, the body of
//   wrestler_move_pos_to_pelvis).
// - Only the position and facing are saved (No Mercy also saves tilt_x / tilt_z); no
//   move_table_break call.
// - pose_flags 0x2000 every frame.
// - Step 0: the lead's (rec_c) victim animation (move_anim_id 2, mode 0), the position moved to the
//   pelvis (pos += point_120 - pos, by wrestler_translate), the position and facing saved
//   (dive_target, saved_facing) for the attackers to place from.
// - Step 1: the bounds against rec_c and rec_d and the move's events (0x7A00).
void state_8E_double_team_victim(WrestlerCtx *ctx) {
    ctx->self->pose_flags |= pose_flags::InMove;
    switch (ctx->self->state_step) {
    case 0: {
        wrestler_set_anim(ctx->self, move_anim_id(ctx->rec_c, 2), 0);
        Wrestler *w = ctx->self;
        Vec3 to_pelvis;
        vec_sub(&w->pos, &w->point_120, &to_pelvis);  // to_pelvis = point_120 - pos
        wrestler_translate(ctx->self, &to_pelvis);
        w = ctx->self;
        // one 16-byte copy of pos and facing (+0xA8..+0xB7) to +0x28C..+0x29B
        w->dive_target = w->pos;
        w->saved_facing = w->facing;
        ctx->self->state_step++;
        break;
    }
    case 1:
        state_bounds(ctx->self, ctx->rec_c, ctx->rec_d, 0);
        move_event(ctx, 0x7A00);
        break;
    default:
        break;
    }
}

// N64 0x800FA230: the variant of a move for this defender: move + 1-4, the 2-bit entry for the move's
// record index in the table of the defender's build (0x800917D0, 720 bytes each; build at attrs
// +1).
// No Mercy: move_anim_offset (0x800EC7D8). No difference found.
// - With move 0: the wrestler's current move (move_num) and its record index (+0x2EC).
// - Else: the record index from the per-slot table at 0x8009C4A0 (1096 bytes a slot, s16 by
//   move).
s32 move_anim_offset(const Wrestler *w, const Wrestler *d, s32 move) {
    s32 anim_num;
    if (move == 0) {
        anim_num = (const_cast<Wrestler *>(w))->move_record_id;  // No Mercy's move_record_id
        move = w->move_num;
    } else {
        anim_num = mem_s16(A_MOVE_RECORD_IDS + 1096 * (s32)w->slot + 2 * move);
    }
    s32 build = mem_s8(d->attrs + offsetof(WrestlerAttrs, move_variant));
    u8 entries = mem_u8(A_BUILD_MOVE_VARIANTS + 720 * build + anim_num / 4);
    return move + ((entries >> (6 - 2 * (anim_num & 3))) & 3) + 1;
}

// N64 0x800FB160: whether the defender reverses this grapple move.
// No Mercy: reversal_check (0x800ED518).
// - Returns the result here (No Mercy's is void).
// - The move record's flag word is at +0x1C (No Mercy +0x20); the attrs word at +0x30 (No Mercy
//   +0x34); meter_flags mask 0x0C (No Mercy 0x04); chance_roll kind 10 (No Mercy 8).
// - Clears both reversal_flags.
// - With move record flag 0x01 (+0x1C), the defender's trait WeightSuperHeavy, and the defender in
//   a meter_flags 0x0C mode or the attacker not: chance_roll kind 10 gives the defender reversal_flags 0x02.
// - Returns 1 for a reversal, else 0.
s32 reversal_check(Wrestler *d, Wrestler *a) {
    a->reversal_flags = 0;
    d->reversal_flags = 0;
    if (!(mem_u32(a->move + 0x1C) & 1))
        return 0;
    if (!(mem_u32(d->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy))
        return 0;
    if (!(d->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)) &&
        (a->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)))
        return 0;
    if (chance_roll(d, a, 10)) {
        d->reversal_flags = reversal_flags::MoveReversal;
        return 1;
    }
    return 0;
}

// N64 0x800FB1F4: the follow-up of a move with record flags 0x1800 (move record +0x1C).
// No Mercy: move_follow_up (0x800ED5AC).
// - The record flags are read at move +0x1C (No Mercy +0x20).
// - The floor-or-raised-place test is place_action_flags 0x60 (No Mercy location 0x3C4).
// - The animation mode is always 1 (No Mercy 1 with grapple_flags 0x180, else 3).
// - move_anim_offset and wrestler_pair_set_state_move are inlined here (the variant table is
//   0x800917D0, the pair call 0x800F9138 plus the flag sets).
// - On the floor or a raised place (place_action_flags 0x60): the attacker starts move 287 and the defender the move's
//   variant for its build, both playing move_anim_id 0 / 1 in mode 1.
// - Elsewhere: the defender gets the variant and the pair goes to 0x62 / 0x63 (place_action_flags 0x01 and
//   update_flags 0x02 on both). Returns 1 for the latter.
s32 move_follow_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(mem_u32(w->move + 0x1C) & 0x1800))
        return 0;
    if (w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {
        wrestler_start_move(w, ctx->slot, 287);
        Wrestler *o = ctx->rec_a;
        Wrestler *a = ctx->self;
        // The variant (No Mercy's move_anim_offset, inlined): move_num + 1-4, the 2-bit entry for the
        // move's record index (+0x2EC, No Mercy's move_record_id) in the defender's build table
        // (0x800917D0, 720 bytes each, attrs +1).
        s32 anim_num = a->move_record_id;
        s32 build = mem_s8(o->attrs + offsetof(WrestlerAttrs, move_variant));
        u8 entries = mem_u8(A_BUILD_MOVE_VARIANTS + (u32)(720 * build) + (u32)(anim_num / 4));
        wrestler_start_move(o, a->slot, a->move_num + ((entries >> (6 - 2 * (anim_num & 3))) & 3) + 1);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 1);
        wrestler_set_anim(ctx->rec_a, move_anim_id(ctx->self, 1), 1);
        return 0;
    }
    Wrestler *o = ctx->rec_a;
    s32 anim_num = w->move_record_id;
    s32 build = mem_s8(o->attrs + offsetof(WrestlerAttrs, move_variant));
    u8 entries = mem_u8(A_BUILD_MOVE_VARIANTS + (u32)(720 * build) + (u32)(anim_num / 4));
    wrestler_start_move(o, w->slot, w->move_num + ((entries >> (6 - 2 * (anim_num & 3))) & 3) + 1);
    Wrestler *attacker = ctx->self;
    Wrestler *defender = ctx->rec_a;
    wrestler_pair_set_state(attacker, state::MoveFollowUpWalkAttacker, defender, state::MoveFollowUpDefender);
    attacker->place_action_flags |= place_action_flags::Busy;
    defender->place_action_flags |= place_action_flags::Busy;
    attacker->update_flags |= update_flags::Updated;
    defender->update_flags |= update_flags::Updated;
    return 1;
}

// N64 0x8012D470: state 0x88, the hold from behind (paired with 0x89, the one held).
// No Mercy: state_7F_rear_hold (0x80119E00).
// - The scripted place is chosen by +0x58 (scratch_flags) bits 0x18 and that word is not written
//   (No Mercy tests grapple_flags 0x180 == 0x180 and sets scratch_flags 0x20).
// - +0x58 0x18 also picks its own animations 8272 / 8274 / 8276 in steps 0, 1 and 3.
// - Step 1's slide tests 0x18 (No Mercy 0x20).
// - Step 2's flags are the byte +0x72 0x11 (No Mercy action_flags 0x240) and are also skipped with
//   +0x58 0x18.
// - Step 3 sets place_action_flags 0x01 and keeps in bounds only in step 4's code, as No Mercy.
// - Step 0: place_action_flags 0x01, the grab 7935 (7929 from the apron, grapple_flags 0x20; with +0x58 0x18 the
//   scripted place and 8272 instead).
// - Step 1: with +0x58 0x18 the slide into place; when the animation ends, the hold distance
//   (0x8015DBD0 by slot) and the hold idle 7937 (7931 from the apron, 8274 with +0x58 0x18).
// - Step 2: off the apron and without +0x58 0x18 the byte +0x72 |= 0x11; while the opponent is held
//   (0x89) the walk (hold_for_partner_walk), R or an interruption lets go (state_flags 0x01); with
//   0x01 or 0x02: 0x04 and the next step at once; when it is no longer held, unpaired and on.
// - Step 3: the end: 8276 with +0x58 0x18, 7933 from the apron, 7939 the release (state_flags 0x01,
//   the opponent still held), else 7941; then the events with place_action_flags 0x01.
void state_88_rear_hold(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch ((u32)(s32)w->state_step) {
    case 0: {
        s32 anim = (w->grapple_flags & grapple_flags::FromApron) ? 7929 : 7935;
        w->place_action_flags |= place_action_flags::Busy;
        // ? +0x58 (types.h: scratch_flags) tested as flag bits 0x18.
        if (w->scratch_flags & 0x18) {
            pair_scripted_place(w, ctx->rec_a, 0);
            anim = 8272;
        }
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        if (w->scratch_flags & 0x18)
            pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        // The hold distance, kept for the walk (x / z ground distance).
        f32 hold_dist = line_xz(&w->pos, &ctx->rec_a->pos, nullptr);
        mem_wf32(0x8015DBD0 + 4u * (u32)ctx->slot, hold_dist);
        s32 anim = (w->grapple_flags & grapple_flags::FromApron) ? 7931 : 7937;
        if (w->scratch_flags & 0x18)
            anim = 8274;
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
        return;
    }
    case 2: {
        if (!(w->grapple_flags & grapple_flags::FromApron) && !(w->scratch_flags & 0x18))
            w->hold_flags |= (hold_flags::Holding | hold_flags::RearHold);  // No Mercy's action_flags 0x240 land on this byte
        Wrestler *o = ctx->rec_a;
        if (o->state != state::RearHoldDefender) {  // the one held
            wrestler_unpair(w);
            w->state_step++;
            return;
        }
        hold_for_partner_walk(w, o, ctx->buttons, mem_f32(0x8015DBD0 + 4u * (u32)ctx->slot));
        if ((ctx->pressed & btn::R) || match_play_stopped())
            w->state_flags |= 1;
        if (w->state_flags & 3) {
            w->state_flags |= 4;
            wrestler_set_step(w, -1);
        }
        return;
    }
    case 3: {
        s32 anim;
        if (w->scratch_flags & 0x18)
            anim = 8276;
        else if (w->grapple_flags & grapple_flags::FromApron)
            anim = 7933;
        else if (ctx->rec_a->state != state::RearHoldDefender)
            anim = 7941;
        else
            anim = (w->state_flags & 1) ? 7939 : 7941;
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 4:
        w->place_action_flags |= place_action_flags::Busy;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012D9E0: one frame of walking while holding the opponent (`held`, kept `dist` in front).
// No Mercy: hold_for_partner_walk (0x8011A2E4).
// - walk_speed is called (w, 0, 4) (No Mercy class 0x20).
// - The apron table is 0x801538E0 and the apron walk is skipped on side 0 when 0x800B5D14 is 4.
// - A new +0x58 0x18 mode: x-only walk on 0x300, the slide through wrestler_slide_with_mask with mask
//   0x300 and the bounds through keep_in_bounds_pair_mask with mask 0x300, no turning or re-placing.
// - The moves use wrestler_translate_xyz (No Mercy wrestler_translate).
// - The holder is re-placed by writing point_at_offset straight into its pos (x / z only) instead of
//   translating it by the difference (so its joints are not moved).
// - A new tail that takes the holder off the apron on side 0 near the middle when 0x800B5D14 is 4.
// - The d-pad moves the holder at walk_speed(0, 4): on the apron (grapple_flags 0x20) only along its side
//   (0x801538E0 by ring_zone & 1: x for even sides, z for odd; nothing on side 0 when 0x800B5D14 is
//   4); with +0x58 0x18 only left / right in x; else in the eight directions (diagonals x 0.707).
// - The 4.0 slide ignoring the held one (with +0x58 0x18 masked 0x300), which follows by the same
//   x / z, the pair kept in bounds.
// - Off the apron and without +0x58 0x18: A / B turn the pair by +-34 and the holder is put `dist`
//   behind the held one.
// - On the apron, side 0, 0x800B5D14 == 4 and |x| < 160: off the apron (grapple_flags 0x20 off, place_action_flags
//   0x40, +0x58 0x10).
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist) {
    Vec3 start = w->pos;  // the asm also copies facing beside it, unused
    Vec3 step = {0.0f, 0.0f, 0.0f};
    if (w->grapple_flags & grapple_flags::FromApron) {
        // ? 0x800B5D14: a match-wide byte; with 4, side 0 of the apron has no walk.
        if (!(mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && w->ring_zone == ring_side::Far)) {
            s32 odd = (u16)w->ring_zone & 1;
            u16 dpad_mask = mem_u16(0x801538E0 + 4u * (u32)odd) | mem_u16(0x801538E2 + 4u * (u32)odd);
            if (buttons & dpad_mask) {
                f32 speed = walk_speed(w, 0, 4);
                if (odd)
                    step.z = (buttons & btn::DUp) ? speed : -speed;
                else
                    step.x = (buttons & btn::DRight) ? speed : -speed;
            }
        }
    } else if (w->scratch_flags & 0x18) {
        // ? +0x58 (types.h: scratch_flags) tested as flag bits 0x18: only left / right.
        if (buttons & (btn::DLeft | btn::DRight)) {
            f32 speed = walk_speed(w, 0, 4);
            step.x = (buttons & btn::DRight) ? speed : -speed;
        }
    } else if (buttons & btn::DPad) {
        f32 speed = walk_speed(w, 0, 4);
        if (buttons & btn::DUp)
            step.z = speed;
        if (buttons & btn::DRight)
            step.x = speed;
        if (buttons & btn::DDown)
            step.z = -speed;
        if (buttons & btn::DLeft)
            step.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
    }
    wrestler_translate_xyz(w, &step);
    if (w->scratch_flags & 0x18)
        wrestler_slide_with_mask(w, 0x300, held->slot, 4.0f);
    else
        wrestler_slide_with(w, held->slot, 4.0f);
    Vec3 moved;
    moved.x = w->pos.x - start.x;
    moved.z = w->pos.z - start.z;
    moved.y = 0.0f;
    wrestler_translate_xyz(held, &moved);
    if (w->scratch_flags & 0x18)
        keep_in_bounds_pair_mask(w, held, nullptr, 2.0f, 0x300, 2);
    else
        keep_in_bounds_pair(w, held, nullptr, 2.0f, 2);
    if (!(w->grapple_flags & grapple_flags::FromApron)) {
        if (!(w->scratch_flags & 0x18)) {
            s32 turn = (buttons & btn::A) ? 34 : 0;
            if (buttons & btn::B)
                turn = -34;
            w->facing = angle_add(w->facing, turn);
            held->facing = w->facing;
            // ? the offset's y is left unset on the stack by the asm; point_at_offset reads only x / z.
            Vec3 offset = {0.0f, 0.0f, dist};
            point_at_offset(&held->pos, &offset, angle_add(held->facing, 2048), &w->pos);
        }
        if (!(w->grapple_flags & grapple_flags::FromApron))  // re-read as the asm does
            return;
    }
    // ? on the apron, side 0, with 0x800B5D14 == 4: near the middle (|x| < 160) the holder is taken
    // off the apron.
    if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && w->ring_zone == ring_side::Far) {
        if ((f64)absf(w->pos.x) < 160.0) {
            w->grapple_flags &= (u32)~grapple_flags::FromApron;
            w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::RaisedPlace);
            w->scratch_flags |= 0x10;
        }
    }
}

// N64 0x8012F734: puts the runner `o` at its point_120 moved (1.43, -, 27.77) along its facing, and `w`
// (the whipper) 73.5 in front of it.
// No Mercy: whip_place_runner (0x8011B524). Takes the two wrestlers (a0 the whipper, a1 the runner)
// instead of the context; the offsets' y is left unset (point_at_offset does not read it).
void whip_place_runner(Wrestler *w, Wrestler *o) {
    // ? the offsets' y is left unset on the stack by the asm; point_at_offset reads only x / z.
    Vec3 runner_offset = {1.43f, 0.0f, 27.77f};
    point_at_offset(&o->point_120, &runner_offset, o->facing, &o->pos);
    Vec3 whipper_offset = {0.0f, 0.0f, 73.5f};
    point_at_offset(&o->pos, &whipper_offset, o->facing, &w->pos);
}

// N64 0x8012FB44: C-down in a lock-up across the ropes (0x11 / 0x13).
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4).
// - The grab animations are 7218 / 7234 (No Mercy 0x2EE8 / 0x2EF8).
// - walk_speed is called (w, 0, 5) (No Mercy class 0x40), after dpad_to_side; the angle table is
//   0x80153C10.
// - The end of the ropes is refused (turned into 0x04) by the opponent's reversal_flags (+0x71) 0x04 or by
//   its attrs +0x30 & 0x2004 == 4, where No Mercy tests reversal_flags 0x04 only.
// - Step 0: the side (the opponent's ring_zone in 0x11, its own in 0x13), the d-pad word (ctx +0x24)
//   kept at 0x8015DC00 by slot and steered (state_flags 0x01 for the other way), the grab 7218
//   (0x11) / 7234 (0x13), + 8 the other way, pair-placed by that word.
// - Step 1: the slide in; at the end a quarter turn (+1024 the other way, else -1024), anim + 2 and
//   the walk along the ropes (walk_speed(0, 5) toward 0x80153C10 by side).
// - Step 2: both moved; past the end of the ropes state_flags 0x02, someone there 0x04. With 0x02
//   anim + 2 into step 3 unless the opponent has reversal_flags (+0x71) 0x04 or attrs +0x30 & 0x2004 == 4
//   (then 0x04 instead); with 0x04 anim + 4 into step 4.
// - Steps 3 / 4: the events 128 / 512.
void state_11_apron_lockup_c_down(WrestlerCtx *ctx) {
    u32 dpad_addr = 0x8015DC00 + 2u * (u32)ctx->slot;  // the steered d-pad word, by slot
    switch ((u32)(s32)ctx->self->state_step) {
    case 0: {
        Wrestler *w = ctx->self;
        if (w->state == state::RopesLockupPushFromRingAttacker)  // from the ring
            w->dir = ctx->rec_a->ring_zone;
        else
            w->dir = w->ring_zone;
        mem_w16(dpad_addr, ctx->held2);
        if (rope_push_steer(ctx->self, ctx->rec_a, dpad_addr))
            ctx->self->state_flags |= 1;
        w = ctx->self;
        s32 anim = (w->state == state::RopesLockupPushFromRingAttacker) ? 7218 : 7234;
        if (w->state_flags & 1)
            anim += 8;
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(ctx->self, nullptr, mem_u16(dpad_addr));
        ctx->self->state_step++;
        return;
    }
    case 1: {
        pair_slide_step(ctx->self, ctx->rec_a);
        Wrestler *w = ctx->self;
        if (w->anim_frames_left > 0)
            return;
        w->facing = angle_add(w->facing, (w->state_flags & 1) ? 1024 : -1024);
        wrestler_set_anim(ctx->self, ctx->self->anim_id + 2, 1);
        s32 side = dpad_to_side(mem_u16(dpad_addr));
        f32 speed = walk_speed(ctx->self, 0, 5);
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)side), speed, &ctx->self->step_vec);
        ctx->self->state_step++;
        return;
    }
    case 2: {
        wrestler_translate(ctx->self, &ctx->self->step_vec);
        wrestler_translate(ctx->rec_a, &ctx->self->step_vec);
        s32 push = rope_push_end(ctx->self, ctx->rec_a, mem_u16(dpad_addr));
        if (push != 0) {
            if (push == 1)
                ctx->self->state_flags |= 2;
            else
                ctx->self->state_flags |= 4;
        }
        if (rope_push_blocked(ctx->self, ctx->rec_a))
            ctx->self->state_flags |= 4;
        Wrestler *w = ctx->self;
        u16 flags = w->state_flags;
        if (flags & 2) {
            Wrestler *o = ctx->rec_a;
            // ? +0x71 (reversal_flags) 0x04, or attrs +0x30 & 0x2004 == 4: the opponent will not be walked off
            // the end of the ropes.
            if ((o->reversal_flags & reversal_flags::LockupReversal) || (mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & (trait::StyleShoot | trait::IrishWhip)) == 4) {
                w->state_flags = flags & 0xFFFD;
                ctx->self->state_flags |= 4;
            } else {
                wrestler_set_anim(w, w->anim_id + 2, 3);
                ctx->self->state_step++;
                return;
            }
        }
        w = ctx->self;
        if (w->state_flags & 4) {
            wrestler_set_anim(w, w->anim_id + 4, 3);
            ctx->self->state_step += 2;
        }
        return;
    }
    case 3:
        move_event(ctx, 128);
        return;
    case 4:
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x8012FE74: 0x12 / 0x14, the defender of C-down in a lock-up across the ropes.
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8). The step 3 events are 2646 / 2647 (No Mercy 2647
// / 2648), and 0x12 sets place_action_flags 0x100 (No Mercy location 0x1000).
// - Plays the attacker's animation + 1 each step, turned by the attacker's state_flags 0x01 (-1024,
//   else +1024).
// - rope_push_blocked marks the attacker's state_flags 0x04.
// - Step 3: in 0x12 place_action_flags 0x100 and pose_flags 0x2000, then the event 2646 (0x12) / 2647 (0x14).
// - Step 4: the events 0.
void state_12_apron_lockup_pushed(WrestlerCtx *ctx) {
    switch ((u32)(s32)ctx->self->state_step) {
    case 0:
        wrestler_set_anim(ctx->self, ctx->rec_a->anim_id + 1, 3);
        ctx->self->state_step++;
        return;
    case 1: {
        Wrestler *w = ctx->self;
        if (w->anim_frames_left > 0)
            return;
        w->facing = angle_add(w->facing, (ctx->rec_a->state_flags & 1) ? -1024 : 1024);
        wrestler_set_anim(ctx->self, ctx->rec_a->anim_id + 1, 1);
        ctx->self->state_step++;
        return;
    }
    case 2: {
        Wrestler *o = ctx->rec_a;
        u16 attacker_flags = o->state_flags;
        if (attacker_flags & 2) {
            wrestler_set_anim(ctx->self, o->anim_id + 1, 3);
            ctx->self->state_step++;
        } else if (attacker_flags & 4) {
            wrestler_set_anim(ctx->self, o->anim_id + 1, 3);
            ctx->self->state_step += 2;
        } else if (rope_push_blocked(ctx->self, o)) {
            ctx->rec_a->state_flags |= 4;
        }
        return;
    }
    case 3: {
        Wrestler *w = ctx->self;
        if (w->state == state::RopesLockupPushFromRingDefender) {  // pushed from the ring
            w->place_action_flags |= place_action_flags::BetweenPlaces;
            ctx->self->pose_flags |= pose_flags::InMove;
        }
        move_event(ctx, ctx->self->state != state::RopesLockupPushFromRingDefender ? 2647 : 2646);
        return;
    }
    case 4:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8013000C: the d-pad word at `dpad_addr` limited to the side's two ways (0x801538F0 /
// 0x801538F8 by dir).
// No Mercy: rope_push_steer (0x8011BF68). No difference found (this game's tables and state number); `o`
// reaches rope_push_targets only because a1 is left holding it.
// - None held: away from anyone there, else toward the nearer end of the ropes.
// - It ends as the side's way for the state (0x11 the first, else the second): 1 when that is the
//   other way.
s32 rope_push_steer(const Wrestler *w, const Wrestler *o, u32 dpad_addr) {
    u16 a = mem_u16(0x801538F0 + 2u * (u32)(s32)w->dir), b = mem_u16(0x801538F8 + 2u * (u32)(s32)w->dir);
    u16 side_mask = b | a;
    mem_w16(dpad_addr, mem_u16(dpad_addr) & side_mask);
    if (!(mem_u16(dpad_addr) & btn::DPad)) {
        u16 targets = rope_push_targets(w, o);  // ? a1 is not set for this call: it still holds `o`
        if (targets == 0 || targets == side_mask) {
            switch (w->dir) {
            case ring_side::Far: mem_w16(dpad_addr, w->pos.x < 0.0f ? btn::DLeft : btn::DRight); break;
            case ring_side::Right: mem_w16(dpad_addr, 0.0f < w->pos.z ? btn::DUp : btn::DDown); break;
            case ring_side::Near: mem_w16(dpad_addr, 0.0f < w->pos.x ? btn::DRight : btn::DLeft); break;
            case ring_side::Left: mem_w16(dpad_addr, w->pos.z < 0.0f ? btn::DDown : btn::DUp); break;
            default: break;
            }
        } else {
            u16 first = mem_u16(0x801538F0 + 2u * (u32)(s32)w->dir);
            mem_w16(dpad_addr, (first & targets) ? mem_u16(0x801538F8 + 2u * (u32)(s32)w->dir) : first);
        }
    }
    u32 dir_offset = 2u * (u32)(s32)w->dir;
    if (w->state == state::RopesLockupPushFromRingAttacker) {
        u16 first = mem_u16(0x801538F0 + dir_offset);
        if (first & mem_u16(dpad_addr)) {
            mem_w16(dpad_addr, first);
            return 0;
        }
        mem_w16(dpad_addr, mem_u16(0x801538F8 + dir_offset));
        return 1;
    }
    u16 first = mem_u16(0x801538F8 + dir_offset);
    if (first & mem_u16(dpad_addr)) {
        mem_w16(dpad_addr, first);
        return 0;
    }
    mem_w16(dpad_addr, mem_u16(0x801538F0 + dir_offset));
    return 1;
}

// N64 0x8013026C: the d-pad bits along the ropes of side w->dir toward any other wrestler (not w, not
// `o`, present, place_action_flags 0x18) past 190 on that side.
// No Mercy: rope_push_targets (0x8011C1C8). The presence test is +0x18 (No Mercy roster_id) != -1 and the
// place test place_action_flags 0x18 (No Mercy location 0x03).
u16 rope_push_targets(const Wrestler *w, const Wrestler *o) {
    u16 bits = 0;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (i == w->slot || i == o->slot || other->roster_id == -1 ||
            !(other->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron)))
            continue;
        const Vec3 &point = other->point_120;
        bool past = false;
        switch (w->dir) {
        case ring_side::Far: past = 190.0 < (f64)point.z; break;
        case ring_side::Right: past = 190.0 < (f64)point.x; break;
        case ring_side::Near: past = (f64)point.z < -190.0; break;
        case ring_side::Left: past = (f64)point.x < -190.0; break;
        default: break;
        }
        if (!past)
            continue;
        switch (w->dir) {
        case ring_side::Far: bits |= point.x < w->point_120.x ? btn::DLeft : btn::DRight; break;
        case ring_side::Right: bits |= w->point_120.z < point.z ? btn::DUp : btn::DDown; break;
        case ring_side::Near: bits |= w->point_120.x < point.x ? btn::DRight : btn::DLeft; break;
        case ring_side::Left: bits |= point.z < w->point_120.z ? btn::DDown : btn::DUp; break;
        default: break;
        }
    }
    return bits;
}

// N64 0x80130488: pushing along the ropes (past 125 from the middle): 0 not pushing out, 1 past the end,
// 2 with someone there (rope_push_targets).
// No Mercy: rope_push_end (0x8011C3E4). No difference found; `o` reaches rope_push_targets only because
// a1 is left holding it.
s32 rope_push_end(const Wrestler *w, const Wrestler *o, u16 dpad) {
    bool out = false;
    if (w->dir == ring_side::Far || w->dir == ring_side::Near) {
        if ((dpad & btn::DLeft) && (f64)w->point_120.x < -125.0)
            out = true;
        else if ((dpad & btn::DRight) && 125.0 < (f64)w->point_120.x)
            out = true;
    } else if (w->dir == ring_side::Right || w->dir == ring_side::Left) {
        if ((dpad & btn::DDown) && (f64)w->point_120.z < -125.0)
            out = true;
        else if ((dpad & btn::DUp) && 125.0 < (f64)w->point_120.z)
            out = true;
    }
    if (!out)
        return 0;
    return (u16)(dpad & rope_push_targets(w, o)) ? 2 : 1;  // ? a1 is not set for this call: it still holds `o`
}

// N64 0x801305B4: 1 when w, of a pair walking along the ropes, runs into a wrestler other than `o` within
// 1024 of straight ahead.
// No Mercy: rope_push_blocked (0x8011C510). The wrestler hit is not checked against 4 (No Mercy returns 1
// for 4 and above); the angle comes from line_xz's fourth word and angle_diff (No Mercy angle_to
// / angle_diff).
s32 rope_push_blocked(Wrestler *w, Wrestler *o) {
    s32 hit = wrestler_probe_contact(w, nullptr, o->slot);
    if (hit == -1)
        return 0;
    if ((u32)hit >= 4)
        VP_UNDECOMPILED("rope_push_blocked: the original does not check the wrestler hit");
    Vec4 line;  // x dx, y the distance, z dz, w the angle (an s32)
    line_xz(&w->point_120, &g_wrestlers[hit].point_120, &line);
    s32 angle;
    std::memcpy(&angle, &line.w, 4);
    return abs_i(angle_diff(w->facing, angle)) < 1024;
}

// N64 0x801385A0: state 0x8A, carrying the opponent on the shoulders.
// No Mercy: state_81_carry (0x80125190).
// - chance_roll kind 12 (No Mercy 10).
// - The carrying mark is +0x72 |= 0x05 (No Mercy action_flags |= 0x140).
// - Step 5's call at frame 1 is apply_damage(rec_c, rec_c, w) (No Mercy apply_damage(rec_c, w)).
// - Step 6's move_event bits are 600 (No Mercy 601).
// - Step 0 records who is carried (0x8015DC20[slot]) and rolls chance_roll kind 12: the lift 7945, or
//   too heavy: state_flags 0x08 and 7959 into step 6.
// - Step 1 follows the carried until the lift ends, then carries (7947).
// - Step 2 (+0x72 bits 0x05 every frame): let go (state_flags 0x01, R pressed or
//   match_play_stopped) drops them (7949); state_flags 0x10 a third wrestler hit the carried
//   one off: off the back (7955) or forward (7957, pose_flags 0x02: a dive from behind sets it) into step 4;
//   0x04 a third wrestler hit the carrier, and the carried one lands behind (7951) into step 5; 0x02 the reversal plays
//   the carried one's style; else carry_walk.
// - Steps 3-6 finish the animation in bounds; step 5 calls apply_damage at anim_frames_left 1.
void state_8A_carry(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 carried_addr = 0x8015DC20 + 4u * (u32)ctx->slot;  // who each slot carries (No Mercy 0x80159280)
    switch ((u32)(s32)w->state_step < 7 ? w->state_step : -1) {
    case 0: {
        mem_w32(carried_addr, (u32)ctx->slot_a);
        s32 anim;
        if (chance_roll(w, o, 12)) {
            w->state_step++;
            anim = 7945;  // the lift onto the shoulders
        } else {
            anim = 7959;  // too heavy: falls back
            w->state_step = 6;
            w->state_flags |= 8;
        }
        wrestler_set_anim(w, anim, 3);
        return;
    }
    case 1:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            wrestler_set_anim(w, 7947, 1);  // carrying
            w->state_flags &= 0xFFEB;
            w->state_step++;
        }
        return;
    case 2: {
        u16 flags = w->state_flags;
        w->hold_flags |= (hold_flags::Holding | hold_flags::BreakUpTarget);  // ? +0x72: No Mercy's action_flags 0x140 (carrying) as bits 0x04 | 0x01
        if ((flags & 1) || (ctx->pressed & btn::R) || match_play_stopped()) {
            w->state_flags |= 1;
            wrestler_set_anim(w, 7949, 1);  // drops them off
            w->state_step++;
        } else if (w->state_flags & 0x10) {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FromBehind) ? 7957 : 7955, 1);  // they come off
            w->state_step = 4;
        } else if (w->state_flags & 4) {
            wrestler_set_anim(w, 7951, 1);  // hit by a third wrestler: the carried one lands behind
            w->state_step = 5;
        } else if (w->state_flags & 2) {
            wrestler_set_anim(w, move_anim_id(o, 1), 1);  // the reversal
        } else {
            s32 carried_slot = mem_s32(carried_addr);
            if ((u32)carried_slot >= 4) VP_UNDECOMPILED("carried slot out of range");  // the original does not check
            carry_walk(w, &g_wrestlers[carried_slot], ctx->buttons);
        }
        return;
    }
    case 3:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 5: {
        s32 carried_slot = mem_s32(carried_addr);
        if ((u32)carried_slot >= 4) VP_UNDECOMPILED("carried slot out of range");  // the original does not check
        state_bounds(w, &g_wrestlers[carried_slot], nullptr, 0);
        if (w->anim_frames_left == 1)
            apply_damage(ctx->rec_c, ctx->rec_c, w);  // No Mercy: apply_damage(rec_c, w)
        move_event(ctx, 512);
        return;
    }
    case 6:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 600);
        return;
    default:
        return;
    }
}

// N64 0x801388D8: state 0x8B, being carried on the shoulders.
// No Mercy: state_82_carried (0x801254C4).
// - The carried mark is +0x72 |= 0x06 (No Mercy action_flags |= 0x180) and is set before pair_follow,
//   which runs before the checks as there.
// - The reversal pair is 104 / 105 (No Mercy 95 / 96); step 4's move_event bits are 31232 as there.
// - Step 0: the carrier failed (its state_flags 0x08): 7960 into step 6, else lifted (7946).
// - Step 1: at the lift's end carried (7948), escape from escape_time kind 6, mash_count reset.
// - Step 2 (+0x72 bits 0x06, following the carrier), by the carrier's state_flags:
//   - 0x01: dropped off (7950).
//   - 0x10: hit by a third wrestler, knocked off (7956) or flipped forward (7958, pose_flags 0x02: from
//     behind, as last set) into step 4, opponent from third_slot.
//   - 0x04: the carrier hit by a third wrestler, landing behind (7952) into step 5.
//   - 0x02: the reversal (own style, pair 104 / 105).
//   - Else recover_tick: when the escape time runs out a ringside ally (role_flags 0x01) makes the
//     carrier let go, anyone else reverses it (carrier state_flags 0x02, move 168); with the control
//     stick pushed (stick_pushed) it stays up (escape back to 0).
void state_8B_carried(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch ((u32)(s32)w->state_step < 7 ? w->state_step : -1) {
    case 0: {
        s32 anim;
        if (o->state_flags & 8) {
            anim = 7960;  // the carrier fails: dropped back down
            w->state_step = 6;
        } else {
            anim = 7946;  // being lifted
            w->state_step++;
        }
        wrestler_set_anim(w, anim, 3);
        return;
    }
    case 1:
        if (w->anim_frames_left <= 0) {
            wrestler_set_anim(w, 7948, 1);  // carried
            w->escape = (s16)escape_time(w, o, 6);  // No Mercy: escape_time(w, o, 6)
            mash_count(w, 0, 0);
            w->state_step++;
        }
        return;
    case 2: {
        w->hold_flags |= (hold_flags::Held | hold_flags::BreakUpTarget);  // ? +0x72: No Mercy's action_flags 0x180 (carried) as bits 0x04 | 0x02
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        u16 carrier_flags = o->state_flags;
        if (carrier_flags & 1) {
            wrestler_set_anim(w, 7950, 1);  // dropped off
            w->state_step++;
        } else if (carrier_flags & 0x10) {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FromBehind) ? 7958 : 7956, 1);  // knocked off / flipped forward
            w->state_step = 4;
            w->opponent = w->third_slot;
        } else if (carrier_flags & 4) {
            wrestler_set_anim(w, 7952, 1);  // the carrier hit: landing behind
            w->state_step = 5;
        } else if (carrier_flags & 2) {
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);  // the reversal pair (No Mercy wrestler_pair_set_state_move)
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->stick_pushed) {
                w->escape = 0;
            } else if (w->role_flags & role_flags::RingsideAlly) {
                o->state_flags |= 1;  // asks the carrier to let go
            } else {
                o->state_flags |= 2;
                wrestler_start_move(w, ctx->slot, 168);
            }
        }
        return;
    }
    case 3:
    case 5:
    case 6:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 31232);
        return;
    default:
        return;
    }
}

// N64 0x80138B5C: carrying, one frame of w's walk with the carried one.
// No Mercy: carry_walk (0x80125748).
// - walk_speed takes (w, 0, 3) (No Mercy (w, 0x10)).
// - The slide is wrestler_slide_with(w, carried->slot, 4.0) (No Mercy calls wrestler_push_apart
//   directly with the same effect).
// - The step vector's y is never written (wrestler_translate reads only x / z).
// - w walks by the d-pad (walk_speed(w, 0, 3); diagonals x 0.707), slides 4.0 past the carried one,
//   stays in bounds.
// - The carried one moves by the same x / z and is kept in bounds against w.
// - A / B (0x8000 / 0x4000) turn both by +34 / -34 a frame.
void carry_walk(Wrestler *w, Wrestler *carried, u16 buttons) {
    Vec3 start = w->pos;  // the original copies pos and facing (16 bytes); only x / z are used
    Vec3 step;
    step.x = 0.0f;
    step.y = 0.0f;  // ? the original leaves step.y unset (stack garbage); wrestler_translate never reads it
    step.z = 0.0f;
    if (buttons & btn::DPad) {
        f32 speed = walk_speed(w, 0, 3);
        if (buttons & btn::DUp)
            step.z = speed;
        if (buttons & btn::DRight)
            step.x = speed;
        if (buttons & btn::DDown)
            step.z = -speed;
        if (buttons & btn::DLeft)
            step.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
        wrestler_translate(w, &step);
    }
    wrestler_slide_with(w, carried->slot, 4.0f);
    keep_in_bounds_self(w, 1.0f, 0, 2);
    step.x = w->pos.x - start.x;
    step.z = w->pos.z - start.z;
    wrestler_translate(carried, &step);
    keep_in_bounds_pair(carried, w, nullptr, 1.0f, 2);
    s32 turn = (buttons & btn::A) ? 0x22 : 0;
    if (buttons & btn::B)
        turn -= 34;
    w->facing = angle_add(w->facing, turn);
    carried->facing = angle_add(carried->facing, turn);
}

// N64 0x80138D30: state 0x53, the grapple attempt.
// No Mercy: state_50_grapple_attempt (0x80125900).
// - No aux_timer reset or count.
// - grapple_flags also takes 0x02 from meter_flags 0x08 and 0x10000000 from the attrs trait (steps 1 and 7).
// - walk_step mode 0 and the opp_distance argument (No Mercy mode 2).
// - No grapple_attempt_double check before the press kind.
// - A hold goes to the next step by wrestler_set_step(w, -1) (No Mercy 3).
// - Weapon release is weapon_release(w) (one argument).
// - Step 7 picks 6976 / 6982 by the trait.
// - Step 8 always plays move_anim_id(w, 0) (No Mercy 11904 unless both in the same place).
// - Steps 0-2: the input history cleared; grapple_flags from the spirit mode (meter_flags 0x04 -> 0x01,
//   0x08 -> 0x02) and the attrs trait (+0x30 bit 0x04 -> 0x10000000); with pose_flags 0x80 the slide
//   and bounds until the animation ends (from the apron, place_action_flags 0x10: then on the apron line,
//   6843); else walking and turning toward the opponent; the press kind: B becomes the strike 34
//   step 1, a hold sets grapple_flags 0x04 and either way the next step.
// - Step 3: drops the weapon, starts the reach.
// - Step 4: turns toward the opponent (34 a frame) up to the hold frame, grapple_attempt_target and
//   grapple_attempt_resolve; off the apron the slide (2) and bounds (not during 6986); a running
//   attempt moves to step 5 after the hold frame; move_event.
// - Step 7 (the grapple out of a crouch, grapple_flags 0x810 plus the spirit bits; 6976, or 6982 with the
//   attrs trait) and 8 (the running grab 0x68 / 0x69 by the side, the move's style) start their
//   animations into step 4.
void state_53_grapple_attempt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch ((u32)(s32)w->state_step < 9 ? w->state_step : -1) {
    case 0:
        input_history_clear(ctx->slot);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->grapple_flags = 0;
        if (w->meter_flags & meter_flags::FinisherMode)
            w->grapple_flags |= grapple_flags::FinisherMode;
        if (w->meter_flags & meter_flags::FinisherTauntBoost)
            w->grapple_flags |= grapple_flags::FinisherTauntBoost;
        // ? attrs (a pointer to the attribute record) +0x30 bit 0x04: a wrestler trait; meaning unknown
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
            w->grapple_flags |= grapple_flags::StrongTrait;
        w->state_step++;
        [[fallthrough]];
    case 2: {
        u16 pose_flags = w->pose_flags;
        if (pose_flags & pose_flags::FromTaunt) {
            if (w->place_action_flags & place_action_flags::OnApron)  // on the apron
                w->pose_flags = pose_flags | pose_flags::ApronLine;
            wrestler_slide(w, 4.0f);
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
            if (w->anim_frames_left <= 0) {
                w->pose_flags &= (u16)~pose_flags::FromTaunt;
                if (w->pose_flags & pose_flags::ApronLine) {
                    apron_line_pos(w, &w->pos);
                    wrestler_set_anim(w, 6843, 2);
                    return;
                }
            }
            if (!(w->pose_flags & pose_flags::FromTaunt)) {
                walk_step(ctx, ctx->buttons, 0, ctx->opp_distance);
                if (!(w->place_action_flags & place_action_flags::OnApron))
                    wrestler_turn_toward(w, ctx->facing_to_opponent, 341, 512);
            }
        } else {
            walk_step(ctx, ctx->buttons, 0, ctx->opp_distance);
            if (!(w->place_action_flags & place_action_flags::OnApron))
                wrestler_turn_toward(w, ctx->facing_to_opponent, 341, 512);
        }
        input_press_kind(ctx->slot, &w->press_kind);
        u8 press = w->press_kind;
        if (press & (press_kind::Held | press_kind::Tapped)) {
            if (press & press_kind::B) {
                wrestler_set_state_now(w, state::Strike);
                w->state_step = 1;
            } else {
                if (press & press_kind::Held)
                    w->grapple_flags |= grapple_flags::Strong;  // strong
                wrestler_set_step(w, -1);  // -1: the next step
            }
        }
        return;
    }
    case 3:
        weapon_release(w);  // drops the weapon (No Mercy weapon_release(w, 0))
        grapple_attempt_start_anim(ctx);
        w->state_step++;
        return;
    case 4: {
        // anim_player[9]: the hold frame (No Mercy's AP_HOLD_FRAME)
        if (!(w->grapple_flags & (grapple_flags::Grab | grapple_flags::FromApron | grapple_flags::Running)) &&
            !((s32)w->anim_player[9] < (s32)w->anim_frame))
            wrestler_turn_toward(w, ctx->facing_to_opponent, 34, 0);
        s32 target = grapple_attempt_target(w);
        if (target != -1) {
            if ((u32)target >= 4) VP_UNDECOMPILED("grapple target out of range");  // the original does not check
            if (grapple_attempt_resolve(w, &g_wrestlers[target]))
                return;
        }
        if (!(w->place_action_flags & place_action_flags::OnApron)) {
            wrestler_slide(w, 2.0f);
            if (w->anim_id != 6986)  // no bounds during 6986 (No Mercy: the reach over the barrier)
                keep_in_bounds_self(w, 1.0f, 0, 2);
        }
        if ((w->grapple_flags & grapple_flags::Running) && (s32)w->anim_player[9] < (s32)w->anim_frame)
            w->state_step++;
        move_event(ctx, 0);
        return;
    }
    case 5:
        wrestler_slide(w, 2.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 7: {
        w->grapple_flags = (grapple_flags::Lockup | grapple_flags::FromCrouch);
        if (w->meter_flags & meter_flags::FinisherMode)
            w->grapple_flags |= (grapple_flags::Strong | grapple_flags::FinisherMode);
        if (w->meter_flags & meter_flags::FinisherTauntBoost)
            w->grapple_flags |= (grapple_flags::Strong | grapple_flags::FinisherTauntBoost);
        s32 anim;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {  // ? the attrs trait, as in step 1
            w->grapple_flags |= grapple_flags::StrongTrait;
            anim = 6982;
        } else {
            anim = 6976;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = 4;
        return;
    }
    case 8: {
        u32 relative = relative_position(w, ctx->rec_a);  // No Mercy: relative_position
        wrestler_start_move(w, ctx->slot, ((relative & 8) ? 0x69 : 0) | 0x68);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->grapple_flags = (grapple_flags::Lockup | grapple_flags::Running);
        w->state_step = 4;
        return;
    }
    default:
        return;
    }
}

// N64 0x801391B0: what the attacker plays when a grapple attempt starts.
// No Mercy: grapple_attempt_start_anim (0x80125D44).
// - The grab of a whipped runner is skipped under the attrs trait; its move numbers are
//   102 / 90 / 98 / 86 / 94 (No Mercy 94 / 88 / 92 / 86 / 90).
// - There is no grab of an unwhipped runner coming head-on (No Mercy: facings 1821 or more apart, 86 / 88).
// - grapple_attempt_plain_reach is a new early return.
// - The reach base is picked by the trait with + 4 for grapple_flags 0x03 (No Mercy 11896 for 0x01 else
//   11892).
// In order:
// - From the apron (place_action_flags 0x10): grapple_flags 0x20, on the apron line, 6987 (6988 strong).
// - Without the attrs trait (+0x30 bit 0x04), at a running opponent (place_action_flags 0x800) in the same place
//   (place_action_flags 0x68 shared: ring, floor or raised place) whipped or reversed at the ropes (run_flags
//   0x220): grapple_flags 0x08 and the grab move 102 (grapple_flags 0x400000), strong 90 / 98, weak 86 / 94 (the
//   second with run_flags 0x40), played in its style.
// - Else 6986 when grapple_attempt_from_floor says so.
// - Nothing when grapple_attempt_plain_reach (which plays 6974 itself under the trait) does.
// - Else the reach 6974 (6980 with the trait), + 4 with grapple_flags 0x03, + 1 strong.
void grapple_attempt_start_anim(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u16 own_flags = w->place_action_flags;
    if (own_flags & place_action_flags::OnApron) {
        w->grapple_flags |= grapple_flags::FromApron;
        apron_line_pos(w, &w->pos);
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::Strong) ? 6988 : 6987, 2);
        return;
    }
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {  // ? the attrs trait (see state_53_grapple_attempt)
        Wrestler *runner = ctx->rec_a;
        u16 runner_flags = runner->place_action_flags;
        if ((runner_flags & place_action_flags::Running) &&
            (own_flags & runner_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) &&
            (runner->run_flags & (run_flags::Whipped | run_flags::RopeReversal))) {
            w->grapple_flags |= grapple_flags::Grab;
            u32 flags = w->grapple_flags;
            s32 move;
            if (flags & grapple_flags::FinisherCalled) {
                move = 102;
            } else if (flags & grapple_flags::Strong) {
                move = (ctx->rec_a->run_flags & run_flags::StrongWhip) ? 98 : 90;
            } else {
                move = (ctx->rec_a->run_flags & run_flags::StrongWhip) ? 94 : 86;
            }
            wrestler_start_move(w, w->slot, move);
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
            return;
        }
    }
    if (grapple_attempt_from_floor(ctx)) {
        wrestler_set_anim(w, 6986, 3);
        return;
    }
    if (grapple_attempt_plain_reach(ctx))
        return;
    s32 anim = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) ? 6980 : 6974;
    u32 flags = w->grapple_flags;
    if (flags & (grapple_flags::FinisherMode | grapple_flags::FinisherTauntBoost))
        anim += 4;
    anim += (flags & grapple_flags::Strong) ? 1 : 0;
    wrestler_set_anim(w, anim, 3);
}

// N64 0x801395BC: the wrestler a grapple attempt reaches this frame (-1 none), inside the window
// anim_player[8]..[9].
// No Mercy: grapple_attempt_target (0x80126384).
// - hit_candidates takes (w, 0, out) (No Mercy's hit_candidates has four arguments) and fills 4
//   entries; no skip of candidates >= 100.
// - The joints and the table differ (100-byte records at 0x801758E0, No Mercy 112 at 0x8016B728).
// - The floor-reach test is w place_action_flags 0x20 with the target's 0x48 and has no skip of a ladder
//   climber; the hand-reach test has no ladder skip either.
// - The point ahead keeps point_at_offset's y (No Mercy sets it to the right hand's y, here the y is
//   unused by the distance test).
// - No cage-wall height (320) test.
// Candidates from hit_candidates (up to 4, -1 ended):
// - A grab (grapple_flags 0x08): any within 90 of point_120 and within 227 of straight ahead.
// - A running reach (0x40): the move's three joints (move +13..+15) against the target's point_120
//   by the summed radii (0x801758E0 table, 100 bytes a slot).
// - Else, from the floor (w place_action_flags 0x20) at a target in the ring or on a raised place (0x48): joints
//   17 / 19 at 45; or from the apron (grapple_flags 0x20): joints 17 / 18 at 35.
// - Otherwise a point ahead of the body by the distance from it to joint 9 less half the distance
//   between joints 9 and 17 (No Mercy: the right and left hands), against the target's joint 3
//   (radius +0x0C + half) and point_120 (radius +0x04 x 0.8 + half).
s32 grapple_attempt_target(Wrestler *w) {
    s32 frame = w->anim_frame;
    if (frame < (s32)w->anim_player[8])
        return -1;
    if ((s32)w->anim_player[9] < frame)
        return -1;
    s32 candidates[4];
    hit_candidates(w, 0, candidates);  // No Mercy: hit_candidates
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Grab) {
        for (s32 i = 0; candidates[i] != -1; i++) {
            s32 target = candidates[i];
            if ((u32)target >= 4) VP_UNDECOMPILED("candidate out of range");  // the original does not check
            Vec4 out;
            if (!vec_xz_within(&w->point_120, &g_wrestlers[target].point_120, 90.0f, &out))
                continue;
            s32 angle;  // out +0x0C holds the angle as an s32 (trunc.w.d stored raw)
            std::memcpy(&angle, &out.w, 4);
            if (abs_i(angle_diff(w->facing, angle)) < 227)  // No Mercy: angle_diff
                return target;
        }
        return -1;
    }
    if (flags & grapple_flags::Running) {
        for (s32 i = 0; candidates[i] != -1; i++) {
            s32 target = candidates[i];
            if ((u32)target >= 4) VP_UNDECOMPILED("candidate out of range");  // the original does not check
            for (s32 k = 0; k < 3; k++) {
                s32 joint = mem_s8(w->move + 13 + k);
                // the slot's joint radii (0x801758E0 + 100 * slot, f32 by joint); +0x04 is joint 1's
                f32 limit = mem_f32(A_JOINT_RADIUS_1BASED + 100u * (u32)(s32)w->slot + 4u * (u32)joint) +
                            mem_f32(A_JOINT_RADIUS + 100u * (u32)target);
                // the joint's position (16-byte records from +0xB8)
                const Vec3 *joint_pos = (const Vec3 *)&wf<f32>(w, 0xB8 + 16 * joint);
                if (vec_xz_within(joint_pos, &g_wrestlers[target].point_120, limit, nullptr))
                    return target;
            }
        }
        return -1;
    }
    if (candidates[0] == -1)
        return -1;
    const Vec3 *joint9 = (const Vec3 *)&wf<f32>(w, 0x148);   // joint 9 (No Mercy: the right hand)
    const Vec3 *joint17 = (const Vec3 *)&wf<f32>(w, 0x1C8);  // joint 17 (No Mercy: the left hand)
    const Vec3 *joint18 = (const Vec3 *)&wf<f32>(w, 0x1D8);  // joint 18
    const Vec3 *joint19 = (const Vec3 *)&wf<f32>(w, 0x1E8);  // joint 19
    for (s32 i = 0; candidates[i] != -1; i++) {
        s32 target = candidates[i];
        if ((u32)target >= 4) VP_UNDECOMPILED("candidate out of range");  // the original does not check
        Wrestler *o = &g_wrestlers[target];
        // the original copies the two joints (16 bytes each) to the stack per candidate; same values
        const Vec3 *first, *second;
        f32 reach;
        bool two_joints = false;
        if ((w->place_action_flags & place_action_flags::OnFloor) && (o->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace))) {
            first = joint17;
            second = joint19;
            reach = 45.0f;
            two_joints = true;
        } else if (w->grapple_flags & grapple_flags::FromApron) {
            first = joint17;
            second = joint18;
            reach = 35.0f;
            two_joints = true;
        }
        if (two_joints) {
            if (vec_xz_within(first, &o->point_120, reach, nullptr))
                return target;
            if (vec_xz_within(second, &o->point_120, reach, nullptr))
                return target;
            continue;
        }
        f32 half_span = (f32)((f64)line_xz(joint17, joint9, nullptr) * 0.5);
        f32 ahead = line_xz(joint9, &w->point_120, nullptr) - half_span;
        Vec3 offset;
        offset.x = 0.0f;
        offset.y = 0.0f;  // ? the original leaves offset.y unset; point_at_offset reads only x / z
        offset.z = ahead;
        Vec3 point;
        point_at_offset(&w->point_120, &offset, w->facing, &point);
        // ? point.y is whatever point_at_offset leaves; vec_xz_within measures x / z only
        f32 limit = mem_f32(0x801758EC + 100u * (u32)target) + half_span;
        if (vec_xz_within(&point, (const Vec3 *)&wf<f32>(o, 0xE8), limit, nullptr))  // the target's joint 3
            return target;
        limit = (f32)((f64)mem_f32(A_JOINT_RADIUS + 100u * (u32)target) * 0.8 + (f64)half_span);
        if (vec_xz_within(&point, &o->point_120, limit, nullptr))
            return target;
    }
    return -1;
}

// N64 0x80139AD4: what a grapple attempt that reached `def` does; 1 when it started the grapple (or the
// catch); 0 when nothing came of it, but also after the deflections, the yank down and the trait's throws.
// No Mercy: grapple_attempt_resolve (0x801269DC).
// - The refusal tests are place_action_flags 0x200 and +0x72 (No Mercy action_flags / stay_flags).
// - The airborne catch also needs no attrs trait.
// - The grab pair has no three-way 0x1000 branch and is skipped under the trait.
// - The evade window is 2 / 4 frames by the trait and strong (No Mercy 4) and has no running counter
//   with move 90.
// - The 0x80000 strong-pair lock and the trait's special throws (states 121 and 48 set on the
//   defender) are new.
// - The running attempt grapples only a defender with the same place_action_flags 0x78 zone bits and not
//   frame_flags 0x01 / place_action_flags 0x10.
// In order:
// - From behind (relative_position bit 0x08) grapple_flags 0x80. A defender in 27 loses 10 spirit.
// - Nothing on place_action_flags 0x200, or +0x72 bits 0x03 without 0x10; the defender drops its weapon.
// - A defender on the turnbuckle (act_flags 0x0F), climbing to it (151 step 3) or diving (130-134
//   without place_action_flags 0x01): caught
//   (145 / 146; grapple_flags 0x8000000 with act_flags 0x02) when the attacker is in the ring (place_action_flags
//   0x08), not running and without the attrs trait.
// - A grab (grapple_flags 0x08) without the trait: 100 / 101 unless from behind.
// - Not rear and not role_flags 0x01: the evade 116 in the same place within count_timer 2 (4 with the
//   trait and strong) deflects (117 / 118), as does timed press kind 3 (not on 85).
// - Two attempts meeting (def in 0x53 step 4 before frame 3) or timed press kind 4 (not on 85) take
//   grapple_flags 0x200000 into grapple_start_pair.
// - Then: a busy defender (place_action_flags 0x01, not 85) refuses; 138 refuses; 55 with frame_flags 0x08 in
//   the ring: 67 / 68; 85 with grapple_flags 0x200000 refuses.
// - From the floor at the apron: grapple.
// - The strong-pair lock (grapple_flags 0x80000, bonus_flags 0x08) between two healthy (151+) wrestlers
//   sharing attrs +0x34 bit 0x10, the defender in its own attempt window.
// - The double team (no trait).
// - With the trait the special throws (121 with hit_flags 0x80400 / 0x80800, or 48 with move +17 =
//   2 / 3 and hit_flags 0xC0000 / 0x8C0000).
// - Else grapple_start_pair, a running attempt only at a defender in the same zone.
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def) {
    if (relative_position(att, def) & 8)  // No Mercy: relative_position
        att->grapple_flags |= grapple_flags::Rear;
    if (def->state == state::Taunt)  // 0x1B, caught taunting
        wrestler_add_spirit(def, -10);
    if (def->place_action_flags & place_action_flags::Down)
        return 0;
    u8 hold_flags = def->hold_flags;  // ? +0x72: No Mercy's action_flags 0x40 / 0x80 / 0x200 as 0x01 / 0x02 / 0x10
    if ((hold_flags & hold_flags::InHold) && !(hold_flags & hold_flags::RearHold))
        return 0;
    weapon_release(def);  // drops the weapon
    // the state word: +0x20 state and +0x22 state_step read as one 32-bit word
    u32 state_word = (u32)(u16)def->state << 16 | (u16)def->state_step;
    if ((def->act_flags & (act_flags::Climbing | act_flags::Perched | act_flags::ClimbingDown | act_flags::Taunting)) ||
        state_word == 0x00970003 ||
        (!(def->place_action_flags & place_action_flags::Busy) && ((u32)(u16)def->state - (u32)state::TurnbuckleDiveMoves256And257) < 5)) {
        // the defender on the turnbuckle, climbing to it (151 step 3) or diving (130-134)
        if (!(att->place_action_flags & place_action_flags::InRing))
            return 0;
        if (att->grapple_flags & grapple_flags::Running)
            return 0;
        if (mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)  // ? the attrs trait
            return 0;
        att->grapple_flags = (def->act_flags & act_flags::Perched) ? (u32)grapple_flags::CatchInPlace : 0;
        wrestler_pair_set_state_move(att, state::CatchFlyerAttacker, def, state::CatchFlyerDefender);  // (No Mercy 0x88 / 0x89)
        return 1;
    }
    if (!(mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (att->grapple_flags & grapple_flags::Grab)) {
        if (att->grapple_flags & grapple_flags::Rear)
            return 0;
        wrestler_pair_set_state_move(att, state::CatchWhippedRunnerAttacker, def, state::CatchWhippedRunnerDefender);  // the grab pair (No Mercy 0x5B / 0x5C)
        return 1;
    }
    s32 def_state;
    if (!(def->role_flags & role_flags::RingsideAlly)) {
        u32 flags = att->grapple_flags;
        if (!(flags & grapple_flags::Rear)) {
            if (def->state == state::GrappleEvade) {  // (No Mercy's 0x6B)
                if (!(att->place_action_flags & def->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
                    return 0;
                s32 window = 2;
                if ((mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (flags & grapple_flags::Strong))
                    window = 4;
                if (window < (s16)def->count_timer)
                    return 0;
                wrestler_pair_set_state_move(def, state::GrappleDeflectAttacker, att, state::GrappleDeflectDefender);  // (No Mercy 0x6C / 0x6D)
                return 0;
            }
            if (def->state != state::LockupDefender && timed_press_check(def, 0, 0, 3)) {
                wrestler_pair_set_state_move(def, state::GrappleDeflectAttacker, att, state::GrappleDeflectDefender);
                return 0;
            }
        }
        if (!(def->role_flags & role_flags::RingsideAlly)) {
            u32 flags_reread = att->grapple_flags;
            if (!(flags_reread & (grapple_flags::Running | grapple_flags::Rear)) &&
                (att->place_action_flags & def->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace))) {
                if (def->state == state::GrappleAttempt && def->state_step == 4 && def->anim_frame < 3) {  // both attempting
                    att->grapple_flags = flags_reread | grapple_flags::Clash;
                    grapple_start_pair(att, def);  // No Mercy: grapple_start_pair
                    return 1;
                }
                if (timed_press_check(def, 0, 0, 4)) {
                    def_state = def->state;
                    if (def_state != state::LockupDefender) {
                        att->grapple_flags |= grapple_flags::Clash;
                        grapple_start_pair(att, def);
                        return 1;
                    }
                    goto checks;
                }
            }
        }
    }
    def_state = def->state;
    if (def_state != state::LockupDefender) {
        if (def->place_action_flags & place_action_flags::Busy)
            return 0;
        def_state = def->state;
    }
checks:
    if (def_state == state::CarryAttacker)
        return 0;
    if (def_state == state::HeldUpsideDown) {
        if (!(att->place_action_flags & def->place_action_flags & place_action_flags::InRing))
            return 0;
        if (att->grapple_flags & grapple_flags::Running)
            return 0;
        if (def->frame_flags & frame_flags::HeldUpsideDown)
            wrestler_pair_set_state_move(att, state::YankDownAttacker, def, state::YankDownDefender);  // No Mercy: the yank down 0x40 / 0x41
        return 0;
    }
    if (def_state == state::LockupDefender && (def->grapple_flags & grapple_flags::Clash))
        return 0;
    if ((att->place_action_flags & place_action_flags::OnFloor) && (def->place_action_flags & place_action_flags::OnApron) && def->state != state::LockupDefender &&
        !(att->grapple_flags & grapple_flags::Running)) {
        grapple_start_pair(att, def);  // from the floor at the apron
        return 1;
    }
    if (!((att->role_flags | def->role_flags) & role_flags::RingsideAlly) &&
        !((mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) | mem_u32(def->attrs + offsetof(WrestlerAttrs, traits))) & trait::StyleShoot) &&
        (mem_u32(att->attrs + offsetof(WrestlerAttrs, has_move_a)) & mem_u32(def->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x10)) {  // ? attrs +0x34 bit 0x10
        u32 att_flags = att->grapple_flags;
        if (!(att_flags & grapple_flags::Running) &&
            !((att->bonus_flags | def->bonus_flags) & bonus_flags::LockupStruggleUsed) &&
            att->health >= 151 && def->health >= 151 &&
            ((u32)(u16)def->state << 16 | (u16)def->state_step) == 0x00530004 &&  // def in 0x53 step 4
            (att->place_action_flags & def->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace)) &&
            !(att_flags & (grapple_flags::Grab | grapple_flags::Rear)) && !(def->grapple_flags & grapple_flags::Grab) &&
            !((s32)def->anim_frame < (s32)def->anim_player[8] - 2) &&
            !((s32)def->anim_player[9] < (s32)def->anim_frame)) {
            att->grapple_flags = att_flags | grapple_flags::LockupStruggle;
            att->bonus_flags |= bonus_flags::LockupStruggleUsed;
            grapple_start_pair(att, def);
            return 1;
        }
    }
    bool trait;
    if (!(att->role_flags & role_flags::RingsideAlly) && !(att->grapple_flags & grapple_flags::Running)) {
        trait = (mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) != 0;
        if (!trait && grapple_double_team_check(att, def))
            return 1;
        if (!trait)
            trait = (mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) != 0;
    } else {
        trait = (mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) != 0;
    }
    if (trait) {
        if (def->state == state::LockupDefender)
            return 0;
        bool special = false;
        if (att->place_action_flags & place_action_flags::InRing) {
            u16 def_flags = def->place_action_flags;
            if (def_flags & place_action_flags::OnApron) {
                wrestler_set_state_free(def, state::KnockedOverTopRope);
                def->hit_flags = (att->grapple_flags & grapple_flags::Strong) ? (hit_flags::NoDamage | hit_flags::OffApronByRunner)
                                                                   : (hit_flags::NoDamage | hit_flags::OffApron);
                def->opponent = att->slot;
                def->pair_other = att->slot;
                return 0;
            }
            if (def_flags & place_action_flags::RaisedPlace)
                special = true;
        }
        if (!special && (att->place_action_flags & place_action_flags::RaisedPlace) && (def->place_action_flags & place_action_flags::InRing))
            special = true;
        if (special) {
            mem_w8(att->move + 17, (att->grapple_flags & grapple_flags::Strong) ? 3 : 2);  // ? the move record's +0x11 byte
            def->hit_flags = (hit_flags::MoveReaction | hit_flags::NoDamage);
            if (att->grapple_flags & grapple_flags::Rear)
                def->hit_flags = (hit_flags::FromBehind | hit_flags::MoveReaction | hit_flags::NoDamage);
            def->strike_flags = 0;
            def->opponent = att->slot;
            def->pair_other = att->slot;
            wrestler_set_state_free(def, state::KnockedDown);
            return 0;
        }
    }
    if (def->state == state::LockupDefender)
        return 0;
    if (att->grapple_flags & grapple_flags::Running) {  // a running attempt
        if (def->frame_flags & frame_flags::CornerSlumped)
            return 0;
        if (def->place_action_flags & place_action_flags::OnApron)
            return 0;
        if ((att->place_action_flags & place_action_flags::AnyPlace) != (def->place_action_flags & place_action_flags::AnyPlace))
            return 0;
    }
    grapple_start_pair(att, def);
    return 1;
}

// N64 0x8013A584: a double-team grapple; 1 when started.
// No Mercy: grapple_double_team_check (0x8012712C).
// - The place test is place_action_flags 0x68 (No Mercy location 0x3C5) and is made first.
// - The attrs trait on the lead or the attacker blocks it (new).
// When the defender is locked up (state 0x55, its grapple_flags 0x800, count_timer under 11) in the same
// place as both (place_action_flags 0x68 shared by the three) and neither its opponent nor the attacker has the
// attrs trait (+0x30 bit 0x04), the defender's opponent leads it:
// - 0x1000 when neither holds grapple_flags 0x80;
// - 0x4000 when one does;
// - 0x2000 when both do.
s32 grapple_double_team_check(Wrestler *att, Wrestler *def) {
    s32 lead_slot = def->opponent;
    if ((u32)lead_slot >= 4) VP_UNDECOMPILED("defender's opponent out of range");  // the original does not check
    Wrestler *lead = &g_wrestlers[lead_slot];
    if (!(def->place_action_flags & lead->place_action_flags & att->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
        return 0;
    if (mem_u32(lead->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)  // ? the attrs trait
        return 0;
    if (mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
        return 0;
    if (def->state != state::LockupDefender)
        return 0;
    if (!(def->grapple_flags & grapple_flags::Lockup))
        return 0;
    if (!((s16)def->count_timer < 11))
        return 0;
    s32 kind;
    if (lead->grapple_flags & grapple_flags::Rear)
        kind = (att->grapple_flags & grapple_flags::Rear) ? grapple_flags::DoubleTeamBothRear : grapple_flags::DoubleTeamOneRear;
    else
        kind = (att->grapple_flags & grapple_flags::Rear) ? grapple_flags::DoubleTeamOneRear : grapple_flags::DoubleTeamFront;
    double_team_grapple_start(lead, att, def, kind);
    return 1;
}

// N64 0x8013A690: sets three wrestlers on a double-team: `lead` leads (0x8C), `partner` joins (0x8D),
// `victim` takes it (0x8E).
// No Mercy: double_team_grapple_start (0x80127214). The states are 0x8C / 0x8D / 0x8E (No Mercy
// 0x83 / 0x84 / 0x85); otherwise no difference found (place_action_flags bit 0x01 is No Mercy's action_flags 0x01).
// - Each attacker's side (grapple_flags 0x8000 / 0x10000) by which way it faces of the other.
// - `kind` the move's grapple_flags bit.
// - The slots of the three cross-linked.
void double_team_grapple_start(Wrestler *lead, Wrestler *partner, Wrestler *victim, u16 kind) {
    if (angle_diff(lead->facing, partner->facing) >= 0) {  // No Mercy's angle_diff
        lead->grapple_flags |= grapple_flags::DoubleTeamSide0;
        partner->grapple_flags |= grapple_flags::DoubleTeamSide1;
    } else {
        lead->grapple_flags |= grapple_flags::DoubleTeamSide1;
        partner->grapple_flags |= grapple_flags::DoubleTeamSide0;
    }
    wrestler_set_state_free(lead, state::DoubleTeamFirstAttacker);  // the leading attacker
    wrestler_set_state_free(partner, state::DoubleTeamPartner);
    wrestler_set_state_free(victim, state::DoubleTeamVictim);
    lead->place_action_flags |= place_action_flags::Busy;
    lead->update_flags |= (update_flags::Updated | update_flags::PairLeader);
    partner->place_action_flags |= place_action_flags::Busy;
    partner->update_flags |= update_flags::Updated;
    victim->place_action_flags |= place_action_flags::Busy;
    victim->update_flags |= update_flags::Updated;
    lead->grapple_flags |= (partner->grapple_flags & grapple_flags::Strong) | kind;
    lead->pair_slot = partner->slot;
    lead->pair_slot2 = victim->slot;  // No Mercy's pair_slot2
    lead->opponent = victim->slot;
    lead->third_slot = partner->slot;
    partner->opponent = victim->slot;
    partner->third_slot = lead->slot;
    partner->grapple_flags = (partner->grapple_flags & (grapple_flags::DoubleTeamSide0 | grapple_flags::DoubleTeamSide1 | grapple_flags::Rear)) |
                       (lead->grapple_flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear |
                                         grapple_flags::DoubleTeamOneRear));
    victim->opponent = lead->slot;
    victim->pair_other = lead->slot;
    victim->third_slot = partner->slot;
}

// N64 0x8013A80C: the lock-up's attacker (state 0x54).
// No Mercy: state_51_grapple_attacker (0x80127390).
// - Step 1 has no running / whipped shortcut to step 4 (No Mercy: grapple_flags 0x240 / 0x140).
// - Step 2 has the attrs bit 0x04 + rear-hold skip to step 3, and its pair record keeps only the
//   distance (+4) and the angle (+0xC) (No Mercy zeroes +0 / +4 and writes +8 and +0x10).
// - The corner move bit is in the move's +0x1C (No Mercy +0x20).
// - The clash is one call apply_damage(w, opponent, w) (No Mercy hit_move_copy then apply_damage).
// - The walk round plays the one animation 7049 and only clears scratch_flags bit 0x01 (No Mercy
//   picks front / rear and toggles scratch_flags 0x04 / 0x08), and always ends in the rear hold
//   (grapple_flags |= 0x80, 7006; No Mercy swaps front / rear) with the time limit set before the
//   animation.
// The steps:
// - Step 0 starts the pose (grapple_anim_attacker).
// - Step 1 slides into place, then step 2 (8 for a clash, grapple_flags 0x200000).
// - Step 2: with the attribute bit (trait StyleShoot) in a rear hold (grapple_flags 0x80) straight on
//   to step 3; else sets up the pair record once (distance 73.5 front / 53.5 rear, the pair angle),
//   walks (grapple_walk) and runs the clock (grapple_timer: 1 a press, step 3; 2 the time-out,
//   step 7 with state_flags 0x01).
// - Steps 3-4 read the move (lockup_input): 2 back to step 2; 3 the reversal (state_flags 0x04, the
//   opponent's style animation); 4 the walk round (step 10); 1 both
//   states already set; 0 a move: on a corner-slumped
//   opponent (grapple_flags 0x100 and the move's +0x1C bit 0x100000) 7400 / 7402 (rear) first and step 5
//   waits, then step 6 starts the move's animation and state 0x58.
// - Step 7 follows the pair until the break animation ends, then 7838 (grapple_flags 0x200; step 9:
//   move_event 0x200) or the end pose.
// - Step 8 the clash: damage from the generic move 0, then 7007.
// - Steps 10-11 the walk round (7049), then 7006 in the rear hold, back to step 2 with a fresh time
//   limit.
void state_54_grapple_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::InMove;
    switch (w->state_step) {
    case 0:
        w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal |
                             reversal_flags::ReversalTried);
        grapple_anim_attacker(w, ctx->rec_a);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        if (!lockup_slide_in(ctx))
            return;
        if (w->grapple_flags & grapple_flags::Clash)
            w->state_step = 8;  // the clash
        else
            w->state_step = w->state_step + 1;
        return;
    case 2: {
        // ? attrs (+0x2C4) is used as a pointer here: bit 0x04 of the word at +0x30 of what it points to
        if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (w->grapple_flags & grapple_flags::Rear)) {
            w->state_step = w->state_step + 1;
            return;
        }
        if (!(w->scratch_flags & 1)) {
            w->scratch_flags |= 1;
            // the pair record of this slot (16 bytes at 0x8015DC30, No Mercy's g_grapple_pairs)
            u32 rec = 0x8015DC30 + 16 * (u32)ctx->slot;
            mem_wf32(rec + 4, (w->grapple_flags & grapple_flags::Rear) ? 53.5f : 73.5f);  // the pair distance
            mem_w32(rec + 12, (u32)angle_add(w->facing, 2048));    // the pair angle
            w->aux_timer = 0;
        }
        grapple_walk(ctx, 0x8015DC30 + 16 * (u32)ctx->slot);
        s32 timer_result = grapple_timer(ctx);
        if (timer_result == 0)
            return;
        if (timer_result == 1) {
            w->state_step = w->state_step + 1;
        } else if (timer_result == 2) {
            w->state_flags |= 1;
            w->state_step = 7;
        }
        return;
    }
    case 3:
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 4: {
        w->state_flags |= 2;
        s32 choice = lockup_input(ctx);
        if (choice) {
            if (choice == 2) {
                w->state_flags &= 0xFFFD;
                w->state_step = w->state_step - 2;
            }
            if (choice == 3) {
                w->state_flags |= 4;
                wrestler_set_anim(w, move_anim_id(ctx->rec_a, 1), 1);
            }
            if (choice == 4) {
                w->state_flags |= 8;
                w->state_step = 10;
            }
            return;
        }
        if ((w->grapple_flags & grapple_flags::CornerSlumped) && (mem_u32(w->move + 0x1C) & 0x100000)) {
            wrestler_set_anim(w, (w->grapple_flags & grapple_flags::Rear) ? 7402 : 7400, 1);
            w->state_step = w->state_step + 1;
        } else {
            w->state_step = 6;
        }
        return;
    }
    case 5:
        if (w->anim_frames_left != 1)
            return;
        w->state_step = w->state_step + 1;
        return;
    case 6:
        wrestler_set_anim(w, move_anim_id(w, 0), (w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::Rear)) ? 1 : 3);
        wrestler_set_state(w, state::MoveAttacker);
        return;
    case 7:
        if (!(w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))
            pair_follow(w, ctx->rec_a, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_unpair(w);
        if (w->grapple_flags & grapple_flags::DefenderOnApron) {
            wrestler_set_anim(w, 7838, 3);
            w->state_step = 9;
        } else {
            wrestler_settle_pose(w);
        }
        return;
    case 8:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 0);
        apply_damage(w, ctx->rec_a, w);  // the clash's damage (No Mercy: hit_move_copy + apply_damage)
        anim_end_apply(w);
        wrestler_set_anim(w, 7007, 1);
        return;
    case 9:
        move_event(ctx, 0x200);
        return;
    case 10:
        wrestler_set_anim(w, 7049, 2);
        w->state_flags &= 0xFFF5;
        w->scratch_flags &= 0xFFFE;
        w->state_step = w->state_step + 1;
        return;
    case 11:
        pair_follow(w, ctx->rec_a, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w->grapple_flags |= grapple_flags::Rear;
        w->count_timer = (u16)lockup_time_limit(w, ctx->rec_a);
        wrestler_set_anim(w, 7006, 1);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x8013AD34: the lock-up's defender (state 0x55), following the attacker's steps.
// No Mercy: state_52_grapple_defender (0x801278C4). Otherwise the same, with this game's states and
// ids.
// - The corner move bit is in the attacker's move +0x1C (No Mercy +0x20).
// - Steps 9 and 10 play the fixed 7050 (mode 2) and 7007 (No Mercy the attacker's animation + 1,
//   mode 3 then 1).
// The steps:
// - Step 0 the pose (grapple_defender_anim).
// - Step 1 the defender's input (grapple_defender_input), the slide in, then step 2 (8 for a clash).
// - Step 2 the input, the pair bounds in a lock-up (grapple_flags 0x800), the attacker's state_flags: 0x01
//   its break animation + 1 (step 7), 0x08 the walk round (step 9), 0x02 step 4.
// - Step 4 when the attacker has its move: a reversal (0x04) swaps the pair into 0x58 / 0x59 with
//   the defender leading; else on a corner move 7401 / 7403 (step 5 waits) or step 6: the attacker's
//   style + 1 and state 0x59.
// - Step 7 follows the pair and move_event.
// - Step 8 the clash's end: the defender takes the rear hold (7006) as the new attacker, sides
//   swapped, time limit 210 / 150.
// - Steps 9-10 the walk round (7050, then 7007).
void state_55_grapple_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::InMove;
    switch (w->state_step) {
    case 0:
        w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal |
                             reversal_flags::ReversalTried);
        grapple_defender_anim(w, ctx->rec_a);
        w->count_timer = 0;
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        grapple_defender_input(w, ctx->rec_a, ctx->pressed);
        w->count_timer = (u16)(w->count_timer + 1);
        if (!lockup_slide_in_defender(w, ctx->rec_a))
            return;
        if (ctx->rec_a->grapple_flags & grapple_flags::Clash)
            w->state_step = 8;
        else
            w->state_step = w->state_step + 1;
        return;
    case 2: {
        if (ctx->rec_a->grapple_flags & grapple_flags::Lockup)
            w->wall_dirs = keep_in_bounds_pair(w, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
        grapple_defender_input(w, ctx->rec_a, ctx->pressed);
        w->count_timer = (u16)(w->count_timer + 1);
        if (ctx->rec_a->state_flags & 1) {
            wrestler_set_anim(w, ctx->rec_a->anim_id + 1, 1);
            w->state_step = 7;
        }
        u16 att_state_flags = ctx->rec_a->state_flags;
        if (att_state_flags & 8)
            w->state_step = 9;
        else if (att_state_flags & 2)
            wrestler_set_step(w, 4);
        return;
    }
    case 3:
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 4: {
        Wrestler *att = ctx->rec_a;
        if (att->state == state::LockupAttacker && !(att->state_flags & 2)) {  // the attacker still in the lock-up
            w->state_step = w->state_step - 2;
            return;
        }
        if (ctx->rec_a->state_flags & 4) {
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_state(w, state::MoveAttacker);
            wrestler_set_state(ctx->rec_a, state::MoveDefender);
            wrestler_unpair(ctx->rec_a);
            w->update_flags |= update_flags::PairLeader;
            w->pair_slot = ctx->slot_a;
            ctx->rec_a->pair_other = ctx->slot;
            w->grapple_flags = ctx->rec_a->grapple_flags;
            return;
        }
        att = ctx->rec_a;
        if ((att->grapple_flags & grapple_flags::CornerSlumped) && (mem_u32(att->move + 0x1C) & 0x100000)) {
            wrestler_set_anim(w, (att->grapple_flags & grapple_flags::Rear) ? 7403 : 7401, 1);
            w->state_step = w->state_step + 1;
        } else {
            w->state_step = 6;
        }
        return;
    }
    case 5:
        if (w->anim_frames_left != 1)
            return;
        w->state_step = w->state_step + 1;
        return;
    case 6:
        wrestler_set_anim(w, move_anim_id(ctx->rec_a, 1),
                          (ctx->rec_a->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::Rear)) ? 1 : 3);
        wrestler_set_state(w, state::MoveDefender);
        return;
    case 7:
        if (!(ctx->rec_a->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))
            pair_follow(w, ctx->rec_a, nullptr, 1.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 8:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_anim(w, 7006, 1);
        w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal |
                             reversal_flags::ReversalTried);
        ctx->rec_a->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal |
                                      reversal_flags::ReversalTried);
        wrestler_pair_set_state_move(w, state::LockupAttacker, ctx->rec_a, state::LockupDefender);  // (No Mercy's wrestler_pair_set_state_move)
        w->state_step = 2;
        ctx->rec_a->state_step = 2;
        ctx->rec_a->count_timer = 0;
        ctx->rec_a->grapple_flags &= (grapple_flags::Lockup | grapple_flags::Strong);
        w->grapple_flags = ctx->rec_a->grapple_flags | grapple_flags::Rear;
        w->count_timer = (w->grapple_flags & grapple_flags::Strong) ? 210 : 150;
        return;
    case 9:
        wrestler_set_anim(w, 7050, 2);
        w->state_step = w->state_step + 1;
        return;
    case 10:
        pair_follow(w, ctx->rec_a, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w->count_timer = 0;
        w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal |
                             reversal_flags::ReversalTried);
        wrestler_set_anim(w, 7007, 1);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x8013B238: the attacker's lock-up pose and place from grapple_flags.
// No Mercy: grapple_anim_attacker (0x80127DCC).
// - New: grapple_flags 0x80000 (80 over 10 frames).
// - The clash animation is picked by trait StyleShoot of both wrestlers (and grapple_flags 0x04)
//   where No Mercy has one.
// - The offset is not cleared: its z is line_xz's dz unless a kind sets it.
// - The apron's slide clears step_vec x / z only (No Mercy all three).
// - The slide is slide_vector_from_point toward the point (No Mercy slide_vector with p.y set) and
//   the position is snapped with wrestler_move_pos_to_pelvis (No Mercy copies point_120 x / z into
//   pos).
// The kinds:
// - 0x800 the lock-up (6989 front at 73.5 / 7006 rear at 53.5).
// - 0x100 an opponent slumped in the corner (7011 at 72.1 facing away from its facing / 7018 at 30
//   along it).
// - 0x200 across the ropes (7022 at 76 from the apron line, facing the side's angle).
// - 0x400 from the apron (7043, no slide).
// - 0x80000 (7089 at 80 over 10 frames).
// - 0x200000 the clash (7070 / 7072 / 7074 / 7076 by the attrs bit of the two).
// Then: the facing to turn to, the slide toward the point that far from the opponent over the slide
// frames, the position snapped to the body, the turn per frame; starts the animation (mode 2) and
// clears count_timer.
void grapple_anim_attacker(Wrestler *w, Wrestler *other) {
    // line_xz's result on the stack: dx, the distance, dz, the angle (an s32 in the 4th word)
    Vec4 line;
    line_xz(&w->point_120, &other->point_120, &line);
    s32 angle;
    std::memcpy(&angle, &line.w, 4);
    w->lockup_facing = angle;
    // The offset reuses that stack: x cleared, y the distance (unread: point_at_offset uses x / z
    // only), z left as dz unless a kind below sets it.
    Vec3 offset = {0.0f, line.y, line.z};
    w->slide_frames = 6;
    // ? s2 is not set when grapple_flags has none of the bits below: the original passes the caller's s2.
    s32 anim = 0;
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Lockup) {
        if (flags & grapple_flags::Rear) {
            anim = 7006;
            offset.z = 53.5f;
        } else {
            anim = 6989;
            offset.z = 73.5f;
        }
    }
    if (flags & grapple_flags::CornerSlumped) {
        if (flags & grapple_flags::Rear) {
            anim = 7018;
            w->lockup_facing = other->facing;
            offset.z = 30.0f;
        } else {
            w->lockup_facing = angle_add(other->facing, 2048);
            offset.z = 72.1f;  // 0x42903333
            anim = 7011;
        }
    }
    if (flags & grapple_flags::DefenderOnApron) {
        w->dir = (s16)other->ring_zone;
        other->dir = (s16)other->ring_zone;
        // the facing toward each side of the ring (No Mercy's A_SIDE_ANGLES)
        w->lockup_facing = mem_s32(A_SIDE_ANGLES + (u32)(4 * (s32)other->ring_zone));
        anim = 7022;
        offset.z = 76.0f;
    }
    if (flags & grapple_flags::AttackerOnApron) {
        w->dir = (s16)w->ring_zone;
        other->dir = (s16)w->ring_zone;
        w->lockup_facing = w->facing;
        anim = 7043;
    }
    if (flags & grapple_flags::LockupStruggle) {
        offset.z = 80.0f;
        anim = 7089;
        w->slide_frames = 10;
    }
    if (flags & grapple_flags::Clash) {
        // ? attrs (+0x2C4) is used as a pointer: bit 0x04 of the word at +0x30
        if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (flags & grapple_flags::Strong))
            anim = (mem_u32(other->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) ? 7076 : 7074;
        else
            anim = (mem_u32(other->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) ? 7072 : 7070;
    }
    if (flags & grapple_flags::AttackerOnApron) {
        w->step_vec.x = 0.0f;
        w->step_vec.z = 0.0f;
    } else {
        // point.y is never written (stack leftover); slide_vector_from_point reads x / z only
        Vec3 point = {0.0f, 0.0f, 0.0f};
        if (flags & grapple_flags::DefenderOnApron) {
            Vec3 base = {0.0f, 0.0f, 0.0f};  // apron_line_pos writes x / z only
            apron_line_pos(other, &base);
            point_at_offset(&base, &offset, angle_add(w->lockup_facing, 2048), &point);
        } else {
            point_at_offset(&other->point_120, &offset, angle_add(w->lockup_facing, 2048), &point);
        }
        slide_vector_from_point(w, &point, w->slide_frames);  // step_vec toward point over the slide frames
        wrestler_move_pos_to_pelvis(w);
    }
    w->turn_step = VP_DIV(angle_diff(w->lockup_facing, w->facing), w->slide_frames);
    wrestler_set_anim(w, anim, 2);
    w->count_timer = 0;
}

// N64 0x8013B4F4: the defender's lock-up pose from the attacker's grapple_flags.
// No Mercy: grapple_defender_anim (0x80128014).
// - New: grapple_flags 0x80000 (7090, slide frames 10).
// - The apron slide is slide_vector_from_point toward the point without setting point.y (No Mercy
//   slide_vector with p.y = point_120.y).
// - The snap is wrestler_move_pos_to_pelvis and also for 0x80000 (No Mercy copies point_120 x / z
//   into pos for 0xC80).
// The animations:
// - 6990 / 7007 (the lock-up, front / rear).
// - 7012 / 7019 (slumped in the corner).
// - 7023 (across the ropes, placed on the apron line).
// - 7044 (from the apron: slides to 82.5 from the attacker).
// - 7090 (grapple_flags 0x80000, 10 frames).
// - The attacker's animation + 1 for the clash.
// Faces the attacker (or along it from behind); the position snaps to the body for 0x80C80; the turn
// per frame; starts the animation (mode 2).
void grapple_defender_anim(Wrestler *w, Wrestler *att) {
    w->slide_frames = 6;
    // ? s3 is not set when grapple_flags has none of the bits below: the original passes the caller's s3.
    s32 anim = 0;
    u32 flags = att->grapple_flags;
    if (flags & grapple_flags::Lockup) {
        if (flags & grapple_flags::Rear) {
            anim = 7007;
            w->lockup_facing = att->lockup_facing;
        } else {
            anim = 6990;
            w->lockup_facing = angle_add(att->lockup_facing, 2048);
        }
    }
    if (flags & grapple_flags::CornerSlumped) {
        if (flags & grapple_flags::Rear) {
            anim = 7019;
            w->lockup_facing = att->lockup_facing;
        } else {
            anim = 7012;
            w->lockup_facing = angle_add(att->lockup_facing, 2048);
        }
    }
    if (flags & grapple_flags::DefenderOnApron) {
        anim = 7023;
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        apron_line_pos(w, &w->pos);
    }
    if (flags & grapple_flags::AttackerOnApron) {
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        // offset.y is never written (stack leftover); point_at_offset reads x / z only
        Vec3 offset = {0.0f, 0.0f, 82.5f};
        anim = 7044;
        Vec3 point = {0.0f, 0.0f, 0.0f};  // point.y is never written; slide_vector_from_point reads x / z only
        point_at_offset(&att->pos, &offset, angle_add(w->lockup_facing, 2048), &point);
        slide_vector_from_point(w, &point, w->slide_frames);
    }
    if (flags & grapple_flags::LockupStruggle) {
        anim = 7090;
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        w->slide_frames = 10;
    }
    if (flags & (grapple_flags::LockupStruggle | grapple_flags::Lockup | grapple_flags::AttackerOnApron | grapple_flags::Rear))
        wrestler_move_pos_to_pelvis(w);
    if (flags & grapple_flags::Clash)
        anim = att->anim_id + 1;
    w->turn_step = VP_DIV(angle_diff(w->lockup_facing, w->facing), w->slide_frames);
    wrestler_set_anim(w, anim, 2);
}

// N64 0x8013B6FC: the attacker's slide into the lock-up: while count_timer is below the slide
// frames it moves by step_vec, turns by turn_step and (in a lock-up) is kept in bounds with the
// pair at scale 16; done, it faces lockup_facing and count_timer becomes the time limit. Returns 1
// when done.
// No Mercy: lockup_slide_in (0x801281FC). No difference found.
s32 lockup_slide_in(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!((s16)w->count_timer < w->slide_frames)) {
        w->facing = w->lockup_facing;
        w->count_timer = (u16)lockup_time_limit(w, ctx->rec_a);
        return 1;
    }
    wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    if (w->grapple_flags & grapple_flags::Lockup)
        keep_in_bounds_pair(w, ctx->rec_a, nullptr, 16.0f, 0xFFFFE);
    w->count_timer = (u16)(w->count_timer + 1);
    return 0;
}

// N64 0x8013B7F0: moving while locked up (state 0x54 step 2).
// No Mercy: grapple_walk (0x8012835C).
// - The pair record is the distance at +4 and the angle at +0xC (No Mercy an offset vector at
//   +0 / +4 / +8 and the angle at +0x10).
// - The attacker's place is written straight into pos x / z by point_at_offset (No Mercy translates
//   by the difference).
// - The rope moves are skipped when the byte at 0x800B5D14 is 4 and the side is 0 (No Mercy has no
//   such check).
// - The d-pad held 7 frames (aux_timer) switches walking on (scratch_flags 0x02).
// - In a lock-up (grapple_flags 0x800): a direction within about 20 degrees of the facing (or past 160
//   from it) walks both 2 units along the facing (forward or back); another direction turns both
//   45 units a frame away from it (until the attacker's back is to it) and the pair angle with them,
//   the attacker going round the opponent; the attacker is placed at the pair distance from
//   the opponent first.
// - Across the ropes / from the apron (0x600): the side's two buttons move both 2 units along
//   the rope, one way or the other, except on side 0 when the byte at 0x800B5D14 is 4.
// - Both kept in bounds at scale 4; in the lock-up wall_dirs keeps the result.
void grapple_walk(WrestlerCtx *ctx, u32 pair) {
    Wrestler *w = ctx->self;
    if (!(w->scratch_flags & 2)) {
        if (ctx->buttons & btn::DPad) {
            w->aux_timer = (u16)(w->aux_timer + 1);
            if (!((s16)w->aux_timer < 7))
                w->scratch_flags |= 2;
        } else {
            w->aux_timer = 0;
        }
        if (!(w->scratch_flags & 2))
            return;
    }
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Lockup) {
        f32 along;
        s32 dir = dpad_dir8(ctx->buttons);
        if (dir == 0) {
            along = 0.0f;
        } else {
            // the angle of each d-pad direction (No Mercy's A_DPAD_ANGLES)
            s32 delta = angle_diff(ctx->self->facing, mem_s32(A_DPAD_ANGLES + 4 * (u32)dir));
            if (abs_i(delta) < 228 || !(abs_i(delta) < 1821)) {
                along = abs_i(delta) < 1024 ? 2.0f : -2.0f;
            } else {
                s32 turn = delta >= 0 ? 45 : -45;
                ctx->self->facing = angle_add(ctx->self->facing, turn);
                ctx->rec_a->facing = angle_add(ctx->rec_a->facing, turn);
                along = 0.0f;
                mem_w32(pair + 12, (u32)angle_add(mem_s32(pair + 12), turn));
            }
        }
        // offset.y is never written (stack leftover); point_at_offset reads x / z only
        Vec3 offset = {0.0f, 0.0f, mem_f32(pair + 4)};
        point_at_offset(&ctx->rec_a->pos, &offset, mem_s32(pair + 12), &ctx->self->pos);
        Vec3 step;
        vec_from_angle(ctx->self->facing, along, &step);
        wrestler_translate(ctx->self, &step);
        wrestler_translate(ctx->rec_a, &step);
        ctx->self->wall_dirs = keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
        return;
    }
    if (!(flags & grapple_flags::AcrossRopes))
        return;
    s32 zone = (flags & grapple_flags::DefenderOnApron) ? ctx->rec_a->ring_zone : w->ring_zone;
    // ? the byte at 0x800B5D14 (unknown: a match / ring setting); 4 with side 0 stops the move
    if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && zone == ring_side::Far)
        return;
    // step.y is never written (stack leftover); wrestler_translate reads x / z only
    Vec3 step = {0.0f, 0.0f, 0.0f};
    // the buttons along the rope, one way and the other, by side (No Mercy's A_ROPE_ALONG_CW / _CCW)
    if (mem_u16(0x80153BA0 + (u32)(2 * zone)) & ctx->buttons) {
        switch (zone) {
        case ring_side::Far: step.x = 2.0f; break;
        case ring_side::Right: step.z = -2.0f; break;
        case ring_side::Near: step.x = -2.0f; break;
        case ring_side::Left: step.z = 2.0f; break;
        default: break;
        }
    }
    if (mem_u16(0x80153BA8 + (u32)(2 * zone)) & ctx->buttons) {
        switch (zone) {
        case ring_side::Far: step.x = -2.0f; break;
        case ring_side::Right: step.z = 2.0f; break;
        case ring_side::Near: step.x = 2.0f; break;
        case ring_side::Left: step.z = -2.0f; break;
        default: break;
        }
    }
    wrestler_translate(ctx->self, &step);
    wrestler_translate(ctx->rec_a, &step);
    if (ctx->self->grapple_flags & grapple_flags::DefenderOnApron)
        keep_in_bounds_pair(ctx->rec_a, ctx->self, nullptr, 4.0f, 0xFFFFE);
    else
        keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
}

// N64 0x8013BBFC: the defender's slide: past the slide frames it faces lockup_facing (1); else it
// moves by step_vec only from the apron (the attacker's grapple_flags 0x400) and turns by turn_step.
// No Mercy: lockup_slide_in_defender (0x801282BC). No difference found.
s32 lockup_slide_in_defender(Wrestler *w, const Wrestler *att) {
    if (w->slide_frames < (s16)w->count_timer) {
        w->facing = w->lockup_facing;
        return 1;
    }
    if (att->grapple_flags & grapple_flags::AttackerOnApron)
        wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    return 0;
}

// N64 0x8013BC68: the lock-up's clock.
// No Mercy: grapple_timer (0x80128770).
// - The R test is pressed & 0x10 (No Mercy (pressed2 & 0xC030) == 0x10, R without A / B / L).
// - The stick test takes grapple_flags & 0x03 (No Mercy & 0x01).
// - match_play_stopped (No Mercy's match_play_stopped) or R pressed (pressed 0x10) ends it at
//   once.
// - count_timer counts down and below 0 the lock-up breaks: the break animation by the kind
//   (lock-up 6991 front / 7008 rear, corner 7013 / 7020, the defender on the apron 7024, the attacker on
//   the apron 7045; mode 1) and 2.
// - Else the stick (stick_pushed) with grapple_flags bit 0x01 or 0x02 sets grapple_flags 0x400000 and returns 1.
// - Else 1 when any of pressed 0xC02D.
s32 grapple_timer(WrestlerCtx *ctx) {
    if (match_play_stopped())
        ctx->self->count_timer = 0;
    if (ctx->pressed & btn::R)
        ctx->self->count_timer = 0;
    Wrestler *w = ctx->self;
    w->count_timer = (u16)(w->count_timer - 1);
    if ((s16)w->count_timer < 0) {
        // ? s1 is not set when grapple_flags has none of the bits below: the original passes the caller's s1.
        s32 anim = 0;
        u32 flags = w->grapple_flags;
        if (flags & grapple_flags::Lockup)
            anim = (flags & grapple_flags::Rear) ? 7008 : 6991;
        if (flags & grapple_flags::CornerSlumped)
            anim = (flags & grapple_flags::Rear) ? 7020 : 7013;
        if (flags & grapple_flags::DefenderOnApron)
            anim = 7024;
        if (flags & grapple_flags::AttackerOnApron)
            anim = 7045;
        wrestler_set_anim(w, anim, 1);
        return 2;
    }
    if (ctx->stick_pushed != 0 && (ctx->self->grapple_flags & (grapple_flags::FinisherMode | grapple_flags::FinisherTauntBoost))) {
        ctx->self->grapple_flags |= grapple_flags::FinisherCalled;
        return 1;
    }
    return (ctx->pressed & (btn::A | btn::B | btn::L | btn::CUp | btn::CDown | btn::CRight)) != 0;
}

// N64 0x8013BD88: the attacker's choice in the lock-up, from the latched buttons (ctx +0x26, No
// Mercy's pressed2) and the d-pad.
// No Mercy: lockup_input (0x8012888C). Restructured:
// - The rear carry / lift pairs (No Mercy's C-up / C-down at the end) come first and by C-up / L.
// - The trait attrs+0x30 0x04 rear move 73 is new.
// - The running (0x240 / 0x140) paths, the lockup_place_move calls (whip / drag / C-up place), the
//   cage C-right whip and every tag double-team finisher (A+B+L+R on the partner) are not here.
// - The corner finisher goes through move_allowed with the opponent; corner L has no rear check and
//   is the pair 0x41 / 0x42.
// - The standing finisher goes through move_allowed and has a 71 / 82 variant.
// - The A+B slot_a moves are 129 / 139 and 72 / 83 (No Mercy 128 / 138 and 70 / 81), with
//   grapple_flags & 3 (No Mercy & 1).
// - The B strike exchange and the 0x10000000 strong bit are new.
// - L returns 4 without the scratch_flags 0x08 test.
// - Record flags are at move +0x1C (No Mercy +0x20), traits at attrs +0x30 (No Mercy +0x34).
// Returns 0 with a move started, 1 with both states set here, 2 for nothing, 3 for a reversal (the
// defender's roll), 4 for L (switch sides). In order:
// - from behind with the trait attrs+0x30 0x04: move 73 at once, whatever is pressed;
// - from behind without it: C-up (0x08) the pair 0x8A / 0x8B (carry), L (0x20) the pair 0x88 / 0x89
//   (the hold from behind);
// - across the ropes (0x600): finisher-ready (0x400000) apron special 147 (defender on the apron,
//   0x200) / 151 when move_allowed; A / B 145 / 146 (defender on the apron) or 149 / 150 by strong
//   (0x04), a move with record flags 0x1800 from the apron (place_action_flags 0x10) going to the pair 0x62 /
//   0x63; C-down the pairs 0x11 / 0x12 or 0x13 / 0x14;
// - an opponent slumped in the corner (0x100): finisher-ready 128 / 138 (rear) when move_allowed;
//   A+B in a strong grapple with grapple_flags & 3 at an opponent without role_flags 0x01: 129 / 139 on the
//   opponent's slot (ctx slot_a); L the pair 0x41 / 0x42 (corner hang flip); A / B the table
//   0x80153BE0 [rear][strong][B];
// - C-down, not across the ropes or from behind: the whip pair 0x0B / 0x0C;
// - grapple_flags 0x10000000 forces strong (0x04);
// - the normal lock-up (0x800): finisher-ready, with grapple_flags 0x02 71 / 82 then 70 / 81, each when
//   move_allowed; A+B strong with grapple_flags & 3: 72 / 83 on slot_a; B from the front: the pair 0x5A /
//   0x5B (the grapple strike exchange) with the trait attrs+0x30 0x02 in a strong grapple, or with
//   grapple_flags 0x10000000; L from the front returns 4; A / B the tables 0x80153BD0 (rear [strong][B][any
//   d-pad]) / 0x80153BB0 (front [strong][B][dir]), a defender with attrs+0x30 0x1000 turning a move
//   without record flag 0x2000 into 159 / 161.
s32 lockup_input(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    const u16 &latched = ctx->pressed2;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
        if (w->grapple_flags & grapple_flags::Rear) {  // from behind
            wrestler_start_move(w, ctx->slot, 73);
            return grapple_reversal_start(w, o) ? 3 : 0;
        }
    } else if (w->grapple_flags & grapple_flags::Rear) {
        if (latched & btn::CUp) {  // C-up
            wrestler_pair_set_state_move(w, state::CarryAttacker, o, state::CarryDefender);
            return 1;
        }
        if (latched & btn::L) {  // L
            wrestler_pair_set_state_move(w, state::RearHoldAttacker, o, state::RearHoldDefender);
            return 1;
        }
    }
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::AcrossRopes) {  // across the ropes, one of them on the apron
        if (flags & grapple_flags::FinisherCalled) {  // finisher mode ready
            s32 special = (flags & grapple_flags::DefenderOnApron) ? 147 : 151;
            if (move_allowed(w, nullptr, special)) {  // move_allowed
                wrestler_start_move(w, ctx->slot, special);
                return 0;
            }
        }
        if (latched & (btn::A | btn::B)) {  // A / B
            u32 flags_now = w->grapple_flags;
            s32 move;
            if (flags_now & grapple_flags::DefenderOnApron)
                move = (flags_now & grapple_flags::Strong) ? 146 : 145;
            else
                move = (flags_now & grapple_flags::Strong) ? 150 : 149;
            wrestler_start_move(w, ctx->slot, move);
            if (grapple_reversal_start(w, o))
                return 3;
            if (!(mem_u32(w->move + 0x1C) & 0x1800))
                return 0;
            if (!(w->place_action_flags & place_action_flags::OnApron))  // not on the apron
                return 0;
            wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
            return 1;
        }
        if (latched & btn::CDown) {  // C-down
            if (w->grapple_flags & grapple_flags::DefenderOnApron)
                wrestler_pair_set_state_move(w, state::RopesLockupPushFromRingAttacker, o, state::RopesLockupPushFromRingDefender);
            else
                wrestler_pair_set_state_move(w, state::RopesLockupPushFromApronAttacker, o, state::RopesLockupPushFromApronDefender);
            return 1;
        }
    }
    flags = w->grapple_flags;
    if (flags & grapple_flags::CornerSlumped) {  // the opponent slumped in the corner
        if (flags & grapple_flags::FinisherCalled) {
            s32 finisher = (flags & grapple_flags::Rear) ? 138 : 128;
            if (move_allowed(w, o, finisher)) {  // move_allowed
                wrestler_start_move(w, ctx->slot, finisher);
                return 0;
            }
        }
        u32 flags_now = w->grapple_flags;
        if ((flags_now & grapple_flags::Strong) && (flags_now & (grapple_flags::FinisherMode | grapple_flags::FinisherTauntBoost)) &&
            (latched & (btn::A | btn::B)) == (btn::A | btn::B) && !(o->role_flags & role_flags::RingsideAlly)) {
            wrestler_start_move(w, ctx->slot_a, (flags_now & grapple_flags::Rear) ? 139 : 129);
            return 0;
        }
        if (latched & btn::L) {  // L
            wrestler_pair_set_state_move(w, state::LockupCornerHangFlipAttacker, o, state::LockupCornerHangFlipDefender);
            return 1;
        }
        if (latched & (btn::A | btn::B)) {
            u32 b_pressed = (latched & btn::A) ? 0 : 1;
            u32 flags_move = w->grapple_flags;
            // corner moves [rear][strong][B]
            s32 move = mem_s16(0x80153BE0 + ((flags_move >> 4) & 8) + (flags_move & 4) + 2 * b_pressed);
            wrestler_start_move(w, ctx->slot, move);
            return grapple_reversal_start(w, o) ? 3 : 0;
        }
    }
    if (latched & btn::CDown) {  // C-down: the whip, not across the ropes or from behind
        u32 flags_now = w->grapple_flags;
        if (!(flags_now & grapple_flags::AcrossRopes) && !(flags_now & grapple_flags::Rear)) {
            wrestler_pair_set_state_move(w, state::IrishWhipAttacker, o, state::IrishWhipRunner);
            return 1;
        }
    }
    // ? grapple_flags 0x10000000 (No Mercy: the cage whip bit) makes the grapple strong here.
    if (w->grapple_flags & grapple_flags::StrongTrait)
        w->grapple_flags = w->grapple_flags | grapple_flags::Strong;
    flags = w->grapple_flags;
    if (!(flags & grapple_flags::Lockup))
        return 2;
    if (flags & grapple_flags::FinisherCalled) {
        if (flags & grapple_flags::FinisherTauntBoost) {
            s32 finisher = (flags & grapple_flags::Rear) ? 82 : 71;
            if (move_allowed(w, o, finisher)) {
                wrestler_start_move(w, ctx->slot, finisher);
                return 0;
            }
        }
        s32 finisher = (w->grapple_flags & grapple_flags::Rear) ? 81 : 70;
        if (move_allowed(w, o, finisher)) {
            wrestler_start_move(w, ctx->slot, finisher);
            return 0;
        }
    }
    flags = w->grapple_flags;
    if ((flags & (grapple_flags::FinisherMode | grapple_flags::FinisherTauntBoost)) &&
        (latched & (btn::A | btn::B)) == (btn::A | btn::B) &&
        (flags & grapple_flags::Strong) && !(o->role_flags & role_flags::RingsideAlly)) {
        wrestler_start_move(w, ctx->slot_a, (flags & grapple_flags::Rear) ? 83 : 72);
        return 0;
    }
    if (latched & btn::B) {  // B
        u32 flags_now = w->grapple_flags;
        if (flags_now & grapple_flags::Rear)
            goto moves;
        if (((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) && (flags_now & grapple_flags::Strong)) || (flags_now & grapple_flags::StrongTrait)) {
            wrestler_pair_set_state_move(w, state::StrikeExchangeAttacker, o, state::StrikeExchangeDefender);
            return 1;
        }
    }
    if (!(w->grapple_flags & grapple_flags::Rear) && (latched & btn::L))
        return 4;  // L from the front: switch sides
moves:
    if (!(latched & (btn::A | btn::B)))
        return 2;
    {
        u32 flags_now = w->grapple_flags;
        u32 b_pressed = (latched & btn::A) ? 0 : 1;
        s32 move;
        if (flags_now & grapple_flags::Rear) {
            u32 any_dpad = (ctx->buttons & btn::DPad) ? 1 : 0;
            // rear [strong][B][any d-pad]
            move = mem_s16(0x80153BD0 + ((flags_now << 1) & 8) + 4 * b_pressed + 2 * any_dpad);
        } else {
            u32 strong = (flags_now & grapple_flags::Strong) ? 1 : 0;
            u32 dir;
            if (ctx->buttons & btn::DUp)
                dir = 2;
            else if (ctx->buttons & btn::DDown)
                dir = 3;
            else
                dir = (ctx->buttons & (btn::DLeft | btn::DRight)) ? 1 : 0;
            move = mem_s16(0x80153BB0 + 16 * strong + 8 * b_pressed + 2 * dir);  // front [strong][B][dir]
        }
        wrestler_start_move(w, ctx->slot, move);
    }
    if ((mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) && !(mem_u32(w->move + 0x1C) & 0x2000))
        wrestler_start_move(w, ctx->slot, (w->grapple_flags & grapple_flags::Rear) ? 161 : 159);
    return grapple_reversal_start(w, o) ? 3 : 0;
}

// N64 0x8013C360: the defender's reversal of the move just started (its reversal_flags 0x04 from
// grapple_defender_input, the move reversible: record flag 0x01).
// - In the standing lock-up from behind: 162 (trait attrs+0x30 0x1000), 85 (strong; the defender's
//   grapple_flags = 4) or 84.
// - Across the ropes: 148 / 152.
// - The front lock-up and an opponent slumped in the corner instead start the move's own reversal (a
//   move number from move_anim_offset) as the defender's move and set its reversal_flags 0x02: it takes over
//   during the move, and 0 is returned.
// - Returns 1 for a reversal at once.
// No Mercy: grapple_reversal_start (0x80128F5C).
// - stats_count is called (def, 1), without the attacker.
// - Record flags at move +0x1C (No Mercy +0x20), traits at attrs +0x30 (No Mercy +0x34).
s32 grapple_reversal_start(Wrestler *att, Wrestler *def) {
    if (!(def->reversal_flags & reversal_flags::LockupReversal))
        return 0;
    if (!(mem_u32(att->move + 0x1C) & 1))
        return 0;
    u32 flags = att->grapple_flags;
    // ? with none of 0x800 / 0x100 / 0x200 / 0x400 the original passes a2 as its caller left it (a
    // value wrestler_start_move left in lockup_input); written 0 as in the No Mercy decomp.
    s32 move = 0;
    if (flags & grapple_flags::Lockup) {
        if (!(flags & grapple_flags::Rear)) {
            def->reversal_flags |= reversal_flags::MoveReversal;
            wrestler_start_move(def, att->slot, move_anim_offset(att, def, 0));
            return 0;
        }
        if (mem_u32(def->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) {
            move = 162;
        } else if (flags & grapple_flags::Strong) {
            def->grapple_flags = grapple_flags::Strong;
            move = 85;
        } else {
            move = 84;
        }
    } else if (flags & grapple_flags::CornerSlumped) {
        def->reversal_flags |= reversal_flags::MoveReversal;
        wrestler_start_move(def, att->slot, move_anim_offset(att, def, 0));
        return 0;
    } else {
        if (flags & grapple_flags::DefenderOnApron)
            move = 148;
        if (flags & grapple_flags::AttackerOnApron)
            move = 152;
    }
    wrestler_start_move(def, def->slot, move);
    stats_count(def, hit_stat::Reversal);
    return 1;
}

// N64 0x8013C46C: the held wrestler's one reversal try per lock-up (reversal_flags 0x08 marks it used).
// - Not against an attacker with meter_flags 0x04 / 0x08 (finisher mode) unless it has one of them itself.
// - Any of A / B / L / R pressed (always for the trait attrs+0x30 0x1000) rolls chance_roll kind 1.
// - Success sets reversal_flags 0x04 (for a wrestler with role_flags 0x01 only with the trait).
// No Mercy: grapple_defender_input (0x8012906C).
// - The finisher-mode test is meter_flags & 0x0C (No Mercy & 0x04).
// - Traits at attrs +0x30 (No Mercy +0x34).
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed) {
    if (!(d->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)) &&
        (att->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)))
        return;
    if (d->reversal_flags & reversal_flags::ReversalTried)
        return;
    if (mem_u32(d->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy)
        pressed = (btn::A | btn::B | btn::L | btn::R);
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return;
    if (chance_roll(d, att, 1)) {
        if (!(d->role_flags & role_flags::RingsideAlly) || (mem_u32(d->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy))
            d->reversal_flags |= reversal_flags::LockupReversal;
    }
    d->reversal_flags |= reversal_flags::ReversalTried;
}

// N64 0x8013CA9C: state 0x62, a move's follow-up with a walk, attacker.
// - While the animation runs: turns to the walk's way with the other held in front (the hold record
//   0x8015DC70 + 16 * slot: offset x / y / z, +0x0C the angle); a reversal at the player's frame
//   anim_player[16] goes to 0x59.
// - Then walking (the next move by the table 0x800A1BA0), until the corner or a wall sets state_flags
//   0x01.
// - Then the end animation.
// No Mercy: state_59_move_walk_attacker (0x80129128).
// - The hold record is 16 bytes per slot (No Mercy 24) with the angle at +0x0C (No Mercy +0x10), and
//   step 0 clears only its x (No Mercy x and y).
// - The held one's target point gets y 0 (No Mercy: its own y), without effect: wrestler_translate moves x / z only.
// - The end of the walk-in calls apply_damage(w, w, o) once (No Mercy hit_move_copy and apply_damage).
// - The corner angle is angle_to_corner(w, dir) (No Mercy angle_to from point_120 to the corner
//   table), and the corner reached is nearest_corner(w, none, 1) (No Mercy
//   nearest_corner(&point_120, 1)).
// - The step-2 distance and angle come from line_xz's out words 1 and 3 (No Mercy segment_distance).
// - The record flags are re-read after move_walk_step in step 3.
void state_62_move_walk_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 hold = 0x8015DC70 + 16u * (u32)ctx->slot;  // the held one's offset and the walk angle, per slot
    auto place_other = [&](s32 angle) {
        Vec3 off = {mem_f32(hold), mem_f32(hold + 4), mem_f32(hold + 8)};
        Vec3 at, delta;
        point_at_offset(&w->pos, &off, angle, &at);
        at.y = 0.0f;
        vec_sub(&o->pos, &at, &delta);
        wrestler_translate(o, &delta);
    };
    w->place_action_flags |= place_action_flags::Busy;
    w->pose_flags |= pose_flags::InMove;
    switch ((u32)(s32)w->state_step) {
    case 0:
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        mem_w32(hold, 0);
        mem_wf32(hold + 8, line_xz(&w->pos, &o->pos, nullptr));  // the distance
        mem_w32(hold + 0xC, (u32)move_walk_target(w, o));
        // ? the original traps (break) on a zero anim_frames_left.
        w->turn_step = VP_DIV(angle_diff(mem_s32(hold + 0xC), w->facing), w->anim_frames_left);  // angle_diff
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!(w->state_flags & 0x40)) {
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
            w->facing = angle_add(w->facing, w->turn_step);
            o->facing = angle_add(w->facing, 2048);
            place_other(w->facing);
        }
        if (w->anim_frame == w->anim_player[16] && (o->reversal_flags & reversal_flags::MoveReversal)) {
            wrestler_set_anim(w, move_anim_id(o, 1), 1);
            wrestler_set_state(w, state::MoveDefender);
            w->state_flags |= 8;
            w->pair_other = ctx->slot_a;
            return;
        }
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, o);
        {
            s32 slot = (s8)w->move_slot;
            wrestler_start_move(w, slot, mem_u8(A_MOVE_FOLLOWUP + 548 * slot + w->move_num) + 292);
        }
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step++;
        return;
    case 2: {
        Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
        line_xz(&w->pos, &o->pos, &rel);
        mem_wf32(hold + 8, rel.y);
        mem_w32(hold, 0);
        mem_w32(hold + 4, 0);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        mem_w32(hold + 0xC, (u32)angle_diff(angle, w->facing));  // angle_diff
        move_walk_step(w, o);
        w->state_step++;
        return;
    }
    case 3:
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, move_anim_id(w, 0), 0);  // No Mercy: wrestler_restart_anim
        if ((mem_u32(w->move + 0x1C) & 0x1000) && !(w->state_flags & 0x40)) {
            s32 angle = angle_to_corner(w, w->dir);  // the angle from point_120 to the corner by dir
            if (mem_u32(w->move + 0x1C) & 0x20000)
                angle = angle_add(angle, 2048);
            wrestler_turn_toward(w, angle, 22, 0);
            o->facing = angle_add(w->facing, 2048);
            place_other(angle_add(w->facing, mem_s32(hold + 0xC)));
        }
        move_walk_step(w, o);
        {
            u32 flags = mem_u32(w->move + 0x1C);
            if (flags & 0x1000) {
                if (!(flags & 0x40000)) {
                    s32 corner = nearest_corner(w, nullptr, 1);  // the corner reached (No Mercy nearest_corner)
                    if (corner != -1 && corner == w->dir)
                        w->state_flags |= 1;
                }
                if (!(w->state_flags & 0x40))
                    keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
            } else {
                u16 hit = keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
                if (hit && (mem_u16(A_SIDE_DPAD + 2 * w->dir) & hit))  // the wall bits by side
                    w->state_flags |= 1;
            }
        }
        if (w->state_flags & 1) {
            w->state_flags |= 2;
            wrestler_set_anim(w, move_anim_id(w, 2), 3);
            w->state_step++;
        }
        return;
    case 4:
        if (w->anim_player[12] != 1 && !(w->state_flags & 0x40))
            state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8013D09C: state 0x63, the held one of state 0x62: the attacker's animations.
// - state_flags 0x08 from the attacker hands over as a move of its own (0x58).
// - The end by 0x02.
// No Mercy: state_5A_move_follow_up_defender (0x801297E0).
// - The corner test reads the joint point at +0xB8 + 16 * the record's byte +0x10 (No Mercy +0x114 +
//   12 *) and calls nearest_corner(w, point, 1) (No Mercy nearest_corner(point, 1)).
// - The step-2 keep_in_bounds_pair joint mask is the step number held in s1 (2 there, as No Mercy's
//   constant).
// - Record flags at move +0x1C (No Mercy +0x20).
void state_63_move_follow_up_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->place_action_flags |= place_action_flags::Busy;
    w->pose_flags |= pose_flags::InMove;
    s32 step = w->state_step;
    switch (step) {
    case 0:
        wrestler_set_anim(w, move_anim_id(o, 1), 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!(o->state_flags & 0x40))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (o->state_flags & 8) {
            wrestler_unpair(o);
            w->update_flags |= update_flags::PairLeader;
            w->pair_slot = ctx->slot_a;
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_state(w, state::MoveAttacker);
            return;
        }
        if (w->anim_frames_left <= 0) {
            wrestler_restart_anim(w, move_anim_id(o, 1), 3);  // No Mercy: wrestler_restart_anim
            w->state_step++;
        }
        return;
    case 2: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, move_anim_id(o, 1), 0);
        u32 flags = mem_u32(o->move + 0x1C);
        if (flags & 0x1000) {
            if (flags & 0x40000) {
                // ? a 16-byte-stride joint array from +0xB8 (index 1 is point_120)
                const Vec3 *joint = (const Vec3 *)((const u8 *)w + 0xB8 + 16 * mem_s8(o->move + 0x10));
                s32 corner = nearest_corner(w, joint, 1);
                if (corner != -1 && corner == w->dir)
                    o->state_flags |= 1;
            }
            if (!(o->state_flags & 0x40))
                keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        } else {
            u16 hit = keep_in_bounds_pair(w, o, nullptr, 1.0f, (u32)step);  // step is 2 here
            if (hit && (mem_u32(o->move + 0x1C) & 0x40000) && (mem_u16(A_SIDE_DPAD + 2 * o->dir) & hit))
                o->state_flags |= 1;
        }
        if (o->state_flags & 2) {
            wrestler_set_anim(w, move_anim_id(o, 3), 3);
            w->state_step++;
        }
        return;
    }
    case 3:
        if (w->anim_player[12] != 1 && !(o->state_flags & 0x40))
            state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0x7A00);
        return;
    default:
        return;
    }
}

// N64 0x8013D3C4: where a carrying walk heads, and its angle.
// - Moves with record flag 0x1000 walk to a corner:
//   - during anim 12480 the one by ring_zone - 1 (state_flags 0x40);
//   - else the one ahead, turned by 0x20000, past corners another wrestler blocks (slumped there in
//     state 0x18, or in the ring (place_action_flags 0x08) whipped (state 0x0C) with run_flags 0x08, or with
//     place_action_flags 0x800 and run_flags 0x20 and 0x08).
// - Others to the side ahead (side_point), the angle from the table 0x80153C10.
// No Mercy: move_walk_target (0x80129B10).
// - The corner angle is angle_to_corner(a, dir) (No Mercy angle_to from point_120 to the corner table).
// - side_point gets a buffer (No Mercy none).
// - The in-ring test is place_action_flags 0x08 (No Mercy location 0x01) and the third blocker test place_action_flags
//   0x800 (No Mercy action_flags 0x20).
// - Tables 0x80153C10 / 0x80153C30 (No Mercy 0x8014D1D8 / 0x8014D1F8); anim 12480 (No Mercy 16847);
//   record flags at move +0x1C (No Mercy +0x20).
s32 move_walk_target(Wrestler *a, Wrestler *b) {
    if (!(mem_u32(a->move + 0x1C) & 0x1000)) {
        Vec3 out;
        s32 side = side_point(&a->pos, a->facing, &out);
        if (mem_u32(a->move + 0x1C) & 0x20000)
            a->dir = (s16)((side + 2) & 3);
        else
            a->dir = (s16)side;
        return mem_s32(A_SIDE_ANGLES + 4 * side);
    }
    u32 blocked = 0;
    if (a->anim_id == 12480) {
        a->state_flags |= 0x40;
        s16 corner = (s16)((a->ring_zone - 1) & 3);
        a->dir = corner;
        b->dir = corner;
        return angle_to_corner(a, a->dir);
    }
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (i == a->slot || i == b->slot || other->roster_id == -1)  // +0x18: No Mercy's roster_id (-1 empty)
            continue;
        s16 other_state = other->state;
        if (other_state == state::SlumpedInCorner)
            blocked |= 1u << other->dir;
        if (!(other->place_action_flags & place_action_flags::InRing))  // in the ring
            continue;
        if (other_state == state::IrishWhipRunner && (other->run_flags & run_flags::ToCorner))  // whipped
            blocked |= 1u << other->dir;
        if (!(other->place_action_flags & place_action_flags::Running))
            continue;
        if ((other->run_flags & run_flags::Whipped) && (other->run_flags & run_flags::ToCorner))
            blocked |= 1u << other->dir;
    }
    // ? corner is not set before the loop in the original (s2 as the caller left it) when every angle
    // differs by more than 2048; written 0 as in the No Mercy decomp.
    s32 best = 2048, corner = 0;
    for (s32 i = 0; i < 4; i++) {
        // angle_diff to each corner's way
        s32 diff = abs_i(angle_diff(mem_s32(A_CORNER_OUT_ANGLES + 4 * i), a->facing));
        if (!(best < diff)) {
            best = diff;
            corner = i;
        }
    }
    if (mem_u32(a->move + 0x1C) & 0x20000)
        corner = (corner + 2) & 3;
    u32 blocked_low = blocked & 0xFF;
    if ((blocked_low >> corner) & 1) {
        corner = (corner + 1) & 3;
        if ((blocked_low >> corner) & 1) {
            corner = (corner - 2) & 3;
            if ((blocked_low >> corner) & 1)
                corner = (corner - 1) & 3;
        }
    }
    a->dir = (s16)corner;
    b->dir = (s16)corner;
    s32 angle = angle_to_corner(a, corner);
    if (mem_u32(a->move + 0x1C) & 0x20000)
        angle = angle_add(angle, 2048);
    return angle;
}

// N64 0x8013D6B4: one step of the carrying walk, both moved: toward the corner by dir
// (angle_to_corner) or along the side (the table 0x80153C10), at walk_speed class 2 with record flag
// 0x10000, else 0.
// No Mercy: move_walk_step (0x80129E30).
// - walk_speed gets the step buffer as its second argument and class 2 / 0 (No Mercy (a, 8 / 2)).
// - The corner angle is angle_to_corner(a, dir) (No Mercy angle_to to the corner table).
// - Table 0x80153C10 (No Mercy 0x8014D1D8); record flags at move +0x1C.
void move_walk_step(Wrestler *a, Wrestler *b) {
    Vec3 step;
    // ? the class is the record's halfword +0x1C bit 0 (the word's 0x10000) times 2.
    f32 speed = walk_speed(a, &step, (mem_u16(a->move + 0x1C) & 1) << 1);
    s32 angle;
    if (mem_u32(a->move + 0x1C) & 0x1000)
        angle = angle_to_corner(a, a->dir);
    else
        angle = mem_s32(A_SIDE_ANGLES + 4 * a->dir);
    vec_from_angle(angle, speed, &step);
    wrestler_translate(a, &step);
    wrestler_translate(b, &step);
}

// N64 0x8013DBE8: a double-team attacker's place beside the victim (dive_target, around its
// point_120 along its facing) by the move's kind and side.
// - Kind and side: grapple_flags 0x1000 / 0x2000 / 0x4000, 0x8000 side, 0x80 rear.
// - The 10-frame slide (slide_vector_from_point: step_vec from point_120) and turn there; pos is first
//   moved onto point_120.
// No Mercy: double_team_place (0x8012A114).
// - dive_target is not cleared first (with no kind bit it keeps its old value).
// - Kind 0x1000 is always z 80 (No Mercy 100 with grapple_flags 0x08).
// - The slide is slide_vector_from_point(w, &at, 10) from point_120 with at.y not set (No Mercy
//   slide_vector with at.y = point_120.y).
// - pos is moved to point_120 by vec_sub + wrestler_translate (No Mercy wrestler_move_pos_to_pelvis).
void double_team_place(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    // ? with no kind bit set the original uses a1 as the caller left it; written 0.
    s32 angle = 0;
    if (w->grapple_flags & grapple_flags::DoubleTeamFront) {
        w->dive_target.z = 80.0f;
        if (w->grapple_flags & grapple_flags::DoubleTeamSide1) {
            angle = 1707;
            w->dive_target.x = -50.0f;
        } else {
            angle = 2389;
            w->dive_target.x = 50.0f;
        }
    }
    if (w->grapple_flags & grapple_flags::DoubleTeamBothRear) {
        w->dive_target.z = -80.0f;
        if (w->grapple_flags & grapple_flags::DoubleTeamSide1) {
            angle = -341;
            w->dive_target.x = 50.0f;
        } else {
            angle = 341;
            w->dive_target.x = -50.0f;
        }
    }
    if (w->grapple_flags & grapple_flags::DoubleTeamOneRear) {
        w->dive_target.x = 0.0f;
        if (w->grapple_flags & grapple_flags::Rear) {
            w->dive_target.z = -80.0f;
            angle = 0;
        } else {
            w->dive_target.z = 80.0f;
            angle = 2048;
        }
    }
    w->saved_facing = angle_add(o->facing, angle);
    Vec3 at;  // y is never set; nothing below reads it
    point_at_offset(&o->point_120, &w->dive_target, o->facing, &at);
    slide_vector_from_point(w, &at, 10);
    vec_sub(&w->pos, &w->point_120, &at);
    wrestler_translate(w, &at);
    w->turn_step = angle_diff(w->saved_facing, w->facing) / 10;  // angle_diff
    w->aux_timer = 0;
}

// N64 0x8013DDAC: one frame of that slide, kept in bounds (scale 4, the victim's dive_target, joints
// 0xFFFFE).
// - After 10 frames: faces saved_facing and pos x / z is put exactly on the place around the victim's
//   dive_target. 1 then.
// No Mercy: double_team_slide (0x8012A308). The final place is written by point_at_offset straight
// into pos (x / z only, y kept) where No Mercy translates by the difference with y kept.
s32 double_team_slide(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if ((s16)w->aux_timer < 10) {
        wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        keep_in_bounds_with_point(w, w, ctx->rec_d, 4.0f, &ctx->rec_a->dive_target, 0xFFFFE);
        w->aux_timer = (u16)(w->aux_timer + 1);
        return 0;
    }
    w->facing = w->saved_facing;
    Wrestler *o = ctx->rec_a;
    point_at_offset(&o->dive_target, &w->dive_target, o->facing, &w->pos);
    return 1;
}

// N64 0x8013E434: wrestler_push_apart(w, scale, 0, slot, 1): pushes w out of every other wrestler it
// overlaps except the one in `slot` (the one being carried or held); returns the nearest slot or -1.
// No Mercy: wrestler_slide_with (0x8012C044). No difference found (this game's wrestler_push_apart
// has no `other` argument).
s32 wrestler_slide_with(Wrestler *w, s32 slot, f32 scale) { return wrestler_push_apart(w, scale, 0, slot, 1); }

// N64 0x8013EB40: keep_in_bounds for a pair: w is kept in bounds and `other` (and `other2`) get the same
// push; scale, joints; no animation limit, no points, mask 0, applied.
// Returns keep_in_bounds' 32 bits, as all these wrappers do here (No Mercy 16): the high half has the sides for the
// boxes other than the ring's and the aprons'.
// No Mercy: keep_in_bounds_pair (0x8012C974). No other difference found.
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, nullptr, 0, joints, 1);
}

// N64 0x8013EBB4: keep_in_bounds for w with its pair, which gets the same push:
// `until` is w's animation player (+0x2C8), with the caller's mask and joints, applied.
// No Mercy: pair_follow (0x8012C9B0). No difference found but the 32-bit result.
u32 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, w->anim_player, nullptr, nullptr, mask, joints, 1);
}

// N64 0x8013EBF4: keep_in_bounds with a point: (w, other, other2, scale, no until, no pts3, pt, mask 0,
// joints, apply 1).
// No Mercy: keep_in_bounds_with_point (0x8012C9F4). No difference found but the 32-bit result.
u32 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, Vec3 *pt, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, pt, 0, joints, 1);
}

// N64 0x80144A10: state 0x9E, a grapple from the floor at an opponent on the apron, attacker.
// - Step 0: sets the animation and placement (floor_grapple_anim) and goes on into step 1 the same frame.
// - Step 1: slides until floor_grapple_slide says it is done.
// - Step 2: hands over to the move (move_event 0x2080).
// No Mercy: state_9C_floor_to_apron_grapple (0x80133584). No difference found.
void state_9E_floor_to_apron_grapple(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        floor_grapple_anim(ctx);
        ctx->self->state_step++;
        // falls straight into the slide (the asm does not re-read the step)
        if (floor_grapple_slide(ctx))
            ctx->self->state_step++;
        break;
    case 1:
        if (floor_grapple_slide(ctx))
            ctx->self->state_step++;
        break;
    case 2:
        move_event(ctx, 0x2080);
        break;
    default:
        break;
    }
}

// N64 0x80144B60: the animation and placement for the floor-to-up grapples (states 0x8F / 0x9E as the
// attacker, the others as the defender).
// - Attacker:
//   - at someone on the apron (own grapple_flags 0x20000; 0x4000000 the no-move variant 6972 50 out, else
//     move 154 and move_anim_id 77 out);
//   - at someone on a raised place (the opponent's place_action_flags 0x40; own grapple_flags 0x4000000: 8258 from 90
//     back along its own facing, else 8260 / 8262 where it stands);
//   - else at the ring's edge (345).
// - Defender:
//   - on the apron (the opponent's grapple_flags 0x20000) no slide, 6973 or move_anim_id;
//   - on a raised place the opponent's animation + 1;
//   - else 190 from the edge, 8171 / 8173.
// - Then a 6-frame slide, the turn to lockup_facing spread over 6 frames, and aux_timer = 0.
// No Mercy: floor_grapple_anim (0x801336D4).
// - The raised-place test is place_action_flags 0x40 (No Mercy location 0x3C0).
// - The attacker's apron offset when 0x4000000 is set is the same, but the raised-place offset is -90
//   (No Mercy 90) turned by the attacker's own facing (No Mercy the opponent's).
// - The raised no-0x4000000 case takes ctx->facing_to_opponent.
// - The defender's raised case turns from the opponent's facing (No Mercy its lockup_facing).
// - The defender's apron case zeroes only step_vec.x / .z.
// - target.y is never set (No Mercy copies the attacker's y), harmless since the slide and
//   point_at_offset use only x and z.
// - The slide is a 3-argument call (0x800F9538).
void floor_grapple_anim(WrestlerCtx *ctx) {
    // target.y and off.y are never written by the asm (left as stack garbage); nothing reads them
    // (point_at_offset and slide_vector_from_point use x and z only). Zeroed here for determinism.
    Vec3 target = {0.0f, 0.0f, 0.0f};
    s32 anim;
    Wrestler *w = ctx->self;
    if (w->state == state::GrappleFromFloorAttacker || w->state == state::GrappleFromFloorToApronAttacker) {
        u32 flags = w->grapple_flags;
        if (flags & grapple_flags::FloorToApron) {  // the opponent is on the apron
            Vec3 off = {0.0f, 0.0f, 0.0f};
            anim = 6972;
            if (flags & grapple_flags::CounterGrab) {
                off.z = -50.0f;
            } else {
                off.z = -77.0f;
                wrestler_start_move(ctx->self, ctx->self->slot, 154);
                anim = move_anim_id(ctx->self, 0);
            }
            // the facing for the opponent's ring zone (0x80153C20, No Mercy's 0x8014D1E8 table)
            ctx->self->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)ctx->rec_a->ring_zone);
            point_at_offset(&ctx->rec_a->point_120, &off, ctx->self->lockup_facing, &target);
        } else if (ctx->rec_a->place_action_flags & place_action_flags::RaisedPlace) {  // the opponent is on a raised place
            Wrestler *o = ctx->rec_a;
            if (flags & grapple_flags::CounterGrab) {
                Vec3 off = {0.0f, 0.0f, -90.0f};
                point_at_offset(&o->point_120, &off, ctx->self->facing, &target);
                ctx->self->lockup_facing = angle_add(ctx->rec_a->facing, 2048);
                anim = 8258;
                ctx->rec_a->scratch_flags |= 4;
            } else {
                target.x = w->point_120.x;  // from self (a0 is still ctx->self): no slide
                target.z = ctx->self->point_120.z;
                ctx->self->lockup_facing = ctx->facing_to_opponent;
                anim = 8262;
                if (!(ctx->self->grapple_flags & grapple_flags::Rear)) {
                    anim = 8260;
                    ctx->rec_a->scratch_flags |= 2;
                }
            }
        } else {  // to the ring's edge on the attacker's side
            Wrestler *o = ctx->rec_a;
            target.x = o->point_120.x;
            target.z = ctx->rec_a->point_120.z;
            switch (ctx->self->ring_zone) {
            case ring_side::Far: target.z = 345.0f; break;
            case ring_side::Right: target.x = 345.0f; break;
            case ring_side::Near: target.z = -345.0f; break;
            case ring_side::Left: target.x = -345.0f; break;
            default: break;
            }
            Wrestler *self = ctx->self;
            self->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)self->ring_zone);
            anim = (ctx->self->grapple_flags & grapple_flags::Rear) ? 8172 : 8170;
        }
    } else {
        Wrestler *o = ctx->rec_a;
        u32 opponent_flags = o->grapple_flags;
        if (opponent_flags & grapple_flags::FloorToApron) {  // on the apron: no slide, mode 6 / 2
            w->step_vec.x = 0.0f;  // step_vec.y is left as it was
            ctx->self->step_vec.z = 0.0f;
            Wrestler *self = ctx->self;
            self->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)self->ring_zone);
            if (ctx->rec_a->grapple_flags & grapple_flags::CounterGrab) {
                wrestler_set_anim(ctx->self, 6973, 6);
            } else {
                wrestler_move_pos_to_pelvis(ctx->self);
                s32 defender_anim = move_anim_id(ctx->rec_a, 1);
                wrestler_set_anim(ctx->self, defender_anim, 2);
            }
            ctx->self->turn_step = angle_diff(ctx->self->lockup_facing, ctx->self->facing) / 6;  // angle_diff
            ctx->self->aux_timer = 0;
            return;
        }
        if (w->place_action_flags & place_action_flags::RaisedPlace) {  // on a raised place
            if (opponent_flags & grapple_flags::CounterGrab) {
                target.x = w->point_120.x;
                target.z = ctx->self->point_120.z;
                Wrestler *self = ctx->self;
                self->lockup_facing = self->facing;
            } else {
                Vec3 off = {0.0f, 0.0f, 125.0f};
                point_at_offset(&ctx->rec_a->point_120, &off, ctx->rec_a->lockup_facing, &target);
                ctx->self->lockup_facing =
                    angle_add(ctx->rec_a->facing, ((u32)ctx->self->scratch_flags << 10) & 0x800);
            }
            anim = ctx->rec_a->anim_id + 1;
        } else {  // away from the opponent's edge
            target.x = w->point_120.x;
            target.z = ctx->self->point_120.z;
            switch (ctx->rec_a->ring_zone) {
            case ring_side::Far: target.z = 190.0f; break;
            case ring_side::Right: target.x = 190.0f; break;
            case ring_side::Near: target.z = -190.0f; break;
            case ring_side::Left: target.x = -190.0f; break;
            default: break;
            }
            Wrestler *opponent = ctx->rec_a;
            if (opponent->grapple_flags & grapple_flags::Rear) {
                anim = 8173;
                ctx->self->scratch_flags |= 1;
                ctx->self->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)ctx->rec_a->ring_zone);
            } else {
                ctx->self->lockup_facing =
                    angle_add(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)opponent->ring_zone), 2048);
                anim = 8171;
            }
        }
    }
    slide_vector_from_point(ctx->self, &target, 6);  // slide_vector: step_vec = (target - point_120) / 6, x and z
    wrestler_set_anim(ctx->self, anim, 3);
    ctx->self->turn_step = angle_diff(ctx->self->lockup_facing, ctx->self->facing) / 6;  // angle_diff
    ctx->self->aux_timer = 0;
}

// N64 0x80151148: a move with a flying effect sprite (kind 8 / 7, drawn by object_fx_draw).
// - Only when mode is 0, the animation player's byte 12 is set and the animation is at its frame
//   byte 13.
// - Takes a free object slot (into +0x2FC) and fills the 64-byte object record at 0x8016BF10: kind 8 /
//   flags 2 for byte 12 == 1, else kind 7 / flags 4.
// - Placed 20 ahead of joint +0xF8 along the facing at the two wrestlers' mean joint-+0x108 height;
//   angle and flight velocity from the distance to the other's joint +0x108.
// - Returns 1 when it spawned.
// No Mercy: object_spawn_for_move (0x8014291C).
// - The object table is at 0x8016BF10 with a 64-byte stride (No Mercy 0x8016AE10, 180) and its fields
//   are at other offsets (+0x10 s16 flags, position +0x14..+0x1C, angle +0x2C, velocity +0x30 / +0x34 /
//   +0x38, +0x3C = 0).
// - The kinds are 8 / 7 (No Mercy 32 / 31) with flags 2 / 4 (No Mercy 1 / 2).
// - The angle is copied as the integer line_xz writes (No Mercy converts segment_distance's float).
// - The per-slot byte cleared is at 0x800A4910 stride 92 (No Mercy 0x800A9C70 stride 140).
s32 object_spawn_for_move(Wrestler *w, Wrestler *other, s32 mode) {
    if (mode != 0)
        return 0;
    if (w->anim_player[12] == 0)
        return 0;
    if ((s32)w->anim_frame != (s32)w->anim_player[13])
        return 0;
    s32 slot = object_free_slot();
    if (slot == -1)
        return 0;
    u32 obj = A_OBJECTS + 64u * (u32)slot;  // the object records
    w->held_obj = slot;  // the object w holds (No Mercy's held_obj)
    if (w->anim_player[12] == 1) {
        mem_w32(obj, 8);
        mem_w16(obj + 0x10, 2);
    } else {
        mem_w32(obj, 7);
        mem_w16(obj + 0x10, 4);
    }
    u32 kind = mem_u32(obj);
    mem_w32(obj + 8, 0xFFFFFFFF);
    mem_w32(obj + 4, kind);
    // off.y is never written by the asm; point_at_offset does not read it
    Vec3 off = {0.0f, 0.0f, 20.0f}, at = {0.0f, 0.0f, 0.0f};
    point_at_offset(&wf<Vec3>(w, 0xF8), &off, w->facing, &at);
    mem_wf32(obj + 0x14, at.x);
    mem_wf32(obj + 0x1C, at.z);
    Vec3 *joint = &wf<Vec3>(w, 0x108), *other_joint = &wf<Vec3>(other, 0x108);
    mem_wf32(obj + 0x18, (f32)((f64)(joint->y + other_joint->y) * 0.5));
    struct { f32 dx; f32 dist; f32 dz; s32 angle; } seg;  // line_xz's 16-byte out
    line_xz(joint, other_joint, &seg);
    mem_w32(obj + 0x2C, (u32)seg.angle);
    mem_wf32(obj + 0x30, (f32)((f64)seg.dist * 0.12121212121212122));
    mem_wf32(obj + 0x34, (f32)(-((f64)seg.dist * 0.01)));
    f32 velocity_y = (f32)((f64)(other_joint->y - joint->y) * 0.03333333333333333);
    mem_w32(obj + 0x3C, 0);
    mem_wf32(obj + 0x38, velocity_y);
    mem_w8(A_OBJ_MODELS + 92u * (u32)slot, 0);  // per-slot byte (No Mercy's probe count at 0x800A9C70)
    return 1;
}

// N64 0x800F6E48: state 0x64, catching a whipped runner (attacker).
// - Every frame: the pair's bounds (state_bounds).
// - Step 0: the catch (the move after move_num, its style-0 animation, mode 3).
// - Step 1: the move's events (0x2480).
// No Mercy: state_5B_counter_runner (0x800E93D8). state_bounds runs first, before the step switch
// (No Mercy after it); no move_table_break call in step 1.
void state_64_counter_runner(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, ctx->slot, w->move_num + 1);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 3);
        ctx->self->state_step++;
        break;
    case 1:
        move_event(ctx, 0x2480);
        break;
    default:
        break;
    }
}

// N64 0x800F6F8C: state 0x66, a grapple move that chains into another, attacker.
// - The follow-up check (move_follow_up; nothing more when it takes over).
// - The bounds.
// - On the animation's frame anim_player[16] with the defender's reversal_flags 0x02 (and not 0x01 yet): the
//   attacker's reversal_flags 0x01, and the attacker plays style 1 of the defender's move (mode 1), the reversal.
// - Then the move's events (0x2480).
// No Mercy: state_5D_chain_move (0x800E9534). No move_table_break call.
void state_66_chain_move(WrestlerCtx *ctx) {
    if (move_follow_up(ctx))
        return;
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    u8 defender_flags = ctx->rec_a->reversal_flags;
    if (!(defender_flags & reversal_flags::ReversalPlayed)) {
        Wrestler *w = ctx->self;
        if (w->anim_frame == w->anim_player[16] && (defender_flags & reversal_flags::MoveReversal)) {
            w->reversal_flags |= reversal_flags::ReversalPlayed;
            wrestler_set_anim(ctx->self, move_anim_id(ctx->rec_a, 1), 1);
        }
    }
    move_event(ctx, 0x2480);
}

// N64 0x800F80E8: state 0x8C, the double-team's lead attacker.
// - Every frame: pose_flags 0x2000.
// - Step 0: the place (double_team_place), the move 163 / 164 / 165 by grapple_flags 0x1000 / 0x2000 /
//   0x4000, the own style animation by the grapple_flags side bits (mode 2), statistic 0, then step 1 the
//   same frame.
// - Step 1: the slide (double_team_slide) until it returns nonzero, then step 2.
// - Step 2: the bounds against rec_a and rec_d and the move's events (0).
// No Mercy: state_83_double_team_a (0x800EA574).
// - No grapple_flags 0x08 path (No Mercy's move_num + 1 on move_slot).
// - The move is picked by 0x1000 -> 163, 0x2000 -> 164, 0x4000 -> 165, each overriding the last, with
//   none of them set leaving it unset.
// - The side: 0x3000 sets it from 0x8000, then 0x4000 (not "else") overrides it from 0x80, with
//   neither left unset (No Mercy: 0x3000 ? 0x8000 : 0x80).
// - Step 0 falls straight into the slide without re-reading the step.
// - No move_table_break; stats_count takes two arguments here (No Mercy passes rec_a too).
void state_8C_double_team_a(WrestlerCtx *ctx) {
    ctx->self->pose_flags |= pose_flags::InMove;
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        double_team_place(ctx);
        u32 flags = ctx->self->grapple_flags;
        // ? the original keeps the move in s1 and sets it only when grapple_flags has 0x1000, 0x2000 or
        // 0x4000; with none of them s1 is whatever the caller left in it. 0 is assumed here.
        s32 move = 0;
        if (flags & grapple_flags::DoubleTeamFront)
            move = 163;
        if (flags & grapple_flags::DoubleTeamBothRear)
            move = 164;
        if (flags & grapple_flags::DoubleTeamOneRear)
            move = 165;
        wrestler_start_move(ctx->self, ctx->slot, move);
        flags = ctx->self->grapple_flags;
        // ? the side is kept in s2 and set only with grapple_flags 0x3000 or 0x4000; with neither, s2 is
        // whatever the caller left in it. 0 is assumed here.
        s32 side = 0;
        if (flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear))
            side = (flags & grapple_flags::DoubleTeamSide1) != 0;
        if (flags & grapple_flags::DoubleTeamOneRear)
            side = (flags & grapple_flags::Rear) != 0;
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, side), 2);
        stats_count(ctx->self, hit_stat::Landed);
        ctx->self->state_step++;
    }
        [[fallthrough]];
    case 1:
        if (double_team_slide(ctx))
            ctx->self->state_step++;
        break;
    case 2:
        state_bounds(w, ctx->rec_a, ctx->rec_d, 0);
        move_event(ctx, 0);
        break;
    default:
        break;
    }
}

// No N64 address of its own: the tail move_chain_check shares after the pair call (No Mercy's
// wrestler_pair_set_state_move, inlined there): place_action_flags 0x01 on both, then update_flags 0x02 on both.
static void move_chain_pair_flags(Wrestler *a, Wrestler *b) {
    a->place_action_flags |= place_action_flags::Busy;
    b->place_action_flags |= place_action_flags::Busy;
    a->update_flags |= update_flags::Updated;
    b->update_flags |= update_flags::Updated;
}

// N64 0x800FA8B8: what a grapple move chains into when it ends.
// - An end pose class (anim_player[7]) of 16 / 17 goes to the ground strikes (0x60 / 0x61, update_flags
//   0x01 on both).
// - Otherwise both reversal_flags lose 0x07.
// - With end pose 6 and no follow-up (move +4 == 0) both go straight back into the lock-up (0x54 /
//   0x55 at step 2, grapple_flags 0x880 plus the strong bit, 7006 / 7007; 1).
// - Record flags 0x1E00 (move +0x1C) chain into a pin (0x200: 0x4D / 0x4E) or a hold (0x4B / 0x4C).
// - A follow-up move runs:
//   - 186 / 188 / 190 the strong strike 0x23 at step 1;
//   - 192 / 194 / 196 / 198 the shoulder block 0x07 at step 1;
//   - 180-203 the strike counter 0x6D / 0x6E with a counter bit;
//   - 108-123 the move pair 0x58 / 0x59;
//   - the rear moves 73-80 (73-76 and 77-80 picked at random) and the rest a carry 0x68 / 0x69 or,
//     against a defender who can reverse, the moves 159 / 161 into the chain 0x66 / 0x67 or the
//     reversed carry.
// - 0 for a move without a follow-up, else 1.
// No Mercy: move_chain_check (0x800ECEEC).
// - The pose-16 / 17 branch (0x60 / 0x61, before the reversal_flags clear) is new.
// - The lock-up animations are 7006 / 7007 (No Mercy 11909 / 11910).
// - The record flags are at move +0x1C (No Mercy +0x20); the fall_move table is 0x800906B0.
// - The pin / hold pair is wrestler_pair_set_state plus update_flags 0x01 on both (No Mercy's
//   wrestler_pair_set_state_now).
// - The counter bits are set by a jump table that leaves them unset for 181 / 182 / 185 and the even
//   moves 188-202 (No Mercy 0).
// - reversal_check's result is used; the defender's reversal trait is attrs +0x30 (No Mercy +0x34).
// - wrestler_set_state / wrestler_set_state_now / wrestler_pair_set_state_move are inlined.
s32 move_chain_check(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if ((u32)(w->anim_player[7] - 16) < 2) {
        // end pose classes 16 / 17: into the ground strikes (0x60 the attacker, 0x61 the one down)
        anim_end_apply(w);
        anim_end_apply(o);
        wrestler_pair_set_state(w, state::MountAttacker, o, state::MountDefender);
        w->update_flags |= update_flags::RunAgain;
        o->update_flags |= update_flags::RunAgain;
        return 1;
    }
    w->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal);
    o->reversal_flags &= (u8)~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal);
    s16 follow = mem_s16(w->move + 4);
    if (w->anim_player[7] == 6 && follow == 0) {
        anim_end_apply(w);
        anim_end_apply(o);
        wrestler_set_state(w, state::LockupAttacker);  // (inlined in the original)
        w->state_step = 2;
        w->grapple_flags = (o->grapple_flags & grapple_flags::Strong) | (grapple_flags::Lockup | grapple_flags::Rear);
        w->count_timer = (w->grapple_flags & grapple_flags::Strong) ? 210 : 150;
        wrestler_set_anim(w, 7006, 1);
        o->count_timer = 0;
        o->grapple_flags = 0;
        wrestler_set_state(o, state::LockupDefender);  // (inlined in the original)
        o->state_step = 2;
        wrestler_set_anim(o, 7007, 1);
        return 1;
    }
    if (mem_u32(w->move + 0x1C) & 0x1E00) {
        // The move ends in a pin (record flag 0x200) or a hold.
        anim_end_height(w);
        anim_end_height(o);
        o->fall_move =
            (s16)mem_u16(A_MOVE_ANIMS + 1096u * (u32)(s32)(s8)w->move_slot + 2u * (u32)(s32)w->move_num);
        if (mem_u32(w->move + 0x1C) & 0x200)
            wrestler_pair_set_state(w, state::PinFromMoveAttacker, o, state::PinFromMoveDefender);
        else
            wrestler_pair_set_state(w, state::GroundHoldAttacker, o, state::GroundHoldDefender);
        w->update_flags |= update_flags::RunAgain;
        o->update_flags |= update_flags::RunAgain;
        stats_count(w, hit_stat::Landed);
        return 1;
    }
    if (follow == 0)
        return 0;
    s32 move_id = follow;
    if (move_id == 186 || move_id == 188 || move_id == 190) {
        w->pair_slot = -1;
        w->update_flags &= (u16)~update_flags::PairLeader;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::StrongStrike);  // (inlined in the original)
        w->state_step = 1;
        return 1;
    }
    if (move_id == 192 || move_id == 194 || move_id == 196 || move_id == 198) {
        w->pair_slot = -1;
        w->update_flags &= (u16)~update_flags::PairLeader;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::RunningShoulderBlock);  // (inlined in the original)
        w->state_step = 1;
        return 1;
    }
    anim_end_apply(w);
    anim_end_apply(o);
    if ((u32)(move_id - 180) < 24) {
        // A counter: the bit 0x6D / 0x6E read (jump table 0x80154DC0).
        // ? the bits are kept in s3 and set only for the cases below; for 181, 182, 185, 186 and the
        // even moves 188-202 s3 is whatever the caller left in it. 0 is assumed here.
        u32 bits = 0;
        switch (move_id - 180) {
        case 0: bits = 0; break;      // 180
        case 3: case 4: bits = counter_bits::Kick; break;  // 183 / 184
        case 7: bits = counter_bits::StrongStrike186; break;  // 187
        case 9: bits = counter_bits::StrongStrike188; break;  // 189
        case 11: bits = counter_bits::Lunge190; break;        // 191
        case 13: bits = counter_bits::Move192; break;         // 193
        case 15: bits = counter_bits::Move194; break;         // 195
        case 17: bits = counter_bits::Move196; break;         // 197
        case 19: bits = counter_bits::Move198; break;         // 199
        case 21: bits = counter_bits::Move200; break;         // 201
        case 23: bits = counter_bits::Move202; break;         // 203
        default: break;
        }
        w->counter_bits = bits;
        wrestler_pair_set_state(w, state::StrikeCounterAttacker, o, state::StrikeCounterDefender);
        move_chain_pair_flags(w, o);
        return 1;
    }
    if ((u32)(move_id - 108) < 16) {
        wrestler_start_move(w, w->slot, move_id);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        wrestler_set_anim(o, move_anim_id(w, 1), 1);
        w->grapple_flags |= grapple_flags::CornerSlumped;
        if (reversal_check(o, w))
            wrestler_start_move(o, w->slot, move_anim_offset(w, o, 0));  // inlined in the original
        wrestler_pair_set_state(w, state::MoveAttacker, o, state::MoveDefender);
        move_chain_pair_flags(w, o);
        return 1;
    }
    // 73-76 and 77-80 are sets to pick from at random.
    if ((u32)(move_id - 73) < 4)
        move_id = rand_pool_next() % 4 + 73;
    if ((u32)(move_id - 77) < 4)
        move_id = rand_pool_next() % 4 + 77;
    wrestler_start_move(w, w->slot, move_id);
    if ((u32)(move_id - 73) < 8) {
        // a rear move
        if (mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) {
            if (!(mem_u32(w->move + 0x1C) & 0x2000))
                wrestler_start_move(w, w->slot, 161);
            if (reversal_check(o, w)) {
                s32 reversal;
                if (w->move_num == 161)
                    reversal = 162;
                else
                    reversal = (w->move_num >= 77 ? 0x55 : 0) | 0x54;
                wrestler_start_move(o, o->slot, reversal);
                wrestler_set_anim(w, move_anim_id(o, 1), 1);
                wrestler_set_anim(o, move_anim_id(o, 0), 1);
                wrestler_pair_set_state(o, state::CarryMoveAttacker, w, state::CarryMoveDefender);  // the defender now carrying
                move_chain_pair_flags(o, w);
                return 1;
            }
        }
    } else {
        if (mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) {
            if (!(mem_u32(w->move + 0x1C) & 0x2000))
                wrestler_start_move(w, w->slot, 159);
            if (reversal_check(o, w)) {
                if (w->move_num == 159)
                    wrestler_start_move(o, o->slot, 160);
                else
                    wrestler_start_move(o, w->slot, move_anim_offset(w, o, 0));  // inlined in the original
            }
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_anim(o, move_anim_id(w, 1), 1);
            wrestler_pair_set_state(w, state::ChainMoveAttacker, o, state::ChainMoveDefender);
            move_chain_pair_flags(w, o);
            return 1;
        }
    }
    wrestler_set_anim(w, move_anim_id(w, 0), 1);
    wrestler_set_anim(o, move_anim_id(w, 1), 1);
    wrestler_pair_set_state(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);
    move_chain_pair_flags(w, o);
    return 1;
}

// N64 0x8012DDA0: state 0x0B, the Irish whip (the whipper; the opponent runs in 0x0C).
// - Step 0, the set-up: grapple_flags 0x1000000 / 0x2000000 when the whipper / the whipped lacks attrs +0x30
//   0x2000, the latter dropped for a grapple_flags 0x01 hold on an opponent not in meter_flags 0x04; the
//   opponent's run_flags 34, 0x40 for a strong hold; the distance kept at 0x8015DBE0 by slot.
//   - Animation 7193 (7203 with grapple_flags 0x100).
//   - The direction: with grapple_flags 0x100 the odd one from the opponent's dir, else the d-pad
//     (dpad_dir8 - 1) or, with none, the even direction (table 0x80153C70) nearest the whipper's back;
//     a direction within 768 of the whipper's facing becomes the nearest even / odd one by its parity.
//   - Then whip_target (the target): by the opponent's state_flags the shove pairs 0x0D / 0x0E (0x141;
//     +0x58 0x01 for 0x40, 0x08 for 0x100) or 0x0F / 0x10 (0x282; 0x02 for 0x80, 0x10 for 0x200), else
//     step 4.
//   - With 0x2000000 the give-up 7201 (7205 with 0x100), step 7.
//   - Else an odd direction with place_action_flags 0x08 sets the opponent's run_flags 0x08 without 0x02; otherwise
//     the turn per frame toward the direction over anim_player[4]; the opponent's dir the side; step 1.
// - Step 1: turning together (the whipper kept at the stored distance in front of the opponent), then
//   the release: 7195, or 7199 with 0x1000000; 7198 when the runner reverses (reversal_flags 0x04; step kept).
// - Step 2: the follow-through.
// - Step 3: the reversed whip (the roles swap).
// - Step 4: the distance again.
// - Step 5: count_timer frames of step_vec, turning, the opponent kept in front at the distance, facing it;
//   the follow (pair_follow, 2.0) while the opponent has state_flags 0x08, events 128.
// - Step 6: nothing.
// - Step 7: the give-up's follow, events 73.
// No Mercy: state_0B_whip_attacker (0x8011A580).
// - The direction and target are not No Mercy's whip_direction / whip_target: the direction is chosen
//   inline here and the target call (whip_target) leads to the pair states 0x0D-0x10 by the opponent's
//   state_flags.
// - The whip's trait is attrs +0x30 (No Mercy +0x34); the opponent's run_flags is set to 34 (No Mercy 33).
// - The distance is kept in the per-slot table 0x8015DBE0 (No Mercy +0x2D8).
// - The to-the-corner test is place_action_flags 0x08 and clears run_flags 0x02 (No Mercy location 0x01, clearing
//   0x01).
// - No cage whip (No Mercy's grapple_flags 0x10000000 and states 0xC2 / 0xC3).
// - The distance is kept by point_at_offset writing the whipper's pos directly (No Mercy translates).
// - Step 1's corner turn uses angle_to_corner on the opponent's dir.
// - Step 3 calls apply_damage (No Mercy hit_move_copy and spirit_exchange).
// - Step 4 does not place (No Mercy's pair_scripted_place) and steps 5 / 6 are a timed walk and nothing
//   (No Mercy a slide and the follow).
// - The follow is at 2.0 with mask 768 / 3072 and joints 0xFFFFE on state_flags 0x08 (No Mercy 4.0, 0,
//   2 on 0x18).
// - The events are 128 in step 5 and 73 in step 7 (No Mercy 0 in step 7).
// - Animations 7193 / 7203 / 7201 / 7205 / 7195 / 7199 / 7198 (No Mercy 11981 / 11991 / 11989 / 11993
//   / 11983 / 11987 / 11986).
void state_0B_whip_attacker(WrestlerCtx *ctx) {
    u32 dist_at = 0x8015DBE0 + 4u * (u32)ctx->slot;  // the whip's hold distance, by slot
    switch ((u32)(s32)ctx->self->state_step) {
    case 0: {
        Wrestler *self = ctx->self;
        Wrestler *o = ctx->rec_a;
        self->reversal_flags &= (u8)~reversal_flags::LockupReversal;
        self->pose_flags &= (u16)~pose_flags::FromBehind;
        o->pose_flags &= (u16)~pose_flags::FromBehind;
        if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
            self->grapple_flags |= grapple_flags::WhipTrip;
        if (!(mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
            self->grapple_flags |= grapple_flags::WhipResisted;
        if ((self->grapple_flags & grapple_flags::FinisherMode) && !(o->meter_flags & meter_flags::FinisherMode))
            self->grapple_flags &= (u32)~grapple_flags::WhipResisted;
        o->run_flags = (run_flags::ToSide | run_flags::Whipped);
        if (self->grapple_flags & grapple_flags::Strong)
            o->run_flags |= run_flags::StrongWhip;
        mem_wf32(dist_at, line_xz(&self->pos, &o->pos, nullptr));
        wrestler_set_anim(self, (self->grapple_flags & grapple_flags::CornerSlumped) ? 7203 : 7193, 2);
        s32 direction;
        // ? the nearest even / odd directions are kept in s4 / s5 and set only by the two searches
        // below (skipped with grapple_flags 0x100, and a search where no direction is under 2048 leaves its
        // one unset); unset, they are whatever the caller left in s4 / s5. 0 is assumed here.
        s32 best_even = 0;
        s32 best_odd = 0;
        if (self->grapple_flags & grapple_flags::CornerSlumped) {
            direction = (((s32)o->dir + 2) & 3) * 2 + 1;
        } else {
            // the even direction (table 0x80153C70, s32 angles by direction) nearest the whipper's back
            s32 best = 2048;
            for (s32 i = 0; i < 8; i += 2) {
                s32 diff = abs_i(angle_diff(angle_add(self->facing, 2048), mem_s32(A_DIR8_ANGLES + 4u * (u32)i)));
                if (diff < best) {
                    best = diff;
                    best_even = i;
                }
            }
            // the odd direction (angle_to_corner by side) nearest the whipper's back
            best = 2048;
            for (s32 i = 1; i < 8; i += 2) {
                s32 back = angle_add(self->facing, 2048);
                s32 diff = abs_i(angle_diff(back, angle_to_corner(self, i / 2)));
                if (diff < best) {
                    best = diff;
                    best_odd = i;
                }
            }
            direction = dpad_dir8(ctx->held2);
            if (direction == 0)
                direction = best_even;
            else
                direction = direction - 1;
        }
        // a direction within 768 of the whipper's own facing is replaced by the nearest one of its parity
        if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)direction), self->facing)) < 768)
            direction = (direction & 1) ? best_odd : best_even;
        if (whip_target(ctx, direction)) {
            Wrestler *target = ctx->rec_a;
            u16 target_flags = target->state_flags;
            if (target_flags & 0x141) {
                if (target_flags & 0x40) {
                    wrestler_pair_set_state_move(ctx->self, state::ShoveAtWallAttacker, target,
                                                 state::ShoveAtWallDefender);
                    ctx->self->scratch_flags |= 1;
                } else if (target_flags & 0x100) {
                    wrestler_pair_set_state_move(ctx->self, state::ShoveAtWallAttacker, target,
                                                 state::ShoveAtWallDefender);
                    ctx->self->scratch_flags |= 8;
                } else {
                    wrestler_pair_set_state_move(ctx->self, state::ShoveAtWallAttacker, target,
                                                 state::ShoveAtWallDefender);
                }
                return;
            }
            if (target_flags & 0x282) {
                if (target_flags & 0x80) {
                    wrestler_pair_set_state_move(ctx->self, state::PutOntoRaisedPlaceAttacker, target,
                                                 state::PutOntoRaisedPlaceDefender);
                    ctx->self->scratch_flags |= 2;
                } else if (target_flags & 0x200) {
                    wrestler_pair_set_state_move(ctx->self, state::PutOntoRaisedPlaceAttacker, target,
                                                 state::PutOntoRaisedPlaceDefender);
                    ctx->self->scratch_flags |= 0x10;
                } else {
                    wrestler_pair_set_state_move(ctx->self, state::PutOntoRaisedPlaceAttacker, target,
                                                 state::PutOntoRaisedPlaceDefender);
                }
                return;
            }
            ctx->self->state_step = 4;
            return;
        }
        self = ctx->self;
        if (self->grapple_flags & grapple_flags::WhipResisted) {
            // the whipped wrestler resists: the whipper gives up
            wrestler_set_anim(self, (self->grapple_flags & grapple_flags::CornerSlumped) ? 7205 : 7201, 2);
            ctx->self->state_step = 7;
            return;
        }
        if ((direction & 1) && (self->place_action_flags & place_action_flags::InRing)) {
            ctx->rec_a->run_flags &= (u16)~run_flags::ToSide;
            ctx->rec_a->run_flags |= run_flags::ToCorner;
        } else {
            s32 angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)direction);
            s32 turn = angle_diff(angle, angle_add(ctx->self->facing, 2048));
            Wrestler *w = ctx->self;
            // the original traps (break) when anim_player[4] is 0.
            w->turn_step = VP_DIV(turn, (s32)w->anim_player[4]);
        }
        ctx->rec_a->dir = (s16)(direction / 2);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        if (!(ctx->self->grapple_flags & grapple_flags::WhipTrip)) {
            Wrestler *o = ctx->rec_a;
            if (o->run_flags & run_flags::ToCorner) {
                s32 turn = angle_diff(angle_to_corner(o, o->dir), ctx->rec_a->facing);
                Wrestler *self = ctx->self;
                s32 n = self->anim_frames_left;
                if (n == 0)
                    n = 1;
                self->turn_step = VP_DIV(turn, n);
            }
            ctx->self->facing = angle_add(ctx->self->facing, ctx->self->turn_step);
            ctx->rec_a->facing = angle_add(ctx->rec_a->facing, ctx->self->turn_step);
            // the whipper kept at the stored distance in front of the opponent (x / z of its pos)
            // ? off.y is left unset on the stack by the asm; point_at_offset reads only x / z.
            Vec3 off = {0.0f, 0.0f, mem_f32(dist_at)};
            Wrestler *opponent = ctx->rec_a;
            point_at_offset(&opponent->pos, &off, opponent->facing, &ctx->self->pos);
        }
        Wrestler *self = ctx->self;
        if (self->anim_frames_left > 0)
            break;
        if (self->grapple_flags & grapple_flags::CornerSlumped)
            whip_place_runner(self, ctx->rec_a);
        if (ctx->rec_a->reversal_flags & reversal_flags::LockupReversal) {
            wrestler_set_anim(ctx->self, 7198, 0);  // the runner reverses: finishing the whip
            return;
        }
        self = ctx->self;
        // ? the asm tests the top byte of grapple_flags (lbu +0x50) bit 0, i.e. grapple_flags 0x1000000.
        wrestler_set_anim(self, ((u8)(self->grapple_flags >> 24) & 1) ? 7199 : 7195, 0);
        ctx->self->state_step++;
        break;
    }
    case 2:
        if (!(ctx->self->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
        move_event(ctx, 0);
        return;
    case 3: {
        Wrestler *self = ctx->self;
        if (self->anim_frames_left > 0)
            break;
        // the reversed whip: the roles have swapped, turn both round and release
        wrestler_set_generic_move(self, 4);
        apply_damage(ctx->self, ctx->self, ctx->rec_a);
        ctx->self->facing = angle_add(ctx->self->facing, 2048);
        ctx->rec_a->facing = angle_add(ctx->rec_a->facing, 2048);
        whip_place_runner(ctx->self, ctx->rec_a);
        s32 anim = 7199;
        if (ctx->rec_a->grapple_flags & grapple_flags::WhipTrip)
            wrestler_set_generic_move(ctx->self, 5);
        else
            anim = 7195;
        wrestler_set_anim(ctx->self, anim, 0);
        ctx->self->state_step--;
        break;
    }
    case 4:
        mem_wf32(dist_at, line_xz(&ctx->self->pos, &ctx->rec_a->pos, nullptr));
        ctx->self->state_step++;
        [[fallthrough]];
    case 5: {
        Wrestler *self = ctx->self;
        self->count_timer--;
        // ? count_timer is u16 in types.h; the asm reads it back signed (lh) for the test.
        if ((s16)ctx->self->count_timer >= 0) {
            wrestler_translate(ctx->self, &ctx->self->step_vec);
            ctx->self->facing = angle_add(ctx->self->facing, ctx->self->turn_step);
            ctx->rec_a->facing = angle_add(ctx->self->facing, 2048);
            // the opponent kept at the stored distance in front of the whipper (x / z of its pos)
            // ? off.y is left unset on the stack by the asm; point_at_offset reads only x / z.
            Vec3 off = {0.0f, 0.0f, mem_f32(dist_at)};
            Wrestler *w = ctx->self;
            point_at_offset(&w->pos, &off, w->facing, &ctx->rec_a->pos);
        }
        if (ctx->rec_a->state_flags & 8) {
            u16 mask = (ctx->self->dir & 1) ? 3072 : 768;
            pair_follow(ctx->self, ctx->rec_a, nullptr, 2.0f, mask, 0xFFFFE);
        }
        move_event(ctx, 128);
        return;
    }
    case 7:
        pair_follow(ctx->self, ctx->rec_a, nullptr, 1.0f, 0, 2);
        move_event(ctx, 73);
        return;
    default:  // 6 and above 7: nothing
        return;
    }
    // steps 1 and 3 end here: the pair's bounds unless the opponent was slumped in the corner
    if (!(ctx->self->grapple_flags & grapple_flags::CornerSlumped))
        keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
}

// N64 0x8012E694: state 0x0C, the whipped wrestler (the whipper is in 0x0B).
// - Step 0: the whipper's animation + 1 (mode 2); with state_flags 0x0C step 4, a resisted whip (the
//   whipper's grapple_flags 0x2000000) step 6, else 1.
// - Step 1: the bounds (not with the whipper's grapple_flags 0x100); at the end of the animation either the
//   reversed whip (reversal_flags 0x04: 7197, the pair 0x0B / 0x0C with the roles swapped, both at step 3, the new
//   whipper's grapple_flags the old one's 0x100, run_flags and dir copied to the new runner) or the whipper's
//   animation + 1 (step 2).
// - Step 2: tripped (7200: bounds 4.0 and event 594) or, the animation over, the run (rebound_count 0,
//   step_vec at walk speed along the facing, state 3 at step 2).
// - Step 3: the reversed whip's wait (the whipper's animation + 1, back to step 2).
// - Step 4: the follow (pair_follow, 2.0, mask 768 / 3072 by dir) while state_flags 0x08, events 2645.
// - Step 5: nothing.
// - Step 6: the resisted whip's follow (events 0).
// No Mercy: state_0C_whip_runner (0x8011AC94).
// - Step 0 tests state_flags 0x0C (No Mercy 0x1C).
// - walk_speed is called (w, nullptr, 2) (No Mercy class 8) and rebound_count is cleared first.
// - Step 4 has no reversal, no landing sound and one event 2645 (No Mercy: the reversal at the
//   animation's reversal frame, the sound on frame 29 / 109 and events 2657 / 2658 / 2645 / 2646); its
//   follow is at 2.0 with the dir mask and joints 0xFFFFE on state_flags 0x08 (No Mercy 4.0, 0 on 0x18).
// - Step 5 does nothing (No Mercy shares step 4's follow); step 6's events are 0 (No Mercy 73).
// - Animations 7197 / 7200 (No Mercy 11985 / 11988).
void state_0C_whip_runner(WrestlerCtx *ctx) {
    switch ((u32)(s32)ctx->self->state_step) {
    case 0: {
        wrestler_set_anim(ctx->self, ctx->rec_a->anim_id + 1, 2);
        Wrestler *runner = ctx->self;
        if (runner->state_flags & 0xC)
            runner->state_step = 4;
        else if (ctx->rec_a->grapple_flags & grapple_flags::WhipResisted)
            runner->state_step = 6;
        else
            runner->state_step++;
        return;
    }
    case 1: {
        if (!(ctx->rec_a->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
        Wrestler *runner = ctx->self;
        if (runner->anim_frames_left > 0)
            return;
        if (runner->reversal_flags & reversal_flags::LockupReversal) {
            // the runner reverses the whip: it becomes the whipper
            wrestler_set_anim(runner, 7197, 0);
            wrestler_pair_set_state_move(ctx->self, state::IrishWhipAttacker, ctx->rec_a, state::IrishWhipRunner);  // the roles swapped
            ctx->self->state_step = 3;
            ctx->rec_a->state_step = 3;
            ctx->self->grapple_flags = ctx->rec_a->grapple_flags & grapple_flags::CornerSlumped;
            ctx->rec_a->run_flags = ctx->self->run_flags;
            ctx->rec_a->dir = ctx->self->dir;
            return;
        }
        wrestler_set_anim(runner, ctx->rec_a->anim_id + 1, 0);
        ctx->self->state_step++;
        return;
    }
    case 2: {
        if (ctx->self->anim_id == 7200) {
            // tripped by the whipper
            keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
            move_event(ctx, 594);
            return;
        }
        if (!(ctx->rec_a->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
        Wrestler *runner = ctx->self;
        if (runner->anim_frames_left > 0)
            return;
        runner->rebound_count = 0;
        f32 speed = walk_speed(ctx->self, nullptr, 2);
        Wrestler *w = ctx->self;
        vec_from_angle(w->facing, speed, &w->step_vec);
        wrestler_set_state_now(ctx->self, state::Running);
        ctx->self->state_step = 2;
        return;
    }
    case 3: {
        if (!(ctx->self->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
        Wrestler *runner = ctx->self;
        if (runner->anim_frames_left > 0)
            return;
        wrestler_set_anim(runner, ctx->rec_a->anim_id + 1, 0);
        ctx->self->state_step--;
        return;
    }
    case 4: {
        Wrestler *runner = ctx->self;
        if (runner->state_flags & 8) {
            u16 mask = (runner->dir & 1) ? 3072 : 768;
            pair_follow(ctx->self, ctx->rec_a, nullptr, 2.0f, mask, 0xFFFFE);
        }
        move_event(ctx, 2645);
        return;
    }
    case 6:
        pair_follow(ctx->self, ctx->rec_a, nullptr, 1.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:  // 5 and above 6: nothing
        return;
    }
}

// N64 0x8013B7BC: the lock-up's time limit: 90 frames against an opponent in a meter_flags 0x0C mode,
// 210 for a strong (grapple_flags 0x04) lock-up, else 150.
// No Mercy: lockup_time_limit (0x80128328). The opponent's mode mask is meter_flags 0x0C (No Mercy 0x04).
s32 lockup_time_limit(const Wrestler *w, const Wrestler *other) {
    if (other->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost))
        return 90;
    return (w->grapple_flags & grapple_flags::Strong) ? 210 : 150;
}

// N64 0x8013EC74: keeps a wrestler in bounds the way its state's row of the table 0x80153E30 says.
// - A row is 20 bytes: state, partner's state, third's state (s16), the pair scale (f32 +8), joints (+0x0C),
//   the own scale (f32 +0x10); state -1 ends the table.
// - With the partner (or third) in the row's state: keep_in_bounds against them at the pair scale up to the
//   animation player's limits.
// - Else keep_in_bounds alone at the own scale.
// - Returns what keep_in_bounds returns, 0 for no row.
// No Mercy: state_bounds (0x8012CA7C). Calls keep_in_bounds directly (No Mercy pair_follow /
// keep_in_bounds_self, which this inlines): (w, other, other2, pair scale, anim_player, -, -, mask,
// joints, 1) or (w, -, -, own scale, -, -, -, mask, joints, 1); the table is at 0x80153E30.
u32 state_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, u16 mask) {
    for (u32 row = 0x80153E30; mem_s16(row) != -1; row += 20) {
        if (mem_s16(row) != w->state)
            continue;
        if (other2 && mem_s16(row + 4) != other2->state)
            other2 = nullptr;
        // ? `other` is read without a null check, as in No Mercy.
        if (mem_s16(row + 2) != other->state)
            other = nullptr;
        if (!other && !other2)
            return keep_in_bounds(w, nullptr, nullptr, mem_f32(row + 16), nullptr, nullptr, nullptr, mask,
                                  mem_u32(row + 12), 1);
        return keep_in_bounds(w, other, other2, mem_f32(row + 8), w->anim_player, nullptr, nullptr, mask,
                              mem_u32(row + 12), 1);
    }
    return 0;
}

// N64 0x80144710: state 0x8F, a grapple from the floor, attacker.
// - Step 0: the animation (floor_grapple_anim), then step 1 the same frame.
// - Step 1: the slide (floor_grapple_slide) until it returns nonzero, then step 2.
// - Step 2: with the opponent's +0x58 bits 0x06 pair_follow (4.0, mask 0, joints 2), else state_bounds; then
//   the move's events (0).
// No Mercy: state_86_floor_grapple_attacker (0x801332F0). The pair_follow test is the opponent's
// +0x58 (scratch_flags) & 6 only (No Mercy also location 0x3C0).
void state_8F_floor_grapple_attacker(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        floor_grapple_anim(ctx);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1:
        if (floor_grapple_slide(ctx))
            ctx->self->state_step++;
        break;
    case 2:
        // ? +0x58 (types.h: scratch_flags) tested as flag bits 0x06; the joints word passed is the
        // step (2) left in v1.
        if (ctx->rec_a->scratch_flags & 6)
            pair_follow(ctx->self, ctx->rec_a, nullptr, 4.0f, 0, 2);
        else
            state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
        move_event(ctx, 0);
        break;
    default:
        break;
    }
}

// N64 0x801447F4: the opponent pulled down from above (state 0x90): place_action_flags 0x100 every frame.
// - Step 0: the floor-grapple animation.
// - Step 1: the slide (when it ends with scratch_flags 0x06 the place bits of place_action_flags become 0x20).
// - Step 2: the bounds (scratch_flags 0x06: pair_follow 6.0, else state_bounds) and move_event with bits by
//   the animation.
// No Mercy: state_87_pulled_from_above (0x801333E4).
// - The place bits are set when the slide ends (place_action_flags &= 0xFF87, |= 0x20), not in step 0 (No Mercy:
//   location = 4).
// - With scratch_flags 0x06 step 2 calls pair_follow (No Mercy: no bounds call).
// - The state_bounds mask test reads place_action_flags 0x40 (No Mercy: location 0x3C0).
// - The animation ids and their bits are this game's.
void state_90_pulled_from_above(WrestlerCtx *ctx) {
    ctx->self->place_action_flags |= place_action_flags::BetweenPlaces;
    Wrestler *w = ctx->self;
    s16 step = w->state_step;
    if (step == 0) {
        floor_grapple_anim(ctx);
        ctx->self->state_step++;
        step = 1;  // falls into the slide this frame
    }
    if (step == 1) {
        if (floor_grapple_slide(ctx)) {
            w = ctx->self;
            if (w->scratch_flags & 6) {
                w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::OnFloor;  // place bits 0x20
                w = ctx->self;
            }
            w->state_step++;
        }
        return;
    }
    if (step != 2)
        return;
    Wrestler *o = ctx->rec_a;
    u16 counter_flags = w->scratch_flags;
    if (counter_flags & 6) {
        if (counter_flags & 4) {
            u16 mask = (w->anim_frame < 17) ? 0xC00 : 0;
            pair_follow(ctx->self, ctx->rec_a, nullptr, 6.0f, mask, 0xFFFFE);
        } else {
            pair_follow(ctx->self, ctx->rec_a, nullptr, 6.0f, 3072, 0xFFFFE);
        }
    } else {
        u16 mask = 0;
        if (!(counter_flags & 1) && !(w->place_action_flags & place_action_flags::RaisedPlace))
            mask = (o->ring_zone & 1) ? 3072 : 768;
        state_bounds(ctx->self, ctx->rec_a, nullptr, mask);
    }
    u32 bits = 512;
    switch (ctx->self->anim_id) {
    case 8173: bits = 0x251; break;  // 593
    case 6973: bits = 591; break;
    case 8171: bits = 0x250; break;  // 592
    case 8261: bits = 0x250; break;  // 592
    case 8259: bits = 601; break;
    case 8263: bits = 0x251; break;  // 593
    default: break;
    }
    move_event(ctx, bits & 0xFFFF);
}

// N64 0x80144AB0: the defender of the floor-to-apron grapple (state 0x9F): place_action_flags 0x100 every
// frame; step 0 the floor-grapple animation, step 1 the slide, step 2 move_event 0x200.
// No Mercy: state_9D_floor_to_apron_grappled (0x80133624). The every-frame bit is place_action_flags 0x100 (No
// Mercy: location 0x1000); otherwise no difference found.
void state_9F_floor_to_apron_grappled(WrestlerCtx *ctx) {
    ctx->self->place_action_flags |= place_action_flags::BetweenPlaces;
    s16 step = ctx->self->state_step;
    if (step == 0) {
        floor_grapple_anim(ctx);
        ctx->self->state_step++;
        step = 1;  // falls into the slide this frame
    }
    if (step == 1) {
        if (floor_grapple_slide(ctx))
            ctx->self->state_step++;
    } else if (step == 2) {
        move_event(ctx, 512);
    }
}

// N64 0x80145098: the floor grapples' slide: while aux_timer < 6, moves by step_vec, turns facing by
// turn_step and counts aux_timer up, returning 0; after that sets facing to lockup_facing and returns 1.
// No Mercy: floor_grapple_slide (0x80133C58). When the slide is over this game also writes facing =
// lockup_facing (+0xA0) on every call before returning 1 (No Mercy only returns 1).
s32 floor_grapple_slide(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if ((s16)w->aux_timer >= 6) {
        w->facing = w->lockup_facing;  // the slide's end facing
        return 1;
    }
    wrestler_translate(w, &w->step_vec);
    w = ctx->self;
    w->facing = angle_add(w->facing, w->turn_step);
    w = ctx->self;
    w->aux_timer = (u16)(w->aux_timer + 1);
    return 0;
}

// N64 0x80151308: the texture stamp of a move: 7 frames after the player's frame byte 13 of a move
// with byte 12 set, stamps the mark of the object it spawned (its slot, the low half of held_obj, s16 at +0x2FE)
// on the opponent's model (texture_stamp_by_class; rendering).
// No Mercy: move_texture_stamp (0x80142AE4). The slot is read from +0x2FE (No Mercy: +0x3E); the stamp
// is called by its N64 name here (No Mercy: host_texture_stamp).
void move_texture_stamp(Wrestler *w, Wrestler *other) {
    if (w->anim_player[12] != 0 && w->anim_frame == w->anim_player[13] + 7)
        texture_stamp_by_class(other->slot, wf<s16>(w, 0x2FE));
}

// N64 0x800FB940: whether the wrestler may do move `move` (callers' comment: No Mercy's
// move_allowed).
// - Each listed move needs its bit in the attrs move-set word (attrs +0x38, u16) and its place, read
//   from grapple_flags.
// - 102 / 103 (at a runner whipped or reversed), 257 / 262 (from the turnbuckle) and 275 (from the apron) need
//   their bit and, in place of grapple_flags, meter_flags 0x04, and read the
//   other wrestler `o`'s place_action_flags (run_flags too for 102 / 103).
// - Move 107 and any move not listed: 0.
s32 move_allowed(const Wrestler *w, const Wrestler *o, s32 move) {
    u32 flags = w->grapple_flags;
    u16 set_bit = 0;
    switch (move) {
    case 70:
        if (!(flags & grapple_flags::Lockup) || !(flags & grapple_flags::FinisherMode) || !(flags & grapple_flags::Strong) ||
            (flags & grapple_flags::Rear))
            return 0;
        return (mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1) != 0;
    case 81:
        if (!(flags & grapple_flags::Lockup) || !(flags & grapple_flags::FinisherMode) || !(flags & grapple_flags::Strong) ||
            !(flags & grapple_flags::Rear))
            return 0;
        return (mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x2) != 0;
    case 71:
        if (!(flags & grapple_flags::Lockup) || !(flags & grapple_flags::FinisherTauntBoost) || !(flags & grapple_flags::Strong) ||
            (flags & grapple_flags::Rear))
            return 0;
        return (mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x4) != 0;
    case 82:
        if (!(flags & grapple_flags::Lockup) || !(flags & grapple_flags::FinisherTauntBoost) || !(flags & grapple_flags::Strong) ||
            !(flags & grapple_flags::Rear))
            return 0;
        return (mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x8) != 0;
    case 147:
        if (!(flags & grapple_flags::DefenderOnApron))
            return 0;
        set_bit = mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x200;
        break;
    case 151:
        if (!(flags & grapple_flags::AttackerOnApron))
            return 0;
        set_bit = mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x400;
        break;
    case 128:
        if (!(flags & grapple_flags::CornerSlumped))
            return 0;
        set_bit = mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x80;
        break;
    case 138:
        if (!(flags & grapple_flags::CornerSlumped))
            return 0;
        if (!(flags & grapple_flags::Rear))
            return 0;
        set_bit = mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x100;
        break;
    case 102:
    case 103: {
        if (!(mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x10))
            return 0;
        if (!(w->meter_flags & meter_flags::FinisherMode))
            return 0;
        u16 other_flags = o->place_action_flags;
        if (!(other_flags & place_action_flags::Running))
            return 0;
        if (!(o->run_flags & (run_flags::Whipped | run_flags::RopeReversal)))
            return 0;
        return (w->place_action_flags & other_flags & (place_action_flags::InRing | place_action_flags::OnFloor)) != 0;
    }
    case 275:
    case 257:
        if (!(mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & (move == 275 ? 0x2000 : 0x800)))
            return 0;
        if (!(w->meter_flags & meter_flags::FinisherMode))
            return 0;
        if (o->place_action_flags & place_action_flags::Down)
            return 0;
        return 1;
    case 262:
        if (!(mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1000))
            return 0;
        if (!(w->meter_flags & meter_flags::FinisherMode))
            return 0;
        return (o->place_action_flags & place_action_flags::Down) != 0;  // the opposite of 257 / 275
    default:  // 107 and every other move
        return 0;
    }
    // 147 / 151 / 128 / 138: the move-set bit, then grapple_flags 0x01 and 0x04 both set.
    if (!set_bit)
        return 0;
    return (flags & (grapple_flags::FinisherMode | grapple_flags::Strong)) == (grapple_flags::FinisherMode | grapple_flags::Strong);
}

// N64 0x8012D6F4: state 0x89, held from behind (paired with 0x88, the holder).
// - Step 0: when the holder has grapple_flags 0x20 (from the apron) or +0x58 0x18 the slide into place with
//   the holder's animation + 1, else 7936 and step 2.
// - Step 2: when that ends, the holder's animation + 1, the escape time (escape_time op 5, 1.5 times
//   with the holder's grapple_flags 0x04) and the mash count reset.
// - Step 3: without the holder's 0x20 / 0x18 byte +0x72 |= 0x12. While the holder is in 0x88: its
//   state_flags 0x04 takes the next step at once, else the escape time runs out (recover_tick, faster
//   with mashing) and it breaks out (the holder's state_flags 0x02), or with the control stick pushed
//   (stick_pushed) the time is put back to 0 and it stays held; kept in bounds (none with grapple_flags 0x20 or
//   +0x58 0x10; +0x58 0x08 keep_in_bounds_pair_mask mask 0x300; else keep_in_bounds_pair). When it
//   lets go, on.
// - Step 4: the end animation (8277 / 7934 / 7942 / 7940).
// - Step 5: place_action_flags 0x01, kept in bounds, events.
// No Mercy: state_80_rear_held (0x8011A06C), found by reading (the group file paired it with
// state_8C_lift_object, which is a different function).
// - The holder's +0x58 bits 0x18 (none in No Mercy) take the slide-in path, skip the +0x72 flags, pick
//   the bounds and give the end 8277.
// - The non-apron start is 7936 mode 0 (No Mercy 12642 mode 6).
// - pair_scripted_place takes a third argument 0.
// - The flags set in step 3 are byte +0x72 0x12 (No Mercy action_flags 0x280) and in step 5 place_action_flags 0x01
//   (No Mercy action_flags 0x01).
// - The bounds in step 3 have the +0x58 0x10 / 0x08 cases.
void state_89_carried_escape(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        if (!(o->grapple_flags & grapple_flags::FromApron) && !(o->scratch_flags & 0x18)) {
            wrestler_set_anim(w, 7936, 0);
            w->state_step = 2;
            return;
        }
        pair_scripted_place(w, o, 0);
        wrestler_set_anim(w, o->anim_id + 1, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        s32 escape_frames = escape_time(w, o, 5);  // the escape time (No Mercy's escape_time)
        w->escape = (s16)escape_frames;
        if (o->grapple_flags & grapple_flags::Strong)  // a strong hold: half as long again
            w->escape = (s16)(escape_frames + (s16)escape_frames / 2);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    }
    case 3:
        if (!(o->grapple_flags & grapple_flags::FromApron) && !(o->scratch_flags & 0x18))
            w->hold_flags |= (hold_flags::RearHold | hold_flags::Held);  // No Mercy's action_flags 0x280 here
        if (o->state != state::RearHoldAttacker) {  // 0x88: the holder lets go
            w->state_step++;
            return;
        }
        if (o->state_flags & 4) {
            wrestler_set_step(w, -1);
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->stick_pushed)
                w->escape = 0;
            else
                o->state_flags |= 2;  // broke out
        }
        if (o->grapple_flags & grapple_flags::FromApron)
            return;
        if (o->scratch_flags & 0x10)
            return;
        if (o->scratch_flags & 8)
            keep_in_bounds_pair_mask(w, o, nullptr, 2.0f, 768, 2);
        else
            keep_in_bounds_pair(w, o, nullptr, 2.0f, 2);
        return;
    case 4: {
        s32 anim;
        if (o->scratch_flags & 0x18)
            anim = 8277;
        else if (o->grapple_flags & grapple_flags::FromApron)
            anim = 7934;  // from the apron
        else if (o->state != state::RearHoldAttacker)
            anim = 7942;
        else
            anim = (o->state_flags & 1) ? 7940 : 7942;  // the holder let go (0x1F04), else 0x1F06
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 5:
        w->place_action_flags |= place_action_flags::Busy;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012E9C0: the whip target for `direction` (0-7) from state_0B_whip_attacker: whether the
// whip can be thrown that way from where the whipper stands, and if so sets it up.
// - Needs grapple_flags 0x04 (and not grapple_flags 0x2000000 when the opponent's attrs +0x30 has 0x04).
// - In the ring (place_action_flags 0x08), an odd direction whose corner is behind the whipper (the facing within
//   767 of the corner's way into the ring, table 0x80153C40): a
//   corner whip when point_120 is past 150 on both axes toward that corner, aimed at (+-190,
//   +-190), opponent state_flags 0x04, animation 7211.
// - In the ring, an even direction whose side is behind the whipper (the facing within 1535 of the
//   side's way into the ring, table 0x80153C20): needs point_120 past 130 toward
//   that side and aims at 190 on that axis; then with 0x800B5D14 == 4, direction 0 and
//   |pos.x| < 160 opponent state_flags 0x40, else (unless match rules 0x400) 0x01.
// - On place_action_flags 0x20 (even direction only): with 0x800B5D14 == 4 and pos.z > 280, sides 1 / 3 by
//   pos.x in (-240, -140) / (140, 240) aim x at -+180 (0x200); else point_120 in a band 280-380 off
//   centre (|other axis| < 230) aims at 320 on that axis (0x02); else beyond 528 in z (sides 1 / 3
//   by x past 40, aim x +-100) or beyond 428 (side 0 with |x| > 140, aim z 488; side 1 x > 428, aim
//   x 488; side 2 z < -428, aim z -488; side 3 x < -380, aim x -488), state_flags 0x08 and
//   animation 7211.
// - On place_action_flags 0x40 (even direction, pos.z < 528): side 1 / 3 with pos.x past 40 aim x +-100
//   (0x100), side 2 with pos.z < 330 aim z 270 (0x80); side 1 / 3 are undone (0x100 cleared, 0
//   returned) under match rules 0x400.
// - A set-up whip: step_vec toward the aim over 15 frames (y unused), both wrestlers' dir
//   direction / 2, turn_step 1/15 of the turn that puts its back to the direction, count_timer 15, and with opponent
//   state_flags 0x0C the animation (mode 2).
// - Returns 1 when set up.
s32 whip_target(WrestlerCtx *ctx, s32 direction) {
    Wrestler *w = ctx->self;
    u32 flags = w->grapple_flags;
    if (!(flags & grapple_flags::Strong))
        return 0;
    s32 found = 0;
    s32 frames = 0;    // s4
    s32 angle = 0;     // s5: the angle opposite to the direction
    s32 anim = 0;      // s6
    bool anim_set = false;
    Vec3 to;           // sp+0x10; the callee reads x and z only
    to.y = 0.0f;       // ? never written on the odd-direction path; unused by step_xz_over_frames
    s32 side_index = direction / 2;
    if ((mem_u32(ctx->rec_a->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (flags & grapple_flags::WhipResisted))
        return 0;
    u16 where = w->place_action_flags;
    if (where & place_action_flags::InRing) {  // in the ring
        if (direction & 1) {
            // a corner whip
            if (!(abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)side_index), w->facing)) < 768))  // angle_diff
                return 0;
            switch (side_index) {
            case ring_corner::FarRight:
                if (150.0 < (f64)ctx->self->point_120.x && 150.0 < (f64)ctx->self->point_120.z) {
                    found = 1;
                    to.x = 190.0f;
                    to.z = 190.0f;
                }
                break;
            case ring_corner::NearRight:
                if (150.0 < (f64)ctx->self->point_120.x && (f64)ctx->self->point_120.z < -150.0) {
                    found = 1;
                    to.x = 190.0f;
                    to.z = -190.0f;
                }
                break;
            case ring_corner::NearLeft:
                if ((f64)ctx->self->point_120.x < -150.0 && (f64)ctx->self->point_120.z < -150.0) {
                    found = 1;
                    to.x = -190.0f;
                    to.z = -190.0f;
                }
                break;
            case ring_corner::FarLeft:
                if ((f64)ctx->self->point_120.x < -150.0 && 150.0 < (f64)ctx->self->point_120.z) {
                    found = 1;
                    to.x = -190.0f;
                    to.z = 190.0f;
                }
                break;
            default:
                break;
            }
            if (!found)
                return 0;
            frames = 15;
            ctx->rec_a->state_flags |= 4;
            angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(direction / 2));
            anim = 7211;
            anim_set = true;
        } else {
            if (!(abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side_index), w->facing)) < 1536))  // angle_diff
                return 0;
            to = ctx->self->pos;  // (the original copies pos and facing, 16 bytes)
            switch (side_index) {
            case ring_side::Far:
                if (130.0 < (f64)ctx->self->point_120.z) {
                    found = 1;
                    to.z = 190.0f;
                }
                break;
            case ring_side::Right:
                if (130.0 < (f64)ctx->self->point_120.x) {
                    found = 1;
                    to.x = 190.0f;
                }
                break;
            case ring_side::Near:
                if ((f64)ctx->self->point_120.z < -130.0) {
                    found = 1;
                    to.z = -190.0f;
                }
                break;
            case ring_side::Left:
                if ((f64)ctx->self->point_120.x < -130.0) {
                    found = 1;
                    to.x = -190.0f;
                }
                break;
            default:
                break;
            }
            if (!found)
                return 0;
            if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && direction / 2 == ring_side::Far &&  // ? 0x800B5D14: the ring / arena kind
                (f64)absf(ctx->self->pos.x) < 160.0) {
                ctx->rec_a->state_flags |= 0x40;
                angle = mem_s32(A_SIDE_IN_ANGLES);
                frames = 15;
            } else {
                if (g_match_rules & match_rules::OverTheTop)
                    return 0;
                frames = 15;
                ctx->rec_a->state_flags |= 1;
                angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(direction / 2));
            }
        }
    } else if (where & place_action_flags::OnFloor) {
        if (direction & 1)
            return 0;
        if (!(abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side_index), w->facing)) < 1536))  // angle_diff
            return 0;
        to = ctx->self->pos;  // (pos and facing, 16 bytes)
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && 280.0 < (f64)ctx->self->pos.z) {
            Wrestler *self = ctx->self;
            if (side_index == ring_side::Right) {
                f64 x = (f64)self->pos.x;
                if (-240.0 < x && x < -140.0) {
                    found = 1;
                    to.x = -180.0f;
                }
            } else if (side_index == ring_side::Left) {
                f64 x = (f64)self->pos.x;
                if (x < 240.0 && 140.0 < x) {
                    found = 1;
                    to.x = 180.0f;
                }
            }
        }
        frames = 15;
        if (found) {
            ctx->rec_a->state_flags |= 0x200;
        } else {
            Wrestler *self = ctx->self;
            switch (direction / 2) {
            case ring_side::Far: {
                f64 z = (f64)self->point_120.z;
                if (-380.0 < z && z < -280.0) {
                    f64 x = (f64)self->point_120.x;
                    if (-230.0 < x && x < 230.0) {
                        found = 1;
                        to.z = -320.0f;
                    }
                }
                break;
            }
            case ring_side::Right: {
                f64 x = (f64)self->point_120.x;
                if (-380.0 < x && x < -280.0) {
                    f64 z = (f64)self->point_120.z;
                    if (-230.0 < z && z < 230.0) {
                        found = 1;
                        to.x = -320.0f;
                    }
                }
                break;
            }
            case ring_side::Near: {
                f64 z = (f64)self->point_120.z;
                if (z < 380.0 && 280.0 < z) {
                    f64 x = (f64)self->point_120.x;
                    if (-230.0 < x && x < 230.0) {
                        found = 1;
                        to.z = 320.0f;
                    }
                }
                break;
            }
            case ring_side::Left: {
                f64 x = (f64)self->point_120.x;
                if (x < 380.0 && 280.0 < x) {
                    f64 z = (f64)self->point_120.z;
                    if (-230.0 < z && z < 230.0) {
                        found = 1;
                        to.x = 320.0f;
                    }
                }
                break;
            }
            default:
                break;
            }
            frames = 15;
            if (found) {
                ctx->rec_a->state_flags |= 2;
            } else {
                f64 z = (f64)self->point_120.z;
                if (528.0 < z) {
                    switch (direction / 2) {
                    case ring_side::Right:
                        if (40.0 < (f64)self->point_120.x) {
                            found = 1;
                            to.x = 100.0f;
                        }
                        break;
                    case ring_side::Left:
                        if ((f64)self->point_120.x < -40.0) {
                            found = 1;
                            to.x = -100.0f;
                        }
                        break;
                    default:
                        break;
                    }
                } else {
                    switch (direction / 2) {
                    case ring_side::Far:
                        if (428.0 < z) {
                            f64 x = (f64)self->point_120.x;
                            if (x < -140.0 || 140.0 < x) {
                                found = 1;
                                to.z = 488.0f;
                            }
                        }
                        break;
                    case ring_side::Right:
                        if (428.0 < (f64)self->point_120.x) {
                            found = 1;
                            to.x = 488.0f;
                        }
                        break;
                    case ring_side::Near:
                        if (z < -428.0) {
                            found = 1;
                            to.z = -488.0f;
                        }
                        break;
                    case ring_side::Left:
                        if ((f64)self->point_120.x < -380.0) {  // -380 here, not -428 (0x80157220)
                            found = 1;
                            to.x = -488.0f;
                        }
                        break;
                    default:
                        break;
                    }
                }
                if (!found)
                    return 0;
                anim = 7211;
                anim_set = true;
                ctx->rec_a->state_flags |= 8;
                frames = 15;
            }
        }
        angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(direction / 2));
    } else if (where & place_action_flags::RaisedPlace) {
        if (direction & 1)
            return 0;
        if (!((f64)w->pos.z < 528.0))
            return 0;
        if (!(abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side_index), w->facing)) < 1536))  // angle_diff
            return 0;
        to = ctx->self->pos;  // (pos and facing, 16 bytes)
        switch (side_index) {
        case ring_side::Right:
            if (40.0 < (f64)ctx->self->pos.x) {
                to.x = 100.0f;
                found = 1;
                ctx->rec_a->state_flags |= 0x100;
            }
            break;
        case ring_side::Left:
            if ((f64)ctx->self->pos.x < -40.0) {
                to.x = -100.0f;
                found = 1;
                ctx->rec_a->state_flags |= 0x100;
            }
            break;
        case ring_side::Near:
            if ((f64)ctx->self->pos.z < 330.0) {
                to.z = 270.0f;
                found = 1;
                ctx->rec_a->state_flags |= 0x80;
            }
            break;
        default:
            break;
        }
        if (!found)
            return 0;
        if (direction / 2 != ring_side::Near && (g_match_rules & match_rules::OverTheTop)) {
            ctx->rec_a->state_flags &= 0xFEFF;
            return 0;
        }
        frames = 15;
        angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(direction / 2));
    } else {
        return 0;
    }
    // set up the whip
    step_xz_over_frames(&ctx->self->pos, &to, frames, &ctx->self->step_vec);
    s16 side = (s16)((u32)(direction + (s32)((u32)direction >> 31)) >> 1);  // (a logical shift here, not direction / 2)
    ctx->rec_a->dir = side;
    ctx->self->dir = side;
    ctx->self->turn_step = VP_DIV(angle_diff(angle, ctx->self->facing), frames);  // angle_diff
    ctx->self->count_timer = (u16)frames;
    if (ctx->rec_a->state_flags & 0xC) {
        if (!anim_set)
            VP_UNDECOMPILED("animation from the caller's s6");  // ? only the 0x04 / 0x08 paths set it
        wrestler_set_anim(ctx->self, anim, 2);
    }
    return 1;
}

// N64 0x80137BD8: states 0x2D, 0x2E and 0x2F, a strike with generic move 82 / 83 / 84 and animation
// 8174 / 8175 / 8176 (mode 3) by state.
// - Step 0: the slot's bit cleared from 0x80174EF4, the animation and move, on.
// - Step 1: strike_hit_test kind 23; on a hit, on, and strike_land with flags 0x100000 / 0x200000 /
//   0x400000 by state.
// - Steps 1 and 2: the slide (2.0), kept in bounds (2.0, joints 2) and the events.
void state_2D_floor_strike_at_apron(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        // the frame's slot bits (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 anim, move;
        switch (w->state) {
        case state::FloorStrikeAtApronOpponent:
            anim = 8174;
            move = 82;
            break;
        case state::FloorStrongStrikeAtApronOpponent:
            anim = 8175;
            move = 83;
            break;
        case state::RunningFloorStrikeAtApronOpponent:
            anim = 8176;
            move = 84;
            break;
        default:
            // ? the original leaves a1 / s1 unset here (the handler is only installed for 0x2D-0x2F)
            VP_UNDECOMPILED("state_2D_floor_strike_at_apron: state not 0x2D-0x2F");
        }
        wrestler_set_anim(w, anim, 3);
        wrestler_set_generic_move(w, move);
        w->state_step++;
        return;
    }
    case 1: {
        s32 hit_slot = strike_hit_test(w, 23);
        if (hit_slot != -1) {
            w->state_step++;
            u32 land_flags;
            switch (w->state) {
            case state::FloorStrikeAtApronOpponent:
                land_flags = strike_flags::FloorAtApron;
                break;
            case state::FloorStrongStrikeAtApronOpponent:
                land_flags = strike_flags::FloorStrongAtApron;
                break;
            case state::RunningFloorStrikeAtApronOpponent:
                land_flags = strike_flags::RunningFloorAtApron;
                break;
            default:
                // ? the original leaves s2 unset here
                VP_UNDECOMPILED("state_2D_floor_strike_at_apron: state not 0x2D-0x2F");
            }
            if ((u32)hit_slot >= 4)
                VP_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[hit_slot], land_flags);
        }
        break;
    }
    case 2:
        break;
    default:
        return;
    }
    wrestler_slide(w, 2.0f);
    keep_in_bounds_self(w, 2.0f, 0, 2);
    move_event(ctx, 0);
}

// N64 0x80139380: whether w (place_action_flags 0x20) faces its opponent within an eighth of a turn (512) and stands
// where it can reach it. 1 if so, else 0.
// - Against an opponent with place_action_flags 0x08: w within -340..340 on x and z.
// - With place_action_flags 0x40: within -200..200 on x.
s32 grapple_attempt_from_floor(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(w->place_action_flags & place_action_flags::OnFloor))
        return 0;
    if (abs_i(angle_diff(ctx->facing_to_opponent, w->facing)) >= 512)  // angle_diff
        return 0;
    u32 opp_place = ctx->rec_a->place_action_flags;
    if (opp_place & place_action_flags::InRing) {
        Wrestler *self = ctx->self;
        f64 x = (f64)self->pos.x;
        if (!(-340.0 < x))
            return 0;
        if (!(x < 340.0))
            return 0;
        f64 z = (f64)self->pos.z;
        if (!(-340.0 < z))
            return 0;
        return (z < 340.0) ? 1 : 0;
    }
    if (!(opp_place & place_action_flags::RaisedPlace))
        return 0;
    f64 x = (f64)ctx->self->pos.x;
    if (!(-200.0 < x))
        return 0;
    return (x < 200.0) ? 1 : 0;
}

// N64 0x8013949C: for a wrestler whose attributes have +0x30 bit 0x04: plays animation 6974 (mode 3)
// on w and returns 1 when the opponent is in front (within 512 of the facing towards it) and nearer
// than 190, and either:
// - w with place_action_flags 0x20 against an opponent with 0x10 in the same ring_zone, or
// - an opponent with frame_flags 0x08 sharing w's place_action_flags 0x08.
// Else 0.
s32 grapple_attempt_plain_reach(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot))
        return 0;
    s32 facing_off = abs_i(angle_diff(ctx->facing_to_opponent, w->facing));  // angle_diff
    Wrestler *self = ctx->self;
    if ((self->place_action_flags & place_action_flags::OnFloor) && (ctx->rec_a->place_action_flags & place_action_flags::OnApron) && self->ring_zone == ctx->rec_a->ring_zone &&
        (f64)ctx->opp_distance < 190.0 && facing_off < 512) {
        wrestler_set_anim(self, 6974, 3);
        return 1;
    }
    Wrestler *o = ctx->rec_a;
    if (!(o->frame_flags & frame_flags::HeldUpsideDown))
        return 0;
    self = ctx->self;
    if (!(self->place_action_flags & o->place_action_flags & place_action_flags::InRing))
        return 0;
    if (!((f64)ctx->opp_distance < 190.0))  // a second 190.0 constant (0x80157840)
        return 0;
    if (facing_off >= 512)
        return 0;
    wrestler_set_anim(self, 6974, 3);
    return 1;
}

// N64 0x8013A198: starts a grapple between att and def, picking the pair of states by where the two
// are (place_action_flags 0x08 / 0x10 / 0x20 / 0x40) and att's grapple_flags.
// - The pairs: 0x54 / 0x55 the lock-up, 0x88 / 0x89 held from behind, 0xAF / 0xB0 over the raised place's ropes,
//   0x9E / 0x9F from the floor to the apron, 0x8F / 0x90 from the floor, 0x56 / 0x57 the lock-up struggle,
//   0xA2 / 0xA3 running, 0xA4 / 0xA5 running at the corner, 0x5C / 0x5D the tackle into the mount.
// - def's grapple_flags becomes att's for 0x88 / 0x89 and 0x54 / 0x55 (less 0x04) and for 0x9E / 0x9F and
//   0x8F / 0x90 (whole); the other pairs do not copy it.
void grapple_start_pair(Wrestler *att, Wrestler *def) {
    Wrestler *w = att, *d = def;
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {
        if (w->place_action_flags & place_action_flags::OnApron) {
            if (d->frame_flags & (frame_flags::CornerSlumpRising | frame_flags::CornerSlumpWaiting)) {
                if (!(d->pose_flags & pose_flags::FaceDown)) {
                    wrestler_pair_set_state_move(w, state::RearHoldAttacker, d, state::RearHoldDefender);  // 0x88 / 0x89
                    d->grapple_flags = w->grapple_flags & (u32)~grapple_flags::Strong;
                    return;
                }
            } else {
                if (!(w->grapple_flags & grapple_flags::Rear))
                    goto places;
                wrestler_pair_set_state_move(w, state::RearHoldAttacker, d, state::RearHoldDefender);  // 0x88 / 0x89
                d->grapple_flags = w->grapple_flags & (u32)~grapple_flags::Strong;
                return;
            }
        }
        if (w->grapple_flags & grapple_flags::Rear) {
            if ((w->place_action_flags & place_action_flags::InRing) && (d->place_action_flags & place_action_flags::RaisedPlace)) {
                wrestler_pair_set_state_move(w, state::RearHoldAttacker, d, state::RearHoldDefender);  // 0x88 / 0x89
                d->grapple_flags = w->grapple_flags & (u32)~grapple_flags::Strong;
                w->scratch_flags |= 8;  // ? +0x58 used as flag bits
                return;
            }
            if ((w->place_action_flags & place_action_flags::RaisedPlace) && (d->place_action_flags & place_action_flags::InRing)) {
                wrestler_pair_set_state_move(w, state::RearHoldAttacker, d, state::RearHoldDefender);  // 0x88 / 0x89
                d->grapple_flags = w->grapple_flags & (u32)~grapple_flags::Strong;
                w->scratch_flags |= 0x10;  // ? +0x58 used as flag bits
                return;
            }
        }
    }
places:
    {
        u16 att_place = w->place_action_flags;
        if ((att_place & place_action_flags::InRing) && (d->place_action_flags & place_action_flags::RaisedPlace)) {
            wrestler_pair_set_state_move(w, state::RaisedPlaceRopesGrappleAttacker, d, state::RaisedPlaceRopesGrappleDefender);  // 0xAF / 0xB0
            return;
        }
        if (att_place & place_action_flags::RaisedPlace) {
            u16 def_place = d->place_action_flags;
            if (def_place & place_action_flags::InRing) {
                wrestler_pair_set_state_move(w, state::RaisedPlaceRopesGrappleAttacker, d, state::RaisedPlaceRopesGrappleDefender);  // 0xAF / 0xB0
                return;
            }
            if (def_place & place_action_flags::OnApron)
                d->place_action_flags = (u16)((def_place & (u16)~place_action_flags::AnyPlace) | place_action_flags::RaisedPlace);
        }
    }
    if (w->place_action_flags & place_action_flags::OnFloor) {
        u16 def_place = d->place_action_flags;
        if (def_place & place_action_flags::OnApron) {
            w->grapple_flags |= grapple_flags::FloorToApron;
            wrestler_pair_set_state_move(w, state::GrappleFromFloorToApronAttacker, d, state::GrappleFromFloorToApronDefender);  // 0x9E / 0x9F
            d->grapple_flags = w->grapple_flags;
            return;
        }
        if (def_place & (place_action_flags::InRing | place_action_flags::RaisedPlace)) {
            w->grapple_flags |= grapple_flags::FloorToRing;
            wrestler_pair_set_state_move(w, state::GrappleFromFloorAttacker, d, state::GrappleFromFloorDefender);  // 0x8F / 0x90
            d->grapple_flags = w->grapple_flags;
            return;
        }
    }
    if (!(w->role_flags & role_flags::RingsideAlly)) {
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
            goto running;
        if (w->grapple_flags & grapple_flags::LockupStruggle) {
            wrestler_pair_set_state_move(w, state::LockupStruggleAttacker, d, state::LockupStruggleDefender);  // 0x56 / 0x57
            return;
        }
    }
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {
        if (w->place_action_flags & place_action_flags::OnApron)
            w->grapple_flags |= grapple_flags::AttackerOnApron;
        if (d->place_action_flags & place_action_flags::OnApron)
            w->grapple_flags |= grapple_flags::DefenderOnApron;
        u32 flags = w->grapple_flags;
        if (!(flags & grapple_flags::AttackerOnApron) && (d->frame_flags & (frame_flags::CornerSlumpRising | frame_flags::CornerSlumpWaiting))) {
            w->grapple_flags = flags | grapple_flags::CornerSlumped;
            w->dir = d->dir;
        }
    }
running:
    {
        u32 flags = w->grapple_flags & (u32)~grapple_flags::Lockup;
        w->grapple_flags = flags;
        if (!(flags & (grapple_flags::Grab | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes | grapple_flags::LockupStruggle))) {
            flags |= grapple_flags::Lockup;
            w->grapple_flags = flags;
            // ? the same 0x80708 test again (0x800 is not in it), as the original does
            if (!(flags & (grapple_flags::Grab | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes | grapple_flags::LockupStruggle)) &&
                (flags & grapple_flags::Running)) {
                wrestler_pair_set_state_move(w, state::RunningGrappleAttacker, d, state::RunningGrappleDefender);  // 0xA2 / 0xA3
                return;
            }
        }
    }
    {
        u32 flags = w->grapple_flags;
        if ((flags & grapple_flags::CornerSlumped) && (flags & grapple_flags::Running)) {
            wrestler_pair_set_state_move(w, state::RunningCornerGrappleAttacker, d, state::RunningCornerGrappleDefender);  // 0xA4 / 0xA5
            return;
        }
    }
    if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (w->grapple_flags & grapple_flags::Strong) && !(w->grapple_flags & grapple_flags::Clash)) {
        wrestler_pair_set_state_move(w, state::MountTackleAttacker, d, state::MountTackleDefender);  // 0x5C / 0x5D
        return;
    }
    wrestler_pair_set_state_move(w, state::LockupAttacker, d, state::LockupDefender);  // 0x54 / 0x55
    d->grapple_flags = w->grapple_flags & (u32)~grapple_flags::Strong;
}

// N64 0x8013C528: state 0x56, the attacker of a lock-up struggle (paired with 0x57). The pair's
// bounds every frame.
// - Step 0: the grapple pose (grapple_anim_attacker), on.
// - Step 1: until count_timer reaches slide_frames it moves by step_vec and turns by turn_step (with
//   grapple_flags 0x800 kept in bounds with the other, 16.0), counting up; then facing = lockup_facing,
//   count_timer the lock-up's time limit, on.
// - Step 2: when the animation ends 7091 (mode 1), the mash count reset, 30 frames, on.
// - Step 3: mashing (mash_count op 2); time up sets state_flags 0x01. At the animation's end:
//   - with 0x01: 0x02, and unless the weaker one (lower spirit; the other on a tie) has attrs +0x30
//     bit 0x02, 0x04 (and 0x08 when it is this one): 7094 (0x08) / 7093 and on; without 0x04 step 5;
//   - without 0x01 the animation again (wrestler_restart_anim).
// - Step 4: mashing until the animation ends, on.
// - Step 5: the higher mash count (mash_count op 3; a tie to this one) starts move 153: this one's
//   style 0 / 1 for the pair and states 0x68 / 0x69; else the other's move, this one playing the
//   other's style 1.
void state_56_lockup_struggle_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        grapple_anim_attacker(w, o);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!((s16)w->count_timer < w->slide_frames)) {
            w->facing = w->lockup_facing;
            w->count_timer = (u16)lockup_time_limit(w, o);
            w->state_step++;
            return;
        }
        wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        if (w->grapple_flags & grapple_flags::Lockup)
            keep_in_bounds_pair(w, o, nullptr, 16.0f, 0xFFFFE);
        w->count_timer++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 7091, 1);
        mash_count(w, 0, 0);
        w->count_timer = 30;
        w->state_step++;
        return;
    case 3: {
        mash_count(w, ctx->pressed, 2);
        w->count_timer--;
        if ((s16)w->count_timer < 0)
            w->state_flags |= 1;  // time up
        if (w->anim_frames_left > 0)
            return;
        u16 own_flags = w->state_flags;
        if (!(own_flags & 1)) {
            wrestler_restart_anim(w, w->anim_id, 1);  // the struggle again
            return;
        }
        w->state_flags = own_flags | 2;
        Wrestler *weak = (w->spirit < o->spirit) ? w : o;
        if (!(mem_u32(weak->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid)) {
            w->state_flags |= 4;
            if (weak == w)
                w->state_flags |= 8;
        }
        if (w->state_flags & 4) {
            wrestler_set_anim(w, (w->state_flags & 8) ? 7094 : 7093, 1);
            w->state_step++;
        } else {
            w->state_step = 5;
        }
        return;
    }
    case 4:
        mash_count(w, ctx->pressed, 2);
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        return;
    case 5: {
        s32 mine = mash_count(w, 0, 3);
        s32 theirs = mash_count(o, 0, 3);
        if (!(mine < theirs)) {
            wrestler_start_move(w, ctx->slot, 153);
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_anim(o, move_anim_id(w, 1), 1);
            wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);  // states 0x68 / 0x69
        } else {
            wrestler_start_move(o, ctx->slot_a, 153);
            wrestler_set_anim(w, move_anim_id(o, 1), 1);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8013C888: state 0x57, the defender of the lock-up struggle (paired with 0x56). The pair's
// bounds every frame.
// - Step 0: the defender's pose (grapple_defender_anim), count_timer 0, on.
// - Step 1: counting up; past slide_frames facing = lockup_facing and on, else (with the other's
//   grapple_flags 0x400) moved by step_vec and turned by turn_step.
// - Step 2: when the animation ends 7092 (mode 1), the mash count reset, on.
// - Step 3: mashing (op 2); the other's state_flags 0x02 settles it: with 0x04 7093 (0x08) / 7094 and
//   on, else step 5; without 0x02 the animation again when it ends (wrestler_restart_anim).
// - Step 4: mashing until the animation ends, on.
// - Step 5: its style 0 (mode 1) and states 0x68 / 0x69.
void state_57_lockup_struggle_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, o);
        w->count_timer = 0;
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->count_timer++;
        if (w->slide_frames < (s16)w->count_timer) {
            w->facing = w->lockup_facing;
            w->state_step++;
            return;
        }
        if (o->grapple_flags & grapple_flags::AttackerOnApron)
            wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 7092, 1);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    case 3: {
        mash_count(w, ctx->pressed, 2);
        u16 attacker_flags = o->state_flags;
        if (attacker_flags & 2) {
            if (attacker_flags & 4) {
                wrestler_set_anim(w, (attacker_flags & 8) ? 7093 : 7094, 1);
                w->state_step++;
            } else {
                w->state_step = 5;
            }
            return;
        }
        if (w->anim_frames_left > 0)
            return;
        wrestler_restart_anim(w, w->anim_id, 1);  // the struggle again
        return;
    }
    case 4:
        mash_count(w, ctx->pressed, 2);
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        return;
    case 5:
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);  // states 0x68 / 0x69
        return;
    default:
        return;
    }
}

// N64 0x8013E490: wrestler_push_apart(w, scale, mask, exclude, 1).
s32 wrestler_slide_with_mask(Wrestler *w, u16 mask, s32 exclude, f32 scale) {
    return wrestler_push_apart(w, scale, mask, exclude, 1);
}

// N64 0x8013EB78: keep_in_bounds for a pair with the caller's mask and joints: no animation limit,
// no points, applied.
u32 keep_in_bounds_pair_mask(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, nullptr, mask, joints, 1);
}

// N64 0x800F9538: sets step_vec to the slide from point_120 to `to` over `frames` frames, x and z
// only (step_xz_over_frames; frames 0 gives the whole distance).
void slide_vector_from_point(Wrestler *w, const Vec3 *to, s32 frames) {
    step_xz_over_frames(&w->point_120, to, frames, &w->step_vec);
}
}  // namespace vpw2
