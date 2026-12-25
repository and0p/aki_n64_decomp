// vp_bounds.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_bounds.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x8013E460: wrestler_push_apart with a direction mask (the pushes it may make), exclude -1, mode 1; returns its
// result.
// No Mercy: wrestler_move_step_b (0x8012C070). No difference found (this game's wrestler_push_apart has no `other`
// argument, so none is passed).
s32 wrestler_move_step_b(Wrestler *w, u16 mask, f32 scale) { return wrestler_push_apart(w, scale, mask, -1, 1); }

// N64 0x8013FEF0: the radius of an elliptical body toward `point` (the body is rx by rz, turned by
// its angle; a zero radius becomes 0.1, in the body itself). The body record here is rx +0, ry +4,
// rz +8, angle +0xC (s32), centre +0x10.
// No Mercy: body_radius_toward (0x8012E434).
// - The record's layout differs (No Mercy: centre +0xC, angle +0x18).
// - The point - centre difference, the short-way angle (0 - angle) and the turn of the offset are
//   inlined (No Mercy calls vec_sub, angle_diff and point_at_offset); same arithmetic.
f32 body_radius_toward(Body *body, const Vec3 *point) {
    if ((f64)body->rx == 0.0)
        body->rx = 0.1f;
    if ((f64)body->rz == 0.0)
        body->rz = 0.1f;
    Vec3 offset;
    offset.x = point->x - body->center.x;
    offset.z = point->z - body->center.z;
    offset.y = point->y - body->center.y;
    f32 rx2 = body->rx * body->rx;
    f32 rz2 = body->rz * body->rz;
    // 0 - angle, the short way round.
    s32 turn = -body->angle;
    s32 magnitude = turn < 0 ? body->angle : turn;
    if (!(magnitude < 2049))
        turn = turn >= 0 ? turn - 4096 : turn + 4096;
    // The offset turned by that angle about the origin (point_at_offset with no base, inlined).
    f32 base_x = 0.0f, base_z = 0.0f;
    f32 radians = (f32)((f64)turn * 0.0015339807878856412);
    f32 cosine = cosf_n64(radians);
    f32 sine = sinf_n64(radians);
    Vec3 turned;
    turned.x = base_x + (offset.x * cosine + offset.z * sine);
    turned.z = base_z + (offset.z * cosine - offset.x * sine);
    if ((f64)turned.x == 0.0)
        return body->rz;
    if ((f64)turned.z == 0.0)
        return body->rx;
    f32 slope = turned.z / turned.x;
    f32 x_sq = rz2 / rx2;
    x_sq = x_sq + slope * slope;
    x_sq = rz2 / x_sq;
    f32 x_frac = x_sq / rx2;
    f32 z_sq = (f32)((1.0 - (f64)x_frac) * (f64)rz2);
    return sqrtf_n64(x_sq + z_sq);
}

// N64 0x8013E40C: the plain per-frame push out of the other wrestlers: wrestler_push_apart with no
// direction mask (all four), nobody excluded, mode 1; returns its result.
// No Mercy: wrestler_slide (0x8012C00C). No difference found (this game's wrestler_push_apart has no
// `other` argument, so none is passed).
s32 wrestler_slide(Wrestler *w, f32 scale) { return wrestler_push_apart(w, scale, 0, -1, 1); }

// One entry of the contact list wrestler_contact_list fills (a stack record, no address of its own): up to
// three other wrestlers, nearest first; unused entries have slot -1. The wrestler's own body is
// written into entry 3's body (entry 3's slot stays -1: at most three others qualify).
struct MoveContact {
    s32 slot;   // +0x00: the other wrestler's slot, -1 unused
    s32 angle;  // +0x04: the angle from the wrestler to the other one (line_xz)
    f32 dist;   // +0x08: the distance between them (line_xz)
    Body body;  // +0x0C: the other one's body (centre +0x1C; its w1c at +0x28 is the word after point_120)
};
static_assert(sizeof(MoveContact) == 44, "MoveContact size");

// N64 0x8013E7AC: pushes the wrestler out of every other wrestler it overlaps, one push per
// overlap, each applied at once.
// No Mercy: wrestler_push_apart (0x8012C474).
// - No `other` argument (nobody moves with the wrestler).
// - Four contact entries, not eleven.
// - Each push is applied by wrestler_translate_xyz as soon as it is found (No Mercy sums them and caps
//   the sum at 7.5 over 15).
// - No cage wall (location 0x400) branch.
// - The +20 tests are place_action_flags 0x200 or (pose_flags 0x2000, not 0x4000, lying).
// - Mode 2 tests role_flags 0x08 without a slot < 4 check.
// - No contact-slot (>= 100) record.
// - The overlap is the two lying-body radii summed (20 more against someone with place_action_flags 0x200, or
//   pose_flags 0x2000 without 0x4000 and lying) less the distance.
// - Mode 0 only measures; mode 2 pushes off to the side (an eighth turn, or straight back from someone
//   with role_flags 0x08).
// - Returns the slot of the nearest one it overlapped, or -1.
s32 wrestler_push_apart(Wrestler *w, f32 scale, u16 mask, s32 exclude, s32 mode) {
    if ((mask & 0xFFFF) == 0)
        mask = 0xF00;
    MoveContact contacts[4];
    wrestler_contact_list(w, contacts);
    s32 nearest = -1;
    u32 mask_x = mask & 0x300;
    u32 mask_z = mask & 0xC00;
    for (s32 i = 0; i < 4; i++) {
        if (contacts[i].slot == -1)
            continue;
        if (contacts[i].slot == exclude)
            continue;
        // Own body (entry 3's) toward the other's centre, plus the other's body toward the own centre.
        f32 reach = body_radius_toward(&contacts[3].body, &contacts[i].body.center);
        reach = reach + body_radius_toward(&contacts[i].body, &contacts[3].body.center);
        // The original does not check the slot (wrestler_contact_list only stores 0-3).
        if ((u32)contacts[i].slot >= 4)
            VP_UNDECOMPILED("contact slot outside g_wrestlers");
        Wrestler *o = &g_wrestlers[contacts[i].slot];
        f32 overlap = -1.0f;
        if ((o->place_action_flags & place_action_flags::Down) || ((o->pose_flags & pose_flags::InMove) && !(o->pose_flags & pose_flags::Sliding) && pose_lying(o)))
            reach = (f32)((f64)reach + 20.0);
        if (contacts[i].dist <= reach)
            overlap = reach - contacts[i].dist;
        if ((f64)overlap == -1.0)
            continue;
        if (mode != 0) {
            // Back along the own facing when it is within 512 of the line to the other, else along the line.
            s32 toward = abs_i(angle_diff(w->facing, contacts[i].angle)) < 512 ? w->facing : contacts[i].angle;
            if (mode == 2) {
                if (o->role_flags & role_flags::Legal)
                    toward = contacts[i].angle;
                else
                    toward = angle_add(contacts[i].angle, -512);
            }
            Vec3 push;
            vec_from_angle(angle_add(toward, 2048), overlap, &push);
            if (mask_x)
                push.x = push.x / scale;
            else
                push.x = 0.0f;
            if (mask_z)
                push.z = push.z / scale;
            else
                push.z = 0.0f;
            push.y = 0.0f;
            wrestler_translate_xyz(w, &push);
        }
        if (nearest == -1)
            nearest = contacts[i].slot;
    }
    return nearest;
}

// N64 0x8013EAF8: keep_in_bounds for the wrestler alone (nothing moved with it), applied.
// No Mercy: keep_in_bounds_self (0x8012C928). No difference found (the result is the full 32-bit
// word here, see keep_in_bounds).
u32 keep_in_bounds_self(Wrestler *w, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, nullptr, nullptr, scale, nullptr, nullptr, nullptr, mask, joints, 1);
}

// N64 0x8013EDB4: keeps the wrestler inside an axis-aligned box picked by where it is, and pushes it
// (and what moves with it) back in.
// No Mercy: keep_in_bounds (0x8012CB8C). A different collision model:
// - No Mercy tests the centre and a radius against the location's lists of wall quads (the two touched
//   walls with the least overlap, wall direction bits, zone_info / zone_info2 written, g_match_flags 0x10 gate,
//   bounds override).
// - This game clamps the point to a box (a half-size instead of a radius, no y in the box, no +10 on y,
//   centre = lo + half, not (lo + hi) / 2) and has no gate, override or zone_info writes.
// - It returns 32 bits with the sides shifted up for most boxes, moves pts3 / pt in x and z only, and
//   pts3 is 16 bytes a point.
// - The point tested: with place_action_flags 0x10 and not 0x08, the position (with pose_flags 0x800 the point_120
//   along the ring side and the position across it, by ring_zone); otherwise the middle of the box round
//   point_120 and the joints `joints` names (bit 1: point_120 +-30; bit k, k 2-19: joint k), whose
//   half-size widens the limits.
// - The box is one of the table at 0x80154200 (16 bytes each: max z, max x, min z, min x): 0 with
//   place_action_flags 0x08, 7 + zone with 0x10, 3 + zone with 0x20, else 13; box 3 with 0x800B5D14 == 4 is 14
//   (x < 0) or 15.
// - Boxes 3-6 have open sides (mask table 0x801541E4): crossing one retries the box of the zone the
//   point is in (up to two tries); boxes 14 / 15 retry the same way across their min-z side.
// - Returns the sides crossed: 0x100 max x, 0x200 min x, 0x400 min z, 0x800 max z, in the low half for
//   boxes 0 and 7-10 and the high half for the others, with extra bits per box (see below).
// - apply 0 only measures; else the push on the sides in `mask` (0: all) is divided by `scale`.
u32 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, Vec3 *pts3, Vec3 *pt,
                   u16 mask, u32 joints, s32 apply) {
    Vec3 center;  // the point tested (sp+0x50, 16 bytes in the original)
    Vec3 half;    // the box half-size round it (sp+0x60)
    // ? The original reads +0x5C as one 32-bit word (place_action_flags and update_flags) and masks 0x180000.
    if ((((u32)w->place_action_flags << 16 | w->update_flags) & 0x180000) == 0x100000) {
        half.x = 0.0f;
        half.z = 0.0f;
        half.y = 0.0f;
        center = w->pos;
        if (w->pose_flags & pose_flags::ApronLine) {
            center.x = w->point_120.x;
            center.z = w->point_120.z;
            switch (w->ring_zone) {
            case ring_side::Far:
            case ring_side::Near:
                center.z = w->pos.z;
                break;
            case ring_side::Right:
            case ring_side::Left:
                center.x = w->pos.x;
                break;
            default:
                break;
            }
        }
    } else {
        // A box round point_120 and the joints asked for, in x and z.
        f32 lo_x = w->point_120.x;
        f32 hi_x = w->point_120.x;
        f32 lo_z = w->point_120.z;
        f32 hi_z = w->point_120.z;
        if (joints & 2) {
            lo_x = (f32)((f64)lo_x + -30.0);
            hi_x = (f32)((f64)hi_x + 30.0);
            lo_z = (f32)((f64)lo_z + -30.0);
            hi_z = (f32)((f64)hi_z + 30.0);
        }
        u32 bit = 4;
        for (s32 k = 2; k < 20; k++, bit <<= 1) {
            if (!(joints & bit))
                continue;
            // Joint k (point_120 is joint 1).
            const Vec3 *joint = (const Vec3 *)((u8 *)w + 0xB8 + 16 * k);
            if (joint->x < lo_x)
                lo_x = joint->x;
            if (hi_x < joint->x)
                hi_x = joint->x;
            if (joint->z < lo_z)
                lo_z = joint->z;
            if (hi_z < joint->z)
                hi_z = joint->z;
        }
        half.x = (f32)((f64)(hi_x - lo_x) * 0.5);
        half.z = (f32)((f64)(hi_z - lo_z) * 0.5);
        center.x = lo_x + half.x;
        center.z = lo_z + half.z;
        half.y = 0.0f;
        center.y = 0.0f;
    }

    // Which box.
    u16 location = w->place_action_flags;
    s32 box = 0;
    if (!(location & place_action_flags::InRing)) {
        if (location & place_action_flags::OnApron)
            box = ring_zone_of(&w->point_120) + 7;
        else if (location & place_action_flags::OnFloor)
            box = ring_zone_of(&w->point_120) + 3;
        else
            box = 13;
    }
    // ? 0x800B5D14: a byte global (4 here splits box 3 by the side of x = 0).
    if (box == 3 && mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar)
        box = ((f64)center.x < 0.0) ? 14 : 15;
    // The limits, narrowed by the half-size. They are not reloaded when a retry changes the box.
    u32 limits = 0x80154200 + 16 * (u32)box;
    f32 max_z = mem_f32(limits + 0x0) - half.z;
    f32 max_x = mem_f32(limits + 0x4) - half.x;
    f32 min_z = mem_f32(limits + 0x8) + half.z;
    f32 min_x = mem_f32(limits + 0xC) + half.x;

    u32 dirs;
    Vec3 push;
    s32 tries = 0;
    for (;;) {
        dirs = 0;
        push.x = 0.0f;
        push.z = 0.0f;
        push.y = 0.0f;
        if (center.x < min_x) {
            push.x = min_x - center.x;
            dirs = 0x200;
        }
        if (max_x < center.x) {
            push.x = max_x - center.x;
            dirs |= 0x100;
        }
        if (max_z < center.z) {
            push.z = max_z - center.z;
            dirs |= 0x800;
        }
        if (center.z < min_z) {
            push.z = min_z - center.z;
            dirs |= 0x400;
        }
        s32 next_box;
        if ((u32)(box - 3) < 4) {
            // Boxes 3-6: crossing an open side moves the test to the box of the zone the point is in.
            u32 open_sides = mem_u32(0x801541E4 + 4 * (u32)box);
            if (!(dirs & open_sides)) {
                dirs <<= 16;
                break;
            }
            dirs = (dirs & ~open_sides) << 16;
            next_box = ring_zone_of(&center) + 3;
            tries++;
            if (next_box == box) {
                dirs |= mem_u32(0x801541E4 + 4 * (u32)box);  // ? the open-side mask itself, in the low half
                break;
            }
        } else if (box == 11) {
            if (dirs != 0)
                dirs = (dirs | 0x2000) << 16;
            break;
        } else if (box == 12) {
            if (dirs & 0x400)
                dirs = (dirs & ~0x400u) << 16 | 0x400;
            else
                dirs <<= 16;
            break;
        } else if (box == 13) {
            dirs <<= 16;
            if (dirs & 0x04000000)
                dirs |= 0x401;
            if ((f64)center.z < 270.0 && (dirs & 0x03000000))
                dirs |= 0x40000;
            break;
        } else if ((u32)(box - 14) < 2) {
            if (box == 14 && (dirs & 0x100))
                dirs |= 0x08;
            if (box == 15 && (dirs & 0x200))
                dirs |= 0x02;
            if (!(dirs & 0x400)) {
                dirs <<= 16;
                break;
            }
            dirs = (dirs & ~0x400u) << 16;
            s32 zone = ring_zone_of(&center);
            next_box = zone + 3;
            if (zone == ring_side::Far) {
                dirs |= 0x400;
                break;
            }
            tries++;
        } else {
            // Boxes 0, 1, 2, 7-10 and above 15: the sides stay in the low half.
            break;
        }
        box = next_box;
        if (!(tries < 2))
            break;
    }

    if (apply == 0)
        return dirs;
    if ((mask & 0xFFFF) == 0)
        mask = 0xF00;
    u32 side_mask = (u32)mask << 16 | mask;
    if (dirs & side_mask & 0x03000300)
        push.x = push.x / scale;
    else
        push.x = 0.0f;
    if (dirs & side_mask & 0x0C000C00)
        push.z = push.z / scale;
    else
        push.z = 0.0f;
    push.y = push.y / scale;
    wrestler_translate_xyz(w, &push);
    // `until` (an animation player): past its byte 0x11 frame the others are not moved.
    if (!(until && (s32)until[0x11] < (s32)w->anim_frame)) {
        if (other)
            wrestler_translate_xyz(other, &push);
        if (other2)
            wrestler_translate_xyz(other2, &push);
    }
    if (pts3) {
        // 16 bytes a point here (approach_pts is Vec4[3]).
        Vec4 *points = (Vec4 *)pts3;
        points[0].x = points[0].x + push.x;
        points[0].z = points[0].z + push.z;
        points[1].x = points[1].x + push.x;
        points[1].z = points[1].z + push.z;
        points[2].x = points[2].x + push.x;
        points[2].z = points[2].z + push.z;
    }
    if (pt) {
        pt->x = pt->x + push.x;
        pt->z = pt->z + push.z;
    }
    return dirs;
}

// N64 0x80142BE0: moves the wrestler by `delta` in x and z only: pos, joints 1-19 (+0xC8, 16 bytes
// apart) and points 1-19 of the block at +0x248 (16 bytes apart; point 0 is left).
// No Mercy: wrestler_translate (0x80131BD0).
// - No Mercy adds the whole vector (y too) to pos and the joints and has no +0x248 block.
// - This game's full xyz form is wrestler_translate_xyz, which the move step and keep_in_bounds call
//   where No Mercy calls wrestler_translate.
void wrestler_translate(Wrestler *w, const Vec3 *delta) {
    w->pos.x = w->pos.x + delta->x;
    w->pos.z = w->pos.z + delta->z;
    for (s32 k = 1; k < 20; k++) {
        Vec3 *joint = (Vec3 *)((u8 *)w + 0xB8 + 16 * k);
        joint->x = joint->x + delta->x;
        joint->z = joint->z + delta->z;
        // +0x248: an N64 pointer to a 400-byte block of points per slot (set by match setup).
        u32 point = w->joint_pts2 + 16 * (u32)k;
        mem_wf32(point + 0x0, mem_f32(point + 0x0) + delta->x);
        point = w->joint_pts2 + 16 * (u32)k;
        mem_wf32(point + 0x8, mem_f32(point + 0x8) + delta->z);
    }
}

// N64 0x801400F8: the body of a lying wrestler for collision.
// - An ellipse with half-width 36 (rx) and as half-length a quarter of the longest pair of xz joint
//   segments (rz, at least 29.7), along the mean angle of that pair.
// - Centred rz along that angle from the midpoint of two joints (8 and 15, or 9 and 17 when one of
//   the later pairs wins).
// - Joints are the 16-byte points at +0xB8 + 16 * n (x at +0, z at +8).
// - The third argument is not read (the register is overwritten before any use).
void lying_body_axis(Wrestler *w, Body *out, s32 unused) {
    (void)unused;
    // ? joint n's x / z at +0xB8 + 16 * n / +0xC0 + 16 * n (joint 1 is point_120)
#define VP_JX(n) wf<f32>(w, 0xB8u + 16u * (u32)(n))
#define VP_JZ(n) wf<f32>(w, 0xC0u + 16u * (u32)(n))
    XzSeg segs[8];
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(15), VP_JZ(15), &segs[0]);
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(8), VP_JZ(8), &segs[1]);
    xz_seg(VP_JX(1), VP_JZ(1), VP_JX(15), VP_JZ(15), &segs[2]);
    xz_seg(VP_JX(1), VP_JZ(1), VP_JX(8), VP_JZ(8), &segs[3]);
    xz_seg(VP_JX(15), VP_JZ(15), VP_JX(17), VP_JZ(17), &segs[4]);
    xz_seg(VP_JX(8), VP_JZ(8), VP_JX(9), VP_JZ(9), &segs[5]);
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(17), VP_JZ(17), &segs[6]);
    xz_seg(VP_JX(5), VP_JZ(5), VP_JX(9), VP_JZ(9), &segs[7]);
    XzSeg seg_far, seg_near;  // the chosen pair (sp+0x90 / sp+0xA0)
    s32 j_far = 15;
    s32 j_near = 8;
    if (segs[2].dist + segs[3].dist < segs[0].dist + segs[1].dist) {
        seg_far = segs[0];
        seg_near = segs[1];
    } else {
        seg_far = segs[2];
        seg_near = segs[3];
    }
    if (seg_far.dist + seg_near.dist < segs[4].dist + segs[5].dist) {
        seg_far = segs[4];
        seg_near = segs[5];
        j_far = 17;
        j_near = 9;
    }
    if (seg_far.dist + seg_near.dist < segs[6].dist + segs[7].dist) {
        seg_far = segs[6];
        seg_near = segs[7];
        j_far = 17;
        j_near = 9;
    }
    s32 diff = xz_angle_wrap(seg_far.angle - seg_near.angle);
    out->angle = xz_angle_sext12(diff / 2 + seg_near.angle);
    out->rx = 36.0f;
    out->rz = (f32)((f64)(seg_far.dist + seg_near.dist) * 0.25);
    out->ry = 0.0f;  // stored as the integer word 0
    if ((f64)out->rz < 29.7)
        out->rz = 29.7f;
    f32 jn_x = VP_JX(j_near), jf_x = VP_JX(j_far);
    f32 mid_x = (f32)((f64)(jn_x - jf_x) * 0.5 + (f64)jf_x);
    f32 jn_z = VP_JZ(j_near), jf_z = VP_JZ(j_far);
    f32 mid_z = (f32)((f64)(jn_z - jf_z) * 0.5 + (f64)jf_z);
#undef VP_JX
#undef VP_JZ
    // The offset (0, 0, rz) turned by the angle (an inlined point-at-offset).
    f32 off_x = 0.0f;  // stored as the integer word 0 and read back as f32
    f32 off_z = out->rz;
    f32 radians = (f32)((f64)out->angle * 0.0015339807878856412);
    f32 cosine = cosf_n64(radians);
    f32 sine = sinf_n64(radians);
    out->center.x = mid_x + (off_x * cosine + off_z * sine);
    out->center.y = 0.0f;  // stored as the integer word 0
    out->center.z = mid_z + (off_z * cosine - off_x * sine);
}

// N64 0x80142C74: moves the wrestler by delta: the position, joints 1-19 (+0xB8 + 16 * n) and the 19
// matching points of the array the word at +0x248 points to (x, then z, then y, each).
void wrestler_translate_xyz(Wrestler *w, const Vec3 *delta) {
    w->pos.x = w->pos.x + delta->x;
    w->pos.z = w->pos.z + delta->z;
    w->pos.y = w->pos.y + delta->y;
    for (s32 i = 1; i < 20; i++) {
        u32 joint = 0xB8u + 16u * (u32)i;
        wf<f32>(w, joint) = wf<f32>(w, joint) + delta->x;
        wf<f32>(w, joint + 8) = wf<f32>(w, joint + 8) + delta->z;
        wf<f32>(w, joint + 4) = wf<f32>(w, joint + 4) + delta->y;
        // the pointer at +0x248 is read again for each of the three
        u32 point = w->joint_pts2 + 16u * (u32)i;
        mem_wf32(point, mem_f32(point) + delta->x);
        point = w->joint_pts2 + 16u * (u32)i;
        mem_wf32(point + 8, mem_f32(point + 8) + delta->z);
        point = w->joint_pts2 + 16u * (u32)i;
        mem_wf32(point + 4, mem_f32(point + 4) + delta->y);
    }
}

// N64 0x800F98C4: the contact list for the wrestler-against-wrestler push: up to four 44-byte
// entries {slot, angle, dist, Body} for the other live wrestlers w can touch, nearest first (unused:
// slot -1).
// - w's own body goes into entry 3's body.
// - A body is lying_body_axis's (lying) for a wrestler with place_action_flags 0x200 or pose_flags 0x2000, else a 33 x
//   33 ellipse turned by facing round point_120 (with the word at +0xD4).
// - Another wrestler counts when it is not w (by slot), lacks pose_flags 0x40, and the two share a place_action_flags
//   place: w's bits within its 0x78, either has 0x100, w 0x10 with it 0x40, or w 0x40 with it 0x10.
// - Angle and distance are line_xz from w's body centre to its body centre.
void wrestler_contact_list(Wrestler *w, void *out) {
    // One entry of the list (as vp_bounds.cpp's MoveContact; a stack record, no address of its own).
    struct Contact {
        s32 slot;   // +0x00: the other wrestler's slot, -1 unused
        s32 angle;  // +0x04: the angle from w's body centre (line_xz)
        f32 dist;   // +0x08: the distance from w's body centre (line_xz)
        Body body;  // +0x0C: the other wrestler's body
    };
    static_assert(sizeof(Contact) == 44, "Contact size");
    Contact *entries = (Contact *)out;
    for (s32 k = 3; k >= 0; k--)
        entries[k].slot = -1;
    // w's own body, into entry 3.
    if ((w->place_action_flags & place_action_flags::Down) || (w->pose_flags & pose_flags::InMove)) {
        lying_body_axis(w, &entries[3].body, 0);
    } else {
        entries[3].body.ry = 0.0f;
        entries[3].body.angle = w->facing;
        entries[3].body.rx = 33.0f;
        entries[3].body.rz = 33.0f;
        entries[3].body.center = w->point_120;
        entries[3].body.w1c = w->point_120_w;
    }
    s32 n = 0;
    Contact *next = entries;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // an empty slot
            continue;
        if (o->slot == w->slot)
            continue;
        u16 other_place = o->place_action_flags;
        u16 own_place = w->place_action_flags;
        bool share = (own_place & (other_place & place_action_flags::AnyPlace)) != 0 ||
                     ((own_place | other_place) & place_action_flags::BetweenPlaces) != 0 ||
                     ((own_place & place_action_flags::OnApron) && (other_place & place_action_flags::RaisedPlace)) ||
                     ((own_place & place_action_flags::RaisedPlace) && (other_place & place_action_flags::OnApron));
        if (!share)
            continue;
        if (o->pose_flags & pose_flags::Airborne)
            continue;
        if ((o->place_action_flags & place_action_flags::Down) || (o->pose_flags & pose_flags::InMove)) {
            lying_body_axis(o, &next->body, 0);
        } else {
            next->body.rx = 33.0f;
            next->body.rz = 33.0f;
            next->body.ry = 0.0f;
            next->body.angle = o->facing;
            next->body.center = o->point_120;
            next->body.w1c = o->point_120_w;
        }
        struct { f32 dx, dist, dz; s32 angle; } seg;
        line_xz(&entries[3].body.center, &next->body.center, &seg);
        next->slot = i;
        next->angle = seg.angle;
        next->dist = seg.dist;
        n++;
        next++;
    }
    // Selection sort, nearest first: swaps when a later entry is strictly nearer.
    for (s32 i = 0; i < n - 1; i++) {
        for (s32 j = i + 1; j < n; j++) {
            if (entries[j].dist < entries[i].dist) {
                Contact held = entries[i];
                entries[i] = entries[j];
                entries[j] = held;
            }
        }
    }
}
}  // namespace vpw2
