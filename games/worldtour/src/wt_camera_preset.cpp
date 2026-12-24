// wt_camera_preset.cpp: see README.md. Checked against the machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8009D750: the close-up camera on one wrestler: `request` bits 8-10 are the slot + 1, bits 0-5 the shot
// (20-35), 0x40 forces a new shot, 0x80 snaps instead of easing. The eye orbits the slot's camera point
// (0x800F03E8 + 20 * slot; z negated) at a distance and height from two s16 tables indexed by the shot.
// - yaw = angle_wrap_f(atan2f(cur eye x - cur look x, cur eye z - cur look z)): the current camera's angle.
// - New shot (preset differs from the last one, 0x800E67D0, or bit 0x40): remember it; the shot (0x800E67D4) is the
//   preset, 26 becomes a random 20-25, and 20 / 23 become 26 one time in five. The orbit angle (0x800F0594) is
//   the current yaw for shots 31 / 32, otherwise a random quarter turn (0 / 90 / 180 / 270 degrees) minus the
//   model's yaw (degrees, joint 0's f32 +0x78 of the slot's g_model_joints block), in radians.
// - Shots 31 / 32: look 20 higher, the angle turns 1.5 degrees a frame; 34: look 40 higher, angle 30 degrees
//   minus the model's yaw; 33 / 35: minus the model's yaw. (Not stored back until below.)
// - No snap: store the angle, and the yaw moves half the way to it (the difference taken the short way round).
//   Snap: the yaw is the angle.
// - Goal eye = look point + (sin, cos) x distance at the table height; goal look-at = the point (+ lift); the
//   current camera eases toward the goal (camera_smooth) or, with snap, takes it; camera_set.
// Revenge: camera_preset (0x8009C774).
void camera_preset(s16 request) {
    constexpr u32 POINTS = A_SLOT_POINTS;        // f32 x, y, z: each slot's camera point, 20 bytes a slot
    constexpr u32 CUR = A_CAM_CUR;           // f32[6]: current eye x, y, z, look-at x, y, z
    constexpr u32 GOAL = A_CAM_GOAL;          // f32[6]: goal eye x, y, z, look-at x, y, z
    constexpr u32 ANGLE = 0x800F0594;         // f32: the close-up's orbit angle (radians)
    constexpr u32 LAST_PRESET = 0x800E67D0;   // s32: the last requested shot (request & 0x3F)
    constexpr u32 SHOT = 0x800E67D4;          // s32: the shot in use
    constexpr u32 DISTANCES = 0x800E6718;     // s16 per shot: eye distance (first entry read: shot 20 at 0x800E6740)
    constexpr u32 HEIGHTS = 0x800E6738;       // s16 per shot: eye height (first entry read: shot 20 at 0x800E6760)

    s16 slot = (s16)((request >> 8) - 1);  // sp+32 (stored as a word)
    u32 point = POINTS + (u32)(20 * (s32)slot);
    f32 look_x = mem_f32(point);        // sp+68
    f32 look_y = mem_f32(point + 4);    // sp+64
    f32 look_z = -mem_f32(point + 8);   // sp+60
    // sp+88
    f32 yaw = angle_wrap_f(atan2f_n64(mem_f32(CUR) - mem_f32(CUR + 12), mem_f32(CUR + 8) - mem_f32(CUR + 20)));
    // The model's yaw in degrees: joint 0's f32 +0x78 of the slot's model block (2852 bytes a slot).
    u32 model_yaw = A_MODEL_JOINTS + (u32)(2852 * (s32)slot) + 0x78;

    s8 preset = (s8)(request & cam_request::Preset);
    if (preset != mem_s32(LAST_PRESET) || (request & cam_request::Cut) != 0) {
        mem_w32(LAST_PRESET, (u32)(s32)preset);
        mem_w32(SHOT, (u32)(s32)preset);
        if (preset == 26)
            mem_w32(SHOT, (u32)((s32)rng_main() % 6 + 20));  // a random shot 20-25
        if (mem_s32(SHOT) == 20 || mem_s32(SHOT) == 23) {
            if ((s32)rng_main() % 5 == 0)
                mem_w32(SHOT, 26);
        }
        f32 angle = yaw;
        if (mem_s32(SHOT) != 31 && mem_s32(SHOT) != 32) {
            s32 quarter = (s32)rng_main() % 4;  // C remainder (negative for a negative value)
            angle = angle_wrap_f(
                (f32)((f64)((f32)(90 * quarter) - mem_f32(model_yaw)) * 0.017453292519943295));  // 0x800E6CE0
        }
        mem_wf32(ANGLE, angle);
    }

    s32 shot = mem_s32(SHOT);
    f32 distance = (f32)(s32)mem_s16(DISTANCES + 2 * (u32)shot);  // sp+84
    f32 height = (f32)(s32)mem_s16(HEIGHTS + 2 * (u32)shot);      // sp+76
    f32 angle = mem_f32(ANGLE);
    switch (shot) {
    case 31:
    case 32:
        look_y = look_y + 20.0f;
        angle = angle_wrap_f((f32)((f64)angle + 0.026179938779914945));  // 0x800E6D00: 1.5 degrees
        break;
    case 34:
        look_y = look_y + 40.0f;
        angle = angle_wrap_f((f32)(((f64)(-mem_f32(model_yaw)) + 30.0) * 0.017453292519943295));  // 0x800E6D08
        break;
    case 33:
        angle = angle_wrap_f((f32)((f64)(-mem_f32(model_yaw)) * 0.017453292519943295));  // 0x800E6D10
        break;
    case 35:
        angle = angle_wrap_f((f32)((f64)(-mem_f32(model_yaw)) * 0.017453292519943295));  // 0x800E6D18
        break;
    default:
        break;
    }

    u32 snap = (u32)(s32)request & cam_request::Snap;  // sp+32 (reuses the slot's slot)
    if (snap == 0) {
        f32 turn = angle - yaw;
        mem_wf32(ANGLE, angle);
        if (3.141592653589793 < (f64)turn)            // 0x800E6D20
            turn = (f32)((f64)turn - 6.283185307179586);  // 0x800E6D28
        else if ((f64)turn < -3.141592653589793)      // 0x800E6D30
            turn = (f32)((f64)turn + 6.283185307179586);  // 0x800E6D38
        yaw = (f32)((f64)yaw + (f64)turn * 0.5);  // 0.5 built inline (the asm note's "1.75" is its high half)
    } else {
        yaw = angle;
        mem_wf32(ANGLE, angle);
    }

    f32 eye_x = sinf_n64(yaw) * distance + look_x;  // sp+80
    f32 eye_z = cosf_n64(yaw) * distance + look_z;
    mem_wf32(GOAL, eye_x);
    mem_wf32(GOAL + 8, eye_z);
    mem_wf32(GOAL + 20, look_z);
    mem_wf32(GOAL + 4, height);
    mem_wf32(GOAL + 12, look_x);
    mem_wf32(GOAL + 16, look_y);
    if (snap == 0) {
        camera_smooth(GOAL, CUR);
        camera_smooth(GOAL + 4, CUR + 4);
        camera_smooth(GOAL + 8, CUR + 8);
        camera_smooth(GOAL + 12, CUR + 12);
        camera_smooth(GOAL + 16, CUR + 16);
        camera_smooth(GOAL + 20, CUR + 20);
    } else {
        mem_wf32(CUR, mem_f32(GOAL));
        mem_wf32(CUR + 4, mem_f32(GOAL + 4));
        mem_wf32(CUR + 8, mem_f32(GOAL + 8));
        mem_wf32(CUR + 12, mem_f32(GOAL + 12));
        mem_wf32(CUR + 16, mem_f32(GOAL + 16));
        mem_wf32(CUR + 20, mem_f32(GOAL + 20));
    }
    camera_set(mem_f32(CUR), mem_f32(CUR + 4), mem_f32(CUR + 8), mem_f32(CUR + 12), mem_f32(CUR + 16),
               mem_f32(CUR + 20));
}
}  // namespace wt
