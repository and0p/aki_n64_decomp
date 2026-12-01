// vp_camera_preset.cpp: see README.md. Ported by difference from src/nomercy/nm_camera_preset.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// The bearing wrap into [0, 2 pi] that camera_preset inlines at each use (No Mercy calls angle_wrap_f). No N64
// address of its own: 2 pi off in double while above 2 pi, 2 pi on while below 0, rounding to f32 after each
// step (the copies of 2 pi at 0x80154AF0 / 0x80154AF8 / 0x80154B08 / ... are all 6.283185307179586).
static f32 camera_preset_wrap(f32 a) {
    f64 d = (f64)a;
    while (6.283185307179586 < d) {
        d = d - 6.283185307179586;
        a = (f32)d;
        d = (f64)a;
    }
    if (a < 0.0f) {
        d = (f64)a;
        for (;;) {
            d = d + 6.283185307179586;
            a = (f32)d;
            if (!(a < 0.0f))
                break;
            d = (f64)a;
        }
    }
    return a;
}

// N64 0x800F270C: the close-up camera. `word`: bits 0-5 the preset, 0x40 forces a new preset (a cut), 0x80 snaps
// instead of easing, bits 8-15 the slot + 1 (signed byte); `slots` the two slots in play.
//  1. The look-at point: the slot's joint-0 point (z negated) or the origin; presets below 32 (unless the HUD is
//     held, 0x8016C010) pulled toward the two wrestlers' midpoint by their xz distance (capped at 200, x 0.005).
//  2. The eye's current bearing round the look-at point (func_80004228, wrapped).
//  3. A new preset: 26 / 30 become a random 20-25, 20 / 23 become 26 one time in five; 31 / 32 aim from the
//     current bearing (A_PRESET_CLOSE when the two are over 100 apart in height and the slot is inside the LOD
//     range); others a side by A_SIDE_INDEX (quarter turns less the slot's yaw), stepping it, and a random zoom.
//  4. Distance / height by preset, then: 22 / 25 lift the eye 50 near the look-at height; 31 (close: 200
//     closer, height 100, look +50) and 32 orbit a degree a frame, look +20; 33 from the slot's facing (with a
//     per-slot offset angle and look-at x unless func_8001E6FC() is 4), look +20, height + model y; 34 the
//     facing + 30 degrees, look +40; 35 the facing; 36 a fixed shot (0, 200, -1250, angle 0 when
//     func_8001E6FC() is 4, else per-slot tables).
//  5. With func_8001E6FC() == 4 the bearing is 0. Else it eases halfway to the target (or jumps with 0x80);
//     presets below 32 lift the eye 250 (under 120) with a wrestler outside the LOD range and take a fixed
//     floor angle with one grounded at z >= 280; presets 32 and up (not 33 / 36) take angle 0 for a grounded
//     slot at z >= 280 or in a g_match_type 0x20000 match.
//  6. The eye from bearing and distance; the six values eased a tenth a frame (or snapped) and handed to the
//     camera block with both z negated.
// No Mercy: camera_preset (0x800E4B60). The wrap, the six eases (camera_smooth) and camera_set are inline; the
// atan2 is func_80004228. The side choice has no ring-arena check (No Mercy forces side 2 / angle 0 outside
// ring arenas). Presets 33 and 36 take per-slot tables indexed by slot - (g_match_type 0x400 ? 0 : 1) unless
// func_8001E6FC() is 4 (new); func_8001E6FC() == 4 also zeroes the bearing and skips step 5's easing and
// adjustments (new). Presets 33 / 36 skip the 32-and-up floor / match-type test (new); the match-type bit is
// 0x20000 (No Mercy 0x10000). The model blocks are read from RAM, 2480 bytes a slot. Addresses differ throughout.
void camera_preset(s16 word, u16 *slots) {
    const u32 A_JOINT0 = 0x8015D7B0;         // f32[4][5]: each slot's joint-0 point (No Mercy 0x80158EC0)
    const u32 A_CAM_ANGLE = 0x8015D798;      // f32: the preset's target bearing (No Mercy 0x80158EA8)
    const u32 A_CAM_ZOOM = 0x8015D908;       // f32: the zoom (No Mercy 0x80159018)
    const u32 A_CAM_CUR = 0x8015D914;        // f32[6]: the camera now: eye x, y, z, look-at x, y, z (No Mercy 0x80159024)
    const u32 A_CAM_TARGET = 0x8015D92C;     // f32[6]: the camera wanted (No Mercy 0x8015903C)
    const u32 A_CAM_OUT = 0x8015D948;        // f32[6]: the copy of A_CAM_CUR (No Mercy 0x80159058)
    const u32 A_CAM_PARAMS = 0x8015D8E4;     // f32[6]: the camera block, z negated (No Mercy's camera_set target)
    const u32 A_HUD_HELD = 0x8016C010;       // s16: the match HUD held (No Mercy A_FALL_OVER 0x801594D0)
    const u32 A_PRESET_ASKED = 0x80152128;   // s16: the preset asked for last (No Mercy 0x80144CDC)
    const u32 A_PRESET = 0x8015212A;         // s16: the preset in use (No Mercy 0x80144CDE)
    const u32 A_PRESET_CLOSE = 0x8015212C;   // s16: presets 31 / 32 close flag (No Mercy 0x80144CE0)
    const u32 A_SIDE_INDEX = 0x8015212E;     // u16 0-3 (No Mercy 0x80144CE2)
    const u32 A_SIDE_QUARTERS = 0x80152124;  // u8[4]: quarter turns by A_SIDE_INDEX (No Mercy 0x80144CD8)
    const u32 A_FLOOR_ANGLES = 0x80152104;   // f32[4] by A_SIDE_INDEX, radians (No Mercy 0x80144CB8)
    const u32 A_ZOOMS = 0x80152114;          // f32[3]: -5, ... (No Mercy 0x80144CC8)
    const u32 A_PRESET_DIST = 0x80152048;    // s16 by preset (No Mercy 0x80144C38)
    const u32 A_PRESET_HEIGHT = 0x8015206C;  // s16 by preset (No Mercy 0x80144C5C)
    const u32 A_33_ANGLE = 0x801520B8;       // f32[] degrees by slot index: preset 33's bearing offset (first 15.0)
    const u32 A_33_LOOK_X = 0x801520C8;      // s16[] by slot index: preset 33's look-at x offset
    const u32 A_36_ANGLE = 0x801520D0;       // f32[] degrees by slot index: preset 36's bearing (first -45.0)
    const u32 A_36_LOOK_X = 0x801520E0;      // s16[] by slot index: preset 36's look-at x
    const u32 A_36_LOOK_Z = 0x801520E8;      // s16[] by slot index: preset 36's look-at z
    const u32 A_NO_ZOOM = 0x800A44A0;        // s8: nonzero skips the random zoom (No Mercy 0x800A98C0)
    const u32 A_MODEL_TRANS_Y = 0x8009D630;  // f32: model block translation.y, 2480 bytes a slot (No Mercy g_models)
    const u32 A_MODEL_YAW = 0x8009D698;      // f32: model block yaw (degrees), 2480 bytes a slot (No Mercy g_models)
    const f64 kDegToRad = 0.017453292519943295;  // 0x80154B00 / 0x80154B60 / 0x80154B80 / ...

    s32 code = word;                      // s3
    s32 slot = (s32)(s8)(code >> 8) - 1;  // s0: sll 16 / sra 24, - 1 (unchecked below except in step 1)
    s32 preset = code & 0x3F;             // s2
    f32 look_x, look_y, look_z;           // f28, f22, f30
    f32 dist, height;                     // f26, f24
    f32 ang;                              // f20

    // 1. the look-at point
    if ((u32)slot < 4) {
        u32 j = A_JOINT0 + 20u * (u32)slot;
        f32 z = mem_f32(j + 8);
        look_x = mem_f32(j);
        look_y = mem_f32(j + 4);
        look_z = -z;
    } else {
        look_y = 0.0f;
        look_x = look_y;
        look_z = look_y;
    }
    if (mem_s16(A_HUD_HELD) == 0 && preset < 32) {
        u32 a = A_JOINT0 + 20u * slots[0], b = A_JOINT0 + 20u * slots[1];
        f32 dx = mem_f32(a) - mem_f32(b);
        f32 dz = mem_f32(a + 8) - mem_f32(b + 8);
        dx = dx * dx;
        dz = dz * dz;
        f32 d = sqrtf_n64(dx + dz);
        if (200.0f < d)
            d = 200.0f;
        d = (f32)((f64)d * 0.005);         // 0x80154AD8
        f64 keep = 1.0 - (f64)d;           // 0x80154AE0
        f64 half = (f64)d * 0.5;           // 0x80154AE8
        f64 kx = (f64)look_x * keep;
        f64 ky = (f64)look_y * keep;
        f64 kz = (f64)look_z * keep;
        f64 mx = (f64)(mem_f32(a) + mem_f32(b)) * half;
        f64 my = (f64)(mem_f32(a + 4) + mem_f32(b + 4)) * half;
        f64 mz = (f64)(-(mem_f32(a + 8) + mem_f32(b + 8))) * half;
        look_x = (f32)(kx + mx);
        look_y = (f32)(ky + my);
        look_z = (f32)(kz + mz);
    }

    // 2. the eye's current bearing round the look-at point
    ang = camera_preset_wrap(func_80004228(mem_f32(A_CAM_CUR + 0x0) - mem_f32(A_CAM_CUR + 0xC),
                                           mem_f32(A_CAM_CUR + 0x8) - mem_f32(A_CAM_CUR + 0x14)));

    // 3. a new preset
    if (mem_s16(A_PRESET_ASKED) != preset || (code & 0x40)) {
        mem_w16(A_PRESET_ASKED, (u16)preset);
        mem_w16(A_PRESET, (u16)preset);
        if (preset == 0x1A || preset == 0x1E)
            mem_w16(A_PRESET, (u16)((s32)rng_main() % 6 + 20));  // 20-25
        s16 p = mem_s16(A_PRESET);
        if (p == 0x14 || p == 0x17) {
            if ((s32)rng_main() % 5 == 0)
                mem_w16(A_PRESET, 26);
        }
        if ((u32)((s32)mem_u16(A_PRESET) - 31) < 2u) {
            // 31 / 32: aim from where the camera is now
            mem_wf32(A_CAM_ANGLE, ang);
            u32 a = A_JOINT0 + 20u * slots[0], b = A_JOINT0 + 20u * slots[1];
            u16 close = 0;
            if (100.0f < absf_b(mem_f32(a + 4) - mem_f32(b + 4))) {
                u32 j = A_JOINT0 + 20u * (u32)slot;  // the original does not check the slot
                if ((s16)camera_distance_lod(mem_f32(j), mem_f32(j + 8)) != 0)  // sll 16 / beq
                    close = 1;
            }
            mem_w16(A_PRESET_CLOSE, close);
        } else {
            // a side by A_SIDE_INDEX: quarter turns off the slot's yaw
            u32 q = mem_u8(A_SIDE_QUARTERS + mem_u16(A_SIDE_INDEX));
            f32 t = (f32)(s32)(90 * q);
            t = t - mem_f32(A_MODEL_YAW + 2480u * (u32)slot);
            f32 a = camera_preset_wrap((f32)((f64)t * kDegToRad));
            u16 idx = mem_u16(A_SIDE_INDEX);
            mem_wf32(A_CAM_ANGLE, a);
            mem_w16(A_SIDE_INDEX, (u16)((idx + 1) & 3));
            if (mem_s16(A_HUD_HELD) == 0 && mem_s8(A_NO_ZOOM) == 0) {
                s32 i = (s32)rng_main() % 3;
                mem_wf32(A_CAM_ZOOM, mem_f32(A_ZOOMS + 4u * (u32)i));
            }
        }
    }

    // 4. distance / height by preset, then the preset's own adjustments
    {
        s16 p = mem_s16(A_PRESET);
        u32 off = (u32)(2 * (s32)p);
        dist = (f32)mem_s16(A_PRESET_DIST + off);
        height = (f32)mem_s16(A_PRESET_HEIGHT + off);
        switch (p) {  // jump table 0x80154B18, presets 22-36: 22, 25, 31, 32, 33, 34, 35, 36; others none
        case 22:
        case 25:
            // the low shots: the eye 50 higher when it is within 50 of the look-at height
            if ((f64)absf_b(height - look_y) < 50.0)  // 0x80154B58
                height = (f32)((f64)height + 50.0);
            break;
        case 31:
            if (mem_s16(A_PRESET_CLOSE) != 0) {
                dist = dist - 200.0f;
                height = 100.0f;
                look_y = look_y + 50.0f;
            }
            [[fallthrough]];
        case 32: {
            // orbit: one degree a frame (0x80154B60)
            f64 t = (f64)mem_f32(A_CAM_ANGLE) + kDegToRad;
            look_y = look_y + 20.0f;
            mem_wf32(A_CAM_ANGLE, camera_preset_wrap((f32)t));
            break;
        }
        case 33: {
            // from the slot's facing, look +20, the eye raised by its model height
            if ((s16)func_8001E6FC() == 4) {
                f64 t = (f64)(-mem_f32(A_MODEL_YAW + 2480u * (u32)slot)) * kDegToRad;  // 0x80154B98
                mem_wf32(A_CAM_ANGLE, camera_preset_wrap((f32)t));
            } else {
                s32 i = slot - ((g_match_type & 0x400) == 0);  // ? a per-slot table index (slot - 1 without 0x400)
                f32 t = mem_f32(A_33_ANGLE + 4u * (u32)i) - mem_f32(A_MODEL_YAW + 2480u * (u32)slot);
                f32 a = camera_preset_wrap((f32)((f64)t * kDegToRad));  // 0x80154BB0
                mem_wf32(A_CAM_ANGLE, a);
                look_x = look_x + (f32)mem_s16(A_33_LOOK_X + 2u * (u32)i);
            }
            look_y = look_y + 20.0f;
            height = height + mem_f32(A_MODEL_TRANS_Y + 2480u * (u32)slot);
            break;
        }
        case 34: {
            // the slot's facing + 30 degrees (0x80154B78), look +40
            f64 t = ((f64)(-mem_f32(A_MODEL_YAW + 2480u * (u32)slot)) + 30.0) * kDegToRad;
            look_y = look_y + 40.0f;
            mem_wf32(A_CAM_ANGLE, camera_preset_wrap((f32)t));
            break;
        }
        case 35: {
            f64 t = (f64)(-mem_f32(A_MODEL_YAW + 2480u * (u32)slot)) * kDegToRad;  // 0x80154BC8
            mem_wf32(A_CAM_ANGLE, camera_preset_wrap((f32)t));
            break;
        }
        case 36:
            // a fixed shot, look-at height 200
            if ((s16)func_8001E6FC() == 4) {
                look_z = -1250.0f;  // 0xC49C4000
                look_x = 0.0f;
                mem_w32(A_CAM_ANGLE, 0);
            } else {
                s32 i = slot - ((g_match_type & 0x400) == 0);  // ? a per-slot table index (slot - 1 without 0x400)
                f64 t = (f64)mem_f32(A_36_ANGLE + 4u * (u32)i) * kDegToRad;  // 0x80154BE0, not wrapped
                look_x = (f32)mem_s16(A_36_LOOK_X + 2u * (u32)i);
                look_z = (f32)mem_s16(A_36_LOOK_Z + 2u * (u32)i);
                mem_wf32(A_CAM_ANGLE, (f32)t);
            }
            look_y = 200.0f;
            break;
        default:
            break;
        }
    }

    if ((s16)func_8001E6FC() == 4) {
        ang = 0.0f;  // no easing and no floor / outside adjustments
    } else {
        // 5. the bearing toward the target angle
        if (!(code & 0x80)) {
            f32 d = mem_f32(A_CAM_ANGLE) - ang;
            f64 dd = (f64)d;
            if (3.141592653589793 < dd)             // 0x80154BE8
                d = (f32)(dd - 6.283185307179586);  // 0x80154BF0
            else if (dd < -3.141592653589793)       // 0x80154BF8
                d = (f32)(dd + 6.283185307179586);  // 0x80154C00
            ang = (f32)((f64)ang + (f64)d * 0.5);   // 0x80154C08
        } else {
            ang = mem_f32(A_CAM_ANGLE);
        }

        // wrestlers outside the LOD range / on the floor
        if (preset < 32) {
            u32 a = A_JOINT0 + 20u * slots[0];
            bool out = (s16)camera_distance_lod(mem_f32(a), mem_f32(a + 8)) == 0;  // sll 16 / beq
            if (!out) {
                u32 b = A_JOINT0 + 20u * slots[1];
                out = (s16)camera_distance_lod(mem_f32(b), mem_f32(b + 8)) == 0;  // sll 16 / bne
            }
            if (out && (f64)height < 120.0)          // 0x80154C10
                height = (f32)((f64)height + 250.0);  // 0x80154C18
            u16 sa = slots[0];
            bool floor = false;
            if (mem_f32(A_MODEL_TRANS_Y + 2480u * sa) == 0.0f &&
                280.0 <= (f64)mem_f32(A_JOINT0 + 20u * sa + 8))  // 0x80154C20
                floor = true;
            else {
                u16 sb = slots[1];
                if (mem_f32(A_MODEL_TRANS_Y + 2480u * sb) == 0.0f &&
                    280.0 <= (f64)mem_f32(A_JOINT0 + 20u * sb + 8))  // 0x80154C28
                    floor = true;
            }
            if (floor)
                ang = mem_f32(A_FLOOR_ANGLES + 4u * mem_u16(A_SIDE_INDEX));
        } else {
            s16 p = mem_s16(A_PRESET);
            if (p != 0x21 && p != 0x24) {
                if (mem_f32(A_MODEL_TRANS_Y + 2480u * (u32)slot) == 0.0f &&
                    280.0 <= (f64)mem_f32(A_JOINT0 + 20u * (u32)slot + 8))  // 0x80154C30
                    ang = 0.0f;
                if (g_match_type & 0x20000)
                    ang = 0.0f;
            }
        }
    }

    // 6. the eye, then ease (or snap) and hand the camera over
    f32 s = sinf_n64(ang);
    f32 eye_x = look_x + dist * s;
    f32 c = cosf_n64(ang);
    f32 eye_z = look_z + dist * c;
    mem_wf32(A_CAM_TARGET + 0x4, height);
    mem_wf32(A_CAM_TARGET + 0xC, look_x);
    mem_wf32(A_CAM_TARGET + 0x10, look_y);
    mem_wf32(A_CAM_TARGET + 0x14, look_z);
    mem_wf32(A_CAM_TARGET + 0x0, eye_x);
    mem_wf32(A_CAM_TARGET + 0x8, eye_z);
    if (!(code & 0x80)) {
        // Inline in the original (No Mercy calls camera_smooth six times): each current value moves a tenth of
        // the way to its target (doubles 0x80154C38-0x80154C60, all 0.1); under a 0.1 step it snaps to it.
        for (u32 i = 0; i < 6; i++) {
            u32 cur = A_CAM_CUR + 4u * i, goal = A_CAM_TARGET + 4u * i;
            f32 step = (f32)((f64)(mem_f32(cur) - mem_f32(goal)) * 0.1);
            if (0.1 <= (f64)absf_b(step))
                mem_wf32(cur, mem_f32(cur) - step);
            else
                mem_wf32(cur, mem_f32(goal));
        }
    } else {
        mem_wf32(A_CAM_CUR + 0x0, eye_x);
        mem_wf32(A_CAM_CUR + 0x4, height);
        mem_wf32(A_CAM_CUR + 0x8, eye_z);
        mem_wf32(A_CAM_CUR + 0xC, look_x);
        mem_wf32(A_CAM_CUR + 0x10, look_y);
        mem_wf32(A_CAM_CUR + 0x14, look_z);
    }
    // Inline in the original (No Mercy: the copy to 0x80159058 and camera_set): the current block is copied to
    // A_CAM_OUT and into the camera block with both z negated.
    f32 ex = mem_f32(A_CAM_CUR + 0x0), ey = mem_f32(A_CAM_CUR + 0x4), ez = mem_f32(A_CAM_CUR + 0x8);
    f32 lx = mem_f32(A_CAM_CUR + 0xC), ly = mem_f32(A_CAM_CUR + 0x10);
    mem_wf32(A_CAM_OUT + 0x0, ex);
    f32 lz = mem_f32(A_CAM_CUR + 0x14);
    mem_wf32(A_CAM_OUT + 0x8, ez);
    mem_wf32(A_CAM_OUT + 0x4, ey);
    mem_wf32(A_CAM_OUT + 0xC, lx);
    mem_wf32(A_CAM_OUT + 0x10, ly);
    mem_wf32(A_CAM_PARAMS + 0x4, ey);
    mem_wf32(A_CAM_PARAMS + 0xC, lx);
    mem_wf32(A_CAM_PARAMS + 0x10, ly);
    mem_wf32(A_CAM_PARAMS + 0x8, -ez);
    mem_wf32(A_CAM_OUT + 0x14, lz);
    mem_wf32(A_CAM_PARAMS + 0x0, mem_f32(A_CAM_OUT + 0x0));
    mem_wf32(A_CAM_PARAMS + 0x14, -lz);
}

}  // namespace vpw2
