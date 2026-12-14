// wm_camera_preset.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_camera_preset.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// The slot points the match camera reads (No Mercy A_SLOT_POINTS: x, y, z of each slot's model, 20 bytes a slot),
// filled by camera_update. The original indexes the table with whatever slot it has, in range or not.
// static: No Mercy's nm_camera_preset.cpp keeps the same helper (joint0) file-local; it has no N64 address.
static inline u32 cam_slot_point(s32 slot) { return A_SLOT_POINTS + 20u * (u32)slot; }

// A slot's model block float at `off` (A_MODELS, 2480 bytes a slot: +0x78 the yaw in degrees, +0x10 the
// translation y), read with no range check as the original does.
// static: No Mercy's file keeps model_yaw / model_y file-local; no N64 address.
static inline f32 cam_model_f32(s32 slot, u32 off) { return mem_f32(A_MODELS + 2480u * (u32)slot + off); }

// Wraps a radian angle into [0, 2pi]: subtract 2pi while above it, add 2pi while below 0, each step through f64
// and back to f32. No Mercy calls angle_wrap_f for this; WrestleMania 2000 has the loop inlined at each use (the 2pi
// constants are 0x8014F5C0 .. 0x8014F690, all 6.283185307179586).
// static: written once here for the inlined copies; no N64 address.
static f32 cam_angle_wrap(f32 angle) {
    while (6.283185307179586 < (f64)angle)
        angle = (f32)((f64)angle - 6.283185307179586);
    while (angle < 0.0f)
        angle = (f32)((f64)angle + 6.283185307179586);
    return angle;
}

// N64 0x800ED464: the close-up camera. `word` is the camera request (0x80166E62): bits 0-5 the preset, 0x40 forces
// a new preset (a cut), 0x80 snaps instead of easing, bits 8-15 the slot + 1 the close-up is about (as a signed
// byte). `slots` the two slots in play (camera_update's stack list).
// No Mercy: camera_preset (0x800E4B60). What differs:
// - camera_smooth and camera_set are inlined, as is the angle wrap.
// - No arena test after the side step (No Mercy forces side 2 / angle 0 outside ring arenas).
// - The presets >= 32 zero the angle in a g_match_type 0x20000 match (No Mercy's cage bit is its own).
// - Model blocks 2480 bytes a slot.
// The steps:
// - The look-at point: the slot's point (z negated), or the origin; presets below 32 (with no result shown) pull it
//   toward the two wrestlers' midpoint by their xz distance (capped at 200, x 0.005).
// - The current yaw of the eye round the look-at point (atan2 of the current camera, wrapped).
// - A new preset (a different one, or 0x40): 26 / 30 become a random 20-25, 20 / 23 become 26 one time in five;
//   31 / 32 aim from the current yaw and set the close flag 0x8014CCF0; any other aims from the side
//   0x8014CCE8[side index] x 90 degrees less the slot's yaw, steps the side index and, with no result shown and the
//   HUD shown, picks a random zoom -5 / 0 / 5 (0x8014CCD8) for the roll goal.
// - Distance / height from the tables 0x8014CC48 / 0x8014CC6C by preset, then per preset (22-36) as No Mercy's.
// - The yaw eases half way to the target angle (the short way round), or jumps with 0x80.
// - Presets below 32: the eye 250 higher (when under 120) if either wrestler is outside the ring; the fixed angle
//   0x8014CCC8[side index] if either is at floor height at z >= 280. Presets 32 and up: angle 0 if the slot is at
//   floor height at z >= 280, or in a match type 0x20000 match.
// - The eye from the angle and distance; the six values eased a tenth (snapping under 0.1) or snapped (0x80), copied
//   to 0x801588B8 and into the view block.
void camera_preset(s16 word, u16 *slots) {
    s32 request = word;                      // s3
    s32 slot = (s32)(s8)(request >> 8) - 1;  // s1: sll 16 / sra 24, minus 1
    s32 preset = request & cam_request::Preset;  // s2
    f32 look_x, look_y, look_z;           // f28, f22, f30
    f32 dist, height;                     // f26, f24
    f32 yaw;                              // f20

    // the look-at point
    if ((u32)slot < 4) {
        u32 point = cam_slot_point(slot);
        f32 z = mem_f32(point + 8);
        look_x = mem_f32(point);
        look_y = mem_f32(point + 4);
        look_z = -z;
    } else {
        look_y = 0.0f;
        look_x = look_y;
        look_z = look_y;
    }
    if (mem_s16(A_RESULT_SHOWN) == 0 && preset < 32) {
        u32 a = cam_slot_point(slots[0]), b = cam_slot_point(slots[1]);
        f32 dx = mem_f32(a) - mem_f32(b);
        f32 dz = mem_f32(a + 8) - mem_f32(b + 8);
        dx = dx * dx;
        dz = dz * dz;
        f32 pull = sqrtf_n64(dx + dz);
        if (200.0f < pull)
            pull = 200.0f;
        pull = (f32)((f64)pull * 0.005);  // 0x8014F5A8
        f64 keep = 1.0 - (f64)pull;       // 0x8014F5B0
        f64 half = (f64)pull * 0.5;       // 0x8014F5B8
        f64 kept_x = (f64)look_x * keep;
        f64 kept_y = (f64)look_y * keep;
        f64 kept_z = (f64)look_z * keep;
        f64 mid_x = (f64)(mem_f32(a) + mem_f32(b)) * half;
        f64 mid_y = (f64)(mem_f32(a + 4) + mem_f32(b + 4)) * half;
        f64 mid_z = (f64)(-(mem_f32(a + 8) + mem_f32(b + 8))) * half;
        look_x = (f32)(kept_x + mid_x);
        look_y = (f32)(kept_y + mid_y);
        look_z = (f32)(kept_z + mid_z);
    }

    // the current yaw of the eye round the look-at point (atan2f_n64: atan2, No Mercy atan2f_n64)
    yaw = cam_angle_wrap(atan2f_n64(mem_f32(A_CAM_CUR) - mem_f32(A_CAM_CUR + 12),
                                       mem_f32(A_CAM_CUR + 8) - mem_f32(A_CAM_CUR + 20)));

    // a new preset
    if (mem_s16(0x8014CCEC) != preset || (request & 0x40)) {  // the preset asked for last (No Mercy A_PRESET_ASKED)
        mem_w16(0x8014CCEC, (u16)preset);
        mem_w16(0x8014CCEE, (u16)preset);  // the preset in use (No Mercy A_PRESET)
        if (preset == 0x1A || preset == 0x1E)
            mem_w16(0x8014CCEE, (u16)((s32)rng_main() % 6 + 20));  // 20-25
        s16 chosen = mem_s16(0x8014CCEE);
        if (chosen == 0x14 || chosen == 0x17) {
            if ((s32)rng_main() % 5 == 0)
                mem_w16(0x8014CCEE, 26);
        }
        if ((u32)((s32)mem_u16(0x8014CCEE) - 31) < 2u) {
            // 31 / 32: aim from where the camera is now
            mem_wf32(0x80158708, yaw);  // the preset's target angle (No Mercy A_CAM_ANGLE)
            u32 a = cam_slot_point(slots[0]), b = cam_slot_point(slots[1]);
            u16 close = 0;
            if (100.0f < absf_b(mem_f32(a + 4) - mem_f32(b + 4))) {
                u32 point = cam_slot_point((s16)slot);
                if ((s16)point_in_ring_area(mem_f32(point), mem_f32(point + 8)) != 0)  // sll 16 / beq
                    close = 1;
            }
            mem_w16(0x8014CCF0, close);  // No Mercy A_PRESET_CLOSE
        } else {
            // a side by the side index (0x8014CCF2): quarter turns (0x8014CCE8) off the slot's yaw
            u32 quarters = mem_u8(0x8014CCE8 + mem_u16(0x8014CCF2));
            f32 side_angle = (f32)(s32)(90 * quarters);
            side_angle = side_angle - cam_model_f32((s16)slot, 0x78);
            mem_wf32(0x80158708, cam_angle_wrap((f32)((f64)side_angle * 0.017453292519943295)));  // 0x8014F5D0
            mem_w16(0x8014CCF2, (u16)((mem_u16(0x8014CCF2) + 1) & 3));
            if (mem_s16(A_RESULT_SHOWN) == 0 && mem_s8(A_HUD_HIDDEN) == 0) {
                s32 zoom_index = (s32)rng_main() % 3;
                mem_wf32(A_CAM_ROLL_GOAL, mem_f32(0x8014CCD8 + 4u * (u32)zoom_index));  // -5, 0, 5
            }
        }
    }

    // distance / height by preset, then the preset's own adjustments
    {
        s16 chosen = mem_s16(0x8014CCEE);
        u32 table_offset = (u32)(2 * (s32)chosen);
        dist = (f32)mem_s16(0x8014CC48 + table_offset);    // No Mercy A_PRESET_DIST
        height = (f32)mem_s16(0x8014CC6C + table_offset);  // No Mercy A_PRESET_HEIGHT
        switch (chosen) {  // jump table 0x8014F5E8, presets 22-36; others no adjustment
        case 22:
        case 25:
            // the low shots: the eye 50 higher when it is within 50 of the look-at height
            if ((f64)absf_b(height - look_y) < 50.0)  // 0x8014F628
                height = (f32)((f64)height + 50.0);
            break;
        case 31:
            if (mem_s16(0x8014CCF0) != 0) {
                dist = dist - 200.0f;
                height = 100.0f;
                look_y = look_y + 50.0f;
            }
            [[fallthrough]];
        case 32: {
            // orbit: one degree a frame (0x8014F630)
            f32 orbit = (f32)((f64)mem_f32(0x80158708) + 0.017453292519943295);
            look_y = look_y + 20.0f;
            mem_wf32(0x80158708, cam_angle_wrap(orbit));
            break;
        }
        case 33: {
            // from the slot's facing, the eye raised by its model's height
            f32 back_angle = cam_angle_wrap(
                (f32)((f64)(-cam_model_f32((s16)slot, 0x78)) * 0.017453292519943295));  // 0x8014F668
            look_y = look_y + 20.0f;
            mem_wf32(0x80158708, back_angle);
            height = height + cam_model_f32((s16)slot, 0x10);
            break;
        }
        case 34: {
            // the slot's facing + 30 degrees (0x8014F648, 0x8014F650)
            f32 angle = (f32)(((f64)(-cam_model_f32((s16)slot, 0x78)) + 30.0) * 0.017453292519943295);
            look_y = look_y + 40.0f;
            mem_wf32(0x80158708, cam_angle_wrap(angle));
            break;
        }
        case 35: {
            f32 angle = (f32)((f64)(-cam_model_f32((s16)slot, 0x78)) * 0.017453292519943295);  // 0x8014F680
            mem_wf32(0x80158708, cam_angle_wrap(angle));
            break;
        }
        case 36:
            // a fixed shot: look-at (0, 200, -1250 (0xC49C4000)), angle 0
            look_y = 200.0f;
            look_z = -1250.0f;
            look_x = 0.0f;
            mem_w32(0x80158708, 0);
            break;
        default:
            break;
        }
    }

    // the yaw toward the target angle
    if (!(request & cam_request::Snap)) {
        f32 turn = mem_f32(0x80158708) - yaw;
        f64 turn_f64 = (f64)turn;
        if (3.141592653589793 < turn_f64)                // 0x8014F698
            turn = (f32)(turn_f64 - 6.283185307179586);  // 0x8014F6A0
        else if (turn_f64 < -3.141592653589793)          // 0x8014F6A8
            turn = (f32)(turn_f64 + 6.283185307179586);  // 0x8014F6B0
        yaw = (f32)((f64)yaw + (f64)turn * 0.5);          // 0x8014F6B8
    } else {
        yaw = mem_f32(0x80158708);
    }

    // wrestlers outside the ring / on the floor
    if (preset < 32) {
        u32 a = cam_slot_point(slots[0]);
        bool outside = (s16)point_in_ring_area(mem_f32(a), mem_f32(a + 8)) == 0;  // sll 16 / beq
        if (!outside) {
            u32 b = cam_slot_point(slots[1]);
            outside = (s16)point_in_ring_area(mem_f32(b), mem_f32(b + 8)) == 0;  // sll 16 / bne
        }
        if (outside && (f64)height < 120.0)          // 0x8014F6C0
            height = (f32)((f64)height + 250.0);  // 0x8014F6C8
        bool on_floor = false;
        if (cam_model_f32(slots[0], 0x10) == 0.0f && 280.0 <= (f64)mem_f32(cam_slot_point(slots[0]) + 8))  // 0x8014F6D0
            on_floor = true;
        else if (cam_model_f32(slots[1], 0x10) == 0.0f &&
                 280.0 <= (f64)mem_f32(cam_slot_point(slots[1]) + 8))  // 0x8014F6D8
            on_floor = true;
        if (on_floor)
            yaw = mem_f32(0x8014CCC8 + 4u * mem_u16(0x8014CCF2));  // fixed angles by side (No Mercy A_FLOOR_ANGLES)
    } else {
        if (cam_model_f32((s16)slot, 0x10) == 0.0f &&
            280.0 <= (f64)mem_f32(cam_slot_point((s16)slot) + 8))  // 0x8014F6E0
            yaw = 0.0f;
        if (g_match_type & match_type::Cage)
            yaw = 0.0f;
    }

    // the eye, then ease (or snap) and hand the camera over
    f32 sin_yaw = sinf_n64(yaw);
    f32 eye_x = look_x + dist * sin_yaw;
    f32 cos_yaw = cosf_n64(yaw);
    f32 eye_z = look_z + dist * cos_yaw;
    mem_wf32(A_CAM_GOAL + 4, height);
    mem_wf32(A_CAM_GOAL + 12, look_x);
    mem_wf32(A_CAM_GOAL + 16, look_y);
    mem_wf32(A_CAM_GOAL + 20, look_z);
    mem_wf32(A_CAM_GOAL + 0, eye_x);
    mem_wf32(A_CAM_GOAL + 8, eye_z);
    if (!(request & cam_request::Snap)) {
        // No Mercy's camera_smooth, inlined (unrolled six times; the 0.1s are 0x8014F6E8 .. 0x8014F710)
        for (u32 i = 0; i < 6; i++) {
            f32 step = (f32)((f64)(mem_f32(A_CAM_CUR + 4 * i) - mem_f32(A_CAM_GOAL + 4 * i)) * 0.1);
            if (0.1 <= (f64)absf_b(step))
                mem_wf32(A_CAM_CUR + 4 * i, mem_f32(A_CAM_CUR + 4 * i) - step);
            else
                mem_wf32(A_CAM_CUR + 4 * i, mem_f32(A_CAM_GOAL + 4 * i));
        }
    } else {
        mem_wf32(A_CAM_CUR + 0, eye_x);
        mem_wf32(A_CAM_CUR + 4, height);
        mem_wf32(A_CAM_CUR + 8, eye_z);
        mem_wf32(A_CAM_CUR + 12, look_x);
        mem_wf32(A_CAM_CUR + 16, look_y);
        mem_wf32(A_CAM_CUR + 20, look_z);
    }
    // The values copied to 0x801588B8 (No Mercy A_CAM_OUT) and camera_set(0x801588B8), inlined.
    for (u32 i = 0; i < 6; i++)
        mem_wf32(A_CAM_OUT + 4 * i, mem_f32(A_CAM_CUR + 4 * i));
    mem_wf32(A_CAM_VIEW_BLOCK + 4, mem_f32(A_CAM_OUT + 4));
    mem_wf32(A_CAM_VIEW_TARGET, mem_f32(A_CAM_OUT + 12));
    mem_wf32(A_CAM_VIEW_TARGET + 4, mem_f32(A_CAM_OUT + 16));
    mem_wf32(A_CAM_VIEW_BLOCK + 8, -mem_f32(A_CAM_OUT + 8));
    mem_wf32(A_CAM_VIEW_BLOCK, mem_f32(A_CAM_OUT));
    mem_wf32(A_CAM_VIEW_TARGET + 8, -mem_f32(A_CAM_OUT + 20));
}

}  // namespace wm2000
