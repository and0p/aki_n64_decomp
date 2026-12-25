// wt_camera_frame.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_camera_frame.cpp; checked
// against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// The abs.s instruction (sign bit cleared), which World Tour's camera code uses inline; not absf, which compares
// with 0. Static helper with no N64 address of its own.
static f32 abs_s(f32 value) {
    u32 bits;
    std::memcpy(&bits, &value, 4);
    bits &= 0x7FFFFFFFu;
    std::memcpy(&value, &bits, 4);
    return value;
}

// N64 0x8009C308: the follow camera: frames the wrestlers of slots 0 and 1 (their points at 0x800F03E8 /
// 0x800F03FC), with a scripted shot when one is running. `request` nonzero asks for shot request & 0x3F; bit 0x80
// snaps (no easing).
// Revenge: camera_frame_pair (0x8009B2EC). Differences:
// - Always the points of slots 0 and 1 (Revenge takes a slot list); the centre is (a + b) / 2 in f32.
// - The spread is span / 50 in f32; pull levels only 2 / 4 (spread < 5, |dy| < 150), 8 (spread < 13), else 17
//   with the centre at (0, 150, 0): no -280 z test, no level 22 and no spread x 0.8 branch. The pull eases by
//   (prev - pull) / 10 in f32.
// - The events are anim_meta_class(0) | anim_meta_class(1), not gated by any status bit; the "camera class" test
//   of event 8 is wrestler_camera_bits(0) | wrestler_camera_bits(1) & 0x10, and when it fails the shot is
//   cleared but the shot-on flag stays set. Shot 13's angle also records which wrestler had the bit (0x800F0590).
// - The shot globals are s32 here.
// - The default framing scales the centre by 0.9 when point_in_ring_area(centre) is nonzero (inside the 280 square)
//   and has no floor / deep-z adjustment.
// - The angle wrap is angle_wrap_f, the easing camera_smooth and the output camera_set (calls, not inline).
// In order:
// - Spread, centre and pull level; ease the pull (0x800F0550).
// - The gap |a - b| in x / z; `far` = either point outside the 280 square.
// - Shot choice: a request starts its shot (or counts frames on the same one); otherwise from the animation
//   classes: none clears it, a running shot counts frames, else a new one (random 7-11 not the last; 15-18 for 9).
// - The eye for the shot (cases 1-18) or the default framing.
// - Limit the swing around the look-at point to half a turn of more than 90 degrees.
// - Take the new goal (with shot < 4 only on an eye move of 80 or more), ease the current camera toward it and
//   hand it to camera_set.
void camera_frame_pair(s16 request) {
    constexpr u32 POINT_A = A_SLOT_POINTS;      // f32 x, y, z: slot 0's camera point (20 bytes a slot)
    constexpr u32 POINT_B = 0x800F03FC;      // f32 x, y, z: slot 1's camera point
    constexpr u32 PULL = A_CAM_PULL;         // f32: the eased pull level
    constexpr u32 CUR = A_CAM_CUR;          // f32[6]: current eye x, y, z, look-at x, y, z
    constexpr u32 GOAL = A_CAM_GOAL;         // f32[6]: goal eye x, y, z, look-at x, y, z
    constexpr u32 SHOT_FRAMES = 0x800F0588;  // s32: frames the shot has held
    constexpr u32 SHOT_ANGLE = 0x800F058C;   // f32: shot 13's orbit angle (radians)
    constexpr u32 SHOT_FROM_A = 0x800F0590;  // s32: 1 when shot 13's angle was taken from slot 0's side
    constexpr u32 SHOT_LAST = 0x800E6798;    // s32: the last random shot 7-11 (not repeated)
    constexpr u32 SHOT = 0x800E679C;         // s32: the scripted shot (0 = default framing; 1-18; 19 a flag)
    constexpr u32 SHOT_ON = 0x800E67A0;      // s32: 1 while a shot picked from an event / request holds

    f32 dx = abs_s(mem_f32(POINT_A) - mem_f32(POINT_B));
    f32 dy = abs_s(mem_f32(POINT_A + 4) - mem_f32(POINT_B + 4));  // sp+84
    f32 dz = abs_s(mem_f32(POINT_A + 8) - mem_f32(POINT_B + 8));  // sp+80
    f32 span;  // sp+76
    if ((f64)dz < (f64)dx * 1.1)  // 0x800E6C50
        span = dx;
    else
        span = dz;
    u32 snap = (u32)(s32)request & cam_request::Snap;  // sp+44
    f32 cx = (mem_f32(POINT_B) + mem_f32(POINT_A)) / 2.0f;            // sp+100: look-at x
    f32 cy = (mem_f32(POINT_B + 4) + mem_f32(POINT_A + 4)) / 2.0f;    // sp+96: look-at y
    f32 cz = -(mem_f32(POINT_B + 8) + mem_f32(POINT_A + 8)) / 2.0f;   // sp+92: look-at z (negated on output)
    f32 spread = span / 50.0f;
    f32 pull;
    if ((f64)spread < 5.0) {
        if ((f64)dy < 150.0)  // 0x800E6C58
            pull = 2.0f;
        else
            pull = 4.0f;
    } else if ((f64)spread < 13.0) {
        pull = 8.0f;
    } else {
        cy = 150.0f;
        cx = 0.0f;
        cz = 0.0f;
        pull = 17.0f;
    }
    if (snap == 0) {
        f32 pull_prev = mem_f32(PULL);
        mem_wf32(PULL, pull_prev - (pull_prev - pull) / 10.0f);
    } else {
        mem_wf32(PULL, pull);
    }
    f32 gap = sqrtf_n64(dx * dx + dz * dz);  // sqrt.s inline; sp+76
    s32 a_out = point_in_ring_area(mem_f32(POINT_A), mem_f32(POINT_A + 8)) == 0;  // sp+60
    s32 b_out = point_in_ring_area(mem_f32(POINT_B), mem_f32(POINT_B + 8)) == 0;
    s8 far = (s8)(b_out | a_out);  // sp+69

    // ---- the shot ----
    s32 shot;  // v1, stored to SHOT below
    if (request != 0) {
        if (mem_s32(SHOT_ON) != 0 && mem_s32(SHOT) == (s32)(request & cam_request::Preset)) {
            shot = mem_s32(SHOT);
            mem_w32(SHOT_FRAMES, (u32)(mem_s32(SHOT_FRAMES) + 1));
        } else {
            mem_w32(SHOT_ON, 1);
            shot = request & cam_request::Preset;
            mem_w32(SHOT_FRAMES, 0);
        }
    } else {
        s16 class_a = anim_meta_class(0);  // sp+58
        u16 events = (u16)(anim_meta_class(1) | class_a);  // sp+70
        if (events == 0) {
            mem_w32(SHOT_ON, 0);
            shot = 0;
        } else if (mem_s32(SHOT_ON) != 0) {
            mem_w32(SHOT_FRAMES, (u32)(mem_s32(SHOT_FRAMES) + 1));
            shot = mem_s32(SHOT);
        } else {
            mem_w32(SHOT_ON, 1);
            if (!((s32)events < 9)) {
                shot = 0;
                if (events == 9) {
                    mem_w32(SHOT, 0);
                    shot = (s32)rng_main() % 4 + 15;
                }
            } else {
                shot = (s32)rng_main() % 5 + 7;
                if (shot == mem_s32(SHOT_LAST)) {
                    mem_w32(SHOT, (u32)shot);
                    do {
                        shot = (s32)rng_main() % 5 + 7;
                        mem_w32(SHOT, (u32)shot);
                    } while (shot == mem_s32(SHOT_LAST));
                }
                mem_w32(SHOT_LAST, (u32)shot);
                if (events != 8) {
                    if (180.0 < (f64)gap)  // 0x800E6C60
                        shot = 0;
                } else {
                    mem_w32(SHOT, (u32)shot);
                    u16 status = wrestler_camera_bits(0);  // sp+58
                    if (!((wrestler_camera_bits(1) | status) & 0x10)) {
                        shot = 0;  // (the shot-on flag stays 1)
                    } else {
                        if (mem_s32(SHOT) == 10)
                            mem_w32(SHOT, 13);
                        if (wrestler_camera_bits(0) & 0x10) {
                            mem_wf32(SHOT_ANGLE, atan2f_n64(mem_f32(POINT_A) - mem_f32(POINT_B), -dz));
                            mem_w32(SHOT_FROM_A, 1);
                        } else {
                            mem_wf32(SHOT_ANGLE, atan2f_n64(mem_f32(POINT_B) - mem_f32(POINT_A), -dz));
                            mem_w32(SHOT_FROM_A, 0);
                        }
                        shot = mem_s32(SHOT);
                    }
                }
            }
            mem_w32(SHOT_FRAMES, 0);
        }
    }
    mem_w32(SHOT, (u32)shot);

    // ---- the eye for the shot ----
    f32 eye_x;  // sp+112
    f32 eye_y;  // sp+108
    f32 eye_z;  // sp+104 (negated on output)
    switch ((u32)(shot - 1) < 18 ? shot : 0) {  // jump table 0x800E6C68
    case 1:
        eye_x = cx - 380.0f;
        eye_z = cz + 380.0f;
        eye_y = 300.0f;
        break;
    case 2:
        eye_x = cx - 600.0f;
        eye_z = cz + 600.0f;
        eye_y = 500.0f;
        break;
    case 3:
        eye_x = cx - 700.0f;
        eye_z = cz + 700.0f;
        eye_y = 800.0f;
        break;
    case 4:
        eye_x = cx - 100.0f;
        eye_z = cz + 300.0f;
        if (far == 0)
            eye_y = 130.0f;
        else
            eye_y = 400.0f;
        break;
    case 5:  // a fixed shot; the current camera is cut to it too
        mem_wf32(CUR + 0xC, 0.0f);
        mem_wf32(CUR + 0x10, 200.0f);
        mem_wf32(CUR + 0x14, 0.0f);
        mem_wf32(CUR + 0x0, -500.0f);
        mem_wf32(CUR + 0x4, 500.0f);
        mem_wf32(CUR + 0x8, -500.0f);
        cx = 0.0f;
        cz = 0.0f;
        cy = mem_f32(CUR + 0x10);
        eye_x = mem_f32(CUR + 0x0);
        eye_y = 500.0f;
        eye_z = mem_f32(CUR + 0x8);
        break;
    case 6:
        eye_x = 250.0f;
        eye_z = 250.0f;
        eye_y = 350.0f;
        break;
    case 7:
        eye_x = cx + 100.0f;
        eye_y = cy + 300.0f;
        eye_z = cz + 200.0f;
        break;
    case 8:
        eye_z = cz;
        eye_x = cx + 400.0f;
        if (far == 0)
            eye_y = 200.0f;
        else
            eye_y = 300.0f;
        break;
    case 9:
        eye_x = cx - 400.0f;
        eye_z = cz + 100.0f;
        if (far == 0)
            eye_y = 150.0f;
        else
            eye_y = 300.0f;
        break;
    case 10:
        eye_x = cx;
        eye_z = cz + 300.0f;
        if (far == 0)
            eye_y = 130.0f;
        else
            eye_y = 400.0f;
        break;
    case 11:
        eye_x = cx;
        eye_z = cz + 100.0f;
        if (far == 0)
            eye_y = 700.0f - cy;
        else
            eye_y = 400.0f;
        break;
    case 12:
        eye_x = cx + 10.0f;
        eye_z = cz + 100.0f;
        if (far != 0) {
            eye_y = 400.0f;
            break;
        }
        eye_y = 180.0f - cy;
        if (eye_y < 60.0f)
            eye_z = (cz + 300.0f) - cy;
        else
            eye_y = 400.0f;
        if (!(mem_s32(SHOT_FRAMES) < 41))
            mem_w32(SHOT, (u32)((s32)rng_main() % 5 + 7));
        break;
    case 13:  // an orbit of 300 around the centre at the angle set by event 8
        eye_x = sinf_n64(mem_f32(SHOT_ANGLE)) * 300.0f + cx;
        eye_z = cz - cosf_n64(mem_f32(SHOT_ANGLE)) * 300.0f;
        if (far == 0)
            eye_y = 130.0f;
        else
            eye_y = 400.0f;
        break;
    case 14:  // from slot 1's point
        cx = mem_f32(POINT_B);
        cy = mem_f32(POINT_B + 4);
        cz = 30.0f - mem_f32(POINT_B + 8);
        eye_x = cx;
        eye_y = 50.0f - cy;
        eye_z = cz + 20.0f;
        break;
    case 15:
        if (230.0f <= cy) {
            eye_x = cx + 200.0f;
            eye_y = 120.0f;
            eye_z = cz + 200.0f;
        } else {
            eye_y = 400.0f;
            eye_x = cx;
            eye_z = cz + 400.0f;
        }
        break;
    case 16:
        eye_x = cx;
        eye_y = cy + 400.0f;
        eye_z = cz + 200.0f;
        break;
    case 17:
        eye_y = 150.0f;
        if (0.0f <= cz) {
            eye_x = 0.0f;
            eye_z = 430.0f;
        } else {
            if (0.0f <= cx)
                eye_x = 430.0f;
            else
                eye_x = -430.0f;
            eye_z = 0.0f;
        }
        break;
    case 18:
        if (230.0f <= cy) {
            if (0.0f <= cx)
                eye_x = 430.0f;
            else
                eye_x = -430.0f;
            eye_y = 600.0f;
            if (0.0f <= cz)
                eye_z = 430.0f;
            else
                eye_z = -430.0f;
        } else {
            if (0.0f <= cx)
                eye_x = 480.0f;
            else
                eye_x = -480.0f;
            eye_y = 120.0f;
            eye_z = cz + 150.0f;
        }
        break;
    default: {  // no shot (0, 19, ...): the follow framing by the pull level
        if (point_in_ring_area(cx, cz) != 0) {
            cx = (f32)((f64)cx * 0.9);  // 0x800E6CB0
            cz = (f32)((f64)cz * 0.9);
        }
        f32 pull_level = mem_f32(PULL);
        eye_x = cx;
        eye_y = 40.0f * pull_level + 300.0f;
        eye_z = (350.0f + cz) + 80.0f * pull_level;
        break;
    }
    }

    // ---- limit the swing around the look-at point ----
    f32 cur_angle = angle_wrap_f(atan2f_n64(mem_f32(CUR + 0x0) - mem_f32(CUR + 0xC),
                                                 mem_f32(CUR + 0x8) - mem_f32(CUR + 0x14)));  // sp+116
    f32 eye_dx = eye_x - cx;  // sp+48
    f32 eye_dz = eye_z - cz;  // sp+40
    f32 new_angle = angle_wrap_f(atan2f_n64(eye_dx, eye_dz));
    f32 turn = cur_angle - new_angle;
    f64 turn_double = (f64)turn;
    if (3.141592653589793 < turn_double)  // 0x800E6CB8
        turn = (f32)(turn_double - 6.283185307179586);  // 0x800E6CC0
    else if (turn_double < -3.141592653589793)  // 0x800E6CC8
        turn = (f32)(turn_double + 6.283185307179586);  // 0x800E6CD0
    if (1.5707963267948966 < (f64)abs_s(turn)) {  // 0x800E6CD8
        f32 swing_angle = (f32)((f64)new_angle + (f64)turn * 0.5);  // sp+120
        f32 radius = sqrtf_n64(eye_dx * eye_dx + eye_dz * eye_dz);  // sqrt.s inline; sp+76
        eye_x = sinf_n64(swing_angle) * radius + cx;
        eye_z = cosf_n64(swing_angle) * radius + cz;
    } else if (0.0 != (f64)cur_angle) {
        if (mem_s32(SHOT) == 0)
            mem_w32(SHOT, 19);
    }

    // ---- take the goal, ease toward it ----
    f32 move_x = mem_f32(CUR + 0x0) - eye_x;
    f32 move_z = mem_f32(CUR + 0x8) - eye_z;
    if (!(mem_s32(SHOT) < 4) || 80.0f <= sqrtf_n64(move_x * move_x + move_z * move_z)) {  // sqrt.s inline
        mem_wf32(GOAL + 0x0, eye_x);
        mem_wf32(GOAL + 0x4, eye_y);
        mem_wf32(GOAL + 0x8, eye_z);
        mem_wf32(GOAL + 0xC, cx);
        mem_wf32(GOAL + 0x10, cy);
        mem_wf32(GOAL + 0x14, cz);
    }
    if (snap == 0) {
        camera_smooth(GOAL + 0x0, CUR + 0x0);
        camera_smooth(GOAL + 0x4, CUR + 0x4);
        camera_smooth(GOAL + 0x8, CUR + 0x8);
        camera_smooth(GOAL + 0xC, CUR + 0xC);
        camera_smooth(GOAL + 0x10, CUR + 0x10);
        camera_smooth(GOAL + 0x14, CUR + 0x14);
    } else {
        mem_wf32(CUR + 0x0, mem_f32(GOAL + 0x0));
        mem_wf32(CUR + 0x4, mem_f32(GOAL + 0x4));
        mem_wf32(CUR + 0x8, mem_f32(GOAL + 0x8));
        mem_wf32(CUR + 0xC, mem_f32(GOAL + 0xC));
        mem_wf32(CUR + 0x10, mem_f32(GOAL + 0x10));
        mem_wf32(CUR + 0x14, mem_f32(GOAL + 0x14));
    }
    camera_set(mem_f32(CUR + 0x0), mem_f32(CUR + 0x4), mem_f32(CUR + 0x8), mem_f32(CUR + 0xC),
               mem_f32(CUR + 0x10), mem_f32(CUR + 0x14));
}

// N64 0x800A7AD0: camera interest bits for one wrestler, from its state. camera_frame_pair calls it for slots 0
// and 1 and ORs the results.
// Revenge: camera_state_class (0x800A9028). Same shape and values; the states and flag bits are this game's, and the
// MoveAttacker test is on flags_lo 0x80000000 (Revenge: grapple_flags 0x2).
// - 0x10 in state 0x07 (running attack) with flags_hi 0x40.
// - 0x02 in state 0x37.
// - 0x01 in state 0x42 with flags_lo 0x80000000.
// - 0x04 in state 0x51.
// - Otherwise 0.
u16 wrestler_camera_bits(s16 slot) {
    u16 bits = 0;
    if ((u32)slot >= 4) WT_UNDECOMPILED("wrestler_camera_bits: slot out of range");  // the original does not check
    switch (g_wrestlers[slot].state) {
    case state::RunningShoulderBlock:  // 0x07, running attack
        // The original tests the 64-bit flag pair against 0x00000040'00000000.
        if ((g_wrestlers[slot].flags_hi & flags_hi::RunStrikeCamera) || (g_wrestlers[slot].flags_lo & 0))
            bits |= 0x10;
        break;
    case state::PinFromMoveAttacker:  // 0x37
        bits |= 0x2;
        break;
    case state::MoveAttacker:  // 0x42
        // The original tests the 64-bit flag pair against 0x00000000'80000000.
        if ((g_wrestlers[slot].flags_hi & 0) || (g_wrestlers[slot].flags_lo & 0x80000000u))  // ? flags_lo top bit
            bits |= 0x1;
        break;
    case state::StrikeCounterAttacker:  // 0x51
        bits |= 0x4;
        break;
    }
    return bits;
}
}  // namespace wt
