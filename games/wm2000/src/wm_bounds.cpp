// wm_bounds.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_bounds.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x801389B8: the plain per-frame slide: wrestler_push_apart(w, scale, all directions, no exclusion,
// mode 1); its s8 result returned.
// No Mercy: wrestler_slide (0x8012C00C). No `other` argument (this game's wrestler_push_apart has none); the
// result is narrowed to s8.
s8 wrestler_slide(Wrestler *w, f32 scale) {
    return wrestler_push_apart(w, scale, 0, -1, 1);
}

// N64 0x80138A20: wrestler_push_apart (mode 1, no exclusion) limited to the mask's low half; its s8 result
// returned.
// No Mercy: wrestler_move_step_b (0x8012C070). No `other` argument (this game's wrestler_push_apart has none); the
// result is narrowed to s8. Only the mask differs from wrestler_slide.
s8 wrestler_move_step_b(Wrestler *w, u32 mask, f32 scale) {
    return wrestler_push_apart(w, scale, mask & 0xFFFF, -1, 1);
}

// N64 0x80138D98: pushes w out of every wrestler it overlaps. Returns the slot of the nearest one it
// overlapped, or -1. Mode 0 only measures; 2 is for the illegal man's walk out (state 0x96).
// No Mercy: wrestler_push_apart (0x8012C474). What differs:
// - No `other` record to move along; the arguments are (w, scale, mask, exclude, mode).
// - The list (wrestler_contact_list) has four 44-byte entries, the last being w's own body; only wrestlers.
// - The extra 20 of reach: for a wrestler with place_action_flags 0x200, or (pose_flags 0x2000 or place_action_flags
//   0x80) without pose_flags 0x4000 and in a lying pose; no slot < 4 test.
// - Each push is applied at once (no total, no 15 / 7.5 cap, no contact slot write).
// - On the cage wall (place_action_flags 0x80): the mask's z bit is honoured, and the push is turned onto the wall by
//   ring_zone (odd: z goes up, x along z, negated on side 1; even: x along x, negated on side 2, z goes up);
//   no DropDown test.
// The steps:
// - The push is limited to the mask's directions (0x300 x, 0xC00 z; 0 means 0xF00) and divided by scale.
// - Reach: body_radius_toward of w's body toward the other's centre plus the other's toward w's.
// - The push angle off the cage wall: w's facing when within 512 of the contact's angle, else the
//   contact's; in mode 2 the contact's for a legal wrestler (role_flags 0x08), else the contact's - 512.
s8 wrestler_push_apart(Wrestler *w, f32 scale, u32 mask, s8 exclude, s16 mode) {
    if ((mask & 0xFFFF) == 0)
        mask = 0xF00;
    Contact contacts[4];  // sp+32
    wrestler_contact_list(w, contacts);
    s8 nearest = -1;  // s5
    for (s16 i = 0; i < 4; i++) {
        s8 slot = contacts[i].slot;
        if (slot == -1)
            continue;
        if (slot == exclude)
            continue;
        f32 reach = body_radius_toward(&contacts[3].body, &contacts[i].body.center);
        reach = reach + body_radius_toward(&contacts[i].body, &contacts[3].body.center);
        // The original does not check the slot (wrestler_contact_list only lists wrestlers 0-3).
        if ((u32)slot >= 4) WM_UNDECOMPILED("wrestler_push_apart: contact slot out of range");
        Wrestler *o = &g_wrestlers[slot];
        f32 overlap = -1.0f;
        if (o->place_action_flags & place_action_flags::Down) {  // down
            reach = (f32)((f64)reach + 20.0);  // 0x801532E0
        } else if (((o->pose_flags & pose_flags::InMove) || (o->place_action_flags & place_action_flags::CageWall)) && !(o->pose_flags & pose_flags::Sliding) &&
                   (u8)pose_lying(o)) {
            reach = (f32)((f64)reach + 20.0);
        }
        if (contacts[i].dist <= reach)
            overlap = reach - contacts[i].dist;
        if ((f64)overlap == -1.0)  // 0x801532E8
            continue;
        if (mode != 0) {
            Vec3 push;  // sp+16
            if (w->place_action_flags & place_action_flags::CageWall) {
                // On the cage wall: along the wall and up it.
                vec_from_angle(angle_add(contacts[i].angle, 2048), overlap, &push);
                if (!(mask & 0xC00))
                    push.z = 0.0f;
                if (w->ring_zone & 1) {
                    f32 up = push.z / scale;
                    f32 along = push.x / scale;
                    push.y = up;
                    push.z = along;
                    if (w->ring_zone == ring_side::Right)
                        push.z = -along;
                    push.x = 0.0f;
                } else {
                    push.x = push.x / scale;
                    if (w->ring_zone == ring_side::Near)
                        push.x = -push.x;
                    f32 up = push.z / scale;
                    push.z = 0.0f;
                    push.y = up;
                }
            } else {
                s32 push_angle;
                if (abs_i(angle_diff(w->facing, contacts[i].angle)) < 512)
                    push_angle = w->facing;
                else
                    push_angle = contacts[i].angle;
                if (mode == 2) {
                    if (o->role_flags & role_flags::Legal)  // legal
                        push_angle = contacts[i].angle;
                    else
                        push_angle = angle_add(contacts[i].angle, -512);
                }
                vec_from_angle(angle_add(push_angle, 2048), overlap, &push);
                if (mask & 0x300)
                    push.x = push.x / scale;
                else
                    push.x = 0.0f;
                if (mask & 0xC00)
                    push.z = push.z / scale;
                else
                    push.z = 0.0f;
                push.y = 0.0f;
            }
            wrestler_translate(w, &push);  // wrestler_translate
        }
        if (nearest == -1)
            nearest = slot;
    }
    return nearest;
}

// N64 0x80139250: keep_in_bounds for w alone: keep_in_bounds(w, none, none, scale, none, 0, 0,
// mask & 0xFFFF, joints, apply 1); returns its result.
// No Mercy: keep_in_bounds_self (0x8012C928). No difference found.
u32 keep_in_bounds_self(Wrestler *w, f32 scale, s32 mask, s32 joints) {
    return keep_in_bounds(w, nullptr, nullptr, scale, nullptr, nullptr, 0, (u16)mask, (u32)joints, 1);
}

// N64 0x80139508: pushes the wrestler (and what moves with it) back inside the box of the area it is in.
// Returns the direction bits of the sides it was pushed off (0x100 / 0x200 x, 0x400 / 0x800 z, 0x10 / 0x20
// y on the cage wall); on the floor only the ring's side goes there, the outer sides go to the high half (<< 16).
// No Mercy: keep_in_bounds (0x8012CB8C). A different algorithm, as Revenge's:
// - No wall sets, run_step_corner or wall normals, no zone_info writes, no radius.
// - An axis-aligned box per zone from the 16-byte table 0x8014EC1C (max z, max x, min z, min x), shrunk by
//   the wrestler's half-size.
// - The result is 32 bits.
// The steps:
// - On the cage wall (place_action_flags 0x80): point_120, with x (ring_zone 1 / 3) or z (0 / 2) from pos; no
//   half-size.
// - On the apron (place_action_flags 0x10 without 0x08): pos (and the facing word); along the apron line
//   (pose_flags 0x800) point_120 x / z, with x (ring_zone 1 / 3) or z (0 / 2) from pos; no half-size.
// - Otherwise: the xz box of point_120 (+-30 with joints bit 1) and the joints asked for (bits 2-19);
//   the centre's y is 0.
// - The zone: 0 in the ring (0x08), 7 + ring_zone_of on the apron, 11 + ring_zone on the cage wall,
//   3 + ring_zone_of on the floor; floor zone 3 becomes 15 (z past 528 and within 512 of the angle from
//   the point at 0x8014ED2C) or 16 (|x| under 140).
// - The push off each side; on floor zones 3-6, sides in the zone's mask (0x8014EC00: the ring's side)
//   stay in the low half while the centre is in that zone (else tried once more with the next zone's mask),
//   the rest go to the high half; zones 15 and 16 move bits to the high half; both halves push; on
//   the cage wall (zones 11-14), unless mask has 0x2000, y is kept within 308-435.
// - apply: the push (x / z divided by scale, only on the sides in mask, default 0xF00; y always divided)
//   to w, to other / other2 (unless until's byte 0x11 is under the frame), and to the N64 points pts3
//   (three, 16 bytes apart) and pt (x and z only).
u32 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const u8 *until, f32 *pts3,
                   u32 pt, u16 mask, u32 joints, s32 apply) {
    Vec4 center;     // sp+80
    f32 half_x;      // sp+96
    f32 half_z;      // sp+104
    if (w->place_action_flags & place_action_flags::CageWall) {
        // On the cage wall. (sp+100, a half-size y, is zeroed and never read.)
        half_x = 0.0f;
        half_z = 0.0f;
        center.x = w->point_120.x;
        center.z = w->point_120.z;
        center.y = w->point_120.y;
        center.w = 0.0f;  // ? not written by the original on this path; not read
        switch (w->ring_zone) {
        case ring_side::Right: case ring_side::Left: center.x = w->pos.x; break;
        case ring_side::Far: case ring_side::Near: center.z = w->pos.z; break;
        default: break;
        }
    } else if ((w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron)) == place_action_flags::OnApron) {
        // On the apron (the asm tests the word at +0x40 against 0x180000): pos and the facing word.
        half_x = 0.0f;
        half_z = 0.0f;
        center.x = w->pos.x;
        center.y = w->pos.y;
        center.z = w->pos.z;
        std::memcpy(&center.w, &w->facing, 4);
        if (w->pose_flags & pose_flags::ApronLine) {  // along the apron line
            center.x = w->point_120.x;
            center.z = w->point_120.z;
            switch (w->ring_zone) {
            case ring_side::Right: case ring_side::Left: center.x = w->pos.x; break;
            case ring_side::Far: case ring_side::Near: center.z = w->pos.z; break;
            default: break;
            }
        }
    } else {
        // The xz box round point_120 and the joints asked for.
        f32 min_x = w->point_120.x;  // sp+32
        f32 max_x = w->point_120.x;  // sp+48
        f32 min_z = w->point_120.z;  // sp+40
        f32 max_z = w->point_120.z;  // sp+56
        if (joints & 2) {
            min_x = (f32)((f64)min_x + -30.0);  // 0x801532F0
            max_x = (f32)((f64)max_x + 30.0);   // 0x801532F8
            min_z = (f32)((f64)min_z + -30.0);
            max_z = (f32)((f64)max_z + 30.0);
        }
        u32 joint_bit = 4;
        for (s16 k = 2; k < 20; k++, joint_bit <<= 1) {
            if (!(joints & joint_bit))
                continue;
            // The 16-byte joint entries (entry 1 is point_120 at +0xAC; entry k at +0x9C + 16k).
            f32 joint_x = wf<f32>(w, 0x9C + 16 * k);
            f32 joint_z = wf<f32>(w, 0xA4 + 16 * k);
            if (joint_x < min_x)
                min_x = joint_x;
            if (max_x < joint_x)
                max_x = joint_x;
            if (joint_z < min_z)
                min_z = joint_z;
            if (max_z < joint_z)
                max_z = joint_z;
        }
        half_x = (f32)((f64)(max_x - min_x) * 0.5);  // 0x80153300
        half_z = (f32)((f64)(max_z - min_z) * 0.5);
        center.y = 0.0f;
        center.w = 0.0f;  // ? not written by the original on this path; not read
        center.x = min_x + half_x;
        center.z = min_z + half_z;
    }

    // The zone: 0 in the ring, 7-10 on the apron, 11-14 on the cage wall, 3-6 on the floor.
    s16 zone;  // s1
    u16 location_flags = w->place_action_flags;
    if (location_flags & place_action_flags::InRing)
        zone = 0;
    else if (location_flags & place_action_flags::OnApron)
        zone = (s16)(ring_zone_of(&w->point_120) + 7);
    else if (location_flags & place_action_flags::CageWall)
        zone = (s16)((u16)w->ring_zone + 11);
    else
        zone = (s16)(ring_zone_of(&w->point_120) + 3);
    if (zone == 3) {
        if (528.0 < (f64)center.z) {  // 0x80153308
            // The f32 point at 0x8014ED2C (x, y, z).
            Vec3 from = {mem_f32(0x8014ED2C), mem_f32(0x8014ED30), mem_f32(0x8014ED34)};
            f32 toward[4];  // sp+112: dx, distance, dz, the angle (an s32)
            vec_xz_offset(&from, (const Vec3 *)&center, toward);
            s32 angle;
            std::memcpy(&angle, &toward[3], 4);
            if (abs_i(angle) < 512)
                zone = 15;
        } else if (-140.0 < (f64)center.x && (f64)center.x < 140.0) {  // 0x80153310 / 0x80153318
            zone = 16;
        }
    }

    // The zone's box (f32 max z, max x, min z, min x), shrunk by the half-size.
    u32 box_at = 0x8014EC1C + 16 * zone;
    f32 limit_max_z = mem_f32(box_at) - half_z;       // sp+16
    f32 limit_max_x = mem_f32(box_at + 4) - half_x;   // sp+20
    f32 limit_min_z = mem_f32(box_at + 8) + half_z;   // sp+24
    f32 limit_min_x = mem_f32(box_at + 12) + half_x;  // sp+28

    u32 dirs = 0;  // s0
    Vec3 push = {0.0f, 0.0f, 0.0f};  // sp+64
    for (s16 pass = 0; pass < 2; pass++) {
        dirs = 0;
        push.x = 0.0f;
        push.z = 0.0f;
        push.y = 0.0f;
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
            // Floor zones 3-6: the ring's side of this zone (u32 per zone at 0x8014EC00).
            u32 open_at = 0x8014EC00 + 4 * zone;
            u32 open_sides = mem_u32(open_at);
            if (!(dirs & open_sides)) {
                dirs <<= 16;
                break;
            }
            dirs = (dirs & ~open_sides) << 16;
            s16 new_zone = (s16)(ring_zone_of((Vec3 *)&center) + 3);
            if (new_zone == zone) {
                // ? Still in the same zone: the side mask itself goes into the low half.
                dirs |= mem_u32(open_at);
                break;
            }
            zone = new_zone;  // again with the new zone's side mask (the box is not recomputed)
            continue;
        }
        if (zone == 15) {
            if (dirs)
                dirs = (dirs | 0x2000) << 16;
        } else if (zone == 16) {
            if (dirs & 0x400)
                dirs = ((dirs & 0xFFFFFBFF) << 16) | 0x400;
            else
                dirs <<= 16;
        } else if ((u16)(zone - 11) < 4) {
            // On the cage wall: keep y within 308-435 unless mask has 0x2000.
            if (!(mask & 0x2000)) {
                f64 y = (f64)center.y;
                if (y < 308.0) {  // 0x80153320
                    push.y = (f32)(308.0 - y);
                    dirs |= 0x10;
                }
                if (435.0 < y) {  // 0x80153328
                    push.y = (f32)(435.0 - y);
                    dirs |= 0x20;
                }
            }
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
    push.y = push.y / scale;
    wrestler_translate(w, &push);  // wrestler_translate
    if (!(until && (s32)until[0x11] < w->anim_frame)) {
        if (other)
            wrestler_translate(other, &push);
        if (other2)
            wrestler_translate(other2, &push);
    }
    if (pts3) {
        // pts3 is a host pointer (the three 16-byte points of Wrestler.approach_pts): x / z at +0 / +8 of each
        pts3[0] = pts3[0] + push.x;
        pts3[2] = pts3[2] + push.z;
        pts3[4] = pts3[4] + push.x;
        pts3[6] = pts3[6] + push.z;
        pts3[8] = pts3[8] + push.x;
        pts3[10] = pts3[10] + push.z;
    }
    if (pt) {
        mem_wf32(pt + 0, mem_f32(pt + 0) + push.x);
        mem_wf32(pt + 8, mem_f32(pt + 8) + push.z);
    }
    return dirs;
}

// N64 0x8013A818: the radius of an elliptical body toward `point` (the body is rx by rz, turned by its
// angle; a zero radius becomes 0.1, in the body itself).
// No Mercy: body_radius_toward (0x8012E434). The body's angle is at +0x0C and its centre at +0x10; the turn is
// inlined (cos / sin of the negated angle wrapped to +-2048, on point - centre, added to a zero origin)
// instead of point_at_offset.
f32 body_radius_toward(Body *body, const Vec3 *point) {
    if ((f64)body->rx == 0.0)
        body->rx = 0.1f;
    if ((f64)body->rz == 0.0)
        body->rz = 0.1f;
    Vec3 diff;  // sp+16
    diff.x = point->x - body->center.x;
    diff.z = point->z - body->center.z;
    diff.y = point->y - body->center.y;  // not read
    f32 rx_squared = body->rx * body->rx;
    f32 rz_squared = body->rz * body->rz;
    f32 origin_x = 0.0f;  // sp+48, copied to sp+64
    f32 origin_z = 0.0f;  // sp+56, copied to sp+72
    // angle_diff(0, angle), inlined.
    s32 turn = (s32)(0u - (u32)body->angle);
    s32 magnitude = turn < 0 ? body->angle : turn;
    if (!(magnitude < 2049)) {
        if (turn >= 0)
            turn -= 4096;
        else
            turn += 4096;
    }
    f32 radians = (f32)((f64)turn * 0.0015339807878856412);  // 0x80153398: 2 pi / 4096
    f32 cos_turn = cosf_n64(radians);
    f32 sin_turn = sinf_n64(radians);
    f32 local_x = origin_x + (diff.x * cos_turn + diff.z * sin_turn);  // sp+32
    f32 local_z = origin_z + (diff.z * cos_turn - diff.x * sin_turn);  // sp+40
    if ((f64)local_x == 0.0)
        return body->rz;
    if ((f64)local_z == 0.0)
        return body->rx;
    f32 slope = local_z / local_x;
    f32 x_squared = rz_squared / rx_squared;
    x_squared = x_squared + slope * slope;
    x_squared = rz_squared / x_squared;
    f32 x_ratio = x_squared / rx_squared;
    f32 z_squared = (f32)((1.0 - (f64)x_ratio) * (f64)rz_squared);  // 0x801533A0
    return sqrtf_n64(x_squared + z_squared);
}

// N64 0x8013AA20: the body of a lying wrestler for collision: an ellipse of half-width 36 (rx), ry 0, rz a quarter
// of the longer pair of part-to-part distances (at least 29.7), along the mean angle of that pair, its centre
// rz along that angle from the midpoint of the pair's two start parts (centre y 0; center_w not written).
// No Mercy: lying_body_axis (0x8012E578), not paired by the group file.
// - The same choice of pairs.
// - The zone argument (s16) is new and only used under place_action_flags 0x80; there the points come from
//   cage_wall_unfold_point (the part turned by the ring zone's side angle, its y over z) instead of swapping
//   y with z / x.
// - Under place_action_flags 0x80 (on the cage wall, No Mercy's location 0x400): parts 17, 9, 15, 8 through
//   cage_wall_unfold_point(w, zone, ...); the pairs are 17 -> 8 and 9 -> 15, the midpoint that of 17 and 9.
// - Otherwise: of the part pairs 15 -> 5 / 8 -> 5, 15 -> 1 / 8 -> 1, 17 -> 15 / 9 -> 8 and 17 -> 5 / 9 -> 5
//   (each the sum of two x-z distances), the longest wins in that order (a later one only when strictly
//   longer); the midpoint is that of the pair's start parts (15 / 8, or 17 / 9).
void lying_body_axis(Wrestler *w, Body *out, s32 zone_arg) {
    f32 far_rec[4];   // sp+144
    f32 near_rec[4];  // sp+160
    f32 mid_x, mid_z;  // sp+272 / sp+280 (also sp+176 / sp+184)
    Vec3 offset;       // sp+192: x 0, z = rz (y unused)
    if (w->place_action_flags & place_action_flags::CageWall) {  // on the cage wall (No Mercy tests location 0x400)
        s16 zone = (s16)zone_arg;
        // ? The four side points are on the N64 stack (sp+208 / 224 / 240 / 256); 0x807FF000 + the same
        // offsets stand in for them as in cage_wall_corner_clear (wm_wrestler.cpp), since cage_wall_unfold_point writes an
        // RDRAM address. Read back x / z (y is never used).
        cage_wall_unfold_point(w, zone, 17, A_STACK + 208);
        cage_wall_unfold_point(w, zone, 9, A_STACK + 224);
        cage_wall_unfold_point(w, zone, 15, A_STACK + 240);
        cage_wall_unfold_point(w, zone, 8, A_STACK + 256);
        Vec3 p17 = {mem_f32(A_STACK + 208), 0.0f, mem_f32(A_STACK + 216)};
        Vec3 p9 = {mem_f32(A_STACK + 224), 0.0f, mem_f32(A_STACK + 232)};
        Vec3 p15 = {mem_f32(A_STACK + 240), 0.0f, mem_f32(A_STACK + 248)};
        Vec3 p8 = {mem_f32(A_STACK + 256), 0.0f, mem_f32(A_STACK + 264)};
        lying_seg_xz(p17.x, p17.z, p8.x, p8.z, far_rec);
        lying_seg_xz(p9.x, p9.z, p15.x, p15.z, near_rec);
        s32 far_angle, near_angle;
        std::memcpy(&far_angle, &far_rec[3], 4);
        std::memcpy(&near_angle, &near_rec[3], 4);
        s32 spread = far_angle - near_angle;
        s32 size = spread >= 0 ? spread : -spread;
        if (!(size < 2049)) {
            if (spread >= 0)
                spread = spread - 4096;
            else
                spread = spread + 4096;
        }
        s32 sum = spread / 2 + near_angle;
        s32 angle = sum & 0xFFF;
        if (sum & 0x800)
            angle |= (s32)0xFFFFF000;
        out->angle = angle;
        out->rx = 36.0f;
        out->rz = (f32)((f64)(far_rec[1] + near_rec[1]) * 0.25);
        out->ry = 0.0f;
        if ((f64)out->rz < 29.7)
            out->rz = 29.7f;  // 0x41ED999A
        mid_x = (f32)((f64)(p9.x - p17.x) * 0.5 + (f64)p17.x);
        mid_z = (f32)((f64)(p9.z - p17.z) * 0.5 + (f64)p17.z);
    } else {
        f32 seg[8][4];  // sp+16 .. sp+140
        lying_seg_xz(lying_part(w, 15)->x, lying_part(w, 15)->z, lying_part(w, 5)->x, lying_part(w, 5)->z, seg[0]);
        lying_seg_xz(lying_part(w, 8)->x, lying_part(w, 8)->z, lying_part(w, 5)->x, lying_part(w, 5)->z, seg[1]);
        lying_seg_xz(lying_part(w, 15)->x, lying_part(w, 15)->z, lying_part(w, 1)->x, lying_part(w, 1)->z, seg[2]);
        lying_seg_xz(lying_part(w, 8)->x, lying_part(w, 8)->z, lying_part(w, 1)->x, lying_part(w, 1)->z, seg[3]);
        lying_seg_xz(lying_part(w, 17)->x, lying_part(w, 17)->z, lying_part(w, 15)->x, lying_part(w, 15)->z, seg[4]);
        lying_seg_xz(lying_part(w, 9)->x, lying_part(w, 9)->z, lying_part(w, 8)->x, lying_part(w, 8)->z, seg[5]);
        lying_seg_xz(lying_part(w, 17)->x, lying_part(w, 17)->z, lying_part(w, 5)->x, lying_part(w, 5)->z, seg[6]);
        lying_seg_xz(lying_part(w, 9)->x, lying_part(w, 9)->z, lying_part(w, 5)->x, lying_part(w, 5)->z, seg[7]);
        s32 far_part = 15, near_part = 8;
        if (seg[2][1] + seg[3][1] < seg[0][1] + seg[1][1]) {
            std::memcpy(far_rec, seg[0], 16);
            std::memcpy(near_rec, seg[1], 16);
        } else {
            std::memcpy(far_rec, seg[2], 16);
            std::memcpy(near_rec, seg[3], 16);
        }
        if (far_rec[1] + near_rec[1] < seg[4][1] + seg[5][1]) {
            std::memcpy(far_rec, seg[4], 16);
            std::memcpy(near_rec, seg[5], 16);
            far_part = 17;
            near_part = 9;
        }
        if (far_rec[1] + near_rec[1] < seg[6][1] + seg[7][1]) {
            std::memcpy(far_rec, seg[6], 16);
            std::memcpy(near_rec, seg[7], 16);
            far_part = 17;
            near_part = 9;
        }
        s32 far_angle, near_angle;
        std::memcpy(&far_angle, &far_rec[3], 4);
        std::memcpy(&near_angle, &near_rec[3], 4);
        s32 spread = far_angle - near_angle;
        s32 size = spread >= 0 ? spread : -spread;
        if (!(size < 2049)) {
            if (spread >= 0)
                spread = spread - 4096;
            else
                spread = spread + 4096;
        }
        s32 sum = spread / 2 + near_angle;
        s32 angle = sum & 0xFFF;
        if (sum & 0x800)
            angle |= (s32)0xFFFFF000;
        out->angle = angle;
        out->rx = 36.0f;
        out->rz = (f32)((f64)(far_rec[1] + near_rec[1]) * 0.25);
        out->ry = 0.0f;
        if ((f64)out->rz < 29.7)
            out->rz = 29.7f;  // 0x41ED999A
        const Vec3 *part_near = lying_part(w, near_part), *part_far = lying_part(w, far_part);
        mid_x = (f32)((f64)(part_near->x - part_far->x) * 0.5 + (f64)part_far->x);
        mid_z = (f32)((f64)(part_near->z - part_far->z) * 0.5 + (f64)part_far->z);
    }
    // point_at_offset inlined: the offset (0, -, rz) turned by the angle, from the midpoint.
    offset.x = 0.0f;
    offset.z = out->rz;
    f32 radians = (f32)((f64)out->angle * 0.0015339807878856412);
    f32 cosine = cosf_n64(radians);
    f32 sine = sinf_n64(radians);
    out->center.x = mid_x + (offset.x * cosine + offset.z * sine);
    out->center.y = 0.0f;
    out->center.z = mid_z + (offset.z * cosine - offset.x * sine);
}

// N64 0x8013D9B0: moves a wrestler by a step on x / z only: pos, then entries 1-19 of two 16-byte point
// lists (from +0x9C and from +0x22C; entry 0 of each is skipped). The y of the step is never read.
// (No Mercy's wrestler_translate does the same for pos and its joints, x / y / z.)
// No Mercy: wrestler_translate (0x80131BD0). Medium confidence.
void wrestler_translate_xz(Wrestler *w, const Vec3 *step) {
    w->pos.x = w->pos.x + step->x;
    w->pos.z = w->pos.z + step->z;
    for (s16 i = 1; i < 20; i++) {
        // 16-byte stride from +0x9C (entry 1 is point_120 at +0xAC, entries 2-19 joints[0..17]) and joint_pts2 (+0x22C)
        u32 offset = (u32)((s32)i * 16);
        wf<f32>(w, 156 + offset) = wf<f32>(w, 156 + offset) + step->x;
        wf<f32>(w, 164 + offset) = wf<f32>(w, 164 + offset) + step->z;
        wf<f32>(w, 556 + offset) = wf<f32>(w, 556 + offset) + step->x;
        wf<f32>(w, 564 + offset) = wf<f32>(w, 564 + offset) + step->z;
    }
}

// N64 0x8013DA40: moves a wrestler by a step on x / z / y: pos (x, z, then y), then entries 1-19 of the two
// 16-byte point lists at +0x9C and +0x22C (x, z, then y of each). As wrestler_translate_xz with y.
// (No Mercy's wrestler_translate.)
// No Mercy: wrestler_translate (0x80131BD0).
void wrestler_translate(Wrestler *w, Vec3 *step) {
    w->pos.x = w->pos.x + step->x;
    w->pos.z = w->pos.z + step->z;
    w->pos.y = w->pos.y + step->y;
    for (s16 i = 1; i < 20; i++) {
        // ? 16-byte stride, as wrestler_translate_xz
        u32 offset = (u32)((s32)i * 16);
        wf<f32>(w, 156 + offset) = wf<f32>(w, 156 + offset) + step->x;
        wf<f32>(w, 164 + offset) = wf<f32>(w, 164 + offset) + step->z;
        wf<f32>(w, 160 + offset) = wf<f32>(w, 160 + offset) + step->y;
        wf<f32>(w, 556 + offset) = wf<f32>(w, 556 + offset) + step->x;
        wf<f32>(w, 564 + offset) = wf<f32>(w, 564 + offset) + step->z;
        wf<f32>(w, 560 + offset) = wf<f32>(w, 560 + offset) + step->y;
    }
}

// N64 0x800F5AEC: the contact list for w: entry 3 holds w's own body, entries 0-2 every other loaded
// wrestler (+0x02 not -1) that shares a place with w (place_action_flags 0xB8 in common, or either one at 0x100) and
// is not flagged out (pose_flags 0x40), with its body, the angle and xz distance from w's body centre to its
// body centre; entries 0-2 are then sorted nearest first. A body is the lying body (0x8013AA20) for a
// wrestler down (place_action_flags 0x200), lying (pose_flags 0x2000) or at 0x80, else a 33 x 33 circle at point_120.
// No Mercy: move_step_collide does the same job with 11 entries and objects; not paired here.
// - All four slots to -1.
// - w's own body into entry 3 (the lying body gets w's ring_zone).
// - Each other wrestler appended; its lying body also gets w's ring_zone, not its own (lh +0x68 of w).
// - Sorted by distance (strictly nearer moves up).
void wrestler_contact_list(Wrestler *w, Contact *out) {
    for (s16 i = 0; i < 4; i++)
        out[i].slot = -1;
    s16 n = 0;  // s4
    if ((w->place_action_flags & place_action_flags::Down) || (w->pose_flags & pose_flags::InMove) || (w->place_action_flags & place_action_flags::CageWall)) {
        lying_body_axis(w, &out[3].body, w->ring_zone);
    } else {
        out[3].body.ry = 0.0f;
        out[3].body.angle = w->facing;
        out[3].body.rx = 33.0f;
        out[3].body.rz = 33.0f;
        out[3].body.center = w->point_120;
        std::memcpy(&out[3].body.center_w, &w->point_120_w, 4);  // lw / sw of point_120's fourth word
    }
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // not loaded (No Mercy's roster_id)
            continue;
        if (other->slot == w->slot)
            continue;
        u16 other_place = other->place_action_flags;
        if (!(w->place_action_flags & (other_place & place_action_flags::AnyPlace)) &&
            !((w->place_action_flags | other_place) & place_action_flags::BetweenPlaces))
            continue;
        u16 other_pose_flags = other->pose_flags;
        if (other_pose_flags & pose_flags::Airborne)
            continue;
        Contact *entry = &out[n];
        if ((other_place & place_action_flags::Down) || (other_pose_flags & pose_flags::InMove) ||
            (other_place & place_action_flags::CageWall)) {
            lying_body_axis(other, &entry->body, w->ring_zone);  // ? w's ring_zone, as the asm loads it (lh +0x68 of w)
        } else {
            entry->body.rx = 33.0f;
            entry->body.rz = 33.0f;
            entry->body.ry = 0.0f;
            entry->body.angle = other->facing;
            entry->body.center = other->point_120;
            std::memcpy(&entry->body.center_w, &other->point_120_w, 4);  // point_120's fourth word
        }
        f32 toward[4];  // sp+16: vec_xz_offset's record (the xz distance in word 1, the angle in word 3)
        vec_xz_offset(&out[3].body.center, &entry->body.center, toward);  // its return value is not used
        entry->slot = (s8)i;
        std::memcpy(&entry->angle, &toward[3], 4);
        entry->dist = toward[1];
        n++;
    }
    for (s16 i = 0; i < n - 1; i++) {
        for (s16 k = i + 1; k < n; k++) {
            if (out[k].dist < out[i].dist) {
                Contact swap = out[i];  // sp+32, copied word by word
                out[i] = out[k];
                out[k] = swap;
            }
        }
    }
}
}  // namespace wm2000
