// vp_grapple.cpp: see README.md. Ported by difference from src/nomercy/nm_grapple.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F69AC: a grapple move's attacker (state 0x58): the follow-up (move_follow_up) first; else
// the bounds (across the ropes, flags78 0x600: the place bits of flags5c by the move's end place,
// then pair_follow against the opponent, 4.0 with flags5c place 0x08 for the frames before
// anim_player[0x15], else 6.0; otherwise state_bounds); the defender's reversal (its flags_f0 0x02
// at the player's frame 0x10) switches to the opponent's style animation (flags_f0 0x01); flags8c
// 0x400 on the opponent at the last frame of a move with record flag 0x80000 (+0x1C), the thrown
// object, the texture stamp, then move_event 0x2480.
// No Mercy: state_55_move_attacker (0x800E8F1C). The across-the-ropes follow is inline here (No
// Mercy calls move_across_ropes_follow) and writes the place bits 0x08 / 0x10 / 0x20 of flags5c
// under the mask 0xFF87 (No Mercy: location 1 / 2 / 4 under 0xF800), saving and restoring the whole
// flags5c word around the 4.0 pair_follow (No Mercy saves flags80); no finisher_effects call; the
// move record's flag word is at +0x1C (No Mercy +0x20).
void state_58_move_attacker(WrestlerCtx *ctx) {
    if (move_follow_up(ctx))
        return;
    Wrestler *w = ctx->self;
    if (!(w->flags78 & 0x100)) {
        if (w->flags78 & 0x600) {
            // across the ropes: the place bits by the move's end place (anim_player[6])
            u8 place = w->anim_player[6];
            if (place == 1) {
                w->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x8;
                w = ctx->self;
                place = w->anim_player[6];
            }
            if (place == 3) {
                w->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x10;
            }
            w = ctx->self;
            if (w->anim_player[6] == 2) {
                w->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x20;
                w = ctx->self;
            }
            u16 mask = (w->dir & 1) ? 0xC00 : 0x300;  // the attacker's own dir
            if (w->anim_frame < w->anim_player[0x15]) {
                u16 saved = w->flags5c;
                w->flags5c = saved & 0xFF87;
                ctx->self->flags5c |= 0x8;
                pair_follow(ctx->self, ctx->rec_a, nullptr, 4.0f, mask, 0xFFFFE);
                ctx->self->flags5c = saved;
            } else {
                pair_follow(ctx->self, ctx->rec_a, nullptr, 6.0f, mask, 0xFFFFE);
            }
        } else {
            state_bounds(w, ctx->rec_a, nullptr, 0);
        }
    }
    Wrestler *o = ctx->rec_a;
    u8 of0 = o->flags_f0;
    if (!(of0 & 1)) {
        w = ctx->self;
        if (w->anim_frame == w->anim_player[0x10] && (of0 & 2)) {
            // the defender reverses: the opponent's style animation
            w->flags_f0 |= 1;
            wrestler_set_anim(ctx->self, anim_style(ctx->rec_a, 1), 1);
            return;
        }
    }
    w = ctx->self;
    if (w->anim_frames_left == 1 && (mem_u32(w->move + 0x1C) & 0x80000))
        ctx->rec_a->flags8c |= 0x400;  // the move leaves no aftermath for the defender
    object_spawn_for_move(ctx->self, ctx->rec_a, 0);
    move_texture_stamp(ctx->self, ctx->rec_a);
    move_event(ctx, 0x2480);
}

// N64 0x800F6BF4: a grapple move's defender (state 0x59): the bounds as the attacker's (across the
// ropes the defender's own place bits and frames, the attacker's dir for the mask); when the
// attacker took the reversal (its flags_f0 0x01) the defender becomes the attacker: its own style
// animation, the attacker's flags78, statistic 1, and the pair 0x58 / 0x59 the other way round;
// else, when the animation ends, the time down (func_80125B08 op 2) into escape, the end pose, and
// the aftermath (move_aftermath_check) unless flags8c 0x400, which is cleared.
// No Mercy: state_56_move_defender (0x800E9174). The across-the-ropes follow is inline (as in
// state_58_move_attacker: flags5c place bits 0x08 / 0x10 / 0x20 under 0xFF87, the whole flags5c
// saved around the 4.0 pair_follow); no finisher_effects call; stats_count takes two arguments here
// (No Mercy passes the opponent too).
void state_59_move_defender(WrestlerCtx *ctx) {
    Wrestler *a = ctx->rec_a;
    if (!(a->flags78 & 0x100)) {
        if (a->flags78 & 0x600) {
            Wrestler *w = ctx->self;
            u8 place = w->anim_player[6];
            if (place == 1) {
                w->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x8;
                w = ctx->self;
                place = w->anim_player[6];
            }
            if (place == 3) {
                w->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x10;
            }
            w = ctx->self;
            if (w->anim_player[6] == 2) {
                w->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x20;
            }
            u16 mask = (ctx->rec_a->dir & 1) ? 0xC00 : 0x300;  // the attacker's dir
            w = ctx->self;
            if (w->anim_frame < w->anim_player[0x15]) {
                u16 saved = w->flags5c;
                w->flags5c = saved & 0xFF87;
                ctx->self->flags5c |= 0x8;
                pair_follow(ctx->self, ctx->rec_a, nullptr, 4.0f, mask, 0xFFFFE);
                ctx->self->flags5c = saved;
            } else {
                pair_follow(ctx->self, ctx->rec_a, nullptr, 6.0f, mask, 0xFFFFE);
            }
        } else {
            state_bounds(ctx->self, a, nullptr, 0);
        }
    }
    if (ctx->rec_a->flags_f0 & 1) {
        // the attacker took the reversal: swap roles
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 1);
        ctx->self->flags78 = ctx->rec_a->flags78;
        stats_count(ctx->self, 1);
        func_800F9090(ctx->self, 88, ctx->rec_a, 89);  // 0x58 move attacker / 0x59 move defender
        return;
    }
    Wrestler *w = ctx->self;
    if (w->anim_frames_left <= 0) {
        ctx->self->escape = (s16)func_80125B08(w, nullptr, 2);  // the time down (No Mercy's escape_time)
        ctx->self->fall_chance = 0;
        anim_end_apply(ctx->self);
        wrestler_settle_pose(ctx->self);
        Wrestler *d = ctx->self;
        if (!(d->flags8c & 0x400))
            move_aftermath_check(ctx->rec_a, ctx->rec_a, d, 2);
        ctx->self->flags8c &= 0xFBFF;
    }
}

// N64 0x800F6EE4: state 0x65, the runner caught: the pair's bounds first; step 0 the catcher's move
// as the defender (anim_style 1, mode 2) and the slide to it (pair_scripted_place), then step 1;
// step 1 (and step 0 after it, the same frame) the slide and the events (0x1A00).
// No Mercy: state_5C_runner_countered (0x800E9480). state_bounds runs at the start here (No Mercy:
// at the end, after the step); no finisher_effects call; pair_scripted_place takes a third argument,
// 0.
void state_65_runner_countered(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    switch (ctx->self->state_step) {
    case 0:
        wrestler_set_anim(ctx->self, anim_style(ctx->rec_a, 1), 2);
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

// N64 0x800F7030: state 0x67, the receiver of a chain move: the pair's bounds; when the attacker took
// the reversal (its flags_f0 0x01) its own style animation, statistic 1 and the pair 0x66 / 0x67 the
// other way round; then the events (0x1A00) either way.
// No Mercy: state_5E_chain_move_defender (0x800E95E0). No finisher_effects call; stats_count takes
// two arguments here (No Mercy passes the opponent too).
void state_67_chain_move_defender(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    if (ctx->rec_a->flags_f0 & 1) {
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 1);
        stats_count(ctx->self, 1);
        func_800F9090(ctx->self, 102, ctx->rec_a, 103);  // 0x66 chain move attacker / 0x67 its defender
    }
    move_event(ctx, 0x1A00);
}

// N64 0x800F70C0: state 0x68, a move from a carry or pick-up, the attacker (paired with 0x69).
// Unless a follow-up move takes over (move_follow_up): kept in bounds against the opponent, on the
// last frame a move with record flag 0x80000 (+0x1C) gives the opponent flags8c 0x400, the move's
// objects and texture stamp, and the animation's events (0x2480).
// No Mercy: state_5F_carry_move (0x800E9680). No finisher_effects call; the move record's flag word
// is at +0x1C (No Mercy +0x20).
void state_68_carry_move(WrestlerCtx *ctx) {
    if (move_follow_up(ctx))
        return;
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    if (w->anim_frames_left == 1 && (mem_u32(w->move + 0x1C) & 0x80000))
        ctx->rec_a->flags8c |= 0x400;
    object_spawn_for_move(ctx->self, ctx->rec_a, 0);
    move_texture_stamp(ctx->self, ctx->rec_a);
    move_event(ctx, 0x2480);
}

// N64 0x800F715C: state 0x69, the receiver of a move from a carry or pick-up (paired with 0x68):
// kept in bounds against the attacker; on the last frame the end pose, settled, and (unless the move
// gave flags8c 0x400) the move's aftermath; flags8c 0x400 cleared.
// No Mercy: state_60_carry_move_defender (0x800E9724). No finisher_effects call.
void state_69_carry_move_defender(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    if (w->anim_frames_left != 1)
        return;
    anim_end_apply(w);
    wrestler_settle_pose(ctx->self);
    Wrestler *d = ctx->self;
    if (!(d->flags8c & 0x400))
        move_aftermath_check(ctx->rec_a, ctx->rec_a, d, 2);
    ctx->self->flags8c &= 0xFBFF;
}

// N64 0x800F8240: state 0x8D, the double-team's partner: flags8a 0x2000 every frame; step 0 the
// place (double_team_place), the lead's (rec_d) style animation by the flags78 side bits,
// statistic 0, then step 1 the same frame; step 1 the slide (double_team_slide) until it returns
// nonzero, then step 2; step 2 the bounds against rec_a and rec_d and the move's events (0), with
// spirit by the lead's move record +7 when move_event returns nonzero.
// No Mercy: state_84_double_team_b (0x800EA6E4). The side: flags78 0x3000 sets it from 0x8000, then
// 0x4000 (not "else") overrides it from 0x80; with neither the original leaves it unset (No Mercy:
// 0x3000 ? 0x8000 : 0x80); step 0 falls straight into the slide without re-reading the step; no
// finisher_effects call; stats_count takes two arguments here (No Mercy passes rec_a too).
void state_8D_double_team_b(WrestlerCtx *ctx) {
    ctx->self->flags8a |= 0x2000;
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        double_team_place(ctx);
        u32 f = ctx->self->flags78;
        // ? the original keeps the side in s1 and sets it only when flags78 has 0x3000 or 0x4000;
        // with neither, s1 is whatever the caller left in it. 0 is assumed here.
        s32 side = 0;
        if (f & 0x3000)
            side = (f & 0x8000) != 0;
        if (f & 0x4000)
            side = (f & 0x80) != 0;
        wrestler_set_anim(ctx->self, anim_style(ctx->rec_d, side), 2);
        stats_count(ctx->self, 0);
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

// N64 0x800F8378: state 0x8E, the double-team's victim: flags8a 0x2000 every frame; step 0 the lead's
// (rec_c) victim animation (anim_style 2, mode 0), the position moved to the pelvis (pos +=
// point_120 - pos, by wrestler_translate), the position and facing saved (dive_target,
// saved_facing) for the attackers to place from; step 1 the bounds against rec_c and rec_d and the
// move's events (0x7A00).
// No Mercy: state_85_double_team_victim (0x800EA814). The pelvis move is inline (vec_sub +
// wrestler_translate, the body of wrestler_move_pos_to_pelvis); only the position and facing are
// saved (No Mercy also saves tilt_x / tilt_z); no finisher_effects call.
void state_8E_double_team_victim(WrestlerCtx *ctx) {
    ctx->self->flags8a |= 0x2000;
    switch (ctx->self->state_step) {
    case 0: {
        wrestler_set_anim(ctx->self, anim_style(ctx->rec_c, 2), 0);
        Wrestler *w = ctx->self;
        Vec3 d;
        vec_sub(&w->pos, &w->point_120, &d);  // d = point_120 - pos
        wrestler_translate(ctx->self, &d);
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
// animation number in the table of the defender's build (0x800917D0, 720 bytes each; build at attrs
// +1). With move 0 the wrestler's current move (move_num) and its animation number (+0x2EC); else the
// animation number from the per-slot table at 0x8009C4A0 (1096 bytes a slot, s16 by move).
// No Mercy: move_anim_offset (0x800EC7D8). No difference found.
s32 move_anim_offset(const Wrestler *w, const Wrestler *d, s32 move) {
    s32 v;
    if (move == 0) {
        v = wf<s16>(const_cast<Wrestler *>(w), 0x2EC);  // No Mercy's move_anim2
        move = w->move_num;
    } else {
        v = mem_s16(0x8009C4A0 + 1096 * (s32)w->slot + 2 * move);
    }
    s32 build = mem_s8(d->attrs + 1);
    u8 b = mem_u8(0x800917D0 + 720 * build + v / 4);
    return move + ((b >> (6 - 2 * (v & 3))) & 3) + 1;
}

// N64 0x800FB160: whether the defender reverses this grapple move: clears both flags_f0; with move
// record flag 0x01 (+0x1C), the defender's attrs +0x30 bit 0x1000, and the defender in a flags_ee
// 0x0C mode or the attacker not, chance_roll kind 10 gives the defender flags_f0 0x02. Returns 1 for
// a reversal, else 0.
// No Mercy: reversal_check (0x800ED518). Returns the result here (No Mercy's is void); the move
// record's flag word is at +0x1C (No Mercy +0x20); the attrs word at +0x30 (No Mercy +0x34);
// flags_ee mask 0x0C (No Mercy 0x04); chance_roll kind 10 (No Mercy 8).
s32 reversal_check(Wrestler *d, Wrestler *a) {
    a->flags_f0 = 0;
    d->flags_f0 = 0;
    if (!(mem_u32(a->move + 0x1C) & 1))
        return 0;
    if (!(mem_u32(d->attrs + 0x30) & 0x1000))
        return 0;
    if (!(d->flags_ee & 0xC) && (a->flags_ee & 0xC))
        return 0;
    if (chance_roll(d, a, 10)) {
        d->flags_f0 = 2;
        return 1;
    }
    return 0;
}

// N64 0x800FB1F4: the follow-up of a move with record flags 0x1800 (move record +0x1C): on a raised
// place (flags5c 0x60) the attacker starts move 287 and the defender the move's variant for its build,
// both playing anim_style 0 / 1 in mode 1; elsewhere the defender gets the variant and the pair goes to
// 0x62 / 0x63 (flags5c 0x01 and flags88 0x02 on both). Returns 1 for the latter.
// No Mercy: move_follow_up (0x800ED5AC). The record flags are read at move +0x1C (No Mercy +0x20); the
// raised-place test is flags5c 0x60 (No Mercy location 0x3C4); the animation mode is always 1 (No Mercy
// 1 with flags78 0x180, else 3); move_anim_offset and wrestler_pair_set_state_move are inlined here
// (the variant table is 0x800917D0, the pair call 0x800F9138 plus the flag sets).
s32 move_follow_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(mem_u32(w->move + 0x1C) & 0x1800))
        return 0;
    if (w->flags5c & 0x60) {
        wrestler_start_move(w, ctx->slot, 287);
        Wrestler *o = ctx->rec_a;
        Wrestler *a = ctx->self;
        // The variant (No Mercy's move_anim_offset, inlined): move_num + 1-4, the 2-bit entry for the
        // move's animation number (+0x2EC, No Mercy's move_anim2) in the defender's build table
        // (0x800917D0, 720 bytes each, attrs +1).
        s32 v = wf<s16>(a, 0x2EC);
        s32 build = mem_s8(o->attrs + 1);
        u8 b = mem_u8(0x800917D0 + (u32)(720 * build) + (u32)(v / 4));
        wrestler_start_move(o, a->slot, a->move_num + ((b >> (6 - 2 * (v & 3))) & 3) + 1);
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 1);
        wrestler_set_anim(ctx->rec_a, anim_style(ctx->self, 1), 1);
        return 0;
    }
    Wrestler *o = ctx->rec_a;
    s32 v = wf<s16>(w, 0x2EC);
    s32 build = mem_s8(o->attrs + 1);
    u8 b = mem_u8(0x800917D0 + (u32)(720 * build) + (u32)(v / 4));
    wrestler_start_move(o, w->slot, w->move_num + ((b >> (6 - 2 * (v & 3))) & 3) + 1);
    Wrestler *att = ctx->self;
    Wrestler *def = ctx->rec_a;
    func_800F9138(att, 98, def, 99);  // 0x62 / 0x63 (No Mercy's MoveFollowUpWalkAttacker / Defender)
    att->flags5c |= 1;
    def->flags5c |= 1;
    att->flags88 |= 2;
    def->flags88 |= 2;
    return 1;
}

// N64 0x8012D470: state 0x88, the hold from behind (paired with 0x89, the one held): step 0 flags5c
// 0x01, the grab 7935 (7929 from the apron, flags78 0x20; with +0x58 0x18 the scripted place and 8272
// instead). Step 1: with +0x58 0x18 the slide into place; when the animation ends, the hold distance
// (0x8015DBD0 by slot) and the hold idle 7937 (7931 from the apron, 8274 with +0x58 0x18). Step 2: off
// the apron and without +0x58 0x18 the byte +0x72 |= 0x11; while the opponent is held (0x89) the walk
// (hold_for_partner_walk), R or an interruption lets go (state_flags 0x01); with 0x01 or 0x02 0x04 and
// the next step at once; when it is no longer held, unpaired and on. Step 3: the end: 8276 with +0x58
// 0x18, 7933 from the apron, 7939 the release (state_flags 0x01, the opponent still held), else 7941;
// then the events with flags5c 0x01.
// No Mercy: state_7F_rear_lift (0x80119E00). The scripted place is chosen by +0x58 (state_counter) bits
// 0x18 and that word is not written (No Mercy tests flags78 0x180 == 0x180 and sets state_counter 0x20);
// +0x58 0x18 also picks its own animations 8272 / 8274 / 8276 in steps 0, 1 and 3; step 1's slide tests
// 0x18 (No Mercy 0x20); step 2's flags are the byte +0x72 0x11 (No Mercy flags80 0x240) and are also
// skipped with +0x58 0x18; step 3 sets flags5c 0x01 and keeps in bounds only in step 4's code, as No Mercy.
void state_88_rear_lift(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch ((u32)(s32)w->state_step) {
    case 0: {
        s32 anim = (w->flags78 & 0x20) ? 7929 : 7935;
        w->flags5c |= 1;
        // ? +0x58 (types.h: state_counter) tested as flag bits 0x18.
        if (w->state_counter & 0x18) {
            pair_scripted_place(w, ctx->rec_a, 0);
            anim = 8272;
        }
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        if (w->state_counter & 0x18)
            pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        // The hold distance, kept for the walk (x / z ground distance).
        f32 d = func_8013F880(&w->pos, &ctx->rec_a->pos, nullptr);
        mem_wf32(0x8015DBD0 + 4u * (u32)ctx->slot, d);
        s32 anim = (w->flags78 & 0x20) ? 7931 : 7937;
        if (w->state_counter & 0x18)
            anim = 8274;
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
        return;
    }
    case 2: {
        if (!(w->flags78 & 0x20) && !(w->state_counter & 0x18))
            wf<u8>(w, 0x72) |= 0x11;  // No Mercy's flags80 0x240 land on this byte
        Wrestler *o = ctx->rec_a;
        if (o->state != 137) {  // 0x89, the one held
            wrestler_unpair(w);
            w->state_step++;
            return;
        }
        hold_for_partner_walk(w, o, ctx->buttons, mem_f32(0x8015DBD0 + 4u * (u32)ctx->slot));
        if ((ctx->pressed & 0x10) || func_800FB8A8())
            w->state_flags |= 1;
        if (w->state_flags & 3) {
            w->state_flags |= 4;
            wrestler_set_step(w, -1);
        }
        return;
    }
    case 3: {
        s32 anim;
        if (w->state_counter & 0x18)
            anim = 8276;
        else if (w->flags78 & 0x20)
            anim = 7933;
        else if (ctx->rec_a->state != 137)
            anim = 7941;
        else
            anim = (w->state_flags & 1) ? 7939 : 7941;
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 4:
        w->flags5c |= 1;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012D9E0: one frame of walking while holding the opponent (`held`, kept `dist` in front): the
// d-pad moves the holder at walk_speed(0, 4): on the apron (flags78 0x20) only along its side (0x801538E0
// by ring_zone & 1: x for even sides, z for odd; nothing on side 0 when 0x800B5D14 is 4); with +0x58
// 0x18 only left / right in x; else in the eight directions (diagonals x 0.707). The 4.0 slide ignoring
// the held one (with +0x58 0x18 masked 0x300), which follows by the same x / z, the pair kept in bounds;
// off the apron and without +0x58 0x18, A / B turn the pair by +-34 and the holder is put `dist` behind
// the held one. On the apron, side 0, 0x800B5D14 == 4 and |x| < 160: off the apron (flags78 0x20 off,
// flags5c 0x40, +0x58 0x10).
// No Mercy: hold_for_partner_walk (0x8011A2E4). walk_speed is called (w, 0, 4) (No Mercy class 0x20);
// the apron table is 0x801538E0 and the apron walk is skipped on side 0 when 0x800B5D14 is 4; a new
// +0x58 0x18 mode (x-only walk on 0x300, the slide through func_8013E490 with mask 0x300 and the bounds
// through func_8013EB78 with mask 0x300, no turning or re-placing); the moves use func_80142C74 (No Mercy
// wrestler_translate); the holder is re-placed by writing point_at_offset straight into its pos (x / z
// only) instead of translating it by the difference (so its joints are not moved); a new tail that
// takes the holder off the apron on side 0 near the middle when 0x800B5D14 is 4.
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist) {
    Vec3 start = w->pos;  // the asm also copies facing beside it, unused
    Vec3 d = {0.0f, 0.0f, 0.0f};
    if (w->flags78 & 0x20) {
        // ? 0x800B5D14: a match-wide byte; with 4, side 0 of the apron has no walk.
        if (!(mem_u8(0x800B5D14) == 4 && w->ring_zone == 0)) {
            s32 odd = (u16)w->ring_zone & 1;
            u16 mask = mem_u16(0x801538E0 + 4u * (u32)odd) | mem_u16(0x801538E2 + 4u * (u32)odd);
            if (buttons & mask) {
                f32 v = walk_speed(w, 0, 4);
                if (odd)
                    d.z = (buttons & 0x800) ? v : -v;
                else
                    d.x = (buttons & 0x100) ? v : -v;
            }
        }
    } else if (w->state_counter & 0x18) {
        // ? +0x58 (types.h: state_counter) tested as flag bits 0x18: only left / right.
        if (buttons & 0x300) {
            f32 v = walk_speed(w, 0, 4);
            d.x = (buttons & 0x100) ? v : -v;
        }
    } else if (buttons & 0xF00) {
        f32 v = walk_speed(w, 0, 4);
        if (buttons & 0x800)
            d.z = v;
        if (buttons & 0x100)
            d.x = v;
        if (buttons & 0x400)
            d.z = -v;
        if (buttons & 0x200)
            d.x = -v;
        if (!(dpad_dir8(buttons) & 1)) {
            d.x = (f32)((f64)d.x * 0.707106781);
            d.z = (f32)((f64)d.z * 0.707106781);
        }
    }
    func_80142C74(w, &d);
    if (w->state_counter & 0x18)
        func_8013E490(w, 0x300, held->slot, 4.0f);
    else
        wrestler_slide_with(w, held->slot, 4.0f);
    Vec3 moved;
    moved.x = w->pos.x - start.x;
    moved.z = w->pos.z - start.z;
    moved.y = 0.0f;
    func_80142C74(held, &moved);
    if (w->state_counter & 0x18)
        func_8013EB78(w, held, nullptr, 2.0f, 0x300, 2);
    else
        keep_in_bounds_pair(w, held, nullptr, 2.0f, 2);
    if (!(w->flags78 & 0x20)) {
        if (!(w->state_counter & 0x18)) {
            s32 turn = (buttons & 0x8000) ? 34 : 0;
            if (buttons & 0x4000)
                turn = -34;
            w->facing = angle_add(w->facing, turn);
            held->facing = w->facing;
            // ? the offset's y is left unset on the stack by the asm; point_at_offset reads only x / z.
            Vec3 off = {0.0f, 0.0f, dist};
            point_at_offset(&held->pos, &off, angle_add(held->facing, 2048), &w->pos);
        }
        if (!(w->flags78 & 0x20))  // re-read as the asm does
            return;
    }
    // ? on the apron, side 0, with 0x800B5D14 == 4: near the middle (|x| < 160) the holder is taken
    // off the apron.
    if (mem_u8(0x800B5D14) == 4 && w->ring_zone == 0) {
        if ((f64)absf(w->pos.x) < 160.0) {
            w->flags78 &= 0xFFFFFFDF;
            w->flags5c = (u16)((w->flags5c & 0xFF87) | 0x40);
            w->state_counter |= 0x10;
        }
    }
}

// N64 0x8012F734: puts the runner `o` at its point_120 moved (1.43, -, 27.77) along its facing, and `w`
// (the whipper) 73.5 in front of it.
// No Mercy: whip_place_runner (0x8011B524). Takes the two wrestlers (a0 the whipper, a1 the runner)
// instead of the context; the offsets' y is left unset (point_at_offset does not read it).
void whip_place_runner(Wrestler *w, Wrestler *o) {
    // ? the offsets' y is left unset on the stack by the asm; point_at_offset reads only x / z.
    Vec3 off = {1.43f, 0.0f, 27.77f};
    point_at_offset(&o->point_120, &off, o->facing, &o->pos);
    Vec3 off2 = {0.0f, 0.0f, 73.5f};
    point_at_offset(&o->pos, &off2, o->facing, &w->pos);
}

// N64 0x8012FB44: C-down in a lock-up across the ropes (0x11 / 0x13): step 0 the side (the opponent's
// ring_zone in 0x11, its own in 0x13), the d-pad word (ctx +0x24) kept at 0x8015DC00 by slot and
// steered (state_flags 0x01 for the other way), the grab 7218 (0x11) / 7234 (0x13), + 8 the other way,
// pair-placed by that word. Step 1: the slide in; at the end a quarter turn (+1024 the other way, else
// -1024), anim + 2 and the walk along the ropes (walk_speed(0, 5) toward 0x80153C10 by side). Step 2:
// both moved; past the end of the ropes state_flags 0x02, someone there 0x04; with 0x02 anim + 2 into
// step 3 unless the opponent has flags_f0 (+0x71) 0x04 or attrs +0x30 & 0x2004 == 4 (then 0x04 instead); with 0x04
// anim + 4 into step 4. Steps 3 / 4: the events 128 / 512.
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4). The grab animations are 7218 / 7234 (No Mercy
// 0x2EE8 / 0x2EF8); walk_speed is called (w, 0, 5) (No Mercy class 0x40), after dpad_to_side; the
// angle table is 0x80153C10; the end of the ropes is refused (turned into 0x04) by the opponent's flags_f0
// (+0x71) 0x04 or by its attrs +0x30 & 0x2004 == 4, where No Mercy tests flags_f0 0x04 only.
void state_11_apron_lockup_c_down(WrestlerCtx *ctx) {
    u32 at = 0x8015DC00 + 2u * (u32)ctx->slot;  // the steered d-pad word, by slot
    switch ((u32)(s32)ctx->self->state_step) {
    case 0: {
        Wrestler *w = ctx->self;
        if (w->state == 17)  // 0x11, from the ring
            w->dir = ctx->rec_a->ring_zone;
        else
            w->dir = w->ring_zone;
        mem_w16(at, ctx->in_0a);
        if (whip_ctx_steer(ctx->self, ctx->rec_a, at))
            ctx->self->state_flags |= 1;
        w = ctx->self;
        s32 anim = (w->state == 17) ? 7218 : 7234;
        if (w->state_flags & 1)
            anim += 8;
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(ctx->self, nullptr, mem_u16(at));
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
        s32 side = dpad_to_side(mem_u16(at));
        f32 v = walk_speed(ctx->self, 0, 5);
        vec_from_angle(mem_s32(0x80153C10 + 4u * (u32)side), v, &ctx->self->step_vec);
        ctx->self->state_step++;
        return;
    }
    case 2: {
        wrestler_translate(ctx->self, &ctx->self->step_vec);
        wrestler_translate(ctx->rec_a, &ctx->self->step_vec);
        s32 d = whip_ctx_dpad(ctx->self, ctx->rec_a, mem_u16(at));
        if (d != 0) {
            if (d == 1)
                ctx->self->state_flags |= 2;
            else
                ctx->self->state_flags |= 4;
        }
        if (whip_push_check(ctx->self, ctx->rec_a))
            ctx->self->state_flags |= 4;
        Wrestler *w = ctx->self;
        u16 sf = w->state_flags;
        if (sf & 2) {
            Wrestler *o = ctx->rec_a;
            // ? +0x71 (flags_f0) 0x04, or attrs +0x30 & 0x2004 == 4: the opponent will not be walked off
            // the end of the ropes.
            if ((o->flags_f0 & 4) || (mem_u32(o->attrs + 0x30) & 0x2004) == 4) {
                w->state_flags = sf & 0xFFFD;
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

// N64 0x8012FE74: 0x12 / 0x14, the defender of C-down in a lock-up across the ropes: plays the
// attacker's animation + 1 each step, turned by the attacker's state_flags 0x01 (-1024, else +1024);
// whip_push_check marks the attacker's state_flags 0x04. Step 3: in 0x12 flags5c 0x100 and flags8a
// 0x2000, then the event 2646 (0x12) / 2647 (0x14); step 4 the events 0.
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8). The step 3 events are 2646 / 2647 (No Mercy 2647
// / 2648), and 0x12 sets flags5c 0x100 (No Mercy location 0x1000).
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
        u16 sf = o->state_flags;
        if (sf & 2) {
            wrestler_set_anim(ctx->self, o->anim_id + 1, 3);
            ctx->self->state_step++;
        } else if (sf & 4) {
            wrestler_set_anim(ctx->self, o->anim_id + 1, 3);
            ctx->self->state_step += 2;
        } else if (whip_push_check(ctx->self, o)) {
            ctx->rec_a->state_flags |= 4;
        }
        return;
    }
    case 3: {
        Wrestler *w = ctx->self;
        if (w->state == 18) {  // 0x12, pushed from the ring
            w->flags5c |= 0x100;
            ctx->self->flags8a |= 0x2000;
        }
        move_event(ctx, ctx->self->state != 18 ? 2647 : 2646);
        return;
    }
    case 4:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8013000C: the d-pad word at `at` limited to the side's two ways (0x801538F0 / 0x801538F8 by
// dir); none held: away from anyone there, else toward the middle. It ends as the side's way for the
// state (0x11 the first, else the second): 1 when that is the other way.
// No Mercy: whip_ctx_steer (0x8011BF68). No difference found (this game's tables and state number); `o`
// reaches whip_ctx_targets only because a1 is left holding it.
s32 whip_ctx_steer(const Wrestler *w, const Wrestler *o, u32 at) {
    u16 a = mem_u16(0x801538F0 + 2u * (u32)(s32)w->dir), b = mem_u16(0x801538F8 + 2u * (u32)(s32)w->dir);
    u16 mask = b | a;
    mem_w16(at, mem_u16(at) & mask);
    if (!(mem_u16(at) & 0xF00)) {
        u16 t = whip_ctx_targets(w, o);  // ? a1 is not set for this call: it still holds `o`
        if (t == 0 || t == mask) {
            switch (w->dir) {
            case 0: mem_w16(at, w->pos.x < 0.0f ? 512 : 256); break;
            case 1: mem_w16(at, 0.0f < w->pos.z ? 2048 : 1024); break;
            case 2: mem_w16(at, 0.0f < w->pos.x ? 256 : 512); break;
            case 3: mem_w16(at, w->pos.z < 0.0f ? 1024 : 2048); break;
            default: break;
            }
        } else {
            u16 first = mem_u16(0x801538F0 + 2u * (u32)(s32)w->dir);
            mem_w16(at, (first & t) ? mem_u16(0x801538F8 + 2u * (u32)(s32)w->dir) : first);
        }
    }
    u32 d = 2u * (u32)(s32)w->dir;
    if (w->state == 17) {  // 0x11
        u16 first = mem_u16(0x801538F0 + d);
        if (first & mem_u16(at)) {
            mem_w16(at, first);
            return 0;
        }
        mem_w16(at, mem_u16(0x801538F8 + d));
        return 1;
    }
    u16 first = mem_u16(0x801538F8 + d);
    if (first & mem_u16(at)) {
        mem_w16(at, first);
        return 0;
    }
    mem_w16(at, mem_u16(0x801538F0 + d));
    return 1;
}

// N64 0x8013026C: the d-pad bits along the ropes of side w->dir toward any other wrestler (not w, not
// `o`, present, flags5c 0x18) past 190 on that side.
// No Mercy: whip_ctx_targets (0x8011C1C8). The presence test is +0x18 (No Mercy roster_id) != -1 and the
// place test flags5c 0x18 (No Mercy location 0x03).
u16 whip_ctx_targets(const Wrestler *w, const Wrestler *o) {
    u16 bits = 0;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *x = &g_wrestlers[i];
        if (i == w->slot || i == o->slot || wf<s16>(x, 0x18) == -1 || !(x->flags5c & 0x18))
            continue;
        const Vec3 &p = x->point_120;
        bool past = false;
        switch (w->dir) {
        case 0: past = 190.0 < (f64)p.z; break;
        case 1: past = 190.0 < (f64)p.x; break;
        case 2: past = (f64)p.z < -190.0; break;
        case 3: past = (f64)p.x < -190.0; break;
        default: break;
        }
        if (!past)
            continue;
        switch (w->dir) {
        case 0: bits |= p.x < w->point_120.x ? 0x200 : 0x100; break;
        case 1: bits |= w->point_120.z < p.z ? 0x800 : 0x400; break;
        case 2: bits |= w->point_120.x < p.x ? 0x100 : 0x200; break;
        case 3: bits |= p.z < w->point_120.z ? 0x400 : 0x800; break;
        default: break;
        }
    }
    return bits;
}

// N64 0x80130488: pushing along the ropes (past 125 from the middle): 0 not pushing out, 1 past the end,
// 2 with someone there (whip_ctx_targets).
// No Mercy: whip_ctx_dpad (0x8011C3E4). No difference found; `o` reaches whip_ctx_targets only because
// a1 is left holding it.
s32 whip_ctx_dpad(const Wrestler *w, const Wrestler *o, u16 dpad) {
    bool out = false;
    if (w->dir == 0 || w->dir == 2) {
        if ((dpad & 0x200) && (f64)w->point_120.x < -125.0)
            out = true;
        else if ((dpad & 0x100) && 125.0 < (f64)w->point_120.x)
            out = true;
    } else if (w->dir == 1 || w->dir == 3) {
        if ((dpad & 0x400) && (f64)w->point_120.z < -125.0)
            out = true;
        else if ((dpad & 0x800) && 125.0 < (f64)w->point_120.z)
            out = true;
    }
    if (!out)
        return 0;
    return (u16)(dpad & whip_ctx_targets(w, o)) ? 2 : 1;  // ? a1 is not set for this call: it still holds `o`
}

// N64 0x801305B4: 1 when w, pushed, runs into a wrestler other than `o` within 1024 of straight ahead.
// No Mercy: whip_push_check (0x8011C510). The wrestler hit is not checked against 4 (No Mercy returns 1
// for 4 and above); the angle comes from func_8013F880's fourth word and func_8013F67C (No Mercy angle_to
// / angle_diff).
s32 whip_push_check(Wrestler *w, Wrestler *o) {
    s32 hit = wrestler_translate_pushed(w, nullptr, o->slot);
    if (hit == -1)
        return 0;
    if ((u32)hit >= 4)
        VP_UNPORTED("whip_push_check: the original does not check the wrestler hit");
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    func_8013F880(&w->point_120, &g_wrestlers[hit].point_120, &rel);
    s32 angle;
    std::memcpy(&angle, &rel.w, 4);
    return abs_i(func_8013F67C(w->facing, angle)) < 1024;
}

// N64 0x801385A0: state 0x8A, carrying the opponent on the shoulders. Step 0 records who is carried
// (0x8015DC20[slot]) and rolls chance_roll kind 12: the lift 7945, or too heavy: state_flags 0x08 and
// 7959 into step 6. Step 1 follows the carried until the lift ends, then carries (7947). Step 2 (+0x72
// bits 0x05 every frame): let go (state_flags 0x01, R pressed or func_800FB8A8) drops them (7949);
// state_flags 0x10 they come off (7955, or 7957 with flags8a 0x02) into step 4; 0x04 they escape
// behind (7951) into step 5; 0x02 the reversal plays the carried one's style; else carry_walk.
// Steps 3-6 finish the animation in bounds; step 5 calls func_801256C4 at anim_frames_left 1.
// No Mercy: state_81_carry (0x80125190). chance_roll kind 12 (No Mercy 10); the carrying mark is
// +0x72 |= 0x05 (No Mercy flags80 |= 0x140); step 5's call at frame 1 is func_801256C4(rec_c, rec_c,
// w) (No Mercy apply_damage(rec_c, w)); step 6's move_event bits are 600 (No Mercy 601).
void state_8A_carry(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 carried = 0x8015DC20 + 4u * (u32)ctx->slot;  // who each slot carries (No Mercy 0x80159280)
    switch ((u32)(s32)w->state_step < 7 ? w->state_step : -1) {
    case 0: {
        mem_w32(carried, (u32)ctx->slot_a);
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
        u16 sf = w->state_flags;
        wf<u8>(w, 0x72) |= 5;  // ? +0x72: No Mercy's flags80 0x140 (carrying) as bits 0x04 | 0x01
        if ((sf & 1) || (ctx->pressed & 0x10) || func_800FB8A8()) {
            w->state_flags |= 1;
            wrestler_set_anim(w, 7949, 1);  // drops them off
            w->state_step++;
        } else if (w->state_flags & 0x10) {
            wrestler_set_anim(w, (w->flags8a & 2) ? 7957 : 7955, 1);  // they come off
            w->state_step = 4;
        } else if (w->state_flags & 4) {
            wrestler_set_anim(w, 7951, 1);  // they escape landing behind
            w->state_step = 5;
        } else if (w->state_flags & 2) {
            wrestler_set_anim(w, anim_style(o, 1), 1);  // the reversal
        } else {
            s32 c = mem_s32(carried);
            if ((u32)c >= 4) VP_UNPORTED("carried slot out of range");  // the original does not check
            carry_walk(w, &g_wrestlers[c], ctx->buttons);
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
        s32 c = mem_s32(carried);
        if ((u32)c >= 4) VP_UNPORTED("carried slot out of range");  // the original does not check
        state_bounds(w, &g_wrestlers[c], nullptr, 0);
        if (w->anim_frames_left == 1)
            func_801256C4(ctx->rec_c, ctx->rec_c, w);  // No Mercy: apply_damage(rec_c, w)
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

// N64 0x801388D8: state 0x8B, being carried on the shoulders. Step 0: the carrier failed (its
// state_flags 0x08): 7960 into step 6, else lifted (7946). Step 1: at the lift's end carried (7948),
// escape from func_80125B08 kind 6, mash_count reset. Step 2 (+0x72 bits 0x06, following the
// carrier): its state_flags 0x01 dropped off (7950); 0x10 knocked off (7956, or 7958 with flags8a
// 0x02) into step 4, opponent from slot_d; 0x04 escaping behind (7952) into step 5; 0x02 the reversal
// (own style, pair 104 / 105); else recover_tick: CPU (in_byte) clears escape, flags_e9 0x01 asks the
// carrier to let go, else the reversal (carrier state_flags 0x02, move 168).
// No Mercy: state_82_carried (0x801254C4). The carried mark is +0x72 |= 0x06 (No Mercy flags80 |=
// 0x180) and is set before pair_follow, which runs before the checks as there; the reversal pair is
// 104 / 105 (No Mercy 95 / 96); step 4's move_event bits are 31232 as there.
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
            w->escape = (s16)func_80125B08(w, o, 6);  // No Mercy: escape_time(w, o, 6)
            mash_count(w, 0, 0);
            w->state_step++;
        }
        return;
    case 2: {
        wf<u8>(w, 0x72) |= 6;  // ? +0x72: No Mercy's flags80 0x180 (carried) as bits 0x04 | 0x02
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        u16 osf = o->state_flags;
        if (osf & 1) {
            wrestler_set_anim(w, 7950, 1);  // dropped off
            w->state_step++;
        } else if (osf & 0x10) {
            wrestler_set_anim(w, (w->flags8a & 2) ? 7958 : 7956, 1);  // knocked off / flipped forward
            w->state_step = 4;
            w->opponent = w->slot_d;
        } else if (osf & 4) {
            wrestler_set_anim(w, 7952, 1);  // escaping to land behind
            w->state_step = 5;
        } else if (osf & 2) {
            wrestler_set_anim(w, anim_style(w, 0), 1);
            func_800F9090(w, 104, o, 105);  // the reversal pair (No Mercy wrestler_pair_set_state_move)
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->in_byte) {
                w->escape = 0;
            } else if (w->flags_e9 & 1) {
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

// N64 0x80138B5C: carrying: w walks by the d-pad (walk_speed(w, 0, 3); diagonals x 0.707), slides
// 4.0 past the carried one, stays in bounds, the carried one moves by the same x / z and is kept in
// bounds against w; B / A (0x8000 / 0x4000) turn both by 34 a frame.
// No Mercy: carry_walk (0x80125748). walk_speed takes (w, 0, 3) (No Mercy (w, 0x10)); the slide is
// wrestler_slide_with(w, c->slot, 4.0) (No Mercy calls wrestler_move_step directly with the same
// effect); the step vector's y is never written (wrestler_translate reads only x / z).
void carry_walk(Wrestler *w, Wrestler *c, u16 b) {
    Vec3 start = w->pos;  // the original copies pos and facing (16 bytes); only x / z are used
    Vec3 d;
    d.x = 0.0f;
    d.y = 0.0f;  // ? the original leaves d.y unset (stack garbage); wrestler_translate never reads it
    d.z = 0.0f;
    if (b & 0xF00) {
        f32 s = walk_speed(w, 0, 3);
        if (b & 0x800)
            d.z = s;
        if (b & 0x100)
            d.x = s;
        if (b & 0x400)
            d.z = -s;
        if (b & 0x200)
            d.x = -s;
        if (!(dpad_dir8(b) & 1)) {
            d.x = (f32)((f64)d.x * 0.707106781);
            d.z = (f32)((f64)d.z * 0.707106781);
        }
        wrestler_translate(w, &d);
    }
    wrestler_slide_with(w, c->slot, 4.0f);
    keep_in_bounds_self(w, 1.0f, 0, 2);
    d.x = w->pos.x - start.x;
    d.z = w->pos.z - start.z;
    wrestler_translate(c, &d);
    keep_in_bounds_pair(c, w, nullptr, 1.0f, 2);
    s32 turn = (b & 0x8000) ? 0x22 : 0;
    if (b & 0x4000)
        turn -= 34;
    w->facing = angle_add(w->facing, turn);
    c->facing = angle_add(c->facing, turn);
}

// N64 0x80138D30: state 0x53, the grapple attempt. Steps 0-2: the input history cleared; flags78 from
// the spirit mode (flags_ee 0x04 -> 0x01, 0x08 -> 0x02) and the attrs trait (+0x30 bit 0x04 ->
// 0x10000000); with flags8a 0x80 the slide and bounds until the animation ends (from the apron,
// flags5c 0x10: then on the apron line, 6843); else walking and turning toward the opponent; the press
// kind: B becomes the strike 34 step 1, a hold sets flags78 0x04 and either way the next step. Step 3:
// drops the weapon, starts the reach. Step 4: turns toward the opponent (34 a frame) up to the hold
// frame, grapple_attempt_target and grapple_attempt_resolve; off the apron the slide (2) and bounds
// (not during 6986); a running attempt moves to step 5 after the hold frame; move_event. Step 7 (the
// grapple out of a crouch, flags78 0x810 plus the spirit bits; 6976, or 6982 with the attrs trait) and
// 8 (the running grab 0x68 / 0x69 by the side, the move's style) start their animations into step 4.
// No Mercy: state_50_grapple_attempt (0x80125900). No aux_timer reset or count; flags78 also takes
// 0x02 from flags_ee 0x08 and 0x10000000 from the attrs trait (steps 1 and 7); walk_step mode 0 and
// the opp_distance argument (No Mercy mode 2); no grapple_attempt_double check before the press kind;
// a hold goes to the next step by wrestler_set_step(w, -1) (No Mercy 3); weapon release is
// func_801509CC(w) (one argument); step 7 picks 6976 / 6982 by the trait; step 8 always plays
// anim_style(w, 0) (No Mercy 11904 unless both in the same place).
void state_53_grapple_attempt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch ((u32)(s32)w->state_step < 9 ? w->state_step : -1) {
    case 0:
        input_history_clear(ctx->slot);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->flags78 = 0;
        if (w->flags_ee & 4)
            w->flags78 |= 1;
        if (w->flags_ee & 8)
            w->flags78 |= 2;
        // ? attrs (a pointer to the attribute record) +0x30 bit 0x04: a wrestler trait; meaning unknown
        if (mem_u32(w->attrs + 0x30) & 4)
            w->flags78 |= 0x10000000;
        w->state_step++;
        [[fallthrough]];
    case 2: {
        u16 f8a = w->flags8a;
        if (f8a & 0x80) {
            if (w->flags5c & 0x10)  // on the apron
                w->flags8a = f8a | 0x800;
            wrestler_slide(w, 4.0f);
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
            if (w->anim_frames_left <= 0) {
                w->flags8a &= 0xFF7F;
                if (w->flags8a & 0x800) {
                    apron_line_pos(w, &w->pos);
                    wrestler_set_anim(w, 6843, 2);
                    return;
                }
            }
            if (!(w->flags8a & 0x80)) {
                walk_step(ctx, ctx->buttons, 0, ctx->opp_distance);
                if (!(w->flags5c & 0x10))
                    wrestler_turn_toward(w, ctx->facing_to_opponent, 341, 512);
            }
        } else {
            walk_step(ctx, ctx->buttons, 0, ctx->opp_distance);
            if (!(w->flags5c & 0x10))
                wrestler_turn_toward(w, ctx->facing_to_opponent, 341, 512);
        }
        input_press_kind(ctx->slot, &w->press_kind);
        u8 pk = w->press_kind;
        if (pk & 3) {
            if (pk & 8) {
                wrestler_set_state_now(w, 34);  // 0x22: the strike (No Mercy's Strike)
                w->state_step = 1;
            } else {
                if (pk & 1)
                    w->flags78 |= 4;  // strong
                wrestler_set_step(w, -1);  // -1: the next step
            }
        }
        return;
    }
    case 3:
        func_801509CC(w);  // drops the weapon (No Mercy weapon_release(w, 0))
        grapple_attempt_start_anim(ctx);
        w->state_step++;
        return;
    case 4: {
        // anim_player[9]: the hold frame (No Mercy's AP_HOLD_FRAME)
        if (!(w->flags78 & 0x68) && !((s32)w->anim_player[9] < (s32)w->anim_frame))
            wrestler_turn_toward(w, ctx->facing_to_opponent, 34, 0);
        s32 t = grapple_attempt_target(w);
        if (t != -1) {
            if ((u32)t >= 4) VP_UNPORTED("grapple target out of range");  // the original does not check
            if (grapple_attempt_resolve(w, &g_wrestlers[t]))
                return;
        }
        if (!(w->flags5c & 0x10)) {
            wrestler_slide(w, 2.0f);
            if (w->anim_id != 6986)  // no bounds during 6986 (No Mercy: the reach over the barrier)
                keep_in_bounds_self(w, 1.0f, 0, 2);
        }
        if ((w->flags78 & 0x40) && (s32)w->anim_player[9] < (s32)w->anim_frame)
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
        w->flags78 = 2064;
        if (w->flags_ee & 4)
            w->flags78 |= 5;
        if (w->flags_ee & 8)
            w->flags78 |= 6;
        s32 anim;
        if (mem_u32(w->attrs + 0x30) & 4) {  // ? the attrs trait, as in step 1
            w->flags78 |= 0x10000000;
            anim = 6982;
        } else {
            anim = 6976;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = 4;
        return;
    }
    case 8: {
        u32 rel = func_8013FCBC(w, ctx->rec_a);  // No Mercy: relative_position
        wrestler_start_move(w, ctx->slot, ((rel & 8) ? 0x69 : 0) | 0x68);
        wrestler_set_anim(w, anim_style(w, 0), 3);
        w->flags78 = 2112;
        w->state_step = 4;
        return;
    }
    default:
        return;
    }
}

// N64 0x801391B0: what the attacker plays when a grapple attempt starts. From the apron (flags5c
// 0x10): flags78 0x20, on the apron line, 6987 (6988 strong). Without the attrs trait (+0x30 bit
// 0x04), at an opponent with flags5c 0x800 in the same place (flags5c 0x68 shared) whose flags86 has
// 0x220: flags78 0x08 and the grab move 102 (flags78 0x400000), strong 90 / 98, weak 86 / 94 (the
// second with flags86 0x40), played in its style. Else 6986 when func_80139380 (No Mercy
// grapple_attempt_slide) says so; nothing when func_8013949C (which plays 6974 itself under the
// trait) does; else the reach 6974 (6980 with the trait), + 4 with flags78 0x03, + 1 strong.
// No Mercy: grapple_attempt_start_anim (0x80125D44). The draped-opponent grab is skipped under the
// attrs trait; its move numbers are 102 / 90 / 98 / 86 / 94 (No Mercy 94 / 88 / 92 / 86 / 90); there
// is no from-behind grab (No Mercy's facing check, 86 / 88); func_8013949C is a new early return; the
// reach base is picked by the trait with + 4 for flags78 0x03 (No Mercy 11896 for 0x01 else 11892).
void grapple_attempt_start_anim(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u16 f5c = w->flags5c;
    if (f5c & 0x10) {
        w->flags78 |= 0x20;
        apron_line_pos(w, &w->pos);
        wrestler_set_anim(w, (w->flags78 & 4) ? 6988 : 6987, 2);
        return;
    }
    if (!(mem_u32(w->attrs + 0x30) & 4)) {  // ? the attrs trait (see state_53_grapple_attempt)
        Wrestler *a = ctx->rec_a;
        u16 a5c = a->flags5c;
        if ((a5c & 0x800) && (f5c & a5c & 0x68) && (a->flags86 & 0x220)) {
            w->flags78 |= 8;
            u32 f = w->flags78;
            s32 move;
            if (f & 0x400000) {
                move = 102;
            } else if (f & 4) {
                move = (ctx->rec_a->flags86 & 0x40) ? 98 : 90;
            } else {
                move = (ctx->rec_a->flags86 & 0x40) ? 94 : 86;
            }
            wrestler_start_move(w, w->slot, move);
            wrestler_set_anim(w, anim_style(w, 0), 3);
            return;
        }
    }
    if (func_80139380(ctx)) {  // No Mercy: grapple_attempt_slide
        wrestler_set_anim(w, 6986, 3);
        return;
    }
    if (func_8013949C(ctx))
        return;
    s32 anim = (mem_u32(w->attrs + 0x30) & 4) ? 6980 : 6974;
    u32 f = w->flags78;
    if (f & 3)
        anim += 4;
    anim += (f & 4) ? 1 : 0;
    wrestler_set_anim(w, anim, 3);
}

// N64 0x801395BC: the wrestler a grapple attempt reaches this frame (-1 none), inside the window
// anim_player[8]..[9]. Candidates from func_80134850 (up to 4, -1 ended). A grab (flags78 0x08): any
// within 90 of point_120 and within 227 of straight ahead. A running reach (0x40): the move's three
// joints (move +13..+15) against the target's point_120 by the summed radii (0x801758E0 table, 100
// bytes a slot). Else: both on the floor-side zone (w flags5c 0x20, target 0x48) joints 17 / 19 at 45,
// or with flags78 0x20 joints 17 / 18 at 35; otherwise a point ahead of the body by the shoulder
// (joint 9) reach less half the hand-shoulder span, against the target's joint 3 (radius +0x0C +
// half) and point_120 (radius +0x04 x 0.8 + half).
// No Mercy: grapple_attempt_target (0x80126384). func_80134850 takes (w, 0, out) (No Mercy's
// hit_candidates has four arguments) and fills 4 entries; no skip of candidates >= 100; the
// joints and the table differ (100-byte records at 0x801758E0, No Mercy 112 at 0x8016B728); the
// floor-reach test is w flags5c 0x20 with the target's 0x48 and has no skip of a ladder climber; the
// hand-reach test has no ladder skip either; the point ahead keeps point_at_offset's y (No Mercy sets
// it to the shoulder's y, here the y is unused by the distance test); no cage-wall height (320) test.
s32 grapple_attempt_target(Wrestler *w) {
    s32 frame = w->anim_frame;
    if (frame < (s32)w->anim_player[8])
        return -1;
    if ((s32)w->anim_player[9] < frame)
        return -1;
    s32 cand[4];
    func_80134850(w, 0, cand);  // No Mercy: hit_candidates
    u32 f = w->flags78;
    if (f & 8) {
        for (s32 i = 0; cand[i] != -1; i++) {
            s32 t = cand[i];
            if ((u32)t >= 4) VP_UNPORTED("candidate out of range");  // the original does not check
            Vec4 out;
            if (!func_8013FB14(&w->point_120, &g_wrestlers[t].point_120, 90.0f, &out))
                continue;
            s32 ang;  // out +0x0C holds the angle as an s32 (trunc.w.d stored raw)
            std::memcpy(&ang, &out.w, 4);
            if (abs_i(func_8013F67C(w->facing, ang)) < 227)  // No Mercy: angle_diff
                return t;
        }
        return -1;
    }
    if (f & 0x40) {
        for (s32 i = 0; cand[i] != -1; i++) {
            s32 t = cand[i];
            if ((u32)t >= 4) VP_UNPORTED("candidate out of range");  // the original does not check
            for (s32 r = 0; r < 3; r++) {
                s32 j = mem_s8(w->move + 13 + r);
                // the slot's joint radii (0x801758E0 + 100 * slot, f32 by joint); +0x04 is joint 1's
                f32 lim = mem_f32(0x801758E0 + 100u * (u32)(s32)w->slot + 4u * (u32)j) +
                          mem_f32(0x801758E4 + 100u * (u32)t);
                const Vec3 *pj = (const Vec3 *)&wf<f32>(w, 0xB8 + 16 * j);  // joint j (16-byte records from +0xB8)
                if (func_8013FB14(pj, &g_wrestlers[t].point_120, lim, nullptr))
                    return t;
            }
        }
        return -1;
    }
    if (cand[0] == -1)
        return -1;
    const Vec3 *j9 = (const Vec3 *)&wf<f32>(w, 0x148);   // joint 9 (No Mercy: the shoulder)
    const Vec3 *j17 = (const Vec3 *)&wf<f32>(w, 0x1C8);  // joint 17 (No Mercy: the hand)
    const Vec3 *j18 = (const Vec3 *)&wf<f32>(w, 0x1D8);  // joint 18
    const Vec3 *j19 = (const Vec3 *)&wf<f32>(w, 0x1E8);  // joint 19
    for (s32 i = 0; cand[i] != -1; i++) {
        s32 t = cand[i];
        if ((u32)t >= 4) VP_UNPORTED("candidate out of range");  // the original does not check
        Wrestler *o = &g_wrestlers[t];
        // the original copies the two joints (16 bytes each) to the stack per candidate; same values
        const Vec3 *pa, *pb;
        f32 reach;
        bool two = false;
        if ((w->flags5c & 0x20) && (o->flags5c & 0x48)) {
            pa = j17;
            pb = j19;
            reach = 45.0f;
            two = true;
        } else if (w->flags78 & 0x20) {
            pa = j17;
            pb = j18;
            reach = 35.0f;
            two = true;
        }
        if (two) {
            if (func_8013FB14(pa, &o->point_120, reach, nullptr))
                return t;
            if (func_8013FB14(pb, &o->point_120, reach, nullptr))
                return t;
            continue;
        }
        f32 half = (f32)((f64)func_8013F880(j17, j9, nullptr) * 0.5);
        f32 ahead = func_8013F880(j9, &w->point_120, nullptr) - half;
        Vec3 off;
        off.x = 0.0f;
        off.y = 0.0f;  // ? the original leaves off.y unset; point_at_offset reads only x / z
        off.z = ahead;
        Vec3 p;
        point_at_offset(&w->point_120, &off, w->facing, &p);
        // ? p.y is whatever point_at_offset leaves; func_8013FB14 measures x / z only
        f32 lim = mem_f32(0x801758EC + 100u * (u32)t) + half;
        if (func_8013FB14(&p, (const Vec3 *)&wf<f32>(o, 0xE8), lim, nullptr))  // the target's joint 3
            return t;
        lim = (f32)((f64)mem_f32(0x801758E4 + 100u * (u32)t) * 0.8 + (f64)half);
        if (func_8013FB14(&p, &o->point_120, lim, nullptr))
            return t;
    }
    return -1;
}

// N64 0x80139AD4: what a grapple attempt that reached `def` does; 1 when the attempt is done with.
// From behind (func_8013FCBC bit 0x08) flags78 0x80. A defender in 27 loses 10 spirit. Nothing on
// flags5c 0x200, or +0x72 bits 0x03 without 0x10; the defender drops its weapon. A defender in the air
// (act_flags 0x0F, 151 step 3, or 130-134 without flags5c 0x01): caught (145 / 146; flags78 0x8000000
// with act_flags 0x02) when the attacker is in the ring (flags5c 0x08), not running and without the
// attrs trait. A grab (flags78 0x08) without the trait: 100 / 101 unless from behind. Not rear and not
// flags_e9 0x01: the evade 116 in the same place within count_timer 2 (4 with the trait and strong)
// deflects (117 / 118), as does timed press kind 3 (not on 85); two attempts meeting (def in 0x53 step
// 4 before frame 3) or timed press kind 4 (not on 85) take flags78 0x200000 into func_8013A198. Then:
// a busy defender (flags5c 0x01, not 85) refuses; 138 refuses; 55 with frame_flags 0x08 in the ring:
// 67 / 68; 85 with flags78 0x200000 refuses; from the floor at the apron grapple; the strong-pair lock
// (flags78 0x80000, bonus_flags 0x08) between two healthy (151+) wrestlers sharing attrs +0x34 bit
// 0x10, the defender in its own attempt window; the double team (no trait); with the trait the
// special throws (121 with hit_flags 0x80400 / 0x80800, or 48 with move +17 = 2 / 3 and hit_flags
// 0xC0000 / 0x8C0000); else func_8013A198, a running attempt only at a defender in the same zone.
// No Mercy: grapple_attempt_resolve (0x801269DC). The refusal tests are flags5c 0x200 and +0x72
// (No Mercy flags80 / stay_flags); the airborne catch also needs no attrs trait; the grab pair has no
// three-way 0x1000 branch and is skipped under the trait; the evade window is 2 / 4 frames by the
// trait and strong (No Mercy 4) and has no running counter with move 90; the 0x80000 strong-pair lock
// and the trait's special throws (states 121 and 48 set on the defender) are new; the running attempt
// grapples only a defender with the same flags5c 0x78 zone bits and not frame_flags 0x01 / flags5c
// 0x10; grapple_start_pair is func_8013A198.
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def) {
    if (func_8013FCBC(att, def) & 8)  // No Mercy: relative_position
        att->flags78 |= 0x80;
    if (def->state == 27)  // 0x1B (No Mercy: swinging a weapon)
        wrestler_add_spirit(def, -10);
    if (def->flags5c & 0x200)
        return 0;
    u8 b72 = wf<u8>(def, 0x72);  // ? +0x72: No Mercy's flags80 0x40 / 0x80 / 0x200 as 0x01 / 0x02 / 0x10
    if ((b72 & 3) && !(b72 & 0x10))
        return 0;
    func_801509CC(def);  // drops the weapon
    // the state word: +0x20 state and +0x22 state_step read as one 32-bit word
    u32 stw = (u32)(u16)def->state << 16 | (u16)def->state_step;
    if ((def->act_flags & 0xF) || stw == 0x00970003 ||
        (!(def->flags5c & 1) && ((u32)(u16)def->state - 130u) < 5)) {
        // the defender in the air: 151 step 3 or the dive states 130-134
        if (!(att->flags5c & 8))
            return 0;
        if (att->flags78 & 0x40)
            return 0;
        if (mem_u32(att->attrs + 0x30) & 4)  // ? the attrs trait
            return 0;
        att->flags78 = (def->act_flags & 2) ? 0x8000000 : 0;
        func_800F9090(att, 145, def, 146);  // catch the flyer (No Mercy 0x88 / 0x89)
        return 1;
    }
    if (!(mem_u32(att->attrs + 0x30) & 4) && (att->flags78 & 8)) {
        if (att->flags78 & 0x80)
            return 0;
        func_800F9090(att, 100, def, 101);  // the grab pair (No Mercy 0x5B / 0x5C)
        return 1;
    }
    s32 st;
    if (!(def->flags_e9 & 1)) {
        u32 f = att->flags78;
        if (!(f & 0x80)) {
            if (def->state == 116) {  // 0x74: the evade (No Mercy's 0x6B)
                if (!(att->flags5c & def->flags5c & 0x68))
                    return 0;
                s32 lim = 2;
                if ((mem_u32(att->attrs + 0x30) & 4) && (f & 4))
                    lim = 4;
                if (lim < (s16)def->count_timer)
                    return 0;
                func_800F9090(def, 117, att, 118);  // deflected (No Mercy 0x6C / 0x6D)
                return 0;
            }
            if (def->state != 85 && timed_press_check(def, 0, 0, 3)) {  // 0x55: locked up
                func_800F9090(def, 117, att, 118);
                return 0;
            }
        }
        if (!(def->flags_e9 & 1)) {
            u32 f2 = att->flags78;
            if (!(f2 & 0xC0) && (att->flags5c & def->flags5c & 0x68)) {
                if (def->state == 83 && def->state_step == 4 && def->anim_frame < 3) {  // both attempting
                    att->flags78 = f2 | 0x200000;
                    func_8013A198(att, def);  // No Mercy: grapple_start_pair
                    return 1;
                }
                if (timed_press_check(def, 0, 0, 4)) {
                    st = def->state;
                    if (st != 85) {
                        att->flags78 |= 0x200000;
                        func_8013A198(att, def);
                        return 1;
                    }
                    goto checks;
                }
            }
        }
    }
    st = def->state;
    if (st != 85) {
        if (def->flags5c & 1)
            return 0;
        st = def->state;
    }
checks:
    if (st == 138)  // 0x8A: carrying
        return 0;
    if (st == 55) {  // 0x37
        if (!(att->flags5c & def->flags5c & 8))
            return 0;
        if (att->flags78 & 0x40)
            return 0;
        if (def->frame_flags & 8)
            func_800F9090(att, 67, def, 68);  // No Mercy: the yank down 0x40 / 0x41
        return 0;
    }
    if (st == 85 && (def->flags78 & 0x200000))
        return 0;
    if ((att->flags5c & 0x20) && (def->flags5c & 0x10) && def->state != 85 && !(att->flags78 & 0x40)) {
        func_8013A198(att, def);  // from the floor at the apron
        return 1;
    }
    if (!((att->flags_e9 | def->flags_e9) & 1) &&
        !((mem_u32(att->attrs + 0x30) | mem_u32(def->attrs + 0x30)) & 4) &&
        (mem_u32(att->attrs + 0x34) & mem_u32(def->attrs + 0x34) & 0x10)) {  // ? attrs +0x34 bit 0x10
        u32 fa = att->flags78;
        if (!(fa & 0x40) && !((att->bonus_flags | def->bonus_flags) & 8) && att->health >= 151 &&
            def->health >= 151 &&
            ((u32)(u16)def->state << 16 | (u16)def->state_step) == 0x00530004 &&  // def in 0x53 step 4
            (att->flags5c & def->flags5c & 0x48) && !(fa & 0x88) && !(def->flags78 & 8) &&
            !((s32)def->anim_frame < (s32)def->anim_player[8] - 2) &&
            !((s32)def->anim_player[9] < (s32)def->anim_frame)) {
            att->flags78 = fa | 0x80000;
            att->bonus_flags |= 8;
            func_8013A198(att, def);
            return 1;
        }
    }
    bool trait;
    if (!(att->flags_e9 & 1) && !(att->flags78 & 0x40)) {
        trait = (mem_u32(att->attrs + 0x30) & 4) != 0;
        if (!trait && grapple_double_team_check(att, def))
            return 1;
        if (!trait)
            trait = (mem_u32(att->attrs + 0x30) & 4) != 0;
    } else {
        trait = (mem_u32(att->attrs + 0x30) & 4) != 0;
    }
    if (trait) {
        if (def->state == 85)
            return 0;
        bool special = false;
        if (att->flags5c & 8) {
            u16 d5c = def->flags5c;
            if (d5c & 0x10) {
                func_800F8F88(def, 121);  // 0x79
                def->hit_flags = (att->flags78 & 4) ? 0x80800 : 0x80400;
                def->opponent = att->slot;
                def->pair_other = att->slot;
                return 0;
            }
            if (d5c & 0x40)
                special = true;
        }
        if (!special && (att->flags5c & 0x40) && (def->flags5c & 8))
            special = true;
        if (special) {
            mem_w8(att->move + 17, (att->flags78 & 4) ? 3 : 2);  // ? the move record's +0x11 byte
            def->hit_flags = 0xC0000;
            if (att->flags78 & 0x80)
                def->hit_flags = 0x8C0000;
            def->strike_flags = 0;
            def->opponent = att->slot;
            def->pair_other = att->slot;
            func_800F8F88(def, 48);  // 0x30
            return 0;
        }
    }
    if (def->state == 85)
        return 0;
    if (att->flags78 & 0x40) {  // a running attempt
        if (def->frame_flags & 1)
            return 0;
        if (def->flags5c & 0x10)
            return 0;
        if ((att->flags5c & 0x78) != (def->flags5c & 0x78))
            return 0;
    }
    func_8013A198(att, def);
    return 1;
}

// N64 0x8013A584: a double-team grapple: when the defender is locked up (state 0x55, its flags78
// 0x800, count_timer under 11) in the same place as both (flags5c 0x68 shared by the three) and
// neither its opponent nor the attacker has the attrs trait (+0x30 bit 0x04), the defender's opponent
// leads it: 0x1000 when neither holds flags78 0x80, 0x4000 one, 0x2000 both. 1 when started.
// No Mercy: grapple_double_team_check (0x8012712C). The place test is flags5c 0x68 (No Mercy
// location 0x3C5) and is made first; the attrs trait on the lead or the attacker blocks it (new).
s32 grapple_double_team_check(Wrestler *att, Wrestler *def) {
    s32 l = def->opponent;
    if ((u32)l >= 4) VP_UNPORTED("defender's opponent out of range");  // the original does not check
    Wrestler *lead = &g_wrestlers[l];
    if (!(def->flags5c & lead->flags5c & att->flags5c & 0x68))
        return 0;
    if (mem_u32(lead->attrs + 0x30) & 4)  // ? the attrs trait
        return 0;
    if (mem_u32(att->attrs + 0x30) & 4)
        return 0;
    if (def->state != 85)  // 0x55: locked up
        return 0;
    if (!(def->flags78 & 0x800))
        return 0;
    if (!((s16)def->count_timer < 11))
        return 0;
    s32 kind;
    if (lead->flags78 & 0x80)
        kind = (att->flags78 & 0x80) ? 8192 : 16384;
    else
        kind = (att->flags78 & 0x80) ? 16384 : 4096;
    double_team_grapple_start(lead, att, def, kind);
    return 1;
}

// N64 0x8013A690: sets three wrestlers on a double-team: a leads (0x8C), b joins (0x8D), c takes it
// (0x8E). Each attacker's side (flags78 0x8000 / 0x10000) by which way it faces of the other; `kind`
// the move's flags78 bit; the slots of the three cross-linked.
// No Mercy: double_team_grapple_start (0x80127214). The states are 0x8C / 0x8D / 0x8E (No Mercy
// 0x83 / 0x84 / 0x85); otherwise no difference found (flags5c bit 0x01 is No Mercy's flags80 0x01).
void double_team_grapple_start(Wrestler *a, Wrestler *b, Wrestler *c, u16 kind) {
    if (func_8013F67C(a->facing, b->facing) >= 0) {  // No Mercy's angle_diff
        a->flags78 |= 0x10000;
        b->flags78 |= 0x8000;
    } else {
        a->flags78 |= 0x8000;
        b->flags78 |= 0x10000;
    }
    func_800F8F88(a, 140);  // 0x8C, the leading attacker (No Mercy's wrestler_set_state_free, DoubleTeamFirstAttacker)
    func_800F8F88(b, 141);  // 0x8D, the partner (No Mercy's DoubleTeamPartner)
    func_800F8F88(c, 142);  // 0x8E, the victim (No Mercy's DoubleTeamVictim)
    a->flags5c |= 1;
    a->flags88 |= 6;
    b->flags5c |= 1;
    b->flags88 |= 2;
    c->flags5c |= 1;
    c->flags88 |= 2;
    a->flags78 |= (b->flags78 & 4) | kind;
    a->pair_slot = b->slot;
    wf<s32>(a, 0x2C0) = c->slot;  // No Mercy's pair_slot2
    a->opponent = c->slot;
    a->slot_d = b->slot;
    b->opponent = c->slot;
    b->slot_d = a->slot;
    b->flags78 = (b->flags78 & 0x18080) | (a->flags78 & 0x7000);
    c->opponent = a->slot;
    c->pair_other = a->slot;
    c->slot_d = b->slot;
}

// N64 0x8013A80C: the lock-up's attacker (state 0x54). Step 0 starts the pose (grapple_anim_
// defender); step 1 slides into place, then step 2 (8 for a clash, flags78 0x200000); step 2: with
// the attribute bit (attrs +0x30 bit 0x04) in a rear hold (flags78 0x80) straight on to step 3,
// else sets up the pair record once (distance 73.5 front / 53.5 rear, the pair angle), walks
// (grapple_walk) and runs the clock (grapple_timer: 1 a press, step 3; 2 the time-out, step 7 with
// state_flags 0x01); steps 3-4 read the move (lockup_input: 2 back to step 2, 3 the reversal
// (state_flags 0x04, the opponent's style animation), 4 the walk round (step 10), else a move: on a
// corner-slumped opponent (flags78 0x100 and the move's +0x1C bit 0x100000) 7400 / 7402 (rear) first
// and step 5 waits, then step 6 starts the move's animation and state 0x58); step 7 follows the pair
// until the break animation ends, then 7838 (flags78 0x200; step 9: move_event 0x200) or the end
// pose; step 8 the clash: damage from the generic move 0, then 7007; steps 10-11 the walk round
// (7049), then 7006 in the rear hold, back to step 2 with a fresh time limit.
// No Mercy: state_51_grapple_attacker (0x80127390). Step 1 has no running / whipped shortcut to
// step 4 (No Mercy: flags78 0x240 / 0x140); step 2 has the attrs bit 0x04 + rear-hold skip to step 3,
// and its pair record keeps only the distance (+4) and the angle (+0xC) (No Mercy zeroes +0 / +4 and
// writes +8 and +0x10); the corner move bit is in the move's +0x1C (No Mercy +0x20); the clash is one
// call func_801256C4(w, opponent, w) (No Mercy hit_move_copy then apply_damage); the walk round plays
// the one animation 7049 and only clears state_counter bit 0x01 (No Mercy picks front / rear and
// toggles state_counter 0x04 / 0x08), and always ends in the rear hold (flags78 |= 0x80, 7006;
// No Mercy swaps front / rear) with the time limit set before the animation.
void state_54_grapple_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags8a |= 0x2000;
    switch (w->state_step) {
    case 0:
        w->flags_f0 &= 0xF0;
        grapple_anim_defender(w, ctx->rec_a);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        if (!lockup_slide_in(ctx))
            return;
        if (w->flags78 & 0x200000)
            w->state_step = 8;  // the clash
        else
            w->state_step = w->state_step + 1;
        return;
    case 2: {
        // ? attrs (+0x2C4) is used as a pointer here: bit 0x04 of the word at +0x30 of what it points to
        if ((mem_u32(w->attrs + 0x30) & 4) && (w->flags78 & 0x80)) {
            w->state_step = w->state_step + 1;
            return;
        }
        if (!(w->state_counter & 1)) {
            w->state_counter |= 1;
            // the pair record of this slot (16 bytes at 0x8015DC30, No Mercy's g_grapple_pairs)
            u32 rec = 0x8015DC30 + 16 * (u32)ctx->slot;
            mem_wf32(rec + 4, (w->flags78 & 0x80) ? 53.5f : 73.5f);  // the pair distance
            mem_w32(rec + 12, (u32)angle_add(w->facing, 2048));    // the pair angle
            w->aux_timer = 0;
        }
        grapple_walk(ctx, 0x8015DC30 + 16 * (u32)ctx->slot);
        s32 r = grapple_timer(ctx);
        if (r == 0)
            return;
        if (r == 1) {
            w->state_step = w->state_step + 1;
        } else if (r == 2) {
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
        s32 v = lockup_input(ctx);
        if (v) {
            if (v == 2) {
                w->state_flags &= 0xFFFD;
                w->state_step = w->state_step - 2;
            }
            if (v == 3) {
                w->state_flags |= 4;
                wrestler_set_anim(w, anim_style(ctx->rec_a, 1), 1);
            }
            if (v == 4) {
                w->state_flags |= 8;
                w->state_step = 10;
            }
            return;
        }
        if ((w->flags78 & 0x100) && (mem_u32(w->move + 0x1C) & 0x100000)) {
            wrestler_set_anim(w, (w->flags78 & 0x80) ? 7402 : 7400, 1);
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
        wrestler_set_anim(w, anim_style(w, 0), (w->flags78 & 0x180) ? 1 : 3);
        wrestler_set_state(w, 88);  // 0x58, the move's attacker (No Mercy's MoveAttacker)
        return;
    case 7:
        if (!(w->flags78 & 0x700))
            pair_follow(w, ctx->rec_a, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_unpair(w);
        if (w->flags78 & 0x200) {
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
        func_801256C4(w, ctx->rec_a, w);  // the clash's damage (No Mercy: hit_move_copy + apply_damage)
        anim_end_apply(w);
        wrestler_set_anim(w, 7007, 1);
        return;
    case 9:
        move_event(ctx, 0x200);
        return;
    case 10:
        wrestler_set_anim(w, 7049, 2);
        w->state_flags &= 0xFFF5;
        w->state_counter &= 0xFFFE;
        w->state_step = w->state_step + 1;
        return;
    case 11:
        pair_follow(w, ctx->rec_a, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w->flags78 |= 0x80;
        w->count_timer = (u16)lockup_time_limit(w, ctx->rec_a);
        wrestler_set_anim(w, 7006, 1);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x8013AD34: the lock-up's defender (state 0x55), following the attacker's steps: step 0 the
// pose (grapple_defender_anim); step 1 the defender's input (grapple_defender_input), the slide in,
// then step 2 (8 for a clash); step 2 the input, the pair bounds in a lock-up (flags78 0x800), the
// attacker's state_flags: 0x01 its break animation + 1 (step 7), 0x08 the walk round (step 9), 0x02
// step 4; step 4 when the attacker has its move: a reversal (0x04) swaps the pair into 0x58 / 0x59
// with the defender leading, else on a corner move 7401 / 7403 (step 5 waits) or step 6: the
// attacker's style + 1 and state 0x59; step 7 follows the pair and move_event; step 8 the clash's
// end: the defender takes the rear hold (7006) as the new attacker, sides swapped, time limit 210 /
// 150; steps 9-10 the walk round (7050, then 7007).
// No Mercy: state_52_grapple_defender (0x801278C4). The corner move bit is in the attacker's move
// +0x1C (No Mercy +0x20); steps 9 and 10 play the fixed 7050 (mode 2) and 7007 (No Mercy the
// attacker's animation + 1, mode 3 then 1). Otherwise the same, with this game's states and ids.
void state_55_grapple_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags8a |= 0x2000;
    switch (w->state_step) {
    case 0:
        w->flags_f0 &= 0xF0;
        grapple_defender_anim(w, ctx->rec_a);
        w->count_timer = 0;
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        grapple_defender_input(w, ctx->rec_a, ctx->pressed);
        w->count_timer = (u16)(w->count_timer + 1);
        if (!lockup_slide_in_defender(w, ctx->rec_a))
            return;
        if (ctx->rec_a->flags78 & 0x200000)
            w->state_step = 8;
        else
            w->state_step = w->state_step + 1;
        return;
    case 2: {
        if (ctx->rec_a->flags78 & 0x800)
            w->dpad_held = keep_in_bounds_pair(w, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
        grapple_defender_input(w, ctx->rec_a, ctx->pressed);
        w->count_timer = (u16)(w->count_timer + 1);
        if (ctx->rec_a->state_flags & 1) {
            wrestler_set_anim(w, ctx->rec_a->anim_id + 1, 1);
            w->state_step = 7;
        }
        u16 sf = ctx->rec_a->state_flags;
        if (sf & 8)
            w->state_step = 9;
        else if (sf & 2)
            wrestler_set_step(w, 4);
        return;
    }
    case 3:
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 4: {
        Wrestler *a = ctx->rec_a;
        if (a->state == 84 && !(a->state_flags & 2)) {  // 0x54, the attacker still in the lock-up
            w->state_step = w->state_step - 2;
            return;
        }
        if (ctx->rec_a->state_flags & 4) {
            wrestler_set_anim(w, anim_style(w, 0), 1);
            wrestler_set_state(w, 88);              // 0x58 (No Mercy's MoveAttacker)
            wrestler_set_state(ctx->rec_a, 89);     // 0x59 (No Mercy's MoveDefender)
            wrestler_unpair(ctx->rec_a);
            w->flags88 |= 4;
            w->pair_slot = ctx->slot_a;
            ctx->rec_a->pair_other = ctx->slot;
            w->flags78 = ctx->rec_a->flags78;
            return;
        }
        a = ctx->rec_a;
        if ((a->flags78 & 0x100) && (mem_u32(a->move + 0x1C) & 0x100000)) {
            wrestler_set_anim(w, (a->flags78 & 0x80) ? 7403 : 7401, 1);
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
        wrestler_set_anim(w, anim_style(ctx->rec_a, 1), (ctx->rec_a->flags78 & 0x180) ? 1 : 3);
        wrestler_set_state(w, 89);  // 0x59 (No Mercy's MoveDefender)
        return;
    case 7:
        if (!(ctx->rec_a->flags78 & 0x700))
            pair_follow(w, ctx->rec_a, nullptr, 1.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 8:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_anim(w, 7006, 1);
        w->flags_f0 &= 0xF0;
        ctx->rec_a->flags_f0 &= 0xF0;
        func_800F9090(w, 84, ctx->rec_a, 85);  // 0x54 / 0x55 (No Mercy's wrestler_pair_set_state_move)
        w->state_step = 2;
        ctx->rec_a->state_step = 2;
        ctx->rec_a->count_timer = 0;
        ctx->rec_a->flags78 &= 0x804;
        w->flags78 = ctx->rec_a->flags78 | 0x80;
        w->count_timer = (w->flags78 & 4) ? 210 : 150;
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
        w->flags_f0 &= 0xF0;
        wrestler_set_anim(w, 7007, 1);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x8013B238: the attacker's lock-up pose and place from flags78: 0x800 the lock-up (6989 front
// at 73.5 / 7006 rear at 53.5), 0x100 an opponent slumped in the corner (7011 at 72.1 facing away
// from its facing / 7018 at 30 along it), 0x200 across the ropes (7022 at 76 from the apron line,
// facing the side's angle), 0x400 from the apron (7043, no slide), 0x80000 (7089 at 80 over 10
// frames), 0x200000 the clash (7070 / 7072 / 7074 / 7076 by the attrs bit of the two). The facing
// to turn to, the slide toward the point that far from the opponent over the slide frames, the
// position snapped to the body, the turn per frame; starts the animation (mode 2) and clears
// count_timer.
// No Mercy: grapple_anim_defender (0x80127DCC). New: flags78 0x80000 (80 over 10 frames); the clash
// animation is picked by the attrs +0x30 bit 0x04 of both wrestlers (and flags78 0x04) where No Mercy
// has one. The offset is not cleared: its z is func_8013F880's dz unless a kind sets it; the
// apron's slide clears step_vec x / z only (No Mercy all three); the slide is func_800F9538 toward the
// point (No Mercy slide_vector with p.y set) and the position is snapped with
// wrestler_move_pos_to_pelvis (No Mercy copies point_120 x / z into pos).
void grapple_anim_defender(Wrestler *w, Wrestler *other) {
    // func_8013F880's result on the stack: dx, the distance, dz, the angle (an s32 in the 4th word)
    Vec4 r;
    func_8013F880(&w->point_120, &other->point_120, &r);
    s32 ang;
    std::memcpy(&ang, &r.w, 4);
    w->lockup_facing = ang;
    // The offset reuses that stack: x cleared, y the distance (unread: point_at_offset uses x / z
    // only), z left as dz unless a kind below sets it.
    Vec3 off = {0.0f, r.y, r.z};
    w->slide_frames = 6;
    // ? s2 is not set when flags78 has none of the bits below: the original passes the caller's s2.
    s32 anim = 0;
    u32 f = w->flags78;
    if (f & 0x800) {
        if (f & 0x80) {
            anim = 7006;
            off.z = 53.5f;
        } else {
            anim = 6989;
            off.z = 73.5f;
        }
    }
    if (f & 0x100) {
        if (f & 0x80) {
            anim = 7018;
            w->lockup_facing = other->facing;
            off.z = 30.0f;
        } else {
            w->lockup_facing = angle_add(other->facing, 2048);
            off.z = 72.1f;  // 0x42903333
            anim = 7011;
        }
    }
    if (f & 0x200) {
        w->dir = (s16)other->ring_zone;
        other->dir = (s16)other->ring_zone;
        // the facing toward each side of the ring (No Mercy's A_SIDE_ANGLES)
        w->lockup_facing = mem_s32(0x80153C10 + (u32)(4 * (s32)other->ring_zone));
        anim = 7022;
        off.z = 76.0f;
    }
    if (f & 0x400) {
        w->dir = (s16)w->ring_zone;
        other->dir = (s16)w->ring_zone;
        w->lockup_facing = w->facing;
        anim = 7043;
    }
    if (f & 0x80000) {
        off.z = 80.0f;
        anim = 7089;
        w->slide_frames = 10;
    }
    if (f & 0x200000) {
        // ? attrs (+0x2C4) is used as a pointer: bit 0x04 of the word at +0x30
        if ((mem_u32(w->attrs + 0x30) & 4) && (f & 4))
            anim = (mem_u32(other->attrs + 0x30) & 4) ? 7076 : 7074;
        else
            anim = (mem_u32(other->attrs + 0x30) & 4) ? 7072 : 7070;
    }
    if (f & 0x400) {
        w->step_vec.x = 0.0f;
        w->step_vec.z = 0.0f;
    } else {
        // p.y is never written (stack leftover); func_800F9538 reads x / z only
        Vec3 p = {0.0f, 0.0f, 0.0f};
        if (f & 0x200) {
            Vec3 base = {0.0f, 0.0f, 0.0f};  // apron_line_pos writes x / z only
            apron_line_pos(other, &base);
            point_at_offset(&base, &off, angle_add(w->lockup_facing, 2048), &p);
        } else {
            point_at_offset(&other->point_120, &off, angle_add(w->lockup_facing, 2048), &p);
        }
        func_800F9538(w, &p, w->slide_frames);  // step_vec toward p over the slide frames
        wrestler_move_pos_to_pelvis(w);
    }
    w->turn_step = func_8013F67C(w->lockup_facing, w->facing) / w->slide_frames;
    wrestler_set_anim(w, anim, 2);
    w->count_timer = 0;
}

// N64 0x8013B4F4: the defender's lock-up pose from the attacker's flags78: 6990 / 7007 (the lock-up,
// front / rear), 7012 / 7019 (slumped in the corner), 7023 (across the ropes, placed on the apron
// line), 7044 (from the apron: slides to 82.5 from the attacker), 7090 (flags78 0x80000, 10 frames),
// the attacker's animation + 1 for the clash; faces the attacker (or along it from behind); the
// position snaps to the body for 0x80C80; the turn per frame; starts the animation (mode 2).
// No Mercy: grapple_defender_anim (0x80128014). New: flags78 0x80000 (7090, slide frames 10); the
// apron slide is func_800F9538 toward the point without setting p.y (No Mercy slide_vector with p.y
// = point_120.y); the snap is wrestler_move_pos_to_pelvis and also for 0x80000 (No Mercy copies
// point_120 x / z into pos for 0xC80).
void grapple_defender_anim(Wrestler *w, Wrestler *att) {
    w->slide_frames = 6;
    // ? s3 is not set when flags78 has none of the bits below: the original passes the caller's s3.
    s32 anim = 0;
    u32 f = att->flags78;
    if (f & 0x800) {
        if (f & 0x80) {
            anim = 7007;
            w->lockup_facing = att->lockup_facing;
        } else {
            anim = 6990;
            w->lockup_facing = angle_add(att->lockup_facing, 2048);
        }
    }
    if (f & 0x100) {
        if (f & 0x80) {
            anim = 7019;
            w->lockup_facing = att->lockup_facing;
        } else {
            anim = 7012;
            w->lockup_facing = angle_add(att->lockup_facing, 2048);
        }
    }
    if (f & 0x200) {
        anim = 7023;
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        apron_line_pos(w, &w->pos);
    }
    if (f & 0x400) {
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        // off.y is never written (stack leftover); point_at_offset reads x / z only
        Vec3 off = {0.0f, 0.0f, 82.5f};
        anim = 7044;
        Vec3 p = {0.0f, 0.0f, 0.0f};  // p.y is never written; func_800F9538 reads x / z only
        point_at_offset(&att->pos, &off, angle_add(w->lockup_facing, 2048), &p);
        func_800F9538(w, &p, w->slide_frames);
    }
    if (f & 0x80000) {
        anim = 7090;
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        w->slide_frames = 10;
    }
    if (f & 0x80C80)
        wrestler_move_pos_to_pelvis(w);
    if (f & 0x200000)
        anim = att->anim_id + 1;
    w->turn_step = func_8013F67C(w->lockup_facing, w->facing) / w->slide_frames;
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
    if (w->flags78 & 0x800)
        keep_in_bounds_pair(w, ctx->rec_a, nullptr, 16.0f, 0xFFFFE);
    w->count_timer = (u16)(w->count_timer + 1);
    return 0;
}

// N64 0x8013B7F0: moving while locked up (state 0x54 step 2). The d-pad held 7 frames (aux_timer)
// switches walking on (state_counter 0x02). In a lock-up (flags78 0x800): a direction within about
// 20 degrees of the facing (or past 160 from it) walks both 2 units along the facing (forward or
// back); another direction turns both 45 units a frame and the pair angle with them; the attacker is
// placed at the pair distance from the opponent first. Across the ropes / from the apron (0x600):
// the buttons toward / away from the ring move both 2 units across, except on side 0 when the byte
// at 0x800B5D14 is 4. Both kept in bounds at scale 4; in the lock-up dpad_held keeps the result.
// No Mercy: grapple_walk (0x8012835C). The pair record is the distance at +4 and the angle at +0xC
// (No Mercy an offset vector at +0 / +4 / +8 and the angle at +0x10); the attacker's place is
// written straight into pos x / z by point_at_offset (No Mercy translates by the difference); the
// rope moves are skipped when the byte at 0x800B5D14 is 4 and the side is 0 (No Mercy has no such
// check).
void grapple_walk(WrestlerCtx *ctx, u32 pair) {
    Wrestler *w = ctx->self;
    if (!(w->state_counter & 2)) {
        if (ctx->buttons & 0xF00) {
            w->aux_timer = (u16)(w->aux_timer + 1);
            if (!((s16)w->aux_timer < 7))
                w->state_counter |= 2;
        } else {
            w->aux_timer = 0;
        }
        if (!(w->state_counter & 2))
            return;
    }
    u32 f = w->flags78;
    if (f & 0x800) {
        f32 along;
        s32 dir = dpad_dir8(ctx->buttons);
        if (dir == 0) {
            along = 0.0f;
        } else {
            // the angle of each d-pad direction (No Mercy's A_DPAD_ANGLES)
            s32 d = func_8013F67C(ctx->self->facing, mem_s32(0x80153C6C + 4 * (u32)dir));
            if (abs_i(d) < 228 || !(abs_i(d) < 1821)) {
                along = abs_i(d) < 1024 ? 2.0f : -2.0f;
            } else {
                s32 s = d >= 0 ? 45 : -45;
                ctx->self->facing = angle_add(ctx->self->facing, s);
                ctx->rec_a->facing = angle_add(ctx->rec_a->facing, s);
                along = 0.0f;
                mem_w32(pair + 12, (u32)angle_add(mem_s32(pair + 12), s));
            }
        }
        // off.y is never written (stack leftover); point_at_offset reads x / z only
        Vec3 off = {0.0f, 0.0f, mem_f32(pair + 4)};
        point_at_offset(&ctx->rec_a->pos, &off, mem_s32(pair + 12), &ctx->self->pos);
        Vec3 d;
        vec_from_angle(ctx->self->facing, along, &d);
        wrestler_translate(ctx->self, &d);
        wrestler_translate(ctx->rec_a, &d);
        ctx->self->dpad_held = keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
        return;
    }
    if (!(f & 0x600))
        return;
    s32 zone = (f & 0x200) ? ctx->rec_a->ring_zone : w->ring_zone;
    // ? the byte at 0x800B5D14 (unknown: a match / ring setting); 4 with side 0 stops the move
    if (mem_u8(0x800B5D14) == 4 && zone == 0)
        return;
    Vec3 d = {0.0f, 0.0f, 0.0f};  // d.y is never written (stack leftover); wrestler_translate reads x / z only
    // the buttons toward / away from the ring by side (No Mercy's A_ROPE_IN / A_ROPE_OUT)
    if (mem_u16(0x80153BA0 + (u32)(2 * zone)) & ctx->buttons) {
        switch (zone) {
        case 0: d.x = 2.0f; break;
        case 1: d.z = -2.0f; break;
        case 2: d.x = -2.0f; break;
        case 3: d.z = 2.0f; break;
        default: break;
        }
    }
    if (mem_u16(0x80153BA8 + (u32)(2 * zone)) & ctx->buttons) {
        switch (zone) {
        case 0: d.x = -2.0f; break;
        case 1: d.z = 2.0f; break;
        case 2: d.x = 2.0f; break;
        case 3: d.z = -2.0f; break;
        default: break;
        }
    }
    wrestler_translate(ctx->self, &d);
    wrestler_translate(ctx->rec_a, &d);
    if (ctx->self->flags78 & 0x200)
        keep_in_bounds_pair(ctx->rec_a, ctx->self, nullptr, 4.0f, 0xFFFFE);
    else
        keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 4.0f, 0xFFFFE);
}

// N64 0x8013BBFC: the defender's slide: past the slide frames it faces lockup_facing (1); else it
// moves by step_vec only from the apron (the attacker's flags78 0x400) and turns by turn_step.
// No Mercy: lockup_slide_in_defender (0x801282BC). No difference found.
s32 lockup_slide_in_defender(Wrestler *w, const Wrestler *att) {
    if (w->slide_frames < (s16)w->count_timer) {
        w->facing = w->lockup_facing;
        return 1;
    }
    if (att->flags78 & 0x400)
        wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    return 0;
}

// N64 0x8013BC68: the lock-up's clock: func_800FB8A8 (No Mercy's match_can_interrupt) or R pressed
// (pressed 0x10) ends it at once; count_timer counts down and below 0 the lock-up breaks: the
// break animation by the kind (lock-up 6991 front / 7008 rear, corner 7013 / 7020, ropes 7024,
// apron 7045; mode 1) and 2. Else the stick (in_byte) with flags78 bit 0x01 or 0x02 sets flags78
// 0x400000 and returns 1; else 1 when any of pressed 0xC02D.
// No Mercy: grapple_timer (0x80128770). The R test is pressed & 0x10 (No Mercy (in_0c & 0xC030) ==
// 0x10, R without A / B / L); the stick test takes flags78 & 0x03 (No Mercy & 0x01).
s32 grapple_timer(WrestlerCtx *ctx) {
    if (func_800FB8A8())
        ctx->self->count_timer = 0;
    if (ctx->pressed & 0x10)
        ctx->self->count_timer = 0;
    Wrestler *w = ctx->self;
    w->count_timer = (u16)(w->count_timer - 1);
    if ((s16)w->count_timer < 0) {
        // ? s1 is not set when flags78 has none of the bits below: the original passes the caller's s1.
        s32 anim = 0;
        u32 f = w->flags78;
        if (f & 0x800)
            anim = (f & 0x80) ? 7008 : 6991;
        if (f & 0x100)
            anim = (f & 0x80) ? 7020 : 7013;
        if (f & 0x200)
            anim = 7024;
        if (f & 0x400)
            anim = 7045;
        wrestler_set_anim(w, anim, 1);
        return 2;
    }
    if (ctx->in_byte != 0 && (ctx->self->flags78 & 3)) {
        ctx->self->flags78 |= 0x400000;
        return 1;
    }
    return (ctx->pressed & 0xC02D) != 0;
}

// N64 0x8013BD88: the attacker's choice in the lock-up, from the latched buttons (ctx +0x26, No
// Mercy's in_0c) and the d-pad. Returns 0 with a move started, 1 with both states set here, 2 for
// nothing, 3 for a reversal (the defender's roll), 4 for L (switch sides). In order:
// - from behind with the trait attrs+0x30 0x04: move 73 at once, whatever is pressed;
// - from behind without it: C-up (0x08) the pair 0x8A / 0x8B (carry), L (0x20) the pair 0x88 / 0x89
//   (rear lift);
// - across the ropes (0x600): finisher-ready (0x400000) apron special 147 (defender on the apron,
//   0x200) / 151 when move_allowed; A / B 145 / 146 (defender on the apron) or 149 / 150 by strong
//   (0x04), a move with record flags 0x1800 from the apron (flags5c 0x10) going to the pair 0x62 /
//   0x63; C-down the pairs 0x11 / 0x12 or 0x13 / 0x14;
// - an opponent slumped in the corner (0x100): finisher-ready 128 / 138 (rear) when move_allowed;
//   A+B in a strong grapple with flags78 & 3 at an opponent without flags_e9 0x01: 129 / 139 on the
//   opponent's slot (ctx slot_a); L the pair 0x41 / 0x42 (corner hang flip); A / B the table
//   0x80153BE0 [rear][strong][B];
// - C-down, not across the ropes or from behind: the whip pair 0x0B / 0x0C;
// - flags78 0x10000000 forces strong (0x04);
// - the normal lock-up (0x800): finisher-ready, with flags78 0x02 71 / 82 then 70 / 81, each when
//   move_allowed; A+B strong with flags78 & 3: 72 / 83 on slot_a; B from the front: the pair 0x5A /
//   0x5B (the grapple strike exchange) with the trait attrs+0x30 0x02 in a strong grapple, or with
//   flags78 0x10000000; L from the front returns 4; A / B the tables 0x80153BD0 (rear [strong][B][any
//   d-pad]) / 0x80153BB0 (front [strong][B][dir]), a defender with attrs+0x30 0x1000 turning a move
//   without record flag 0x2000 into 159 / 161.
// No Mercy: lockup_input (0x8012888C). Restructured: the rear carry / lift pairs (No Mercy's C-up /
// C-down at the end) come first and by C-up / L; the trait attrs+0x30 0x04 rear move 73 is new; the
// running (0x240 / 0x140) paths, the lockup_place_move calls (whip / drag / C-up place), the cage
// C-right whip and every tag double-team finisher (A+B+L+R on the partner) are not here; the
// corner finisher goes through move_allowed with the opponent; corner L has no rear check and is
// the pair 0x41 / 0x42; the standing finisher goes through move_allowed and has a 71 / 82 variant;
// the A+B slot_a moves are 129 / 139 and 72 / 83 (No Mercy 128 / 138 and 70 / 81), with flags78 & 3
// (No Mercy & 1); the B strike exchange and the 0x10000000 strong bit are new; L returns 4 without
// the state_counter 0x08 test; record flags are at move +0x1C (No Mercy +0x20), traits at attrs
// +0x30 (No Mercy +0x34).
s32 lockup_input(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    const u16 &in = *(const u16 *)((const u8 *)ctx + 0x26);  // ctx +0x26: No Mercy's in_0c (latched presses)
    if (mem_u32(w->attrs + 0x30) & 4) {
        if (w->flags78 & 0x80) {  // from behind
            wrestler_start_move(w, ctx->slot, 73);
            return grapple_reversal_start(w, o) ? 3 : 0;
        }
    } else if (w->flags78 & 0x80) {
        if (in & 8) {  // C-up
            func_800F9090(w, 138, o, 139);  // 0x8A carry / 0x8B carried
            return 1;
        }
        if (in & 0x20) {  // L
            func_800F9090(w, 136, o, 137);  // 0x88 rear lift / 0x89
            return 1;
        }
    }
    u32 f = w->flags78;
    if (f & 0x600) {  // across the ropes, one of them on the apron
        if (f & 0x400000) {  // finisher mode ready
            s32 special = (f & 0x200) ? 147 : 151;
            if (func_800FB940(w, nullptr, special)) {  // move_allowed
                wrestler_start_move(w, ctx->slot, special);
                return 0;
            }
        }
        if (in & 0xC000) {  // A / B
            u32 g = w->flags78;
            s32 move;
            if (g & 0x200)
                move = (g & 4) ? 146 : 145;
            else
                move = (g & 4) ? 150 : 149;
            wrestler_start_move(w, ctx->slot, move);
            if (grapple_reversal_start(w, o))
                return 3;
            if (!(mem_u32(w->move + 0x1C) & 0x1800))
                return 0;
            if (!(w->flags5c & 0x10))  // not on the apron
                return 0;
            func_800F9090(w, 98, o, 99);  // 0x62 move walk attacker / 0x63 its defender
            return 1;
        }
        if (in & 4) {  // C-down
            if (w->flags78 & 0x200)
                func_800F9090(w, 17, o, 18);  // 0x11 / 0x12 (No Mercy's RopesLockupPushFromRing pair)
            else
                func_800F9090(w, 19, o, 20);  // 0x13 / 0x14 (No Mercy's RopesLockupPushFromApron pair)
            return 1;
        }
    }
    f = w->flags78;
    if (f & 0x100) {  // the opponent slumped in the corner
        if (f & 0x400000) {
            s32 fin = (f & 0x80) ? 138 : 128;
            if (func_800FB940(w, o, fin)) {  // move_allowed
                wrestler_start_move(w, ctx->slot, fin);
                return 0;
            }
        }
        u32 g = w->flags78;
        if ((g & 4) && (g & 3) && (in & 0xC000) == 0xC000 && !(o->flags_e9 & 1)) {
            wrestler_start_move(w, ctx->slot_a, (g & 0x80) ? 139 : 129);
            return 0;
        }
        if (in & 0x20) {  // L
            func_800F9090(w, 65, o, 66);  // 0x41 corner hang flip / 0x42
            return 1;
        }
        if (in & 0xC000) {
            u32 is_b = (in & 0x8000) ? 0 : 1;
            u32 h = w->flags78;
            s32 move = mem_s16(0x80153BE0 + ((h >> 4) & 8) + (h & 4) + 2 * is_b);  // corner moves [rear][strong][B]
            wrestler_start_move(w, ctx->slot, move);
            return grapple_reversal_start(w, o) ? 3 : 0;
        }
    }
    if (in & 4) {  // C-down: the whip, not across the ropes or from behind
        u32 h = w->flags78;
        if (!(h & 0x600) && !(h & 0x80)) {
            func_800F9090(w, 11, o, 12);  // 0x0B whip attacker / 0x0C whip runner
            return 1;
        }
    }
    // ? flags78 0x10000000 (No Mercy: the cage whip bit) makes the grapple strong here.
    if (w->flags78 & 0x10000000)
        w->flags78 = w->flags78 | 4;
    f = w->flags78;
    if (!(f & 0x800))
        return 2;
    if (f & 0x400000) {
        if (f & 2) {
            s32 fin = (f & 0x80) ? 82 : 71;
            if (func_800FB940(w, o, fin)) {
                wrestler_start_move(w, ctx->slot, fin);
                return 0;
            }
        }
        s32 fin = (w->flags78 & 0x80) ? 81 : 70;
        if (func_800FB940(w, o, fin)) {
            wrestler_start_move(w, ctx->slot, fin);
            return 0;
        }
    }
    f = w->flags78;
    if ((f & 3) && (in & 0xC000) == 0xC000 && (f & 4) && !(o->flags_e9 & 1)) {
        wrestler_start_move(w, ctx->slot_a, (f & 0x80) ? 83 : 72);
        return 0;
    }
    if (in & 0x4000) {  // B
        u32 h = w->flags78;
        if (h & 0x80)
            goto moves;
        if (((mem_u32(w->attrs + 0x30) & 2) && (h & 4)) || (h & 0x10000000)) {
            func_800F9090(w, 90, o, 91);  // 0x5A / 0x5B, the grapple strike exchange
            return 1;
        }
    }
    if (!(w->flags78 & 0x80) && (in & 0x20))
        return 4;  // L from the front: switch sides
moves:
    if (!(in & 0xC000))
        return 2;
    {
        u32 h = w->flags78;
        u32 is_b = (in & 0x8000) ? 0 : 1;
        s32 move;
        if (h & 0x80) {
            u32 any = (ctx->buttons & 0xF00) ? 1 : 0;
            move = mem_s16(0x80153BD0 + ((h << 1) & 8) + 4 * is_b + 2 * any);  // rear [strong][B][any d-pad]
        } else {
            u32 strong = (h & 4) ? 1 : 0;
            u32 dir;
            if (ctx->buttons & 0x800)
                dir = 2;
            else if (ctx->buttons & 0x400)
                dir = 3;
            else
                dir = (ctx->buttons & 0x300) ? 1 : 0;
            move = mem_s16(0x80153BB0 + 16 * strong + 8 * is_b + 2 * dir);  // front [strong][B][dir]
        }
        wrestler_start_move(w, ctx->slot, move);
    }
    if ((mem_u32(o->attrs + 0x30) & 0x1000) && !(mem_u32(w->move + 0x1C) & 0x2000))
        wrestler_start_move(w, ctx->slot, (w->flags78 & 0x80) ? 161 : 159);
    return grapple_reversal_start(w, o) ? 3 : 0;
}

// N64 0x8013C360: the defender's reversal of the move just started (its flags_f0 0x04 from
// grapple_defender_input, the move reversible: record flag 0x01): in the standing lock-up from
// behind 162 (trait attrs+0x30 0x1000), 85 (strong; the defender's flags78 = 4) or 84; across the
// ropes 148 / 152; the front lock-up and an opponent slumped in the corner instead give the defender
// the move's own reversal (move_anim_offset, flags_f0 0x02) and no reversal. Returns 1 for a reversal.
// No Mercy: grapple_reversal_start (0x80128F5C). stats_count is called (def, 1), without the
// attacker; record flags at move +0x1C (No Mercy +0x20), traits at attrs +0x30 (No Mercy +0x34).
s32 grapple_reversal_start(Wrestler *att, Wrestler *def) {
    if (!(def->flags_f0 & 4))
        return 0;
    if (!(mem_u32(att->move + 0x1C) & 1))
        return 0;
    u32 f = att->flags78;
    // ? with none of 0x800 / 0x100 / 0x200 / 0x400 the original passes a2 as its caller left it (a
    // value wrestler_start_move left in lockup_input); written 0 as in the No Mercy port.
    s32 move = 0;
    if (f & 0x800) {
        if (!(f & 0x80)) {
            def->flags_f0 |= 2;
            wrestler_start_move(def, att->slot, move_anim_offset(att, def, 0));
            return 0;
        }
        if (mem_u32(def->attrs + 0x30) & 0x1000) {
            move = 162;
        } else if (f & 4) {
            def->flags78 = 4;
            move = 85;
        } else {
            move = 84;
        }
    } else if (f & 0x100) {
        def->flags_f0 |= 2;
        wrestler_start_move(def, att->slot, move_anim_offset(att, def, 0));
        return 0;
    } else {
        if (f & 0x200)
            move = 148;
        if (f & 0x400)
            move = 152;
    }
    wrestler_start_move(def, def->slot, move);
    stats_count(def, 1);
    return 1;
}

// N64 0x8013C46C: the held wrestler's one reversal try per lock-up (flags_f0 0x08 marks it used),
// not against an attacker with flags_ee 0x04 / 0x08 (finisher mode) unless it has one of them
// itself. Any of A / B / L / R pressed (always for the trait attrs+0x30 0x1000) rolls chance_roll
// kind 1; success sets flags_f0 0x04 (for a wrestler with flags_e9 0x01 only with the trait).
// No Mercy: grapple_defender_input (0x8012906C). The finisher-mode test is flags_ee & 0x0C (No Mercy
// & 0x04); traits at attrs +0x30 (No Mercy +0x34).
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed) {
    if (!(d->flags_ee & 0xC) && (att->flags_ee & 0xC))
        return;
    if (d->flags_f0 & 8)
        return;
    if (mem_u32(d->attrs + 0x30) & 0x1000)
        pressed = 0xC030;
    if (!(pressed & 0xC030))
        return;
    if (chance_roll(d, att, 1)) {
        if (!(d->flags_e9 & 1) || (mem_u32(d->attrs + 0x30) & 0x1000))
            d->flags_f0 |= 4;
    }
    d->flags_f0 |= 8;
}

// N64 0x8013CA9C: state 0x62, a move's follow-up with a walk, attacker: turns to the walk's way
// while the animation runs with the other held in front (the hold record 0x8015DC70 + 16 * slot:
// offset x / y / z, +0x0C the angle); a reversal at the player's frame anim_player[16] goes to 0x59.
// Then walking (the next move by the table 0x800A1BA0), until the corner or a wall sets state_flags
// 0x01, then the end animation.
// No Mercy: state_59_move_walk_attacker (0x80129128). The hold record is 16 bytes per slot (No Mercy
// 24) with the angle at +0x0C (No Mercy +0x10), and step 0 clears only its x (No Mercy x and y); the
// held one is placed with y 0 (No Mercy: its own y); the end of the walk-in calls func_801256C4(w, w,
// o) once (No Mercy hit_move_copy and apply_damage); the corner angle is func_80142F20(w, dir) (No
// Mercy angle_to from point_120 to the corner table), and the corner reached is func_8013E200(w,
// none, 1) (No Mercy nearest_corner(&point_120, 1)); the step-2 distance and angle come from
// func_8013F880's out words 1 and 3 (No Mercy segment_distance); the record flags are re-read after
// move_walk_step in step 3.
void state_62_move_walk_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 hold = 0x8015DC70 + 16u * (u32)ctx->slot;  // the held one's offset and the walk angle, per slot
    auto place_other = [&](s32 angle) {
        Vec3 off = {mem_f32(hold), mem_f32(hold + 4), mem_f32(hold + 8)};
        Vec3 at, d;
        point_at_offset(&w->pos, &off, angle, &at);
        at.y = 0.0f;
        vec_sub(&o->pos, &at, &d);
        wrestler_translate(o, &d);
    };
    w->flags5c |= 1;
    w->flags8a |= 0x2000;
    switch ((u32)(s32)w->state_step) {
    case 0:
        wrestler_set_anim(w, anim_style(w, 0), 2);
        mem_w32(hold, 0);
        mem_wf32(hold + 8, func_8013F880(&w->pos, &o->pos, nullptr));  // the distance
        mem_w32(hold + 0xC, (u32)move_walk_target(w, o));
        // ? the original traps (break) on a zero anim_frames_left.
        w->turn_step = func_8013F67C(mem_s32(hold + 0xC), w->facing) / w->anim_frames_left;  // angle_diff
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!(w->state_flags & 0x40)) {
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
            w->facing = angle_add(w->facing, w->turn_step);
            o->facing = angle_add(w->facing, 2048);
            place_other(w->facing);
        }
        if (w->anim_frame == w->anim_player[16] && (o->flags_f0 & 2)) {
            wrestler_set_anim(w, anim_style(o, 1), 1);
            wrestler_set_state(w, 89);  // 0x59 move defender
            w->state_flags |= 8;
            w->pair_other = ctx->slot_a;
            return;
        }
        if (w->anim_frames_left > 0)
            return;
        func_801256C4(w, w, o);
        {
            s32 slot = (s8)w->move_slot;
            wrestler_start_move(w, slot, mem_u8(0x800A1BA0 + 548 * slot + w->move_num) + 292);
        }
        wrestler_set_anim(w, anim_style(w, 0), 3);
        w->state_step++;
        return;
    case 2: {
        Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
        func_8013F880(&w->pos, &o->pos, &rel);
        mem_wf32(hold + 8, rel.y);
        mem_w32(hold, 0);
        mem_w32(hold + 4, 0);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        mem_w32(hold + 0xC, (u32)func_8013F67C(angle, w->facing));  // angle_diff
        move_walk_step(w, o);
        w->state_step++;
        return;
    }
    case 3:
        if (w->anim_frames_left <= 0)
            func_80140CF8(w, anim_style(w, 0), 0);  // No Mercy: wrestler_restart_anim
        if ((mem_u32(w->move + 0x1C) & 0x1000) && !(w->state_flags & 0x40)) {
            s32 a = func_80142F20(w, w->dir);  // the angle from point_120 to the corner by dir
            if (mem_u32(w->move + 0x1C) & 0x20000)
                a = angle_add(a, 2048);
            wrestler_turn_toward(w, a, 22, 0);
            o->facing = angle_add(w->facing, 2048);
            place_other(angle_add(w->facing, mem_s32(hold + 0xC)));
        }
        move_walk_step(w, o);
        {
            u32 flags = mem_u32(w->move + 0x1C);
            if (flags & 0x1000) {
                if (!(flags & 0x40000)) {
                    s32 k = func_8013E200(w, nullptr, 1);  // the corner reached (No Mercy nearest_corner)
                    if (k != -1 && k == w->dir)
                        w->state_flags |= 1;
                }
                if (!(w->state_flags & 0x40))
                    keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
            } else {
                u16 hit = keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
                if (hit && (mem_u16(0x80153C50 + 2 * w->dir) & hit))  // the wall bits by side
                    w->state_flags |= 1;
            }
        }
        if (w->state_flags & 1) {
            w->state_flags |= 2;
            wrestler_set_anim(w, anim_style(w, 2), 3);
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

// N64 0x8013D09C: state 0x63, the held one of state 0x62: the attacker's animations; state_flags
// 0x08 from the attacker hands over as a move of its own (0x58); the end by 0x02.
// No Mercy: state_5A_move_follow_up_defender (0x801297E0). The corner test reads the joint
// point at +0xB8 + 16 * the record's byte +0x10 (No Mercy +0x114 + 12 *) and calls func_8013E200(w,
// point, 1) (No Mercy nearest_corner(point, 1)); the step-2 keep_in_bounds_pair joint mask is the
// step number held in s1 (2 there, as No Mercy's constant); record flags at move +0x1C (No Mercy
// +0x20).
void state_63_move_follow_up_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->flags5c |= 1;
    w->flags8a |= 0x2000;
    s32 step = w->state_step;
    switch (step) {
    case 0:
        wrestler_set_anim(w, anim_style(o, 1), 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!(o->state_flags & 0x40))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (o->state_flags & 8) {
            wrestler_unpair(o);
            w->flags88 |= 4;
            w->pair_slot = ctx->slot_a;
            wrestler_set_anim(w, anim_style(w, 0), 1);
            wrestler_set_state(w, 88);  // 0x58 move attacker
            return;
        }
        if (w->anim_frames_left <= 0) {
            func_80140CF8(w, anim_style(o, 1), 3);  // No Mercy: wrestler_restart_anim
            w->state_step++;
        }
        return;
    case 2: {
        if (w->anim_frames_left <= 0)
            func_80140CF8(w, anim_style(o, 1), 0);
        u32 flags = mem_u32(o->move + 0x1C);
        if (flags & 0x1000) {
            if (flags & 0x40000) {
                // ? a 16-byte-stride joint array from +0xB8 (index 1 is point_120)
                const Vec3 *p = (const Vec3 *)((const u8 *)w + 0xB8 + 16 * mem_s8(o->move + 0x10));
                s32 k = func_8013E200(w, p, 1);
                if (k != -1 && k == w->dir)
                    o->state_flags |= 1;
            }
            if (!(o->state_flags & 0x40))
                keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        } else {
            u16 hit = keep_in_bounds_pair(w, o, nullptr, 1.0f, (u32)step);  // step is 2 here
            if (hit && (mem_u32(o->move + 0x1C) & 0x40000) && (mem_u16(0x80153C50 + 2 * o->dir) & hit))
                o->state_flags |= 1;
        }
        if (o->state_flags & 2) {
            wrestler_set_anim(w, anim_style(o, 3), 3);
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

// N64 0x8013D3C4: where a carrying walk heads, and its angle. Moves with record flag 0x1000 walk to
// a corner: during anim 12480 the one by ring_zone - 1 (state_flags 0x40); else the one ahead,
// turned by 0x20000, past corners another wrestler blocks (slumped there in state 0x18, or in the
// ring (flags5c 0x08) whipped (state 0x0C) with flags86 0x08, or with flags5c 0x800 and flags86 0x20
// and 0x08). Others to the side ahead (side_point), the angle from the table 0x80153C10.
// No Mercy: move_walk_target (0x80129B10). The corner angle is func_80142F20(a, dir) (No Mercy
// angle_to from point_120 to the corner table); side_point gets a buffer (No Mercy none); the
// in-ring test is flags5c 0x08 (No Mercy location 0x01) and the third blocker test flags5c 0x800
// (No Mercy flags80 0x20); tables 0x80153C10 / 0x80153C30 (No Mercy 0x8014D1D8 / 0x8014D1F8); anim
// 12480 (No Mercy 16847); record flags at move +0x1C (No Mercy +0x20).
s32 move_walk_target(Wrestler *a, Wrestler *b) {
    if (!(mem_u32(a->move + 0x1C) & 0x1000)) {
        Vec3 out;
        s32 s = side_point(&a->pos, a->facing, &out);
        if (mem_u32(a->move + 0x1C) & 0x20000)
            a->dir = (s16)((s + 2) & 3);
        else
            a->dir = (s16)s;
        return mem_s32(0x80153C10 + 4 * s);
    }
    u32 blocked = 0;
    if (a->anim_id == 12480) {
        a->state_flags |= 0x40;
        s16 d = (s16)((a->ring_zone - 1) & 3);
        a->dir = d;
        b->dir = d;
        return func_80142F20(a, a->dir);
    }
    for (s32 i = 0; i < 4; i++) {
        Wrestler *x = &g_wrestlers[i];
        if (i == a->slot || i == b->slot || wf<s16>(x, 0x18) == -1)  // +0x18: No Mercy's roster_id (-1 empty)
            continue;
        s16 st = x->state;
        if (st == 24)  // 0x18 slumped in the corner
            blocked |= 1u << x->dir;
        if (!(x->flags5c & 8))  // in the ring
            continue;
        if (st == 12 && (x->flags86 & 8))  // 0x0C whipped
            blocked |= 1u << x->dir;
        if (!(x->flags5c & 0x800))
            continue;
        if ((x->flags86 & 0x20) && (x->flags86 & 8))
            blocked |= 1u << x->dir;
    }
    // ? d is not set before the loop in the original (s2 as the caller left it) when every angle
    // differs by more than 2048; written 0 as in the No Mercy port.
    s32 best = 2048, d = 0;
    for (s32 i = 0; i < 4; i++) {
        s32 da = abs_i(func_8013F67C(mem_s32(0x80153C30 + 4 * i), a->facing));  // angle_diff to each corner's way
        if (!(best < da)) {
            best = da;
            d = i;
        }
    }
    if (mem_u32(a->move + 0x1C) & 0x20000)
        d = (d + 2) & 3;
    u32 bl = blocked & 0xFF;
    if ((bl >> d) & 1) {
        d = (d + 1) & 3;
        if ((bl >> d) & 1) {
            d = (d - 2) & 3;
            if ((bl >> d) & 1)
                d = (d - 1) & 3;
        }
    }
    a->dir = (s16)d;
    b->dir = (s16)d;
    s32 r = func_80142F20(a, d);
    if (mem_u32(a->move + 0x1C) & 0x20000)
        r = angle_add(r, 2048);
    return r;
}

// N64 0x8013D6B4: one step of the carrying walk, both moved: toward the corner by dir
// (func_80142F20) or along the side (the table 0x80153C10), at walk_speed class 2 with record flag
// 0x10000, else 0.
// No Mercy: move_walk_step (0x80129E30). walk_speed gets the step buffer as its second argument
// and class 2 / 0 (No Mercy (a, 8 / 2)); the corner angle is func_80142F20(a, dir) (No Mercy
// angle_to to the corner table); table 0x80153C10 (No Mercy 0x8014D1D8); record flags at move +0x1C.
void move_walk_step(Wrestler *a, Wrestler *b) {
    Vec3 d;
    // ? the class is the record's halfword +0x1C bit 0 (the word's 0x10000) times 2.
    f32 speed = walk_speed(a, &d, (mem_u16(a->move + 0x1C) & 1) << 1);
    s32 angle;
    if (mem_u32(a->move + 0x1C) & 0x1000)
        angle = func_80142F20(a, a->dir);
    else
        angle = mem_s32(0x80153C10 + 4 * a->dir);
    vec_from_angle(angle, speed, &d);
    wrestler_translate(a, &d);
    wrestler_translate(b, &d);
}

// N64 0x8013DBE8: a double-team attacker's place beside the victim (dive_target, around its
// point_120 along its facing) by the move's kind and side (flags78 0x1000 / 0x2000 / 0x4000, 0x8000
// side, 0x80 rear), and the 10-frame slide (func_800F9538: step_vec from point_120) and turn there;
// pos is first moved onto point_120.
// No Mercy: double_team_place (0x8012A114). dive_target is not cleared first (with no kind bit it
// keeps its old value); kind 0x1000 is always z 80 (No Mercy 100 with flags78 0x08); the slide is
// func_800F9538(w, &at, 10) from point_120 with at.y not set (No Mercy slide_vector with at.y =
// point_120.y); pos is moved to point_120 by vec_sub + wrestler_translate (No Mercy
// wrestler_move_pos_to_pelvis).
void double_team_place(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    // ? with no kind bit set the original uses a1 as the caller left it; written 0.
    s32 a = 0;
    if (w->flags78 & 0x1000) {
        w->dive_target.z = 80.0f;
        if (w->flags78 & 0x8000) {
            a = 1707;
            w->dive_target.x = -50.0f;
        } else {
            a = 2389;
            w->dive_target.x = 50.0f;
        }
    }
    if (w->flags78 & 0x2000) {
        w->dive_target.z = -80.0f;
        if (w->flags78 & 0x8000) {
            a = -341;
            w->dive_target.x = 50.0f;
        } else {
            a = 341;
            w->dive_target.x = -50.0f;
        }
    }
    if (w->flags78 & 0x4000) {
        w->dive_target.x = 0.0f;
        if (w->flags78 & 0x80) {
            w->dive_target.z = -80.0f;
            a = 0;
        } else {
            w->dive_target.z = 80.0f;
            a = 2048;
        }
    }
    w->saved_facing = angle_add(o->facing, a);
    Vec3 at;  // y is never set; nothing below reads it
    point_at_offset(&o->point_120, &w->dive_target, o->facing, &at);
    func_800F9538(w, &at, 10);
    vec_sub(&w->pos, &w->point_120, &at);
    wrestler_translate(w, &at);
    w->turn_step = func_8013F67C(w->saved_facing, w->facing) / 10;  // angle_diff
    w->aux_timer = 0;
}

// N64 0x8013DDAC: one frame of that slide, kept in bounds (scale 4, the victim's dive_target, joints
// 0xFFFFE); after 10 frames faces saved_facing and pos x / z is put exactly on the place around the
// victim's dive_target. 1 then.
// No Mercy: double_team_slide (0x8012A308). The final place is written by point_at_offset straight
// into pos (x / z only, y kept) where No Mercy translates by the difference with y kept.
s32 double_team_slide(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if ((s16)w->aux_timer < 10) {
        wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        keep_in_bounds_masked(w, w, ctx->rec_d, 4.0f, &ctx->rec_a->dive_target, 0xFFFFE);
        w->aux_timer = (u16)(w->aux_timer + 1);
        return 0;
    }
    w->facing = w->saved_facing;
    Wrestler *o = ctx->rec_a;
    point_at_offset(&o->dive_target, &w->dive_target, o->facing, &w->pos);
    return 1;
}

// N64 0x8013E434: wrestler_move_step(w, scale, 0, slot, 1): a slide that ignores the wrestler in
// `slot` (the one being carried or held).
// No Mercy: wrestler_slide_with (0x8012C044). No difference found (this game's wrestler_move_step
// has no `other` argument).
s32 wrestler_slide_with(Wrestler *w, s32 slot, f32 scale) { return wrestler_move_step(w, scale, 0, slot, 1); }

// N64 0x8013EB40: keep_in_bounds for a pair: w against `other` (and `other2`), scale, joints; no
// animation limit, no points, mask 0, applied.
// No Mercy: keep_in_bounds_pair (0x8012C974). No difference found.
u16 keep_in_bounds_pair(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, nullptr, 0, joints, 1);
}

// N64 0x8013EBB4: keep_in_bounds for a wrestler following its pair: `until` is w's animation player
// (+0x2C8), with the caller's mask and joints, applied.
// No Mercy: pair_follow (0x8012C9B0). No difference found.
u16 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, w->anim_player, nullptr, nullptr, mask, joints, 1);
}

// N64 0x8013EBF4: keep_in_bounds with a point: (w, other, other2, scale, no until, no pts3, pt, mask 0,
// joints, apply 1).
// No Mercy: keep_in_bounds_masked (0x8012C9F4). No difference found.
u16 keep_in_bounds_masked(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, Vec3 *pt, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, pt, 0, joints, 1);
}

// N64 0x80144A10: state 0x9E, a grapple from the floor at an opponent on the apron, attacker. Step 0
// sets the animation and placement (floor_grapple_anim) and goes on into step 1 the same frame; step 1
// slides until floor_grapple_slide says it is done; step 2 hands over to the move (move_event 0x2080).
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
// attacker, the others as the defender). Attacker: at someone on the apron (own flags78 0x20000;
// 0x4000000 the no-move variant 6972 50 out, else move 154 and anim_style 77 out), at someone on a
// raised place (the opponent's flags5c 0x40; own flags78 0x4000000: 8258 from 90 behind, else 8260 /
// 8262 where it stands), else at the ring's edge (344). Defender: on the apron (the opponent's flags78
// 0x20000) no slide, 6973 or anim_style; on a raised place the opponent's animation + 1; else 190 from
// the edge, 8171 / 8173. Then a 6-frame slide, the turn to lockup_facing spread over 6 frames, and
// aux_timer = 0.
// No Mercy: floor_grapple_anim (0x801336D4). The raised-place test is flags5c 0x40 (No Mercy location
// 0x3C0); the attacker's apron offset when 0x4000000 is set is the same, but the raised-place offset is
// -90 (No Mercy 90) turned by the attacker's own facing (No Mercy the opponent's); the raised no-
// 0x4000000 case takes ctx->facing_to_opponent; the ring's edge is 344 (No Mercy 345); the defender's
// raised case turns from the opponent's facing (No Mercy its lockup_facing); the defender's apron case
// zeroes only step_vec.x / .z; target.y is never set (No Mercy copies the attacker's y), harmless since
// the slide and point_at_offset use only x and z; the slide is a 3-argument call (0x800F9538).
void floor_grapple_anim(WrestlerCtx *ctx) {
    // target.y and off.y are never written by the asm (left as stack garbage); nothing reads them
    // (point_at_offset and func_800F9538 use x and z only). Zeroed here for determinism.
    Vec3 target = {0.0f, 0.0f, 0.0f};
    s32 anim;
    Wrestler *w = ctx->self;
    if (w->state == 0x8F || w->state == 0x9E) {  // floor grapple attacker / floor to apron attacker
        u32 f = w->flags78;
        if (f & 0x20000) {  // the opponent is on the apron
            Vec3 off = {0.0f, 0.0f, 0.0f};
            anim = 6972;
            if (f & 0x4000000) {
                off.z = -50.0f;
            } else {
                off.z = -77.0f;
                wrestler_start_move(ctx->self, ctx->self->slot, 154);
                anim = anim_style(ctx->self, 0);
            }
            // the facing for the opponent's ring zone (0x80153C20, No Mercy's 0x8014D1E8 table)
            ctx->self->lockup_facing = mem_s32(0x80153C20 + 4u * (u32)(s32)ctx->rec_a->ring_zone);
            point_at_offset(&ctx->rec_a->point_120, &off, ctx->self->lockup_facing, &target);
        } else if (ctx->rec_a->flags5c & 0x40) {  // the opponent is on a raised place
            Wrestler *o = ctx->rec_a;
            if (f & 0x4000000) {
                Vec3 off = {0.0f, 0.0f, -90.0f};
                point_at_offset(&o->point_120, &off, ctx->self->facing, &target);
                ctx->self->lockup_facing = angle_add(ctx->rec_a->facing, 2048);
                anim = 8258;
                ctx->rec_a->state_counter |= 4;
            } else {
                target.x = w->point_120.x;  // from self (a0 is still ctx->self): no slide
                target.z = ctx->self->point_120.z;
                ctx->self->lockup_facing = ctx->facing_to_opponent;
                anim = 8262;
                if (!(ctx->self->flags78 & 0x80)) {
                    anim = 8260;
                    ctx->rec_a->state_counter |= 2;
                }
            }
        } else {  // to the ring's edge on the attacker's side
            Wrestler *o = ctx->rec_a;
            target.x = o->point_120.x;
            target.z = ctx->rec_a->point_120.z;
            switch (ctx->self->ring_zone) {
            case 0: target.z = 344.0f; break;
            case 1: target.x = 344.0f; break;
            case 2: target.z = -344.0f; break;
            case 3: target.x = -344.0f; break;
            default: break;
            }
            Wrestler *s = ctx->self;
            s->lockup_facing = mem_s32(0x80153C20 + 4u * (u32)(s32)s->ring_zone);
            anim = (ctx->self->flags78 & 0x80) ? 8172 : 8170;
        }
    } else {
        Wrestler *o = ctx->rec_a;
        u32 of = o->flags78;
        if (of & 0x20000) {  // on the apron: no slide, mode 6 / 2
            w->step_vec.x = 0.0f;  // step_vec.y is left as it was
            ctx->self->step_vec.z = 0.0f;
            Wrestler *s = ctx->self;
            s->lockup_facing = mem_s32(0x80153C20 + 4u * (u32)(s32)s->ring_zone);
            if (ctx->rec_a->flags78 & 0x4000000) {
                wrestler_set_anim(ctx->self, 6973, 6);
            } else {
                wrestler_move_pos_to_pelvis(ctx->self);
                s32 a = anim_style(ctx->rec_a, 1);
                wrestler_set_anim(ctx->self, a, 2);
            }
            ctx->self->turn_step = func_8013F67C(ctx->self->lockup_facing, ctx->self->facing) / 6;  // angle_diff
            ctx->self->aux_timer = 0;
            return;
        }
        if (w->flags5c & 0x40) {  // on a raised place
            if (of & 0x4000000) {
                target.x = w->point_120.x;
                target.z = ctx->self->point_120.z;
                Wrestler *s = ctx->self;
                s->lockup_facing = s->facing;
            } else {
                Vec3 off = {0.0f, 0.0f, 125.0f};
                point_at_offset(&ctx->rec_a->point_120, &off, ctx->rec_a->lockup_facing, &target);
                ctx->self->lockup_facing =
                    angle_add(ctx->rec_a->facing, ((u32)ctx->self->state_counter << 10) & 0x800);
            }
            anim = ctx->rec_a->anim_id + 1;
        } else {  // away from the opponent's edge
            target.x = w->point_120.x;
            target.z = ctx->self->point_120.z;
            switch (ctx->rec_a->ring_zone) {
            case 0: target.z = 190.0f; break;
            case 1: target.x = 190.0f; break;
            case 2: target.z = -190.0f; break;
            case 3: target.x = -190.0f; break;
            default: break;
            }
            Wrestler *r = ctx->rec_a;
            if (r->flags78 & 0x80) {
                anim = 8173;
                ctx->self->state_counter |= 1;
                ctx->self->lockup_facing = mem_s32(0x80153C20 + 4u * (u32)(s32)ctx->rec_a->ring_zone);
            } else {
                ctx->self->lockup_facing =
                    angle_add(mem_s32(0x80153C20 + 4u * (u32)(s32)r->ring_zone), 2048);
                anim = 8171;
            }
        }
    }
    func_800F9538(ctx->self, &target, 6);  // slide_vector: step_vec = (target - point_120) / 6, x and z
    wrestler_set_anim(ctx->self, anim, 3);
    ctx->self->turn_step = func_8013F67C(ctx->self->lockup_facing, ctx->self->facing) / 6;  // angle_diff
    ctx->self->aux_timer = 0;
}

// N64 0x80151148: a move that throws an object: when mode is 0, the animation player's byte 12 is set
// and the animation is at its frame byte 13, takes a free object slot (into +0x2FC) and fills the
// 64-byte object record at 0x8016BF10: kind 8 / flags 2 for byte 12 == 1, else kind 7 / flags 4,
// placed 20 ahead of joint +0xF8 along the facing at the two wrestlers' mean joint-+0x108 height,
// angle and flight velocity from the distance to the other's joint +0x108. Returns 1 when it spawned.
// No Mercy: object_spawn_for_move (0x8014291C). Returns 1 / 0 (No Mercy void); the object table is at
// 0x8016BF10 with a 64-byte stride (No Mercy 0x8016AE10, 180) and its fields are at other offsets
// (+0x10 s16 flags, position +0x14..+0x1C, angle +0x2C, velocity +0x30 / +0x34 / +0x38, +0x3C = 0); the
// kinds are 8 / 7 (No Mercy 32 / 31) with flags 2 / 4 (No Mercy 1 / 2); the angle is copied as the
// integer func_8013F880 writes (No Mercy converts segment_distance's float); the per-slot byte
// cleared is at 0x800A4910 stride 92 (No Mercy 0x800A9C70 stride 140).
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
    u32 obj = 0x8016BF10 + 64u * (u32)slot;  // the object records
    wf<s32>(w, 0x2FC) = slot;  // the object w holds (No Mercy's held_obj)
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
    Vec3 *j = &wf<Vec3>(w, 0x108), *k = &wf<Vec3>(other, 0x108);
    mem_wf32(obj + 0x18, (f32)((f64)(j->y + k->y) * 0.5));
    struct { f32 dx; f32 dist; f32 dz; s32 angle; } seg;  // func_8013F880's 16-byte out
    func_8013F880(j, k, &seg);
    mem_w32(obj + 0x2C, (u32)seg.angle);
    mem_wf32(obj + 0x30, (f32)((f64)seg.dist * 0.12121212121212122));
    mem_wf32(obj + 0x34, (f32)(-((f64)seg.dist * 0.01)));
    f32 vy = (f32)((f64)(k->y - j->y) * 0.03333333333333333);
    mem_w32(obj + 0x3C, 0);
    mem_wf32(obj + 0x38, vy);
    mem_w8(0x800A4910 + 92u * (u32)slot, 0);  // per-slot byte (No Mercy's probe count at 0x800A9C70)
    return 1;
}

// N64 0x800F6E48: state 0x64, catching a whipped runner (attacker): the pair's bounds every frame
// (state_bounds), then step 0 the catch (the move after move_num, its style-0 animation, mode 3) and
// step 1 the move's events (0x2480).
// No Mercy: state_5B_counter_runner (0x800E93D8). state_bounds runs first, before the step switch
// (No Mercy after it); no finisher_effects call in step 1.
void state_64_counter_runner(WrestlerCtx *ctx) {
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, ctx->slot, w->move_num + 1);
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 3);
        ctx->self->state_step++;
        break;
    case 1:
        move_event(ctx, 0x2480);
        break;
    default:
        break;
    }
}

// N64 0x800F6F8C: state 0x66, a grapple move that chains into another, attacker: the follow-up check
// (move_follow_up; nothing more when it takes over), the bounds, and on the animation's frame
// anim_player[16] with the defender's flags_f0 0x02 (and not 0x01 yet) the attacker's flags_f0 0x01 and
// the defender's style-1 animation (mode 1); then the move's events (0x2480).
// No Mercy: state_5D_chain_move (0x800E9534). No finisher_effects call.
void state_66_chain_move(WrestlerCtx *ctx) {
    if (move_follow_up(ctx))
        return;
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
    u8 of = ctx->rec_a->flags_f0;
    if (!(of & 1)) {
        Wrestler *w = ctx->self;
        if (w->anim_frame == w->anim_player[16] && (of & 2)) {
            w->flags_f0 |= 1;
            wrestler_set_anim(ctx->self, anim_style(ctx->rec_a, 1), 1);
        }
    }
    move_event(ctx, 0x2480);
}

// N64 0x800F80E8: state 0x8C, the double-team's lead attacker: flags8a 0x2000 every frame; step 0 the
// place (double_team_place), the move 163 / 164 / 165 by flags78 0x1000 / 0x2000 / 0x4000, the own
// style animation by the flags78 side bits (mode 2), statistic 0, then step 1 the same frame; step 1
// the slide (double_team_slide) until it returns nonzero, then step 2; step 2 the bounds against
// rec_a and rec_d and the move's events (0).
// No Mercy: state_83_double_team_a (0x800EA574). No flags78 0x08 path (No Mercy's move_num + 1 on
// move_slot); the move is picked by 0x1000 -> 163, 0x2000 -> 164, 0x4000 -> 165, each overriding the
// last, with none of them set leaving it unset; the side: 0x3000 sets it from 0x8000, then 0x4000 (not
// "else") overrides it from 0x80, with neither left unset (No Mercy: 0x3000 ? 0x8000 : 0x80); step 0
// falls straight into the slide without re-reading the step; no finisher_effects; stats_count takes
// two arguments here (No Mercy passes rec_a too).
void state_8C_double_team_a(WrestlerCtx *ctx) {
    ctx->self->flags8a |= 0x2000;
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        double_team_place(ctx);
        u32 f = ctx->self->flags78;
        // ? the original keeps the move in s1 and sets it only when flags78 has 0x1000, 0x2000 or
        // 0x4000; with none of them s1 is whatever the caller left in it. 0 is assumed here.
        s32 move = 0;
        if (f & 0x1000)
            move = 163;
        if (f & 0x2000)
            move = 164;
        if (f & 0x4000)
            move = 165;
        wrestler_start_move(ctx->self, ctx->slot, move);
        f = ctx->self->flags78;
        // ? the side is kept in s2 and set only with flags78 0x3000 or 0x4000; with neither, s2 is
        // whatever the caller left in it. 0 is assumed here.
        s32 side = 0;
        if (f & 0x3000)
            side = (f & 0x8000) != 0;
        if (f & 0x4000)
            side = (f & 0x80) != 0;
        wrestler_set_anim(ctx->self, anim_style(ctx->self, side), 2);
        stats_count(ctx->self, 0);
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
// wrestler_pair_set_state_move, inlined there): flags5c 0x01 on both, then flags88 0x02 on both.
static void move_chain_pair_flags(Wrestler *a, Wrestler *b) {
    a->flags5c |= 1;
    b->flags5c |= 1;
    a->flags88 |= 2;
    b->flags88 |= 2;
}

// N64 0x800FA8B8: what a grapple move chains into when it ends. An end pose class (anim_player[7])
// of 16 / 17 goes to the ground strikes (0x60 / 0x61, flags88 0x01 on both). Otherwise both flags_f0
// lose 0x07; with end pose 6 and no follow-up (move +4 == 0) both go straight back into the lock-up
// (0x54 / 0x55 at step 2, flags78 0x880 plus the strong bit, 7006 / 7007; 1); record flags 0x1E00
// (move +0x1C) chain into a pin (0x200: 0x4D / 0x4E) or a hold (0x4B / 0x4C); a follow-up move runs:
// 186 / 188 / 190 the strong strike 0x23 at step 1, 192-198 the shoulder block 0x07 at step 1, 180-203
// the strike counter 0x6D / 0x6E with a counter bit, 108-123 the move pair 0x58 / 0x59, the rear moves
// 73-80 (73-76 and 77-80 picked at random) and the rest a carry 0x68 / 0x69 or, against a defender
// who can reverse, the moves 159 / 161 into the chain 0x66 / 0x67 or the reversed carry. 0 for a move
// without a follow-up, else 1.
// No Mercy: move_chain_check (0x800ECEEC). The pose-16 / 17 branch (0x60 / 0x61, before the flags_f0
// clear) is new; the lock-up animations are 7006 / 7007 (No Mercy 11909 / 11910); the record flags are
// at move +0x1C (No Mercy +0x20); the move_link table is 0x800906B0; the pin / hold pair is
// func_800F9138 plus flags88 0x01 on both (No Mercy's wrestler_pair_set_state_now); the counter bits are
// set by a jump table that leaves them unset for 181 / 182 / 185 and the even moves 188-202 (No Mercy
// 0); reversal_check's result is used; the defender's reversal trait is attrs +0x30 (No Mercy +0x34);
// wrestler_set_state / wrestler_set_state_now / wrestler_pair_set_state_move are inlined.
s32 move_chain_check(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if ((u32)(w->anim_player[7] - 16) < 2) {
        // end pose classes 16 / 17: into the ground strikes (0x60 the attacker, 0x61 the one down)
        anim_end_apply(w);
        anim_end_apply(o);
        func_800F9138(w, 96, o, 97);  // 0x60 / 0x61
        w->flags88 |= 1;
        o->flags88 |= 1;
        return 1;
    }
    w->flags_f0 &= 0xF8;
    o->flags_f0 &= 0xF8;
    s16 follow = mem_s16(w->move + 4);
    if (w->anim_player[7] == 6 && follow == 0) {
        anim_end_apply(w);
        anim_end_apply(o);
        wrestler_set_state(w, 84);  // 0x54, the lock-up attacker (inlined in the original)
        w->state_step = 2;
        w->flags78 = (o->flags78 & 4) | 0x880;
        w->count_timer = (w->flags78 & 4) ? 210 : 150;
        wrestler_set_anim(w, 7006, 1);
        o->count_timer = 0;
        o->flags78 = 0;
        wrestler_set_state(o, 85);  // 0x55, the lock-up defender (inlined in the original)
        o->state_step = 2;
        wrestler_set_anim(o, 7007, 1);
        return 1;
    }
    if (mem_u32(w->move + 0x1C) & 0x1E00) {
        // The move ends in a pin (record flag 0x200) or a hold.
        anim_end_height(w);
        anim_end_height(o);
        o->move_link =
            (s16)mem_u16(0x800906B0 + 1096u * (u32)(s32)(s8)w->move_slot + 2u * (u32)(s32)w->move_num);
        if (mem_u32(w->move + 0x1C) & 0x200)
            func_800F9138(w, 77, o, 78);  // 0x4D / 0x4E, the pin from a move
        else
            func_800F9138(w, 75, o, 76);  // 0x4B / 0x4C, the ground hold
        w->flags88 |= 1;
        o->flags88 |= 1;
        stats_count(w, 0);
        return 1;
    }
    if (follow == 0)
        return 0;
    s32 m = follow;
    if (m == 186 || m == 188 || m == 190) {
        w->pair_slot = -1;
        w->flags88 &= 0xFFFB;
        anim_end_apply(w);
        wrestler_set_state_now(w, 35);  // 0x23, the strong strike (inlined in the original)
        w->state_step = 1;
        return 1;
    }
    if (m == 192 || m == 194 || m == 196 || m == 198) {
        w->pair_slot = -1;
        w->flags88 &= 0xFFFB;
        anim_end_apply(w);
        wrestler_set_state_now(w, 7);  // 0x07, the running shoulder block (inlined in the original)
        w->state_step = 1;
        return 1;
    }
    anim_end_apply(w);
    anim_end_apply(o);
    if ((u32)(m - 180) < 24) {
        // A counter: the bit 0x6D / 0x6E read (jump table 0x80154DC0).
        // ? the bits are kept in s3 and set only for the cases below; for 181, 182, 185, 186 and the
        // even moves 188-202 s3 is whatever the caller left in it. 0 is assumed here.
        u32 bits = 0;
        switch (m - 180) {
        case 0: bits = 0; break;      // 180
        case 3: case 4: bits = 1; break;  // 183 / 184
        case 7: bits = 2; break;      // 187
        case 9: bits = 4; break;      // 189
        case 11: bits = 8; break;     // 191
        case 13: bits = 16; break;    // 193
        case 15: bits = 32; break;    // 195
        case 17: bits = 64; break;    // 197
        case 19: bits = 128; break;   // 199
        case 21: bits = 256; break;   // 201
        case 23: bits = 512; break;   // 203
        default: break;
        }
        w->counter_bits = bits;
        func_800F9138(w, 109, o, 110);  // 0x6D / 0x6E, the strike counter
        move_chain_pair_flags(w, o);
        return 1;
    }
    if ((u32)(m - 108) < 16) {
        wrestler_start_move(w, w->slot, m);
        wrestler_set_anim(w, anim_style(w, 0), 1);
        wrestler_set_anim(o, anim_style(w, 1), 1);
        w->flags78 |= 0x100;
        if (reversal_check(o, w))
            wrestler_start_move(o, w->slot, move_anim_offset(w, o, 0));  // inlined in the original
        func_800F9138(w, 88, o, 89);  // 0x58 / 0x59, the move pair
        move_chain_pair_flags(w, o);
        return 1;
    }
    // 73-76 and 77-80 are sets to pick from at random.
    if ((u32)(m - 73) < 4)
        m = rand_pool_next() % 4 + 73;
    if ((u32)(m - 77) < 4)
        m = rand_pool_next() % 4 + 77;
    wrestler_start_move(w, w->slot, m);
    if ((u32)(m - 73) < 8) {
        // a rear move
        if (mem_u32(o->attrs + 0x30) & 0x1000) {
            if (!(mem_u32(w->move + 0x1C) & 0x2000))
                wrestler_start_move(w, w->slot, 161);
            if (reversal_check(o, w)) {
                s32 r;
                if (w->move_num == 161)
                    r = 162;
                else
                    r = (w->move_num >= 77 ? 0x55 : 0) | 0x54;
                wrestler_start_move(o, o->slot, r);
                wrestler_set_anim(w, anim_style(o, 1), 1);
                wrestler_set_anim(o, anim_style(o, 0), 1);
                func_800F9138(o, 104, w, 105);  // 0x68 / 0x69, the carry, the defender now carrying
                move_chain_pair_flags(o, w);
                return 1;
            }
        }
    } else {
        if (mem_u32(o->attrs + 0x30) & 0x1000) {
            if (!(mem_u32(w->move + 0x1C) & 0x2000))
                wrestler_start_move(w, w->slot, 159);
            if (reversal_check(o, w)) {
                if (w->move_num == 159)
                    wrestler_start_move(o, o->slot, 160);
                else
                    wrestler_start_move(o, w->slot, move_anim_offset(w, o, 0));  // inlined in the original
            }
            wrestler_set_anim(w, anim_style(w, 0), 1);
            wrestler_set_anim(o, anim_style(w, 1), 1);
            func_800F9138(w, 102, o, 103);  // 0x66 / 0x67, the chain move
            move_chain_pair_flags(w, o);
            return 1;
        }
    }
    wrestler_set_anim(w, anim_style(w, 0), 1);
    wrestler_set_anim(o, anim_style(w, 1), 1);
    func_800F9138(w, 104, o, 105);  // 0x68 / 0x69, the carry
    move_chain_pair_flags(w, o);
    return 1;
}

// N64 0x8012DDA0: state 0x0B, the Irish whip (the whipper; the opponent runs in 0x0C). Step 0: the
// set-up (flags78 0x1000000 / 0x2000000 when the whipper / the whipped lacks attrs +0x30 0x2000, the
// latter dropped for a flags78 0x01 hold on an opponent not in flags_ee 0x04; the opponent's flags86
// 34, 0x40 for a strong hold; the distance kept at 0x8015DBE0 by slot), animation 7193 (7203 with
// flags78 0x100), the direction: with flags78 0x100 the odd one from the opponent's dir, else the d-pad
// (dpad_dir8 - 1) or, with none, the even direction (table 0x80153C70) nearest the whipper's back; a
// direction within 768 of the whipper's facing becomes the nearest even / odd one by its parity. Then
// func_8012E9C0 (the target): by the opponent's state_flags the shove pairs 0x0D / 0x0E (0x141;
// +0x58 0x01 for 0x40, 0x08 for 0x100) or 0x0F / 0x10 (0x282; 0x02 for 0x80, 0x10 for 0x200), else
// step 4. With 0x2000000 the give-up 7201 (7205 with 0x100), step 7. Else an odd direction with flags5c
// 0x08 sets the opponent's flags86 0x08 without 0x02; otherwise the turn per frame toward the direction
// over anim_player[4]; the opponent's dir the side; step 1. Step 1: turning together (the whipper kept
// at the stored distance in front of the opponent), then the release: 7195, or 7199 with 0x1000000;
// 7198 when the runner reverses (flags_f0 0x04; step kept). Step 2 the follow-through; step 3 the
// reversed whip (the roles swap). Step 4: the distance again; step 5: count_timer frames of step_vec,
// turning, the opponent kept facing away at the distance; the follow (pair_follow, 2.0) while the
// opponent has state_flags 0x08, events 128. Step 6 nothing; step 7 the give-up's follow, events 73.
// No Mercy: state_0B_whip_attacker (0x8011A580). The direction and target are not No Mercy's
// whip_direction / whip_target: the direction is chosen inline here and the target call
// (func_8012E9C0) leads to the pair states 0x0D-0x10 by the opponent's state_flags; the whip's trait is
// attrs +0x30 (No Mercy +0x34); the opponent's flags86 is set to 34 (No Mercy 33); the distance is kept
// in the per-slot table 0x8015DBE0 (No Mercy +0x2D8); the to-the-corner test is flags5c 0x08 and
// clears flags86 0x02 (No Mercy location 0x01, clearing 0x01); no cage whip (flags78 0x10000000, 194 /
// 195); the distance is kept by point_at_offset writing the whipper's pos directly (No Mercy
// translates); step 1's corner turn uses func_80142F20 on the opponent's dir; step 3 calls
// func_801256C4 (No Mercy hit_move_copy and spirit_exchange); step 4 does not place (No Mercy's
// pair_scripted_place) and steps 5 / 6 are a timed walk and nothing (No Mercy a slide and the follow);
// the follow is at 2.0 with mask 768 / 3072 and joints 0xFFFFE on state_flags 0x08 (No Mercy 4.0, 0, 2
// on 0x18); the events are 128 in step 5 and 73 in step 7 (No Mercy 0 in step 7); animations 7193 /
// 7203 / 7201 / 7205 / 7195 / 7199 / 7198 (No Mercy 11981 / 11991 / 11989 / 11993 / 11983 / 11987 /
// 11986).
void state_0B_whip_attacker(WrestlerCtx *ctx) {
    u32 dist_at = 0x8015DBE0 + 4u * (u32)ctx->slot;  // the whip's hold distance, by slot
    switch ((u32)(s32)ctx->self->state_step) {
    case 0: {
        Wrestler *s = ctx->self;
        Wrestler *o = ctx->rec_a;
        s->flags_f0 &= 0xFB;
        s->flags8a &= 0xFFFD;
        o->flags8a &= 0xFFFD;
        if (!(mem_u32(s->attrs + 0x30) & 0x2000))
            s->flags78 |= 0x1000000;
        if (!(mem_u32(o->attrs + 0x30) & 0x2000))
            s->flags78 |= 0x2000000;
        if ((s->flags78 & 1) && !(o->flags_ee & 4))
            s->flags78 &= 0xFDFFFFFF;
        o->flags86 = 34;
        if (s->flags78 & 4)
            o->flags86 |= 0x40;
        mem_wf32(dist_at, func_8013F880(&s->pos, &o->pos, nullptr));
        wrestler_set_anim(s, (s->flags78 & 0x100) ? 7203 : 7193, 2);
        s32 d;
        // ? the nearest even / odd directions are kept in s4 / s5 and set only by the two searches
        // below (skipped with flags78 0x100, and a search where no direction is under 2048 leaves its
        // one unset); unset, they are whatever the caller left in s4 / s5. 0 is assumed here.
        s32 best_even = 0;
        s32 best_odd = 0;
        if (s->flags78 & 0x100) {
            d = (((s32)o->dir + 2) & 3) * 2 + 1;
        } else {
            // the even direction (table 0x80153C70, s32 angles by direction) nearest the whipper's back
            s32 best = 2048;
            for (s32 i = 0; i < 8; i += 2) {
                s32 t = abs_i(func_8013F67C(angle_add(s->facing, 2048), mem_s32(0x80153C70 + 4u * (u32)i)));
                if (t < best) {
                    best = t;
                    best_even = i;
                }
            }
            // the odd direction (func_80142F20 by side) nearest the whipper's back
            best = 2048;
            for (s32 i = 1; i < 8; i += 2) {
                s32 back = angle_add(s->facing, 2048);
                s32 t = abs_i(func_8013F67C(back, func_80142F20(s, i / 2)));
                if (t < best) {
                    best = t;
                    best_odd = i;
                }
            }
            d = dpad_dir8(ctx->in_0a);
            if (d == 0)
                d = best_even;
            else
                d = d - 1;
        }
        // a direction within 768 of the whipper's own facing is replaced by the nearest one of its parity
        if (abs_i(func_8013F67C(mem_s32(0x80153C70 + 4u * (u32)d), s->facing)) < 768)
            d = (d & 1) ? best_odd : best_even;
        if (func_8012E9C0(ctx, d)) {
            Wrestler *t = ctx->rec_a;
            u16 sf = t->state_flags;
            if (sf & 0x141) {
                if (sf & 0x40) {
                    func_800F9090(ctx->self, 13, t, 14);  // 0x0D / 0x0E
                    ctx->self->state_counter |= 1;
                } else if (sf & 0x100) {
                    func_800F9090(ctx->self, 13, t, 14);  // 0x0D / 0x0E
                    ctx->self->state_counter |= 8;
                } else {
                    func_800F9090(ctx->self, 13, t, 14);  // 0x0D / 0x0E
                }
                return;
            }
            if (sf & 0x282) {
                if (sf & 0x80) {
                    func_800F9090(ctx->self, 15, t, 16);  // 0x0F / 0x10
                    ctx->self->state_counter |= 2;
                } else if (sf & 0x200) {
                    func_800F9090(ctx->self, 15, t, 16);  // 0x0F / 0x10
                    ctx->self->state_counter |= 0x10;
                } else {
                    func_800F9090(ctx->self, 15, t, 16);  // 0x0F / 0x10
                }
                return;
            }
            ctx->self->state_step = 4;
            return;
        }
        s = ctx->self;
        if (s->flags78 & 0x2000000) {
            // the whipped wrestler resists: the whipper gives up
            wrestler_set_anim(s, (s->flags78 & 0x100) ? 7205 : 7201, 2);
            ctx->self->state_step = 7;
            return;
        }
        if ((d & 1) && (s->flags5c & 8)) {
            ctx->rec_a->flags86 &= 0xFFFD;
            ctx->rec_a->flags86 |= 8;
        } else {
            s32 a = mem_s32(0x80153C70 + 4u * (u32)d);
            s32 t = func_8013F67C(a, angle_add(ctx->self->facing, 2048));
            Wrestler *w = ctx->self;
            // ? the original traps (break) when anim_player[4] is 0.
            w->turn_step = t / (s32)w->anim_player[4];
        }
        ctx->rec_a->dir = (s16)(d / 2);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        if (!(ctx->self->flags78 & 0x1000000)) {
            Wrestler *o = ctx->rec_a;
            if (o->flags86 & 8) {
                s32 t = func_8013F67C(func_80142F20(o, o->dir), ctx->rec_a->facing);
                Wrestler *s = ctx->self;
                s32 n = s->anim_frames_left;
                if (n == 0)
                    n = 1;
                s->turn_step = t / n;
            }
            ctx->self->facing = angle_add(ctx->self->facing, ctx->self->turn_step);
            ctx->rec_a->facing = angle_add(ctx->rec_a->facing, ctx->self->turn_step);
            // the whipper kept at the stored distance in front of the opponent (x / z of its pos)
            // ? off.y is left unset on the stack by the asm; point_at_offset reads only x / z.
            Vec3 off = {0.0f, 0.0f, mem_f32(dist_at)};
            Wrestler *r = ctx->rec_a;
            point_at_offset(&r->pos, &off, r->facing, &ctx->self->pos);
        }
        Wrestler *s = ctx->self;
        if (s->anim_frames_left > 0)
            break;
        if (s->flags78 & 0x100)
            whip_place_runner(s, ctx->rec_a);
        if (ctx->rec_a->flags_f0 & 4) {
            wrestler_set_anim(ctx->self, 7198, 0);  // the runner reverses: finishing the whip
            return;
        }
        s = ctx->self;
        // ? the asm tests the top byte of flags78 (lbu +0x50) bit 0, i.e. flags78 0x1000000.
        wrestler_set_anim(s, ((u8)(s->flags78 >> 24) & 1) ? 7199 : 7195, 0);
        ctx->self->state_step++;
        break;
    }
    case 2:
        if (!(ctx->self->flags78 & 0x100))
            keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
        move_event(ctx, 0);
        return;
    case 3: {
        Wrestler *s = ctx->self;
        if (s->anim_frames_left > 0)
            break;
        // the reversed whip: the roles have swapped, turn both round and release
        wrestler_set_generic_move(s, 4);
        func_801256C4(ctx->self, ctx->self, ctx->rec_a);
        ctx->self->facing = angle_add(ctx->self->facing, 2048);
        ctx->rec_a->facing = angle_add(ctx->rec_a->facing, 2048);
        whip_place_runner(ctx->self, ctx->rec_a);
        s32 anim = 7199;
        if (ctx->rec_a->flags78 & 0x1000000)
            wrestler_set_generic_move(ctx->self, 5);
        else
            anim = 7195;
        wrestler_set_anim(ctx->self, anim, 0);
        ctx->self->state_step--;
        break;
    }
    case 4:
        mem_wf32(dist_at, func_8013F880(&ctx->self->pos, &ctx->rec_a->pos, nullptr));
        ctx->self->state_step++;
        [[fallthrough]];
    case 5: {
        Wrestler *s = ctx->self;
        s->count_timer--;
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
    if (!(ctx->self->flags78 & 0x100))
        keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
}

// N64 0x8012E694: state 0x0C, the whipped wrestler (the whipper is in 0x0B). Step 0: the whipper's
// animation + 1 (mode 2); with state_flags 0x0C step 4, a resisted whip (the whipper's flags78
// 0x2000000) step 6, else 1. Step 1: the bounds (not with the whipper's flags78 0x100); at the end of
// the animation either the reversed whip (flags_f0 0x04: 7197, the pair 0x0B / 0x0C with the roles
// swapped, both at step 3, the new whipper's flags78 the old one's 0x100, flags86 and dir copied to
// the new runner) or the whipper's animation + 1 (step 2). Step 2: tripped (7200: bounds 4.0 and event
// 594) or, the animation over, the run (rebound_count 0, step_vec at walk speed along the facing,
// state 3 at step 2). Step 3 the reversed whip's wait (the whipper's animation + 1, back to step 2).
// Step 4: the follow (pair_follow, 2.0, mask 768 / 3072 by dir) while state_flags 0x08, events 2645.
// Step 5 nothing. Step 6: the resisted whip's follow (events 0).
// No Mercy: state_0C_whip_runner (0x8011AC94). Step 0 tests state_flags 0x0C (No Mercy 0x1C); the
// reversal pair is func_800F9090 without the flag sets of No Mercy's wrestler_pair_set_state_move;
// walk_speed is called (w, nullptr, 2) (No Mercy class 8) and rebound_count is cleared first; step 4
// has no impact-frame reversal, no landing sound and one event 2645 (No Mercy: the reversal at the
// impact, the sound on frame 29 / 109 and events 2657 / 2658 / 2645 / 2646); its follow is at 2.0
// with the dir mask and joints 0xFFFFE on state_flags 0x08 (No Mercy 4.0, 0 on 0x18); step 5 does
// nothing (No Mercy shares step 4's follow); step 6's events are 0 (No Mercy 73); animations 7197 /
// 7200 (No Mercy 11985 / 11988).
void state_0C_whip_runner(WrestlerCtx *ctx) {
    switch ((u32)(s32)ctx->self->state_step) {
    case 0: {
        wrestler_set_anim(ctx->self, ctx->rec_a->anim_id + 1, 2);
        Wrestler *s = ctx->self;
        if (s->state_flags & 0xC)
            s->state_step = 4;
        else if (ctx->rec_a->flags78 & 0x2000000)
            s->state_step = 6;
        else
            s->state_step++;
        return;
    }
    case 1: {
        if (!(ctx->rec_a->flags78 & 0x100))
            keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
        Wrestler *s = ctx->self;
        if (s->anim_frames_left > 0)
            return;
        if (s->flags_f0 & 4) {
            // the runner reverses the whip: it becomes the whipper
            wrestler_set_anim(s, 7197, 0);
            func_800F9090(ctx->self, 11, ctx->rec_a, 12);  // 0x0B / 0x0C, the roles swapped
            ctx->self->state_step = 3;
            ctx->rec_a->state_step = 3;
            ctx->self->flags78 = ctx->rec_a->flags78 & 0x100;
            ctx->rec_a->flags86 = ctx->self->flags86;
            ctx->rec_a->dir = ctx->self->dir;
            return;
        }
        wrestler_set_anim(s, ctx->rec_a->anim_id + 1, 0);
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
        if (!(ctx->rec_a->flags78 & 0x100))
            keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
        Wrestler *s = ctx->self;
        if (s->anim_frames_left > 0)
            return;
        s->rebound_count = 0;
        f32 v = walk_speed(ctx->self, nullptr, 2);
        Wrestler *w = ctx->self;
        vec_from_angle(w->facing, v, &w->step_vec);
        wrestler_set_state_now(ctx->self, 3);  // run
        ctx->self->state_step = 2;
        return;
    }
    case 3: {
        if (!(ctx->self->flags78 & 0x100))
            keep_in_bounds_pair(ctx->self, ctx->rec_a, nullptr, 1.0f, 2);
        Wrestler *s = ctx->self;
        if (s->anim_frames_left > 0)
            return;
        wrestler_set_anim(s, ctx->rec_a->anim_id + 1, 0);
        ctx->self->state_step--;
        return;
    }
    case 4: {
        Wrestler *s = ctx->self;
        if (s->state_flags & 8) {
            u16 mask = (s->dir & 1) ? 3072 : 768;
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

// N64 0x8013B7BC: the lock-up's time limit: 90 frames against an opponent in a flags_ee 0x0C mode,
// 210 for a strong (flags78 0x04) lock-up, else 150.
// No Mercy: lockup_time_limit (0x80128328). The opponent's mode mask is flags_ee 0x0C (No Mercy 0x04).
s32 lockup_time_limit(const Wrestler *w, const Wrestler *other) {
    if (other->flags_ee & 0xC)
        return 90;
    return (w->flags78 & 4) ? 210 : 150;
}

// N64 0x8013EC74: keeps a wrestler in bounds the way its state's row of the table 0x80153E30 says
// (20 bytes a row: state, partner's state, third's state (s16), the pair scale (f32 +8), joints (+0x0C),
// the own scale (f32 +0x10); state -1 ends it): with the partner (or third) in the row's state
// keep_in_bounds against them at the pair scale up to the animation player's limits, else
// keep_in_bounds alone at the own scale. Returns what keep_in_bounds returns, 0 for no row.
// No Mercy: state_bounds (0x8012CA7C). Calls keep_in_bounds directly (No Mercy pair_follow /
// keep_in_bounds_self, which this inlines): (w, other, other2, pair scale, anim_player, -, -, mask,
// joints, 1) or (w, -, -, own scale, -, -, -, mask, joints, 1); the table is at 0x80153E30.
u16 state_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, u16 mask) {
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

// N64 0x80144710: state 0x8F, a grapple from the floor, attacker: step 0 the animation
// (floor_grapple_anim), then step 1 the same frame; step 1 the slide (floor_grapple_slide) until it
// returns nonzero, then step 2; step 2: with the opponent's +0x58 bits 0x06 pair_follow (4.0, mask 0,
// joints 2), else state_bounds; then the move's events (0).
// No Mercy: state_86_floor_grapple_attacker (0x801332F0). The pair_follow test is the opponent's
// +0x58 (state_counter) & 6 only (No Mercy also location 0x3C0).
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
        // ? +0x58 (types.h: state_counter) tested as flag bits 0x06; the joints word passed is the
        // step (2) left in v1.
        if (ctx->rec_a->state_counter & 6)
            pair_follow(ctx->self, ctx->rec_a, nullptr, 4.0f, 0, 2);
        else
            state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
        move_event(ctx, 0);
        break;
    default:
        break;
    }
}

// N64 0x801447F4: the opponent pulled down from above (state 0x90): flags5c 0x100 every frame; step 0
// the floor-grapple animation, step 1 the slide (when it ends with state_counter 0x06 the place bits
// of flags5c become 0x20); step 2 the bounds (state_counter 0x06: pair_follow 6.0, else state_bounds)
// and move_event with bits by the animation.
// No Mercy: state_87_pulled_from_above (0x801333E4). The place bits are set when the slide ends
// (flags5c &= 0xFF87, |= 0x20), not in step 0 (No Mercy: location = 4); with state_counter 0x06 step 2
// calls pair_follow (No Mercy: no bounds call); the state_bounds mask test reads flags5c 0x40 (No
// Mercy: location 0x3C0); the animation ids and their bits are this game's.
void state_90_pulled_from_above(WrestlerCtx *ctx) {
    ctx->self->flags5c |= 0x100;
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
            if (w->state_counter & 6) {
                w->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x20;  // place bits 0x20
                w = ctx->self;
            }
            w->state_step++;
        }
        return;
    }
    if (step != 2)
        return;
    Wrestler *o = ctx->rec_a;
    u16 sc = w->state_counter;
    if (sc & 6) {
        if (sc & 4) {
            u16 mask = (w->anim_frame < 17) ? 0xC00 : 0;
            pair_follow(ctx->self, ctx->rec_a, nullptr, 6.0f, mask, 0xFFFFE);
        } else {
            pair_follow(ctx->self, ctx->rec_a, nullptr, 6.0f, 3072, 0xFFFFE);
        }
    } else {
        u16 mask = 0;
        if (!(sc & 1) && !(w->flags5c & 0x40))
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

// N64 0x80144AB0: the defender of the floor-to-apron grapple (state 0x9F): flags5c 0x100 every
// frame; step 0 the floor-grapple animation, step 1 the slide, step 2 move_event 0x200.
// No Mercy: state_9D_floor_to_apron_grappled (0x80133624). The every-frame bit is flags5c 0x100 (No
// Mercy: location 0x1000); otherwise no difference found.
void state_9F_floor_to_apron_grappled(WrestlerCtx *ctx) {
    ctx->self->flags5c |= 0x100;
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
// with byte 12 set, stamps the texture class (s16 at +0x2FE) on the opponent's model
// (func_80014658, the texture_stamp_by_class equivalent; rendering).
// No Mercy: move_texture_stamp (0x80142AE4). The class is read from +0x2FE (No Mercy: held_obj,
// +0x3E); the stamp is called by its N64 name here (No Mercy: host_texture_stamp).
void move_texture_stamp(Wrestler *w, Wrestler *other) {
    if (w->anim_player[12] != 0 && w->anim_frame == w->anim_player[13] + 7)
        func_80014658(other->slot, wf<s16>(w, 0x2FE));
}

}  // namespace vpw2
