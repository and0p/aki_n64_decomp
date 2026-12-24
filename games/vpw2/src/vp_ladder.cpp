// vp_ladder.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_ladder.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80150738: the frame of the four loose objects.
// No Mercy: objects_wrestler_contact (0x801442F8). Not the same function: this is the object physics (No Mercy's
// objects_update, 0x80140A84, which it resembles in its fly / bounce / move parts only).
// 64-byte records at 0x8016BF10: +0x00 / +0x04 / +0x08 cleared to -1 on removal, +0x0C a settle count, +0x10 flags,
// +0x14 / +0x18 / +0x1C pos, +0x20 / +0x28 two tilt angles, +0x2C heading, +0x30 / +0x34 speed and its change
// (+0x34 is the spin while flying, set by weapon_release), +0x38 / +0x3C vertical speed and its change.
// - Flying (0x01, a dropped weapon): the heading turns by the spin, y moves by the vertical speed; below the
//   floor (4.0, 94.0 with flag 0x08) it lands (flag 0x10, vertical speed -1):
//   - when both tilts are flat (0 or 0x800) the settle count runs (below 15 the spin decays by
//     1 / (15 - count), at 21 the object is removed);
//   - else the tilts turn toward flat by 113.
// - Moving (0x02 / 0x04): pos moves by the heading at the speed and the vertical speed; both speeds then change by
//   their changes and are kept at 1.0 or more.
void objects_update() {
    for (s32 i = 0; i < 4; i++) {
        u32 rec = A_OBJECTS + 64u * (u32)i;
        u16 flags = mem_u16(rec + 0x10);
        if (flags == 0)
            continue;
        if (flags & 1) {
            // +0x34 is the spin here (weapon_release)
            s32 heading = angle_add(mem_s32(rec + 0x2C), (s32)mem_f32(rec + 0x34));
            f32 y = mem_f32(rec + 0x18) + mem_f32(rec + 0x38);
            f32 vertical_speed = mem_f32(rec + 0x38) + mem_f32(rec + 0x3C);
            flags = mem_u16(rec + 0x10);
            mem_w32(rec + 0x2C, (u32)heading);
            mem_wf32(rec + 0x18, y);
            mem_wf32(rec + 0x38, vertical_speed);
            f32 floor_y = (flags & 8) ? 94.0f : 4.0f;
            if (mem_f32(rec + 0x18) < floor_y) {
                mem_w16(rec + 0x10, (u16)(flags | 0x10));
                mem_wf32(rec + 0x18, floor_y);
                mem_wf32(rec + 0x38, -1.0f);
                s32 tilt_x = mem_s32(rec + 0x20);
                s32 tilt_z = mem_s32(rec + 0x28);
                if ((tilt_x == 0 || tilt_x == 0x800) && (tilt_z == 0 || tilt_z == 0x800)) {
                    s32 settle = mem_s32(rec + 0x0C);
                    if (!(settle < 21)) {
                        mem_w32(rec + 0x00, (u32)-1);
                        mem_w32(rec + 0x04, (u32)-1);
                        mem_w32(rec + 0x08, (u32)-1);
                        mem_w16(rec + 0x10, 0);
                    } else if (settle < 15) {
                        f32 speed_change = mem_f32(rec + 0x34);
                        mem_wf32(rec + 0x34, speed_change - speed_change / (f32)(15 - settle));
                    }
                    mem_w32(rec + 0x0C, (u32)(mem_s32(rec + 0x0C) + 1));
                } else {
                    // The original passes the record's words; here through a local, written back.
                    s32 tilt_x_new = mem_s32(rec + 0x20);
                    angle_approach(&tilt_x_new, abs_i(mem_s32(rec + 0x20)) < 1024 ? 0 : 2048, 113);  // angle_approach
                    mem_w32(rec + 0x20, (u32)tilt_x_new);
                    s32 tilt_z_new = mem_s32(rec + 0x28);
                    angle_approach(&tilt_z_new, abs_i(mem_s32(rec + 0x28)) < 1024 ? 0 : 2048, 113);
                    mem_w32(rec + 0x28, (u32)tilt_z_new);
                }
            }
        }
        if (!(mem_u16(rec + 0x10) & 6))
            continue;
        Vec3 step;
        vec_from_angle(mem_s32(rec + 0x2C), mem_f32(rec + 0x30), &step);
        mem_wf32(rec + 0x14, mem_f32(rec + 0x14) + step.x);
        f32 z = mem_f32(rec + 0x1C) + step.z;
        f32 speed = mem_f32(rec + 0x30) + mem_f32(rec + 0x34);
        f32 y = mem_f32(rec + 0x18) + mem_f32(rec + 0x38);
        mem_wf32(rec + 0x1C, z);
        mem_wf32(rec + 0x30, speed);
        mem_wf32(rec + 0x18, y);
        if ((f64)speed <= 1.0)
            mem_wf32(rec + 0x30, 1.0f);
        f32 vertical_speed = mem_f32(rec + 0x38) + mem_f32(rec + 0x3C);
        mem_wf32(rec + 0x38, vertical_speed);
        if ((f64)vertical_speed <= 1.0)
            mem_wf32(rec + 0x38, 1.0f);
    }
}

}  // namespace vpw2
