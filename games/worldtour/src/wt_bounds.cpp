// wt_bounds.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_bounds.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A0100: the radius of a lying body at `pos` (turned by `facing`) toward `point`, centre to edge: the body is
// an ellipse of radii 30 (across it) and 76 (along its length; 5776 = 76 squared, 900 = 30 squared, in the constants).
// Revenge: body_radius_toward (0x800D3EEC). The difference is made with vec_sub and turned into the body's frame
// with point_at_offset (from a zero origin, by angle_diff(0, facing)) instead of inline cos / sin of the wrapped
// negated facing; x squared is divided by 900.0 (Revenge multiplies by 1 / 900).
f32 body_radius_toward(const Vec3 *pos, const Vec3 *point, s32 facing) {
    Vec3 diff;  // sp+44: point - pos (x, z and y)
    vec_sub(pos, point, &diff);
    facing = angle_diff(0, facing);  // stored back into the argument slot
    Vec3 origin;  // sp+28; the original sets x and z only (y zeroed here; point_at_offset reads x and z)
    origin.x = 0.0f;
    origin.y = 0.0f;
    origin.z = 0.0f;
    Vec3 local;  // sp+60; point_at_offset sets x and z (y zeroed here, not read)
    local.y = 0.0f;
    point_at_offset(&origin, &diff, facing, &local);
    f32 slope = local.z / local.x;  // sp+84
    f32 x_squared = (f32)(5776.0 / ((f64)(slope * slope) + 6.417777777777777));  // sp+80; 0x800E7E68 / 0x800E7E60
    f32 z_squared = (f32)((1.0 - (f64)x_squared / 900.0) * 5776.0);           // sp+76; 0x800E7E70, 0x800E7E78
    return sqrtf_n64(x_squared + z_squared);
}

// N64 0x800A2490: moves the wrestler and its joints by `step` on x and z (y is not touched).
// Revenge: wrestler_translate (0x800D6360). No difference found (the same joints at this game's offsets: the
// 16-byte entries at +0x4C + 16k, k = 1-19, from point_120, and the second set at +0x1BC + 16k, from joints_b[0]).
void wrestler_translate(Wrestler *w, Vec3 *step) {
    w->pos.x = w->pos.x + step->x;
    w->pos.z = w->pos.z + step->z;
    for (s16 k = 1; k < 20; k++) {
        u32 offset = (u32)((s32)k << 4);
        wf<f32>(w, 0x4C + offset) = wf<f32>(w, 0x4C + offset) + step->x;    // joint k x (k = 1: point_120)
        wf<f32>(w, 0x54 + offset) = wf<f32>(w, 0x54 + offset) + step->z;    // joint k z
        wf<f32>(w, 0x1BC + offset) = wf<f32>(w, 0x1BC + offset) + step->x;  // second joint set x (k = 1: joints_b[0])
        wf<f32>(w, 0x1C4 + offset) = wf<f32>(w, 0x1C4 + offset) + step->z;  // second joint set z
    }
}

// N64 0x800A46F0: keep_in_bounds for w alone: keep_in_bounds(w, none, none, scale, none, 0, 0, mask, joints,
// apply 1); returns its result.
// Revenge: keep_in_bounds_self (0x800D2B64). No difference found.
u32 keep_in_bounds_self(Wrestler *w, f32 scale, u16 mask, u32 joints) {
    // The mask is read back from its argument slot as a halfword (lhu).
    return keep_in_bounds(w, nullptr, nullptr, scale, nullptr, 0, 0, mask, joints, 1);
}

// N64 0x800A4994: pushes the wrestler (and what moves with it) back inside the box of the area it is in.
// Revenge: keep_in_bounds (0x800D2CAC). What differs:
// - On the apron the centre is pos.x / pos.z only (no apron-line case using point_120, no y / facing copy).
// - The half-size is (max - min) / 2.0 (div.d, Revenge * 0.5).
// - No zone 11 / 12 (floor zone 3 is not split, no 528 / 174 tests, no vec_xz_dist_angle).
// - `until`'s byte is +0x0F (Revenge +0x11); `apply` is read as s16 (lh).
// Returns:
// - The direction bits of the sides it was pushed off (0x100 / 0x200 x, 0x400 / 0x800 z) in the low half.
// - On floor zones 3-6 the low half is cleared and the high half (bits << 16) gets the sides it crossed (all of
//   them when none is open, else those the zone does not leave open; the open mask then goes in the low half if
//   it stays in the same zone).
// In order:
// - Centre and half-size: on the apron (flags_lo 0x8, not 0x4) pos, no half-size; otherwise the xz box of
//   point_120 (+-30 with joints bit 1) and the joints asked for (bits 2-19).
// - The zone: 0 in the ring (flags_lo 0x4), 7 + ring_zone_of on the apron, 3 + ring_zone_of on the floor.
// - The zone's box from g_zone_bounds shrunk by the half-size, then the push off each side; on floor zones 3-6
//   sides in the zone's open mask (u32 per zone, 0x800E70B4 + 4 * zone) let the wrestler through to the next
//   zone (at most two passes; the box is not recomputed).
// - apply: the push (divided by scale, only on the sides in mask, default 0xF00) to w, to other / other2
//   (unless until's byte 0x0F is set and under the frame), and to the N64 points three_points_at (three, 16 bytes
//   apart) and point_at (x and z only).
u32 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, u32 three_points_at,
                   u32 point_at, u16 mask, u32 joints, s32 apply) {
    Vec3 center;  // sp+44: x and z set; y is never set by the original (zeroed here; ring_zone_of reads x / z)
    center.y = 0.0f;
    f32 half_x;  // sp+28
    f32 half_z;  // sp+36
    // The flag tests are on the 64-bit flags_hi:flags_lo (the high word's part of each mask is 0).
    if (!(w->flags_lo & flags_lo::InRing) && (w->flags_lo & flags_lo::OnApron)) {  // not in the ring, on the apron
        half_x = 0.0f;
        half_z = 0.0f;
        center.x = w->pos.x;
        center.z = w->pos.z;
    } else {
        // The xz box round point_120 and the joints asked for.
        f32 min_x = w->point_120.x;  // sp+92
        f32 max_x = w->point_120.x;  // sp+76
        f32 min_z = w->point_120.z;  // sp+100
        f32 max_z = w->point_120.z;  // sp+84
        if (joints & 2) {
            min_x = (f32)((f64)min_x + -30.0);
            max_x = (f32)((f64)max_x + 30.0);
            min_z = (f32)((f64)min_z + -30.0);
            max_z = (f32)((f64)max_z + 30.0);
        }
        u32 joint_bit = 4;  // sp+132
        for (s16 k = 2; k < 20; k++, joint_bit <<= 1) {  // k at sp+142
            if (!(joints & joint_bit))
                continue;
            // The 16-byte joint entries at +0x4C + 16k (k = 1: point_120).
            u32 offset = (u32)((s32)k << 4);
            if (wf<f32>(w, 0x4C + offset) < min_x)
                min_x = wf<f32>(w, 0x4C + offset);
            if (max_x < wf<f32>(w, 0x4C + offset))
                max_x = wf<f32>(w, 0x4C + offset);
            if (wf<f32>(w, 0x54 + offset) < min_z)
                min_z = wf<f32>(w, 0x54 + offset);
            if (max_z < wf<f32>(w, 0x54 + offset))
                max_z = wf<f32>(w, 0x54 + offset);
        }
        half_x = (f32)((f64)(max_x - min_x) / 2.0);
        half_z = (f32)((f64)(max_z - min_z) / 2.0);
        center.x = min_x + half_x;
        center.z = min_z + half_z;
    }

    // The zone (sp+140): 0 in the ring, 7-10 on the apron, 3-6 on the floor.
    s16 zone;
    if (w->flags_lo & flags_lo::InRing)  // in the ring
        zone = 0;
    else if (w->flags_lo & flags_lo::OnApron)  // on the apron
        zone = (s16)(ring_zone_of(&w->point_120) + 7);
    else
        zone = (s16)(ring_zone_of(&w->point_120) + 3);

    // The zone's box (f32 max z, max x, min z, min x), shrunk by the half-size (sp+108).
    f32 limit[4];
    limit[0] = mem_f32(A_ZONE_BOUNDS + 16 * (s32)zone) - half_z;       // max z
    limit[1] = mem_f32(A_ZONE_BOUNDS + 16 * (s32)zone + 4) - half_x;   // max x
    limit[2] = mem_f32(A_ZONE_BOUNDS + 16 * (s32)zone + 8) + half_z;   // min z
    limit[3] = mem_f32(A_ZONE_BOUNDS + 16 * (s32)zone + 12) + half_x;  // min x

    u32 dirs = 0;  // sp+128
    Vec3 push;     // sp+60; y is never set by the original (zeroed here; wrestler_translate reads x / z)
    push.y = 0.0f;
    for (s16 pass = 0; pass < 2; pass++) {  // sp+142
        dirs = 0;
        push.z = 0.0f;
        push.x = 0.0f;
        if (center.x < limit[3]) {
            push.x = limit[3] - center.x;
            dirs |= 0x200;
        }
        if (limit[1] < center.x) {
            push.x = limit[1] - center.x;
            dirs |= 0x100;
        }
        if (limit[0] < center.z) {
            push.z = limit[0] - center.z;
            dirs |= 0x800;
        }
        if (center.z < limit[2]) {
            push.z = limit[2] - center.z;
            dirs |= 0x400;
        }
        if (!(zone >= 3 && zone < 7))
            break;
        // Floor zones 3-6: the sides this zone leaves open (u32 per zone at 0x800E70B4 + 4 * zone, i.e.
        // 0x800E70C0 for zone 3, right after A_DPAD_ANGLES).
        u32 open_at = 0x800E70B4 + 4 * (u32)(s32)zone;
        if (!(mem_u32(open_at) & dirs)) {
            dirs <<= 16;
            break;
        }
        dirs = (~mem_u32(open_at) & dirs) << 16;
        s16 new_zone = (s16)(ring_zone_of(&center) + 3);  // sp+138
        if (new_zone == zone) {
            // ? Still in the same zone: the open mask itself goes into the low half.
            dirs |= mem_u32(0x800E70B4 + 4 * (u32)(s32)zone);
            break;
        }
        zone = new_zone;  // again with the new zone's open mask (the box is not recomputed)
    }

    if ((s16)apply == 0)  // read as the low half (lh)
        return dirs;
    if (mask == 0)
        mask = 0xF00;
    u32 mask_both_halves = (u32)mask << 16 | mask;  // sp+124
    if ((dirs & mask_both_halves) & 0x03000300)
        push.x = push.x / scale;
    else
        push.x = 0.0f;
    if ((dirs & mask_both_halves) & 0x0C000C00)
        push.z = push.z / scale;
    else
        push.z = 0.0f;
    wrestler_translate(w, &push);
    if (until == nullptr || until[0x0F] == 0 || !((s32)until[0x0F] < w->anim_frame)) {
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

// N64 0x800B92D4: one running step that stops at the corner ahead.
// Revenge: run_step_keep_off_corner (0x800B6114). Takes only the wrestler (run_step here takes no opponent);
// run_step's result is tested as a full word; returns s32.
// - Returns 0 when run_step (no buttons, running) returns non-zero.
// - Otherwise, within 75.27 of the corner point for the wrestler's dir (table 0x800E6FF0, f32 x / z pairs by
//   w->dir): pushes the wrestler back along the corner-to-wrestler angle by the shortfall and returns 1.
// - Else returns 0.
s32 run_step_keep_off_corner(Wrestler *w) {
    if (run_step(w, 0, 1) != 0)
        return 0;
    Vec3 corner;  // sp+56; y is not set by the original (zeroed here; vec_xz_dist_angle reads x and z only)
    corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)w->dir);  // ring corner point x per dir
    corner.y = 0.0f;
    corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)w->dir);  // ring corner point z per dir
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // sp+40: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&corner, &w->point_120, &toward);
    if (!((f64)toward.distance <= 75.26911943162372))  // 0x800E85F0
        return 0;
    Vec3 step;  // sp+24; vec_from_angle sets x and z, wrestler_translate reads only those
    step.y = 0.0f;
    vec_from_angle(toward.angle, (f32)(75.26911943162372 - (f64)toward.distance), &step);  // 0x800E85F8
    wrestler_translate(w, &step);
    return 1;
}

// N64 0x800A4170: pushes w out of every other wrestler that overlaps it, and returns the slot of the first one
// that does (-1 if none). The others come from wrestler_dist_list around w's point_120 (only wrestlers with one
// of w's own flags_lo bits 0x1C, if w has any), nearest first.
// - mask 0 means 0xF00 (both axes); mask & 0x300 keeps the x push, mask & 0xC00 the z push.
// - A lying wrestler (flags_lo 0x10000) overlaps when the distance is at most body_radius_toward (its body
//   ellipse along its facing) + 50, by that much; any other when the distance is at most 66, by 66 - distance.
//   An overlap of exactly -1 (the "none" marker) counts as no overlap.
// - mode 2: pushed straight away from the other wrestler (the list angle + 0x800) by a quarter of the overlap;
//   mode 1: straight back from w's own facing by half the overlap; other modes: not moved.
// Revenge: wrestler_push_apart (0x800D2758).
s8 wrestler_push_apart(Wrestler *w, u16 mask, s8 exclude, s16 mode) {
    struct Entry {  // wrestler_dist_list's 12-byte entry
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    };
    Entry list[4];  // sp+48
    Vec3 step;      // sp+96
    f32 overlap;    // sp+116
    f32 divisor = 0.0f;  // sp+120 (only read in modes 1 and 2, which set it)
    s8 first_slot;  // sp+127
    step.y = 0.0f;  // ? sp+100 is never written by the original (vec_from_angle sets x and z only;
                    // wrestler_translate reads only x and z)
    if (mask == 0)
        mask = btn::DPad;  // both axes
    // need_flags: w's flags (hi, lo) & (0, 0x1C), passed as a 64-bit value
    wrestler_dist_list(w, &w->point_120, list, (u64)(w->flags_lo & flags_lo::AnyPlace));
    first_slot = -1;
    for (s16 i = 0; i < 4; i++) {
        if (list[i].slot == -1)
            continue;
        if (list[i].slot == exclude)
            continue;
        overlap = -1.0f;
        // the slot comes from wrestler_dist_list, always 0..3 here
        Wrestler *other = &g_wrestlers[list[i].slot];
        // lying (flags_lo 0x10000; the original also tests flags_hi & 0: never)
        if ((other->flags_lo & flags_lo::Down) != 0) {
            f32 body_dist = body_radius_toward(&other->pos, &w->point_120, other->facing);  // sp+112
            if ((f64)list[i].distance <= (f64)body_dist + 50.0)
                overlap = (f32)(((f64)body_dist + 50.0) - (f64)list[i].distance);
        } else {
            // 0x800E7F90 / 0x800E7F98: f64 66.0
            if ((f64)list[i].distance <= 66.0)
                overlap = (f32)(66.0 - (f64)list[i].distance);
        }
        if ((f64)overlap == -1.0)
            continue;
        if (mode == 2) {
            s32 angle = angle_add(list[i].angle, 2048);
            vec_from_angle(angle, overlap, &step);
            divisor = 4.0f;
        }
        if (mode == 1) {
            s32 angle = angle_add(w->facing, 2048);
            vec_from_angle(angle, overlap, &step);
            divisor = 2.0f;
        }
        if (mode == 2 || mode == 1) {
            if ((mask & (btn::DLeft | btn::DRight)) != 0)  // d-pad left / right: the x axis
                step.x = step.x / divisor;
            else
                step.x = 0.0f;
            if ((mask & (btn::DUp | btn::DDown)) != 0)  // d-pad up / down: the z axis
                step.z = step.z / divisor;
            else
                step.z = 0.0f;
            wrestler_translate(w, &step);
        }
        if (first_slot == -1)
            first_slot = list[i].slot;
    }
    return first_slot;
}
}  // namespace wt
