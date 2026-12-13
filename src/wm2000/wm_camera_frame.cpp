// wm_camera_frame.cpp: see README.md. Ported by difference from src/nomercy/nm_camera_frame.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800EBEFC: frames the two wrestlers slots[0] (a) and slots[1] (b) (camera_update's list of slots in play),
// with a scripted shot when one is running. `request_word` is camera_update's request word: nonzero asks for shot
// request_word & 0x3F (cam_request::Preset); bit 0x80 (cam_request::Snap) snaps (no easing).
// No Mercy: camera_frame_pair (0x800E38A4). The default framing's eye height is 300 + 40 x pull (No Mercy 200);
// the angle wraps, camera_smooth and camera_set are inlined; the slot points are 0x80158720 and the model block's
// +0x10 word stands for No Mercy's g_models[].translation.y. Otherwise no difference found.
// - Spread: the larger of |dx| x 1.1, |dy|, |dz| between the two points, x 0.02; the centre (cx, cy, -cz). Pull
//   level 2 / 4 under spread 5 (2 when |dy| < 150); with cz >= -280: 8 under 12, 16 under 19 (cx / cz halved),
//   else 21 (cx / cz zeroed); else spread x 0.8. Eased a tenth a frame into A_CAM_PULL (set at once with 0x80).
// - Shot choice: a request word starts its shot (or counts frames on the same one). Else the two wrestlers'
//   animation events (for a wrestler whose opponent's bit is set in wrestlers_status_bits) are ORed: none clears
//   the shot; while a shot holds its frames count; else under 9 a random shot 7-11 (not the last), then event 8
//   keeps it only with framing class 0x10 (10 becomes 13, the orbit angle along the line between them) and other
//   events drop it when the two are over 180 apart; event 9 picks 15-18; 10 and up clear it.
// - Shots 1-18 as No Mercy's; the default (0, 19+): eye height 300 + 40 x pull, distance cz + 350 + 80 x pull
//   (cx / cz x 0.9 outside the ring area), raised 200 / 200 closer / look-at z (+50) x 1.3 when a grounded
//   wrestler is at z >= 280 and one is at z <= 400.
// - A turn of more than 90 degrees around the look-at swings the eye halfway; a smaller one with a nonzero current
//   bearing sets shot 19 when none runs.
// - The target is taken when shot >= 4 or it is 80 or more from the current eye x / z and look-at height; a look-at
//   height of 250 or more is stored x 1.15. Then each of the six eases a tenth (or snaps with 0x80) and the view
//   block is set.
void camera_frame_pair(s16 request_word, u16 *slots) {
    // Locals for the globals of this function (No Mercy's names):
    const u32 points = A_SLOT_POINTS;         // f32[4][5]: the slot points (No Mercy A_SLOT_POINTS)
    const u32 shot_addr = 0x8014CCC4;      // s16: the scripted shot (No Mercy A_CAM_SHOT 0x80144CB4)
    const u32 shot_on_addr = 0x8014CCC6;   // u16: 1 while a shot holds (No Mercy A_CAM_SHOT_ON)
    const u32 shot_last_addr = 0x8014CCC2; // s16: the last random shot 7-11 (No Mercy A_CAM_SHOT_LAST)
    const u32 frames_addr = 0x80158702;    // u16: frames the shot has held (No Mercy A_CAM_SHOT_FRAMES)
    const u32 angle_addr = 0x80158704;     // f32: shot 13's orbit angle (No Mercy A_CAM_SHOT_ANGLE)
    const u32 out_addr = A_CAM_OUT;       // f32[6]: the copy handed to camera_set (No Mercy A_CAM_OUT)

    u16 request = (u16)request_word;  // sh a0 / lhu 22(sp)
    u32 point_a = points + 20u * slots[0];
    u32 point_b = points + 20u * slots[1];

    f32 span_x = (f32)((f64)absf_b(mem_f32(point_a) - mem_f32(point_b)) * 1.1);  // s0, 0x8014F458
    f32 dy = absf_b(mem_f32(point_a + 4) - mem_f32(point_b + 4));               // f28
    f32 dz = absf_b(mem_f32(point_a + 8) - mem_f32(point_b + 8));               // s6
    f32 span = dz;
    if (dz < span_x)
        span = span_x;
    if (span < dy)
        span = dy;
    f32 spread = (f32)((f64)span * 0.02);                                         // 0x8014F460
    f32 cx = (f32)((f64)(mem_f32(point_a) + mem_f32(point_b)) * 0.5);             // s3: look-at x
    f32 cy = (f32)((f64)(mem_f32(point_a + 4) + mem_f32(point_b + 4)) * 0.5);     // fp: look-at y
    f32 cz = (f32)((f64)(-(mem_f32(point_a + 8) + mem_f32(point_b + 8))) * 0.5);  // f30 (camera_set negates it)
    f32 pull;  // f4
    if ((f64)spread < 5.0) {
        pull = 4.0f;
        if ((f64)dy < 150.0)
            pull = 2.0f;
    } else if (-280.0 <= (f64)cz) {
        if ((f64)spread < 12.0) {
            pull = 8.0f;
        } else if ((f64)spread < 19.0) {
            cx = (f32)((f64)cx * 0.5);
            pull = 16.0f;
            cz = (f32)((f64)cz * 0.5);
        } else {
            pull = 21.0f;
            cz = 0.0f;
            cx = cz;
        }
    } else {
        pull = (f32)((f64)spread * 0.8);  // 0x8014F498
    }
    if (!(request & cam_request::Snap)) {
        f32 pull_prev = mem_f32(A_CAM_PULL);
        mem_wf32(A_CAM_PULL, (f32)((f64)pull_prev - (f64)(pull_prev - pull) * 0.1));  // 0x8014F4A0
    } else {
        mem_wf32(A_CAM_PULL, pull);
    }
    f32 gap = sqrtf_n64(span_x * span_x + dz * dz);  // f20
    s32 in_a = point_in_ring_area(mem_f32(point_a), mem_f32(point_a + 8));
    s32 in_b = point_in_ring_area(mem_f32(point_b), mem_f32(point_b + 8));
    s32 outside_ring = ((u16)in_a == 0) | ((u16)in_b == 0);  // s7

    // ---- the shot ----
    if ((s16)request != 0) {
        if (mem_u16(shot_on_addr) != 0 && mem_s16(shot_addr) == (s32)(request & cam_request::Preset)) {
            mem_w16(frames_addr, (u16)(mem_u16(frames_addr) + 1));
        } else {
            mem_w16(frames_addr, 0);
            mem_w16(shot_addr, (u16)(request & cam_request::Preset));
            mem_w16(shot_on_addr, 1);
        }
    } else {
        u32 events = 0;  // s2
        u32 status_bits = wrestlers_status_bits() & 0xFFFF;  // s5
        for (u32 i = 0; i < 2; i++) {
            s32 opponent_slot = wrestler_opponent_slot((s16)slots[i]);
            if ((status_bits >> ((u32)opponent_slot & 31)) & 1)
                events |= anim_slot_event((s16)slots[i]);
        }
        u32 event = events & 0xFFFF;
        if (event == 0) {
            mem_w16(shot_on_addr, 0);
            mem_w16(shot_addr, 0);
        } else if (mem_u16(shot_on_addr) != 0) {
            mem_w16(frames_addr, (u16)(mem_u16(frames_addr) + 1));
        } else {
            mem_w16(shot_on_addr, 1);
            if (event < 9) {
                s32 shot;
                do {
                    shot = (s32)rng_main() % 5 + 7;
                    mem_w16(shot_addr, (u16)shot);
                } while ((s16)shot == mem_s16(shot_last_addr));
                mem_w16(shot_last_addr, (u16)shot);
                if (event != 8) {
                    if (180.0 < (f64)gap)  // 0x8014F4A8
                        mem_w16(shot_addr, 0);
                } else {
                    s32 framing_class = camera_state_class((s16)slots[0]);
                    framing_class |= camera_state_class((s16)slots[1]);
                    if (!(framing_class & 0x10)) {
                        mem_w16(shot_on_addr, 0);
                        mem_w16(shot_addr, 0);
                    } else {
                        if (mem_s16(shot_addr) == 10)
                            mem_w16(shot_addr, 13);
                        f32 angle;
                        if (camera_state_class((s16)slots[0]) & 0x10) {
                            u32 first_point = points + 20u * slots[0];
                            u32 second_point = points + 20u * slots[1];
                            angle = func_80004228(mem_f32(first_point) - mem_f32(second_point), -dz);  // atan2
                        } else {
                            u32 second_point = points + 20u * slots[1];
                            u32 first_point = points + 20u * slots[0];
                            angle = func_80004228(mem_f32(second_point) - mem_f32(first_point), -dz);  // atan2
                        }
                        mem_wf32(angle_addr, angle);
                    }
                }
            } else {
                mem_w16(shot_addr, 0);
                if (event == 9) {
                    s32 roll = (s32)rng_main();
                    mem_w16(shot_addr, (u16)(roll % 4 + 15));
                }
            }
            mem_w16(frames_addr, 0);
        }
    }

    // ---- the target for the shot ----
    f32 eye_x;  // f24
    f32 eye_y;  // f22
    f32 eye_z;  // f26 (camera_set negates it)
    s32 shot_index = (s16)(mem_u16(shot_addr) - 1);
    switch ((u32)shot_index < 18 ? shot_index + 1 : 0) {  // jump table 0x8014F4B0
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
        if (!outside_ring)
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
        if (!outside_ring)
            eye_y = 200.0f;
        break;
    case 9:
        eye_x = cx - 400.0f;
        eye_y = 300.0f;
        eye_z = cz + 100.0f;
        if (!outside_ring)
            eye_y = 150.0f;
        break;
    case 10:
        eye_y = 400.0f;
        eye_x = cx;
        eye_z = cz + 300.0f;
        if (!outside_ring)
            eye_y = 130.0f;
        break;
    case 11:
        eye_x = cx;
        eye_z = cz + 100.0f;
        if (outside_ring)
            eye_y = 400.0f;
        else
            eye_y = 700.0f - cy;
        break;
    case 12:
        eye_x = cx + 10.0f;
        eye_z = cz + 100.0f;
        if (outside_ring) {
            eye_y = 400.0f;
            break;
        }
        eye_y = 180.0f - cy;
        if (eye_y < 60.0f)
            eye_z = (cz + 300.0f) - cy;
        else
            eye_y = 400.0f;
        if (!(mem_u16(frames_addr) < 41)) {
            s32 roll = (s32)rng_main();
            mem_w16(shot_addr, (u16)(roll % 5 + 7));
        }
        break;
    case 13: {  // an orbit of 300 around the centre at the angle set by event 8
        f32 radius = 300.0f;  // f20
        f32 orbit_x = sinf_n64(mem_f32(angle_addr)) * radius;
        eye_x = cx + orbit_x;
        f32 orbit_z = cosf_n64(mem_f32(angle_addr)) * radius;
        eye_y = 400.0f;
        eye_z = cz - orbit_z;
        if (!outside_ring)
            eye_y = 130.0f;
        break;
    }
    case 14: {  // from slot 1's point (0x80158734)
        cz = 30.0f - mem_f32(points + 20 + 8);
        cy = mem_f32(points + 20 + 4);
        eye_y = 50.0f - cy;
        cx = mem_f32(points + 20);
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
    default: {  // no shot (0, 19, ...): the follow framing by the pull-back level
        if ((u16)point_in_ring_area(cx, cz) == 0) {
            cx = (f32)((f64)cx * 0.9);  // 0x8014F4F8
            cz = (f32)((f64)cz * 0.9);
        }
        f32 pull_level = mem_f32(A_CAM_PULL);
        eye_y = pull_level * 40.0f + 300.0f;  // No Mercy: + 200
        f32 pull_distance = pull_level * 80.0f;
        eye_x = cx;
        eye_z = (cz + 350.0f) + pull_distance;
        // The model block's +0x10 word (A_MODELS + 0x10, 2480 bytes a slot; No Mercy g_models[].translation.y).
        bool deep = false;
        if (mem_f32(A_MODELS + 0x10 + 2480u * slots[0]) == 0.0f &&
            280.0 <= (f64)mem_f32(points + 20u * slots[0] + 8))
            deep = true;  // 0x8014F500
        else if (mem_f32(A_MODELS + 0x10 + 2480u * slots[1]) == 0.0f &&
                 280.0 <= (f64)mem_f32(points + 20u * slots[1] + 8))
            deep = true;  // 0x8014F508
        if (deep && ((f64)mem_f32(points + 20u * slots[0] + 8) <= 400.0 ||
                     (f64)mem_f32(points + 20u * slots[1] + 8) <= 400.0)) {  // 0x8014F510
            cz = cz + 50.0f;
            eye_y = eye_y + 200.0f;
            eye_z = eye_z - 200.0f;
            cz = (f32)((f64)cz * 1.3);  // 0x8014F518
        }
        break;
    }
    }

    // ---- limit the swing around the look-at point ----
    // Both bearings are wrapped into [0, 2 pi] inline (No Mercy calls angle_wrap_f): 2 pi off in double while
    // above 2 pi, 2 pi on while below 0, rounding to f32 after each step.
    f32 cur_ang = func_80004228(mem_f32(A_CAM_CUR + 0x0) - mem_f32(A_CAM_CUR + 0xC),
                                mem_f32(A_CAM_CUR + 0x8) - mem_f32(A_CAM_CUR + 0x14));  // atan2 -> s0
    f64 as_double = (f64)cur_ang;
    while (6.283185307179586 < as_double) {  // 0x8014F520
        as_double = as_double - 6.283185307179586;
        cur_ang = (f32)as_double;
        as_double = (f64)cur_ang;
    }
    if (cur_ang < 0.0f) {
        as_double = (f64)cur_ang;
        for (;;) {
            as_double = as_double + 6.283185307179586;  // 0x8014F528
            cur_ang = (f32)as_double;
            if (!(cur_ang < 0.0f))
                break;
            as_double = (f64)cur_ang;
        }
    }
    f32 new_ang = func_80004228(eye_x - cx, eye_z - cz);  // atan2 -> f28
    as_double = (f64)new_ang;
    while (6.283185307179586 < as_double) {  // 0x8014F530
        as_double = as_double - 6.283185307179586;
        new_ang = (f32)as_double;
        as_double = (f64)new_ang;
    }
    if (new_ang < 0.0f) {
        for (;;) {
            as_double = as_double + 6.283185307179586;  // 0x8014F538
            new_ang = (f32)as_double;
            if (!(new_ang < 0.0f))
                break;
            as_double = (f64)new_ang;
        }
    }
    f32 turn = cur_ang - new_ang;  // f20
    f64 turn_double = (f64)turn;
    if (3.141592653589793 < turn_double)  // 0x8014F540
        turn = (f32)(turn_double - 6.283185307179586);
    else if (turn_double < -3.141592653589793)  // 0x8014F550
        turn = (f32)(turn_double + 6.283185307179586);
    if (1.5707963267948966 < (f64)absf_b(turn)) {  // 0x8014F560
        f64 half_turn = (f64)turn * 0.5;  // 0x8014F568
        f32 dz_sq = eye_z - cz;
        dz_sq = dz_sq * dz_sq;
        f32 dx_sq = eye_x - cx;
        dx_sq = dx_sq * dx_sq;
        new_ang = (f32)((f64)new_ang + half_turn);
        f32 radius = sqrtf_n64(dx_sq + dz_sq);
        eye_x = cx + radius * sinf_n64(new_ang);
        eye_z = cz + radius * cosf_n64(new_ang);
    } else if ((f64)cur_ang != 0.0) {
        if (mem_s16(shot_addr) == 0)
            mem_w16(shot_addr, 19);
    }

    // ---- take the target ----
    f32 move_x = mem_f32(A_CAM_CUR + 0x0) - eye_x;   // s0
    f32 move_y = mem_f32(A_CAM_CUR + 0x10) - cy;     // f28: the look-at height, with the eye's x / z
    f32 move_z = mem_f32(A_CAM_CUR + 0x8) - eye_z;   // s6
    if (!(mem_s16(shot_addr) < 4) || 80.0f <= sqrtf_n64((move_x * move_x + move_y * move_y) + move_z * move_z)) {
        mem_wf32(A_CAM_GOAL + 0x0, eye_x);
        mem_wf32(A_CAM_GOAL + 0x4, eye_y);
        mem_wf32(A_CAM_GOAL + 0x8, eye_z);
        mem_wf32(A_CAM_GOAL + 0xC, cx);
        mem_wf32(A_CAM_GOAL + 0x10, cy);
        mem_wf32(A_CAM_GOAL + 0x14, cz);
    }
    if (250.0f <= cy)
        mem_wf32(A_CAM_GOAL + 0x10, (f32)((f64)cy * 1.15));  // 0x8014F570
    if (!(request & cam_request::Snap)) {
        // No Mercy's camera_smooth, inlined (unrolled six times; the 0.1s are 0x8014F578 .. 0x8014F5A0).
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
    // The values copied to 0x801588B8 (No Mercy A_CAM_OUT) and camera_set(0x801588B8), inlined.
    for (u32 i = 0; i < 6; i++)
        mem_wf32(out_addr + 4 * i, mem_f32(A_CAM_CUR + 4 * i));
    mem_wf32(A_CAM_VIEW_BLOCK + 4, mem_f32(out_addr + 4));
    mem_wf32(A_CAM_VIEW_TARGET, mem_f32(out_addr + 12));
    mem_wf32(A_CAM_VIEW_TARGET + 4, mem_f32(out_addr + 16));
    mem_wf32(A_CAM_VIEW_BLOCK + 8, -mem_f32(out_addr + 8));
    mem_wf32(A_CAM_VIEW_BLOCK, mem_f32(out_addr));
    mem_wf32(A_CAM_VIEW_TARGET + 8, -mem_f32(out_addr + 20));
}

}  // namespace wm2000
