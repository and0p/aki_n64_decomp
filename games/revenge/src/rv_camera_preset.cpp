// rv_camera_preset.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_camera_preset.cpp; checked
// against the machine code only.
#include "rv_funcs.h"

namespace revenge {

// Revenge inlines this wrap loop at every use (No Mercy calls angle_wrap_f, 0x800E284C); a static helper here, no
// N64 address of its own. Brings a radian angle into [0, 2pi]: subtract 2pi (in f64, rounded to f32 each pass) while
// above 2pi, then add 2pi while below 0.
static f32 camera_wrap_2pi(f32 angle) {
    while (6.283185307179586 < (f64)angle)
        angle = (f32)((f64)angle - 6.283185307179586);
    while (angle < 0.0f)
        angle = (f32)((f64)angle + 6.283185307179586);
    return angle;
}

// N64 0x8009C774: the close-up camera. `word` is camera_update's request word: bits 0-5 the preset, 0x40 forces a new
// preset (a cut), 0x80 snaps instead of easing, bits 8-15 the slot + 1 (a signed byte; anything outside 0-3 after the
// - 1 means no slot for the look-at point). `slots` the two slots in play.
// No Mercy: camera_preset (0x800E4B60). Differences:
// - The tables and globals move (presets 0x800E2FDC / 0x800E2FDE, close flag 0x800E2FE0, side index 0x800E2FE2,
//   target angle 0x800EB358).
// - The side shot has no arena test.
// - The random roll's HUD-hidden test calls match_hud_hidden; No Mercy reads match_draw's copy of it (0x800A98C0).
// - Preset 33 does not add the model height.
// - Presets 32 and up have no cage-match test.
// - The easing is inline (a tenth of the gap a frame, snapping under 0.1) and the result is written to 0x800EB37C
//   (eye) and A_CAM_VIEW_TARGET (look-at), z negated, with no camera_set call.
// In order:
// - The look-at point: the slot's point at 0x800F9AA8 (z negated), or the origin; presets below 32 (with no result
//   shown) pull it toward the two wrestlers' midpoint by their xz distance (capped at 200, x 0.005).
// - The eye's current yaw round the look-at point (atan2 of the current camera, wrapped to 0-2pi).
// - A new preset (a different one asked for, or 0x40): 26 / 30 become a random 20-25, 20 / 23 become 26 one time in
//   five; 31 / 32 aim from the current yaw and set the close flag when the two are over 100 apart in height and the
//   slot is in the ring area; any other aims from the side 0x800E2FD8[index] x 90 degrees less the slot's model yaw,
//   steps the index, and (no result shown, HUD shown) picks a random roll goal from 0x800E2FC8.
// - Distance / height from 0x800E2F38 / 0x800E2F5C by preset, then per preset: 22 / 25 lift the eye 50 when within 50
//   of the look-at height; 31 (close) 200 nearer, height 100, look 50 higher; 31 / 32 orbit one degree a frame, look
//   20 higher; 33 the slot's front, look 20 higher; 34 the slot's yaw + 30 degrees, look 40 higher; 35 the slot's yaw;
//   36 a fixed shot from look-at (0, 200, -1250), angle 0.
// - Without 0x80 the yaw moves half way to the target angle the short way round; with it it jumps.
// - Presets below 32: the eye 250 higher (when under 120) if either wrestler is outside the ring area; the fixed
//   angle 0x800E2FB8[index] if either is at floor height (model y 0) at z >= 280. 32 and up: angle 0 for the slot
//   at floor height at z >= 280.
// - The eye from the angle and distance into A_CAM_GOAL; A_CAM_CUR eased toward it (or snapped with 0x80); the
//   current camera copied out.
void camera_preset(s16 word, u16 *slots) {
    s32 request = word;                                // s3
    s32 preset = request & cam_request::Preset;                     // s2
    s32 slot = (s32)(s8)((u32)request >> 8) - 1;       // s1: sll 16 / sra 24, minus one
    f32 look_x, look_y, look_z;                     // f28, f22, f30
    f32 dist, height;                               // f24, f26
    f32 yaw;                                        // f20
    // 0x800F9AA8: the per-slot points camera_update copies each frame (No Mercy's A_SLOT_POINTS), 20 bytes a slot.
    // 0x80070C40 + 2852 x slot (A_MODELS): the model blocks, yaw at +0x78, translation y at +0x10.
    // Slots are not range checked (RDRAM reads, as the original).

    // The look-at point.
    if ((u32)slot < 4) {
        u32 point = A_SLOT_POINTS + 20u * (u32)slot;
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
        u32 a = A_SLOT_POINTS + 20u * slots[0];
        u32 b = A_SLOT_POINTS + 20u * slots[1];
        f32 dx = mem_f32(a) - mem_f32(b);
        f32 dz = mem_f32(a + 8) - mem_f32(b + 8);
        dx = dx * dx;
        dz = dz * dz;
        f32 pull = sqrtf_n64(dx + dz);
        if (200.0f < pull)
            pull = 200.0f;
        pull = (f32)((f64)pull * 0.005);   // 0x800E4348
        f64 keep = 1.0 - (f64)pull;        // 0x800E4350
        f64 half = (f64)pull * 0.5;        // 0x800E4358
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

    // The eye's current yaw round the look-at point. atan2f_n64: atan2f (No Mercy's atan2f_n64).
    yaw = camera_wrap_2pi(atan2f_n64(mem_f32(A_CAM_CUR) - mem_f32(A_CAM_CUR + 12),
                                        mem_f32(A_CAM_CUR + 8) - mem_f32(A_CAM_CUR + 20)));  // 0x800E4360 / 0x800E4368

    // A new preset.
    if (mem_s16(0x800E2FDC) != preset || (request & cam_request::Cut)) {  // 0x800E2FDC: the preset asked for last
        mem_w16(0x800E2FDC, (u16)preset);
        mem_w16(0x800E2FDE, (u16)preset);                  // 0x800E2FDE: the preset in use
        if (preset == 0x1A || preset == 0x1E)
            mem_w16(0x800E2FDE, (u16)((s32)rng_main() % 6 + 20));
        s16 chosen = mem_s16(0x800E2FDE);
        if (chosen == 0x14 || chosen == 0x17) {
            if ((s32)rng_main() % 5 == 0)
                mem_w16(0x800E2FDE, 26);
        }
        if ((u32)((s32)mem_u16(0x800E2FDE) - 31) < 2u) {
            // 31 / 32: aim from where the camera is now.
            mem_wf32(0x800EB358, yaw);  // the target angle (No Mercy's A_CAM_ANGLE)
            u32 a = A_SLOT_POINTS + 20u * slots[0];
            u32 b = A_SLOT_POINTS + 20u * slots[1];
            u16 close = 0;  // 0x800E2FE0: the close flag
            if (100.0f < absf_b(mem_f32(a + 4) - mem_f32(b + 4))) {
                u32 point = A_SLOT_POINTS + 20u * (u32)(s32)(s16)slot;
                if ((s16)point_in_ring_area(mem_f32(point), mem_f32(point + 8)) != 0)
                    close = 1;
            }
            mem_w16(0x800E2FE0, close);
        } else {
            // A side by the index 0x800E2FE2: quarter turns (u8 table 0x800E2FD8) off the slot's model yaw.
            u32 quarters = mem_u8(0x800E2FD8u + mem_u16(0x800E2FE2));
            f32 model_yaw = mem_f32(A_MODELS + 0x78 + 2852u * (u32)(s32)(s16)slot);
            f32 side_angle = (f32)(s32)(90 * quarters) - model_yaw;
            mem_wf32(0x800EB358, camera_wrap_2pi((f32)((f64)side_angle * 0.017453292519943295)));  // 0x800E4370
            mem_w16(0x800E2FE2, (u16)((mem_u16(0x800E2FE2) + 1) & 3));
            if (mem_s16(A_RESULT_SHOWN) == 0 && (u8)match_hud_hidden() == 0) {
                s32 roll_index = (s32)rng_main() % 3;
                mem_wf32(A_CAM_ROLL_GOAL, mem_f32(0x800E2FC8u + 4u * (u32)roll_index));  // f32[3]: -5, 0, 5 degrees
            }
        }
    }

    // Distance / height by preset, then the preset's own adjustments.
    {
        s16 chosen = mem_s16(0x800E2FDE);
        dist = (f32)mem_s16(0x800E2F38u + 2u * (u32)(s32)chosen);
        height = (f32)mem_s16(0x800E2F5Cu + 2u * (u32)(s32)chosen);
        switch (chosen) {  // jump table 0x800E4388 on chosen - 22 (0-14)
        case 22:
        case 25:
            if ((f64)absf_b(height - look_y) < 50.0)  // 0x800E43C8
                height = (f32)((f64)height + 50.0);
            break;
        case 31:
            if (mem_s16(0x800E2FE0) != 0) {
                dist = dist - 200.0f;
                height = 100.0f;
                look_y = look_y + 50.0f;
            }
            [[fallthrough]];
        case 32: {
            // orbit: one degree a frame
            f32 angle = (f32)((f64)mem_f32(0x800EB358) + 0.017453292519943295);  // 0x800E43D0
            look_y = look_y + 20.0f;
            mem_wf32(0x800EB358, camera_wrap_2pi(angle));  // 0x800E43D8 / 0x800E43E0
            break;
        }
        case 33: {
            // from in front of the slot (x is mirrored here)
            f32 model_yaw = mem_f32(A_MODELS + 0x78 + 2852u * (u32)(s32)(s16)slot);
            f32 angle = (f32)((f64)(-model_yaw) * 0.017453292519943295);  // 0x800E4408
            look_y = look_y + 20.0f;
            mem_wf32(0x800EB358, camera_wrap_2pi(angle));  // 0x800E4410 / 0x800E4418
            break;
        }
        case 34: {
            // the slot's yaw + 30 degrees
            f32 model_yaw = mem_f32(A_MODELS + 0x78 + 2852u * (u32)(s32)(s16)slot);
            f32 angle = (f32)(((f64)(-model_yaw) + 30.0) * 0.017453292519943295);  // 0x800E43E8 / 0x800E43F0
            look_y = look_y + 40.0f;
            mem_wf32(0x800EB358, camera_wrap_2pi(angle));  // 0x800E43F8 / 0x800E4400
            break;
        }
        case 35: {
            f32 model_yaw = mem_f32(A_MODELS + 0x78 + 2852u * (u32)(s32)(s16)slot);
            f32 angle = (f32)((f64)(-model_yaw) * 0.017453292519943295);  // 0x800E4420
            mem_wf32(0x800EB358, camera_wrap_2pi(angle));  // 0x800E4428 / 0x800E4430
            break;
        }
        case 36:
            // a fixed shot
            look_y = 200.0f;
            look_z = -1250.0f;  // 0xC49C4000
            look_x = 0.0f;
            mem_w32(0x800EB358, 0);
            break;
        default:
            break;
        }
    }

    // The yaw toward the target angle.
    if (!(request & cam_request::Snap)) {
        f32 turn = mem_f32(0x800EB358) - yaw;
        f64 turn_f64 = (f64)turn;
        if (3.141592653589793 < turn_f64)                    // 0x800E4438
            turn = (f32)(turn_f64 - 6.283185307179586);      // 0x800E4440
        else if (turn_f64 < -3.141592653589793)              // 0x800E4448
            turn = (f32)(turn_f64 + 6.283185307179586);      // 0x800E4450
        yaw = (f32)((f64)yaw + (f64)turn * 0.5);             // 0x800E4458
    } else {
        yaw = mem_f32(0x800EB358);
    }

    // Wrestlers outside the ring / on the floor.
    if (preset < 32) {
        u32 a = A_SLOT_POINTS + 20u * slots[0];
        bool outside = (s16)point_in_ring_area(mem_f32(a), mem_f32(a + 8)) == 0;
        if (!outside) {
            u32 b = A_SLOT_POINTS + 20u * slots[1];
            outside = (s16)point_in_ring_area(mem_f32(b), mem_f32(b + 8)) == 0;
        }
        if (outside && (f64)height < 120.0)              // 0x800E4460
            height = (f32)((f64)height + 250.0);     // 0x800E4468
        bool on_floor = false;
        u32 slot_a = slots[0];
        if (mem_f32(A_MODELS + 0x10 + 2852u * slot_a) == 0.0f &&
            280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20u * slot_a + 8))  // 0x800E4470
            on_floor = true;
        else {
            u32 slot_b = slots[1];
            if (mem_f32(A_MODELS + 0x10 + 2852u * slot_b) == 0.0f &&
                280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20u * slot_b + 8))  // 0x800E4478
                on_floor = true;
        }
        if (on_floor)
            yaw = mem_f32(0x800E2FB8u + 4u * mem_u16(0x800E2FE2));  // f32[4] by the side index (-30 degrees, ...)
    } else {
        u32 look_slot = (u32)(s32)(s16)slot;
        if (mem_f32(A_MODELS + 0x10 + 2852u * look_slot) == 0.0f &&
            280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20u * look_slot + 8))  // 0x800E4480
            yaw = 0.0f;
    }

    // The eye, then ease (or snap) and copy the camera out.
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
        // Each of the six values moves a tenth of the gap (0x800E4488 .. 0x800E44B0), or snaps to the goal when that
        // step is under 0.1 (No Mercy's camera_smooth, inline here).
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
    // The camera out: the eye to 0x800EB37C (x, y, -z), the look-at to A_CAM_VIEW_TARGET (x, y, -z).
    f32 eye_out_x = mem_f32(A_CAM_CUR + 0);
    f32 eye_out_y = mem_f32(A_CAM_CUR + 4);
    f32 eye_out_z = mem_f32(A_CAM_CUR + 8);
    f32 look_out_x = mem_f32(A_CAM_CUR + 12);
    f32 look_out_y = mem_f32(A_CAM_CUR + 16);
    f32 look_out_z = mem_f32(A_CAM_CUR + 20);
    mem_wf32(A_CAM_VIEW_BLOCK, eye_out_x);
    mem_wf32(0x800EB380, eye_out_y);
    mem_wf32(A_CAM_VIEW_TARGET, look_out_x);
    mem_wf32(A_CAM_VIEW_TARGET + 4, look_out_y);
    mem_wf32(0x800EB384, -eye_out_z);
    mem_wf32(A_CAM_VIEW_TARGET + 8, -look_out_z);
}

}  // namespace revenge
