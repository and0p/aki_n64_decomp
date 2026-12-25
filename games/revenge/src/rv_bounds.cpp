// rv_bounds.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_bounds.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800B6114: one running step that stops at the corner ahead.
// No Mercy: sphere_touches_wall (0x8012D404). Not the same function (pairing wrong): that one is a sphere-against-wall
// test.
// - Returns 0 when run_step (no buttons, running) says so.
// - Otherwise, within 75.27 of the corner point for the wrestler's direction (table 0x800E3C50, f32 x / z pairs
//   by w->dir): pushes the wrestler back along the corner-to-wrestler angle by the shortfall and returns 1.
// - Else returns 0.
u8 run_step_keep_off_corner(Wrestler *w, Wrestler *o) {
    if ((u8)run_step(w, o, 0, 1) != 0)
        return 0;
    Vec3 corner;  // sp+16; y is not set (vec_xz_dist_angle reads x and z only)
    corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)w->dir);
    corner.y = 0.0f;
    corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)w->dir);
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // sp+32: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&corner, &w->point_120, &toward);
    f64 distance = (f64)toward.distance;
    if (!(distance <= 75.26911943162372))  // 0x800E5508
        return 0;
    Vec3 step;  // sp+48; vec_from_angle sets x and z, wrestler_translate reads only those
    step.y = 0.0f;
    vec_from_angle(toward.angle, (f32)(75.26911943162372 - distance), &step);
    wrestler_translate(w, &step);
    return 1;
}

// N64 0x800D2758: pushes w out of every wrestler it overlaps (up to four from wrestler_dist_list, nearest first).
// No Mercy: wrestler_push_apart (0x8012C474). What differs:
// - No `other` record to move with it; the list has four entries.
// - The reach is 66 (or, for a slot with flags_lo 0x400000, body_radius_toward + 50).
// - Each push is applied at once (no total, no 15 / 7.5 cap); no cage-wall branch and no contact slots >= 100.
// Mode 2 is the same (straight away from a legal man, flags_lo 0x200 here).
// The pushes are limited to the mask's directions (0x300 x, 0xC00 z; 0 means 0xF00) and divided by `scale`;
// returns the nearest overlapped slot or -1. Mode 0 only measures; 2 is for the illegal man's walk out (state 0x7E).
// - The list: wrestler_dist_list from w's point_120, with w's own flags_lo & 0x1C0 as the flag filter (when nonzero,
//   only slots sharing one of those bits); `exclude` is skipped here.
// - The push angle: w's facing when within 512 of the slot's angle, else the slot's angle; in mode 2, the slot's angle
//   for a slot with flags_lo 0x200, else the slot's angle - 512.
s8 wrestler_push_apart(Wrestler *w, f32 scale, s32 mask, s8 exclude, s16 mode) {
    if ((mask & 0xFFFF) == 0)
        mask = 0xF00;
    struct {
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    } list[4];  // sp+40: wrestler_dist_list's entries, 12 bytes each
    s8 nearest = -1;  // s5
    u32 mask_x = (u32)mask & 0x300;  // sp+92
    // The 64-bit filter on the stack (sp+16 / sp+20) is w's own flag words ANDed with (0, 0x1C0). a3 is left as the
    // caller's (exclude) and is not read by wrestler_dist_list (the u64 is aligned past it).
    u64 place_filter = (u64)(w->flags_hi & 0) << 32 | (u64)(w->flags_lo & flags_lo::AnyPlace);
    wrestler_dist_list(w, &w->point_120, list, place_filter);
    for (s16 i = 0; i < 4; i++) {
        s8 slot = list[i].slot;
        if (slot == -1)
            continue;
        if (slot == exclude)
            continue;
        // The original does not check the slot.
        if ((u32)slot >= 4) RV_UNDECOMPILED("wrestler_push_apart: list slot out of range");
        Wrestler *o = &g_wrestlers[slot];
        f32 overlap = -1.0f;
        if (o->flags_lo & flags_lo::Down) {  // (flags_hi & 0) || (flags_lo & 0x400000)
            f64 reach = (f64)body_radius_toward(&o->pos, &w->point_120, o->facing) + 50.0;  // 0x800E6B28
            f64 distance = (f64)list[i].distance;
            if (distance <= reach)
                overlap = (f32)(reach - distance);
        } else {
            f64 distance = (f64)list[i].distance;
            if (distance <= 66.0)  // 0x800E6B20
                overlap = (f32)(66.0 - distance);
        }
        if ((f64)overlap == -1.0)  // 0x800E6B30
            continue;
        if (mode != 0) {
            s32 push_angle;
            if (abs_i(angle_diff(w->facing, list[i].angle)) < 512)
                push_angle = w->facing;
            else
                push_angle = list[i].angle;
            if (mode == 2) {
                Wrestler *other = &g_wrestlers[list[i].slot];
                if (other->flags_lo & flags_lo::Legal)  // (flags_hi & 0) || (flags_lo & 0x200)
                    push_angle = list[i].angle;
                else
                    push_angle = angle_add(list[i].angle, -512);
            }
            Vec3 push;  // sp+24; vec_from_angle sets x and z, wrestler_translate reads only those
            push.y = 0.0f;
            vec_from_angle(angle_add(push_angle, 2048), overlap, &push);
            if (mask_x != 0)
                push.x = push.x / scale;
            else
                push.x = 0.0f;
            if (mask & 0xC00)
                push.z = push.z / scale;
            else
                push.z = 0.0f;
            wrestler_translate(w, &push);
        }
        if (nearest == -1)
            nearest = list[i].slot;
    }
    return nearest;
}

// N64 0x800D2B64: keep_in_bounds for w alone: keep_in_bounds(w, none, none, scale, none, 0, 0, mask & 0xFFFF,
// joints, apply 1); returns its result.
// No Mercy: keep_in_bounds_self (0x8012C928). No difference found.
u32 keep_in_bounds_self(Wrestler *w, f32 scale, s32 mask, s32 joints) {
    return keep_in_bounds(w, nullptr, nullptr, scale, nullptr, 0, 0, (u16)mask, (u32)joints, 1);
}

// N64 0x800D2CAC: pushes the wrestler (and what moves with it) back inside the box of the area it is
// in. Returns the direction bits of the sides it was pushed off (0x100 / 0x200 x, 0x400 / 0x800 z) in the
// low half; on the floor the ring's side goes there and the barrier's sides to the high half (bits << 16).
// No Mercy: keep_in_bounds (0x8012CB8C). A different algorithm: no wall sets, sphere_touches_wall or wall
// normals, and no zone_info writes. The area is an axis-aligned box from the 16-byte table 0x800E3D30
// (per zone: max z, max x, min z, min x), shrunk by the wrestler's half-size; the result is 32 bits.
// - On the apron (flags_lo 0x80, not 0x40): the position, no half-size; with flags_hi 0x08000000 (the
//   apron line) point_120 on the axis along the side (ring_zone 1 / 3: x from pos, 0 / 2: z from pos).
// - Otherwise: the xz box of point_120 (+-30 with joints bit 1) and the joints asked for (bits 2-19).
// - The zone: 0 in the ring (flags_lo 0x40), 7 + ring_zone_of on the apron, 3 + ring_zone_of on the
//   floor; floor zone 3 becomes 11 (z past 528 and within 512 of the direction from the point at
//   0x800E3E10) or 12 (|x| under 174).
// - The push off each side; on floor zones 3-6, the ring's side (mask at 0x800E3D14 + 4 x zone) lets the
//   wrestler through to the next zone (checked twice); zone 11 and 12 move the bits to the high half.
// - apply: the push (divided by scale, only on the sides in mask, default 0xF00) to w, to other /
//   other2 (unless until's byte 0x11 is set and under the frame), and to the N64 points three_points_at
//   (three, 16 bytes apart) and point_at (x and z only).
u32 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, u32 three_points_at,
                   u32 point_at, u16 mask, u32 joints, s32 apply) {
    // sp+0x50: x, y, z, w. The box path sets only x and z; y / w are not set there (zeroed here).
    Vec4 center = {0.0f, 0.0f, 0.0f, 0.0f};
    f32 half_x;  // sp+0x60
    f32 half_z;  // sp+0x68
    if (!(w->flags_lo & flags_lo::InRing) && (w->flags_lo & flags_lo::OnApron)) {
        // On the apron: the position (16 bytes copied from +0x4C: pos and the facing word).
        half_x = 0.0f;
        half_z = 0.0f;
        center.x = w->pos.x;
        center.y = w->pos.y;
        center.z = w->pos.z;
        std::memcpy(&center.w, &w->facing, 4);
        if (w->flags_hi & flags_hi::ApronLine) {  // along the apron line (No Mercy's pose_flags ApronLine)
            center.x = w->point_120.x;
            center.z = w->point_120.z;
            switch (w->ring_zone) {
            case ring_side::Right:
            case ring_side::Left:
                center.x = w->pos.x;
                break;
            case ring_side::Far:
            case ring_side::Near:
                center.z = w->pos.z;
                break;
            default:
                break;
            }
        }
    } else {
        // The xz box round point_120 and the joints asked for.
        f32 min_x = w->point_120.x;  // sp+0x20
        f32 max_x = w->point_120.x;  // sp+0x30
        f32 min_z = w->point_120.z;  // sp+0x28
        f32 max_z = w->point_120.z;  // sp+0x38
        if (joints & 2) {
            min_x = (f32)((f64)min_x + -30.0);
            max_x = (f32)((f64)max_x + 30.0);
            min_z = (f32)((f64)min_z + -30.0);
            max_z = (f32)((f64)max_z + 30.0);
        }
        u32 joint_bit = 4;
        for (s16 k = 2; k < 20; k++, joint_bit <<= 1) {
            if (!(joints & joint_bit))
                continue;
            // The 16-byte joint entries from +0x4C (entry k + 1: +0x5C + 16k).
            const Vec3 &joint = wf<Vec3>(w, 0x5C + 16 * k);
            if (joint.x < min_x)
                min_x = joint.x;
            if (max_x < joint.x)
                max_x = joint.x;
            if (joint.z < min_z)
                min_z = joint.z;
            if (max_z < joint.z)
                max_z = joint.z;
        }
        half_x = (f32)((f64)(max_x - min_x) * 0.5);
        half_z = (f32)((f64)(max_z - min_z) * 0.5);
        center.x = min_x + half_x;
        center.z = min_z + half_z;
    }

    // The zone: 0 in the ring, 7-10 on the apron, 3-6 on the floor.
    s16 zone;
    if (w->flags_lo & flags_lo::InRing)
        zone = 0;
    else if (w->flags_lo & flags_lo::OnApron)
        zone = (s16)(ring_zone_of(&w->point_120) + 7);
    else
        zone = (s16)(ring_zone_of(&w->point_120) + 3);
    if (zone == 3) {
        if (528.0 < (f64)center.z) {
            // The f32 point at 0x800E3E10 (x, y, z).
            Vec3 from = {mem_f32(0x800E3E10), mem_f32(0x800E3E14), mem_f32(0x800E3E18)};
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } toward;  // vec_xz_dist_angle's out record (sp+0x70; the angle at +0x0C)
            vec_xz_dist_angle(&from, (Vec3 *)&center, &toward);
            if (abs_i(toward.angle) < 512)
                zone = 11;
        } else if (-174.0 < (f64)center.x && (f64)center.x < 174.0) {
            zone = 12;
        }
    }

    // The zone's box (f32 max z, max x, min z, min x), shrunk by the half-size.
    u32 box_at = 0x800E3D30 + 16 * zone;
    f32 limit_max_z = mem_f32(box_at) - half_z;       // sp+0x10
    f32 limit_max_x = mem_f32(box_at + 4) - half_x;   // sp+0x14
    f32 limit_min_z = mem_f32(box_at + 8) + half_z;   // sp+0x18
    f32 limit_min_x = mem_f32(box_at + 12) + half_x;  // sp+0x1C

    u32 dirs = 0;                      // s0
    Vec3 push = {0.0f, 0.0f, 0.0f};    // sp+0x40; y is never set by the original (not read)
    for (s16 pass = 0; pass < 2; pass++) {
        dirs = 0;
        push.x = 0.0f;
        push.z = 0.0f;
        if (center.x < limit_min_x) {
            push.x = limit_min_x - center.x;
            dirs = 0x200;
        }
        if (limit_max_x < center.x) {
            push.x = limit_max_x - center.x;
            dirs |= 0x100;
        }
        if (limit_max_z < center.z) {
            push.z = limit_max_z - center.z;
            dirs |= 0x800;
        }
        if (center.z < limit_min_z) {
            push.z = limit_min_z - center.z;
            dirs |= 0x400;
        }
        if ((u16)(zone - 3) < 4) {
            // Floor zones 3-6: the ring's side of this zone (u32 at 0x800E3D14 + 4 x zone).
            u32 open_sides = mem_u32(0x800E3D14 + 4 * zone);
            if (!(dirs & open_sides)) {
                dirs <<= 16;
                break;
            }
            dirs = (dirs & ~open_sides) << 16;
            s16 new_zone = (s16)(ring_zone_of((Vec3 *)&center) + 3);
            if (new_zone == zone) {
                // ? Still in the same zone: the open mask itself goes into the low half.
                dirs |= open_sides;
                break;
            }
            zone = new_zone;  // again with the new zone's open mask (the box is not recomputed)
            continue;
        }
        if (zone == 11) {
            if (dirs)
                dirs = (dirs | 0x2000) << 16;
        } else if (zone == 12) {
            if (dirs & 0x400)
                dirs = ((dirs & 0xFFFFFBFF) << 16) | 0x400;
            else
                dirs <<= 16;
        }
        break;
    }

    if ((u16)apply == 0)  // read as the low half (lhu)
        return dirs;
    if (mask == 0)
        mask = 0xF00;
    u32 mask_both_halves = (u32)mask << 16 | mask;
    if ((dirs & mask_both_halves) & 0x03000300)
        push.x = push.x / scale;
    else
        push.x = 0.0f;
    if ((dirs & mask_both_halves) & 0x0C000C00)
        push.z = push.z / scale;
    else
        push.z = 0.0f;
    wrestler_translate(w, &push);
    if (!(until && until[0x11] != 0 && (s32)until[0x11] < w->anim_frame)) {
        if (other)
            wrestler_translate(other, &push);
        if (other2)
            wrestler_translate(other2, &push);
    }
    if (three_points_at) {
        mem_wf32(three_points_at + 0, mem_f32(three_points_at + 0) + push.x);
        mem_wf32(three_points_at + 8, mem_f32(three_points_at + 8) + push.z);
        mem_wf32(three_points_at + 16, mem_f32(three_points_at + 16) + push.x);
        mem_wf32(three_points_at + 24, mem_f32(three_points_at + 24) + push.z);
        mem_wf32(three_points_at + 32, mem_f32(three_points_at + 32) + push.x);
        mem_wf32(three_points_at + 40, mem_f32(three_points_at + 40) + push.z);
    }
    if (point_at) {
        mem_wf32(point_at + 0, mem_f32(point_at + 0) + push.x);
        mem_wf32(point_at + 8, mem_f32(point_at + 8) + push.z);
    }
    return dirs;
}

// N64 0x800D25D0: the plain per-frame slide (push apart from the others): wrestler_push_apart(w, amount, 0, -1, 1),
// its s8 result returned.
// No Mercy: wrestler_slide (0x8012C00C). No `other` argument (Revenge's wrestler_push_apart has none). No other
// difference found.
s8 wrestler_slide(Wrestler *w, f32 amount) {
    return wrestler_push_apart(w, amount, 0, -1, 1);
}

// N64 0x800D3EEC: the distance from a lying body at `pos` (turned by `facing`) to its edge toward `point`: the body is
// an ellipse of radii 30 (across it) and 76 (along its length; 5776 = 76 squared, 900 = 30 squared, in the constants).
// No Mercy: body_radius_toward (0x8012E434). Takes the position, the point and the facing instead of a Body record; the
// radii are fixed (no zero-radius fix-up, no early returns when the local x or z is 0); the turn is cos / sin of the
// negated, wrapped facing (no point_at_offset); the sums are in f64 where the asm has them.
f32 body_radius_toward(const Vec3 *pos, const Vec3 *point, s32 facing) {
    Vec3 diff;  // sp+32
    diff.x = point->x - pos->x;
    diff.z = point->z - pos->z;
    diff.y = point->y - pos->y;  // computed, not read
    s32 angle = -facing;
    s32 magnitude = facing;
    if (!(angle < 0))
        magnitude = angle;  // |facing|
    if (!(magnitude < 2049)) {
        if (angle >= 0)
            angle -= 4096;
        else
            angle += 4096;
    }
    f32 radians = (f32)((f64)angle * 0.0015339807878856412);  // 0x800E6BD8: pi / 2048
    f32 cos_turn = cosf_n64(radians);
    f32 sin_turn = sinf_n64(radians);
    f32 local_x = 0.0f + (diff.x * cos_turn + diff.z * sin_turn);  // sp+16 (stored, not read again)
    f32 local_z = 0.0f + (diff.z * cos_turn - diff.x * sin_turn);  // sp+24
    f32 slope = local_z / local_x;
    slope = slope * slope;
    f32 x_squared = (f32)(5776.0 / ((f64)slope + 6.417777777777777));  // 0x800E6BE8 / 0x800E6BE0
    f32 z_squared = (f32)((1.0 - (f64)x_squared * 0.0011111111111111111) * 5776.0);  // 0x800E6BF8, 0x800E6BF0
    return sqrtf_n64(x_squared + z_squared);
}

// N64 0x800D6360: moves the wrestler and its joints by `step` on x and z (y is not touched).
// No Mercy: wrestler_translate (0x80131BD0). Only x and z move (No Mercy adds the whole vector); the
// joints are two arrays of 16-byte entries in the record (+0x5C and +0x1CC, entries 1-19), both moved.
void wrestler_translate(Wrestler *w, Vec3 *step) {
    w->pos.x = w->pos.x + step->x;
    w->pos.z = w->pos.z + step->z;
    for (s16 k = 1; k < 20; k++) {
        u32 offset = (u32)(s32)k << 4;
        wf<f32>(w, 0x5C + offset) = wf<f32>(w, 0x5C + offset) + step->x;    // joint k x (k = 1: point_120)
        wf<f32>(w, 0x64 + offset) = wf<f32>(w, 0x64 + offset) + step->z;    // joint k z
        wf<f32>(w, 0x1CC + offset) = wf<f32>(w, 0x1CC + offset) + step->x;  // second joint set x
        wf<f32>(w, 0x1D4 + offset) = wf<f32>(w, 0x1D4 + offset) + step->z;  // second joint set z
    }
}

// N64 0x800D2638: wrestler_push_apart(w, scale, mask, -1, 1): pushes w out of the wrestlers it overlaps with
// the given direction mask and divisor, mode 1; returns the nearest overlapped slot or -1.
// No Mercy: wrestler_move_step_b (0x8012C070).
s8 wrestler_move_step_b(Wrestler *w, u16 mask, f32 scale) {
    return (s8)wrestler_push_apart(w, scale, (s32)mask, -1, 1);
}
}  // namespace revenge
