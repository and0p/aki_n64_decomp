// vp_ladder.cpp: see README.md. Ported by difference from src/nomercy/nm_ladder.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80150738: the frame of the four loose objects (64-byte records at 0x8016BF10: +0x00 / +0x04
// / +0x08 cleared to -1 on removal, +0x0C a settle count, +0x10 flags, +0x14 / +0x18 / +0x1C pos,
// +0x20 / +0x28 two tilt angles, +0x2C heading, +0x30 / +0x34 speed and its change, +0x38 / +0x3C
// vertical speed and its change). Flying (0x01): the heading turns by the speed change, y moves by
// the vertical speed; below the floor (4.0, 94.0 with flag 0x08) it lands (flag 0x10, vertical speed
// -1): when both tilts are flat (0 or 0x800) the settle count runs (below 15 the speed change
// decays by 1 / (15 - count), at 21 the object is removed), else the tilts turn toward flat by 113.
// Moving (0x02 / 0x04): pos moves by the heading at the speed and the vertical speed; both speeds
// grow by their changes, held at least 1.0.
// No Mercy: objects_wrestler_contact (0x801442F8), wrongly paired: this is the object physics
// (No Mercy's objects_update, 0x80140A84, which it resembles in its fly / bounce / move parts only).
void objects_wrestler_contact() {
    for (s32 i = 0; i < 4; i++) {
        u32 o = 0x8016BF10 + 64u * (u32)i;
        u16 fl = mem_u16(o + 0x10);
        if (fl == 0)
            continue;
        if (fl & 1) {
            s32 a = angle_add(mem_s32(o + 0x2C), (s32)mem_f32(o + 0x34));  // ? the speed change taken as a turn
            f32 y = mem_f32(o + 0x18) + mem_f32(o + 0x38);
            f32 vy = mem_f32(o + 0x38) + mem_f32(o + 0x3C);
            fl = mem_u16(o + 0x10);
            mem_w32(o + 0x2C, (u32)a);
            mem_wf32(o + 0x18, y);
            mem_wf32(o + 0x38, vy);
            f32 floor_y = (fl & 8) ? 94.0f : 4.0f;
            if (mem_f32(o + 0x18) < floor_y) {
                mem_w16(o + 0x10, (u16)(fl | 0x10));
                mem_wf32(o + 0x18, floor_y);
                mem_wf32(o + 0x38, -1.0f);
                s32 tx = mem_s32(o + 0x20);
                s32 tz = mem_s32(o + 0x28);
                if ((tx == 0 || tx == 0x800) && (tz == 0 || tz == 0x800)) {
                    s32 c = mem_s32(o + 0x0C);
                    if (!(c < 21)) {
                        mem_w32(o + 0x00, (u32)-1);
                        mem_w32(o + 0x04, (u32)-1);
                        mem_w32(o + 0x08, (u32)-1);
                        mem_w16(o + 0x10, 0);
                    } else if (c < 15) {
                        f32 s = mem_f32(o + 0x34);
                        mem_wf32(o + 0x34, s - s / (f32)(15 - c));
                    }
                    mem_w32(o + 0x0C, (u32)(mem_s32(o + 0x0C) + 1));
                } else {
                    // The original passes the record's words; here through a local, written back.
                    s32 ax = mem_s32(o + 0x20);
                    func_8013F5E4(&ax, abs_i(mem_s32(o + 0x20)) < 1024 ? 0 : 2048, 113);  // angle_approach
                    mem_w32(o + 0x20, (u32)ax);
                    s32 az = mem_s32(o + 0x28);
                    func_8013F5E4(&az, abs_i(mem_s32(o + 0x28)) < 1024 ? 0 : 2048, 113);
                    mem_w32(o + 0x28, (u32)az);
                }
            }
        }
        if (!(mem_u16(o + 0x10) & 6))
            continue;
        Vec3 d;
        vec_from_angle(mem_s32(o + 0x2C), mem_f32(o + 0x30), &d);
        mem_wf32(o + 0x14, mem_f32(o + 0x14) + d.x);
        f32 z = mem_f32(o + 0x1C) + d.z;
        f32 sp = mem_f32(o + 0x30) + mem_f32(o + 0x34);
        f32 y = mem_f32(o + 0x18) + mem_f32(o + 0x38);
        mem_wf32(o + 0x1C, z);
        mem_wf32(o + 0x30, sp);
        mem_wf32(o + 0x18, y);
        if ((f64)sp <= 1.0)
            mem_wf32(o + 0x30, 1.0f);
        f32 vy = mem_f32(o + 0x38) + mem_f32(o + 0x3C);
        mem_wf32(o + 0x38, vy);
        if ((f64)vy <= 1.0)
            mem_wf32(o + 0x38, 1.0f);
    }
}

}  // namespace vpw2
