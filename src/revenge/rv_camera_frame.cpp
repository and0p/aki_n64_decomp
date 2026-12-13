// rv_camera_frame.cpp: see README.md. Ported by difference from src/nomercy/nm_camera_frame.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x8009B2EC: frames the two wrestlers slots[0] (a) and slots[1] (b) (camera_update's list), with a scripted shot
// when one is running. `word` is camera_update's request word A_CAM_REQUEST: nonzero asks for shot word & 0x3F; bit
// 0x80 snaps (no easing).
// No Mercy: camera_frame_pair (0x800E38A4). Differences:
// - The spread is the larger of |dz| and |dx| (|dx| x 1.1 only in the comparison; |dy| not counted) and the gap is
//   sqrt(dx^2 + dz^2) unscaled.
// - Pull thresholds 13 / 20 with levels 17 / 22, which zero the centre's x / z and set its height to 150 / 300 (No
//   Mercy halves or zeroes x / z, height kept).
// - One mask wrestlers_status_bits instead of wrestlers_status_bits.
// - The default eye height is 300 + 40 x pull (not 200).
// - The target is taken on an 80-unit eye move in x / z only (no look-at height term) and there is no x 1.15 boost
//   of a high look-at.
// - The angle wrap, camera_smooth and camera_set are inline.
// In order:
// - Spread: the larger of |dz| and |dx| (|dx| wins when |dz| < 1.1 |dx|), x 0.02; the centre (cx, cy, -cz) of the
//   two points. Pull level: 2 (|dy| under 150) or 4 under spread 5; with the centre's z >= -280: 8 under 13, else 17
//   (centre 0, 150, 0) under 20, else 22 (centre 0, 300, 0); else spread x 0.8. Eased a tenth a frame into A_CAM_PULL
//   (set at once with 0x80).
// - Shot choice (0x800E2FB2): a request word starts its shot (or counts frames on the same one). With no request the
//   two wrestlers' animation events (for a wrestler whose opponent's bit is set in wrestlers_status_bits) are ORed:
//   none clears the shot; while a shot holds its frame count rises; else under 9 picks a random shot 7-11 (not the
//   last) and then: event 8 keeps it only if either wrestler is in camera class 0x10, turning 10 into 13 and aiming
//   shot 13's orbit angle along the line between them; other events drop it when the gap is over 180. Event 9 picks
//   shot 15-18 at random; 10 and up clear it.
// - Shots 1-18 as No Mercy's (eye from the centre, look-at the centre, `far` = either point outside the ring area);
//   the default framing: eye height 300 + 40 x pull, distance cz + 350 + 80 x pull (cx / cz x 0.9 when the centre is
//   outside the ring area); a wrestler on the floor at z >= 280 with either point at z <= 400 raises it 200, brings it
//   200 closer and the look-at z (+ 50) x 1.3.
// - A turn of more than 90 degrees between the current and new eye bearings swings the eye only halfway (same
//   radius); a smaller nonzero current bearing sets shot 19 when no shot runs.
// - With shot < 4 the new target is taken only when the eye moves 80 or more in x / z; otherwise always.
// - Then each of the six values eases a tenth toward its target (snapping under 0.1), or copies with 0x80, and they
//   go to the camera block 0x800EB37C (eye) / A_CAM_VIEW_TARGET (look-at), both z negated.
void camera_frame_pair(s16 word, u16 *slots) {
    // Globals of the scripted shots (No Mercy's A_CAM_SHOT / A_CAM_SHOT_ON / A_CAM_SHOT_LAST / A_CAM_SHOT_FRAMES /
    // A_CAM_SHOT_ANGLE). rv_globals.h shows the last two as A_PAUSE_FILES+0x9A / +0x9C.
    constexpr u32 SHOT = 0x800E2FB2;         // s16: the scripted shot (0 = default framing; 1-18; 19 a flag)
    constexpr u32 SHOT_ON = 0x800E2FB4;      // u16: 1 while a shot picked from an event / request holds
    constexpr u32 SHOT_LAST = 0x800E2FB0;    // s16: the last random shot 7-11 (not repeated)
    constexpr u32 SHOT_FRAMES = 0x800EB352;  // u16: frames the shot has held
    constexpr u32 SHOT_ANGLE = 0x800EB354;   // f32: shot 13's orbit angle (radians)
    // The slot points (No Mercy's A_SLOT_POINTS), 20 bytes a slot, filled by camera_update.
    constexpr u32 SLOT_POINTS = A_SLOT_POINTS;

    u16 request = (u16)word;  // sh a0 / lhu 22(sp)
    u32 point_a = SLOT_POINTS + 20u * slots[0];
    u32 point_b = SLOT_POINTS + 20u * slots[1];

    f32 dx = absf_b(mem_f32(point_a) - mem_f32(point_b));          // f28
    f32 dy = absf_b(mem_f32(point_a + 4) - mem_f32(point_b + 4));  // f22
    f32 dz = absf_b(mem_f32(point_a + 8) - mem_f32(point_b + 8));  // s6
    f32 span = dz;
    if ((f64)dz < (f64)dx * 1.1)  // 0x800E4200: |dx| is scaled only for the comparison
        span = dx;
    f32 spread = (f32)((f64)span * 0.02);                                      // 0x800E4208
    f32 cx = (f32)((f64)(mem_f32(point_a) + mem_f32(point_b)) * 0.5);          // s3: look-at x (0x800E4210)
    f32 cy = (f32)((f64)(mem_f32(point_a + 4) + mem_f32(point_b + 4)) * 0.5);  // fp: look-at y
    // f30: look-at z (negated on output)
    f32 cz = (f32)((f64)(-(mem_f32(point_a + 8) + mem_f32(point_b + 8))) * 0.5);
    f32 pull;  // f2
    if ((f64)spread < 5.0) {  // 0x800E4218
        pull = 4.0f;
        if ((f64)dy < 150.0)  // 0x800E4220
            pull = 2.0f;
    } else if (-280.0 <= (f64)cz) {  // 0x800E4228
        if ((f64)spread < 13.0) {    // 0x800E4230
            pull = 8.0f;
        } else if ((f64)spread < 20.0) {  // 0x800E4238
            cx = 0.0f;
            cy = 150.0f;
            pull = 17.0f;
            cz = cx;
        } else {
            cx = 0.0f;
            cy = 300.0f;
            pull = 22.0f;
            cz = cx;
        }
    } else {
        pull = (f32)((f64)spread * 0.8);  // 0x800E4240
    }
    if (!(request & cam_request::Snap)) {
        f32 pull_prev = mem_f32(A_CAM_PULL);
        mem_wf32(A_CAM_PULL, (f32)((f64)pull_prev - (f64)(pull_prev - pull) * 0.1));  // 0x800E4248
    } else {
        mem_wf32(A_CAM_PULL, pull);
    }
    f32 gap = sqrtf_n64(dx * dx + dz * dz);  // f20
    s32 a_in_ring = point_in_ring_area(mem_f32(point_a), mem_f32(point_a + 8));
    s32 b_in_ring = point_in_ring_area(mem_f32(point_b), mem_f32(point_b + 8));
    s32 far = ((u16)a_in_ring == 0) | ((u16)b_in_ring == 0);  // s7

    // ---- the shot ----
    if (request != 0) {
        if (mem_u16(SHOT_ON) != 0 && mem_s16(SHOT) == (s32)(request & cam_request::Preset)) {
            mem_w16(SHOT_FRAMES, (u16)(mem_u16(SHOT_FRAMES) + 1));
        } else {
            mem_w16(SHOT_FRAMES, 0);
            mem_w16(SHOT, (u16)(request & cam_request::Preset));
            mem_w16(SHOT_ON, 1);
        }
    } else {
        u32 events = 0;                          // s2
        u32 status_bits = wrestlers_status_bits() & 0xFFFF;   // s5
        for (u32 i = 0; i < 2; i++) {
            s32 opp_slot = wrestler_opponent_slot((s16)slots[i]);
            if ((status_bits >> (opp_slot & 31)) & 1)
                events |= anim_slot_event((s16)slots[i]);
        }
        u32 event = events & 0xFFFF;
        if (event == 0) {
            mem_w16(SHOT_ON, 0);
            mem_w16(SHOT, 0);
        } else if (mem_u16(SHOT_ON) != 0) {
            mem_w16(SHOT_FRAMES, (u16)(mem_u16(SHOT_FRAMES) + 1));
        } else {
            mem_w16(SHOT_ON, 1);
            if (event < 9) {
                s32 shot;
                do {
                    shot = (s32)rng_main() % 5 + 7;
                    mem_w16(SHOT, (u16)shot);
                } while ((s16)shot == mem_s16(SHOT_LAST));
                mem_w16(SHOT_LAST, (u16)shot);
                if (event != 8) {
                    if (180.0 < (f64)gap)  // 0x800E4250
                        mem_w16(SHOT, 0);
                } else {
                    s32 framing_class = camera_state_class((s16)slots[0]);
                    framing_class |= camera_state_class((s16)slots[1]);
                    if (!(framing_class & 0x10)) {
                        mem_w16(SHOT_ON, 0);
                        mem_w16(SHOT, 0);
                    } else {
                        if (mem_s16(SHOT) == 10)
                            mem_w16(SHOT, 13);
                        f32 angle;
                        if (camera_state_class((s16)slots[0]) & 0x10) {
                            u32 first_point = SLOT_POINTS + 20u * slots[0];
                            u32 second_point = SLOT_POINTS + 20u * slots[1];
                            angle = func_80003A3C(mem_f32(first_point) - mem_f32(second_point), -dz);
                        } else {
                            u32 second_point = SLOT_POINTS + 20u * slots[1];
                            u32 first_point = SLOT_POINTS + 20u * slots[0];
                            angle = func_80003A3C(mem_f32(second_point) - mem_f32(first_point), -dz);
                        }
                        mem_wf32(SHOT_ANGLE, angle);
                    }
                }
            } else {
                mem_w16(SHOT, 0);
                if (event == 9) {
                    s32 roll = (s32)rng_main();
                    mem_w16(SHOT, (u16)(roll % 4 + 15));
                }
            }
            mem_w16(SHOT_FRAMES, 0);
        }
    }

    // ---- the target for the shot ----
    f32 eye_x;  // f24
    f32 eye_y;  // f22
    f32 eye_z;  // f26 (negated on output)
    s32 shot_index = (s16)(mem_u16(SHOT) - 1);
    switch ((u32)shot_index < 18 ? shot_index + 1 : 0) {  // jump table 0x800E4258
    case 1:
        eye_x = cx - 380.0f;
        eye_y = 300.0f;
        eye_z = cz + 380.0f;
        break;
    case 2:
        eye_x = cx - 600.0f;
        eye_y = 500.0f;
        eye_z = cz + 600.0f;
        break;
    case 3:
        eye_x = cx - 700.0f;
        eye_y = 800.0f;
        eye_z = cz + 700.0f;
        break;
    case 4:
        eye_x = cx - 100.0f;
        eye_y = 400.0f;
        eye_z = cz + 300.0f;
        if (!far)
            eye_y = 130.0f;
        break;
    case 5:  // a fixed shot; the current block is cut to it too
        cx = 0.0f;
        eye_x = -500.0f;
        eye_y = 500.0f;
        cz = cx;
        cy = 200.0f;
        mem_wf32(A_CAM_CUR + 0xC, cx);
        mem_wf32(A_CAM_CUR + 0x14, cx);
        mem_wf32(A_CAM_CUR + 0x0, eye_x);
        mem_wf32(A_CAM_CUR + 0x4, eye_y);
        mem_wf32(A_CAM_CUR + 0x8, eye_x);
        mem_wf32(A_CAM_CUR + 0x10, cy);
        eye_z = eye_x;
        break;
    case 6:
        eye_x = 250.0f;
        eye_y = 350.0f;
        eye_z = eye_x;
        break;
    case 7:
        eye_x = cx + 100.0f;
        eye_y = cy + 300.0f;
        eye_z = cz + 200.0f;
        break;
    case 8:
        eye_y = 300.0f;
        eye_z = cz;
        eye_x = cx + 400.0f;
        if (!far)
            eye_y = 200.0f;
        break;
    case 9:
        eye_x = cx - 400.0f;
        eye_y = 300.0f;
        eye_z = cz + 100.0f;
        if (!far)
            eye_y = 150.0f;
        break;
    case 10:
        eye_y = 400.0f;
        eye_x = cx;
        eye_z = cz + 300.0f;
        if (!far)
            eye_y = 130.0f;
        break;
    case 11:
        eye_x = cx;
        eye_z = cz + 100.0f;
        if (far)
            eye_y = 400.0f;
        else
            eye_y = 700.0f - cy;
        break;
    case 12:
        eye_x = cx + 10.0f;
        eye_z = cz + 100.0f;
        if (far) {
            eye_y = 400.0f;
            break;
        }
        eye_y = 180.0f - cy;
        if (eye_y < 60.0f)
            eye_z = (cz + 300.0f) - cy;
        else
            eye_y = 400.0f;
        if (!(mem_u16(SHOT_FRAMES) < 41)) {
            s32 roll = (s32)rng_main();
            mem_w16(SHOT, (u16)(roll % 5 + 7));
        }
        break;
    case 13: {  // an orbit of 300 around the centre at the angle set by event 8
        f32 radius = 300.0f;  // f20
        f32 orbit_x = sinf_n64(mem_f32(SHOT_ANGLE)) * radius;
        eye_x = cx + orbit_x;
        f32 orbit_z = cosf_n64(mem_f32(SHOT_ANGLE)) * radius;
        eye_y = 400.0f;
        eye_z = cz - orbit_z;
        if (!far)
            eye_y = 130.0f;
        break;
    }
    case 14: {  // from slot 1's point (0x800F9ABC), whatever slots[] holds
        cz = 30.0f - mem_f32(SLOT_POINTS + 20 + 8);
        cy = mem_f32(SLOT_POINTS + 20 + 4);
        eye_y = 50.0f - cy;
        cx = mem_f32(SLOT_POINTS + 20);
        eye_x = cx;
        eye_z = cz + 20.0f;
        break;
    }
    case 15:
        if (230.0f <= cy) {
            eye_x = cx + 200.0f;
            eye_y = 120.0f;
            eye_z = cz + 200.0f;
        } else {
            eye_y = 400.0f;
            eye_x = cx;
            eye_z = cz + eye_y;
        }
        break;
    case 16:
        eye_y = cy + 400.0f;
        eye_x = cx;
        eye_z = cz + 200.0f;
        break;
    case 17:
        eye_y = 150.0f;
        eye_x = 0.0f;
        if (0.0f <= cz) {
            eye_z = 430.0f;
        } else {
            eye_x = -430.0f;
            eye_z = 0.0f;
            if (0.0f <= cx)
                eye_x = 430.0f;
        }
        break;
    case 18:
        if (230.0f <= cy) {
            eye_x = -430.0f;
            if (0.0f <= cx)
                eye_x = 430.0f;
            eye_y = 600.0f;
            eye_z = -430.0f;
            if (0.0f <= cz)
                eye_z = 430.0f;
        } else {
            eye_x = -480.0f;
            if (0.0f <= cx)
                eye_x = 480.0f;
            eye_y = 120.0f;
            eye_z = cz + 150.0f;
        }
        break;
    default: {  // no shot (0, 19, ...): the follow framing by the pull level
        if ((u16)point_in_ring_area(cx, cz) == 0) {
            cx = (f32)((f64)cx * 0.9);  // 0x800E42A0
            cz = (f32)((f64)cz * 0.9);
        }
        f32 pull_level = mem_f32(A_CAM_PULL);
        eye_y = pull_level * 40.0f + 300.0f;
        f32 pull_distance = pull_level * 80.0f;
        eye_x = cx;
        eye_z = (cz + 350.0f) + pull_distance;
        // Model block +0x10 (No Mercy's ModelBlock.translation.y, 2852-byte blocks at A_MODELS): 0 on the floor.
        bool deep = false;
        if (mem_f32(A_MODELS + 0x10 + 2852u * slots[0]) == 0.0f &&
            280.0 <= (f64)mem_f32(SLOT_POINTS + 20u * slots[0] + 8))  // 0x800E42A8
            deep = true;
        else if (mem_f32(A_MODELS + 0x10 + 2852u * slots[1]) == 0.0f &&
                 280.0 <= (f64)mem_f32(SLOT_POINTS + 20u * slots[1] + 8))  // 0x800E42B0
            deep = true;
        if (deep && ((f64)mem_f32(SLOT_POINTS + 20u * slots[0] + 8) <= 400.0 ||
                     (f64)mem_f32(SLOT_POINTS + 20u * slots[1] + 8) <= 400.0)) {  // 0x800E42B8
            cz = cz + 50.0f;
            eye_y = eye_y + 200.0f;
            eye_z = eye_z - 200.0f;
            cz = (f32)((f64)cz * 1.3);  // 0x800E42C0
        }
        break;
    }
    }

    // ---- limit the swing around the look-at point ----
    // The bearings, each wrapped into [0, 2 pi) inline (No Mercy's angle_wrap_f).
    f32 cur_angle = func_80003A3C(mem_f32(A_CAM_CUR + 0x0) - mem_f32(A_CAM_CUR + 0xC),
                                  mem_f32(A_CAM_CUR + 0x8) - mem_f32(A_CAM_CUR + 0x14));  // s0
    while (6.283185307179586 < (f64)cur_angle)  // 0x800E42C8
        cur_angle = (f32)((f64)cur_angle - 6.283185307179586);
    while (cur_angle < 0.0f)  // 0x800E42D0
        cur_angle = (f32)((f64)cur_angle + 6.283185307179586);
    f32 new_angle = func_80003A3C(eye_x - cx, eye_z - cz);  // f28
    while (6.283185307179586 < (f64)new_angle)  // 0x800E42D8
        new_angle = (f32)((f64)new_angle - 6.283185307179586);
    while (new_angle < 0.0f)  // 0x800E42E0
        new_angle = (f32)((f64)new_angle + 6.283185307179586);
    f32 turn = cur_angle - new_angle;  // f20
    f64 turn_double = (f64)turn;
    if (3.141592653589793 < turn_double)  // 0x800E42E8
        turn = (f32)(turn_double - 6.283185307179586);
    else if (turn_double < -3.141592653589793)  // 0x800E42F8
        turn = (f32)(turn_double + 6.283185307179586);
    if (1.5707963267948966 < (f64)absf_b(turn)) {  // 0x800E4308
        f64 half_turn = (f64)turn * 0.5;  // 0x800E4310
        f32 dz_sq = eye_z - cz;
        dz_sq = dz_sq * dz_sq;
        f32 dx_sq = eye_x - cx;
        dx_sq = dx_sq * dx_sq;
        new_angle = (f32)((f64)new_angle + half_turn);
        f32 radius = sqrtf_n64(dx_sq + dz_sq);
        eye_x = cx + radius * sinf_n64(new_angle);
        eye_z = cz + radius * cosf_n64(new_angle);
    } else if ((f64)cur_angle != 0.0) {
        if (mem_s16(SHOT) == 0)
            mem_w16(SHOT, 19);
    }

    // ---- take the target ----
    f32 move_x = mem_f32(A_CAM_CUR + 0x0) - eye_x;  // f28
    f32 move_z = mem_f32(A_CAM_CUR + 0x8) - eye_z;  // s6
    if (!(mem_s16(SHOT) < 4) || 80.0f <= sqrtf_n64(move_x * move_x + move_z * move_z)) {
        mem_wf32(A_CAM_GOAL + 0x0, eye_x);
        mem_wf32(A_CAM_GOAL + 0x4, eye_y);
        mem_wf32(A_CAM_GOAL + 0x8, eye_z);
        mem_wf32(A_CAM_GOAL + 0xC, cx);
        mem_wf32(A_CAM_GOAL + 0x10, cy);
        mem_wf32(A_CAM_GOAL + 0x14, cz);
    }
    if (!(request & cam_request::Snap)) {
        // No Mercy's camera_smooth, inline and unrolled over the six values (each with its own 0.1,
        // 0x800E4318-0x800E4340).
        for (u32 i = 0; i < 6; i++) {
            f32 step = (f32)((f64)(mem_f32(A_CAM_CUR + 4 * i) - mem_f32(A_CAM_GOAL + 4 * i)) * 0.1);
            if (0.1 <= (f64)absf_b(step))
                mem_wf32(A_CAM_CUR + 4 * i, mem_f32(A_CAM_CUR + 4 * i) - step);
            else
                mem_wf32(A_CAM_CUR + 4 * i, mem_f32(A_CAM_GOAL + 4 * i));
        }
    } else {
        for (u32 i = 0; i < 6; i++)
            mem_wf32(A_CAM_CUR + 4 * i, mem_f32(A_CAM_GOAL + 4 * i));
    }
    // No Mercy's camera_set, inline: the camera block 0x800EB37C (No Mercy's A_CAM_VIEW_BLOCK), both z negated.
    mem_wf32(A_CAM_VIEW_BLOCK, mem_f32(A_CAM_CUR));
    mem_wf32(0x800EB380, mem_f32(A_CAM_CUR + 4));
    mem_wf32(A_CAM_VIEW_TARGET, mem_f32(A_CAM_CUR + 12));
    mem_wf32(A_CAM_VIEW_TARGET + 4, mem_f32(A_CAM_CUR + 16));
    mem_wf32(0x800EB384, -mem_f32(A_CAM_CUR + 8));
    mem_wf32(A_CAM_VIEW_TARGET + 8, -mem_f32(A_CAM_CUR + 20));
}

}  // namespace revenge
