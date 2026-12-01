// vp_strike.cpp: see README.md. Ported by difference from src/nomercy/nm_strike.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F62B4: off balance (state 0x36): every frame the slide (4), the bounds (scale 2, joints
// 0xFFFFE) and the timed press; step 0 plays 7869, step 1 waits for the countdown then plays 7870,
// step 2 waits for the countdown then stands.
// No Mercy: state_33_off_balance (0x800E866C). No difference found beyond the animation ids
// (7869 / 7870 for No Mercy's 12562 / 12563).
void state_36_off_balance(WrestlerCtx *ctx) {
    wrestler_slide(ctx->self, 4.0f);
    keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
    timed_press_check(ctx->self, ctx->buttons, ctx->pressed, 1);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 7869, 1);
        ctx->self->state_step = ctx->self->state_step + 1;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 7870, 1);
        ctx->self->state_step = ctx->self->state_step + 1;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_state_now(w, 1);  // standing
        return;
    default:
        return;
    }
}

// N64 0x800F6674: blocking with R (state 0x4F): every frame the slide (4) and the bounds (scale 1,
// joints 2). Step 0 sets flags8a 0x100, starts the block pose (anim_pick 2) and clears count_timer;
// step 1 (flags8a 0x100) turns toward the opponent and counts up (cap 100), holds 5 frames, then
// releasing R (or func_800FB8A8) plays the release pose (anim_pick 1, count_timer 100, step 2);
// step 2 (flags8a 0x100) turns and after 106 stands; step 3 plays 7460 (No Mercy's kick caught);
// step 4 is the hit taken through the block, move_event 71.
// No Mercy: state_4C_block (0x800E8A70). No ladder steps 5-7 and no ladder_pose: the slide and the
// bounds run for every step (No Mercy only below step 5), before the switch; flags8a 0x100 is set
// inside steps 0-2 only, after the slide and bounds (No Mercy sets it for steps 0-4 first); steps 3
// and 4 do not clear flags8a 0x100 (No Mercy clears it in both); the turn target is
// ctx->facing_to_opponent (ctx +0x38).
void state_4F_block(WrestlerCtx *ctx) {
    wrestler_slide(ctx->self, 4.0f);
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    switch (ctx->self->state_step) {
    case 0:
        ctx->self->flags8a |= 0x100;
        wrestler_set_anim(ctx->self, anim_pick(ctx, 2, 0), 3);
        ctx->self->count_timer = 0;
        ctx->self->state_step = ctx->self->state_step + 1;
        return;
    case 1:
        ctx->self->flags8a |= 0x100;
        wrestler_turn_toward(ctx->self, ctx->facing_to_opponent, 341, 512);
        ctx->self->count_timer = (u16)(ctx->self->count_timer + 1);
        if ((s16)ctx->self->count_timer < 5)
            return;
        if (!((s16)ctx->self->count_timer < 100))
            ctx->self->count_timer = 100;
        // R still held: keep blocking unless func_800FB8A8 (No Mercy's match_can_interrupt) says so.
        if ((ctx->buttons & 0x10) && func_800FB8A8() == 0)
            return;
        wrestler_set_anim(ctx->self, anim_pick(ctx, 1, 0), 3);
        ctx->self->count_timer = 100;
        ctx->self->state_step = ctx->self->state_step + 1;
        return;
    case 2:
        ctx->self->flags8a |= 0x100;
        wrestler_turn_toward(ctx->self, ctx->facing_to_opponent, 341, 512);
        ctx->self->count_timer = (u16)(ctx->self->count_timer + 1);
        if ((s16)ctx->self->count_timer < 106)
            return;
        wrestler_set_state_now(ctx->self, 1);  // standing
        return;
    case 3:
        wrestler_set_anim(ctx->self, 7460, 3);
        ctx->self->state_step = ctx->self->state_step + 1;
        return;
    case 4:
        move_event(ctx, 71);
        return;
    default:
        return;
    }
}

// N64 0x800F92F8: the state step (or the next one with -1) and flags88 bit 0 (run again this
// frame).
// No Mercy: wrestler_set_step (0x800EB948). No difference found.
void wrestler_set_step(Wrestler *w, s32 step) {
    if (step != -1)
        w->state_step = (s16)step;
    else
        w->state_step = (s16)(w->state_step + 1);
    w->flags88 |= 1;
}

// N64 0x800F937C: whether `opp` is within `reach` of w's point_120 for a running / standing ground
// attack: the opponent's body as a lying body (func_801400F8) when it is down (flags5c 0x200),
// with flags8a 0x2000, or with mode 1; else a 33-unit disc at its facing around its point_120.
// *angle (when given) gets the direction to the body's centre.
// No Mercy: running_ground_attack_check (0x800EB970). The down test is flags5c 0x200 (No Mercy
// flags80 0x08); the body record here is rx, ry, rz, angle (+0x0C), centre (+0x10) and a fourth
// word (+0x1C, copied from opp +0xD4), where No Mercy's is rx, ry, rz, centre, angle; the disc
// leaves ry unset (No Mercy writes 0); the centre-distance call is func_8013F880 and its result is
// read as the second word (distance) and fourth word (angle, an s32) of a 16-byte record, where No
// Mercy's segment_distance reads out[4] / out[7].
s32 running_ground_attack_check(Wrestler *w, Wrestler *opp, f32 reach, s32 *angle, s32 mode) {
    // The body record func_801400F8 / lying_body_dist use (No Mercy's Body, laid out differently).
    Body b = {};  // w1c: ? copied from opp +0xD4; not read by lying_body_dist as far as its pseudocode shows
    if ((opp->flags5c & 0x200) || ((opp->flags8a >> 13) & 1) || mode == 1) {
        func_801400F8(opp, &b, 0);
    } else {
        // ? b.ry (+0x04) is left unset by the asm (stack garbage); zero here.
        b.rx = 33.0f;
        b.rz = 33.0f;
        b.angle = opp->facing;
        b.center = opp->point_120;
        b.w1c = wf<u32>(opp, 0xD4);
    }
    f32 d = lying_body_dist(&b, &w->point_120);
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    func_8013F880(&w->point_120, &b.center, &rel);
    if (angle) {
        s32 a;
        std::memcpy(&a, &rel.w, 4);
        *angle = a;
    }
    return (rel.y < d + reach) ? 1 : 0;
}

// N64 0x800F9598: the point on the apron line (x or z = +-265) of the wrestler's ring zone, from
// its point_120 (y left as it was).
// No Mercy: apron_line_pos (0x800EBBF4). No difference found.
void apron_line_pos(const Wrestler *w, Vec3 *out) {
    out->x = w->point_120.x;
    out->z = w->point_120.z;
    switch (w->ring_zone) {
    case 0: out->z = 265.0f; break;
    case 1: out->x = 265.0f; break;
    case 2: out->z = -265.0f; break;
    case 3: out->x = -265.0f; break;
    default: break;
    }
}

// N64 0x80130968: adds to the spirit meter unless it is in a fixed mode (flags_ee & 0x0F): 100 and
// above gives SPECIAL (flags_ee 0x02, 600 frames; 99 with flags_e9 0x01), 0 and below the empty
// meter (flags_ee 0x01, spirit 0, 300 frames).
// No Mercy: wrestler_add_spirit (0x8011D05C). The blocking mask is always 0x0F (No Mercy 0x07, or
// 0x05 in the cage, location 0x400).
void wrestler_add_spirit(Wrestler *w, s32 n) {
    if (w->flags_ee & 0xF)
        return;
    w->spirit = (s16)(w->spirit + n);
    if (w->spirit >= 100) {
        if (w->flags_e9 & 1) {
            w->spirit = 99;
        } else {
            w->spirit = 100;
            w->spirit_timer = 600;
            w->flags_ee |= 2;
        }
    }
    if (w->spirit <= 0) {
        w->spirit = 0;
        w->spirit_timer = 300;
        w->flags_ee |= 1;
    }
}

// N64 0x80133C00: a wrestler's reach per joint 1-19 for the strike tests (0x801758E4, 100 x slot):
// the wider of the joint box's x and z extents (0x8009D650 + 2480 x slot + 124 x joint), halved,
// times the joint's scale (0x80153990 + 4 x joint).
// No Mercy: wrestler_bbox (0x80120560). The tables and strides are this game's (out 100 x slot, box
// 2480 x slot); the half is taken in f64 and stored, then multiplied by the scale in f32 (No Mercy
// multiplies by scale x 0.5 in one f64 expression); no 20th entry (No Mercy writes 180 at +76).
void wrestler_bbox(Wrestler *w) {
    s32 slot = w->slot;
    u32 out = 0x801758E4 + 100u * (u32)slot;
    u32 box = 0x8009D650 + 2480u * (u32)slot;
    for (s32 j = 1; j < 20; j++) {
        u32 b = box + 124u * (u32)j;
        u32 o = out + 4u * (u32)(j - 1);
        f32 d = absf(mem_f32(b) - mem_f32(b + 0xC));
        f32 e = absf(mem_f32(b + 8) - mem_f32(b + 0x14));
        f64 m = (e < d) ? (f64)d : (f64)e;
        mem_wf32(o, (f32)(m * 0.5));
        mem_wf32(o, mem_f32(o) * mem_f32(0x80153990 + 4u * (u32)j));
    }
}

// N64 0x80133D2C: the wrestler a strike of kind `kind` reaches this frame (its slot), or -1. Only
// inside the move's active window (anim_player +8 to +9). For each candidate (func_80134850, at
// most 3): kind 2 the current opponent in the same place; 4 / 20 any candidate; 3 the weapon tip
// (weapon_tip_point) against the target's joints 1 and 5 after a 350 body check; 5-16 / 25 the
// move's joint lists (0x80153A28 by the move's bytes 13-15) against joints 1 and 5; 1 / 17-19 /
// 21 / 22 the move's limb segments (two points per limb from +0x248) against joints 1 and 5; 23 /
// 24 the move's joints against joint 1 with 10/13 of its radius. Radii are the 0x801758E0 table
// (wrestler_bbox). Place pairs (flags5c 0x08 / 0x10 / 0x20 / 0x40) gate each kind.
// No Mercy: strike_hit_test (0x8012069C). Largely different: two arguments (no object argument);
// the window applies to every kind (No Mercy skips it for kind 24, the thrown object); candidates
// are wrestlers only (no 100 + object targets, no height window from the joints' lowest y); the
// body pre-check is func_8013FB14 at 180 (350 for kind 3) between the point_120s with a place-pair
// gate per kind, where No Mercy uses dist_to <= 460; the hit test is func_8013FB14 of a point against
// the target's joint 1 / joint 5 with the summed radii, where No Mercy loops its target-joint list
// with dist_to and a height window; the kind-to-path mapping differs (kinds 1 / 17-19 / 21 / 22 use limb segments from +0x248;
// 23 / 24 a scaled radius; 4 / 20 return at once; No Mercy's 28 / 31 do not exist, kinds over 25
// test nothing); kinds 5 / 8 / 9 / 12 and 15 / 16 add per-kind conditions on the last active frame
// (flags5c 0x200 / state 0x8A) and a y-distance check; the result is the target's slot field.
s32 strike_hit_test(Wrestler *w, s32 kind) {
    if (w->anim_frame < w->anim_player[8])
        return -1;
    if (w->anim_player[9] < w->anim_frame)
        return -1;
    s32 cand[4];
    func_80134850(w, kind, cand);
    if (cand[0] == -1)
        return -1;
    // Joint j's point (16-byte records from +0xB8; joint 1 is point_120, joint 5 +0x108) and the
    // per-slot joint radii wrestler_bbox fills (joint j at 0x801758E0 + 100 x slot + 4 x j).
    auto joint = [](Wrestler *x, s32 j) -> Vec3 * { return (Vec3 *)((u8 *)x + 184 + 16 * j); };
    auto radius = [](s32 slot, s32 j) -> f32 { return mem_f32(0x801758E0u + (u32)(100 * slot) + (u32)(4 * j)); };
    // sp+0x20 / sp+0x30: the two test points. ? On the limb-segment path a limb byte outside 1-19
    // leaves them as they were (stack garbage on the first use); zero here.
    Vec4 pa = {}, pb = {};
    u32 in_5_25 = (u32)(kind - 5) < 21;
    for (s32 ci = 0; cand[ci] != -1; ci++) {
        s32 t = cand[ci];
        // The original does not check the candidate before indexing the wrestlers.
        if ((u32)t >= 4)
            VP_UNPORTED("strike_hit_test: candidate outside the four wrestlers");
        Wrestler *o = &g_wrestlers[t];
        if ((u32)(kind - 1) >= 25)
            continue;
        u16 wl = w->flags5c;
        u16 ol = o->flags5c;
        switch (kind) {
        case 2:
            if (o->slot == w->opponent && (w->flags5c & o->flags5c & 0x68))
                return o->slot;
            continue;
        case 4: case 20:
            return o->slot;
        case 3: {  // the held weapon's tip
            if (!(((wl & 8) && (ol & 0x58)) || ((wl & 0x20) && (ol & 0x70)) || ((wl & 0x40) && (ol & 0x58))))
                continue;
            if (!func_8013FB14(&w->point_120, &o->point_120, 350.0f, nullptr))
                continue;
            f32 tip = weapon_tip_point(w, (Vec3 *)&pa);
            if (func_8013FB14((Vec3 *)&pa, &o->point_120, tip + mem_f32(0x801758E4 + 100u * (u32)o->slot), nullptr))
                return o->slot;
            tip = weapon_tip_point(w, (Vec3 *)&pa);
            if (func_8013FB14((Vec3 *)&pa, joint(o, 5), tip + mem_f32(0x801758F4 + 100u * (u32)o->slot), nullptr))
                return o->slot;
            continue;
        }
        case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15:
        case 16: case 25: {  // the move's joint lists
            if (!(((wl & 8) && (ol & 0x18)) || ((wl & 0x10) && (ol & 0x38)) || ((wl & 0x20) && (ol & 0x20)) ||
                  ((wl & 0x40) && (ol & 0x40))))
                continue;
            if (!func_8013FB14(&w->point_120, &o->point_120, 180.0f, nullptr))
                continue;
            for (s32 r = 0; r < 3; r++) {
                u32 lst = mem_u32(0x80153A28 + 4u * (u32)(s32)mem_s8(w->move + 13 + (u32)r));
                for (; mem_s8(lst) != -1; lst++) {
                    s32 j = mem_s8(lst);
                    // Against the target's joint 1 (point_120). Kind cases from the table at 0x80157400.
                    f32 lim = radius(w->slot, j) + mem_f32(0x801758E4 + 100u * (u32)o->slot);
                    if (func_8013FB14(joint(w, j), &o->point_120, lim, nullptr) && in_5_25) {
                        switch (kind) {
                        case 5: case 8: case 9: case 12:
                            if (w->anim_frame == w->anim_player[9] && (o->flags5c & 0x200))
                                return o->slot;
                            if (absf(joint(w, j)->y - o->point_120.y) < lim)
                                return o->slot;
                            break;
                        case 6: case 7: case 10: case 11: case 13: case 14: case 25:
                            return o->slot;
                        case 15: case 16:
                            if (w->anim_frame == w->anim_player[9])
                                return o->slot;
                            if (o->state != 138)  // 0x8A (No Mercy's CarryAttacker here)
                                return o->slot;
                            break;
                        default:
                            break;
                        }
                    }
                    // Against the target's joint 5. Kind cases from the table at 0x80157458.
                    lim = radius(w->slot, j) + mem_f32(0x801758F4 + 100u * (u32)o->slot);
                    if (func_8013FB14(joint(w, j), joint(o, 5), lim, nullptr) && in_5_25) {
                        switch (kind) {
                        case 5: case 8: case 9: case 12:
                            if (w->anim_frame == w->anim_player[9] && (o->flags5c & 0x200))
                                return o->slot;
                            if (absf(joint(w, j)->y - joint(o, 5)->y) < lim)
                                return o->slot;
                            break;
                        case 6: case 7: case 10: case 11: case 13: case 14: case 25:
                            return o->slot;
                        case 15: case 16:
                            if (w->anim_frame == w->anim_player[9])
                                return o->slot;
                            if (o->state != 138)  // 0x8A
                                return o->slot;
                            break;
                        default:
                            break;
                        }
                    }
                }
            }
            continue;
        }
        case 1: case 17: case 18: case 19: case 21: case 22: {  // the move's limb segments
            if (!(((wl & 8) && (ol & 0x58)) || ((wl & 0x10) && (ol & 0x78)) || ((wl & 0x20) && (ol & 0x20)) ||
                  ((wl & 0x40) && (ol & 0x58))))
                continue;
            if (!func_8013FB14(&w->point_120, &o->point_120, 180.0f, nullptr))
                continue;
            for (s32 r = 0; r < 3; r++) {
                s32 j = mem_s8(w->move + 13 + (u32)r);
                // The two points of limb j: the joint itself, or two 16-byte entries of the array at
                // +0x248 (an N64 pointer).
                u32 seg = wf<u32>(w, 0x248);
                u32 oa = 0, ob = 0;
                switch (j) {
                case 1: case 2: case 3: case 4: case 5: case 8: case 9: case 10: case 15: case 17: case 18:
                    std::memcpy(&pa, joint(w, j), 16);
                    std::memcpy(&pb, joint(w, j), 16);
                    break;
                case 6: oa = 96; ob = 128; break;
                case 7: oa = 112; ob = 96; break;
                case 11: oa = 176; ob = 144; break;
                case 12: oa = 192; ob = 176; break;
                case 13: oa = 208; ob = 240; break;
                case 14: oa = 224; ob = 208; break;
                case 16: oa = 256; ob = 272; break;
                case 19: oa = 304; ob = 256; break;
                default: break;  // ? pa / pb keep their last values
                }
                if (oa) {
                    pa.x = mem_f32(seg + oa); pa.y = mem_f32(seg + oa + 4);
                    pa.z = mem_f32(seg + oa + 8); pa.w = mem_f32(seg + oa + 12);
                    pb.x = mem_f32(seg + ob); pb.y = mem_f32(seg + ob + 4);
                    pb.z = mem_f32(seg + ob + 8); pb.w = mem_f32(seg + ob + 12);
                }
                f32 lim = radius(w->slot, j) + mem_f32(0x801758E4 + 100u * (u32)o->slot);
                if (func_8013FB14((Vec3 *)&pa, &o->point_120, lim, nullptr))
                    return o->slot;
                if (func_8013FB14((Vec3 *)&pb, &o->point_120, lim, nullptr))
                    return o->slot;
                lim = radius(w->slot, j) + mem_f32(0x801758F4 + 100u * (u32)o->slot);
                if (func_8013FB14((Vec3 *)&pa, joint(o, 5), lim, nullptr))
                    return o->slot;
                if (func_8013FB14((Vec3 *)&pb, joint(o, 5), lim, nullptr))
                    return o->slot;
            }
            continue;
        }
        case 23: case 24: {  // the move's joints against joint 1 at 10/13 of its radius
            if (!func_8013FB14(&w->point_120, &o->point_120, 180.0f, nullptr))
                continue;
            for (s32 r = 0; r < 3; r++) {
                s32 j = mem_s8(w->move + 13 + (u32)r);
                f32 lim = (f32)((f64)radius(w->slot, j) +
                                (f64)mem_f32(0x801758E4 + 100u * (u32)o->slot) * 0.7692307692307692);
                if (func_8013FB14(joint(w, j), &o->point_120, lim, nullptr))
                    return o->slot;
            }
            continue;
        }
        default:
            continue;
        }
    }
    return -1;
}

// N64 0x80135504: defender d (blocking, or with the timed R) countering attacker w's strike: refused
// for a partner. With flags8a 0x02 on d (the strike from behind) d dodges alone (sfx 300, state
// 0x71), refused in 0x4F and from attacker states that cannot be countered. Otherwise d's
// counter_bits get the move's bit, sfx 300, and the pair goes into a counter: 0x6F / 0x70 for bits
// 0x7E000, 0x8F / 0x90 for 0x400 (flags78 0x4020000) or 0x80000 (flags78 0x4000000), 0x72 / 0x73
// (leg caught) for bit 0x01 (moves 174 / 175), 0x6D / 0x6E otherwise (after stats_count 1).
// Counterable attacker states: 7 (not move 204, except for the dodge), 8, 0x22, 0x23, 0x26, 0x27,
// 0x2D-0x2F in the same place (flags5c 0x68 in common); 0x20 and 0xAC always.
// No Mercy: strike_counter_check (0x8012201C). No strike_flags 0x100000 (unblockable) branches, no
// ladder (0xB7), cage (0xCC) or location 0x08 cases; the dodge state is 0x71 and the sound 300 (No
// Mercy 0x68 and 21); the counterable states add 0x2D-0x2F (same place) and 0xAC (always, No Mercy's
// 0xBF), and 0x20 is always counterable (No Mercy 0x20 and 0xBF / 0xCC the same); the move bits are
// a different map (174 / 175 0x01, 186 0x02, 188 0x04, 190 0x08, 192-202 0x10-0x200, 219 0x400, 20
// 0x2000, 21 0x4000, 23 0x8000, 24 0x10000, 41 0x20000, 42 0x40000, 85 0x80000), so the weapon
// counter takes 0x7E000 (No Mercy 0x3800) and the floor grapple 0x400 / 0x80000 tested one after the
// other (No Mercy 0x4400 at once); stats_count takes two arguments (d, 1).
s32 strike_counter_check(Wrestler *d, Wrestler *w) {
    if (d->partner == w->slot)
        return 0;
    if (d->flags8a & 2) {
        if (d->state == 79)  // 0x4F, blocking
            return 0;
        s32 st = w->state;
        s32 c;  // 0: cannot be countered, 1: in the same place, 2: always
        if (st < 36) {
            if (st >= 34)
                c = 1;
            else if (st < 7)
                c = 0;
            else if (st < 9)
                c = 1;  // 7, 8
            else
                c = (st == 32) ? 2 : 0;
        } else if (st >= 48) {
            c = (st == 172) ? 2 : 0;
        } else if (st >= 45) {
            c = 1;  // 0x2D-0x2F
        } else if (st >= 40) {
            c = 0;
        } else {
            c = (st >= 38) ? 1 : 0;  // 0x26 / 0x27
        }
        if (c == 0)
            return 0;
        if (c == 1 && !(w->flags5c & d->flags5c & 0x68))
            return 0;
        host_sfx_slot(d->slot, 300);
        wrestler_set_state_now(d, 113);  // 0x71 (No Mercy's DiveDodge here)
        return 1;
    }
    d->counter_bits = 0;
    {
        s32 st = w->state;
        s32 c;  // 0: cannot be countered, 1: in the same place, 2: always
        if (st < 36) {
            if (st >= 34)
                c = 1;
            else if (st == 8)
                c = 1;
            else if (st < 9)
                c = (st == 7 && w->move_num != 204) ? 1 : 0;
            else
                c = (st == 32) ? 2 : 0;
        } else if (st >= 48) {
            c = (st == 172) ? 2 : 0;
        } else if (st >= 45) {
            c = 1;
        } else if (st >= 40) {
            c = 0;
        } else {
            c = (st >= 38) ? 1 : 0;
        }
        if (c == 0)
            return 0;
        if (c == 1 && !(w->flags5c & d->flags5c & 0x68))
            return 0;
    }
    if ((u32)((u32)(u16)w->move_num - 174u) < 2u)
        d->counter_bits |= 1;
    u32 bit;
    switch (w->move_num) {
    case 20: bit = 0x2000; break;
    case 21: bit = 0x4000; break;
    case 23: bit = 0x8000; break;
    case 24: bit = 0x10000; break;
    case 41: bit = 0x20000; break;
    case 42: bit = 0x40000; break;
    case 85: bit = 0x80000; break;
    case 186: bit = 2; break;
    case 188: bit = 4; break;
    case 190: bit = 8; break;
    case 192: bit = 16; break;
    case 194: bit = 32; break;
    case 196: bit = 64; break;
    case 198: bit = 128; break;
    case 200: bit = 256; break;
    case 202: bit = 512; break;
    case 219: bit = 1024; break;
    default: bit = 0; break;
    }
    d->counter_bits |= bit;
    host_sfx_slot(d->slot, 300);
    if (d->counter_bits & 0x7E000) {
        func_800F9090(d, 111, w, 112);  // 0x6F / 0x70 (No Mercy's WeaponTakeAwayAttacker / Defender here)
        return 1;
    }
    if (d->counter_bits & 0x400) {
        func_800F9090(d, 143, w, 144);  // 0x8F / 0x90 (No Mercy's GrappleFromFloorAttacker / Defender here)
        d->flags78 = 0x4020000;
        return 1;
    }
    if (d->counter_bits & 0x80000) {
        func_800F9090(d, 143, w, 144);  // 0x8F / 0x90
        d->flags78 = 0x4000000;
        return 1;
    }
    stats_count(d, 1);
    if (d->counter_bits & 1)
        func_800F9090(d, 114, w, 115);  // 0x72 / 0x73 (No Mercy's CaughtLegHolder / Held here)
    else
        func_800F9090(d, 109, w, 110);  // 0x6D / 0x6E (No Mercy's StrikeCounterAttacker / Defender here)
    return 1;
}

// N64 0x801359AC: where `other` is around w: flags8a 0x02 and 0x04 cleared; the angle from w's
// point_120 to other's (func_8013F880's fourth word); 0x02 when that is a quarter turn (1024) or
// more off w's facing (other behind w), 0x04 when the signed difference is negative.
// No Mercy: relative_side (0x801225CC). No difference found.
void relative_side(Wrestler *w, const Wrestler *other) {
    w->flags8a &= 0xFFF9;
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    func_8013F880(&w->point_120, &other->point_120, &rel);
    s32 a;
    std::memcpy(&a, &rel.w, 4);
    if (abs_i(func_8013F67C(w->facing, a)) >= 1024)
        w->flags8a |= 2;
    if (func_8013F67C(w->facing, a) < 0)
        w->flags8a |= 4;
}

// N64 0x80135A34: which side the strike comes from: the attacker's facing (reversed for the moves
// from behind: 219, 269-271, 278, and 207 when its record has flag 0x100000 at +0x1C) halfway toward
// the direction to the defender; when the defender faces within a quarter turn of that (its back to
// the strike) it is hit from behind: flags8a 0x02, strike_flags 0x10000, hit_flags 0x800000.
// No Mercy: relative_facing (0x8012265C). Two arguments: no `from_behind` parameter (the reversal is
// always tested); move 61 is not in the reversed list and there is no cage (location 0x400) reversal;
// move 207's flag is read at record +0x1C (No Mercy +0x20); the direction to the defender is the angle
// out of func_8013F880 (No Mercy angle_to); the hit_flags bit is 0x800000 (No Mercy 0x2000000).
void relative_facing(const Wrestler *w, Wrestler *d) {
    d->flags8a &= 0xFFFD;
    s32 m = w->move_num;
    s32 rev;
    if (m < 272) {
        if (m >= 269)
            rev = 1;
        else if (m == 207)
            rev = (mem_u32(w->move + 0x1C) & 0x100000) != 0;
        else
            rev = m == 219;
    } else {
        rev = m == 278;
    }
    s32 base = rev ? angle_add(w->facing, 2048) : w->facing;
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    func_8013F880(&w->point_120, &d->point_120, &rel);
    s32 a;
    std::memcpy(&a, &rel.w, 4);
    s32 diff = func_8013F67C(a, base);  // angle_diff
    s32 mid = angle_add(base, diff / 2);
    if (abs_i(func_8013F67C(d->facing, mid)) < 1024) {
        d->flags8a |= 2;
        d->strike_flags |= 0x10000;
        d->hit_flags |= 0x800000;
    }
}

// N64 0x80135F70: state 0x1A, the strike off the corner's rebound: step 0 move 207 at the corner
// (corner_place by dir) with its style animation; step 1 turns (341 a frame) to the corner table's
// facing (0x80153C30 for a move with record flag 0x100000, else 0x80153C40); step 2 the hit test
// (kind 1), strike_land with 0x8000 on a hit; steps 2-3 flags8a 0x40 in the window of a move with
// record flag 0x4000, then move_event 0x400.
// No Mercy: state_1A_corner_rebound_strike (0x80122B6C). strike_hit_test takes (w, kind) and
// strike_land the target's record (No Mercy (w, 0, kind) and the slot); the move's flags are read at
// record +0x1C (No Mercy +0x20); facing tables and globals at this game's addresses.
void state_1A_corner_rebound_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        corner_place(w, w->dir, 0);
        wrestler_start_move(ctx->self, ctx->self->slot, 207);
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 2);
        ctx->self->state_step++;
        return;
    case 1: {
        u32 t = (mem_u32(w->move + 0x1C) & 0x100000) ? 0x80153C30 : 0x80153C40;  // facings by corner
        if (wrestler_turn_toward(w, mem_s32(t + 4u * (u32)(s32)w->dir), 341, 0))
            ctx->self->state_step++;
        return;
    }
    case 2: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 t = strike_hit_test(ctx->self, 1);
        if (t != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], 0x8000);
        }
        break;
    }
    case 3:
        break;
    default:
        return;
    }
    w = ctx->self;
    if ((mem_u32(w->move + 0x1C) & 0x4000) && !((s32)w->anim_player[9] < w->anim_frame))
        w->flags8a |= 0x40;
    move_event(ctx, 0x400);
}

// N64 0x8013614C: state 0x07, the running strike (shoulder block and kin). Step 0 the move: both with
// flags5c 0x08 at an opponent with flags5c 0x800 and flags86 0x28, or in state 24, 200; at one with
// frame_flags 0x08, 204; else 196 (192 with flags86 0x04); +2 with ctx +0x24 bit 0x8000 (not for
// 204); then step 2. Step 1: the move's follow-up (record +4), facing the opponent (ctx +0x38).
// Step 2: its animation (mode 1); when no wrestler in play has flags8c 0x10, both in a matching place
// (flags5c 0x08 at 0x18, or 0x20 at 0x20), both flags_e9 0x08, the opponent without flags5c 0x200,
// within 200 and faced within 114, flags8c 0x10. Step 3 the hit test (kind 1): strike_land with 0x10
// for 200 / 202, 0x4000 for 204, else 0x08. Then strike_slide, the bounds and the events.
// No Mercy: state_07_running_shoulder_block (0x80122D24). Place tests on flags5c (0x08 both, the
// opponent's 0x800 for No Mercy's flags80 0x20, 0x18 / 0x20 for No Mercy's location 1 / 3 / 4,
// 0x200 for flags80 0x08); flags86 0x28 is read as part of the 32-bit word at +0x58; flags_e9 0x08
// (No Mercy 0x10); the distance and angle in step 2 come from func_8013FB14(&point_120, &o->point_120,
// 200) (true when the distance <= 200.0 in f32) where No Mercy compares w->opp_distance (f64) and
// facing_to_opponent; step 1 faces ctx +0x38 (No Mercy the wrestler's facing_to_opponent);
// strike_hit_test takes (w, kind) and strike_land the target's record.
void state_07_running_shoulder_block(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0: {
        Wrestler *w = ctx->self;
        Wrestler *o = ctx->rec_a;
        s32 move;
        if ((w->flags5c & o->flags5c & 8) &&
            (((o->flags5c & 0x800) && (((u32)o->state_counter << 16 | o->flags86) & 0x28) == 0x28) ||
             o->state == 24))
            move = 200;
        else if ((w->flags5c & o->flags5c & 8) && (o->frame_flags & 8))
            move = 204;
        else
            move = (w->flags86 & 4) ? 192 : 196;
        if (move != 204 && (ctx->in_0a & 0x8000))
            move += 2;
        wrestler_start_move(ctx->self, ctx->slot, move);
        wrestler_set_step(ctx->self, 2);
        return;
    }
    case 1:
        wrestler_start_move(ctx->self, ctx->slot, mem_s16(ctx->self->move + 4));
        ctx->self->facing = ctx->facing_to_opponent;
        ctx->self->state_step++;
        [[fallthrough]];
    case 2: {
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 1);
        s32 i;
        for (i = 0; i < 4; i++)
            if (wf<s16>(&g_wrestlers[i], 0x18) != -1 && (g_wrestlers[i].flags8c & 0x10))
                break;
        if (i == 4) {
            Wrestler *w = ctx->self;
            Wrestler *o = ctx->rec_a;
            bool place = ((w->flags5c & 8) && (o->flags5c & 0x18)) || ((w->flags5c & 0x20) && (o->flags5c & 0x20));
            if (place && (w->flags_e9 & o->flags_e9 & 8) && !(o->flags5c & 0x200)) {
                Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
                if (func_8013FB14(&w->point_120, &o->point_120, 200.0f, &rel)) {
                    s32 angle;
                    std::memcpy(&angle, &rel.w, 4);
                    if (abs_i(func_8013F67C(ctx->self->facing, angle)) < 114)  // angle_diff
                        ctx->self->flags8c |= 0x10;
                }
            }
        }
        ctx->self->state_step++;
        [[fallthrough]];
    }
    case 3: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 t = strike_hit_test(ctx->self, 1);
        if (t != -1) {
            ctx->self->state_step++;
            s32 m = ctx->self->move_num;
            u32 f = (m == 200 || m == 202) ? 0x10u : (m == 204 ? 0x4000u : 0x8u);
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], f);
        }
        [[fallthrough]];
    }
    case 4:
        strike_slide(ctx->self);
        func_80135E90(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8013649C: states 0x1F / 0x20 / 0x21, a strike from the apron (into the ring, down to the
// floor, along the apron). Step 0: the move (218 / 219; 0x21 220, or 221 with flags8a 0x04) and its
// style animation (mode 2). Step 1: the hit test (kinds 17 / 19 / 18), on a hit step 2 and
// strike_land (0x20 / 0x40 / 0x80). Every step: the 2.0 slide, kept in bounds, and the events.
// No Mercy: state_1F_apron_strike (0x80123058). No difference found beyond the call shapes:
// strike_hit_test takes (w, kind) and strike_land the target's record; the state is re-read for each
// pick.
void state_1F_apron_strike(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0: {
        Wrestler *w = ctx->self;
        s32 move;
        if (w->state == 31)
            move = 218;
        else if (w->state == 32)
            move = 219;
        else if (w->state == 33)
            move = (w->flags8a & 4) ? 221 : 220;
        else  // ? the asm leaves a2 unset for any other state (this handler serves only 0x1F-0x21)
            VP_UNPORTED("state_1F_apron_strike: a state other than 0x1F-0x21 (move left unset)");
        wrestler_start_move(ctx->self, ctx->slot, move);
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 2);
        ctx->self->state_step++;
        [[fallthrough]];
    }
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 st = ctx->self->state;
        s32 kind;
        if (st == 31)
            kind = 17;
        else if (st == 32)
            kind = 19;
        else if (st == 33)
            kind = 18;
        else  // ? s1 is the caller's register for any other state
            VP_UNPORTED("state_1F_apron_strike: a state other than 0x1F-0x21 (hit kind left unset)");
        s32 t = strike_hit_test(ctx->self, kind);
        if (t != -1) {
            ctx->self->state_step++;
            st = ctx->self->state;
            u32 f;
            if (st == 31)
                f = 0x20;
            else if (st == 32)
                f = 0x40;
            else if (st == 33)
                f = 0x80;
            else  // ? s2 is the caller's register for any other state
                VP_UNPORTED("state_1F_apron_strike: a state other than 0x1F-0x21 (strike flags left unset)");
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], f);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(ctx->self, 2.0f);
        keep_in_bounds_self(ctx->self, 2.0f, 0, 14);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801366F0: the A / B action start (state 0x22). Step 0 clears the input history; step 1
// walks (walk_step mode 0) and turns toward the opponent unless flags8a 0x80 (cleared once the
// animation has run out) or on the apron (flags5c 0x10), then reads the press kind: press_kind 0x0C
// == 0x04 becomes 0x53 (step 1); held, across the ropes on the apron, 0x27 with a weapon, 0x2E at an
// opponent with flags5c 0x10 in the same ring zone (from flags5c 0x20, within 150, facing the zone's
// side within 1024), else the strong strike 0x23; a tap: across the ropes on the apron, 0x26 with a
// weapon, 0x2D (as 0x2E), 0xAD (flags5c 0x20 at 0x40, within 140), 0xAC (0x40 at 0x20, within 160),
// 0x24 at a runner (flags5c 0x800) sharing a place bit of 0x68 coming back head-on (facings 1537+
// apart), 0x2B / 0x2C at one with frame_flags 0x01 / 0x08 both with flags5c 0x08 within 180; else
// the weak strike (move 172 / 174 by distance 100, + 1 with press_kind 0x20) with its style
// animation, mode 3 (step 2). Step 2: the hit test (kind 1, strike_land 1 on a hit, step 3); steps
// 2-3 the slide (2.0), bounds and move_event.
// No Mercy: state_22_strike (0x80123288). walk_step mode 0 with ctx +0x30 as its f32 (No Mercy mode
// 2); turns and distances use ctx +0x38 / +0x30 (No Mercy the wrestler's); the A-without-B test reads
// the 32-bit word at +0x6C; held: 0x2E before the strong strike (No Mercy has none); tap: no cage
// state (No Mercy 0xC9), 0x2D / 0xAD / 0xAC by flags5c places where No Mercy has only 0xBF (raised
// place at the floor, 160), the runner test is flags5c 0x800 and shared bits 0x68 (No Mercy flags80
// 0x20, 0x3C5), the slumped / upside-down tests need flags5c 0x08 on both; step 2 has no turn toward
// the opponent before the hit window (No Mercy 22 / 11 a frame); strike_hit_test takes (w, kind) and
// strike_land the target's record.
void state_22_strike(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        input_history_clear(ctx->slot);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        Wrestler *w = ctx->self;
        u16 f8a = w->flags8a;
        bool walk = true;
        if (f8a & 0x80) {
            if (!(w->anim_frames_left > 0))
                w->flags8a = f8a & 0xFF7F;
            if (ctx->self->flags8a & 0x80)
                walk = false;
        }
        if (walk && !(ctx->self->flags5c & 0x10)) {
            walk_step(ctx, ctx->buttons, 0, ctx->opp_distance);
            wrestler_turn_toward(ctx->self, ctx->facing_to_opponent, 341, 512);
        }
        input_press_kind(ctx->slot, &ctx->self->press_kind);
        w = ctx->self;
        u8 pk = w->press_kind;
        if (!(pk & 3))
            return;
        // ? read as the 32-bit word at +0x6C (ground_side, frame_flags, press_kind, flags_ee): bits
        // 0xC00 are press_kind 0x0C.
        u32 word6c = (u32)w->ground_side << 24 | (u32)w->frame_flags << 16 | (u32)w->press_kind << 8 | w->flags_ee;
        if ((word6c & 0xC00) == 0x400) {
            wrestler_set_state_now(w, 83);  // 0x53 (No Mercy's GrappleAttempt here)
            ctx->self->state_step = 1;
            return;
        }
        if (pk & 1) {  // held
            u16 loc = w->flags5c;
            if (loc & 0x10) {  // on the apron
                strike_across_ropes(ctx);
                return;
            }
            if (w->flags_ef & 1) {  // holding a weapon
                wrestler_set_state_now(w, 39);  // 0x27 (No Mercy's WeaponSwingHard)
                return;
            }
            Wrestler *o = ctx->rec_a;
            if ((loc & 0x20) && (o->flags5c & 0x10) && w->ring_zone == o->ring_zone &&
                (f64)ctx->opp_distance < 150.0 &&
                abs_i(func_8013F67C(mem_s32(0x80153C20 + 4 * (s32)w->ring_zone), ctx->facing_to_opponent)) < 1024) {
                wrestler_set_state_now(w, 46);  // 0x2E (no No Mercy counterpart lined up)
                return;
            }
            wrestler_set_state_now(w, 35);  // 0x23 strong strike
            return;
        }
        u16 loc = w->flags5c;
        if (loc & 0x10) {  // on the apron
            strike_across_ropes(ctx);
            return;
        }
        if (w->flags_ef & 1) {  // holding a weapon
            wrestler_set_state_now(w, 38);  // 0x26 (No Mercy's WeaponSwingLight)
            return;
        }
        if (loc & 0x20) {
            Wrestler *o = ctx->rec_a;
            if ((o->flags5c & 0x10) && w->ring_zone == o->ring_zone && (f64)ctx->opp_distance < 150.0 &&
                abs_i(func_8013F67C(mem_s32(0x80153C20 + 4 * (s32)w->ring_zone), ctx->facing_to_opponent)) < 1024) {
                wrestler_set_state_now(w, 45);  // 0x2D (no No Mercy counterpart lined up)
                return;
            }
            if ((ctx->self->flags5c & 0x20) && (ctx->rec_a->flags5c & 0x40) && (f64)ctx->opp_distance < 140.0 &&
                abs_i(func_8013F67C(ctx->facing_to_opponent, ctx->self->facing)) < 1024) {
                wrestler_set_state_now(ctx->self, 173);  // 0xAD (No Mercy's StrikeAtOpponentOnCageWall, by alignment)
                return;
            }
        }
        if ((ctx->self->flags5c & 0x40) && (ctx->rec_a->flags5c & 0x20) && (f64)ctx->opp_distance < 160.0 &&
            abs_i(func_8013F67C(ctx->facing_to_opponent, ctx->self->facing)) < 1024) {
            wrestler_set_state_now(ctx->self, 172);  // 0xAC (No Mercy's StrikeFromRaisedPlaceAtFloor, by alignment)
            return;
        }
        {
            Wrestler *o = ctx->rec_a;
            if ((o->flags5c & 0x800) && (ctx->self->flags5c & o->flags5c & 0x68) &&
                !(abs_i(func_8013F67C(ctx->self->facing, o->facing)) < 1537)) {
                wrestler_set_state_now(ctx->self, 36);  // 0x24 strike at a whipped runner coming back
                return;
            }
        }
        if ((ctx->rec_a->frame_flags & 1) && (ctx->self->flags5c & ctx->rec_a->flags5c & 8) &&
            (f64)ctx->opp_distance < 180.0) {
            wrestler_set_state_now(ctx->self, 43);  // 0x2B strike at an opponent slumped in the corner
            return;
        }
        if ((ctx->rec_a->frame_flags & 8) && (ctx->self->flags5c & ctx->rec_a->flags5c & 8) &&
            (f64)ctx->opp_distance < 180.0) {
            wrestler_set_state_now(ctx->self, 44);  // 0x2C strike at an opponent held upside down
            return;
        }
        s32 move = ((f64)ctx->opp_distance < 100.0) ? 172 : 174;
        wrestler_start_move(ctx->self, ctx->slot, move + ((ctx->self->press_kind & 0x20) != 0));
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 3);
        ctx->self->state_step++;
        return;
    }
    case 2: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 t = strike_hit_test(ctx->self, 1);
        if (t != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], 1);
        }
        [[fallthrough]];
    }
    case 3:
        wrestler_slide(ctx->self, 2.0f);
        func_80135E90(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80136D04: the strong strike (state 0x23): step 0 picks the move (190 with press_kind 0x10,
// 188 with 0x20, else 186) and goes to step 2; step 1 (the counter-strike) uses the move's follow-up
// (record +4); step 2 starts the style animation (mode 3) and runs on into step 3: the hit test
// (kind 1, strike_land with flags 2), then (and step 4) strike_slide, the bounds and move_event.
// No Mercy: state_23_strong_strike (0x801237A4). Step 3 has no turn toward the opponent before the
// hit window (No Mercy 22 / 11 a frame); strike_hit_test takes (w, kind) and strike_land the target's
// record.
void state_23_strong_strike(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0: {
        u8 pk = ctx->self->press_kind;
        s32 move;
        if (pk & 0x10)
            move = 190;
        else if (pk & 0x20)
            move = 188;
        else
            move = 186;
        wrestler_start_move(ctx->self, ctx->slot, move);
        wrestler_set_step(ctx->self, 2);
        return;
    }
    case 1:
        wrestler_start_move(ctx->self, ctx->slot, mem_s16(ctx->self->move + 4));
        ctx->self->state_step++;
        [[fallthrough]];
    case 2:
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 3);
        ctx->self->state_step++;
        [[fallthrough]];
    case 3: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 t = strike_hit_test(ctx->self, 1);
        if (t != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], 2);
        }
        [[fallthrough]];
    }
    case 4:
        strike_slide(ctx->self);
        func_80135E90(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80136E8C: state 0x24, the strike at a whipped opponent coming back (move 205), flags8a
// 0x6000 throughout: step 0 the move and its style animation (mode 3); step 1 the hit test (kind 1;
// a hit lands with strike flags 0x04, step 2); steps 1-2 the slide (4.0), bounds and the events.
// No Mercy: state_24 (0x8012394C). No difference found beyond the call shapes: strike_hit_test takes
// (w, kind) and strike_land the target's record.
void state_24(WrestlerCtx *ctx) {
    ctx->self->flags8a |= 0x6000;
    switch (ctx->self->state_step) {
    case 0:
        wrestler_start_move(ctx->self, ctx->self->slot, 205);
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 3);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 t = strike_hit_test(ctx->self, 1);
        if (t != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], 4);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(ctx->self, 4.0f);
        func_80135E90(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80137930: state 0x2B, the strike at an opponent slumped in the corner: step 0 move 0xB0
// (0xB1 with press_kind 0x20) and its style animation (mode 3); step 1 the hit test (kind 21),
// strike_land with 0x1000 on a hit (step 2); steps 1-2 the slide (2.0), bounds and the events.
// No Mercy: state_2B (0x801244C0). No difference found beyond the call shapes: strike_hit_test takes
// (w, kind) and strike_land the target's record.
void state_2B(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        wrestler_start_move(ctx->self, ctx->slot, ((ctx->self->press_kind & 0x20) ? 0xB1 : 0) | 0xB0);
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 3);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 t = strike_hit_test(ctx->self, 21);
        if (t != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], 0x1000);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(ctx->self, 2.0f);
        func_80135E90(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80137A84: state 0x2C, the strike at an opponent held upside down: step 0 move 0xB2 (0xB3
// with press_kind 0x20) and its style animation (mode 3); step 1 the hit test (kind 22), strike_land
// with 0x2000 on a hit (step 2); steps 1-2 the slide (2.0), bounds and the events.
// No Mercy: state_2C_strike_held_upside_down (0x801245F0). No difference found beyond the call
// shapes: strike_hit_test takes (w, kind) and strike_land the target's record.
void state_2C_strike_held_upside_down(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        wrestler_start_move(ctx->self, ctx->slot, ((ctx->self->press_kind & 0x20) ? 0xB3 : 0) | 0xB2);
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 3);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 t = strike_hit_test(ctx->self, 22);
        if (t != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], 0x2000);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(ctx->self, 2.0f);
        func_80135E90(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80137F50: knocked down by a strike (state 0x30). Step 0: the damage (func_801256C4, unless
// hit_flags 0x80000), then the fall animation: a weapon hit (strike_flags 0x800) by the attacker's
// (rec_c) move number: 87 / 256 / 257 / 263 / 268 / 271-273 / 275 / 278-281 set hit bit 0x20000 and
// fall 7921 (bit 0x200000, record flag 0x40) or 7872 (bit 0x100000); 265 / 266 fall 7921 with
// 0x220000; 261 / 262 / 264 / 269 / 274, or a 1-in-100 chance with flags5c 0x08, go to 0x38 with hit
// bits 0x190000; the fall is mode 3, + 1 with hit bit 0x800000. Else hit_flags 0x40000 picks by the
// move's reaction (record +0x11: 7838 / 7840 / 7842 / 7844 / 7878 / 7846 for 0-5), 0x20040
// strike_reaction_anim, 0x8000 the fall 7893 + 2 * record +0x17, 0x80 its 7923 variant, 0x20 7264,
// 0x4 7264 (with 0x8 also bit 0x800000 flipped), 0x10 chance_roll 19 (7264 / 7262), 0x1 chance_roll
// 20 (7309 / 7308), 0x2 7309, 0x100 7924, 0x200 the apron fall 8165 (facing along the side, placed
// on the line, mode 2), 0x1C00 state 0x79; mode 2 with bits 0x13, else 3, + 1 for bit 0x800000
// without bits 0x201C3. Step 1: past 3/4 of the player's frames when lying, flags8a 0x2000;
// animation 7308 sets frame_flags 0x08, 7262-7263 frame_flags 0x01, 7878-7879 / 7895-7896 flags8c
// 0x20; without bits 0x13 the slide (4.0) and the bounds; pushed with flags5c 0x48, hit bits 0x281C0,
// in the first 5 frames and func_80133834, state 0x79; then move_event 0x200.
// No Mercy: state_2D_knocked_down (0x80124AE4). The damage call is func_801256C4(rec_c, rec_c, w)
// (No Mercy apply_damage(rec_c, w)); weapon moves 61 / 75 are not in the first group and 87 is; the
// knockback chance tests flags5c 0x08 (No Mercy location 1); the reaction switch has a case 0 (7838)
// and leaves the animation unset out of 0-5 (No Mercy default 12531); the move record and the hit
// move are read through rec_c->move (+0x11, +0x17) where No Mercy reads w->hit_move; the bit flipped
// and added for a front hit is 0x800000 (No Mercy 0x2000000); no wall fall (No Mercy hit bit
// 0x8000000, 12868 with the zone's sound); no cage check (g_match_type 0x10000) before the over-the-
// rope knockdown; the knockdown direction test is func_80133834(w, bounds result) (No Mercy
// knockdown_dir_from_zone(w)); animation ids and state numbers are this game's.
void state_30_knocked_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        if (!(w->hit_flags & 0x80000))
            func_801256C4(ctx->rec_c, ctx->rec_c, w);  // the damage (No Mercy apply_damage)
        // ? the asm never sets s0 on the paths that fall through without picking an animation (a
        // weapon move outside the lists, a reaction out of 0-5): it is the dispatcher's s0, the
        // WrestlerCtx address 0x8015D970 (wrestler_update 0x800F3A00).
        s32 anim = (s32)0x8015D970u;
        w = ctx->self;
        if (w->strike_flags & 0x800) {
            s32 m = ctx->rec_c->move_num;
            s32 kind = 2;  // none of the lists: keep s0
            if (m == 87 || m == 256 || m == 257 || m == 263 || m == 268 || (m >= 271 && m <= 273) ||
                m == 275 || (m >= 278 && m <= 281))
                kind = 0;
            else if (m == 265 || m == 266)
                kind = 1;
            else if (m == 261 || m == 262 || m == 264 || m == 269 || m == 274)
                kind = 3;
            if (kind == 0) {
                ctx->self->hit_flags |= 0x20000;
                if (mem_u32(ctx->rec_c->move + 0x1C) & 0x40) {
                    anim = 7921;
                    ctx->self->hit_flags |= 0x200000;
                } else {
                    anim = 7872;
                    ctx->self->hit_flags |= 0x100000;
                }
            } else if (kind == 1) {
                anim = 7921;
                w->hit_flags |= 0x220000;
            }
            if (kind == 3 || ((ctx->self->flags5c & 8) && chance_check(100))) {
                ctx->self->hit_flags |= 0x190000;
                wrestler_set_state_now(ctx->self, 56);  // 0x38 (No Mercy's KnockedBack here)
                return;
            }
            w = ctx->self;
            wrestler_set_anim(w, anim + (s32)((w->hit_flags >> 23) & 1), 3);
            ctx->self->state_step++;
            return;
        }
        if (w->hit_flags & 0x40000) {
            switch ((u32)(s32)mem_s8(ctx->rec_c->move + 0x11)) {  // the move's reaction
            case 0: anim = 7838; break;
            case 1: anim = 7840; break;
            case 2: anim = 7842; break;
            case 3: anim = 7844; break;
            case 4: anim = 7878; break;
            case 5: anim = 7846; break;
            default: break;  // ? anim keeps s0
            }
        }
        if (ctx->self->hit_flags & 0x20040)
            // ? a1 (strike_reaction_anim's fallback) is not set: it is what func_801256C4 left in a1,
            // or the dispatcher's a1 when the damage was skipped. The fallback is returned only when
            // none of hit bits 0x100000 / 0x200000 / 0x400000 are set.
            anim = strike_reaction_anim(ctx->self, 0);
        w = ctx->self;
        u32 h = w->hit_flags;
        if (h & 0x8000)
            anim = 2 * (s32)mem_s8(ctx->rec_c->move + 0x17) + 7893;
        if (h & 0x80)
            anim = (s32)mem_s8(ctx->rec_c->move + 0x17) + 7923;
        if (h & 0x20)
            anim = 7264;
        if (h & 4) {
            anim = 7264;  // set in the delay slot of the bit-8 test: bit 4 alone is enough
            if (h & 8) {
                if (h & 0x800000)
                    w->hit_flags = h & 0xFF7FFFFFu;
                else
                    w->hit_flags = h | 0x800000;
            }
        }
        if (ctx->self->hit_flags & 0x10)
            anim = chance_roll(ctx->self, nullptr, 19) ? 7264 : 7262;
        if (ctx->self->hit_flags & 1)
            anim = chance_roll(ctx->self, nullptr, 20) ? 7309 : 7308;
        w = ctx->self;
        h = w->hit_flags;
        if (h & 2)
            anim = 7309;
        if (h & 0x100)
            anim = 7924;
        if (h & 0x200) {
            w->facing = mem_s32(0x80153C20 + 4 * (s32)w->ring_zone);  // facing along the side
            apron_line_pos(ctx->self, &ctx->self->pos);
            wrestler_set_anim(ctx->self, 8165, 2);
            ctx->self->state_step++;
            return;
        }
        if (h & 0x1C00) {
            wrestler_set_state_now(w, 121);  // 0x79 (No Mercy's KnockedOverTopRope here)
            return;
        }
        if (!(h & 0x201C3))
            anim += (s32)((h >> 23) & 1);
        wrestler_set_anim(w, anim, (h & 0x13) ? 2 : 3);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        if (pose_lying(w)) {
            Wrestler *s = ctx->self;
            s32 lim = (s32)((f64)(s32)s->anim_player[4] * 0.75);  // the player's frame count
            if (!(s->anim_frame < lim))
                s->flags8a |= 0x2000;
        }
        if (ctx->self->anim_id == 7308)
            ctx->self->frame_flags |= 8;
        if ((u32)((u16)ctx->self->anim_id - 7262) < 2)
            ctx->self->frame_flags |= 1;
        u16 id = (u16)ctx->self->anim_id;
        if ((u32)(id - 7878) < 2 || (u32)(id - 7895) < 2)
            ctx->self->flags8c |= 0x20;
        if (!(ctx->self->hit_flags & 0x13)) {
            wrestler_slide(ctx->self, 4.0f);
            if (!(ctx->self->hit_flags & 0x13)) {
                u16 r = (u16)keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
                if (r != 0) {
                    Wrestler *s = ctx->self;
                    if ((s->flags5c & 0x48) && (s->hit_flags & 0x281C0) && s->anim_frame < 5 &&
                        func_80133834(s, r)) {
                        wrestler_set_state_now(ctx->self, 121);  // 0x79 (No Mercy's KnockedOverTopRope here)
                        return;
                    }
                }
            }
        }
        move_event(ctx, 512);
        return;
    }
    default:
        return;
    }
}

// N64 0x80138504: the fall animation for the hit's reaction bits (hit_flags 0x100000 / 0x200000 /
// 0x400000): struck from behind (0x800000) 7873 / 7875 / 7877, the highest bit winning; else
// 7874 / 7876 / 7872, where 0x100000 (7872) wins over the others and 0x400000 over 0x200000.
// `fallback` (the caller's a1) when no bit is set. + 8 below 100 health.
// No Mercy: strike_reaction_anim (0x801250C4). Three reaction bits (0x100000-0x400000) where No Mercy
// has five (to 0x1000000); the from-behind bit is 0x800000 (No Mercy 0x2000000); the animations are
// 7872-7877 (+ 8 when hurt) where No Mercy's are 12565-12574 (+ 14); and in the front branch the
// bits are tested 0x200000, 0x400000, 0x100000, so 0x100000 wins (No Mercy: the highest wins in both).
s32 strike_reaction_anim(const Wrestler *w, s32 fallback) {
    u32 h = w->hit_flags;
    s32 a = fallback;
    if (h & 0x800000) {  // struck from behind
        if (h & 0x100000) a = 7873;
        if (h & 0x200000) a = 7875;
        if (h & 0x400000) a = 7877;
    } else {
        if (h & 0x200000) a = 7874;
        if (h & 0x400000) a = 7876;
        if (h & 0x100000) a = 7872;
    }
    if (w->health < 100)
        a += 8;
    return a;
}

// N64 0x8013E4E8: the strike's forward push against the other bodies: wrestler_move_step by 2.0
// up to the animation's hold frame (anim_player[9]); past it 4.0, with flags8a 0x6000 while the
// end pose (anim_player[7]) is 18-47 or 2.
// No Mercy: strike_slide (0x8012C0D8). The lying end poses are 18-47 (No Mercy 20-47). The original
// leaves wrestler_move_step's return in v0; No Mercy's port is void, kept so here.
void strike_slide(Wrestler *w) {
    f32 scale;
    if (!((s32)w->anim_player[9] < w->anim_frame)) {  // up to the hold frame
        scale = 2.0f;
    } else {
        scale = 4.0f;
        u8 pose = w->anim_player[7];  // the end pose
        if ((u32)(pose - 18) < 30 || pose == 2)
            w->flags8a |= 0x6000;
    }
    wrestler_move_step(w, scale, 0, -1, 1);
}

// N64 0x8013F580: the ring side an angle (4096 a turn) points at: ((angle + 4608) >> 10) & 3.
// No Mercy: angle_to_side (0x8012E1B4). No difference found.
s32 angle_to_side(s32 angle) {
    s32 v = angle + 4608;
    if (v < 0)
        v += 1023;
    return (v >> 10) & 3;
}

// N64 0x80141514: whether `w`'s animation is in the turn list at 0x80154300 (s16, 0 ended): when
// it is, *angle gets its facing plus the animation's turn (the s32 at anim_player +0..3), else its
// facing. Returns 1 when found. `angle` may be null.
// No Mercy: dazed_turn_target (0x801301F4). No difference found (the list is at 0x80154300 here).
s32 dazed_turn_target(const Wrestler *w, s32 *angle) {
    for (u32 a = 0x80154300;; a += 2) {
        s16 v = mem_s16(a);
        if (v == 0) {
            if (angle)
                *angle = w->facing;
            return 0;
        }
        if (v == w->anim_id) {
            if (angle) {
                u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
                           (u32)w->anim_player[2] << 8 | w->anim_player[3];
                *angle = angle_add(w->facing, (s32)turn);
            }
            return 1;
        }
    }
}

// N64 0x80143EB0: clears the second entry of the slot's held / pressed histories (input entry
// 0x8016C058 + 56 x slot: +0x02, +0x16), so a press is not read twice by input_press_kind.
// No Mercy: input_history_clear (0x80132AC0). No difference found (entries at 0x8016C058 here).
void input_history_clear(s32 slot) {
    u32 in = 0x8016C058 + 56 * slot;  // the input entry (No Mercy's g_input[slot], same layout)
    mem_w16(in + 0x02, 0);            // held_hist[1]
    mem_w16(in + 0x16, 0);            // pressed_hist[1]
}

// N64 0x80143ED8: how A / B was pressed, from the slot's button history (input entry 0x8016C058 +
// 56 x slot): *out = 0x01 held through the last 8 entries (a hold; 0x10 with both A and B), or 0x02
// pressed recently (a tap, from entries 1-9), with 0x04 for A, 0x08 for B and 0x20 when a d-pad
// direction was held with it. Held but not for 8 entries: 0.
// No Mercy: input_press_kind (0x80132AE8). No difference found (entries at 0x8016C058 here).
void input_press_kind(s32 slot, u8 *out) {
    u32 in = 0x8016C058 + 56 * slot;  // +0x00 held_hist[10], +0x28 held (No Mercy's InputSlot)
    *out = 0;
    if (mem_u16(in + 0x28) & 0xC000) {
        s32 n = 0;
        while (n < 8 && (mem_u16(in + 2 * n) & 0xC000))
            n++;
        if (n < 8)
            return;
        *out |= 1;
        if ((mem_u16(in + 0x28) & 0xC000) == 0xC000)
            *out |= 0x10;
        if (mem_u16(in + 0x28) & 0x8000)
            *out |= 4;
        if (mem_u16(in + 0x28) & 0x4000)
            *out |= 8;
        if (mem_u16(in + 0x28) & 0xF00)
            *out |= 0x20;
        return;
    }
    *out = 2;
    for (s32 n = 1; n < 10; n++) {
        u16 h = mem_u16(in + 2 * n);
        if (!(h & 0xC000))
            continue;
        if (h & 0x8000)
            *out |= 4;
        if (h & 0x4000)
            *out |= 8;
        if (h & 0xF00)
            *out |= 0x20;
        return;
    }
}

// N64 0x80144414: the timed-press tracker (A, R, L; per slot a frame counter at 0x8016BEB0 and bits
// at 0x8016BEB8, s16 / u16 by slot). Op 0 clears bit 0x01 ("checked this frame"). Op 1 records the
// frame's buttons: a new press of A / R / L restarts the counter with its bit (0x04 A, 0x08 R, 0x10
// L), a held one counts it up, none held clears the bits; then 0x01 and a state bit are added (0x100
// in 0x36, 0x20 / 0x40 in 0x35 by step 1 or not, 0x80 in 0x38). Ops 2 / 3 / 4: R / L / A recorded and
// held for fewer than 3 frames; then, unless the wrestler has flags_e9 0x01 and when bit 0x01 is set,
// chance_roll of kind 15-18 by the state bit decides.
// No Mercy: timed_press_check (0x80132FFC). The chance_roll kinds are 15 / 16 / 17 / 18 for the state
// bits 0x20 / 0x40 / 0x80 / 0x100 (No Mercy 12-15); the states giving the bits are 0x36 / 0x35 /
// 0x38; the tables are at 0x8016BEB0 / 0x8016BEB8.
s32 timed_press_check(Wrestler *w, u16 held, u16 pressed, s32 op) {
    u32 cnt = 0x8016BEB0 + 2 * (s32)w->slot;   // frames the recorded button has been held (No Mercy 0x80159450)
    u32 bits = 0x8016BEB8 + 2 * (s32)w->slot;  // the recorded button and state bits (No Mercy 0x80159458)
    s32 hit = 0;
    switch ((u32)op < 5 ? op : -1) {
    case 0:
        mem_w16(bits, mem_u16(bits) & 0xFFFE);
        break;
    case 1: {
        if (pressed & 0x8030) {
            mem_w16(cnt, 0);
            u16 b;
            if (pressed & 0x10)
                b = 8;   // R
            else if (pressed & 0x20)
                b = 16;  // L
            else
                b = 4;   // A
            mem_w16(bits, b);
        }
        if (held & 0x8030) {
            s32 up = 0;
            if ((held & 0x10) && (mem_u16(bits) & 8))
                up = 1;
            else if ((held & 0x20) && (mem_u16(bits) & 0x10))
                up = 1;
            else if ((held & 0x8000) && (mem_u16(bits) & 4))
                up = 1;
            if (up)
                mem_w16(cnt, (u16)(mem_u16(cnt) + 1));
        } else {
            mem_w16(bits, 0);
        }
        mem_w16(bits, mem_u16(bits) | 1);
        u16 st = 0;
        if (w->state == 54)  // 0x36 (No Mercy's OffBalance here)
            st = 256;
        else if (w->state == 53)  // 0x35 (No Mercy's Dazed here)
            st = (w->state_step == 1) ? 32 : 64;
        else if (w->state == 56)  // 0x38 (No Mercy's KnockedBack here)
            st = 128;
        mem_w16(bits, mem_u16(bits) | st);
        break;
    }
    case 2:  // R
        if ((mem_u16(bits) & 8) && mem_s16(cnt) < 3)
            hit = 2;
        break;
    case 3:  // L
        if ((mem_u16(bits) & 0x10) && mem_s16(cnt) < 3)
            hit = 2;
        break;
    case 4:  // A
        if ((mem_u16(bits) & 4) && mem_s16(cnt) < 3)
            hit = 2;
        break;
    default:
        break;
    }
    if (w->flags_e9 & 1)
        return 0;
    if (hit == 0)
        return 0;
    u16 b = mem_u16(bits);
    if (!(b & 1))
        return 0;
    s32 kind = 0;
    s32 have_kind = 0;
    if (b & 0x20) { kind = 15; have_kind = 1; }
    if (b & 0x40) { kind = 16; have_kind = 1; }
    if (b & 0x80) { kind = 17; have_kind = 1; }
    if (b & 0x100) { kind = 18; have_kind = 1; }
    // ? With none of the state bits set the original passes t1 as its caller left it (t1 is never
    // set in this function; No Mercy is the same, and its port assumed 12).
    if (!have_kind)
        VP_UNPORTED("chance_roll kind: t1 left by the caller (no state bit set)");
    return chance_roll(w, nullptr, kind) ? 1 : 0;
}

// N64 0x8014ED54: B held (ctx->buttons 0x4000) from standing. In the ring-type places (flags5c
// 0x68) shared with the opponent: an opponent with flags5c 0x200 (downed) within 100 and faced
// within 341 gives 40 (with a weapon, flags_ef 0x01) or 106; an opponent whose +0x72 has 0x01 and
// not 0x10, within 120 and faced within 512, gives 41; else the strike 34 (flags8a 0x80 when coming
// from state 27). On the apron (flags5c 0x10) the strike across the ropes. Returns 1 when it acted.
// No Mercy: input_cup_opponent (0x8013E4C4). The place masks are 0x68 / 0x10 (No Mercy 0x3C5 / 2);
// the downed test is flags5c 0x200 (No Mercy flags80 0x08); the downed reach is 100.0 (No Mercy
// 120.0); the no-weapon ground attack is state 106 (No Mercy 97); the second check tests the
// opponent's byte +0x72 for 0x01 set and 0x10 clear, and before the reach check (No Mercy:
// stay_flags 0x05 or flags80 0x40 without 0x200, after the reach and facing checks); no cage branch
// (No Mercy: up on the cage, 204 at an opponent in the ring).
s32 input_cup_opponent(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->flags8a &= 0xFF7F;
    if (!(ctx->buttons & 0x4000))
        return 0;
    u16 loc = w->flags5c;
    if (loc & 0x68) {
        s32 state;
        Wrestler *a = ctx->rec_a;
        if (loc & a->flags5c & 0x68) {  // in the same kind of place as the opponent
            s32 angle;
            if (a->flags5c & 0x200) {  // the opponent is down
                if (running_ground_attack_check(ctx->self, ctx->rec_a, 100.0f, &angle, 0)) {
                    dazed_turn_target(ctx->rec_a, nullptr);
                    angle = abs_i(func_8013F67C(ctx->self->facing, angle));
                    if (angle < 341) {
                        state = (ctx->self->flags_ef & 1) ? 40 : 106;  // with a weapon : the ground attack
                        wrestler_set_state_now(ctx->self, state);
                        return 1;
                    }
                }
            }
            Wrestler *o = ctx->rec_a;
            if (ctx->self->flags5c & o->flags5c & 0x68) {
                u8 f = wf<u8>(o, 0x72);  // ? the opponent's +0x72 (No Mercy's stay_flags 0x05 test here)
                if ((f & 1) && !(f & 0x10)) {
                    if (running_ground_attack_check(ctx->self, ctx->rec_a, 120.0f, &angle, 1)) {
                        angle = abs_i(func_8013F67C(angle, ctx->self->facing));
                        if (angle < 512) {
                            wrestler_set_state_now(ctx->self, 41);  // No Mercy's BreakUpPinOrHold number
                            return 1;
                        }
                    }
                }
            }
        }
        Wrestler *s = ctx->self;
        if (s->state == 27)  // 0x1B, taunt
            s->flags8a |= 0x80;
        wrestler_set_state_now(ctx->self, 34);  // the strike
        return 1;
    }
    if (loc & 0x10) {  // on the apron
        strike_across_ropes(ctx);
        return 1;
    }
    return 0;
}

// N64 0x8014EF0C: B on the apron: the d-pad toward the ring (u16 table 0x80153C58 by ring_zone)
// gives 31, away (0x80153C50) 32; else by the opponent's place (flags5c): 0x08 (in the ring) 31,
// 0x20 32, 0x10 / 0x40 the strike over the ropes 33 (flags8a 0x04 when the opponent is not to the
// positive side of the facing), anything else nothing.
// No Mercy: strike_across_ropes (0x8013E6C0). The opponent's place masks are 0x08 / 0x20 / 0x50
// (No Mercy location 1 / 0x3C4 / 2); the tables are at 0x80153C58 / 0x80153C50 and indexed by the
// signed ring_zone.
void strike_across_ropes(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    s32 z = w->ring_zone;
    u16 buttons = ctx->buttons;
    s32 state;
    if (mem_u16(0x80153C58 + 2 * z) & buttons) {         // toward the ring (No Mercy 0x8014D220)
        state = 31;
    } else if (mem_u16(0x80153C50 + 2 * z) & buttons) {  // away from it (No Mercy 0x8014D218)
        state = 32;
    } else {
        u16 ol = ctx->rec_a->flags5c;
        if (ol & 8) {
            state = 31;
        } else if (ol & 0x20) {
            state = 32;
        } else if (ol & 0x50) {
            w->flags8a &= 0xFFFB;
            if (func_8013F67C(ctx->self->facing, ctx->facing_to_opponent) <= 0)
                ctx->self->flags8a |= 4;
            w = ctx->self;
            state = 33;
        } else {
            return;
        }
    }
    wrestler_set_state_now(w, state);
}

// N64 0x800F51F8: the technical knockout stagger (state 0x31). Every frame the bounds (scale 2,
// joints 0xFFFFE). Step 0 the stagger (7899 with +0x66 0x04, else 7900 + 2 x the attacker's move
// class through 0x801523FC with strike_flags 0x0A, + 1 with flags8a 0x02; +0x66 0x08 skips to
// step 2); step 1 at its end anim_end_apply / pose_is_lying; step 2 lies down (end pose table
// 0x801542D8, flags5c 0x01); step 3 the point loss (apply_damage kind 1 under rule 0x10000) or
// spirit_update 4, then 7908 / 7909 (flags8a bit 0); step 4 at its end 7910 / 7911, the stagger
// count +0x310 + 1 and the count: under rule 0x10000 (not flags5c 0x40) func_80125B08(w, 0, 8)
// frames with a visible ten-count (aux_timer / 30, hud_countout_number; 10 ends it), else 60
// frames with state_counter bit 0 (always, or on a 500 chance with +0x66 0x40). Step 5 counts
// down: under the rule each C / A / B press (0xC030) takes a frame off and below 0 sets +0x66 0x10;
// else with state_counter bit 0 a press rolls chance_roll 7 for +0x66 0x10. At the end +0x66 0x10
// is also set out of the ring (flags5c 0x60 without rule 0x100), without flags_e9 0x08, under the
// rule with 0x80175791 & 0x48 or flags5c 0x40, else when func_800FB8A8 says so; +0x66 & 0xB0 then
// rises (7914 / 7915, step 7), else fails (7912 / 7913, step 6). Step 6: the bell sound two frames
// before the animation's last frame (anim_player +4), end_flags 0x40 (0x440 under the rule) on its
// last frame; steps 6 / 7 end through move_event 0x200.
// No Mercy: state_2E_tko_check (0x800E7778). The step-5 count is new under rule 0x10000 (the press
// takes frames off the count, the ten-count on the HUD, func_80125B08 for its length, the point
// loss at step 3 instead of spirit_update); the stay-in bit is +0x66 0x10 for every reason and the
// rise test is & 0xB0 (No Mercy: 0x40 from match_can_interrupt and the rise test 0x10 alone); the
// chance_check 500 is gated by +0x66 0x40 (No Mercy 0x20); the stop step has no rule 0x80000
// fall_count_add and no flags8c 0x800: the bell is timed on anim_player +4 - 2 (No Mercy
// anim_frames_left == 2) and end_flags gets 0x440 under rule 0x10000; step 1 inlines the step
// advance (step + 1, flags88 0x01).
void state_31_tko_check(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
    Wrestler *w = ctx->self;
    u16 &tko = wf<u16>(w, 0x66);  // the TKO bits (No Mercy's tko_flags)
    switch (w->state_step) {
    case 0: {
        if (tko & 8) {
            wrestler_set_step(w, 2);
            return;
        }
        s32 anim;
        if (tko & 4) {
            anim = 7899;
        } else {
            anim = 7900;
            if (w->strike_flags & 0xA)
                anim = 2 * mem_s8(0x801523FC + (u32)(s32)mem_s8(ctx->rec_c->move + 17)) + 7900;
            anim += (w->flags8a & 2) ? 1 : 0;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        pose_is_lying(w);
        w->state_step = (s16)(w->state_step + 1);  // wrestler_set_step(w, -1) inlined
        w->flags88 |= 1;
        return;
    case 2:
        w->flags5c |= 1;
        wrestler_set_anim(w, mem_s16(0x801542D8 + 2u * (u32)(s32)(s8)w->end_pose), 1);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 3:
        if (g_match_rules & 0x10000) {
            // the point rule: a down costs points (not once the match is decided, 0x80175791 & 0x0C,
            // nor with flags5c 0x40)
            if (!(mem_u8(0x80175791) & 0xC) && !(w->flags5c & 0x40))
                apply_damage(w, 1);
        }
        if (!(g_match_rules & 0x10000))
            spirit_update(w, 4);
        wrestler_set_anim(w, (w->flags8a & 1) ? 7909 : 7908, 6);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (w->flags8a & 1) ? 7911 : 7910, 6);
        wf<s32>(w, 0x310) = wf<s32>(w, 0x310) + 1;  // staggers so far (No Mercy's tko_count)
        if ((g_match_rules & 0x10000) && !(w->flags5c & 0x40)) {
            w->count_timer = (u16)func_80125B08(w, nullptr, 8);
            w->aux_timer = 0;
        } else {
            w->count_timer = 60;
            if (!(tko & 0x40) || chance_check(500))
                w->state_counter |= 1;
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 5:
        if ((g_match_rules & 0x10000) && !(w->flags5c & 0x40)) {
            w->flags5c |= 1;
            if (ctx->pressed & 0xC030) {
                w->count_timer = (u16)(w->count_timer - 1);
                if ((s16)w->count_timer < 0)
                    tko |= 0x10;
            }
            w->aux_timer = (u16)(w->aux_timer + 1);
            s16 n = (s16)w->aux_timer;
            if ((s16)(n % 30) == 0) {
                s16 secs = (s16)(n / 30);
                if (!(mem_u8(0x80175791) & 8))
                    hud_countout_number(secs);
                if (!(secs < 10))
                    w->count_timer = 0xFFFF;  // -1: the count is over
            }
        } else {
            if ((w->state_counter & 1) && (ctx->pressed & 0xC030) && chance_roll(w, nullptr, 7))
                tko |= 0x10;
            w->count_timer = (u16)(w->count_timer - 1);
        }
        if ((s16)w->count_timer >= 0)
            return;
        if ((w->flags5c & 0x60) && !(g_match_rules & 0x100))
            tko |= 0x10;
        if (!(w->flags_e9 & 8))
            tko |= 0x10;
        if (g_match_rules & 0x10000) {
            if (mem_u8(0x80175791) & 0x48)
                tko |= 0x10;
            if (w->flags5c & 0x40)
                tko |= 0x10;
        } else if (func_800FB8A8()) {
            tko |= 0x10;
        }
        {
            s32 anim;
            if (tko & 0xB0) {
                w->state_step = 7;
                anim = (w->flags8a & 1) ? 7915 : 7914;  // rises
            } else {
                anim = (w->flags8a & 1) ? 7913 : 7912;  // fails to rise
                w->state_step = (s16)(w->state_step + 1);
            }
            wrestler_set_anim(w, anim, 6);
        }
        return;
    case 6:
        if (w->anim_frame == (s32)w->anim_player[4] - 2)
            host_sfx(1);  // the bell
        if (w->anim_frames_left == 1) {
            if (g_match_rules & 0x10000)
                w->end_flags |= 0x440;
            else
                w->end_flags |= 0x40;
        }
        move_event(ctx, 512);
        return;
    case 7:
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x800F6384: knocked back (state 0x38). Step 0: the damage (func_801256C4 by rec_c, unless
// hit_flags 0x80000) and the stagger: 7260 for hit_flags 0x20, else 7848 / 7850 / 7852 for
// 0x100000 / 0x200000 / 0x400000 (the last set wins), + 1 for hit_flags 0x800000, mode 3. Step 1:
// the timed press, the slide (4), and unless strike_flags 0x20000 the bounds (scale 2, joints 46):
// in the ring (flags5c 0x08) against the ropes within 10 frames func_80133834 drapes it over the
// ropes (0x79), else a free corner (func_8013E200, into dir) not faced side-on (angle off the
// corner's 768-1280) slumps it there (0x18, flags8a bit 0 by the side); on the floor (flags5c
// 0x40) past z 295 against barrier bits 0x300 (side 1 for 0x100, else 3) not faced within 512-1536
// of the side's angle state 0xB1, or with bounds bit 0x400 within 10 frames func_80133834 over the
// ropes (0x79). Otherwise move_event 0x200.
// No Mercy: state_35_knocked_back (0x800E873C). The damage is func_801256C4(rec_c, rec_c, w) (No
// Mercy apply_damage); the reaction tests are not an else-if chain (each of 0x100000 / 0x200000 /
// 0x400000 overrides, and no bit leaves the animation unset); no 0x8000000 wall animation or its
// landing sound; the front bit is 0x800000 (No Mercy 0x2000000); the bounds joints are 46 (No Mercy
// 16514); no facing-vs-wall-normal dot product, no 80 % drape chance or knockdown_dir_from_zone /
// cage wall: the ropes test is func_80133834 on the bounds bits, the in-ring test needs bounds bits
// and flags5c 0x08 (No Mercy location 0x01), and the floor branch (flags5c 0x40, state 0xB1 and the
// second over-the-ropes test) is new.
void state_38_knocked_back(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        if (!(w->hit_flags & 0x80000))
            func_801256C4(ctx->rec_c, ctx->rec_c, w);  // the damage (No Mercy's apply_damage)
        u32 h = w->hit_flags;
        s32 anim = 0;
        if (h & 0x20) {
            anim = 7260;
        } else {
            s32 set = 0;
            if (h & 0x100000) { anim = 7848; set = 1; }
            if (h & 0x200000) { anim = 7850; set = 1; }
            if (h & 0x400000) { anim = 7852; set = 1; }
            // ? with none of these bits the original adds the bit below to whatever its caller
            // left in s1 (the register is not set on this path).
            if (!set)
                VP_UNPORTED("state_38 step 0: no reaction bit, the animation is an unset register");
        }
        wrestler_set_anim(w, anim + (s32)((w->hit_flags >> 23) & 1), 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        timed_press_check(w, ctx->buttons, ctx->pressed, 1);
        wrestler_slide(w, 4.0f);
        if (w->strike_flags & 0x20000) {
            move_event(ctx, 512);
            return;
        }
        u32 b = keep_in_bounds_self(w, 2.0f, 0, 46);
        if ((w->flags5c & 8) && (b & 0xFFFF) != 0) {
            if (w->anim_frame < 11 && func_80133834(w, (u16)b)) {
                wrestler_set_state_now(w, 121);  // 0x79 over the ropes
                return;
            }
            w->dir = (s16)func_8013E200(w, nullptr, 0);  // the corner it is in, or -1
            if (w->dir != -1 && corner_free(w)) {
                s32 d = abs_i(func_8013F67C(mem_s32(0x80153C40 + 4u * (u32)(s32)w->dir), w->facing));  // corner angles
                if (!((u32)(d - 768) < 513)) {
                    if (d < 768)
                        w->flags8a &= 0xFFFE;
                    else
                        w->flags8a |= 1;
                    w->flags86 = 0;
                    wrestler_set_state_now(w, 24);  // 0x18 slumped in the corner
                    return;
                }
            }
        }
        if (!(w->flags5c & 0x40)) {
            move_event(ctx, 512);
            return;
        }
        u32 hi = b >> 16;
        if (295.0 < (f64)w->point_120.z && hi != 0 && (hi & 0x300)) {
            w->dir = (s16)((hi & 0x100) ? 1 : 3);
            s32 d = abs_i(func_8013F67C(mem_s32(0x80153C10 + 4u * (u32)(s32)w->dir), w->facing));  // side angles
            if (!((u32)(d - 512) < 1025)) {
                wrestler_set_state_now(w, 177);  // 0xB1
                return;
            }
        }
        if ((b & 0xFFFF) != 0 && (b & 0x400) && w->anim_frame < 11 && func_80133834(w, (u16)b)) {
            wrestler_set_state_now(w, 121);  // 0x79 over the ropes
            return;
        }
        move_event(ctx, 512);
        return;
    }
    default:
        return;
    }
}

// N64 0x800F6850: a hit taken through the block (state 0x50). Steps 0 / 2 play anim_pick 3 (mode
// 1). Step 1, with the bounds (scale 1, joints 2), at its end: generic move 3's damage
// (func_801256C4(w, w, w)), then back to the block (anim_pick 2, mode 3; state 0x4F, count_timer
// 100, step 1). Step 3 the same without the damage.
// No Mercy: state_4D_block_hit (0x800E8D28). The damage is func_801256C4(w, w, w) (No Mercy
// hit_move_copy + spirit_exchange with rec_a); no ladder step 4.
void state_50_block_hit(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        wrestler_set_anim(ctx->self, anim_pick(ctx, 3, 0), 1);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    case 1:
        keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
        if (ctx->self->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(ctx->self, 3);
        func_801256C4(ctx->self, ctx->self, ctx->self);  // the blocked hit's damage
        break;
    case 2:
        wrestler_set_anim(ctx->self, anim_pick(ctx, 3, 0), 1);
        ctx->self->state_step = (s16)(ctx->self->state_step + 1);
        return;
    case 3:
        keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
        if (ctx->self->anim_frames_left > 0)
            return;
        break;
    default:
        return;
    }
    // back to the block
    wrestler_set_anim(ctx->self, anim_pick(ctx, 2, 0), 3);
    wrestler_set_state_now(ctx->self, 79);  // 0x4F block
    ctx->self->count_timer = 100;
    ctx->self->state_step = 1;
}

// N64 0x800FA104: makes move `move` of slot `from`'s move set the wrestler's current move: the
// repeat count (+0x2E6), the slot, the move number, the record (0x800A4AC0 + 17536 x from + 32 x
// move), its two animations (u16 tables 0x800906B0 / 0x8009C4A0, 548 per slot, into +0x2EA /
// +0x2EC), and flags8c 0x01 (record +0x1C flag 0x8000), 0x02 (one of the finishers at attrs +0x1C /
// +0x20) and 0x04 (moves 70-72 and 81-83).
// No Mercy: wrestler_start_move (0x800EC698). The repeat count compares the old move_slot byte
// (signed) with the move number (No Mercy: move_num with the move); no move_anim2_prev copy; the
// records are 32 bytes (No Mercy 36) and the record flag word is +0x1C (No Mercy +0x20); bit 0x04
// takes moves 70-72 and 81-83 (No Mercy 70 and 81 only).
void wrestler_start_move(Wrestler *w, s32 from, s32 move) {
    // ? compares the previous move_slot (lb +0x2E4) with the move number, not move_num.
    if ((s32)(s8)w->move_slot == move)
        wf<u16>(w, 0x2E6) = (u16)(wf<u16>(w, 0x2E6) + 1);  // move_repeat
    else
        wf<u16>(w, 0x2E6) = 1;
    w->move_slot = (u8)from;
    w->move_num = (s16)move;
    w->move = 0x800A4AC0u + 17536u * (u32)from + 32u * (u32)move;  // the move sets
    wf<u16>(w, 0x2EA) = mem_u16(0x800906B0u + 1096u * (u32)from + 2u * (u32)move);  // move_anim
    wf<u16>(w, 0x2EC) = mem_u16(0x8009C4A0u + 1096u * (u32)from + 2u * (u32)move);  // move_anim2
    if (mem_u32(w->move + 0x1C) & 0x8000)
        w->flags8c |= 1;
    else
        w->flags8c &= 0xFFFE;
    if (w->move_num == mem_s16(w->attrs + 0x1C) || w->move_num == mem_s16(w->attrs + 0x20))
        w->flags8c |= 2;  // one of its finishers
    else
        w->flags8c &= 0xFFFD;
    u16 m = (u16)w->move_num;
    if ((u32)(m - 70) < 3 || (u32)(m - 81) < 3)
        w->flags8c |= 4;
    else
        w->flags8c &= 0xFFFB;
}

// N64 0x800FA2D8: makes entry `move` of the shared move table (0x800A24C0, 32 bytes each) the
// current move, with the wrestler's own slot as move_slot.
// No Mercy: wrestler_set_generic_move (0x800EC880). Records are 32 bytes (No Mercy 36) at
// 0x800A24C0; no weapon offset for moves 107-111 (No Mercy adds 5 x the held object's form).
void wrestler_set_generic_move(Wrestler *w, s32 move) {
    w->move_num = (s16)move;
    w->move = 0x800A24C0u + 32u * (u32)move;
    w->move_slot = (u8)w->slot;
}

// N64 0x800FA338: counts one of the wrestler's match statistics (kind 0 / 1 / 2: tables
// 0x8009C1A8 / 0x8009C1B0 / 0x8009C1B8, one u16 per slot), saturating at 0xFFFF.
// No Mercy: stats_count (0x800EC990). No defender argument and one count (No Mercy also counts
// the attacker-defender pair in 4 x 4 tables); the tables are 4 u16 each.
void stats_count(const Wrestler *w, s32 kind) {
    u32 tbl;
    if (kind == 1)
        tbl = 0x8009C1B0;
    else if (kind == 0)
        tbl = 0x8009C1A8;
    else if (kind == 2)
        tbl = 0x8009C1B8;
    else
        return;
    u32 a = tbl + 2u * (u32)(s32)w->slot;
    u16 v = mem_u16(a);
    if (!(v > 0xFFFE))
        mem_w16(a, (u16)(v + 1));
}

// N64 0x800FB3D4: the end of a move: the pose the animation ends in (anim_player +7, kept in
// end_pose) decides the state: 0-2 settle 0x33 (flags8a 0x10); 3 off balance 0x36; 4 dazed 0x35;
// 7 / 8 the corner slump 0x18 step 3 (flags8a bit 0 by the pose's low bit, inverted); 10 held
// upside down 0x37 step 1; 20-47 down 0x34 (flags8a bit 0 by the low bit, flags5c 0x400 for 44 /
// 45, the down-hit count +0x80 and kind +0x7A cleared); else standing. The state change is
// wrestler_set_state_now inlined.
// No Mercy: wrestler_settle_pose (0x800ED6E8). Poses 13 and 49 are not settle poses here (they
// stand); the 44 / 45 bit is flags5c 0x400 (No Mercy flags80 0x10); state numbers are this game's.
void wrestler_settle_pose(Wrestler *w) {
    u8 pose = w->anim_player[7];
    w->end_pose = pose;
    s32 p = (s8)pose;
    switch ((u32)p < 11 ? p : -1) {
    case 0:
    case 1:
    case 2:
        w->flags8a |= 0x10;
        wrestler_set_state_now(w, 51);  // 0x33 settle
        return;
    case 3:
        wrestler_set_state_now(w, 54);  // 0x36 off balance
        return;
    case 4:
        wrestler_set_state_now(w, 53);  // 0x35 dazed
        return;
    case 7:
    case 8:
        if (w->end_pose & 1)
            w->flags8a &= 0xFFFE;
        else
            w->flags8a |= 1;
        wrestler_set_state_now(w, 24);  // 0x18 slumped in the corner
        w->state_step = 3;
        return;
    case 10:
        wrestler_set_state_now(w, 55);  // 0x37 held upside down
        w->state_step = 1;
        return;
    default:
        break;
    }
    if ((u32)(w->end_pose - 20) < 28) {
        if (w->end_pose & 1)
            w->flags8a |= 1;
        else
            w->flags8a &= 0xFFFE;
        if ((u32)(w->end_pose - 44) < 2)
            w->flags5c |= 0x400;
        else
            w->flags5c &= 0xFBFF;
        wf<s16>(w, 0x80) = 0;  // down_hit_count (No Mercy +0xCA)
        wf<u8>(w, 0x7A) = 0;   // down_hit_kind (No Mercy +0xE5)
        wrestler_set_state_now(w, 52);  // 0x34 down
        return;
    }
    wrestler_set_state_now(w, 1);  // standing
}

// N64 0x800FBC98: the point rule (g_match_rules 0x10000; nothing once 0x80175791 & 0x0C): with
// points on (0x800B5D15) takes a cost off the wrestler's points (+0x30C) by kind (0: the setting
// 0x800A4048, 1-3, through 0x80152500; 1: the setting 0x800A2430 through 0x80152508; 2: the setting
// 0x8009D5C0 through 0x80152510); at 0 or below it is 0, sound 1 and end_flags 0x200 (out of
// points); otherwise a cost shows its message (func_800EFADC / func_800EF93C / func_800EFA0C with
// the points lost); flags8c 0x1000 once the points are at or below kind 1's cost. Then flags8c
// 0x800 when the kind's setting (0 or 1) is non-zero.
// No Mercy: apply_damage (0x80112074). Not the same function: No Mercy's applies a move's damage;
// this one is the point rule's deduction (kind 0 a rope break, 1 a down, 2 as its callers pass it).
void apply_damage(Wrestler *w, s32 kind) {
    if (!(g_match_rules & 0x10000))
        return;
    if (mem_u8(0x80175791) & 0xC)
        return;
    if (mem_s8(0x800B5D15) != 0) {
        s32 cost = 0;
        if (kind == 1) {
            u8 v = mem_u8(0x800A2430);
            if ((u32)(v - 1) < 3)
                cost = -mem_s8(0x80152508 + (u32)(s32)(s8)v);
        } else if (kind == 0) {
            u8 v = mem_u8(0x800A4048);
            if ((u32)(v - 1) < 3)
                cost = -mem_s8(0x80152500 + (u32)(s32)(s8)v);
        } else if (kind == 2) {
            s8 v = mem_s8(0x8009D5C0);
            if (v != 0)
                cost = -mem_s8(0x80152510 + (u32)(s32)v);
        }
        s32 pts = wf<s32>(w, 0x30C) + cost;  // the wrestler's points
        wf<s32>(w, 0x30C) = pts;
        if (!(pts > 0)) {
            wf<s32>(w, 0x30C) = 0;
            host_sfx(1);
            w->end_flags |= 0x200;  // out of points
        }
        if (cost != 0 && !(w->end_flags & 0x200)) {
            if (kind == 0)
                func_800EFADC((s16)abs_i(cost));
            else if (kind == 1)
                func_800EF93C((s16)abs_i(cost));
            else if (kind == 2)
                func_800EFA0C((s16)abs_i(cost));
        }
        u8 v = mem_u8(0x800A2430);
        if ((u32)(v - 1) < 3) {
            if (!(mem_s8(0x80152508 + (u32)(s32)(s8)v) < wf<s32>(w, 0x30C)))
                w->flags8c |= 0x1000;  // one more down ends it
        }
    }
    s32 setting;
    if (kind == 0)
        setting = mem_s8(0x800A4048);
    else if (kind == 1)
        setting = mem_s8(0x800A2430);
    else
        return;
    if (setting != 0)
        w->flags8c |= 0x800;
}

// N64 0x80126050: rolls a per-mille chance of `kind` for w (against opp), capped to 0-1000, through
// chance_check. 0 / 3 / 13 by spirit bands (0x801535F8 / 0x80153650 / 0x80153714); 1 a spirit band
// (0x80153610) doubled when w's attrs +21 / 3 beats opp's, and (opp flags78 0x04) x4 at health_eff
// 192+, x2 at 128+; with attrs +0x30 0x1000 it is kind 10 instead; 2 a health band of floats
// (0x80153628; 0 in finisher mode); 4 bleeding 1000 / (15 - opp attrs +2 - the move's +9 -
// spirit / 15); 5 125; 6 the TKO stagger (opp health_eff < 25, or rule 0x10000): the move's +10
// class through the floats 0x80153694, 250 with attrs +0x30 0x04 in finisher mode; 7 1000 /
// (0x801536AC[attrs +7] + 6 x (staggers - 1)); 8 below 90 spirit a health band of floats
// (0x80153668), else 0; 9 1000 x (100 - spirit) / 40 / the health band's float (0x80153688; 0 in
// finisher mode); 10 800 - 10 x max(0, opp spirit - w spirit); 11 1000 / (4 - attrs +6); 12 1000
// in finisher mode, else by the size difference (attrs +21 / 3) and opp's health (0x801536B0, 20
// bytes a row); 14 1000 / (health_eff / 10 + spirit / 10 + 1); 15 by escape (0x80153728); 16 700;
// 17 500; 18 600; 19 / 20 100 x fall_chance.
// No Mercy: chance_roll (0x801128C8). The kinds are renumbered from 5 on: 5 is a new 125, No
// Mercy's 5-12 are 6, 7, 9, 10, 11, 12, 13, 15 and 13-18 are 16-20; 8 (spirit < 90, a health band)
// and 14 (by health and spirit) are new; No Mercy's 19 (ladder) is gone. Kind 1's redirect is
// attrs +0x30 0x1000 to kind 10 (No Mercy attrs +0x34 to kind 8); kind 6 also uses the table under
// rule 0x10000 and gives 250 with attrs +0x30 0x04 in finisher mode; kind 10 starts from 800 (No
// Mercy's 8: 500); kind 4 is as No Mercy's; a kind above 20 uses an unset register (No Mercy 0).
s32 chance_roll(Wrestler *w, Wrestler *opp, s32 kind) {
    s32 p;
again:
    s32 h = wrestler_health_eff(w);
    switch (kind) {
    case 0: {
        u32 i = 0;
        while (w->spirit < mem_s16(0x801535F8 + 4 * i))
            i++;
        p = mem_s16(0x801535FA + 4 * i);
        break;
    }
    case 1: {
        s32 diff = (s8)(mem_s8(w->attrs + 21) / 3) - (s8)(mem_s8(opp->attrs + 21) / 3);
        u32 i = 0;
        while (w->spirit < mem_s16(0x80153610 + 4 * i))
            i++;
        p = mem_s16(0x80153612 + 4 * i);
        if (diff > 0)
            p <<= 1;
        if (opp->flags78 & 4) {
            s32 he = wrestler_health_eff(w);
            if (!(he < 192))
                p <<= 2;
            else if (!(he < 128))
                p <<= 1;
        }
        if (mem_u32(w->attrs + 0x30) & 0x1000) {
            kind = 10;  // the original jumps back to its start with kind 10
            goto again;
        }
        break;
    }
    case 2: {
        if (w->flags_ee & 4)
            return 0;
        u32 i = 0;
        while (h < mem_s16(0x80153628 + 8 * i))
            i++;
        p = (s32)mem_f32(0x8015362C + 8 * i);
        break;
    }
    case 3: {
        u32 i = 0;
        while (w->spirit < mem_s16(0x80153650 + 4 * i))
            i++;
        p = mem_s16(0x80153652 + 4 * i);
        break;
    }
    case 4: {
        s32 n = 15 - mem_s8(opp->attrs + 2) - mem_s8(w->move + 9) - (s16)(w->spirit / 15);
        // ? n == 0 divides by zero (trunc.w.d of an infinity); not guarded in the original.
        p = (s32)(1.0 / (f64)n * 1000.0);
        break;
    }
    case 5:
        p = 125;
        break;
    case 6:
        p = 0;
        if (wrestler_health_eff(opp) < 25)
            p = (s32)mem_f32(0x80153694 + 4u * (u32)(s32)mem_s8(w->move + 10));
        if (g_match_rules & 0x10000)
            p = (s32)mem_f32(0x80153694 + 4u * (u32)(s32)mem_s8(w->move + 10));
        if ((mem_u32(w->attrs + 0x30) & 4) && (w->flags_ee & 4))
            p = 250;
        break;
    case 7: {
        // staying in after a TKO stagger: 1000 / (the attrs +7 row + 6 x the staggers before)
        s32 n = mem_s8(0x801536AC + (u32)(s32)mem_s8(w->attrs + 7)) + 6 * (wf<s32>(w, 0x310) - 1);
        p = (s32)(1.0 / (f64)(f32)n * 1000.0);
        break;
    }
    case 8: {
        p = 0;
        if (!(w->spirit < 90))
            break;
        u32 i = 0;
        while (h < mem_s16(0x80153668 + 8 * i))
            i++;
        p = (s32)mem_f32(0x8015366C + 8 * i);
        break;
    }
    case 9: {
        if (w->flags_ee & 4)
            return 0;
        u32 i = 0;
        while (h < mem_s16(0x80153688 + 8 * i))
            i++;
        f32 f = (f32)((100 - w->spirit) / 40);
        f = f / mem_f32(0x8015368C + 8 * i);
        p = (s32)((f64)f * 1000.0);
        break;
    }
    case 10: {
        s32 diff = opp->spirit - w->spirit;
        if (diff < 0)
            diff = 0;
        p = 800 - 10 * diff;
        break;
    }
    case 11:
        p = (s32)(1.0 / (f64)(4 - mem_s8(w->attrs + 6)) * 1000.0);
        break;
    case 12: {
        if (w->flags_ee & 4) {
            p = 1000;
            break;
        }
        s32 diff = (s8)(mem_s8(opp->attrs + 21) / 3) - (s8)(mem_s8(w->attrs + 21) / 3);
        s32 row = diff >= 0 ? diff + 1 : 0;
        s32 he = wrestler_health_eff(opp);
        u32 base = 0x801536B0 + 20u * (u32)row;
        u32 i = 0;
        while (he < mem_s16(base + i))
            i += 4;
        p = mem_s16(base + i + 2);
        break;
    }
    case 13: {
        u32 i = 0;
        while (w->spirit < mem_s16(0x80153714 + 4 * i))
            i++;
        p = mem_s16(0x80153716 + 4 * i);
        break;
    }
    case 14: {
        s32 n = h / 10 + (s16)(w->spirit / 10) + 1;
        p = (s32)(1.0 / (f64)(f32)n * 1000.0);
        break;
    }
    case 15: {
        u32 i = 0;
        while (w->escape < mem_s16(0x80153728 + 4 * i))
            i++;
        p = mem_s16(0x8015372A + 4 * i);
        break;
    }
    case 16: p = 700; break;
    case 17: p = 500; break;
    case 18: p = 600; break;
    case 19:
    case 20:
        p = 100 * (s8)w->fall_chance;
        break;
    default:
        // ? the original rolls with s0 unset (its caller's register) for a kind above 20.
        VP_UNPORTED("chance_roll kind > 20: the chance is an unset register");
    }
    if (!(p < 1001))
        p = 1000;
    if (p < 0)
        p = 0;
    return chance_check(p);
}

// N64 0x8013070C: the health the odds use: health_max (+0x28) with flags_ee 0x0C, else health.
// No Mercy: wrestler_health_eff (0x8011CD3C). The test is flags_ee & 0x0C (No Mercy & 0x04).
s32 wrestler_health_eff(const Wrestler *w) {
    return (w->flags_ee & 0xC) ? wf<s16>(const_cast<Wrestler *>(w), 0x28) : w->health;
}

// N64 0x80134BB0: strike `flags` from w lands on the wrestler `d`. Nothing happens to a defender
// with +0x72 bits 0x03 set and 0x10 clear. Otherwise it takes the strike (pair_other, opponent
// unless w is its partner, strike_flags, hit_flags cleared, func_801509CC, the side it was hit from)
// and the reaction bit from the attacker's move (reaction kind at move +17); a blocking defender
// (0x4F) may counter within 3 frames (strike_counter_check) or holds the block (0x50) unless the
// strike is a weapon one (0x600) or from behind (flags8a 0x02); 0x35 / 0x36 / 0x38 may counter with
// the timed press; 0x18 / 0x37 / 0xB1 add strike bits, a taunt (0x1B) loses 10 spirit. Then the
// statistics, and where it goes: on the apron (flags5c 0x10) knocked down (0x30) with a direction
// bit; else the aftermath (bleeding / TKO), hits_taken, the hit bits, and a weighted reaction
// (knocked down 0x30 or knocked back 0x38) from the tables by health band, place and strike flags.
// No Mercy: strike_land (0x80121330). Takes the target's record, not a slot, and has no object
// (target >= 100) path; the "in a hold" test is one byte (+0x72 0x03 / 0x10, No Mercy flags80 0xC0 /
// 0x200) and there is no stay_flags test; no weapon_release / hit_move_copy and no 0x100000
// from-behind branch: func_801509CC and relative_facing (2 args) always, and the reaction kind and
// fall are read from the attacker's move record (+17, +23), with no hit for a kind < 0 or > 5;
// unblockable is 0x600 only (No Mercy 0x100600) and the block-hit test for 0x40 / location 0x10 is
// gone; the apron-dodge return is for 0x600 strikes with the attacker's flags5c 0x08 (No Mercy 0x360B
// and location 1); no object sound, no strike_dq_check, no cage-wall (0x400000) bit for a state; the
// attacker's +0x58 0x200 is cleared (No Mercy flags8e 0x40); no ladder or cage branches; the apron
// direction uses 0x1000E0 / 0x306 / 0x600000 -> 4096 (No Mercy 0xE0 / 0x100306, no 4096); the
// aftermath is checked always (No Mercy not for 0x140000) and hits_taken always grows (No Mercy not
// for 0x100000); 0x20010 gives 0x20 and, by chance_check(300), 0x10000 (No Mercy 0x10020 at once);
// no (0x10010 == 0x10) test; 0x80 is for 0x400008 without 0x10000 (No Mercy (0x10008) == 8); no
// draped-over-ropes (0x80000 + chance_roll 18) branch: 0x80000 instead gives 0x2000 / 0x4000 and
// step 4 when the defender's point_120.z < 528.0 (No Mercy: 0x400000 with the cage grab zone); the
// 0x4418 knock-down is 0x404518 and the reaction == 4 and 0x1000000 branches are gone; the table
// picks test 0x200202 (No Mercy 0x100202) and the pick bump 0x200206 (No Mercy 0x100306).
void strike_land(Wrestler *w, Wrestler *target, u32 flags) {
    Wrestler *d = target;
    u8 hold = wf<u8>(d, 0x72);  // ? No Mercy's flags80 0xC0 (in a hold) / 0x200 here as one byte
    if ((hold & 3) && !(hold & 0x10))
        return;
    w->hits_taken = 0;
    d->pair_other = w->slot;
    if (w->partner != d->slot)
        d->opponent = w->slot;
    d->strike_flags = flags;
    d->hit_flags = 0;
    func_801509CC(d);
    relative_facing(w, d);
    // the reaction kind of the attacker's move (No Mercy reads its copy, d->hit_move.reaction)
    switch (mem_s8(w->move + 17)) {
    case 0: d->hit_flags |= 0x100000; break;
    case 1: d->hit_flags |= 0x200000; break;
    case 2: case 3: case 4: case 5: d->hit_flags |= 0x400000; break;
    default: break;  // negative or 6 and up: no bit
    }
    switch (d->state) {
    case 79:  // blocking
        if (!(d->flags_e9 & 1)) {
            if ((s16)d->count_timer < 3 && strike_counter_check(d, w))
                return;
            if (!(d->strike_flags & 0x600) && !(d->flags8a & 2)) {
                wrestler_set_state_now(d, 80);  // block hit
                return;
            }
        }
        break;
    case 80:  // block hit: the block holds unless a weapon strike or from behind
        if (!(d->flags_e9 & 1) && !(d->strike_flags & 0x600) && !(d->flags8a & 2))
            return;
        break;
    case 53: case 54: case 56:  // dazed, off balance, knocked back: the timed press counters
        if (timed_press_check(d, 0, 0, 2) && strike_counter_check(d, w))
            return;
        break;
    case 24:  // slumped in the corner
        if (d->frame_flags & 1)
            d->strike_flags |= 0x20000;
        break;
    case 55:  // held upside down
        d->strike_flags |= 0x40000;
        break;
    case 177:  // ? 0xB1 (no No Mercy state lines up; No Mercy sets 0x80000 for DrapedOverRopes)
        d->strike_flags |= 0x80000;
        break;
    case 27:  // taunt
        wrestler_add_spirit(d, -10);
        break;
    case 9:  // apron dodge: a weapon strike from an attacker with flags5c 0x08 misses
        if ((d->strike_flags & 0x600) && (w->flags5c & 8))
            return;
        break;
    default:
        break;
    }
    stats_count(w, (d->strike_flags & 0x600) ? 2 : 0);
    w->state_counter &= 0xFDFF;  // +0x58 bit 0x200 (No Mercy flags8e 0x40)
    if (d->flags5c & 0x10) {  // on the apron: knocked down, with a direction bit
        u32 dir = 0;
        if (d->strike_flags & 1)
            dir = chance_check(700) ? 512 : 1024;
        if (d->strike_flags & 0x1000E0)
            dir = chance_check(800) ? 512 : 1024;
        if (d->strike_flags & 0x306)
            dir = 1024;
        if (d->strike_flags & 0x4418) {
            dir = 2048;
            if (w->flags5c & 0x20)
                dir = 1024;
        }
        if (d->strike_flags & 0x600000)
            dir = 4096;
        if (dir == 0)
            dir = 1024;
        d->hit_flags |= dir;
        wrestler_set_state_free_now(d, 48);  // knocked down
        return;
    }
    if (move_aftermath_check(w, w, d, 0))
        return;
    d->hits_taken = (u8)(d->hits_taken + 1);
    if ((s8)d->hits_taken >= 5)
        d->hits_taken = 4;
    hits_taken_decay(d, 0);
    if ((d->strike_flags & 0x20010) == 0x20010) {
        d->hit_flags |= 0x20;
        if (chance_check(300))
            d->hit_flags |= 0x10000;
    }
    if ((d->strike_flags & 0x44000) == 0x44000)
        d->hit_flags |= 2;
    if ((d->strike_flags & 0x400008) && !(d->strike_flags & 0x10000))
        d->hit_flags |= 0x80;
    if ((d->strike_flags & 0x200002) && mem_s8(w->move + 23) != 0)  // the move's fall flag
        d->hit_flags |= 0x8000;
    if (d->strike_flags & 0x8000) {
        d->hit_flags |= 0x40;
        if (chance_check(500))
            d->hit_flags |= 0x10000;
    }
    if ((d->strike_flags & 0x70400) == 0x400)
        d->hit_flags |= 0x100;
    u32 sf = d->strike_flags;
    if (sf & 0x1000) {
        if (sf & 0x20000)
            d->hit_flags |= 0x10;
        else
            d->strike_flags = (sf & 0xFFFFEFFFu) | 1;
        sf = d->strike_flags;
    }
    if (sf & 0x2000) {
        if (sf & 0x40000)
            d->hit_flags |= 1;
        else
            d->strike_flags = (sf & 0xFFFFDFFFu) | 1;
    }
    u32 hf = d->hit_flags;
    if (hf & 0x10000) {
        wrestler_set_state_free_now(d, 56);  // knocked back
        return;
    }
    if (d->strike_flags & 0x20000) {
        d->hit_flags = hf | 4;
        if (d->strike_flags & 0x20)
            d->hit_flags = hf | 0xC;
    }
    if ((d->strike_flags & 0x40000) && !(d->hit_flags & 1))
        d->hit_flags |= 2;
    sf = d->strike_flags;
    if ((sf & 0x80000) && (f64)d->point_120.z < 528.0) {
        // ? the state is not changed here, only the step (as No Mercy's cage-wall branch)
        d->hit_flags |= (sf & 1) ? 0x2000 : 0x4000;
        d->state_step = 4;
        return;
    }
    hf = d->hit_flags;
    if (hf & 0x81F7) {
        wrestler_set_state_free_now(d, 48);  // knocked down
        return;
    }
    sf = d->strike_flags;
    if (sf & 0x404518) {
        if ((sf & 0x100) && mem_s8(w->move + 17) == 4)
            d->hit_flags = hf | 0x40000;
        else
            d->hit_flags |= 0x20000;
        wrestler_set_state_free_now(d, 48);  // knocked down
        return;
    }
    s32 h = wrestler_health_eff(d);
    s32 band = 0;
    while (h < mem_s16(0x80153A80 + 2u * (u32)band)) {  // the health bands (No Mercy A_HEALTH_BANDS)
        band++;
        if (band >= 4)
            break;
    }
    sf = d->strike_flags;
    u32 row;  // four s16 weights: knocked down (0x40000), knocked back, knocked down (0x20000), knocked down
    if (sf & 0x40) {
        row = 0x80153B60 + 4u * (u32)band;
    } else if (d->flags5c & 0x800) {
        if (sf & 0x200202) row = 0x80153AF0 + 4u * (u32)band;
        else if (sf & 4) row = 0x80153B00;
        else if (sf & 1) row = 0x80153AE0 + 4u * (u32)band;
        else row = 0x80153B04;
    } else if (d->state == 54) {  // off balance
        if (sf & 0x200202) row = 0x80153B18 + 4u * (u32)band;
        else if (sf & 4) row = 0x80153B28;
        else if (sf & 1) row = 0x80153B08 + 4u * (u32)band;
        else row = 0x80153B2C;
    } else if (d->state == 53) {  // dazed
        if (sf & 0x200202) row = 0x80153B48 + 4u * (u32)band;
        else if (sf & 4) row = 0x80153B58;
        else if (sf & 1) row = 0x80153B30 + 6u * (u32)band;  // ? 6 a band, as No Mercy
        else row = 0x80153B5C;
    } else {
        if (sf & 0x200202) row = 0x80153AC8 + 4u * (u32)band;
        else if (sf & 4) row = 0x80153AD8;
        else if (sf & 1) row = 0x80153A78 + 16u * (u32)(s32)(s8)d->hits_taken + 4u * (u32)band;
        else row = 0x80153ADC;
    }
    s32 r = rand_pool_next();
    s32 pick = 0;
    for (;;) {
        s32 e = mem_s16(row + 2u * (u32)pick);
        if (!(e < r))
            break;
        r -= e;
        pick++;
        if (pick >= 4)
            break;
    }
    if (d->strike_flags & 0x200206)
        pick++;
    if (pick == 0) {
        d->hit_flags |= 0x40000;
        wrestler_set_state_free_now(d, 48);  // knocked down
    } else if (pick == 1) {
        d->hit_flags |= 0x10000;
        wrestler_set_state_free_now(d, 56);  // knocked back
    } else if (pick == 2) {
        d->hit_flags |= 0x20000;
        wrestler_set_state_free_now(d, 48);  // knocked down
    } else {
        wrestler_set_state_free_now(d, 48);  // knocked down
    }
}

// N64 0x80135B60: after a landed move, whether the defender d bleeds or staggers toward a TKO.
// Sets d->move_link from the move table, clears and then sets the aftermath bits at +0x66, and puts
// d in 0x32 (bleeding, bit 0x02) or 0x31 (TKO stagger, bit 0x01) by `how` (0 from a strike, 1 / 2
// from a move); returns 1 when it did.
// No Mercy: move_aftermath_check (0x801227A4). The bleed test: the defender's bonus_flags 0x02 does
// not stop it but takes another path (rule 0x1000 and both flags_e9 0x08, then chance_roll(d, 0, 5)
// -> bits 0x102), else chance_roll(att, d, 4) -> 0x02; there are no flags_e9 0x10 / 0x04 tests and no
// match type 0x80000 bit. The TKO test needs rule 0x01 (No Mercy: none), the move's +10, not on the
// apron (flags5c 0x10, No Mercy location 0x02) and not flags_ee 0x04; it rolls chance_roll(d, 0, 8)
// under rule 0x08 and else chance_roll(att, d, 6) (No Mercy chance_roll(att, d, 5)); its extra bits:
// 0x20 when att is d's partner or d itself (No Mercy 0x20 for the attacker's flags_ee 0x04), 0x40 for
// the attacker's flags_ee 0x04, 0x80 without its flags_e9 0x08 (No Mercy's rule / location / partner
// tests for 0x40 are gone). The bits are OR'd into +0x66 (cleared at the start) where No Mercy
// stores them; the slumped state is 0x18; the states set are 0x32 / 0x31 (No Mercy 0x2E / 0x2F).
s32 move_aftermath_check(const Wrestler *w, Wrestler *att, Wrestler *d, s32 how) {
    // 0x800906B0: the move table, 1096 bytes per move slot (No Mercy's A_MOVE_ANIMS)
    u16 link = mem_u16(0x800906B0 + 1096u * (u32)(s32)(s8)w->move_slot + 2u * (u32)(s32)w->move_num);
    wf<u16>(d, 0x66) = 0;  // the aftermath bits (No Mercy's tko_flags)
    d->move_link = (s16)link;
    u32 f = 0;
    if ((g_match_rules & 0x800) && mem_s8(w->move + 9) != 0 && mem_s8(d->attrs + 2) != 0 &&
        att->partner != d->slot && att->slot != d->slot) {
        if (d->bonus_flags & 2) {
            if ((g_match_rules & 0x1000) && (att->flags_e9 & d->flags_e9 & 8))
                f = chance_roll(d, nullptr, 5) ? 0x102 : 0;
        } else if (chance_roll(att, d, 4)) {
            f = 2;
        }
    }
    u32 rules = g_match_rules;
    if ((rules & 1) && mem_s8(w->move + 10) != 0 && !(d->flags5c & 0x10) && !(d->flags_ee & 4)) {
        bool tko = (rules & 8) && chance_roll(d, nullptr, 8);
        if (!tko)
            tko = chance_roll(att, d, 6) != 0;
        if (tko) {
            f |= 1;
            if (att->partner == d->slot)
                f |= 0x20;
            if (att->slot == d->slot)
                f |= 0x20;
            if (att->flags_ee & 4)
                f |= 0x40;
            if (!(att->flags_e9 & 8))
                f |= 0x80;
        }
    }
    if (!(f & 3))
        return 0;
    if (how == 1) {
        f |= 8;
    } else if (how == 0) {
        if (d->state == 24)  // slumped in the corner
            f |= 4;
    } else if (how == 2) {
        u8 pose = d->anim_player[7];  // the pose the animation ends in (No Mercy's AP_END_POSE)
        d->end_pose = pose;
        if ((s8)pose >= 20) {
            f |= 8;
            if (pose & 1)
                d->flags8a |= 1;
            else
                d->flags8a &= 0xFFFE;
        }
    }
    wf<u16>(d, 0x66) = (u16)(wf<u16>(d, 0x66) | f);
    wrestler_set_state_free_now(d, (f & 2) ? 50 : 49);  // 0x32 bleeding / 0x31 TKO stagger
    return 1;
}

// N64 0x8013711C: states 0x28 / 0x6A / 0x6B, the ground attack at a downed opponent. Step 0: in 0x28
// 7820 and generic move 22, or 7824 and move 25 with flags_ef 0x02; else the move from 0x80153B90
// (0x80153B98 for 0x6B; s16 x4: +4 when the opponent's flags5c 0x400, which also sets the attacker's
// +0x58 bit 0x01; +2 with its flags8a 0x01) in the wrestler's style. The opponent's escape grows by
// the hold frame. Step 1 the hit test (kind 4 in 0x28, else 2): statistics (kind 2 in 0x28), the hit
// wrestler pairs with the attacker and goes to 0x6C (hit while down); the opponent's escape shrinks
// by 30 less the frames left (at least 0) and hits_taken clears. Steps 1-2 the slide: with nobody in
// reach 8.0 past the hold frame; at a wrestler with flags5c 0x200, 8.0 from the hold frame on, or 4.0
// before it with +0x58 bit 0x01; anything else 4.0 with flags8a 0x6000. Then flags8a 0x6000, bounds
// and events.
// No Mercy: state_28_weapon_ground_attack (0x80123BD4). Step 0: no running-with-weapon case (No
// Mercy 0x62 with a weapon); the 0x28 animation is the one of two fixed ids by flags_ef 0x02 (No Mercy
// 12493 + 5 x the weapon family, move 110); no state_counter 0x01 -> here +0x58 0x01 is set from the
// opponent's flags5c 0x400 (No Mercy flags80 0x10). Step 1: frame bits cleared the same, strike_hit_test
// (w, kind) with kind 4 / 2; no hit_move_copy, no object sound and no strike_dq_check; stats_count
// takes (w, kind); the hit state is 0x6C (No Mercy 0x63). Step 2: the lying test is flags5c 0x200
// (No Mercy flags80 0x08) and the slot is not checked (No Mercy's port tested hit < 4); bounds via
// func_80135E90.
void state_28_weapon_ground_attack(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 st = w->state;
        if (st == 40) {
            s32 anim, move;
            if (w->flags_ef & 2) {  // ? flags_ef 0x02 (0x01 is holding a weapon)
                anim = 7824;
                move = 25;
            } else {
                anim = 7820;
                move = 22;
            }
            wrestler_set_anim(ctx->self, anim, 3);
            wrestler_set_generic_move(ctx->self, move);
        } else {
            u32 e = 0x80153B90;  // the ground attack moves, s16 x4
            if (st == 107)
                e = 0x80153B98;  // from the run (0x6B)
            if (ctx->rec_a->flags5c & 0x400) {
                e += 4;
                w->state_counter |= 1;
            }
            if (ctx->rec_a->flags8a & 1)
                e += 2;
            wrestler_start_move(ctx->self, ctx->slot, mem_s16(e));
            wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 3);
        }
        ctx->rec_a->escape = (s16)(ctx->rec_a->escape + ctx->self->anim_player[9]);  // + the hold frame
        ctx->self->state_step++;
        return;
    }
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 t = strike_hit_test(ctx->self, ctx->self->state == 40 ? 4 : 2);
        if (t != -1) {
            stats_count(ctx->self, ctx->self->state == 40 ? 2 : 0);
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            g_wrestlers[t].pair_other = ctx->slot;
            g_wrestlers[t].opponent = ctx->slot;
            wrestler_set_state_now(&g_wrestlers[t], 108);  // hit while down
            s32 left = (s32)ctx->self->anim_player[4] - ctx->self->anim_frame;
            s32 sub = left < 30 ? 30 - left : 0;
            ctx->rec_a->escape = (s16)(ctx->rec_a->escape - sub);
            ctx->self->hits_taken = 0;
            ctx->self->state_step++;
        }
        [[fallthrough]];
    }
    case 2: {
        s32 hit = wrestler_translate_pushed(ctx->self, nullptr, -1);
        if (hit != -1) {
            // The original does not check the slot.
            if ((u32)hit >= 4)
                VP_UNPORTED("wrestler_translate_pushed returned a slot past the four wrestlers");
            if (g_wrestlers[hit].flags5c & 0x200) {  // a lying wrestler (No Mercy flags80 0x08)
                w = ctx->self;
                if (!(w->anim_frame < w->anim_player[9]))
                    wrestler_slide(w, 8.0f);
                else if (w->state_counter & 1)
                    wrestler_slide(w, 4.0f);
            } else {
                ctx->self->flags8a |= 0x6000;
                wrestler_slide(ctx->self, 4.0f);
            }
        } else if (ctx->self->anim_player[9] < ctx->self->anim_frame) {
            wrestler_slide(ctx->self, 8.0f);
        }
        ctx->self->flags8a |= 0x6000;
        func_80135E90(ctx->self);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80137464: states 0x26 / 0x27, a swing of the held weapon (0x26 light, 0x27 hard). Step 0
// the animation 7818 (7822 with flags_ef 0x02), +1 in 0x27, and the generic move by the animation
// that is playing (7818 -> 20, 7819 -> 21, 7822 -> 23, 7823 -> 24). Step 1 the hit test (kind 3): a
// hit lands with strike flags 0x200 (step 2). Steps 1-2 the slide (2.0), bounds and the events.
// No Mercy: state_26_weapon_swing (0x80123FDC). The animation is one of four fixed ids by flags_ef
// 0x02 and the state (No Mercy 12490 / 12491 + 5 x the weapon family); the generic move is chosen
// from the animation id now playing (No Mercy 107 / 108 by the state); steps 1-2 also slide the
// wrestler by 2.0 (wrestler_slide) before the bounds (func_80135E90); strike_hit_test takes (w, kind)
// and strike_land the record.
void state_26_weapon_swing(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 anim = ((w->flags_ef & 2) ? 7822 : 7818) + (w->state == 39 ? 1 : 0);  // ? flags_ef 0x02
        wrestler_set_anim(w, anim, 3);
        s32 move;
        switch (ctx->self->anim_id) {
        case 7818: move = 20; break;
        case 7819: move = 21; break;
        case 7822: move = 23; break;
        case 7823: move = 24; break;
        default:
            // ? the original passes a register it never set here (s1, the caller's value)
            VP_UNPORTED("anim_id is not one of the four swings after wrestler_set_anim");
        }
        wrestler_set_generic_move(ctx->self, move);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        s32 t = strike_hit_test(w, 3);
        if (t != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], 0x200);
        }
        break;
    }
    case 2:
        break;
    default:
        return;
    }
    wrestler_slide(ctx->self, 2.0f);
    func_80135E90(ctx->self);
    move_event(ctx, 0);
}

// N64 0x80137710: states 0x29 / 0x2A, breaking up a pin or hold (0x2A from the run). Step 0
// func_801509CC, then move 0xDE (0xDF in 0x2A) in the wrestler's style. Step 1 clears the frame
// bit, hit test kind 20: statistics, and the hit wrestler is freed: with +0x72 bit 0x01 (in a hold)
// a carrier (0x8A) gets state_flags 0x04 and the breaker as pair_other, anyone else state_flags
// 0x10; without it, its opponent gets state_flags 0x10. hits_taken clears. Steps 1-2 bounds and events.
// No Mercy: state_29_break_up (0x801241E0). No weapon case (No Mercy move 104 with flags_ef 0x01):
// step 0 calls func_801509CC first and always starts move 0xDE / 0xDF; no referee case (No Mercy
// flags_e9 0x04, kind 23, stay_flags): one hit test, kind 20; the hold test is +0x72 bit 0x01 (No
// Mercy flags80 0x40); the carrier is 0x8A; pair_other is set from ctx->self->slot; stats_count
// takes (w, kind); bounds via func_80135E90.
void state_29_break_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        func_801509CC(w);
        wrestler_start_move(ctx->self, ctx->slot, ctx->self->state == 42 ? 0xDF : 0xDE);
        wrestler_set_anim(ctx->self, anim_style(ctx->self, 0), 3);
        ctx->self->state_step++;
        return;
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 t = strike_hit_test(ctx->self, 20);
        if (t != -1) {
            stats_count(ctx->self, 0);
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            Wrestler *x = &g_wrestlers[t];
            if (wf<u8>(x, 0x72) & 1) {  // ? in a hold (No Mercy's flags80 0x40)
                if (x->state == 138) {  // carrying (No Mercy CarryAttacker)
                    x->state_flags |= 4;
                    x->pair_other = ctx->self->slot;
                } else {
                    x->state_flags |= 0x10;
                }
            } else {
                s32 o = x->opponent;
                // The original does not check the slot.
                if ((u32)o >= 4)
                    VP_UNPORTED("the hit wrestler's opponent is past the four wrestlers");
                g_wrestlers[o].state_flags |= 0x10;
            }
            ctx->self->hits_taken = 0;
            ctx->self->state_step++;
        }
        break;
    }
    case 2:
        break;
    default:
        return;
    }
    func_80135E90(ctx->self);
    move_event(ctx, 0);
}

// N64 0x80137DD4: states 0xAC / 0xAD, a strike from a raised place at the floor. Step 0 clears the
// slot's frame bit and starts 8255 with generic move 85 (0xAC) or 8256 with move 86 (0xAD). Step 1
// the hit test (kind 24): a hit lands with strike flags 0x800000 (step 2). Steps 1-2 the slide (2.0),
// keep_in_bounds_self (2.0, joints 2) and the events.
// No Mercy: state_BF_strike_raised_at_floor (0x80124720). Two states share it here, with 8255 / 85 and
// 8256 / 86 (No Mercy one, 13067 / 73); the frame bit is cleared in step 0 (No Mercy step 1); the hit
// test is kind 24 (No Mercy 27) with strike_hit_test (w, kind); strike_land takes the record.
void state_AC_strike_raised_at_floor(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(0x80174EF4, mem_u32(0x80174EF4) & ~mem_u32(0x801543BC + 4u * (u32)ctx->slot));
        s32 anim, move;
        if (w->state == 172) {
            anim = 8255;
            move = 85;
        } else {
            anim = 8256;
            move = 86;
        }
        wrestler_set_anim(ctx->self, anim, 3);
        wrestler_set_generic_move(ctx->self, move);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        s32 t = strike_hit_test(w, 24);
        if (t != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)t >= 4)
                VP_UNPORTED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[t], 0x800000);
        }
        break;
    }
    case 2:
        break;
    default:
        return;
    }
    wrestler_slide(ctx->self, 2.0f);
    keep_in_bounds_self(ctx->self, 2.0f, 0, 2);
    move_event(ctx, 0);
}

// N64 0x80141E0C: the animation of the current move in the wrestler's style: the s16 table at
// 0x8016D0B0 indexed by +0x2EA (No Mercy's move_anim) plus `variant` plus 8278.
// No Mercy: anim_style (0x80130878). Table 0x8016D0B0 (No Mercy 0x8015A700), index at +0x2EA (No Mercy
// +0x30A), base 8278 (No Mercy 13090).
s32 anim_style(const Wrestler *w, s32 variant) {
    s16 move_anim = wf<s16>(const_cast<Wrestler *>(w), 0x2EA);
    return mem_s16(0x8016D0B0 + (u32)(2 * (s32)move_anim)) + variant + 8278;
}

}  // namespace vpw2
