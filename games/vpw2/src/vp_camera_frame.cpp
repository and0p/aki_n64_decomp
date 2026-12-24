// vp_camera_frame.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_camera_frame.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F11A4: frames the two wrestlers slots[0] (a) and slots[1] (b), with a scripted shot when one is running.
// No Mercy: camera_frame_pair (0x800E38A4).
// - The default framing's eye height is pull x 40 + 300 (No Mercy + 200).
// - The bearing wrap (No Mercy's angle_wrap_f), the six eases (camera_smooth) and camera_set are inline here, same
//   arithmetic; the atan2 is atan2f_n64 (No Mercy calls atan2f 0x800055D8).
// - The model blocks are 2480 bytes here (No Mercy 2852). Addresses differ throughout.
// `word` is the camera request word: nonzero asks for shot word & 0x3F; bit 0x80 snaps (no easing).
// - Spread: the larger of |dx| x 1.1, |dy|, |dz| between the two joint-0 points (0x8015D7B0, 20 bytes a slot), x 0.02;
//   the centre (cx, cy, -cz). Pull-back level: 2 (dy under 150) or 4 under spread 5; with the centre's z >= -280: 8
//   under 12, 16 under 19 (cx / cz halved), else 21 (cx / cz zeroed); else spread x 0.8. Eased a tenth a frame into
//   0x8015D910 (set at once with 0x80).
// - Shot choice (0x80152100) as No Mercy: a request starts its shot (or counts frames on the same one); else the two
//   wrestlers' animation events pick:
//   - none clears it;
//   - under 9: a random shot 7-11 (not the last), event 8 keeping it only for framing class 0x10 (shot 10 becomes
//     13, its orbit angle along the line between them), other events dropping it when the two are over 180 apart;
//   - event 9: a random shot 15-18; 10 and up clear it.
// - Shots 1-18 as No Mercy; the default framing is eye height 300 + 40 x pull, distance cz + 350 + 80 x pull (raised
//   200, 200 closer and look-at z (+50) x 1.3 when a grounded wrestler is at z >= 280 and one is at z <= 400).
// - A turn of more than 90 degrees between the current and new eye bearings swings the eye only halfway; after a
//   smaller turn shot 19 is set when no shot runs and the current eye's bearing is not exactly 0. With shot < 4 the
//   target is taken only when 80 or more from the current eye / look height; a look-at height of 250 or more is stored
//   x 1.15. Then each current value moves a tenth of the way (or a straight copy with 0x80) and the block goes to the
//   camera (both z negated).
void camera_frame_pair(s16 word, u16 *slots) {
    const u32 A_CAM_SHOT = 0x80152100;         // s16: the scripted shot (No Mercy 0x80144CB4)
    const u32 A_CAM_SHOT_ON = 0x80152102;      // u16: 1 while a shot holds (No Mercy 0x80144CB6)
    const u32 A_CAM_SHOT_LAST = 0x801520FE;    // s16: the last random shot 7-11 (No Mercy 0x80144CB2)
    const u32 A_CAM_SHOT_FRAMES = 0x8015D792;  // u16: frames the shot has held (No Mercy 0x80158EA2)
    const u32 A_CAM_SHOT_ANGLE = 0x8015D794;   // f32: shot 13's orbit angle (No Mercy 0x80158EA4)

    u16 request = (u16)word;  // sh a0 / lhu 22(sp)
    u32 point_a = A_SLOT_POINTS + 20u * slots[0];
    u32 point_b = A_SLOT_POINTS + 20u * slots[1];

    f32 wide_dx = (f32)((f64)absf_b(mem_f32(point_a) - mem_f32(point_b)) * 1.1);  // s0, 0x80154988
    f32 dy = absf_b(mem_f32(point_a + 4) - mem_f32(point_b + 4));                 // f28
    f32 dz = absf_b(mem_f32(point_a + 8) - mem_f32(point_b + 8));                 // s6
    f32 span = dz;
    if (dz < wide_dx)
        span = wide_dx;
    if (span < dy)
        span = dy;
    f32 spread = (f32)((f64)span * 0.02);                                         // 0x80154990
    f32 cx = (f32)((f64)(mem_f32(point_a) + mem_f32(point_b)) * 0.5);             // s3: look-at x
    f32 cy = (f32)((f64)(mem_f32(point_a + 4) + mem_f32(point_b + 4)) * 0.5);     // fp: look-at y
    // f30: look-at z (negated for the camera)
    f32 cz = (f32)((f64)(-(mem_f32(point_a + 8) + mem_f32(point_b + 8))) * 0.5);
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
        pull = (f32)((f64)spread * 0.8);  // 0x801549C8
    }
    if (!(request & cam_request::Snap)) {
        f32 old_pull = mem_f32(A_CAM_PULL);
        mem_wf32(A_CAM_PULL, (f32)((f64)old_pull - (f64)(old_pull - pull) * 0.1));  // 0x801549D0
    } else {
        mem_wf32(A_CAM_PULL, pull);
    }
    f32 gap = sqrtf_n64(wide_dx * wide_dx + dz * dz);  // f20
    s32 lod_a = point_in_ring_area(mem_f32(point_a), mem_f32(point_a + 8));
    s32 lod_b = point_in_ring_area(mem_f32(point_b), mem_f32(point_b + 8));
    s32 either_lod_zero = ((u16)lod_a == 0) | ((u16)lod_b == 0);  // s7

    // ---- the shot ----
    if (request != 0) {
        if (mem_u16(A_CAM_SHOT_ON) != 0 && mem_s16(A_CAM_SHOT) == (s32)(request & cam_request::Preset)) {
            mem_w16(A_CAM_SHOT_FRAMES, (u16)(mem_u16(A_CAM_SHOT_FRAMES) + 1));
        } else {
            mem_w16(A_CAM_SHOT_FRAMES, 0);
            mem_w16(A_CAM_SHOT, (u16)(request & cam_request::Preset));
            mem_w16(A_CAM_SHOT_ON, 1);
        }
    } else {
        u32 events = 0;                               // s2
        u32 live = wrestlers_status_bits() & 0xFFFF;  // s5
        for (u32 i = 0; i < 2; i++) {
            s32 opp_slot = wrestler_opponent_slot(slots[i]);
            if ((live >> (opp_slot & 31)) & 1)
                events |= anim_slot_event((s16)slots[i]);
        }
        u32 event = events & 0xFFFF;
        if (event == 0) {
            mem_w16(A_CAM_SHOT_ON, 0);
            mem_w16(A_CAM_SHOT, 0);
        } else if (mem_u16(A_CAM_SHOT_ON) != 0) {
            mem_w16(A_CAM_SHOT_FRAMES, (u16)(mem_u16(A_CAM_SHOT_FRAMES) + 1));
        } else {
            mem_w16(A_CAM_SHOT_ON, 1);
            if (event < 9) {
                s32 shot;
                do {
                    shot = (s32)rng_main() % 5 + 7;
                    mem_w16(A_CAM_SHOT, (u16)shot);
                } while ((s16)shot == mem_s16(A_CAM_SHOT_LAST));
                mem_w16(A_CAM_SHOT_LAST, (u16)shot);
                if (event != 8) {
                    if (180.0 < (f64)gap)  // 0x801549D8
                        mem_w16(A_CAM_SHOT, 0);
                } else {
                    s32 camera_class = camera_state_class(slots[0]);
                    camera_class |= camera_state_class(slots[1]);
                    if (!(camera_class & 0x10)) {
                        mem_w16(A_CAM_SHOT_ON, 0);
                        mem_w16(A_CAM_SHOT, 0);
                    } else {
                        if (mem_s16(A_CAM_SHOT) == 10)
                            mem_w16(A_CAM_SHOT, 13);
                        f32 orbit_angle;
                        if (camera_state_class(slots[0]) & 0x10) {
                            u32 from = A_SLOT_POINTS + 20u * slots[0];
                            u32 to = A_SLOT_POINTS + 20u * slots[1];
                            orbit_angle = atan2f_n64(mem_f32(from) - mem_f32(to), -dz);
                        } else {
                            u32 from = A_SLOT_POINTS + 20u * slots[1];
                            u32 to = A_SLOT_POINTS + 20u * slots[0];
                            orbit_angle = atan2f_n64(mem_f32(from) - mem_f32(to), -dz);
                        }
                        mem_wf32(A_CAM_SHOT_ANGLE, orbit_angle);
                    }
                }
            } else {
                mem_w16(A_CAM_SHOT, 0);
                if (event == 9) {
                    s32 roll = (s32)rng_main();
                    mem_w16(A_CAM_SHOT, (u16)(roll % 4 + 15));
                }
            }
            mem_w16(A_CAM_SHOT_FRAMES, 0);
        }
    }

    // ---- the target for the shot ----
    f32 eye_x;  // f24
    f32 eye_y;  // f22
    f32 eye_z;  // f26 (negated for the camera)
    s32 shot_index = (s16)(mem_u16(A_CAM_SHOT) - 1);
    switch ((u32)shot_index < 18 ? shot_index + 1 : 0) {  // jump table 0x801549E0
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
        if (!either_lod_zero)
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
        if (!either_lod_zero)
            eye_y = 200.0f;
        break;
    case 9:
        eye_x = cx - 400.0f;
        eye_y = 300.0f;
        eye_z = cz + 100.0f;
        if (!either_lod_zero)
            eye_y = 150.0f;
        break;
    case 10:
        eye_y = 400.0f;
        eye_x = cx;
        eye_z = cz + 300.0f;
        if (!either_lod_zero)
            eye_y = 130.0f;
        break;
    case 11:
        eye_x = cx;
        eye_z = cz + 100.0f;
        if (either_lod_zero)
            eye_y = 400.0f;
        else
            eye_y = 700.0f - cy;
        break;
    case 12:
        eye_x = cx + 10.0f;
        eye_z = cz + 100.0f;
        if (either_lod_zero) {
            eye_y = 400.0f;
            break;
        }
        eye_y = 180.0f - cy;
        if (eye_y < 60.0f)
            eye_z = (cz + 300.0f) - cy;
        else
            eye_y = 400.0f;
        if (!(mem_u16(A_CAM_SHOT_FRAMES) < 41)) {
            s32 roll = (s32)rng_main();
            mem_w16(A_CAM_SHOT, (u16)(roll % 5 + 7));
        }
        break;
    case 13: {  // an orbit of 300 around the centre at the angle set by event 8
        f32 radius = 300.0f;  // f20
        f32 orbit_x = sinf_n64(mem_f32(A_CAM_SHOT_ANGLE)) * radius;
        eye_x = cx + orbit_x;
        f32 orbit_z = cosf_n64(mem_f32(A_CAM_SHOT_ANGLE)) * radius;
        eye_y = 400.0f;
        eye_z = cz - orbit_z;
        if (!either_lod_zero)
            eye_y = 130.0f;
        break;
    }
    case 14: {  // from slot 1's point (0x8015D7C4)
        cz = 30.0f - mem_f32(A_SLOT_POINTS + 20 + 8);
        cy = mem_f32(A_SLOT_POINTS + 20 + 4);
        eye_y = 50.0f - cy;
        cx = mem_f32(A_SLOT_POINTS + 20);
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
            cx = (f32)((f64)cx * 0.9);  // 0x80154A28
            cz = (f32)((f64)cz * 0.9);
        }
        f32 pull_now = mem_f32(A_CAM_PULL);
        eye_y = pull_now * 40.0f + 300.0f;  // No Mercy + 200
        f32 pull_back = pull_now * 80.0f;
        eye_x = cx;
        eye_z = (cz + 350.0f) + pull_back;
        bool deep = false;
        if (mem_f32(A_MODEL_TRANS_Y + 2480u * slots[0]) == 0.0f &&
            280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20u * slots[0] + 8))
            deep = true;  // 0x80154A30
        else if (mem_f32(A_MODEL_TRANS_Y + 2480u * slots[1]) == 0.0f &&
                 280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20u * slots[1] + 8))
            deep = true;  // 0x80154A38
        if (deep && ((f64)mem_f32(A_SLOT_POINTS + 20u * slots[0] + 8) <= 400.0 ||
                     (f64)mem_f32(A_SLOT_POINTS + 20u * slots[1] + 8) <= 400.0)) {  // 0x80154A40
            cz = cz + 50.0f;
            eye_y = eye_y + 200.0f;
            eye_z = eye_z - 200.0f;
            cz = (f32)((f64)cz * 1.3);  // 0x80154A48
        }
        break;
    }
    }

    // ---- limit the swing around the look-at point ----
    // The two bearings are wrapped into [0, 2 pi] inline (No Mercy calls angle_wrap_f): 2 pi off in double while
    // above 2 pi, 2 pi on while below 0, rounding to f32 after each step.
    f32 cur_ang = atan2f_n64(mem_f32(A_CAM_CUR + 0x0) - mem_f32(A_CAM_CUR + 0xC),
                                mem_f32(A_CAM_CUR + 0x8) - mem_f32(A_CAM_CUR + 0x14));  // s0
    {
        f64 wrapped = (f64)cur_ang;
        while (6.283185307179586 < wrapped) {  // 0x80154A50
            wrapped = wrapped - 6.283185307179586;
            cur_ang = (f32)wrapped;
            wrapped = (f64)cur_ang;
        }
        if (cur_ang < 0.0f) {
            wrapped = (f64)cur_ang;
            for (;;) {
                wrapped = wrapped + 6.283185307179586;  // 0x80154A58
                cur_ang = (f32)wrapped;
                if (!(cur_ang < 0.0f))
                    break;
                wrapped = (f64)cur_ang;
            }
        }
    }
    f32 new_ang = atan2f_n64(eye_x - cx, eye_z - cz);  // f28
    {
        f64 wrapped = (f64)new_ang;
        while (6.283185307179586 < wrapped) {  // 0x80154A60
            wrapped = wrapped - 6.283185307179586;
            new_ang = (f32)wrapped;
            wrapped = (f64)new_ang;
        }
        if (new_ang < 0.0f) {
            wrapped = (f64)new_ang;
            for (;;) {
                wrapped = wrapped + 6.283185307179586;  // 0x80154A68
                new_ang = (f32)wrapped;
                if (!(new_ang < 0.0f))
                    break;
                wrapped = (f64)new_ang;
            }
        }
    }
    f32 turn = cur_ang - new_ang;  // f20
    f64 turn_double = (f64)turn;
    if (3.141592653589793 < turn_double)
        turn = (f32)(turn_double - 6.283185307179586);
    else if (turn_double < -3.141592653589793)
        turn = (f32)(turn_double + 6.283185307179586);
    if (1.5707963267948966 < (f64)absf_b(turn)) {
        f64 half_turn = (f64)turn * 0.5;  // 0x80154A98
        f32 dz_sq = eye_z - cz;
        dz_sq = dz_sq * dz_sq;
        f32 dx_sq = eye_x - cx;
        dx_sq = dx_sq * dx_sq;
        new_ang = (f32)((f64)new_ang + half_turn);
        f32 radius = sqrtf_n64(dx_sq + dz_sq);
        eye_x = cx + radius * sinf_n64(new_ang);
        eye_z = cz + radius * cosf_n64(new_ang);
    } else if ((f64)cur_ang != 0.0) {
        if (mem_s16(A_CAM_SHOT) == 0)
            mem_w16(A_CAM_SHOT, 19);
    }

    // ---- take the target ----
    f32 move_x = mem_f32(A_CAM_CUR + 0x0) - eye_x;  // s0
    f32 move_y = mem_f32(A_CAM_CUR + 0x10) - cy;    // f28: the look-at height, with the eye's x / z
    f32 move_z = mem_f32(A_CAM_CUR + 0x8) - eye_z;  // s6
    if (!(mem_s16(A_CAM_SHOT) < 4) || 80.0f <= sqrtf_n64((move_x * move_x + move_y * move_y) + move_z * move_z)) {
        mem_wf32(A_CAM_GOAL + 0x0, eye_x);
        mem_wf32(A_CAM_GOAL + 0x4, eye_y);
        mem_wf32(A_CAM_GOAL + 0x8, eye_z);
        mem_wf32(A_CAM_GOAL + 0xC, cx);
        mem_wf32(A_CAM_GOAL + 0x10, cy);
        mem_wf32(A_CAM_GOAL + 0x14, cz);
    }
    if (250.0f <= cy)
        mem_wf32(A_CAM_GOAL + 0x10, (f32)((f64)cy * 1.15));  // 0x80154AA0
    if (!(request & cam_request::Snap)) {
        // Inline in the original (No Mercy calls camera_smooth six times): each current value moves a tenth of the
        // way to its target (doubles 0x80154AA8-0x80154AD0); once the step is under 0.1 it snaps to the target.
        for (u32 i = 0; i < 6; i++) {
            u32 cur = A_CAM_CUR + 4u * i, goal = A_CAM_GOAL + 4u * i;
            f32 step = (f32)((f64)(mem_f32(cur) - mem_f32(goal)) * 0.1);
            if (0.1 <= (f64)absf_b(step))
                mem_wf32(cur, mem_f32(cur) - step);
            else
                mem_wf32(cur, mem_f32(goal));
        }
    } else {
        for (u32 i = 0; i < 6; i++)
            mem_wf32(A_CAM_CUR + 4u * i, mem_f32(A_CAM_GOAL + 4u * i));
    }
    // Inline in the original (No Mercy: the copy to 0x80159058 and camera_set): the current block is copied to
    // A_CAM_OUT and into the camera block with both z negated.
    f32 out_eye_x = mem_f32(A_CAM_CUR + 0x0), out_eye_y = mem_f32(A_CAM_CUR + 0x4);
    f32 out_eye_z = mem_f32(A_CAM_CUR + 0x8);
    f32 out_look_x = mem_f32(A_CAM_CUR + 0xC), out_look_y = mem_f32(A_CAM_CUR + 0x10);
    f32 out_look_z = mem_f32(A_CAM_CUR + 0x14);
    mem_wf32(A_CAM_OUT + 0x0, out_eye_x);
    mem_wf32(A_CAM_OUT + 0x8, out_eye_z);
    mem_wf32(A_CAM_OUT + 0x4, out_eye_y);
    mem_wf32(A_CAM_OUT + 0xC, out_look_x);
    mem_wf32(A_CAM_OUT + 0x10, out_look_y);
    mem_wf32(A_CAM_VIEW_BLOCK + 0x4, out_eye_y);
    mem_wf32(A_CAM_VIEW_BLOCK + 0xC, out_look_x);
    mem_wf32(A_CAM_VIEW_BLOCK + 0x10, out_look_y);
    mem_wf32(A_CAM_VIEW_BLOCK + 0x8, -out_eye_z);
    mem_wf32(A_CAM_OUT + 0x14, out_look_z);
    mem_wf32(A_CAM_VIEW_BLOCK + 0x0, mem_f32(A_CAM_OUT + 0x0));
    mem_wf32(A_CAM_VIEW_BLOCK + 0x14, -out_look_z);
}

}  // namespace vpw2
