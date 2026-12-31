// vp_strike.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_strike.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F62B4: off balance (state 0x36).
// - Every frame: the slide (4), the bounds (scale 2, joints 0xFFFFE) and the timed press.
// - Step 0 plays 7869.
// - Step 1 waits for the countdown, then plays 7870.
// - Step 2 waits for the countdown, then stands.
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
        wrestler_set_state_now(w, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800F6674: blocking with R (state 0x4F).
// - Every frame: the slide (4) and the bounds (scale 1, joints 2).
// - Step 0 sets pose_flags 0x100, starts the block pose (anim_pick 2) and clears count_timer.
// - Step 1 (pose_flags 0x100) turns toward the opponent and counts up (cap 100), holds 5 frames, then
//   releasing R (or match_play_stopped) plays the release pose (anim_pick 1, count_timer 100, step 2).
// - Step 2 (pose_flags 0x100) turns and after 106 stands.
// - Step 3 is a dive stopped by the block (set by dive_counter): 7460.
// - Step 4 its end: move_event 71 (the blocker takes the damage of the generic move at entry 7 of
//   0x80154340, the diver as attacker).
// No Mercy: state_4C_block (0x800E8A70).
// - No ladder steps 5-7 and no ladder_pose: the slide and the bounds run for every step (No Mercy
//   only below step 5), before the switch.
// - pose_flags 0x100 is set inside steps 0-2 only, after the slide and bounds (No Mercy sets it for
//   steps 0-4 first); steps 3 and 4 do not clear pose_flags 0x100 (No Mercy clears it in both).
// - The turn target is ctx->facing_to_opponent (ctx +0x38).
void state_4F_block(WrestlerCtx *ctx) {
    wrestler_slide(ctx->self, 4.0f);
    keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    switch (ctx->self->state_step) {
    case 0:
        ctx->self->pose_flags |= pose_flags::HeadLook;
        wrestler_set_anim(ctx->self, anim_pick(ctx, 2, 0), 3);
        ctx->self->count_timer = 0;
        ctx->self->state_step = ctx->self->state_step + 1;
        return;
    case 1:
        ctx->self->pose_flags |= pose_flags::HeadLook;
        wrestler_turn_toward(ctx->self, ctx->facing_to_opponent, 341, 512);
        ctx->self->count_timer = (u16)(ctx->self->count_timer + 1);
        if ((s16)ctx->self->count_timer < 5)
            return;
        if (!((s16)ctx->self->count_timer < 100))
            ctx->self->count_timer = 100;
        // R still held: keep blocking unless match_play_stopped (No Mercy's match_play_stopped) says so.
        if ((ctx->buttons & btn::R) && match_play_stopped() == 0)
            return;
        wrestler_set_anim(ctx->self, anim_pick(ctx, 1, 0), 3);
        ctx->self->count_timer = 100;
        ctx->self->state_step = ctx->self->state_step + 1;
        return;
    case 2:
        ctx->self->pose_flags |= pose_flags::HeadLook;
        wrestler_turn_toward(ctx->self, ctx->facing_to_opponent, 341, 512);
        ctx->self->count_timer = (u16)(ctx->self->count_timer + 1);
        if ((s16)ctx->self->count_timer < 106)
            return;
        wrestler_set_state_now(ctx->self, state::Standing);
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

// N64 0x800F92F8: the state step (or the next one with -1) and update_flags bit 0 (run again this
// frame).
// No Mercy: wrestler_set_step (0x800EB948). No difference found.
void wrestler_set_step(Wrestler *w, s32 step) {
    if (step != -1)
        w->state_step = (s16)step;
    else
        w->state_step = (s16)(w->state_step + 1);
    w->update_flags |= update_flags::RunAgain;
}

// N64 0x800F937C: whether `opp`'s body is within `reach` of w's point_120 (ground attacks, break-ups,
// the flip and pick-up of a downed opponent, and the like).
// - The opponent's body is a lying body (lying_body_axis) when it is down (place_action_flags 0x200), with
//   pose_flags 0x2000, or with mode 1; else a 33-unit disc at its facing around its point_120.
// - *angle (when given) gets the direction to the body's centre.
// No Mercy: body_in_reach (0x800EB970).
// - The down test is place_action_flags 0x200 (No Mercy action_flags 0x08).
// - The body record here is rx, ry, rz, angle (+0x0C), centre (+0x10) and a fourth word (+0x1C,
//   copied from opp +0xD4), where No Mercy's is rx, ry, rz, centre, angle.
// - The disc leaves ry unset (No Mercy writes 0).
// - The centre-distance call is line_xz and its result is read as the second word (distance) and
//   fourth word (angle, an s32) of a 16-byte record, where No Mercy's segment_distance reads
//   out[4] / out[7].
s32 body_in_reach(Wrestler *w, Wrestler *opp, f32 reach, s32 *angle, s32 mode) {
    // The body record lying_body_axis / body_radius_toward use (No Mercy's Body, laid out differently).
    Body body = {};  // w1c: ? copied from opp +0xD4; not read by body_radius_toward as far as its pseudocode shows
    if ((opp->place_action_flags & place_action_flags::Down) || ((opp->pose_flags >> 13) & 1) || mode == 1) {
        lying_body_axis(opp, &body, 0);
    } else {
        // ? body.ry (+0x04) is left unset by the asm (stack garbage); zero here.
        body.rx = 33.0f;
        body.rz = 33.0f;
        body.angle = opp->facing;
        body.center = opp->point_120;
        body.w1c = opp->point_120_w;
    }
    f32 body_dist = body_radius_toward(&body, &w->point_120);
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    line_xz(&w->point_120, &body.center, &rel);
    if (angle) {
        s32 rel_angle;
        std::memcpy(&rel_angle, &rel.w, 4);
        *angle = rel_angle;
    }
    return (rel.y < body_dist + reach) ? 1 : 0;
}

// N64 0x800F9598: the point on the apron line (x or z = +-265) of the wrestler's ring zone, from
// its point_120 (y left as it was).
// No Mercy: apron_line_pos (0x800EBBF4). No difference found.
void apron_line_pos(const Wrestler *w, Vec3 *out) {
    out->x = w->point_120.x;
    out->z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: out->z = 265.0f; break;
    case ring_side::Right: out->x = 265.0f; break;
    case ring_side::Near: out->z = -265.0f; break;
    case ring_side::Left: out->x = -265.0f; break;
    default: break;
    }
}

// N64 0x80130968: adds to the spirit meter unless it is in a fixed mode (meter_flags & 0x0F): 100 and
// above gives SPECIAL (meter_flags 0x02, 600 frames; 99 with role_flags 0x01), 0 and below the empty
// meter (meter_flags 0x01, spirit 0, 300 frames).
// No Mercy: wrestler_add_spirit (0x8011D05C). The blocking mask is always 0x0F (No Mercy 0x07, or
// 0x05 in the cage, location 0x400).
void wrestler_add_spirit(Wrestler *w, s32 n) {
    if (w->meter_flags & (meter_flags::SpiritEmpty | meter_flags::Special | meter_flags::FinisherMode | meter_flags::FinisherTauntBoost))
        return;
    w->spirit = (s16)(w->spirit + n);
    if (w->spirit >= 100) {
        if (w->role_flags & role_flags::RingsideAlly) {
            w->spirit = 99;
        } else {
            w->spirit = 100;
            w->spirit_timer = 600;
            w->meter_flags |= meter_flags::Special;
        }
    }
    if (w->spirit <= 0) {
        w->spirit = 0;
        w->spirit_timer = 300;
        w->meter_flags |= meter_flags::SpiritEmpty;
    }
}

// N64 0x80133C00: a wrestler's reach per joint 1-19 for the strike tests (0x801758E4, 100 x slot):
// the wider of the joint box's x and z extents (0x8009D650 + 2480 x slot + 124 x joint), halved,
// times the joint's scale (0x80153990 + 4 x joint).
// No Mercy: wrestler_bbox (0x80120560).
// - The tables and strides are this game's (out 100 x slot, box 2480 x slot).
// - The half is taken in f64 and stored, then multiplied by the scale in f32 (No Mercy multiplies by
//   scale x 0.5 in one f64 expression).
// - No 20th entry (No Mercy writes 180 at +76).
void wrestler_bbox(Wrestler *w) {
    s32 slot = w->slot;
    u32 radii = A_JOINT_RADIUS + 100u * (u32)slot;
    u32 boxes = 0x8009D650 + 2480u * (u32)slot;
    for (s32 j = 1; j < 20; j++) {
        u32 joint_box = boxes + 124u * (u32)j;
        u32 radius_addr = radii + 4u * (u32)(j - 1);
        f32 x_extent = absf(mem_f32(joint_box) - mem_f32(joint_box + 0xC));
        f32 z_extent = absf(mem_f32(joint_box + 8) - mem_f32(joint_box + 0x14));
        f64 wider = (z_extent < x_extent) ? (f64)x_extent : (f64)z_extent;
        mem_wf32(radius_addr, (f32)(wider * 0.5));
        mem_wf32(radius_addr, mem_f32(radius_addr) * mem_f32(0x80153990 + 4u * (u32)j));
    }
}

// N64 0x80133D2C: the wrestler a strike of kind `kind` reaches this frame (its slot), or -1.
// - Only inside the move's active window (anim_player +8 to +9).
// - For each candidate (hit_candidates, at most 3), by kind:
//   - 2: the current opponent in the same place.
//   - 4 / 20: any candidate.
//   - 3: the whole held weapon (weapon_mid_point: its middle, half its length as the reach) against the
//     target's joints 1 and 5 after a 350 body check.
//   - 5-16 / 25: the move's joint lists (0x80153A28 by the move's bytes 13-15) against joints 1 and 5.
//   - 1 / 17-19 / 21 / 22: the move's limb segments (two points per limb from +0x248) against joints
//     1 and 5.
//   - 23 / 24: the move's joints against joint 1 with 10/13 of its radius.
// - Radii are the 0x801758E0 table (wrestler_bbox). Place pairs (place_action_flags 0x08 / 0x10 / 0x20 / 0x40)
//   gate every kind but 4 / 20 and 23 / 24.
// No Mercy: strike_hit_test (0x8012069C). Largely different:
// - Two arguments (no object argument).
// - The window applies to every kind (No Mercy skips it for kind 24, the thrown object).
// - Candidates are wrestlers only (no 100 + object targets, no height window from the joints'
//   lowest y).
// - The body pre-check is vec_xz_within at 180 (350 for kind 3) between the point_120s with a
//   place-pair gate (none for 23 / 24), where No Mercy uses dist_to <= 460.
// - The hit test is vec_xz_within of a point against the target's joint 1 / joint 5 with the summed
//   radii, where No Mercy loops its target-joint list with dist_to and a height window.
// - The kind-to-path mapping differs (kinds 1 / 17-19 / 21 / 22 use limb segments from +0x248;
//   23 / 24 a scaled radius; 4 / 20 return at once; No Mercy's 28 / 31 do not exist, kinds over 25
//   test nothing).
// - Kinds 5 / 8 / 9 / 12 and 15 / 16 add per-kind conditions on the last active frame (place_action_flags
//   0x200 / state 0x8A) and a y-distance check.
// - The result is the target's slot field.
s32 strike_hit_test(Wrestler *w, s32 kind) {
    if (w->anim_frame < w->anim_player[8])
        return -1;
    if (w->anim_player[9] < w->anim_frame)
        return -1;
    s32 candidates[4];
    hit_candidates(w, kind, candidates);
    if (candidates[0] == -1)
        return -1;
    // Joint j's point (16-byte records from +0xB8; joint 1 is point_120, joint 5 +0x108) and the
    // per-slot joint radii wrestler_bbox fills (joint j at 0x801758E0 + 100 x slot + 4 x j).
    auto joint = [](Wrestler *who, s32 j) -> Vec3 * { return (Vec3 *)((u8 *)who + 184 + 16 * j); };
    auto radius = [](s32 slot, s32 j) -> f32 { return mem_f32(A_JOINT_RADIUS_1BASED + (u32)(100 * slot) + (u32)(4 * j)); };
    // sp+0x20 / sp+0x30: the two test points. ? On the limb-segment path a limb byte outside 1-19
    // leaves them as they were (stack garbage on the first use); zero here.
    Vec4 point_a = {}, point_b = {};
    u32 in_5_25 = (u32)(kind - 5) < 21;
    for (s32 i = 0; candidates[i] != -1; i++) {
        s32 target = candidates[i];
        // The original does not check the candidate before indexing the wrestlers.
        if ((u32)target >= 4)
            VP_UNDECOMPILED("strike_hit_test: candidate outside the four wrestlers");
        Wrestler *o = &g_wrestlers[target];
        if ((u32)(kind - 1) >= 25)
            continue;
        u16 w_place = w->place_action_flags;
        u16 o_place = o->place_action_flags;
        switch (kind) {
        case 2:
            if (o->slot == w->opponent && (w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
                return o->slot;
            continue;
        case 4: case 20:
            return o->slot;
        case 3: {  // the whole held weapon
            if (!(((w_place & place_action_flags::InRing) && (o_place & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::RaisedPlace))) ||
                  ((w_place & place_action_flags::OnFloor) && (o_place & (place_action_flags::OnApron | place_action_flags::OnFloor | place_action_flags::RaisedPlace))) ||
                  ((w_place & place_action_flags::RaisedPlace) && (o_place & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::RaisedPlace)))))
                continue;
            if (!vec_xz_within(&w->point_120, &o->point_120, 350.0f, nullptr))
                continue;
            f32 tip = weapon_mid_point(w, (Vec3 *)&point_a);
            if (vec_xz_within((Vec3 *)&point_a, &o->point_120, tip + mem_f32(A_JOINT_RADIUS + 100u * (u32)o->slot), nullptr))
                return o->slot;
            tip = weapon_mid_point(w, (Vec3 *)&point_a);
            if (vec_xz_within((Vec3 *)&point_a, joint(o, 5), tip + mem_f32(0x801758F4 + 100u * (u32)o->slot), nullptr))
                return o->slot;
            continue;
        }
        case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15:
        case 16: case 25: {  // the move's joint lists
            if (!(((w_place & place_action_flags::InRing) && (o_place & (place_action_flags::InRing | place_action_flags::OnApron))) ||
                  ((w_place & place_action_flags::OnApron) && (o_place & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::OnFloor))) ||
                  ((w_place & place_action_flags::OnFloor) && (o_place & place_action_flags::OnFloor)) ||
                  ((w_place & place_action_flags::RaisedPlace) && (o_place & place_action_flags::RaisedPlace))))
                continue;
            if (!vec_xz_within(&w->point_120, &o->point_120, 180.0f, nullptr))
                continue;
            for (s32 k = 0; k < 3; k++) {
                u32 joint_list = mem_u32(0x80153A28 + 4u * (u32)(s32)mem_s8(w->move + 13 + (u32)k));
                for (; mem_s8(joint_list) != -1; joint_list++) {
                    s32 j = mem_s8(joint_list);
                    // Against the target's joint 1 (point_120). Kind cases from the table at 0x80157400.
                    f32 reach = radius(w->slot, j) + mem_f32(A_JOINT_RADIUS + 100u * (u32)o->slot);
                    if (vec_xz_within(joint(w, j), &o->point_120, reach, nullptr) && in_5_25) {
                        switch (kind) {
                        case 5: case 8: case 9: case 12:
                            if (w->anim_frame == w->anim_player[9] && (o->place_action_flags & place_action_flags::Down))
                                return o->slot;
                            if (absf(joint(w, j)->y - o->point_120.y) < reach)
                                return o->slot;
                            break;
                        case 6: case 7: case 10: case 11: case 13: case 14: case 25:
                            return o->slot;
                        case 15: case 16:
                            if (w->anim_frame == w->anim_player[9])
                                return o->slot;
                            if (o->state != state::CarryAttacker)
                                return o->slot;
                            break;
                        default:
                            break;
                        }
                    }
                    // Against the target's joint 5. Kind cases from the table at 0x80157458.
                    reach = radius(w->slot, j) + mem_f32(0x801758F4 + 100u * (u32)o->slot);
                    if (vec_xz_within(joint(w, j), joint(o, 5), reach, nullptr) && in_5_25) {
                        switch (kind) {
                        case 5: case 8: case 9: case 12:
                            if (w->anim_frame == w->anim_player[9] && (o->place_action_flags & place_action_flags::Down))
                                return o->slot;
                            if (absf(joint(w, j)->y - joint(o, 5)->y) < reach)
                                return o->slot;
                            break;
                        case 6: case 7: case 10: case 11: case 13: case 14: case 25:
                            return o->slot;
                        case 15: case 16:
                            if (w->anim_frame == w->anim_player[9])
                                return o->slot;
                            if (o->state != state::CarryAttacker)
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
            if (!(((w_place & place_action_flags::InRing) && (o_place & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::RaisedPlace))) ||
                  ((w_place & place_action_flags::OnApron) && (o_place & place_action_flags::AnyPlace)) ||
                  ((w_place & place_action_flags::OnFloor) && (o_place & place_action_flags::OnFloor)) ||
                  ((w_place & place_action_flags::RaisedPlace) && (o_place & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::RaisedPlace)))))
                continue;
            if (!vec_xz_within(&w->point_120, &o->point_120, 180.0f, nullptr))
                continue;
            for (s32 k = 0; k < 3; k++) {
                s32 j = mem_s8(w->move + 13 + (u32)k);
                // The two points of limb j: the joint itself, or two 16-byte entries of the array at
                // +0x248 (an N64 pointer).
                u32 segments = w->joint_pts2;
                u32 offset_a = 0, offset_b = 0;
                switch (j) {
                case 1: case 2: case 3: case 4: case 5: case 8: case 9: case 10: case 15: case 17: case 18:
                    std::memcpy(&point_a, joint(w, j), 16);
                    std::memcpy(&point_b, joint(w, j), 16);
                    break;
                case 6: offset_a = 96; offset_b = 128; break;
                case 7: offset_a = 112; offset_b = 96; break;
                case 11: offset_a = 176; offset_b = 144; break;
                case 12: offset_a = 192; offset_b = 176; break;
                case 13: offset_a = 208; offset_b = 240; break;
                case 14: offset_a = 224; offset_b = 208; break;
                case 16: offset_a = 256; offset_b = 272; break;
                case 19: offset_a = 304; offset_b = 256; break;
                default: break;  // ? point_a / point_b keep their last values
                }
                if (offset_a) {
                    point_a.x = mem_f32(segments + offset_a); point_a.y = mem_f32(segments + offset_a + 4);
                    point_a.z = mem_f32(segments + offset_a + 8); point_a.w = mem_f32(segments + offset_a + 12);
                    point_b.x = mem_f32(segments + offset_b); point_b.y = mem_f32(segments + offset_b + 4);
                    point_b.z = mem_f32(segments + offset_b + 8); point_b.w = mem_f32(segments + offset_b + 12);
                }
                f32 reach = radius(w->slot, j) + mem_f32(A_JOINT_RADIUS + 100u * (u32)o->slot);
                if (vec_xz_within((Vec3 *)&point_a, &o->point_120, reach, nullptr))
                    return o->slot;
                if (vec_xz_within((Vec3 *)&point_b, &o->point_120, reach, nullptr))
                    return o->slot;
                reach = radius(w->slot, j) + mem_f32(0x801758F4 + 100u * (u32)o->slot);
                if (vec_xz_within((Vec3 *)&point_a, joint(o, 5), reach, nullptr))
                    return o->slot;
                if (vec_xz_within((Vec3 *)&point_b, joint(o, 5), reach, nullptr))
                    return o->slot;
            }
            continue;
        }
        case 23: case 24: {  // the move's joints against joint 1 at 10/13 of its radius
            if (!vec_xz_within(&w->point_120, &o->point_120, 180.0f, nullptr))
                continue;
            for (s32 k = 0; k < 3; k++) {
                s32 j = mem_s8(w->move + 13 + (u32)k);
                f32 reach = (f32)((f64)radius(w->slot, j) +
                                  (f64)mem_f32(A_JOINT_RADIUS + 100u * (u32)o->slot) * 0.7692307692307692);
                if (vec_xz_within(joint(w, j), &o->point_120, reach, nullptr))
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

// N64 0x80135504: defender d (blocking, or with the timed R) countering attacker w's strike.
// - Refused for a partner.
// - With pose_flags 0x02 on d (the strike from behind) d dodges alone (sfx 300, state 0x71), refused in
//   0x4F and from attacker states that cannot be countered.
// - Otherwise d's counter_bits get the move's bit, sfx 300, and the pair goes into a counter:
//   0x6F / 0x70 for bits 0x7E000, 0x8F / 0x90 for 0x400 (grapple_flags 0x4020000) or 0x80000 (grapple_flags
//   0x4000000), 0x72 / 0x73 (leg caught) for bit 0x01 (moves 174 / 175), 0x6D / 0x6E otherwise
//   (after stats_count 1).
// - Counterable attacker states: 7 (not move 204, except for the dodge), 8, 0x22, 0x23, 0x26, 0x27,
//   0x2D-0x2F in the same place (place_action_flags 0x68 in common); 0x20 and 0xAC always.
// No Mercy: strike_counter_check (0x8012201C).
// - No strike_flags 0x100000 (thrown object) branches, no ladder (0xB7), cage (0xCC) or location 0x08
//   cases.
// - The dodge state is 0x71 and the sound 300 (No Mercy 0x68 and 21).
// - The counterable states add 0x2D-0x2F (same place) and 0xAC (always, No Mercy's 0xBF), and 0x20
//   is always counterable (No Mercy 0x20 and 0xBF / 0xCC the same).
// - The move bits are a different map (174 / 175 0x01, 186 0x02, 188 0x04, 190 0x08, 192-202
//   0x10-0x200, 219 0x400, 20 0x2000, 21 0x4000, 23 0x8000, 24 0x10000, 41 0x20000, 42 0x40000, 85
//   0x80000), so the weapon counter takes 0x7E000 (No Mercy 0x3800) and the floor grapple 0x400 /
//   0x80000 tested one after the other (No Mercy 0x4400 at once).
// - stats_count takes two arguments (d, 1).
s32 strike_counter_check(Wrestler *d, Wrestler *w) {
    if (d->partner == w->slot)
        return 0;
    if (d->pose_flags & pose_flags::FromBehind) {
        if (d->state == state::Blocking)
            return 0;
        s32 attacker_state = w->state;
        s32 counterable;  // 0: cannot be countered, 1: in the same place, 2: always
        if (attacker_state < state::StrikeAtRunner) {
            if (attacker_state >= state::Strike)
                counterable = 1;
            else if (attacker_state < state::RunningShoulderBlock)
                counterable = 0;
            else if (attacker_state < state::ApronDodge)
                counterable = 1;  // 7, 8
            else
                counterable = (attacker_state == state::ApronStrikeDownToFloor) ? 2 : 0;
        } else if (attacker_state >= state::KnockedDown) {
            counterable = (attacker_state == state::StrikeFromRaisedPlaceAtFloor) ? 2 : 0;
        } else if (attacker_state >= state::FloorStrikeAtApronOpponent) {
            counterable = 1;  // 0x2D-0x2F
        } else if (attacker_state >= state::WeaponGroundAttack) {
            counterable = 0;
        } else {
            counterable = (attacker_state >= state::WeaponSwingLight) ? 1 : 0;  // 0x26 / 0x27
        }
        if (counterable == 0)
            return 0;
        if (counterable == 1 && !(w->place_action_flags & d->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
            return 0;
        host_sfx_slot(d->slot, 300);
        wrestler_set_state_now(d, state::DiveDodge);
        return 1;
    }
    d->counter_bits = 0;
    {
        s32 attacker_state = w->state;
        s32 counterable;  // 0: cannot be countered, 1: in the same place, 2: always
        if (attacker_state < state::StrikeAtRunner) {
            if (attacker_state >= state::Strike)
                counterable = 1;
            else if (attacker_state == state::RunningWeaponStrike)
                counterable = 1;
            else if (attacker_state < state::ApronDodge)
                counterable = (attacker_state == state::RunningShoulderBlock && w->move_num != 204) ? 1 : 0;
            else
                counterable = (attacker_state == state::ApronStrikeDownToFloor) ? 2 : 0;
        } else if (attacker_state >= state::KnockedDown) {
            counterable = (attacker_state == state::StrikeFromRaisedPlaceAtFloor) ? 2 : 0;
        } else if (attacker_state >= state::FloorStrikeAtApronOpponent) {
            counterable = 1;
        } else if (attacker_state >= state::WeaponGroundAttack) {
            counterable = 0;
        } else {
            counterable = (attacker_state >= state::WeaponSwingLight) ? 1 : 0;
        }
        if (counterable == 0)
            return 0;
        if (counterable == 1 && !(w->place_action_flags & d->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)))
            return 0;
    }
    if ((u32)((u32)(u16)w->move_num - 174u) < 2u)
        d->counter_bits |= counter_bits::Kick;
    u32 move_bit;
    switch (w->move_num) {
    case 20: move_bit = counter_bits::WeaponSwing20; break;
    case 21: move_bit = counter_bits::WeaponSwing21; break;
    case 23: move_bit = counter_bits::WeaponSwing23; break;
    case 24: move_bit = counter_bits::WeaponSwing24; break;
    case 41: move_bit = counter_bits::WeaponStrike41; break;
    case 42: move_bit = counter_bits::WeaponStrike42; break;
    case 85: move_bit = counter_bits::Move85; break;
    case 186: move_bit = counter_bits::StrongStrike186; break;
    case 188: move_bit = counter_bits::StrongStrike188; break;
    case 190: move_bit = counter_bits::Lunge190; break;
    case 192: move_bit = counter_bits::Move192; break;
    case 194: move_bit = counter_bits::Move194; break;
    case 196: move_bit = counter_bits::Move196; break;
    case 198: move_bit = counter_bits::Move198; break;
    case 200: move_bit = counter_bits::Move200; break;
    case 202: move_bit = counter_bits::Move202; break;
    case 219: move_bit = counter_bits::Move219; break;
    default: move_bit = 0; break;
    }
    d->counter_bits |= move_bit;
    host_sfx_slot(d->slot, 300);
    if (d->counter_bits & counter_bits::WeaponSwing) {
        wrestler_pair_set_state_move(d, state::WeaponTakeAwayAttacker, w, state::WeaponTakeAwayDefender);
        return 1;
    }
    if (d->counter_bits & counter_bits::Move219) {
        wrestler_pair_set_state_move(d, state::GrappleFromFloorAttacker, w, state::GrappleFromFloorDefender);
        d->grapple_flags = grapple_flags::FloorToApron | grapple_flags::CounterGrab;
        return 1;
    }
    if (d->counter_bits & counter_bits::Move85) {
        wrestler_pair_set_state_move(d, state::GrappleFromFloorAttacker, w, state::GrappleFromFloorDefender);
        d->grapple_flags = grapple_flags::CounterGrab;
        return 1;
    }
    stats_count(d, hit_stat::Reversal);
    if (d->counter_bits & counter_bits::Kick)
        wrestler_pair_set_state_move(d, state::CaughtLegHolder, w, state::CaughtLegHeld);
    else
        wrestler_pair_set_state_move(d, state::StrikeCounterAttacker, w, state::StrikeCounterDefender);
    return 1;
}

// N64 0x801359AC: where `other` is around w: pose_flags 0x02 and 0x04 cleared; the angle from w's
// point_120 to other's (line_xz's fourth word); 0x02 when that is a quarter turn (1024) or
// more off w's facing (other behind w), 0x04 when the signed difference is negative.
// No Mercy: relative_side (0x801225CC). No difference found.
void relative_side(Wrestler *w, const Wrestler *other) {
    w->pose_flags &= (u16)~(pose_flags::FromBehind | pose_flags::CounterClockwise);
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    line_xz(&w->point_120, &other->point_120, &rel);
    s32 angle;
    std::memcpy(&angle, &rel.w, 4);
    if (abs_i(angle_diff(w->facing, angle)) >= 1024)
        w->pose_flags |= pose_flags::FromBehind;
    if (angle_diff(w->facing, angle) < 0)
        w->pose_flags |= pose_flags::CounterClockwise;
}

// N64 0x80135A34: which side the strike comes from.
// - The attacker's facing (reversed for the moves from behind: 219, 269-271, 278, and 207 when its
//   record has flag 0x100000 at +0x1C), halfway toward the direction to the defender.
// - When the defender faces within a quarter turn of that (its back to the strike) it is hit from
//   behind: pose_flags 0x02, strike_flags 0x10000, hit_flags 0x800000.
// No Mercy: relative_facing (0x8012265C).
// - Two arguments: no `no_reversal` parameter (the reversal is always tested).
// - Move 61 is not in the reversed list and there is no cage (location 0x400) reversal.
// - Move 207's flag is read at record +0x1C (No Mercy +0x20).
// - The direction to the defender is the angle out of line_xz (No Mercy angle_to).
// - The hit_flags bit is 0x800000 (No Mercy 0x2000000).
void relative_facing(const Wrestler *w, Wrestler *d) {
    d->pose_flags &= (u16)~pose_flags::FromBehind;
    s32 move = w->move_num;
    s32 reversed;
    if (move < 272) {
        if (move >= 269)
            reversed = 1;
        else if (move == 207)
            reversed = (mem_u32(w->move + 0x1C) & 0x100000) != 0;
        else
            reversed = move == 219;
    } else {
        reversed = move == 278;
    }
    s32 base_facing = reversed ? angle_add(w->facing, 2048) : w->facing;
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    line_xz(&w->point_120, &d->point_120, &rel);
    s32 angle_to_d;
    std::memcpy(&angle_to_d, &rel.w, 4);
    s32 diff = angle_diff(angle_to_d, base_facing);  // angle_diff
    s32 mid = angle_add(base_facing, diff / 2);
    if (abs_i(angle_diff(d->facing, mid)) < 1024) {
        d->pose_flags |= pose_flags::FromBehind;
        d->strike_flags |= strike_flags::FromBehind;
        d->hit_flags |= hit_flags::FromBehind;
    }
}

// N64 0x80135F70: state 0x1A, the strike off the corner's rebound.
// - Step 0: move 207 at the corner (corner_place by dir) with its style animation.
// - Step 1 turns (341 a frame) to the corner table's facing (0x80153C30 for a move with record flag
//   0x100000, else 0x80153C40).
// - Step 2: the hit test (kind 1), strike_land with 0x8000 on a hit.
// - Steps 2-3: pose_flags 0x40 in the window of a move with record flag 0x4000, then move_event 0x400.
// No Mercy: state_1A_corner_rebound_strike (0x80122B6C).
// - strike_hit_test takes (w, kind) and strike_land the target's record (No Mercy (w, 0, kind) and
//   the slot).
// - The move's flags are read at record +0x1C (No Mercy +0x20).
// - Facing tables and globals at this game's addresses.
void state_1A_corner_rebound_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        corner_place(w, w->dir, 0);
        wrestler_start_move(ctx->self, ctx->self->slot, 207);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 2);
        ctx->self->state_step++;
        return;
    case 1: {
        u32 table = (mem_u32(w->move + 0x1C) & 0x100000) ? A_CORNER_OUT_ANGLES : A_CORNER_IN_ANGLES;  // facings by corner
        if (wrestler_turn_toward(w, mem_s32(table + 4u * (u32)(s32)w->dir), 341, 0))
            ctx->self->state_step++;
        return;
    }
    case 2: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 target = strike_hit_test(ctx->self, 1);
        if (target != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)target >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[target], strike_flags::CornerRebound);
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
        w->pose_flags |= pose_flags::Airborne;
    move_event(ctx, 0x400);
}

// N64 0x8013614C: state 0x07, the running strike (shoulder block and kin).
// - Step 0 the move: both with place_action_flags 0x08 at an opponent with place_action_flags 0x800 and run_flags 0x28,
//   or in state 24, 200; at one with frame_flags 0x08, 204; else 196 (192 with run_flags 0x04); +2 with ctx
//   +0x24 bit 0x8000 (not for 204); then step 2.
// - Step 1: the move's follow-up (record +4), facing the opponent (ctx +0x38).
// - Step 2: its animation (mode 1); when no wrestler in play has misc_flags 0x10, both in a matching
//   place (place_action_flags 0x08 at 0x18, or 0x20 at 0x20), both role_flags 0x08, the opponent without
//   place_action_flags 0x200, within 200 and faced within 114, misc_flags 0x10.
// - Step 3 the hit test (kind 1): strike_land with 0x10 for 200 / 202, 0x4000 for 204, else 0x08.
// - Then strike_slide, the bounds and the events.
// No Mercy: state_07_running_shoulder_block (0x80122D24).
// - Place tests on place_action_flags (0x08 both, the opponent's 0x800 for No Mercy's action_flags 0x20, 0x18 / 0x20
//   for No Mercy's location 1 / 3 / 4, 0x200 for action_flags 0x08).
// - run_flags 0x28 is read as part of the 32-bit word at +0x58.
// - role_flags 0x08 (No Mercy 0x10).
// - The distance and angle in step 2 come from vec_xz_within(&point_120, &o->point_120, 200) (true
//   when the distance <= 200.0 in f32) where No Mercy compares w->opp_distance (f64) and
//   facing_to_opponent.
// - Step 1 faces ctx +0x38 (No Mercy the wrestler's facing_to_opponent).
// - strike_hit_test takes (w, kind) and strike_land the target's record.
void state_07_running_shoulder_block(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0: {
        Wrestler *w = ctx->self;
        Wrestler *o = ctx->rec_a;
        s32 move;
        if ((w->place_action_flags & o->place_action_flags & place_action_flags::InRing) &&
            (((o->place_action_flags & place_action_flags::Running) &&
              (((u32)o->scratch_flags << 16 | o->run_flags) & (run_flags::ToCorner | run_flags::Whipped)) ==
                  (run_flags::ToCorner | run_flags::Whipped)) ||
             o->state == state::SlumpedInCorner))
            move = 200;
        else if ((w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (o->frame_flags & frame_flags::HeldUpsideDown))
            move = 204;
        else
            move = (w->run_flags & run_flags::AtOpponent) ? 192 : 196;
        if (move != 204 && (ctx->held2 & btn::A))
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
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 1);
        s32 i;
        for (i = 0; i < 4; i++)
            if (g_wrestlers[i].roster_id != -1 && (g_wrestlers[i].misc_flags & misc_flags::RunStrikeCamera))
                break;
        if (i == 4) {
            Wrestler *w = ctx->self;
            Wrestler *o = ctx->rec_a;
            bool place = ((w->place_action_flags & place_action_flags::InRing) && (o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron))) ||
                         ((w->place_action_flags & place_action_flags::OnFloor) && (o->place_action_flags & place_action_flags::OnFloor));
            if (place && (w->role_flags & o->role_flags & role_flags::Legal) && !(o->place_action_flags & place_action_flags::Down)) {
                Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
                if (vec_xz_within(&w->point_120, &o->point_120, 200.0f, &rel)) {
                    s32 angle;
                    std::memcpy(&angle, &rel.w, 4);
                    if (abs_i(angle_diff(ctx->self->facing, angle)) < 114)  // angle_diff
                        ctx->self->misc_flags |= misc_flags::RunStrikeCamera;
                }
            }
        }
        ctx->self->state_step++;
        [[fallthrough]];
    }
    case 3: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 target = strike_hit_test(ctx->self, 1);
        if (target != -1) {
            ctx->self->state_step++;
            s32 move = ctx->self->move_num;
            u32 flags = (move == 200 || move == 202) ? (u32)strike_flags::RunningAtWhippedOrSlumped
                                                     : (move == 204 ? (u32)strike_flags::RunningAtUpsideDown : (u32)strike_flags::ShoulderBlock);
            // The original does not check the slot.
            if ((u32)target >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[target], flags);
        }
        [[fallthrough]];
    }
    case 4:
        strike_slide(ctx->self);
        strike_keep_in_bounds(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8013649C: states 0x1F / 0x20 / 0x21, a strike from the apron (into the ring, down to the
// floor, along the apron).
// - Step 0: the move (218 / 219; 0x21 220, or 221 with pose_flags 0x04) and its style animation
//   (mode 2).
// - Step 1: the hit test (kinds 17 / 19 / 18), on a hit step 2 and strike_land (0x20 / 0x40 / 0x80).
// - Every step: the 2.0 slide, kept in bounds, and the events.
// No Mercy: state_1F_apron_strike (0x80123058). No difference found beyond the call shapes:
// - strike_hit_test takes (w, kind) and strike_land the target's record.
// - The state is re-read for each pick.
void state_1F_apron_strike(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0: {
        Wrestler *w = ctx->self;
        s32 move;
        if (w->state == state::ApronStrikeIntoRing)
            move = 218;
        else if (w->state == state::ApronStrikeDownToFloor)
            move = 219;
        else if (w->state == state::ApronStrikeAlongApron)
            move = (w->pose_flags & pose_flags::CounterClockwise) ? 221 : 220;
        else  // ? the asm leaves a2 unset for any other state (this handler serves only 0x1F-0x21)
            VP_UNDECOMPILED("state_1F_apron_strike: a state other than 0x1F-0x21 (move left unset)");
        wrestler_start_move(ctx->self, ctx->slot, move);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 2);
        ctx->self->state_step++;
        [[fallthrough]];
    }
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 state_id = ctx->self->state;
        s32 kind;
        if (state_id == state::ApronStrikeIntoRing)
            kind = 17;
        else if (state_id == state::ApronStrikeDownToFloor)
            kind = 19;
        else if (state_id == state::ApronStrikeAlongApron)
            kind = 18;
        else  // ? s1 is the caller's register for any other state
            VP_UNDECOMPILED("state_1F_apron_strike: a state other than 0x1F-0x21 (hit kind left unset)");
        s32 target = strike_hit_test(ctx->self, kind);
        if (target != -1) {
            ctx->self->state_step++;
            state_id = ctx->self->state;
            u32 flags;
            if (state_id == state::ApronStrikeIntoRing)
                flags = strike_flags::ApronIntoRing;
            else if (state_id == state::ApronStrikeDownToFloor)
                flags = strike_flags::ApronToFloor;
            else if (state_id == state::ApronStrikeAlongApron)
                flags = strike_flags::ApronAlong;
            else  // ? s2 is the caller's register for any other state
                VP_UNDECOMPILED("state_1F_apron_strike: a state other than 0x1F-0x21 (strike flags left unset)");
            // The original does not check the slot.
            if ((u32)target >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[target], flags);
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

// N64 0x801366F0: the A / B action start (state 0x22).
// - Step 0 clears the input history.
// - Step 1 walks (walk_step mode 0) and turns toward the opponent unless pose_flags 0x80 (cleared once
//   the animation has run out) or on the apron (place_action_flags 0x10), then reads the press kind:
//   - press_kind 0x0C == 0x04 becomes 0x53 (step 1).
//   - Held: across the ropes on the apron, 0x27 with a weapon, 0x2E at an opponent with place_action_flags 0x10
//     in the same ring zone (from place_action_flags 0x20, within 150, the way to it within 1024 of A_SIDE_IN_ANGLES),
//     else the strong strike 0x23.
//   - A tap: across the ropes on the apron, 0x26 with a weapon, 0x2D (as 0x2E), 0xAD (place_action_flags 0x20
//     at 0x40, within 140), 0xAC (0x40 at 0x20, within 160), 0x24 at a runner (place_action_flags 0x800)
//     sharing a place bit of 0x68 coming back head-on (facings 1537+ apart), 0x2B / 0x2C at one with
//     frame_flags 0x01 / 0x08 both with place_action_flags 0x08 within 180; else the weak strike (move 172 /
//     174 by distance 100, + 1 with press_kind 0x20) with its style animation, mode 3 (step 2).
// - Step 2: the hit test (kind 1, strike_land 1 on a hit, step 3).
// - Steps 2-3: the slide (2.0), bounds and move_event.
// No Mercy: state_22_strike (0x80123288).
// - walk_step mode 0 with ctx +0x30 as its f32 (No Mercy mode 2).
// - Turns and distances use ctx +0x38 / +0x30 (No Mercy the wrestler's).
// - The A-without-B test reads the 32-bit word at +0x6C.
// - Held: 0x2E before the strong strike (No Mercy has none).
// - Tap: no cage state (No Mercy 0xC9), 0x2D / 0xAD / 0xAC by place_action_flags places where No Mercy has only
//   0xBF (raised place at the floor, 160), the runner test is place_action_flags 0x800 and shared bits 0x68 (No
//   Mercy action_flags 0x20, 0x3C5), the slumped / upside-down tests read place_action_flags 0x08 on both (No Mercy
//   location 1 on both).
// - Step 2 has no turn toward the opponent before the hit window (No Mercy 22 / 11 a frame).
// - strike_hit_test takes (w, kind) and strike_land the target's record.
void state_22_strike(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        input_history_clear(ctx->slot);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        Wrestler *w = ctx->self;
        u16 old_pose_flags = w->pose_flags;
        bool walk = true;
        if (old_pose_flags & pose_flags::FromTaunt) {
            if (!(w->anim_frames_left > 0))
                w->pose_flags = old_pose_flags & (u16)~pose_flags::FromTaunt;
            if (ctx->self->pose_flags & pose_flags::FromTaunt)
                walk = false;
        }
        if (walk && !(ctx->self->place_action_flags & place_action_flags::OnApron)) {
            walk_step(ctx, ctx->buttons, 0, ctx->opp_distance);
            wrestler_turn_toward(ctx->self, ctx->facing_to_opponent, 341, 512);
        }
        input_press_kind(ctx->slot, &ctx->self->press_kind);
        w = ctx->self;
        u8 press = w->press_kind;
        if (!(press & (press_kind::Held | press_kind::Tapped)))
            return;
        // ? read as the 32-bit word at +0x6C (ground_side, frame_flags, press_kind, meter_flags): bits
        // 0xC00 are press_kind 0x0C.
        u32 word6c = (u32)w->ground_side << 24 | (u32)w->frame_flags << 16 | (u32)w->press_kind << 8 | w->meter_flags;
        if ((word6c & 0xC00) == 0x400) {
            wrestler_set_state_now(w, state::GrappleAttempt);
            ctx->self->state_step = 1;
            return;
        }
        if (press & press_kind::Held) {  // held
            u16 place = w->place_action_flags;
            if (place & place_action_flags::OnApron) {  // on the apron
                apron_strike_start(ctx);
                return;
            }
            if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
                wrestler_set_state_now(w, state::WeaponSwingHard);
                return;
            }
            Wrestler *o = ctx->rec_a;
            if ((place & place_action_flags::OnFloor) && (o->place_action_flags & place_action_flags::OnApron) && w->ring_zone == o->ring_zone &&
                (f64)ctx->opp_distance < 150.0 &&
                abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone), ctx->facing_to_opponent)) < 1024) {
                wrestler_set_state_now(w, state::FloorStrongStrikeAtApronOpponent);
                return;
            }
            wrestler_set_state_now(w, state::StrongStrike);
            return;
        }
        u16 place = w->place_action_flags;
        if (place & place_action_flags::OnApron) {  // on the apron
            apron_strike_start(ctx);
            return;
        }
        if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
            wrestler_set_state_now(w, state::WeaponSwingLight);
            return;
        }
        if (place & place_action_flags::OnFloor) {
            Wrestler *o = ctx->rec_a;
            if ((o->place_action_flags & place_action_flags::OnApron) && w->ring_zone == o->ring_zone && (f64)ctx->opp_distance < 150.0 &&
                abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone), ctx->facing_to_opponent)) < 1024) {
                wrestler_set_state_now(w, state::FloorStrikeAtApronOpponent);
                return;
            }
            if ((ctx->self->place_action_flags & place_action_flags::OnFloor) && (ctx->rec_a->place_action_flags & place_action_flags::RaisedPlace) &&
                (f64)ctx->opp_distance < 140.0 &&
                abs_i(angle_diff(ctx->facing_to_opponent, ctx->self->facing)) < 1024) {
                wrestler_set_state_now(ctx->self, state::StrikeFromFloorAtRaisedPlace);
                return;
            }
        }
        if ((ctx->self->place_action_flags & place_action_flags::RaisedPlace) && (ctx->rec_a->place_action_flags & place_action_flags::OnFloor) &&
            (f64)ctx->opp_distance < 160.0 &&
            abs_i(angle_diff(ctx->facing_to_opponent, ctx->self->facing)) < 1024) {
            wrestler_set_state_now(ctx->self, state::StrikeFromRaisedPlaceAtFloor);
            return;
        }
        {
            Wrestler *o = ctx->rec_a;
            if ((o->place_action_flags & place_action_flags::Running) &&
                (ctx->self->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) &&
                !(abs_i(angle_diff(ctx->self->facing, o->facing)) < 1537)) {
                wrestler_set_state_now(ctx->self, state::StrikeAtRunner);
                return;
            }
        }
        if ((ctx->rec_a->frame_flags & frame_flags::CornerSlumped) &&
            (ctx->self->place_action_flags & ctx->rec_a->place_action_flags & place_action_flags::InRing) &&
            (f64)ctx->opp_distance < 180.0) {
            wrestler_set_state_now(ctx->self, state::StrikeAtOpponentSlumpedInCorner);
            return;
        }
        if ((ctx->rec_a->frame_flags & frame_flags::HeldUpsideDown) &&
            (ctx->self->place_action_flags & ctx->rec_a->place_action_flags & place_action_flags::InRing) &&
            (f64)ctx->opp_distance < 180.0) {
            wrestler_set_state_now(ctx->self, state::StrikeAtOpponentHeldUpsideDown);
            return;
        }
        s32 move = ((f64)ctx->opp_distance < 100.0) ? 172 : 174;
        wrestler_start_move(ctx->self, ctx->slot, move + ((ctx->self->press_kind & press_kind::WithDirection) != 0));
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 3);
        ctx->self->state_step++;
        return;
    }
    case 2: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 target = strike_hit_test(ctx->self, 1);
        if (target != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)target >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[target], strike_flags::Weak);
        }
        [[fallthrough]];
    }
    case 3:
        wrestler_slide(ctx->self, 2.0f);
        strike_keep_in_bounds(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80136D04: the strong strike (state 0x23).
// - Step 0 picks the move (190 with press_kind 0x10, 188 with 0x20, else 186) and goes to step 2.
// - Step 1 (the counter-strike) uses the move's follow-up (record +4).
// - Step 2 starts the style animation (mode 3) and runs on into step 3: the hit test (kind 1,
//   strike_land with flags 2), then (and step 4) strike_slide, the bounds and move_event.
// No Mercy: state_23_strong_strike (0x801237A4).
// - Step 3 has no turn toward the opponent before the hit window (No Mercy 22 / 11 a frame).
// - strike_hit_test takes (w, kind) and strike_land the target's record.
void state_23_strong_strike(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0: {
        u8 press = ctx->self->press_kind;
        s32 move;
        if (press & press_kind::BothHeld)
            move = 190;
        else if (press & press_kind::WithDirection)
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
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 3);
        ctx->self->state_step++;
        [[fallthrough]];
    case 3: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 target = strike_hit_test(ctx->self, 1);
        if (target != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)target >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[target], strike_flags::Strong);
        }
        [[fallthrough]];
    }
    case 4:
        strike_slide(ctx->self);
        strike_keep_in_bounds(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80136E8C: state 0x24, the strike (move 205) at a runner coming head-on.
// - pose_flags 0x6000 throughout.
// - Step 0: the move and its style animation (mode 3).
// - Step 1: the hit test (kind 1; a hit lands with strike flags 0x04, step 2).
// - Steps 1-2: the slide (4.0), bounds and the events.
// No Mercy: state_24 (0x8012394C). No difference found beyond the call shapes: strike_hit_test takes
// (w, kind) and strike_land the target's record.
void state_24(WrestlerCtx *ctx) {
    ctx->self->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
    switch (ctx->self->state_step) {
    case 0:
        wrestler_start_move(ctx->self, ctx->self->slot, 205);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 3);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 target = strike_hit_test(ctx->self, 1);
        if (target != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)target >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[target], strike_flags::AtRunner);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(ctx->self, 4.0f);
        strike_keep_in_bounds(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80137930: state 0x2B, the strike at an opponent slumped in the corner.
// - Step 0: move 0xB0 (0xB1 with press_kind 0x20) and its style animation (mode 3).
// - Step 1: the hit test (kind 21), strike_land with 0x1000 on a hit (step 2).
// - Steps 1-2: the slide (2.0), bounds and the events.
// No Mercy: state_2B (0x801244C0). No difference found beyond the call shapes: strike_hit_test takes
// (w, kind) and strike_land the target's record.
void state_2B(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        wrestler_start_move(ctx->self, ctx->slot, ((ctx->self->press_kind & press_kind::WithDirection) ? 0xB1 : 0) | 0xB0);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 3);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 target = strike_hit_test(ctx->self, 21);
        if (target != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)target >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[target], strike_flags::AtCornerSlump);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(ctx->self, 2.0f);
        strike_keep_in_bounds(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80137A84: state 0x2C, the strike at an opponent held upside down.
// - Step 0: move 0xB2 (0xB3 with press_kind 0x20) and its style animation (mode 3).
// - Step 1: the hit test (kind 22), strike_land with 0x2000 on a hit (step 2).
// - Steps 1-2: the slide (2.0), bounds and the events.
// No Mercy: state_2C_strike_held_upside_down (0x801245F0). No difference found beyond the call
// shapes: strike_hit_test takes (w, kind) and strike_land the target's record.
void state_2C_strike_held_upside_down(WrestlerCtx *ctx) {
    switch (ctx->self->state_step) {
    case 0:
        wrestler_start_move(ctx->self, ctx->slot, ((ctx->self->press_kind & press_kind::WithDirection) ? 0xB3 : 0) | 0xB2);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 3);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 target = strike_hit_test(ctx->self, 22);
        if (target != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)target >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[target], strike_flags::AtUpsideDown);
        }
        [[fallthrough]];
    }
    case 2:
        wrestler_slide(ctx->self, 2.0f);
        strike_keep_in_bounds(ctx->self);  // the strike states' bounds (No Mercy strike_keep_in_bounds)
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80137F50: knocked down by a strike (state 0x30).
// - Step 0: the damage (apply_damage, unless hit_flags 0x80000), then the fall animation:
//   - A dive's landing (strike_flags 0x800), by the diver's (rec_c) move number: 87 / 256 / 257 / 263
//     / 268 / 271-273 / 275 / 278-281 set hit bit 0x20000 and fall 7921 (bit 0x200000, record flag
//     0x40) or 7872 (bit 0x100000); 265 / 266 fall 7921 with 0x220000; 261 / 262 / 264 / 269 / 274,
//     or a 1-in-10 chance with place_action_flags 0x08, go to 0x38 with hit bits 0x190000; the fall is mode
//     3, + 1 with hit bit 0x800000.
//   - Else by hit_flags: 0x40000 picks by the move's reaction (record +0x11: 7838 / 7840 / 7842 /
//     7844 / 7878 / 7846 for 0-5), 0x20040 strike_reaction_anim, 0x8000 the fall 7893 + 2 * record
//     +0x17, 0x80 its 7923 variant, 0x20 7264, 0x4 7264 (with 0x8 also bit 0x800000 flipped), 0x10
//     chance_roll 19 (7264 / 7262), 0x1 chance_roll 20 (7309 / 7308), 0x2 7309, 0x100 7924, 0x200
//     the apron fall 8165 (facing in toward the ring, placed on the line, mode 2), 0x1C00 state 0x79.
//   - Mode 2 with bits 0x13, else 3, + 1 for bit 0x800000 (hit from behind) without bits 0x201C3.
// - Step 1:
//   - Past 3/4 of the player's frames when lying, pose_flags 0x2000.
//   - Animation 7308 sets frame_flags 0x08, 7262-7263 frame_flags 0x01, 7878-7879 / 7895-7896
//     misc_flags 0x20.
//   - Without bits 0x13 the slide (4.0) and the bounds; pushed with place_action_flags 0x48, hit bits 0x281C0,
//     in the first 5 frames and knockdown_dir_from_zone, state 0x79.
//   - Then move_event 0x200.
// No Mercy: state_2D_knocked_down (0x80124AE4).
// - The damage call is apply_damage(rec_c, rec_c, w) (No Mercy apply_damage(rec_c, w)).
// - Of the diver's moves, 61 / 75 are not in the first group and 87 is.
// - The knockback chance tests place_action_flags 0x08 (No Mercy location 1).
// - The reaction switch has a case 0 (7838) and leaves the animation unset out of 0-5 (No Mercy
//   default 12531).
// - The move record and the hit move are read through rec_c->move (+0x11, +0x17) where No Mercy reads
//   w->hit_move.
// - The bit flipped and added for a hit from behind is 0x800000 (No Mercy 0x2000000).
// - No wall fall (No Mercy hit bit 0x8000000, 12868 with the zone's sound).
// - No cage check (g_match_type 0x10000) before the over-the-rope knockdown.
// - The knockdown direction test is knockdown_dir_from_zone(w, bounds result) (No Mercy
//   knockdown_dir_from_zone(w)).
// - Animation ids and state numbers are this game's.
void state_30_knocked_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        if (!(w->hit_flags & hit_flags::NoDamage))
            apply_damage(ctx->rec_c, ctx->rec_c, w);  // the damage (No Mercy apply_damage)
        // ? the asm never sets s0 on the paths that fall through without picking an animation (a
        // weapon move outside the lists, a reaction out of 0-5): it is the dispatcher's s0, the
        // WrestlerCtx address 0x8015D970 (wrestler_update 0x800F3A00).
        s32 anim = (s32)0x8015D970u;
        w = ctx->self;
        if (w->strike_flags & strike_flags::Dive) {
            s32 move = ctx->rec_c->move_num;
            s32 group = 2;  // none of the lists: keep s0
            if (move == 87 || move == 256 || move == 257 || move == 263 || move == 268 ||
                (move >= 271 && move <= 273) || move == 275 || (move >= 278 && move <= 281))
                group = 0;
            else if (move == 265 || move == 266)
                group = 1;
            else if (move == 261 || move == 262 || move == 264 || move == 269 || move == 274)
                group = 3;
            if (group == 0) {
                ctx->self->hit_flags |= hit_flags::KnockedDown;
                if (mem_u32(ctx->rec_c->move + 0x1C) & 0x40) {
                    anim = 7921;
                    ctx->self->hit_flags |= hit_flags::Reaction1;
                } else {
                    anim = 7872;
                    ctx->self->hit_flags |= hit_flags::Reaction0;
                }
            } else if (group == 1) {
                anim = 7921;
                w->hit_flags |= hit_flags::KnockedDown | hit_flags::Reaction1;
            }
            if (group == 3 || ((ctx->self->place_action_flags & place_action_flags::InRing) && chance_check(100))) {
                ctx->self->hit_flags |= hit_flags::KnockedBack | hit_flags::NoDamage | hit_flags::Reaction0;
                wrestler_set_state_now(ctx->self, state::KnockedBack);
                return;
            }
            w = ctx->self;
            wrestler_set_anim(w, anim + (s32)((w->hit_flags >> 23) & 1), 3);
            ctx->self->state_step++;
            return;
        }
        if (w->hit_flags & hit_flags::MoveReaction) {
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
        if (ctx->self->hit_flags & (hit_flags::CornerRebound | hit_flags::KnockedDown))
            // ? a1 (strike_reaction_anim's fallback) is not set: it is what apply_damage left in a1,
            // or the dispatcher's a1 when the damage was skipped. The fallback is returned only when
            // none of hit bits 0x100000 / 0x200000 / 0x400000 are set.
            anim = strike_reaction_anim(ctx->self, 0);
        w = ctx->self;
        u32 hits = w->hit_flags;
        if (hits & hit_flags::StrongStrikeFall)
            anim = 2 * (s32)mem_s8(ctx->rec_c->move + 0x17) + 7893;
        if (hits & hit_flags::RunningStrikeFront)
            anim = (s32)mem_s8(ctx->rec_c->move + 0x17) + 7923;
        if (hits & hit_flags::CornerRunHit)
            anim = 7264;
        if (hits & hit_flags::CornerKnockdown) {
            anim = 7264;  // set in the delay slot of the bit-8 test: bit 4 alone is enough
            if (hits & hit_flags::CornerFromApron) {
                if (hits & hit_flags::FromBehind)
                    w->hit_flags = hits & (u32)~hit_flags::FromBehind;
                else
                    w->hit_flags = hits | hit_flags::FromBehind;
            }
        }
        if (ctx->self->hit_flags & hit_flags::CornerStrike)
            anim = chance_roll(ctx->self, nullptr, 19) ? 7264 : 7262;
        if (ctx->self->hit_flags & hit_flags::UpsideDownStrike)
            anim = chance_roll(ctx->self, nullptr, 20) ? 7309 : 7308;
        w = ctx->self;
        hits = w->hit_flags;
        if (hits & hit_flags::UpsideDownFall)
            anim = 7309;
        if (hits & hit_flags::RunningWeaponFront)
            anim = 7924;
        if (hits & hit_flags::ApronFall) {
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->ring_zone);  // facing in toward the ring
            apron_line_pos(ctx->self, &ctx->self->pos);
            wrestler_set_anim(ctx->self, 8165, 2);
            ctx->self->state_step++;
            return;
        }
        if (hits & (hit_flags::OffApron | hit_flags::OffApronByRunner | hit_flags::OffApronByFloorStrike)) {
            wrestler_set_state_now(w, state::KnockedOverTopRope);
            return;
        }
        if (!(hits & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerRebound |
                      hit_flags::RunningStrikeFront | hit_flags::RunningWeaponFront | hit_flags::KnockedDown)))
            anim += (s32)((hits >> 23) & 1);
        wrestler_set_anim(w, anim, (hits & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerStrike)) ? 2 : 3);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        if (pose_lying(w)) {
            Wrestler *self = ctx->self;
            s32 frame_limit = (s32)((f64)(s32)self->anim_player[4] * 0.75);  // the player's frame count
            if (!(self->anim_frame < frame_limit))
                self->pose_flags |= pose_flags::InMove;
        }
        if (ctx->self->anim_id == 7308)
            ctx->self->frame_flags |= frame_flags::HeldUpsideDown;
        if ((u32)((u16)ctx->self->anim_id - 7262) < 2)
            ctx->self->frame_flags |= frame_flags::CornerSlumped;
        u16 anim_id = (u16)ctx->self->anim_id;
        if ((u32)(anim_id - 7878) < 2 || (u32)(anim_id - 7895) < 2)
            ctx->self->misc_flags |= misc_flags::KnockdownCue;
        if (!(ctx->self->hit_flags & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerStrike))) {
            wrestler_slide(ctx->self, 4.0f);
            if (!(ctx->self->hit_flags & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerStrike))) {
                u16 bounds_hit = (u16)keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
                if (bounds_hit != 0) {
                    Wrestler *self = ctx->self;
                    if ((self->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace)) &&
                        (self->hit_flags & (hit_flags::CornerRebound | hit_flags::RunningStrikeFront | hit_flags::RunningWeaponFront |
                                            hit_flags::StrongStrikeFall | hit_flags::KnockedDown)) &&
                        self->anim_frame < 5 &&
                        knockdown_dir_from_zone(self, bounds_hit)) {
                        wrestler_set_state_now(ctx->self, state::KnockedOverTopRope);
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
// 0x400000).
// No Mercy: strike_reaction_anim (0x801250C4).
// - Three reaction bits (0x100000-0x400000) where No Mercy has five (to 0x1000000).
// - The from-behind bit is 0x800000 (No Mercy 0x2000000).
// - The animations are 7872-7877 (+ 8 when hurt) where No Mercy's are 12565-12574 (+ 14).
// - In the front branch the bits are tested 0x200000, 0x400000, 0x100000, so 0x100000 wins (No Mercy:
//   the highest wins in both).
// - Struck from behind (0x800000): 7873 / 7875 / 7877, the highest bit winning.
// - Else: 7874 / 7876 / 7872, where 0x100000 (7872) wins over the others and 0x400000 over 0x200000.
// - No bit set: `fallback` (the caller's a1).
// - + 8 below 100 health.
s32 strike_reaction_anim(const Wrestler *w, s32 fallback) {
    u32 hit_bits = w->hit_flags;
    s32 anim = fallback;
    if (hit_bits & hit_flags::FromBehind) {  // struck from behind
        if (hit_bits & hit_flags::Reaction0) anim = 7873;
        if (hit_bits & hit_flags::Reaction1) anim = 7875;
        if (hit_bits & hit_flags::Reaction2) anim = 7877;
    } else {
        if (hit_bits & hit_flags::Reaction1) anim = 7874;
        if (hit_bits & hit_flags::Reaction2) anim = 7876;
        if (hit_bits & hit_flags::Reaction0) anim = 7872;
    }
    if (w->health < 100)
        anim += 8;
    return anim;
}

// N64 0x8013E4E8: the strike's push back out of the bodies it overlaps: wrestler_push_apart, the push divided
// by 2.0 up to the animation's hold frame (anim_player[9]); past it by 4.0, with pose_flags 0x6000 while the
// end pose (anim_player[7]) is 18-47 or 2.
// No Mercy: strike_slide (0x8012C0D8). The lying end poses are 18-47 (No Mercy 20-47). The original
// leaves wrestler_push_apart's return in v0; No Mercy's decomp is void, kept so here.
void strike_slide(Wrestler *w) {
    f32 scale;
    if (!((s32)w->anim_player[9] < w->anim_frame)) {  // up to the hold frame
        scale = 2.0f;
    } else {
        scale = 4.0f;
        u8 pose = w->anim_player[7];  // the end pose
        if ((u32)(pose - 18) < 30 || pose == 2)
            w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
    }
    wrestler_push_apart(w, scale, 0, -1, 1);
}

// N64 0x8013F580: the ring side an angle (4096 a turn) points at: ((angle + 4608) >> 10) & 3.
// No Mercy: angle_to_side (0x8012E1B4). No difference found.
s32 angle_to_side(s32 angle) {
    s32 biased = angle + 4608;
    if (biased < 0)
        biased += 1023;
    return (biased >> 10) & 3;
}

// N64 0x80141514: whether `w`'s animation is in the lying-animation list at 0x80154300 (s16, 0 ended): when
// it is, *angle gets its facing plus the animation's turn (the s32 at anim_player +0..3), else its
// facing. Returns 1 when found. `angle` may be null.
// No Mercy: lying_anim_check (0x801301F4). No difference found (the list is at 0x80154300 here).
s32 lying_anim_check(const Wrestler *w, s32 *angle) {
    for (u32 entry = A_LYING_ANIM_LIST;; entry += 2) {
        s16 listed = mem_s16(entry);
        if (listed == 0) {
            if (angle)
                *angle = w->facing;
            return 0;
        }
        if (listed == w->anim_id) {
            if (angle) {
                u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
                           (u32)w->anim_player[2] << 8 | w->anim_player[3];
                *angle = angle_add(w->facing, (s32)turn);
            }
            return 1;
        }
    }
}

// N64 0x80143EB0: clears the second entry (the frame before) of the slot's held / pressed histories
// (input entry 0x8016C058 + 56 x slot: +0x02, +0x16), in step 0 of 0x22 and 0x53, so input_press_kind
// counts a hold only from the state's first frame.
// No Mercy: input_history_clear (0x80132AC0). No difference found (entries at 0x8016C058 here).
void input_history_clear(s32 slot) {
    u32 entry = A_INPUT + 56 * slot;  // the input entry (No Mercy's g_input[slot], same layout)
    mem_w16(entry + 0x02, 0);            // held_hist[1]
    mem_w16(entry + 0x16, 0);            // pressed_hist[1]
}

// N64 0x80143ED8: how A / B was pressed, from the slot's button history (input entry 0x8016C058 +
// 56 x slot).
// No Mercy: input_press_kind (0x80132AE8). No difference found (entries at 0x8016C058 here).
// - A / B held through the last 8 entries (a hold): *out = 0x01 (0x10 with both A and B).
// - Held but not for 8 entries: 0.
// - Else (neither down now) *out = 0x02, a tap, even when no entry 1-9 has A / B; the first entry
//   that has one gives the bits below.
// - With either: 0x04 for A, 0x08 for B and 0x20 when a d-pad direction was held with it.
void input_press_kind(s32 slot, u8 *out) {
    u32 entry = A_INPUT + 56 * slot;  // +0x00 held_hist[10], +0x28 held (No Mercy's InputSlot)
    *out = 0;
    if (mem_u16(entry + 0x28) & (btn::A | btn::B)) {
        s32 n = 0;
        while (n < 8 && (mem_u16(entry + 2 * n) & (btn::A | btn::B)))
            n++;
        if (n < 8)
            return;
        *out |= press_kind::Held;
        if ((mem_u16(entry + 0x28) & (btn::A | btn::B)) == (btn::A | btn::B))
            *out |= press_kind::BothHeld;
        if (mem_u16(entry + 0x28) & btn::A)
            *out |= press_kind::A;
        if (mem_u16(entry + 0x28) & btn::B)
            *out |= press_kind::B;
        if (mem_u16(entry + 0x28) & btn::DPad)
            *out |= press_kind::WithDirection;
        return;
    }
    *out = press_kind::Tapped;
    for (s32 i = 1; i < 10; i++) {
        u16 held = mem_u16(entry + 2 * i);
        if (!(held & (btn::A | btn::B)))
            continue;
        if (held & btn::A)
            *out |= press_kind::A;
        if (held & btn::B)
            *out |= press_kind::B;
        if (held & btn::DPad)
            *out |= press_kind::WithDirection;
        return;
    }
}

// N64 0x80144414: the timed-press tracker (A, R, L; per slot a frame counter at 0x8016BEB0 and bits
// at 0x8016BEB8, s16 / u16 by slot).
// No Mercy: timed_press_check (0x80132FFC).
// - The chance_roll kinds are 15 / 16 / 17 / 18 for the state bits 0x20 / 0x40 / 0x80 / 0x100 (No
//   Mercy 12-15).
// - The states giving the bits are 0x36 / 0x35 / 0x38.
// - The tables are at 0x8016BEB0 / 0x8016BEB8.
// - Op 0 clears bit 0x01 ("checked this frame").
// - Op 1 records the frame's buttons: a new press of A / R / L restarts the counter with its bit
//   (0x04 A, 0x08 R, 0x10 L), a held one counts it up, none held clears the bits; then 0x01 and a
//   state bit are added (0x100 in 0x36, 0x20 / 0x40 in 0x35 by step 1 or not, 0x80 in 0x38).
// - Ops 2 / 3 / 4: R / L / A recorded and held for fewer than 3 frames.
// - Then, unless the wrestler has role_flags 0x01 and when bit 0x01 is set, chance_roll of kind 15-18
//   by the state bit decides.
s32 timed_press_check(Wrestler *w, u16 held, u16 pressed, s32 op) {
    u32 held_frames_at = 0x8016BEB0 + 2 * (s32)w->slot;  // frames the recorded button has been held (No Mercy 0x80159450)
    u32 press_bits_at = 0x8016BEB8 + 2 * (s32)w->slot;   // the recorded button and state bits (No Mercy 0x80159458)
    s32 in_time = 0;
    switch ((u32)op < 5 ? op : -1) {
    case 0:
        mem_w16(press_bits_at, mem_u16(press_bits_at) & 0xFFFE);
        break;
    case 1: {
        if (pressed & (btn::A | btn::L | btn::R)) {
            mem_w16(held_frames_at, 0);
            u16 button_bit;
            if (pressed & btn::R)
                button_bit = 8;   // R
            else if (pressed & btn::L)
                button_bit = 16;  // L
            else
                button_bit = 4;   // A
            mem_w16(press_bits_at, button_bit);
        }
        if (held & (btn::A | btn::L | btn::R)) {
            s32 still_held = 0;
            if ((held & btn::R) && (mem_u16(press_bits_at) & 8))
                still_held = 1;
            else if ((held & btn::L) && (mem_u16(press_bits_at) & 0x10))
                still_held = 1;
            else if ((held & btn::A) && (mem_u16(press_bits_at) & 4))
                still_held = 1;
            if (still_held)
                mem_w16(held_frames_at, (u16)(mem_u16(held_frames_at) + 1));
        } else {
            mem_w16(press_bits_at, 0);
        }
        mem_w16(press_bits_at, mem_u16(press_bits_at) | 1);
        u16 state_bit = 0;
        if (w->state == state::OffBalance)
            state_bit = 256;
        else if (w->state == state::Dazed)
            state_bit = (w->state_step == 1) ? 32 : 64;
        else if (w->state == state::KnockedBack)
            state_bit = 128;
        mem_w16(press_bits_at, mem_u16(press_bits_at) | state_bit);
        break;
    }
    case 2:  // R
        if ((mem_u16(press_bits_at) & 8) && mem_s16(held_frames_at) < 3)
            in_time = 2;
        break;
    case 3:  // L
        if ((mem_u16(press_bits_at) & 0x10) && mem_s16(held_frames_at) < 3)
            in_time = 2;
        break;
    case 4:  // A
        if ((mem_u16(press_bits_at) & 4) && mem_s16(held_frames_at) < 3)
            in_time = 2;
        break;
    default:
        break;
    }
    if (w->role_flags & role_flags::RingsideAlly)
        return 0;
    if (in_time == 0)
        return 0;
    u16 bits = mem_u16(press_bits_at);
    if (!(bits & 1))
        return 0;
    s32 kind = 0;
    s32 have_kind = 0;
    if (bits & 0x20) { kind = 15; have_kind = 1; }
    if (bits & 0x40) { kind = 16; have_kind = 1; }
    if (bits & 0x80) { kind = 17; have_kind = 1; }
    if (bits & 0x100) { kind = 18; have_kind = 1; }
    // ? With none of the state bits set the original passes t1 as its caller left it (t1 is never
    // set in this function; No Mercy is the same, and its decomp assumed 12).
    if (!have_kind)
        VP_UNDECOMPILED("chance_roll kind: t1 left by the caller (no state bit set)");
    return chance_roll(w, nullptr, kind) ? 1 : 0;
}

// N64 0x8014ED54: B held (ctx->buttons 0x4000) from standing. Returns 1 when it acted.
// No Mercy: input_b (0x8013E4C4).
// - The place masks are 0x68 / 0x10 (No Mercy 0x3C5 / 2).
// - The downed test is place_action_flags 0x200 (No Mercy action_flags 0x08); the downed reach is 100.0 (No Mercy
//   120.0); the no-weapon ground attack is state 106 (No Mercy 97).
// - The second check tests the opponent's byte +0x72 for 0x01 set and 0x10 clear, and before the
//   reach check (No Mercy: stay_flags 0x05 or action_flags 0x40 without 0x200, after the reach and facing
//   checks).
// - No cage branch (No Mercy: up on the cage, 204 at an opponent in the ring).
// - In the ring-type places (place_action_flags 0x68) shared with the opponent:
//   - an opponent with place_action_flags 0x200 (downed) within 100 and faced within 341 gives 40 (with a
//     weapon, weapon_flags 0x01) or 106;
//   - an opponent whose +0x72 has 0x01 and not 0x10, within 120 and faced within 512, gives 41;
//   - else the strike 34 (pose_flags 0x80 when coming from state 27).
// - On the apron (place_action_flags 0x10): the strike across the ropes.
s32 input_b(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags &= (u16)~pose_flags::FromTaunt;
    if (!(ctx->buttons & btn::B))
        return 0;
    u16 place = w->place_action_flags;
    if (place & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {
        s32 new_state;
        Wrestler *opp = ctx->rec_a;
        if (place & opp->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {  // in the same kind of place as the opponent
            s32 angle;
            if (opp->place_action_flags & place_action_flags::Down) {  // the opponent is down
                if (body_in_reach(ctx->self, ctx->rec_a, 100.0f, &angle, 0)) {
                    lying_anim_check(ctx->rec_a, nullptr);
                    angle = abs_i(angle_diff(ctx->self->facing, angle));
                    if (angle < 341) {
                        new_state = (ctx->self->weapon_flags & weapon_flags::HoldingWeapon) ? state::WeaponGroundAttack : state::BareHandedGroundAttack;
                        wrestler_set_state_now(ctx->self, new_state);
                        return 1;
                    }
                }
            }
            Wrestler *o = ctx->rec_a;
            if (ctx->self->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {
                u8 hold = o->hold_flags;  // ? the opponent's +0x72 (No Mercy's stay_flags 0x05 test here)
                if ((hold & hold_flags::Holding) && !(hold & hold_flags::RearHold)) {
                    if (body_in_reach(ctx->self, ctx->rec_a, 120.0f, &angle, 1)) {
                        angle = abs_i(angle_diff(angle, ctx->self->facing));
                        if (angle < 512) {
                            wrestler_set_state_now(ctx->self, state::BreakUpPinOrHold);
                            return 1;
                        }
                    }
                }
            }
        }
        Wrestler *self = ctx->self;
        if (self->state == state::Taunt)
            self->pose_flags |= pose_flags::FromTaunt;
        wrestler_set_state_now(ctx->self, state::Strike);
        return 1;
    }
    if (place & place_action_flags::OnApron) {  // on the apron
        apron_strike_start(ctx);
        return 1;
    }
    return 0;
}

// N64 0x8014EF0C: B on the apron (or A, from input_a, with trait StyleShoot).
// No Mercy: apron_strike_start (0x8013E6C0). The opponent's place masks are 0x08 / 0x20 / 0x50
// (No Mercy location 1 / 0x3C4 / 2); the tables are at 0x80153C58 / 0x80153C50 and indexed by the
// signed ring_zone.
// - The d-pad toward the ring (u16 table 0x80153C58 by ring_zone) gives 31, away (0x80153C50) 32.
// - Else by the opponent's place (place_action_flags): 0x08 (in the ring) 31, 0x20 32, 0x10 / 0x40 the strike
//   along the apron 33 (pose_flags 0x04 when the opponent is not to the positive side of the facing),
//   anything else nothing.
void apron_strike_start(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    s32 zone = w->ring_zone;
    u16 buttons = ctx->buttons;
    s32 new_state;
    if (mem_u16(A_SIDE_IN_DPAD + 2 * zone) & buttons) {         // toward the ring (No Mercy 0x8014D220)
        new_state = state::ApronStrikeIntoRing;
    } else if (mem_u16(A_SIDE_DPAD + 2 * zone) & buttons) {  // away from it (No Mercy 0x8014D218)
        new_state = state::ApronStrikeDownToFloor;
    } else {
        u16 opp_place = ctx->rec_a->place_action_flags;
        if (opp_place & place_action_flags::InRing) {
            new_state = state::ApronStrikeIntoRing;
        } else if (opp_place & place_action_flags::OnFloor) {
            new_state = state::ApronStrikeDownToFloor;
        } else if (opp_place & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) {
            w->pose_flags &= (u16)~pose_flags::CounterClockwise;
            if (angle_diff(ctx->self->facing, ctx->facing_to_opponent) <= 0)
                ctx->self->pose_flags |= pose_flags::CounterClockwise;
            w = ctx->self;
            new_state = state::ApronStrikeAlongApron;
        } else {
            return;
        }
    }
    wrestler_set_state_now(w, new_state);
}

// N64 0x800F51F8: the technical knockout stagger (state 0x31).
// No Mercy: state_2E_tko_check (0x800E7778).
// - The step-5 count is new under rule 0x10000 (the press takes frames off the count, the ten-count
//   on the HUD, escape_time for its length, the point loss at step 3 instead of spirit_update).
// - The stay-in bit is +0x66 0x10 for every reason and the rise test is & 0xB0 (No Mercy: 0x40 from
//   match_play_stopped and the rise test 0x10 alone).
// - The chance_check 500 is gated by +0x66 0x40 (No Mercy 0x20).
// - The stop step has no rule 0x80000 fall_count_add and no misc_flags 0x800: the bell is timed on
//   anim_player +4 - 2 (No Mercy anim_frames_left == 2) and end_flags gets 0x440 under rule 0x10000.
// - Step 1 inlines the step advance (step + 1, update_flags 0x01).
// Steps:
// - Every frame: the bounds (scale 2, joints 0xFFFFE).
// - Step 0: the stagger (7899 with +0x66 0x04, else 7900 + 2 x the attacker's move class through
//   0x801523FC with strike_flags 0x0A, + 1 with pose_flags 0x02); +0x66 0x08 skips to step 2.
// - Step 1: at its end anim_end_apply / pose_lying_set_flags.
// - Step 2: lies down (end pose table 0x801542D8, place_action_flags 0x01).
// - Step 3: the point loss (point_rule_deduct kind 1 under rule 0x10000) or spirit_update 4, then
//   7908 / 7909 (pose_flags bit 0).
// - Step 4: at its end 7910 / 7911, the stagger count +0x310 + 1 and the count:
//   - under rule 0x10000 (not place_action_flags 0x40): escape_time(w, 0, 8) frames with a visible ten-count
//     (aux_timer / 30, hud_countout_number; 10 ends it);
//   - else 60 frames with scratch_flags bit 0 (always, or on a 500 chance with +0x66 0x40).
// - Step 5 counts down:
//   - under the rule each A / B / L / R press (0xC030) takes a frame off and below 0 sets +0x66 0x10;
//   - else with scratch_flags bit 0 a press rolls chance_roll 7 for +0x66 0x10.
//   At the end +0x66 0x10 is also set out of the ring (place_action_flags 0x60 without rule 0x100), without
//   role_flags 0x08, under the rule with 0x80175791 & 0x48 or place_action_flags 0x40, else when
//   match_play_stopped says so. +0x66 & 0xB0 then rises (7914 / 7915, step 7), else fails (7912 /
//   7913, step 6).
// - Step 6: the bell sound two frames before the animation's last frame (anim_player +4), end_flags
//   0x40 (0x440 under the rule) on its last frame.
// - Steps 6 / 7 end through move_event 0x200.
void state_31_tko_check(WrestlerCtx *ctx) {
    keep_in_bounds_self(ctx->self, 2.0f, 0, 0xFFFFE);
    Wrestler *w = ctx->self;
    u16 &tko = w->tko_flags;  // the TKO bits (No Mercy's tko_flags)
    switch (w->state_step) {
    case 0: {
        if (tko & tko_flags::FromLyingPose) {
            wrestler_set_step(w, 2);
            return;
        }
        s32 anim;
        if (tko & tko_flags::FromSlump) {
            anim = 7899;
        } else {
            anim = 7900;
            if (w->strike_flags & (strike_flags::Strong | strike_flags::ShoulderBlock))
                anim = 2 * mem_s8(0x801523FC + (u32)(s32)mem_s8(ctx->rec_c->move + 17)) + 7900;
            anim += (w->pose_flags & pose_flags::FromBehind) ? 1 : 0;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        pose_lying_set_flags(w);
        w->state_step = (s16)(w->state_step + 1);  // wrestler_set_step(w, -1) inlined
        w->update_flags |= update_flags::RunAgain;
        return;
    case 2:
        w->place_action_flags |= place_action_flags::Busy;
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)(s8)w->end_pose), 1);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 3:
        if (g_match_rules & match_rules::PointRule) {
            // the point rule: a down costs points (not once the match is decided, 0x80175791 & 0x0C,
            // nor with place_action_flags 0x40)
            if (!(mem_u8(0x80175791) & (match_flags1::RoundTimeUp | match_flags1::NextRound)) &&
                !(w->place_action_flags & place_action_flags::RaisedPlace))
                point_rule_deduct(w, 1);
        }
        if (!(g_match_rules & match_rules::PointRule))
            spirit_update(w, 4);
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 7909 : 7908, 6);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, (w->pose_flags & pose_flags::FaceDown) ? 7911 : 7910, 6);
        w->tko_count = w->tko_count + 1;  // staggers so far (No Mercy's tko_count)
        if ((g_match_rules & match_rules::PointRule) && !(w->place_action_flags & place_action_flags::RaisedPlace)) {
            w->count_timer = (u16)escape_time(w, nullptr, 8);
            w->aux_timer = 0;
        } else {
            w->count_timer = 60;
            if (!(tko & tko_flags::StayInByChance) || chance_check(500))
                w->scratch_flags |= 1;
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 5:
        if ((g_match_rules & match_rules::PointRule) && !(w->place_action_flags & place_action_flags::RaisedPlace)) {
            w->place_action_flags |= place_action_flags::Busy;
            if (ctx->pressed & (btn::A | btn::B | btn::L | btn::R)) {
                w->count_timer = (u16)(w->count_timer - 1);
                if ((s16)w->count_timer < 0)
                    tko |= tko_flags::StayedIn;
            }
            w->aux_timer = (u16)(w->aux_timer + 1);
            s16 frames = (s16)w->aux_timer;
            if ((s16)(frames % 30) == 0) {
                s16 seconds = (s16)(frames / 30);
                if (!(mem_u8(0x80175791) & match_flags1::NextRound))
                    hud_countout_number(seconds);
                if (!(seconds < 10))
                    w->count_timer = 0xFFFF;  // -1: the count is over
            }
        } else {
            if ((w->scratch_flags & 1) && (ctx->pressed & (btn::A | btn::B | btn::L | btn::R)) && chance_roll(w, nullptr, 7))
                tko |= tko_flags::StayedIn;
            w->count_timer = (u16)(w->count_timer - 1);
        }
        if ((s16)w->count_timer >= 0)
            return;
        if ((w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && !(g_match_rules & match_rules::FallsCountAnywhere))
            tko |= tko_flags::StayedIn;
        if (!(w->role_flags & role_flags::Legal))
            tko |= tko_flags::StayedIn;
        if (g_match_rules & match_rules::PointRule) {
            if (mem_u8(0x80175791) & (match_flags1::NextRound | match_flags1::MatchOver))
                tko |= tko_flags::StayedIn;
            if (w->place_action_flags & place_action_flags::RaisedPlace)
                tko |= tko_flags::StayedIn;
        } else if (match_play_stopped()) {
            tko |= tko_flags::StayedIn;
        }
        {
            s32 anim;
            if (tko & (tko_flags::StayedIn | tko_flags::FromPartnerOrSelf | tko_flags::FromOutsider)) {
                w->state_step = 7;
                anim = (w->pose_flags & pose_flags::FaceDown) ? 7915 : 7914;  // rises
            } else {
                anim = (w->pose_flags & pose_flags::FaceDown) ? 7913 : 7912;  // fails to rise
                w->state_step = (s16)(w->state_step + 1);
            }
            wrestler_set_anim(w, anim, 6);
        }
        return;
    case 6:
        if (w->anim_frame == (s32)w->anim_player[4] - 2)
            host_sfx(1);  // the bell
        if (w->anim_frames_left == 1) {
            if (g_match_rules & match_rules::PointRule)
                w->end_flags |= end_flags::Tko | end_flags::KnockedOut;
            else
                w->end_flags |= end_flags::Tko;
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

// N64 0x800F6384: knocked back (state 0x38).
// No Mercy: state_35_knocked_back (0x800E873C).
// - The damage is apply_damage(rec_c, rec_c, w) (No Mercy apply_damage(rec_c, w)).
// - The reaction tests are not an else-if chain (each of 0x100000 / 0x200000 / 0x400000 overrides,
//   and no bit leaves the animation unset).
// - No 0x8000000 wall animation or its landing sound.
// - The from-behind bit is 0x800000 (No Mercy 0x2000000); the bounds joints are 46 (No Mercy 16514).
// - No facing-vs-wall-normal dot product, no 80 % drape chance and no cage test. knockdown_dir_from_zone
//   takes the bounds bits (No Mercy: the wall normal), the in-ring test needs bounds bits and place_action_flags 0x08
//   (No Mercy location 0x01), and only the ropes test, not the corner's, has the 10-frame limit. The
//   raised-place branch (place_action_flags 0x40: state 0xB1 at its side ropes, and a second over-the-ropes test)
//   replaces No Mercy's 0xC1 at a raised place's edge.
// Steps:
// - Step 0: the damage (apply_damage by rec_c, unless hit_flags 0x80000) and the stagger: 7260 for
//   hit_flags 0x20, else 7848 / 7850 / 7852 for 0x100000 / 0x200000 / 0x400000 (the last set wins),
//   + 1 for hit_flags 0x800000, mode 3.
// - Step 1: the timed press, the slide (4), and unless strike_flags 0x20000 the bounds (scale 2,
//   joints 46):
//   - in the ring (place_action_flags 0x08) against the ropes within 10 frames, when knockdown_dir_from_zone
//     allows it, over the top rope (0x79); else at a free corner (nearest_corner, into dir) not faced
//     side-on (angle off the corner's 768-1280) the slump 0x18 (pose_flags bit 0 clear facing out of the
//     corner, set facing into it);
//   - on the raised place (place_action_flags 0x40) past z 295 against barrier bits 0x300 (side 1 for 0x100, else 3)
//     not faced within 512-1536 of the side's angle state 0xB1, or with bounds bit 0x400 within 10
//     frames knockdown_dir_from_zone over the ropes (0x79);
//   - otherwise move_event 0x200.
void state_38_knocked_back(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        if (!(w->hit_flags & hit_flags::NoDamage))
            apply_damage(ctx->rec_c, ctx->rec_c, w);  // the damage (No Mercy's apply_damage)
        u32 hit_bits = w->hit_flags;
        s32 anim = 0;
        if (hit_bits & hit_flags::CornerRunHit) {
            anim = 7260;
        } else {
            s32 have_anim = 0;
            if (hit_bits & hit_flags::Reaction0) { anim = 7848; have_anim = 1; }
            if (hit_bits & hit_flags::Reaction1) { anim = 7850; have_anim = 1; }
            if (hit_bits & hit_flags::Reaction2) { anim = 7852; have_anim = 1; }
            // ? with none of these bits the original adds the bit below to whatever its caller
            // left in s1 (the register is not set on this path).
            if (!have_anim)
                VP_UNDECOMPILED("state_38 step 0: no reaction bit, the animation is an unset register");
        }
        wrestler_set_anim(w, anim + (s32)((w->hit_flags >> 23) & 1), 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        timed_press_check(w, ctx->buttons, ctx->pressed, 1);
        wrestler_slide(w, 4.0f);
        if (w->strike_flags & strike_flags::CornerSlumped) {
            move_event(ctx, 512);
            return;
        }
        u32 bounds = keep_in_bounds_self(w, 2.0f, 0, 46);
        if ((w->place_action_flags & place_action_flags::InRing) && (bounds & 0xFFFF) != 0) {
            if (w->anim_frame < 11 && knockdown_dir_from_zone(w, (u16)bounds)) {
                wrestler_set_state_now(w, state::KnockedOverTopRope);
                return;
            }
            w->dir = (s16)nearest_corner(w, nullptr, 0);  // the corner it is in, or -1
            if (w->dir != ring_corner::None && corner_free(w)) {
                s32 off_angle = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing));  // corner angles
                if (!((u32)(off_angle - 768) < 513)) {
                    if (off_angle < 768)
                        w->pose_flags &= (u16)~pose_flags::FaceDown;
                    else
                        w->pose_flags |= pose_flags::FaceDown;
                    w->run_flags = 0;
                    wrestler_set_state_now(w, state::SlumpedInCorner);
                    return;
                }
            }
        }
        if (!(w->place_action_flags & place_action_flags::RaisedPlace)) {
            move_event(ctx, 512);
            return;
        }
        u32 barrier = bounds >> 16;
        if (295.0 < (f64)w->point_120.z && barrier != 0 && (barrier & 0x300)) {
            w->dir = (s16)((barrier & 0x100) ? ring_side::Right : ring_side::Left);
            s32 off_angle = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), w->facing));  // side angles
            if (!((u32)(off_angle - 512) < 1025)) {
                wrestler_set_state_now(w, state::AgainstRopesOnRaisedPlace);
                return;
            }
        }
        if ((bounds & 0xFFFF) != 0 && (bounds & 0x400) && w->anim_frame < 11 && knockdown_dir_from_zone(w, (u16)bounds)) {
            wrestler_set_state_now(w, state::KnockedOverTopRope);
            return;
        }
        move_event(ctx, 512);
        return;
    }
    default:
        return;
    }
}

// N64 0x800F6850: a hit taken through the block (state 0x50).
// No Mercy: state_4D_block_hit (0x800E8D28). The damage is apply_damage(w, w, w) (No Mercy
// hit_move_copy + spirit_exchange with rec_a); no ladder step 4.
// - Steps 0 / 2: play anim_pick 3 (mode 1).
// - Step 1, with the bounds (scale 1, joints 2), at its end: generic move 3's damage
//   (apply_damage(w, w, w)), then back to the block (anim_pick 2, mode 3; state 0x4F, count_timer
//   100, step 1).
// - Step 3: the same without the damage.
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
        apply_damage(ctx->self, ctx->self, ctx->self);  // the blocked hit's damage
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
    wrestler_set_state_now(ctx->self, state::Blocking);
    ctx->self->count_timer = 100;
    ctx->self->state_step = 1;
}

// N64 0x800FA104: makes move `move` of slot `from`'s move set the wrestler's current move.
// No Mercy: wrestler_start_move (0x800EC698).
// - The repeat count compares the old move_slot byte (signed) with the move number (No Mercy:
//   move_num with the move).
// - No move_record_id_prev copy.
// - The records are 32 bytes (No Mercy 36) and the record flag word is +0x1C (No Mercy +0x20).
// - Bit 0x04 takes moves 70-72 and 81-83 (No Mercy 70 and 81 only).
// Sets:
// - the repeat count (+0x2E6), the slot, the move number;
// - the record (0x800A4AC0 + 17536 x from + 32 x move);
// - its animation and its record index (u16 tables 0x800906B0 / 0x8009C4A0, 548 per slot, into +0x2EA / +0x2EC);
// - misc_flags 0x01 (record +0x1C flag 0x8000), 0x02 (one of the finishers at attrs +0x1C / +0x20) and
//   0x04 (moves 70-72 and 81-83).
void wrestler_start_move(Wrestler *w, s32 from, s32 move) {
    // ? compares the previous move_slot (lb +0x2E4) with the move number, not move_num.
    if ((s32)(s8)w->move_slot == move)
        wf<u16>(w, 0x2E6) = (u16)((u16)w->move_repeat + 1);  // move_repeat
    else
        wf<u16>(w, 0x2E6) = 1;
    w->move_slot = (u8)from;
    w->move_num = (s16)move;
    w->move = A_MOVESETS + 17536u * (u32)from + 32u * (u32)move;  // the move sets
    wf<u16>(w, 0x2EA) = mem_u16(A_MOVE_ANIMS + 1096u * (u32)from + 2u * (u32)move);  // move_anim
    wf<u16>(w, 0x2EC) = mem_u16(A_MOVE_RECORD_IDS + 1096u * (u32)from + 2u * (u32)move);  // move_record_id
    if (mem_u32(w->move + 0x1C) & 0x8000)
        w->misc_flags |= misc_flags::FavouriteMove;
    else
        w->misc_flags &= (u16)~misc_flags::FavouriteMove;
    if (w->move_num == mem_s16(w->attrs + offsetof(WrestlerAttrs, finisher)) || w->move_num == mem_s16(w->attrs + offsetof(WrestlerAttrs, finisher2)))
        w->misc_flags |= misc_flags::OwnFinisher;  // one of its finishers
    else
        w->misc_flags &= (u16)~misc_flags::OwnFinisher;
    u16 move_number = (u16)w->move_num;
    if ((u32)(move_number - 70) < 3 || (u32)(move_number - 81) < 3)
        w->misc_flags |= misc_flags::GrappleFinisher;
    else
        w->misc_flags &= (u16)~misc_flags::GrappleFinisher;
}

// N64 0x800FA2D8: makes entry `move` of the shared move table (0x800A24C0, 32 bytes each) the
// current move, with the wrestler's own slot as move_slot.
// No Mercy: wrestler_set_generic_move (0x800EC880). Records are 32 bytes (No Mercy 36) at
// 0x800A24C0; no weapon offset for moves 107-111 (No Mercy adds 5 x the held object's form).
void wrestler_set_generic_move(Wrestler *w, s32 move) {
    w->move_num = (s16)move;
    w->move = A_GENERIC_MOVES + 32u * (u32)move;
    w->move_slot = (u8)w->slot;
}

// N64 0x800FA338: counts one of the wrestler's match statistics (kind 0 / 1 / 2: tables
// 0x8009C1A8 / 0x8009C1B0 / 0x8009C1B8, one u16 per slot), saturating at 0xFFFF.
// No Mercy: stats_count (0x800EC990). No defender argument and one count (No Mercy also counts
// the attacker-defender pair in 4 x 4 tables); the tables are 4 u16 each.
void stats_count(const Wrestler *w, s32 kind) {
    u32 table;
    if (kind == hit_stat::Reversal)
        table = A_HIT_STATS_1;
    else if (kind == hit_stat::Landed)
        table = A_HIT_STATS;
    else if (kind == hit_stat::Weapon)
        table = A_HIT_STATS_2;
    else
        return;
    u32 entry = table + 2u * (u32)(s32)w->slot;
    u16 count = mem_u16(entry);
    if (!(count > 0xFFFE))
        mem_w16(entry, (u16)(count + 1));
}

// N64 0x800FB3D4: the end of a move: the pose the animation ends in (anim_player +7, kept in
// end_pose) decides the state. The state change is wrestler_set_state_now inlined.
// No Mercy: wrestler_settle_pose (0x800ED6E8). Poses 13 and 49 are not settle poses here (they
// stand); the 44 / 45 bit is place_action_flags 0x400 (No Mercy action_flags 0x10); state numbers are this game's.
// - 0-2: settle 0x33 (pose_flags 0x10).
// - 3: off balance 0x36.
// - 4: dazed 0x35.
// - 7 / 8: the corner slump 0x18 step 3 (pose_flags bit 0 by the pose's low bit, inverted).
// - 10: held upside down 0x37 step 1.
// - 20-47: down 0x34 (pose_flags bit 0 by the low bit, place_action_flags 0x400 for 44 / 45, down_damage
//   +0x80 and down_hits +0x7A cleared).
// - Else: standing.
void wrestler_settle_pose(Wrestler *w) {
    u8 pose = w->anim_player[7];
    w->end_pose = pose;
    s32 signed_pose = (s8)pose;
    switch ((u32)signed_pose < 11 ? signed_pose : -1) {
    case 0:
    case 1:
    case 2:
        w->pose_flags |= pose_flags::SettleGetUp;
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    case 3:
        wrestler_set_state_now(w, state::OffBalance);
        return;
    case 4:
        wrestler_set_state_now(w, state::Dazed);
        return;
    case 7:
    case 8:
        if (w->end_pose & 1)
            w->pose_flags &= (u16)~pose_flags::FaceDown;
        else
            w->pose_flags |= pose_flags::FaceDown;
        wrestler_set_state_now(w, state::SlumpedInCorner);
        w->state_step = 3;
        return;
    case 10:
        wrestler_set_state_now(w, state::HeldUpsideDown);
        w->state_step = 1;
        return;
    default:
        break;
    }
    if ((u32)(w->end_pose - 20) < 28) {
        if (w->end_pose & 1)
            w->pose_flags |= pose_flags::FaceDown;
        else
            w->pose_flags &= (u16)~pose_flags::FaceDown;
        if ((u32)(w->end_pose - 44) < 2)
            w->place_action_flags |= place_action_flags::Sitting;
        else
            w->place_action_flags &= (u16)~place_action_flags::Sitting;
        w->down_damage = 0;  // down_damage (No Mercy +0xCA)
        w->down_hits = 0;   // down_hits (No Mercy +0xE5)
        wrestler_set_state_now(w, state::LyingDown);
        return;
    }
    wrestler_set_state_now(w, state::Standing);
}

// N64 0x800FBC98: the point rule (g_match_rules 0x10000; nothing once 0x80175791 & 0x0C).
// No Mercy: apply_damage (0x80112074). Not the same function: No Mercy's applies a move's damage;
// this one is the point rule's deduction (kind 0 a rope break, 1 a down, 2 as its callers pass it).
// - With points on (0x800B5D15) it takes a cost off the wrestler's points (+0x30C) by kind:
//   - 0: the setting 0x800A4048, 1-3, through 0x80152500;
//   - 1: the setting 0x800A2430 through 0x80152508;
//   - 2: the setting 0x8009D5C0 through 0x80152510.
// - At 0 or below the points are 0, sound 1 and end_flags 0x200 (out of points); otherwise a cost
//   shows its message (hud_points_message_kind0 / hud_points_message_kind1 / hud_points_message_kind2
//   with the points lost).
// - misc_flags 0x1000 once the points are at or below kind 1's cost.
// - Then misc_flags 0x800 when the kind's setting (0 or 1) is non-zero.
void point_rule_deduct(Wrestler *w, s32 kind) {
    if (!(g_match_rules & match_rules::PointRule))
        return;
    if (mem_u8(0x80175791) & (match_flags1::RoundTimeUp | match_flags1::NextRound))
        return;
    if (mem_s8(A_POINT_RULE_SETTING) != point_rule::Off) {
        s32 cost = 0;
        if (kind == 1) {
            u8 option = mem_u8(A_DOWN_OPTION);
            if ((u32)(option - 1) < 3)
                cost = -mem_s8(0x80152508 + (u32)(s32)(s8)option);
        } else if (kind == 0) {
            u8 option = mem_u8(A_ROPE_BREAK_OPTION);
            if ((u32)(option - 1) < 3)
                cost = -mem_s8(0x80152500 + (u32)(s32)(s8)option);
        } else if (kind == 2) {
            s8 option = mem_s8(0x8009D5C0);
            if (option != 0)
                cost = -mem_s8(0x80152510 + (u32)(s32)option);
        }
        s32 points_left = w->points + cost;  // the wrestler's points
        w->points = points_left;
        if (!(points_left > 0)) {
            w->points = 0;
            host_sfx(1);
            w->end_flags |= end_flags::OutOfPoints;  // out of points
        }
        if (cost != 0 && !(w->end_flags & end_flags::OutOfPoints)) {
            if (kind == 0)
                hud_points_message_kind0((s16)abs_i(cost));
            else if (kind == 1)
                hud_points_message_kind1((s16)abs_i(cost));
            else if (kind == 2)
                hud_points_message_kind2((s16)abs_i(cost));
        }
        u8 down_option = mem_u8(A_DOWN_OPTION);
        if ((u32)(down_option - 1) < 3) {
            if (!(mem_s8(0x80152508 + (u32)(s32)(s8)down_option) < w->points))
                w->misc_flags |= misc_flags::PointsLow;  // one more down ends it
        }
    }
    s32 setting;
    if (kind == 0)
        setting = mem_s8(A_ROPE_BREAK_OPTION);
    else if (kind == 1)
        setting = mem_s8(A_DOWN_OPTION);
    else
        return;
    if (setting != 0)
        w->misc_flags |= misc_flags::PointsCaption;
}

// N64 0x80126050: rolls a per-mille chance of `kind` for w (against opp), capped to 0-1000, through
// chance_check.
// No Mercy: chance_roll (0x801128C8).
// - The kinds are renumbered from 5 on: 5 is a new 125, No Mercy's 5-12 are 6, 7, 9, 10, 11, 12, 13,
//   15 and 13-17 are 16-20; 8 (spirit < 90, a health band) and 14 (by health and spirit) are new;
//   No Mercy's 18 (struck while draped over the ropes) and 19 (ladder) are gone.
// - Kind 1's redirect is trait WeightSuperHeavy to kind 10 (No Mercy attrs +0x34 to kind 8).
// - Kind 6 also uses the table under rule 0x10000 and gives 250 with trait StyleShoot in finisher
//   mode.
// - Kind 10 starts from 800 (No Mercy's 8: 500); kind 4 is as No Mercy's.
// - A kind above 20 uses an unset register (No Mercy 0).
// By kind:
// - 0 / 3 / 13: by spirit bands (0x801535F8 / 0x80153650 / 0x80153714).
// - 1: a spirit band (0x80153610) doubled when w's attrs +21 / 3 beats opp's, and (opp grapple_flags
//   0x04) x4 at health_eff 192+, x2 at 128+; with trait WeightSuperHeavy it is kind 10 instead.
// - 2: a health band of floats (0x80153628; 0 in finisher mode).
// - 4: bleeding, 1000 / (15 - opp attrs +2 - the move's +9 - spirit / 30).
// - 5: 125.
// - 6: the TKO stagger (opp health_eff < 25, or rule 0x10000): the move's +10 class through the
//   floats 0x80153694, 250 with trait StyleShoot in finisher mode.
// - 7: 1000 / (0x801536AC[attrs +7] + 6 x (staggers - 1)).
// - 8: below 90 spirit a health band of floats (0x80153668), else 0.
// - 9: 1000 x (100 - spirit) / 40 / the health band's float (0x80153688; 0 in finisher mode).
// - 10: 800 - 10 x max(0, opp spirit - w spirit).
// - 11: 1000 / (4 - attrs +6).
// - 12: 1000 in finisher mode, else by the size difference (attrs +21 / 3) and opp's health
//   (0x801536B0, 20 bytes a row).
// - 14: 1000 / (health_eff / 10 + spirit / 10 + 1).
// - 15: by escape (0x80153728).
// - 16: 700; 17: 500; 18: 600.
// - 19 / 20: 100 x fall_chance.
s32 chance_roll(Wrestler *w, Wrestler *opp, s32 kind) {
    s32 chance;
again:
    s32 health = wrestler_health_eff(w);
    switch (kind) {
    case 0: {
        u32 i = 0;
        while (w->spirit < mem_s16(0x801535F8 + 4 * i))
            i++;
        chance = mem_s16(0x801535FA + 4 * i);
        break;
    }
    case 1: {
        s32 diff = (s8)(mem_s8(w->attrs + offsetof(WrestlerAttrs, weight_class)) / 3) - (s8)(mem_s8(opp->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        u32 i = 0;
        while (w->spirit < mem_s16(0x80153610 + 4 * i))
            i++;
        chance = mem_s16(0x80153612 + 4 * i);
        if (diff > 0)
            chance <<= 1;
        if (opp->grapple_flags & grapple_flags::Strong) {
            s32 own_health = wrestler_health_eff(w);
            if (!(own_health < 192))
                chance <<= 2;
            else if (!(own_health < 128))
                chance <<= 1;
        }
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) {
            kind = 10;  // the original jumps back to its start with kind 10
            goto again;
        }
        break;
    }
    case 2: {
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        u32 i = 0;
        while (health < mem_s16(0x80153628 + 8 * i))
            i++;
        chance = (s32)mem_f32(0x8015362C + 8 * i);
        break;
    }
    case 3: {
        u32 i = 0;
        while (w->spirit < mem_s16(0x80153650 + 4 * i))
            i++;
        chance = mem_s16(0x80153652 + 4 * i);
        break;
    }
    case 4: {
        s32 divisor = 15 - mem_s8(opp->attrs + offsetof(WrestlerAttrs, bleed_tendency)) - mem_s8(w->move + 9) - (s16)(w->spirit / 30);
        // ? divisor == 0 divides by zero (trunc.w.d of an infinity); not guarded in the original.
        chance = (s32)(1.0 / (f64)divisor * 1000.0);
        break;
    }
    case 5:
        chance = 125;
        break;
    case 6:
        chance = 0;
        if (wrestler_health_eff(opp) < 25)
            chance = (s32)mem_f32(0x80153694 + 4u * (u32)(s32)mem_s8(w->move + 10));
        if (g_match_rules & match_rules::PointRule)
            chance = (s32)mem_f32(0x80153694 + 4u * (u32)(s32)mem_s8(w->move + 10));
        if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (w->meter_flags & meter_flags::FinisherMode))
            chance = 250;
        break;
    case 7: {
        // staying in after a TKO stagger: 1000 / (the attrs +7 row + 6 x the staggers before)
        s32 divisor = mem_s8(0x801536AC + (u32)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, tko_save))) + 6 * (w->tko_count - 1);
        chance = (s32)(1.0 / (f64)(f32)divisor * 1000.0);
        break;
    }
    case 8: {
        chance = 0;
        if (!(w->spirit < 90))
            break;
        u32 i = 0;
        while (health < mem_s16(0x80153668 + 8 * i))
            i++;
        chance = (s32)mem_f32(0x8015366C + 8 * i);
        break;
    }
    case 9: {
        if (w->meter_flags & meter_flags::FinisherMode)
            return 0;
        u32 i = 0;
        while (health < mem_s16(0x80153688 + 8 * i))
            i++;
        f32 scaled = (f32)((100 - w->spirit) / 40);
        scaled = scaled / mem_f32(0x8015368C + 8 * i);
        chance = (s32)((f64)scaled * 1000.0);
        break;
    }
    case 10: {
        s32 diff = opp->spirit - w->spirit;
        if (diff < 0)
            diff = 0;
        chance = 800 - 10 * diff;
        break;
    }
    case 11:
        chance = (s32)(1.0 / (f64)(4 - mem_s8(w->attrs + offsetof(WrestlerAttrs, weapon_luck))) * 1000.0);
        break;
    case 12: {
        if (w->meter_flags & meter_flags::FinisherMode) {
            chance = 1000;
            break;
        }
        s32 diff = (s8)(mem_s8(opp->attrs + offsetof(WrestlerAttrs, weight_class)) / 3) - (s8)(mem_s8(w->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);
        s32 row = diff >= 0 ? diff + 1 : 0;
        s32 opp_health = wrestler_health_eff(opp);
        u32 base = 0x801536B0 + 20u * (u32)row;
        u32 i = 0;
        while (opp_health < mem_s16(base + i))
            i += 4;
        chance = mem_s16(base + i + 2);
        break;
    }
    case 13: {
        u32 i = 0;
        while (w->spirit < mem_s16(0x80153714 + 4 * i))
            i++;
        chance = mem_s16(0x80153716 + 4 * i);
        break;
    }
    case 14: {
        s32 divisor = health / 10 + (s16)(w->spirit / 10) + 1;
        chance = (s32)(1.0 / (f64)(f32)divisor * 1000.0);
        break;
    }
    case 15: {
        u32 i = 0;
        while (w->escape < mem_s16(0x80153728 + 4 * i))
            i++;
        chance = mem_s16(0x8015372A + 4 * i);
        break;
    }
    case 16: chance = 700; break;
    case 17: chance = 500; break;
    case 18: chance = 600; break;
    case 19:
    case 20:
        chance = 100 * (s8)w->fall_chance;
        break;
    default:
        // ? the original rolls with s0 unset (its caller's register) for a kind above 20.
        VP_UNDECOMPILED("chance_roll kind > 20: the chance is an unset register");
    }
    if (!(chance < 1001))
        chance = 1000;
    if (chance < 0)
        chance = 0;
    return chance_check(chance);
}

// N64 0x8013070C: the health the odds and thresholds use: health_max (+0x28) with meter_flags 0x0C, else health.
// No Mercy: wrestler_health_eff (0x8011CD3C). The test is meter_flags & 0x0C (No Mercy & 0x04).
s32 wrestler_health_eff(const Wrestler *w) {
    return (w->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)) ? (const_cast<Wrestler *>(w))->health_max : w->health;
}

// N64 0x80134BB0: strike `flags` from w lands on the wrestler `d`.
// No Mercy: strike_land (0x80121330).
// - Takes the target's record, not a slot, and has no object (target >= 100) path.
// - The "in a hold" test is one byte (+0x72 0x03 / 0x10, No Mercy action_flags 0xC0 / 0x200) and there is
//   no stay_flags test.
// - No hit_move_copy and no thrown-object (0x100000) branch: relative_facing takes 2 arguments, and the
//   reaction kind and fall are read from the attacker's move record (+17, +23), with no reaction bit for
//   a kind < 0 or > 5.
// - Unblockable is 0x600 only (No Mercy 0x100600) and the block-hit test for 0x40 / location 0x10 is
//   gone.
// - The apron-dodge return is for 0x600 strikes with the attacker's place_action_flags 0x08 (No Mercy 0x360B and
//   location 1).
// - No object sound, no strike_dq_check, no drop-edge bit (No Mercy 0x400000, for its state 0xC1).
// - The attacker's +0x58 0x200 is cleared (No Mercy contact_flags 0x40).
// - No ladder or cage branches.
// - The apron fall kind uses 0x1000E0 / 0x306 / 0x600000 -> 4096 (No Mercy 0xE0 / 0x100306, no 4096).
// - The aftermath is checked always (No Mercy not for 0x140000) and hits_taken always grows (No Mercy
//   not for 0x100000).
// - 0x20010 gives 0x20 and, by chance_check(300), 0x10000 (No Mercy 0x10020 at once).
// - No (0x10010 == 0x10) test.
// - 0x80 is for 0x400008 without 0x10000 (No Mercy (0x10008) == 8).
// - No draped-over-ropes (0x80000 + chance_roll 18) branch: 0x80000 instead gives 0x2000 / 0x4000 and
//   step 4 when the defender's point_120.z < 528.0 (No Mercy: 0x400000 at a drop edge).
// - The 0x4418 knock-down is 0x404518 and the reaction == 4 and 0x1000000 branches are gone.
// - The table picks test 0x200202 (No Mercy 0x100202) and the pick bump 0x200206 (No Mercy 0x100306).
// Steps:
// - Nothing happens to a defender with +0x72 bits 0x03 set and 0x10 clear.
// - Otherwise it takes the strike (pair_other, opponent unless w is its partner, strike_flags,
//   hit_flags cleared, weapon_release, the side it was hit from) and the reaction bit from the
//   attacker's move (reaction kind at move +17).
// - By the defender's state:
//   - a blocking defender (0x4F) may counter within 3 frames (strike_counter_check) or holds the
//     block (0x50) unless the strike is a weapon one (0x600) or from behind (pose_flags 0x02);
//   - 0x35 / 0x36 / 0x38 may counter with the timed press;
//   - 0x18 / 0x37 / 0xB1 add strike bits; a taunt (0x1B) loses 10 spirit.
// - Then the statistics, and where it goes:
//   - on the apron (place_action_flags 0x10): knocked down (0x30) with a fall bit (0x200 onto it, 0x400-0x1000 off it);
//   - else the aftermath (bleeding / TKO), hits_taken, the hit bits, and a weighted reaction (knocked
//     down 0x30 or knocked back 0x38) from the tables by strike flags, health band, the defender's
//     state (running, off balance, dazed, else) and, for a weak strike in the last case, hits_taken.
void strike_land(Wrestler *w, Wrestler *target, u32 flags) {
    Wrestler *d = target;
    u8 hold = d->hold_flags;  // ? No Mercy's action_flags 0xC0 (in a hold) / 0x200 here as one byte
    if ((hold & hold_flags::InHold) && !(hold & hold_flags::RearHold))
        return;
    w->hits_taken = 0;
    d->pair_other = w->slot;
    if (w->partner != d->slot)
        d->opponent = w->slot;
    d->strike_flags = flags;
    d->hit_flags = 0;
    weapon_release(d);
    relative_facing(w, d);
    // the reaction kind of the attacker's move (No Mercy reads its copy, d->hit_move.reaction)
    switch (mem_s8(w->move + 17)) {
    case 0: d->hit_flags |= hit_flags::Reaction0; break;
    case 1: d->hit_flags |= hit_flags::Reaction1; break;
    case 2: case 3: case 4: case 5: d->hit_flags |= hit_flags::Reaction2; break;
    default: break;  // negative or 6 and up: no bit
    }
    switch (d->state) {
    case state::Blocking:
        if (!(d->role_flags & role_flags::RingsideAlly)) {
            if ((s16)d->count_timer < 3 && strike_counter_check(d, w))
                return;
            if (!(d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon)) &&
                !(d->pose_flags & pose_flags::FromBehind)) {
                wrestler_set_state_now(d, state::BlockHit);
                return;
            }
        }
        break;
    case state::BlockHit:  // the block holds unless a weapon strike or from behind
        if (!(d->role_flags & role_flags::RingsideAlly) &&
            !(d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon)) &&
            !(d->pose_flags & pose_flags::FromBehind))
            return;
        break;
    case state::Dazed: case state::OffBalance: case state::KnockedBack:  // the timed press counters
        if (timed_press_check(d, 0, 0, 2) && strike_counter_check(d, w))
            return;
        break;
    case state::SlumpedInCorner:
        if (d->frame_flags & frame_flags::CornerSlumped)
            d->strike_flags |= strike_flags::CornerSlumped;
        break;
    case state::HeldUpsideDown:
        d->strike_flags |= strike_flags::HeldUpsideDown;
        break;
    case state::AgainstRopesOnRaisedPlace:  // ? (No Mercy sets 0x80000 for DrapedOverRopes)
        d->strike_flags |= strike_flags::AgainstRaisedPlaceRopes;
        break;
    case state::Taunt:
        wrestler_add_spirit(d, -10);
        break;
    case state::ApronDodge:  // a weapon strike from an attacker with place_action_flags 0x08 misses
        if ((d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon)) && (w->place_action_flags & place_action_flags::InRing))
            return;
        break;
    default:
        break;
    }
    stats_count(w, (d->strike_flags & (strike_flags::WeaponSwing | strike_flags::RunningWeapon)) ? (s32)hit_stat::Weapon
                                                                                                  : (s32)hit_stat::Landed);
    w->scratch_flags &= (u16)~scratch_flags::StrikeDodged;  // +0x58 bit 0x200 (No Mercy contact_flags 0x40)
    if (d->place_action_flags & place_action_flags::OnApron) {  // on the apron: knocked down, with a fall bit
        u32 dir = 0;
        if (d->strike_flags & strike_flags::Weak)
            dir = chance_check(700) ? (u32)hit_flags::ApronFall : (u32)hit_flags::OffApron;
        if (d->strike_flags & (strike_flags::ApronIntoRing | strike_flags::ApronToFloor | strike_flags::ApronAlong |
                               strike_flags::FloorAtApron))
            dir = chance_check(800) ? (u32)hit_flags::ApronFall : (u32)hit_flags::OffApron;
        if (d->strike_flags & (strike_flags::Strong | strike_flags::AtRunner | strike_flags::GetupAttack | strike_flags::WeaponSwing))
            dir = hit_flags::OffApron;
        if (d->strike_flags & (strike_flags::ShoulderBlock | strike_flags::RunningAtWhippedOrSlumped |
                               strike_flags::RunningWeapon | strike_flags::RunningAtUpsideDown)) {
            dir = hit_flags::OffApronByRunner;
            if (w->place_action_flags & place_action_flags::OnFloor)
                dir = hit_flags::OffApron;
        }
        if (d->strike_flags & (strike_flags::FloorStrongAtApron | strike_flags::RunningFloorAtApron))
            dir = hit_flags::OffApronByFloorStrike;
        if (dir == 0)
            dir = hit_flags::OffApron;
        d->hit_flags |= dir;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (move_aftermath_check(w, w, d, 0))
        return;
    d->hits_taken = (u8)(d->hits_taken + 1);
    if ((s8)d->hits_taken >= 5)
        d->hits_taken = 4;
    hits_taken_decay(d, 0);
    if ((d->strike_flags & (strike_flags::RunningAtWhippedOrSlumped | strike_flags::CornerSlumped)) ==
        (strike_flags::RunningAtWhippedOrSlumped | strike_flags::CornerSlumped)) {
        d->hit_flags |= hit_flags::CornerRunHit;
        if (chance_check(300))
            d->hit_flags |= hit_flags::KnockedBack;
    }
    if ((d->strike_flags & (strike_flags::RunningAtUpsideDown | strike_flags::HeldUpsideDown)) ==
        (strike_flags::RunningAtUpsideDown | strike_flags::HeldUpsideDown))
        d->hit_flags |= hit_flags::UpsideDownFall;
    if ((d->strike_flags & (strike_flags::ShoulderBlock | strike_flags::RunningFloorAtApron)) &&
        !(d->strike_flags & strike_flags::FromBehind))
        d->hit_flags |= hit_flags::RunningStrikeFront;
    if ((d->strike_flags & (strike_flags::Strong | strike_flags::FloorStrongAtApron)) && mem_s8(w->move + 23) != 0)  // the move's fall flag
        d->hit_flags |= hit_flags::StrongStrikeFall;
    if (d->strike_flags & strike_flags::CornerRebound) {
        d->hit_flags |= hit_flags::CornerRebound;
        if (chance_check(500))
            d->hit_flags |= hit_flags::KnockedBack;
    }
    if ((d->strike_flags & (strike_flags::RunningWeapon | strike_flags::FromBehind | strike_flags::CornerSlumped |
                            strike_flags::HeldUpsideDown)) == strike_flags::RunningWeapon)
        d->hit_flags |= hit_flags::RunningWeaponFront;
    u32 strike_bits = d->strike_flags;
    if (strike_bits & strike_flags::AtCornerSlump) {
        if (strike_bits & strike_flags::CornerSlumped)
            d->hit_flags |= hit_flags::CornerStrike;
        else
            d->strike_flags = (strike_bits & (u32)~strike_flags::AtCornerSlump) | strike_flags::Weak;
        strike_bits = d->strike_flags;
    }
    if (strike_bits & strike_flags::AtUpsideDown) {
        if (strike_bits & strike_flags::HeldUpsideDown)
            d->hit_flags |= hit_flags::UpsideDownStrike;
        else
            d->strike_flags = (strike_bits & (u32)~strike_flags::AtUpsideDown) | strike_flags::Weak;
    }
    u32 hit_bits = d->hit_flags;
    if (hit_bits & hit_flags::KnockedBack) {
        wrestler_set_state_free_now(d, state::KnockedBack);
        return;
    }
    if (d->strike_flags & strike_flags::CornerSlumped) {
        d->hit_flags = hit_bits | hit_flags::CornerKnockdown;
        if (d->strike_flags & strike_flags::ApronIntoRing)
            d->hit_flags = hit_bits | (hit_flags::CornerKnockdown | hit_flags::CornerFromApron);
    }
    if ((d->strike_flags & strike_flags::HeldUpsideDown) && !(d->hit_flags & hit_flags::UpsideDownStrike))
        d->hit_flags |= hit_flags::UpsideDownFall;
    strike_bits = d->strike_flags;
    if ((strike_bits & strike_flags::AgainstRaisedPlaceRopes) && (f64)d->point_120.z < 528.0) {
        // ? the state is not changed here, only the step (as No Mercy's drop-edge branch)
        d->hit_flags |= (strike_bits & strike_flags::Weak) ? (u32)hit_flags::RaisedRopesWeak : (u32)hit_flags::RaisedRopesOther;
        d->state_step = 4;
        return;
    }
    hit_bits = d->hit_flags;
    if (hit_bits & (hit_flags::UpsideDownStrike | hit_flags::UpsideDownFall | hit_flags::CornerKnockdown | hit_flags::CornerStrike |
              hit_flags::CornerRunHit | hit_flags::CornerRebound | hit_flags::RunningStrikeFront |
              hit_flags::RunningWeaponFront | hit_flags::StrongStrikeFall)) {
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    strike_bits = d->strike_flags;
    if (strike_bits & (strike_flags::ShoulderBlock | strike_flags::RunningAtWhippedOrSlumped | strike_flags::GetupAttack |
              strike_flags::RunningWeapon | strike_flags::RunningAtUpsideDown | strike_flags::RunningFloorAtApron)) {
        if ((strike_bits & strike_flags::GetupAttack) && mem_s8(w->move + 17) == 4)
            d->hit_flags = hit_bits | hit_flags::MoveReaction;
        else
            d->hit_flags |= hit_flags::KnockedDown;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    s32 health = wrestler_health_eff(d);
    s32 band = 0;
    while (health < mem_s16(0x80153A80 + 2u * (u32)band)) {  // the health bands (No Mercy A_HEALTH_BANDS)
        band++;
        if (band >= 4)
            break;
    }
    strike_bits = d->strike_flags;
    // s16 weights that add up to 1000, two a row (three for a weak strike at a dazed one): knocked down
    // (0x40000), knocked back, knocked down (0x20000); strike flags 0x200206 move the pick on by one below
    u32 row;
    if (strike_bits & strike_flags::ApronToFloor) {
        row = 0x80153B60 + 4u * (u32)band;
    } else if (d->place_action_flags & place_action_flags::Running) {
        if (strike_bits & (strike_flags::Strong | strike_flags::WeaponSwing | strike_flags::FloorStrongAtApron)) row = 0x80153AF0 + 4u * (u32)band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x80153B00;
        else if (strike_bits & strike_flags::Weak) row = 0x80153AE0 + 4u * (u32)band;
        else row = 0x80153B04;
    } else if (d->state == state::OffBalance) {
        if (strike_bits & (strike_flags::Strong | strike_flags::WeaponSwing | strike_flags::FloorStrongAtApron)) row = 0x80153B18 + 4u * (u32)band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x80153B28;
        else if (strike_bits & strike_flags::Weak) row = 0x80153B08 + 4u * (u32)band;
        else row = 0x80153B2C;
    } else if (d->state == state::Dazed) {
        if (strike_bits & (strike_flags::Strong | strike_flags::WeaponSwing | strike_flags::FloorStrongAtApron)) row = 0x80153B48 + 4u * (u32)band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x80153B58;
        else if (strike_bits & strike_flags::Weak) row = 0x80153B30 + 6u * (u32)band;  // ? 6 a band, as No Mercy
        else row = 0x80153B5C;
    } else {
        if (strike_bits & (strike_flags::Strong | strike_flags::WeaponSwing | strike_flags::FloorStrongAtApron)) row = 0x80153AC8 + 4u * (u32)band;
        else if (strike_bits & strike_flags::AtRunner) row = 0x80153AD8;
        else if (strike_bits & strike_flags::Weak) row = 0x80153A78 + 16u * (u32)(s32)(s8)d->hits_taken + 4u * (u32)band;
        else row = 0x80153ADC;
    }
    s32 roll = rand_pool_next();
    s32 pick = 0;
    for (;;) {
        s32 weight = mem_s16(row + 2u * (u32)pick);
        if (!(weight < roll))
            break;
        roll -= weight;
        pick++;
        if (pick >= 4)
            break;
    }
    if (d->strike_flags & (strike_flags::Strong | strike_flags::AtRunner | strike_flags::WeaponSwing | strike_flags::FloorStrongAtApron))
        pick++;
    if (pick == 0) {
        d->hit_flags |= hit_flags::MoveReaction;
        wrestler_set_state_free_now(d, state::KnockedDown);
    } else if (pick == 1) {
        d->hit_flags |= hit_flags::KnockedBack;
        wrestler_set_state_free_now(d, state::KnockedBack);
    } else if (pick == 2) {
        d->hit_flags |= hit_flags::KnockedDown;
        wrestler_set_state_free_now(d, state::KnockedDown);
    } else {
        wrestler_set_state_free_now(d, state::KnockedDown);
    }
}

// N64 0x80135B60: after a landed move, whether the defender d bleeds or staggers toward a TKO.
// Sets d->fall_move from the move table, clears and then sets the aftermath bits at +0x66, and puts
// d in 0x32 when it bleeds (bit 0x02), else 0x31 (TKO stagger, bit 0x01); returns 1 when it did.
// `how` (0 from a strike or dive, 1 from a hit while down, 2 from a move) picks the pose bits: 0x04
// slumped in the corner for 0, 0x08 for 1, and for 2 end_pose, then 0x08 and FaceDown when lying.
// No Mercy: move_aftermath_check (0x801227A4).
// - The bleed test: the defender's bonus_flags 0x02 does not stop it but takes another path (rule
//   0x1000 and both role_flags 0x08, then chance_roll(d, 0, 5) -> bits 0x102), else chance_roll(att, d, 4)
//   -> 0x02; there are no role_flags 0x10 / 0x04 tests and no match type 0x80000 bit.
// - The TKO test needs rule 0x01 (No Mercy: none), the move's +10, not on the apron (place_action_flags 0x10, No
//   Mercy location 0x02) and not meter_flags 0x04; under rule 0x08 it rolls chance_roll(d, 0, 8) first,
//   and without that rule or when it fails chance_roll(att, d, 6) (No Mercy chance_roll(att, d, 5)).
// - The TKO's extra bits: 0x20 when att is d's partner or d itself (No Mercy 0x20 for the attacker's
//   meter_flags 0x04), 0x40 for the attacker's meter_flags 0x04, 0x80 without its role_flags 0x08 (No Mercy's
//   rule / location / partner tests for 0x40 are gone).
// - The bits are OR'd into +0x66 (cleared at the start) where No Mercy stores them; the slumped state
//   is 0x18; the states set are 0x32 / 0x31 (No Mercy 0x2F / 0x2E).
s32 move_aftermath_check(const Wrestler *w, Wrestler *att, Wrestler *d, s32 how) {
    // 0x800906B0: the move table, 1096 bytes per move slot (No Mercy's A_MOVE_ANIMS)
    u16 link = mem_u16(A_MOVE_ANIMS + 1096u * (u32)(s32)(s8)w->move_slot + 2u * (u32)(s32)w->move_num);
    d->tko_flags = 0;  // the aftermath bits (No Mercy's tko_flags)
    d->fall_move = (s16)link;
    u32 aftermath = 0;
    if ((g_match_rules & match_rules::Bleeding) && mem_s8(w->move + 9) != 0 && mem_s8(d->attrs + offsetof(WrestlerAttrs, bleed_tendency)) != 0 &&
        att->partner != d->slot && att->slot != d->slot) {
        if (d->bonus_flags & bonus_flags::Bled) {
            if ((g_match_rules & match_rules::FirstBlood) && (att->role_flags & d->role_flags & role_flags::Legal))
                aftermath = chance_roll(d, nullptr, 5) ? (u32)(tko_flags::Bleeding | tko_flags::FirstBlood) : 0;
        } else if (chance_roll(att, d, 4)) {
            aftermath = tko_flags::Bleeding;
        }
    }
    u32 rules = g_match_rules;
    if ((rules & match_rules::Tko) && mem_s8(w->move + 10) != 0 && !(d->place_action_flags & place_action_flags::OnApron) &&
        !(d->meter_flags & meter_flags::FinisherMode)) {
        bool tko = (rules & match_rules::Knockout) && chance_roll(d, nullptr, 8);
        if (!tko)
            tko = chance_roll(att, d, 6) != 0;
        if (tko) {
            aftermath |= tko_flags::TkoRoll;
            if (att->partner == d->slot)
                aftermath |= tko_flags::FromPartnerOrSelf;
            if (att->slot == d->slot)
                aftermath |= tko_flags::FromPartnerOrSelf;
            if (att->meter_flags & meter_flags::FinisherMode)
                aftermath |= tko_flags::StayInByChance;
            if (!(att->role_flags & role_flags::Legal))
                aftermath |= tko_flags::FromOutsider;
        }
    }
    if (!(aftermath & (tko_flags::TkoRoll | tko_flags::Bleeding)))
        return 0;
    if (how == 1) {
        aftermath |= tko_flags::FromLyingPose;
    } else if (how == 0) {
        if (d->state == state::SlumpedInCorner)
            aftermath |= tko_flags::FromSlump;
    } else if (how == 2) {
        u8 pose = d->anim_player[7];  // the pose the animation ends in (No Mercy's AP_END_POSE)
        d->end_pose = pose;
        if ((s8)pose >= 20) {
            aftermath |= tko_flags::FromLyingPose;
            if (pose & 1)
                d->pose_flags |= pose_flags::FaceDown;
            else
                d->pose_flags &= (u16)~pose_flags::FaceDown;
        }
    }
    d->tko_flags = (u16)(d->tko_flags | aftermath);
    wrestler_set_state_free_now(d, (aftermath & tko_flags::Bleeding) ? state::BleedingStagger : state::TechnicalKnockoutStagger);
    return 1;
}

// N64 0x8013711C: states 0x28 / 0x6A / 0x6B, the ground attack at a downed opponent.
// - Step 0: in 0x28 7820 and generic move 22, or 7824 and move 25 with weapon_flags 0x02; else the move
//   from 0x80153B90 (0x80153B98 for 0x6B; s16 x4: +4 when the opponent's place_action_flags 0x400, which also sets
//   the attacker's +0x58 bit 0x01; +2 with its pose_flags 0x01) in the wrestler's style. The opponent's
//   escape grows by the last frame of the hit window (anim_player[9]).
// - Step 1 the hit test (kind 4 in 0x28, else 2): statistics (kind 2 in 0x28), the hit wrestler pairs
//   with the attacker and goes to 0x6C (hit while down); the opponent's escape shrinks by 30 less the
//   frames left (at least 0) and the attacker's own hits_taken clears.
// - Steps 1-2 the slide: with nobody in reach 8.0 past that frame; at a wrestler with place_action_flags
//   0x200, 8.0 from it on, or 4.0 before it with +0x58 bit 0x01; anything else 4.0 with
//   pose_flags 0x6000. Then pose_flags 0x6000, bounds and events.
// No Mercy: state_28_weapon_ground_attack (0x80123BD4).
// - Step 0: no running-with-weapon case (No Mercy 0x62 with a weapon); the 0x28 animation is the one
//   of two fixed ids by weapon_flags 0x02 (No Mercy 12493 + 5 x the weapon family, move 110);
//   scratch_flags 0x01 is set from the opponent's place_action_flags 0x400 (No Mercy action_flags 0x10).
// - Step 1: frame bits cleared the same, strike_hit_test (w, kind) with kind 4 / 2; no hit_move_copy,
//   no object sound and no strike_dq_check; stats_count takes (w, kind); the hit state is 0x6C (No
//   Mercy 0x63).
// - Step 2: the lying test is place_action_flags 0x200 (No Mercy action_flags 0x08) and the slot is not checked (No
//   Mercy's decomp tested hit < 4); bounds via strike_keep_in_bounds.
void state_28_weapon_ground_attack(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 current = w->state;
        if (current == state::WeaponGroundAttack) {
            s32 anim, move;
            if (w->weapon_flags & weapon_flags::WeaponKindBelow5) {  // ? weapon_flags 0x02 (0x01 is holding a weapon)
                anim = 7824;
                move = 25;
            } else {
                anim = 7820;
                move = 22;
            }
            wrestler_set_anim(ctx->self, anim, 3);
            wrestler_set_generic_move(ctx->self, move);
        } else {
            u32 move_entry = 0x80153B90;  // the ground attack moves, s16 x4
            if (current == state::RunningGroundAttack)
                move_entry = 0x80153B98;  // from the run
            if (ctx->rec_a->place_action_flags & place_action_flags::Sitting) {
                move_entry += 4;
                w->scratch_flags |= 1;
            }
            if (ctx->rec_a->pose_flags & pose_flags::FaceDown)
                move_entry += 2;
            wrestler_start_move(ctx->self, ctx->slot, mem_s16(move_entry));
            wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 3);
        }
        ctx->rec_a->escape = (s16)(ctx->rec_a->escape + ctx->self->anim_player[9]);  // + the hit window's last frame
        ctx->self->state_step++;
        return;
    }
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 hit_slot = strike_hit_test(ctx->self, ctx->self->state == state::WeaponGroundAttack ? 4 : 2);
        if (hit_slot != -1) {
            stats_count(ctx->self, ctx->self->state == state::WeaponGroundAttack ? (s32)hit_stat::Weapon : (s32)hit_stat::Landed);
            // The original does not check the slot.
            if ((u32)hit_slot >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            g_wrestlers[hit_slot].pair_other = ctx->slot;
            g_wrestlers[hit_slot].opponent = ctx->slot;
            wrestler_set_state_now(&g_wrestlers[hit_slot], state::HitWhileDown);
            s32 left = (s32)ctx->self->anim_player[4] - ctx->self->anim_frame;
            s32 escape_cut = left < 30 ? 30 - left : 0;
            ctx->rec_a->escape = (s16)(ctx->rec_a->escape - escape_cut);
            ctx->self->hits_taken = 0;
            ctx->self->state_step++;
        }
        [[fallthrough]];
    }
    case 2: {
        s32 hit = wrestler_probe_contact(ctx->self, nullptr, -1);
        if (hit != -1) {
            // The original does not check the slot.
            if ((u32)hit >= 4)
                VP_UNDECOMPILED("wrestler_probe_contact returned a slot past the four wrestlers");
            if (g_wrestlers[hit].place_action_flags & place_action_flags::Down) {  // a lying wrestler (No Mercy action_flags 0x08)
                w = ctx->self;
                if (!(w->anim_frame < w->anim_player[9]))
                    wrestler_slide(w, 8.0f);
                else if (w->scratch_flags & 1)
                    wrestler_slide(w, 4.0f);
            } else {
                ctx->self->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
                wrestler_slide(ctx->self, 4.0f);
            }
        } else if (ctx->self->anim_player[9] < ctx->self->anim_frame) {
            wrestler_slide(ctx->self, 8.0f);
        }
        ctx->self->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
        strike_keep_in_bounds(ctx->self);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x80137464: states 0x26 / 0x27, a swing of the held weapon (0x26 light, 0x27 hard).
// - Step 0: the animation 7818 (7822 with weapon_flags 0x02), +1 in 0x27, and the generic move by the
//   animation that is playing (7818 -> 20, 7819 -> 21, 7822 -> 23, 7823 -> 24).
// - Step 1: the hit test (kind 3): a hit lands with strike flags 0x200 (step 2).
// - Steps 1-2: the slide (2.0), bounds and the events.
// No Mercy: state_26_weapon_swing (0x80123FDC).
// - The animation is one of four fixed ids by weapon_flags 0x02 and the state (No Mercy 12490 / 12491 +
//   5 x the weapon family); the generic move is chosen from the animation id now playing (No Mercy
//   107 / 108 by the state).
// - Steps 1-2 also slide the wrestler by 2.0 (wrestler_slide) before the bounds
//   (strike_keep_in_bounds); strike_hit_test takes (w, kind) and strike_land the record.
void state_26_weapon_swing(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 anim = ((w->weapon_flags & weapon_flags::WeaponKindBelow5) ? 7822 : 7818) + (w->state == state::WeaponSwingHard ? 1 : 0);  // ? weapon_flags 0x02
        wrestler_set_anim(w, anim, 3);
        s32 move;
        switch (ctx->self->anim_id) {
        case 7818: move = 20; break;
        case 7819: move = 21; break;
        case 7822: move = 23; break;
        case 7823: move = 24; break;
        default:
            // ? the original passes a register it never set here (s1, the caller's value)
            VP_UNDECOMPILED("anim_id is not one of the four swings after wrestler_set_anim");
        }
        wrestler_set_generic_move(ctx->self, move);
        ctx->self->state_step++;
        return;
    }
    case 1: {
        s32 hit_slot = strike_hit_test(w, 3);
        if (hit_slot != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)hit_slot >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[hit_slot], strike_flags::WeaponSwing);
        }
        break;
    }
    case 2:
        break;
    default:
        return;
    }
    wrestler_slide(ctx->self, 2.0f);
    strike_keep_in_bounds(ctx->self);
    move_event(ctx, 0);
}

// N64 0x80137710: states 0x29 / 0x2A, breaking up a pin or hold (0x2A from the run).
// - Step 0: weapon_release, then move 0xDE (0xDF in 0x2A) in the wrestler's style.
// - Step 1: clears the frame bit, hit test kind 20: statistics, and the pin or hold is broken through its holder:
//   - hit the holder (+0x72 bit 0x01): a carrier (0x8A) gets state_flags 0x04 and the breaker as
//     pair_other, anyone else state_flags 0x10;
//   - hit the held one: its opponent, the holder, gets state_flags 0x10.
//   The breaker's own hits_taken clears.
// - Steps 1-2: bounds and events.
// No Mercy: state_29_break_up (0x801241E0).
// - No weapon case (No Mercy move 104 with weapon_flags 0x01): step 0 calls weapon_release first and
//   always starts move 0xDE / 0xDF.
// - No referee case (No Mercy role_flags 0x04, kind 23, stay_flags): one hit test, kind 20.
// - The hold test is +0x72 bit 0x01 (No Mercy action_flags 0x40); the carrier is 0x8A; pair_other is set
//   from ctx->self->slot; stats_count takes (w, kind); bounds via strike_keep_in_bounds.
void state_29_break_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        weapon_release(w);
        wrestler_start_move(ctx->self, ctx->slot, ctx->self->state == state::RunningBreakUpPinOrHold ? 0xDF : 0xDE);
        wrestler_set_anim(ctx->self, move_anim_id(ctx->self, 0), 3);
        ctx->self->state_step++;
        return;
    case 1: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 hit_slot = strike_hit_test(ctx->self, 20);
        if (hit_slot != -1) {
            stats_count(ctx->self, hit_stat::Landed);
            // The original does not check the slot.
            if ((u32)hit_slot >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            Wrestler *hit = &g_wrestlers[hit_slot];
            if (hit->hold_flags & hold_flags::Holding) {  // the holder (No Mercy's action_flags 0x40)
                if (hit->state == state::CarryAttacker) {
                    hit->state_flags |= 4;
                    hit->pair_other = ctx->self->slot;
                } else {
                    hit->state_flags |= state_flags::BrokenUp;
                }
            } else {
                s32 hit_opponent = hit->opponent;
                // The original does not check the slot.
                if ((u32)hit_opponent >= 4)
                    VP_UNDECOMPILED("the hit wrestler's opponent is past the four wrestlers");
                g_wrestlers[hit_opponent].state_flags |= state_flags::BrokenUp;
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
    strike_keep_in_bounds(ctx->self);
    move_event(ctx, 0);
}

// N64 0x80137DD4: a strike from the raised place at the floor (0xAC) or from the floor at it (0xAD).
// - Step 0: clears the slot's frame bit and starts 8255 with generic move 85 (0xAC) or 8256 with move
//   86 (0xAD).
// - Step 1: the hit test (kind 24): a hit lands with strike flags 0x800000 (step 2).
// - Steps 1-2: the slide (2.0), keep_in_bounds_self (2.0, joints 2) and the events.
// No Mercy: state_BF_strike_raised_at_floor (0x80124720).
// - Two states share it here, with 8255 / 85 and 8256 / 86 (No Mercy's has only the first, 13067 / 73).
// - The frame bit is cleared in step 0 (No Mercy step 1).
// - The hit test is kind 24 (No Mercy 27) with strike_hit_test (w, kind); strike_land takes the record.
void state_AC_strike_raised_at_floor(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        // the slot's bit out of the frame's bit word (No Mercy's g_frame_bits / A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        s32 anim, move;
        if (w->state == state::StrikeFromRaisedPlaceAtFloor) {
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
        s32 hit_slot = strike_hit_test(w, 24);
        if (hit_slot != -1) {
            ctx->self->state_step++;
            // The original does not check the slot.
            if ((u32)hit_slot >= 4)
                VP_UNDECOMPILED("strike_hit_test returned a slot past the four wrestlers");
            strike_land(ctx->self, &g_wrestlers[hit_slot], strike_flags::FromRaised);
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

// N64 0x80141E0C: the animation file of the current move: the s16 table at 0x8016D0B0 indexed by
// +0x2EA (No Mercy's move_anim) plus 8278 plus `part` (for most paired moves 0 the
// attacker's, 1 the receiver's).
// No Mercy: move_anim_id (0x80130878). Table 0x8016D0B0 (No Mercy 0x8015A700), index at +0x2EA (No Mercy
// +0x30A), base 8278 (No Mercy 13090).
s32 move_anim_id(const Wrestler *w, s32 part) {
    s16 move_anim = (const_cast<Wrestler *>(w))->move_anim;
    return mem_s16(A_STYLE_ANIMS + (u32)(2 * (s32)move_anim)) + part + 8278;
}

// N64 0x800F9090: puts w and other into their paired states (wrestler_pair_set_state), then sets place_action_flags
// 0x01 and update_flags 0x02 on both.
void wrestler_pair_set_state_move(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    wrestler_pair_set_state(w, state_a, other, state_b);
    w->place_action_flags |= place_action_flags::Busy;      // ? already set by wrestler_pair_set_state; the original sets it again
    other->place_action_flags |= place_action_flags::Busy;
    w->update_flags |= update_flags::Updated;
    other->update_flags |= update_flags::Updated;
}

// N64 0x800F9138: starts a two-wrestler state: w goes to state_a and other to state_b.
// - Each from step 0 with scratch_flags, state_flags and +0x24 cleared, update_flags 0x01 off and 0x10 on, misc_flags
//   0x10 off, place_action_flags 0x01 on, pose_flags 0x20 off, and unpaired.
// - Both drop out of every record's pair_slot / +0x2C0 (pair_link_clear_others).
// - Then w gets update_flags 0x04, pair_other -1 and pair_slot = other's slot; the two become each other's opponent
//   and other's pair_other is w.
void wrestler_pair_set_state(Wrestler *w, s32 state_a, Wrestler *other, s32 state_b) {
    w->state = (s16)state_a;
    w->state_step = 0;
    w->scratch_flags = 0;
    w->state_flags = 0;
    wf<s16>(w, 0x24) = 0;
    w->update_flags = (u16)(w->update_flags & (u16)~update_flags::RunAgain);
    w->misc_flags = (u16)(w->misc_flags & (u16)~misc_flags::RunStrikeCamera);
    w->place_action_flags = (u16)(w->place_action_flags | place_action_flags::Busy);
    w->pose_flags = (u16)(w->pose_flags & (u16)~pose_flags::PushingDazed);
    w->update_flags = (u16)(w->update_flags | update_flags::StateSet);
    wrestler_unpair(w);
    other->state = (s16)state_b;
    other->state_step = 0;
    other->scratch_flags = 0;
    other->state_flags = 0;
    wf<s16>(other, 0x24) = 0;
    other->update_flags = (u16)(other->update_flags & (u16)~update_flags::RunAgain);
    other->misc_flags = (u16)(other->misc_flags & (u16)~misc_flags::RunStrikeCamera);
    other->place_action_flags = (u16)(other->place_action_flags | place_action_flags::Busy);
    other->pose_flags = (u16)(other->pose_flags & (u16)~pose_flags::PushingDazed);
    other->update_flags = (u16)(other->update_flags | update_flags::StateSet);
    wrestler_unpair(other);
    pair_link_clear_others(w);
    pair_link_clear_others(other);
    w->update_flags |= update_flags::PairLeader;
    w->pair_other = -1;
    w->pair_slot = other->slot;
    w->opponent = other->slot;
    other->opponent = w->slot;
    other->pair_other = w->slot;
}

// N64 0x800F9260: removes w's slot from every live record's pair_slot and +0x2C0 (No Mercy's
// pair_slot2), setting each match to -1; a record left with both -1 loses update_flags 0x04. Records with
// +0x18 == -1 (empty slots) are skipped; w's own record is not.
void pair_link_clear_others(Wrestler *w) {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *rec = &g_wrestlers[i];
        if (rec->roster_id == -1)  // an empty slot (No Mercy's roster_id)
            continue;
        if (rec->pair_slot == w->slot)
            rec->pair_slot = -1;
        if (rec->pair_slot2 == w->slot)
            rec->pair_slot2 = -1;
        if (rec->pair_slot != -1)
            continue;
        if (rec->pair_slot2 != rec->pair_slot)
            continue;
        rec->update_flags = (u16)(rec->update_flags & (u16)~update_flags::PairLeader);
    }
}

// N64 0x801255E0: counts a hit (and its damage) in the current damage history entry (the byte pair
// at damage_history + 2 x +0x2F4); nothing for mode != 0 or no damage.
// (No counterpart given; it is No Mercy's damage_history_add (0x80111F90) line for line.)
void damage_history_add(Wrestler *w, s32 damage, s32 mode) {
    if (mode != 0)
        return;
    if (damage == 0)
        return;
    u32 entry = w->damage_history + 2u * (u32)w->damage_hist_pos;  // the current entry
    mem_w8(entry, (u8)(mem_u8(entry) + 1));
    entry = w->damage_history + 2u * (u32)w->damage_hist_pos;
    mem_w8(entry + 1, (u8)(mem_u8(entry + 1) + damage));
}

// N64 0x801256C4: the damage of `src`'s current move (its `move` record) landed by `att` on `d`.
// - The damage: the base (+0x06) scaled by att's region condition + 50 %, plus (strength - defence)
//   x base / 10 and the spirit difference / 20 (each part not below 0), x1.2 in finisher mode.
// - It comes off d's health (mode 1 in states 72 / 76 / 78, 2 with the move's flag 0x8000000) and
//   goes into the damage history.
// - A quarter of it comes off +0x28 (not below 64).
// - Then the five regions (state 76 adds the table by both +22 traits), the weakest region, then
//   the spirit each side gets (+0x07 / +0x08).
// - Returns the damage.
// (No counterpart given; it does what No Mercy's apply_damage (0x80112074) and spirit_exchange do.)
s32 apply_damage(Wrestler *src, Wrestler *att, Wrestler *d) {
    u32 move_rec = src->move;
    s32 region = mem_s8(move_rec + 11);
    s32 base = mem_s8(move_rec + 6);
    s32 hit_kind = mem_s8(move_rec + 12);
    f32 condition = wrestler_region_condition(att, region);
    s32 parts[3];
    parts[0] = (s32)(((f64)condition + 50.0) * (f64)base * 0.01);
    parts[1] = ((s32)mem_s8(att->attrs + offsetof(WrestlerAttrs, attack) + region) - (s32)mem_s8(d->attrs + offsetof(WrestlerAttrs, defence) + hit_kind)) * base / 10;
    if (base != 0)
        parts[2] = (att->spirit - d->spirit) / 20;
    else
        parts[2] = 0;
    s32 damage = 0;
    for (s32 i = 0; i < 3; i++) {
        if (parts[i] < 0)
            parts[i] = 0;
        damage += parts[i];
    }
    if (att->meter_flags & meter_flags::FinisherMode)  // finisher mode
        damage = (s32)((f64)damage * 1.2);
    s32 mode = (d->state == state::GroundHoldDefender || d->state == state::PinDefender ||
                d->state == state::PinFromMoveDefender) ? 1 : 0;
    if (mem_u32(move_rec + 28) & 0x8000000)
        mode = 2;
    wrestler_add_health(d, -damage, mode);
    if (mode == 0 && damage != 0) {  // damage_history_add, inlined
        u32 entry = d->damage_history + 2u * (u32)d->damage_hist_pos;
        mem_w8(entry, (u8)(mem_u8(entry) + 1));
        entry = d->damage_history + 2u * (u32)d->damage_hist_pos;
        mem_w8(entry + 1, (u8)(mem_u8(entry + 1) + damage));
    }
    s32 max_cut = damage / 4;
    if (max_cut <= 0 && base != 0)
        max_cut = 1;
    wf<u16>(d, 0x28) = (u16)((u16)d->health_max - max_cut);  // No Mercy's health_max
    if ((s16)(u16)d->health_max < 65)
        wf<u16>(d, 0x28) = 64;
    for (s32 i = 0; i < 5; i++) {
        f32 region_damage = (f32)mem_s8(move_rec + 18 + i);
        if (d->state == state::GroundHoldDefender && !((f64)region_damage == 0.0))
            region_damage = region_damage + mem_f32(0x801535C4 + 12u * (u32)(s32)mem_s8(att->attrs + offsetof(WrestlerAttrs, hold_skill)) +
                                                    4u * (u32)(s32)mem_s8(d->attrs + offsetof(WrestlerAttrs, hold_skill)));
        region_damage = -region_damage;
        region_add(d, i, region_damage);  // region_add
    }
    if (hit_kind != 4) {
        f32 lowest = 50.0f;
        for (s32 i = 0; i < 4; i++)
            if (wf<f32>(d, 0x2A4 + 4u * (u32)i) <= lowest)
                lowest = wf<f32>(d, 0x2A4 + 4u * (u32)i);
        if (wf<f32>(d, 0x2A4 + 4u * (u32)hit_kind) <= lowest)
            d->weakest_region = (u8)hit_kind;
    }
    s32 att_spirit_gain = mem_s8(move_rec + 7);  // the attacker's spirit
    if (att->state != state::GroundHoldDefender && att->health < 49)
        att_spirit_gain += 3;
    if (att->bonus_flags & bonus_flags::Bled) {
        att_spirit_gain += mem_s8(0x801535C0 + (u32)(s32)mem_s8(att->attrs + offsetof(WrestlerAttrs, bled_spirit)));
        if (att_spirit_gain < 0)
            att_spirit_gain = 0;
    }
    wrestler_add_spirit(att, att_spirit_gain);
    s32 d_spirit_gain = mem_s8(move_rec + 8);  // the defender's
    if (d->bonus_flags & bonus_flags::Bled)
        d_spirit_gain += mem_s8(0x801535C0 + (u32)(s32)mem_s8(d->attrs + offsetof(WrestlerAttrs, bled_spirit)));
    wrestler_add_spirit(d, d_spirit_gain);
    spirit_update(d, 3);
    att->meter_flags |= meter_flags::DamageExchanged;
    d->meter_flags |= meter_flags::DamageExchanged;
    return damage;
}

// N64 0x8013067C: adds `amount` to w's body-region value `region` (the f32 array at +0x2A4, No
// Mercy's +0x2C4 regions) and clamps it at 0 from below (a double compare).
void region_add(Wrestler *w, s32 region, f32 amount) {
    f32 value = wf<f32>(w, 0x2A4 + 4u * (u32)region) + amount;
    wf<f32>(w, 0x2A4 + 4u * (u32)region) = value;
    if ((f64)value < 0.0)
        wf<f32>(w, 0x2A4 + 4u * (u32)region) = 0.0f;
}

// N64 0x80133834: whether w goes over the side of the ring the d-pad / bounds bits `dpad` (& 0xF00)
// name, and which side (w->dir).
// - A diagonal (0x900 / 0x500 / 0x600 / 0xA00: sides 0-3) moves on to the next side (+1, & 3) when
//   w's facing is 513-1535 off the side's angle (table 0x80153C10).
// - A straight one is 0x800 / 0x100 / 0x400 / 0x200 (sides 0-3).
// - Then with hit_flags bit 0x00800000 the facing must be within 226 of the side's angle, without it
//   at least 1821 off; if so w->dir is the side and 1 is returned, else 0.
s32 knockdown_dir_from_zone(Wrestler *w, u16 dpad) {
    u32 zone_bits = dpad & 0xF00;
    s32 side;
    if (dpad_diagonal_quadrant((u16)zone_bits) != ring_corner::None) {
        if (zone_bits == 0x900) side = ring_side::Far;
        else if (zone_bits == 0x500) side = ring_side::Right;
        else if (zone_bits == 0x600) side = ring_side::Near;
        else if (zone_bits == 0xA00) side = ring_side::Left;
        else VP_UNDECOMPILED("side from the caller's s1");  // ? unreachable: the quadrant test admits only these four
        s32 off = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)side), w->facing));  // angle_diff
        if ((u32)(off - 513) < 1023)
            side = (side + 1) & 3;
    } else {
        if (zone_bits == 0x800) side = ring_side::Far;
        else if (zone_bits == 0x100) side = ring_side::Right;
        else if (zone_bits == 0x400) side = ring_side::Near;
        else if (zone_bits == 0x200) side = ring_side::Left;
        else VP_UNDECOMPILED("side from the caller's s1");  // ? the original keeps whatever its caller left in s1
    }
    s32 off = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)side), w->facing));  // angle_diff
    u32 back = (w->hit_flags >> 23) & 1;
    if (back && off < 227) {
        w->dir = (s16)side;
        return 1;
    }
    if (!back && !(off < 1821)) {
        w->dir = (s16)side;
        return 1;
    }
    return 0;
}

// N64 0x80134850: the wrestlers w's attack `kind` can reach, in out[0..3] (-1 filled, -1 ended), the
// opponent moved to the front.
// - Each kind gives a place mask the target must not have (`skip`), one it must have (`need`, -1
//   any) and a state that passes regardless (`pass`, -1 none), tested against the target's
//   (+0x72 << 16 | place_action_flags).
// - Targets with +0x18 == -1 and w itself are left out, and kind 0 (a grab) leaves out w's partner.
// - Kinds 5 / 8 / 9 / 12 depend on the animation frame against anim_player[8..9]:
//   - in the window: skip 517 / pass 139;
//   - on its last frame: (kind 9 or anim_player[6] 2) skip 5 / need 512 / pass 139, or else skip
//     517 / pass 139;
//   - anywhere else nothing is collected.
void hit_candidates(Wrestler *w, s32 kind, s32 *out) {
    for (s32 i = 3; i >= 0; i--)
        out[i] = -1;
    s32 need = -1;
    s32 pass = -1;
    u32 skip;
    if ((u32)kind >= 26)
        VP_UNDECOMPILED("kind >= 26: skip mask from a stale t1");  // ? the original goes on with t1 unset
    switch (kind) {
    case 0: {
        u32 flags = w->grapple_flags;
        if (flags & grapple_flags::Grab) {
            skip = 0x30013;
            need = place_action_flags::Running;
        } else if (flags & grapple_flags::FromApron) {
            skip = 115;
        } else {
            u16 place = w->place_action_flags;
            if ((place & place_action_flags::InRing) || (place & place_action_flags::RaisedPlace))
                skip = 35;
            else
                skip = 3;
            pass = state::LockupDefender;  // 0x55
        }
        break;
    }
    case 1: case 10: case 13: case 21: case 22: case 25:
        skip = (place_action_flags::Busy | place_action_flags::Aerial | place_action_flags::Down);
        break;
    case 3:
        skip = (place_action_flags::Busy | place_action_flags::Aerial | place_action_flags::Down);
        pass = state::ApronDodge;
        break;
    case 23:
        skip = (place_action_flags::Busy | place_action_flags::Aerial | place_action_flags::InRing | place_action_flags::Down);
        pass = state::ApronDodge;
        break;
    case 5: case 8: case 9: case 12: {
        s32 frame = w->anim_frame;
        if (!(frame < (s32)w->anim_player[8]) && frame < (s32)w->anim_player[9]) {
            skip = (place_action_flags::Busy | place_action_flags::Aerial | place_action_flags::Down);
            pass = state::CarryDefender;  // 0x8B
            break;
        }
        if (w->anim_frame != (s32)w->anim_player[9])
            return;  // outside the window: nothing collected
        skip = (place_action_flags::Busy | place_action_flags::Aerial);
        if (kind == 9 || w->anim_player[6] == 2)
            need = place_action_flags::Down;
        else
            skip = (place_action_flags::Busy | place_action_flags::Aerial | place_action_flags::Down);
        pass = state::CarryDefender;  // 0x8B
        break;
    }
    case 15: case 16:
        skip = (place_action_flags::Busy | place_action_flags::Aerial);
        pass = state::CarryDefender;  // 0x8B
        break;
    case 17:
        skip = (place_action_flags::Busy | place_action_flags::Aerial | place_action_flags::OnApron | place_action_flags::OnFloor | place_action_flags::RaisedPlace | place_action_flags::Down);
        break;
    case 18:
        skip = (place_action_flags::Busy | place_action_flags::Aerial | place_action_flags::InRing | place_action_flags::OnFloor);
        break;
    case 19:
        skip = (place_action_flags::Busy | place_action_flags::Aerial | place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::RaisedPlace | place_action_flags::Down);
        break;
    case 2: case 4: case 6: case 7: case 11: case 14:
        skip = (place_action_flags::Busy | place_action_flags::Aerial);
        need = place_action_flags::Down;
        break;
    case 20:
        skip = 0x100005;
        need = 0x40000;
        break;
    case 24:
        skip = (place_action_flags::Busy | place_action_flags::Aerial | place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::Down);
        break;
    default:
        skip = 0;  // not reached (VP_UNDECOMPILED above)
        break;
    }
    s32 *next = out;
    for (s32 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *target = &g_wrestlers[i];
        if (target->roster_id == -1)
            continue;
        u32 bits = (u32)target->hold_flags << 16 | target->place_action_flags;
        if (target->state != pass) {
            if (bits & skip)
                continue;
            if (!(bits & (u32)need))  // need -1: any bit at all (a target with none is still left out)
                continue;
        }
        if (kind == 0 && i == w->partner)
            continue;
        *next++ = i;
    }
    if (out[0] == -1)
        return;
    for (s32 *entry = out; *entry != -1; entry++) {
        s32 slot = *entry;
        if (slot == w->opponent) {
            if (entry != out) {
                s32 first = out[0];
                out[0] = slot;
                *entry = first;
            }
            return;
        }
    }
}

// N64 0x80135E90: keeps a wrestler in an attacking state inside the ring bounds.
// - With place_action_flags 0x20: states 0x08 and 0x26-0x27 at scale 2 on joints 14 (bits 1-3), every other
//   state at scale 2 on joints 0xFFFFE (point_120 and joints 2-19).
// - Otherwise by state:
//   - 0x08, 0x22, 0x26, 0x27, 0x2B, 0x2C at scale 2 on joints 14;
//   - 0x1A the same once the animation frame passes anim_player[9];
//   - 0x07, 0x23-0x25, 0x28-0x2A, 0x6A, 0x6B as the first set until the frame passes
//     anim_player[9], then at scale 4 on joints 0xFFFFE;
//   - any other state nothing.
void strike_keep_in_bounds(Wrestler *w) {
    if (w->place_action_flags & place_action_flags::OnFloor) {
        s16 current = w->state;
        if (current == state::RunningWeaponStrike ||
            (current >= state::RunningWeaponStrike && current < state::WeaponGroundAttack &&
             current >= state::WeaponSwingLight)) {
            keep_in_bounds_self(w, 2.0f, 0, 14);
            return;
        }
        keep_in_bounds_self(w, 2.0f, 0, 0x000FFFFE);
        return;
    }
    s16 offset = (s16)(w->state - state::RunningShoulderBlock);
    if ((u32)(s32)offset >= 101)
        return;
    switch (offset) {
    case state::CornerReboundStrike - 7:  // 0x1A
        if ((s32)w->anim_player[9] < w->anim_frame)
            break;  // to the scale-2 bounds
        return;
    case state::RunningShoulderBlock - 7:  // 0x07
    case state::StrongStrike - 7: case state::StrikeAtRunner - 7: case state::GetUpAttack - 7:
    case state::WeaponGroundAttack - 7: case state::BreakUpPinOrHold - 7: case state::RunningBreakUpPinOrHold - 7:
    case state::BareHandedGroundAttack - 7: case state::RunningGroundAttack - 7:  // 0x6A, 0x6B
        if ((s32)w->anim_player[9] < w->anim_frame) {
            keep_in_bounds_self(w, 4.0f, 0, 0x000FFFFE);
            return;
        }
        break;
    case state::RunningWeaponStrike - 7:  // 0x08
    case state::Strike - 7:  // 0x22
    case state::WeaponSwingLight - 7: case state::WeaponSwingHard - 7:  // 0x26, 0x27
    case state::StrikeAtOpponentSlumpedInCorner - 7: case state::StrikeAtOpponentHeldUpsideDown - 7:  // 0x2B, 0x2C
        break;
    default:
        return;
    }
    keep_in_bounds_self(w, 2.0f, 0, 14);
}

// N64 0x8014F6C8: buttons 0x02 with both wrestlers' place_action_flags sharing a bit of 0x68: drops self's
// weapon and starts a paired move on the opponent (wrestler_pair_set_state_move), in this order of tests:
// - the opponent's place_action_flags 0x200 without 0x01 and within 100 of its lying body
//   (body_in_reach) -> 57 / 58 (0x39 / 0x3A, No Mercy's flip-over pair);
// - the opponent in 53 (0x35, dazed) under 85 away -> 153 / 154 (0x99 / 0x9A, the spin of a dazed
//   opponent);
// - the opponent's frame_flags 0x01 without 0x02 under 120 away -> 63 / 64 (0x3F / 0x40).
// Returns 1 when a pair started.
// No Mercy: input_c_left_held (0x8013EE00). Only its anyone part: no guest referee, no weapon use, no
// taunt when none applies.
s32 input_c_left_held(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::CLeft))
        return 0;
    if (((ctx->self->place_action_flags & ctx->rec_a->place_action_flags) & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) == 0)
        return 0;
    Wrestler *o = ctx->rec_a;
    // the asm reads +0x5C as one 32-bit word (place_action_flags, update_flags): place_action_flags 0x200 set, 0x01
    // clear
    if ((((u32)o->place_action_flags << 16 | o->update_flags) & 0x02010000) == 0x02000000 &&
        body_in_reach(ctx->self, ctx->rec_a, 100.0f, nullptr, 0)) {
        weapon_release(ctx->self);  // drops the weapon
        wrestler_pair_set_state_move(ctx->self, state::FlipDownedOpponentAttacker, ctx->rec_a,
                                     state::FlipDownedOpponentDefender);  // 0x39 / 0x3A
        return 1;
    }
    if (ctx->rec_a->state == state::Dazed && (f64)ctx->opp_distance < 85.0) {  // 0x35
        weapon_release(ctx->self);
        wrestler_pair_set_state_move(ctx->self, state::SpinDazedOpponentAttacker, ctx->rec_a,
                                     state::SpinDazedOpponentDefender);  // 0x99 / 0x9A
        return 1;
    }
    u8 opp_frame_flags = ctx->rec_a->frame_flags;
    if (!(opp_frame_flags & frame_flags::CornerSlumped))
        return 0;
    if (opp_frame_flags & frame_flags::CornerSlumpRising)
        return 0;
    if (!((f64)ctx->opp_distance < 120.0))
        return 0;
    weapon_release(ctx->self);
    wrestler_pair_set_state_move(ctx->self, state::CornerTurnRoundAttacker, ctx->rec_a,
                                 state::CornerTurnRoundDefender);  // 0x3F / 0x40
    return 1;
}
}  // namespace vpw2
