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
// No Mercy: lying_body_dist (0x8012E434).
// - The record's layout differs (No Mercy: centre +0xC, angle +0x18).
// - The point - centre difference, the short-way angle (0 - angle) and the turn of the offset are
//   inlined (No Mercy calls vec_sub, angle_diff and point_at_offset); same arithmetic.
f32 lying_body_dist(Body *body, const Vec3 *point) {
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
// - No turnbuckle (location 0x400) branch.
// - The +20 tests are flags5c 0x200 or (flags8a 0x2000, not 0x4000, lying).
// - Mode 2 tests flags_e9 0x08 without a slot < 4 check.
// - No contact-slot (>= 100) record.
// - The overlap is the two lying-body radii summed (20 more against someone with flags5c 0x200, or
//   flags8a 0x2000 without 0x4000 and lying) less the distance.
// - Mode 0 only measures; mode 2 pushes off to the side (a quarter turn, or straight back from someone
//   with flags_e9 0x08).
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
        f32 reach = lying_body_dist(&contacts[3].body, &contacts[i].body.center);
        reach = reach + lying_body_dist(&contacts[i].body, &contacts[3].body.center);
        // The original does not check the slot (wrestler_contact_list only stores 0-3).
        if ((u32)contacts[i].slot >= 4)
            VP_UNDECOMPILED("contact slot outside g_wrestlers");
        Wrestler *o = &g_wrestlers[contacts[i].slot];
        f32 overlap = -1.0f;
        if ((o->flags5c & flags5c::Down) || ((o->flags8a & flags8a::InMove) && !(o->flags8a & flags8a::Sliding) && pose_lying(o)))
            reach = (f32)((f64)reach + 20.0);
        if (contacts[i].dist <= reach)
            overlap = reach - contacts[i].dist;
        if ((f64)overlap == -1.0)
            continue;
        if (mode != 0) {
            // Back along the own facing when it is within 512 of the line to the other, else along the line.
            s32 toward = abs_i(angle_diff(w->facing, contacts[i].angle)) < 512 ? w->facing : contacts[i].angle;
            if (mode == 2) {
                if (o->flags_e9 & flags_e9::Legal)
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
// - No Mercy tests the centre and a radius against the location's lists of wall triangles (nearest two
//   walls, wall direction bits, zone_info / zone_info2 written, g_match_flags 0x10 gate, bounds override).
// - This game clamps the point to a box (a half-size instead of a radius, no y in the box, no +10 on y,
//   centre = lo + half, not (lo + hi) / 2) and has no gate, override or zone_info writes.
// - It returns 32 bits with the sides shifted up for most boxes, moves pts3 / pt in x and z only, and
//   pts3 is 16 bytes a point.
// - The point tested: with flags5c 0x10 and not 0x08, the position (with flags8a 0x800 the point_120
//   across the ring side and the position along it, by ring_zone); otherwise the middle of the box round
//   point_120 and the joints `joints` names (bit 1: point_120 +-30; bit k, k 2-19: joint k), whose
//   half-size widens the limits.
// - The box is one of the table at 0x80154200 (16 bytes each: max z, max x, min z, min x): 0 with
//   flags5c 0x08, 7 + zone with 0x10, 3 + zone with 0x20, else 13; box 3 with 0x800B5D14 == 4 is 14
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
    // ? The original reads +0x5C as one 32-bit word (flags5c and flags88) and masks 0x180000.
    if ((((u32)w->flags5c << 16 | w->flags88) & 0x180000) == 0x100000) {
        half.x = 0.0f;
        half.z = 0.0f;
        half.y = 0.0f;
        center = w->pos;
        if (w->flags8a & flags8a::ApronLine) {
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
    u16 location = w->flags5c;
    s32 box = 0;
    if (!(location & flags5c::InRing)) {
        if (location & flags5c::OnApron)
            box = ring_zone_of(&w->point_120) + 7;
        else if (location & flags5c::OnFloor)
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

}  // namespace vpw2
