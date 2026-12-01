// vp_camera_frame.cpp: see README.md. Ported by difference from src/nomercy/nm_camera_frame.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F11A4: frames the two wrestlers slots[0] (a) and slots[1] (b), with a scripted shot when one is running.
// `word` is the camera request word: nonzero asks for shot word & 0x3F; bit 0x80 snaps (no easing).
// - Spread: the larger of |dx| x 1.1, |dy|, |dz| between the two joint-0 points (0x8015D7B0, 20 bytes a slot), x 0.02;
//   the centre (cx, cy, -cz). Pull-back level: 2 (dy under 150) or 4 under spread 5; with the centre's z >= -280: 8
//   under 12, 16 under 19 (cx / cz halved), else 21 (cx / cz zeroed); else spread x 0.8. Eased a tenth a frame into
//   0x8015D910 (set at once with 0x80).
// - Shot choice (0x80152100) as No Mercy: a request starts its shot (or counts frames on the same one); else the two
//   wrestlers' animation events pick: none clears it; under 9 a random shot 7-11 (not the last), event 8 keeping it only
//   for framing class 0x10 (shot 10 becomes 13, its orbit angle along the line between them), other events dropping it
//   when the two are over 180 apart; event 9 a random shot 15-18; 10 and up clear it.
// - Shots 1-18 as No Mercy; the default framing is eye height 300 + 40 x pull, distance cz + 350 + 80 x pull (raised
//   200, 200 closer and look-at z (+50) x 1.3 when a grounded wrestler is at z >= 280 and one is at z <= 400).
// - A turn of more than 90 degrees between the current and new eye bearings swings the eye only halfway; a smaller
//   nonzero bearing sets shot 19 when no shot runs. With shot < 4 the target is taken only when 80 or more from the
//   current eye / look height; a look-at height of 250 or more is stored x 1.15. Then each current value moves a tenth
//   of the way (or a straight copy with 0x80) and the block goes to the camera (both z negated).
// No Mercy: camera_frame_all (0x800E38A4). The default framing's eye height is pull x 40 + 300 (No Mercy + 200). The
// bearing wrap (No Mercy's angle_wrap_f), the six eases (camera_smooth) and camera_set are inline here, same
// arithmetic; the atan2 is sub_80004228 (No Mercy calls atan2f 0x800055D8). The model blocks are 2480 bytes here
// (No Mercy 2852). Addresses differ throughout.
void camera_frame_all(s16 word, u16 *slots) {
    const u32 A_CAM_POINTS = 0x8015D7B0;       // 4 x 20 bytes: each slot's joint-0 point (No Mercy 0x80158EC0)
    const u32 A_CAM_PULL = 0x8015D910;         // f32: pull-back level (No Mercy 0x80159020)
    const u32 A_CAM_CUR = 0x8015D914;          // f32[6]: current eye x, y, z, look-at x, y, z (No Mercy 0x80159024)
    const u32 A_CAM_GOAL = 0x8015D92C;         // f32[6]: target (No Mercy 0x8015903C)
    const u32 A_CAM_OUT = 0x8015D948;          // f32[6]: copy handed to the camera (No Mercy 0x80159058)
    const u32 A_CAM_PARAMS = 0x8015D8E4;       // f32[6]: the camera block, z negated (No Mercy's camera_set target)
    const u32 A_CAM_SHOT = 0x80152100;         // s16: the scripted shot (No Mercy 0x80144CB4)
    const u32 A_CAM_SHOT_ON = 0x80152102;      // u16: 1 while a shot holds (No Mercy 0x80144CB6)
    const u32 A_CAM_SHOT_LAST = 0x801520FE;    // s16: the last random shot 7-11 (No Mercy 0x80144CB2)
    const u32 A_CAM_SHOT_FRAMES = 0x8015D792;  // u16: frames the shot has held (No Mercy 0x80158EA2)
    const u32 A_CAM_SHOT_ANGLE = 0x8015D794;   // f32: shot 13's orbit angle (No Mercy 0x80158EA4)
    const u32 A_MODEL_TRANS_Y = 0x8009D630;    // f32: model block translation.y, 2480 bytes a slot (No Mercy g_models)

    u16 req = (u16)word;  // sh a0 / lhu 22(sp)
    u32 pa = A_CAM_POINTS + 20u * slots[0];
    u32 pb = A_CAM_POINTS + 20u * slots[1];

    f32 wx = (f32)((f64)absf_b(mem_f32(pa) - mem_f32(pb)) * 1.1);  // s0, 0x80154988
    f32 dy = absf_b(mem_f32(pa + 4) - mem_f32(pb + 4));           // f28
    f32 dz = absf_b(mem_f32(pa + 8) - mem_f32(pb + 8));           // s6
    f32 span = dz;
    if (dz < wx)
        span = wx;
    if (span < dy)
        span = dy;
    f32 spread = (f32)((f64)span * 0.02);                                      // 0x80154990
    f32 cx = (f32)((f64)(mem_f32(pa) + mem_f32(pb)) * 0.5);                    // s3: look-at x
    f32 cy = (f32)((f64)(mem_f32(pa + 4) + mem_f32(pb + 4)) * 0.5);            // fp: look-at y
    f32 cz = (f32)((f64)(-(mem_f32(pa + 8) + mem_f32(pb + 8))) * 0.5);         // f30: look-at z (negated for the camera)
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
    if (!(req & 0x80)) {
        f32 p = mem_f32(A_CAM_PULL);
        mem_wf32(A_CAM_PULL, (f32)((f64)p - (f64)(p - pull) * 0.1));  // 0x801549D0
    } else {
        mem_wf32(A_CAM_PULL, pull);
    }
    f32 gap = sqrtf_n64(wx * wx + dz * dz);  // f20
    s32 in_a = camera_distance_lod(mem_f32(pa), mem_f32(pa + 8));
    s32 in_b = camera_distance_lod(mem_f32(pb), mem_f32(pb + 8));
    s32 far = ((u16)in_a == 0) | ((u16)in_b == 0);  // s7

    // ---- the shot ----
    if (req != 0) {
        if (mem_u16(A_CAM_SHOT_ON) != 0 && mem_s16(A_CAM_SHOT) == (s32)(req & 0x3F)) {
            mem_w16(A_CAM_SHOT_FRAMES, (u16)(mem_u16(A_CAM_SHOT_FRAMES) + 1));
        } else {
            mem_w16(A_CAM_SHOT_FRAMES, 0);
            mem_w16(A_CAM_SHOT, (u16)(req & 0x3F));
            mem_w16(A_CAM_SHOT_ON, 1);
        }
    } else {
        u32 ev = 0;                                   // s2
        u32 live = wrestlers_status_bits() & 0xFFFF;  // s5
        for (u32 i = 0; i < 2; i++) {
            s32 opp = wrestler_byte_363(slots[i]);
            if ((live >> (opp & 31)) & 1)
                ev |= anim_slot_event((s16)slots[i]);
        }
        u32 e = ev & 0xFFFF;
        if (e == 0) {
            mem_w16(A_CAM_SHOT_ON, 0);
            mem_w16(A_CAM_SHOT, 0);
        } else if (mem_u16(A_CAM_SHOT_ON) != 0) {
            mem_w16(A_CAM_SHOT_FRAMES, (u16)(mem_u16(A_CAM_SHOT_FRAMES) + 1));
        } else {
            mem_w16(A_CAM_SHOT_ON, 1);
            if (e < 9) {
                s32 v;
                do {
                    v = (s32)rng_main() % 5 + 7;
                    mem_w16(A_CAM_SHOT, (u16)v);
                } while ((s16)v == mem_s16(A_CAM_SHOT_LAST));
                mem_w16(A_CAM_SHOT_LAST, (u16)v);
                if (e != 8) {
                    if (180.0 < (f64)gap)  // 0x801549D8
                        mem_w16(A_CAM_SHOT, 0);
                } else {
                    s32 cls = camera_state_class(slots[0]);
                    cls |= camera_state_class(slots[1]);
                    if (!(cls & 0x10)) {
                        mem_w16(A_CAM_SHOT_ON, 0);
                        mem_w16(A_CAM_SHOT, 0);
                    } else {
                        if (mem_s16(A_CAM_SHOT) == 10)
                            mem_w16(A_CAM_SHOT, 13);
                        f32 ang;
                        if (camera_state_class(slots[0]) & 0x10) {
                            u32 qa = A_CAM_POINTS + 20u * slots[0];
                            u32 qb = A_CAM_POINTS + 20u * slots[1];
                            ang = func_80004228(mem_f32(qa) - mem_f32(qb), -dz);
                        } else {
                            u32 qb = A_CAM_POINTS + 20u * slots[1];
                            u32 qa = A_CAM_POINTS + 20u * slots[0];
                            ang = func_80004228(mem_f32(qb) - mem_f32(qa), -dz);
                        }
                        mem_wf32(A_CAM_SHOT_ANGLE, ang);
                    }
                }
            } else {
                mem_w16(A_CAM_SHOT, 0);
                if (e == 9) {
                    s32 r = (s32)rng_main();
                    mem_w16(A_CAM_SHOT, (u16)(r % 4 + 15));
                }
            }
            mem_w16(A_CAM_SHOT_FRAMES, 0);
        }
    }

    // ---- the target for the shot ----
    f32 eye_x;  // f24
    f32 eye_y;  // f22
    f32 eye_z;  // f26 (negated for the camera)
    s32 k = (s16)(mem_u16(A_CAM_SHOT) - 1);
    switch ((u32)k < 18 ? k + 1 : 0) {  // jump table 0x801549E0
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
        if (!(mem_u16(A_CAM_SHOT_FRAMES) < 41)) {
            s32 r = (s32)rng_main();
            mem_w16(A_CAM_SHOT, (u16)(r % 5 + 7));
        }
        break;
    case 13: {  // an orbit of 300 around the centre at the angle set by event 8
        f32 rad = 300.0f;  // f20
        f32 s = sinf_n64(mem_f32(A_CAM_SHOT_ANGLE)) * rad;
        eye_x = cx + s;
        f32 c = cosf_n64(mem_f32(A_CAM_SHOT_ANGLE)) * rad;
        eye_y = 400.0f;
        eye_z = cz - c;
        if (!far)
            eye_y = 130.0f;
        break;
    }
    case 14: {  // from slot 1's point (0x8015D7C4)
        cz = 30.0f - mem_f32(A_CAM_POINTS + 20 + 8);
        cy = mem_f32(A_CAM_POINTS + 20 + 4);
        eye_y = 50.0f - cy;
        cx = mem_f32(A_CAM_POINTS + 20);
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
        if ((u16)camera_distance_lod(cx, cz) == 0) {
            cx = (f32)((f64)cx * 0.9);  // 0x80154A28
            cz = (f32)((f64)cz * 0.9);
        }
        f32 p = mem_f32(A_CAM_PULL);
        eye_y = p * 40.0f + 300.0f;  // No Mercy + 200
        f32 p80 = p * 80.0f;
        eye_x = cx;
        eye_z = (cz + 350.0f) + p80;
        bool deep = false;
        if (mem_f32(A_MODEL_TRANS_Y + 2480u * slots[0]) == 0.0f &&
            280.0 <= (f64)mem_f32(A_CAM_POINTS + 20u * slots[0] + 8))
            deep = true;  // 0x80154A30
        else if (mem_f32(A_MODEL_TRANS_Y + 2480u * slots[1]) == 0.0f &&
                 280.0 <= (f64)mem_f32(A_CAM_POINTS + 20u * slots[1] + 8))
            deep = true;  // 0x80154A38
        if (deep && ((f64)mem_f32(A_CAM_POINTS + 20u * slots[0] + 8) <= 400.0 ||
                     (f64)mem_f32(A_CAM_POINTS + 20u * slots[1] + 8) <= 400.0)) {  // 0x80154A40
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
    f32 cur_ang = func_80004228(mem_f32(A_CAM_CUR + 0x0) - mem_f32(A_CAM_CUR + 0xC),
                                mem_f32(A_CAM_CUR + 0x8) - mem_f32(A_CAM_CUR + 0x14));  // s0
    {
        f64 d = (f64)cur_ang;
        while (6.283185307179586 < d) {  // 0x80154A50
            d = d - 6.283185307179586;
            cur_ang = (f32)d;
            d = (f64)cur_ang;
        }
        if (cur_ang < 0.0f) {
            d = (f64)cur_ang;
            for (;;) {
                d = d + 6.283185307179586;  // 0x80154A58
                cur_ang = (f32)d;
                if (!(cur_ang < 0.0f))
                    break;
                d = (f64)cur_ang;
            }
        }
    }
    f32 new_ang = func_80004228(eye_x - cx, eye_z - cz);  // f28
    {
        f64 d = (f64)new_ang;
        while (6.283185307179586 < d) {  // 0x80154A60
            d = d - 6.283185307179586;
            new_ang = (f32)d;
            d = (f64)new_ang;
        }
        if (new_ang < 0.0f) {
            d = (f64)new_ang;
            for (;;) {
                d = d + 6.283185307179586;  // 0x80154A68
                new_ang = (f32)d;
                if (!(new_ang < 0.0f))
                    break;
                d = (f64)new_ang;
            }
        }
    }
    f32 turn = cur_ang - new_ang;  // f20
    f64 td = (f64)turn;
    if (3.141592653589793 < td)
        turn = (f32)(td - 6.283185307179586);
    else if (td < -3.141592653589793)
        turn = (f32)(td + 6.283185307179586);
    if (1.5707963267948966 < (f64)absf_b(turn)) {
        f64 half = (f64)turn * 0.5;  // 0x80154A98
        f32 ddz = eye_z - cz;
        ddz = ddz * ddz;
        f32 ddx = eye_x - cx;
        ddx = ddx * ddx;
        new_ang = (f32)((f64)new_ang + half);
        f32 rad = sqrtf_n64(ddx + ddz);
        eye_x = cx + rad * sinf_n64(new_ang);
        eye_z = cz + rad * cosf_n64(new_ang);
    } else if ((f64)cur_ang != 0.0) {
        if (mem_s16(A_CAM_SHOT) == 0)
            mem_w16(A_CAM_SHOT, 19);
    }

    // ---- take the target ----
    f32 mx = mem_f32(A_CAM_CUR + 0x0) - eye_x;  // s0
    f32 my = mem_f32(A_CAM_CUR + 0x10) - cy;    // f28: the look-at height, with the eye's x / z
    f32 mz = mem_f32(A_CAM_CUR + 0x8) - eye_z;  // s6
    if (!(mem_s16(A_CAM_SHOT) < 4) || 80.0f <= sqrtf_n64((mx * mx + my * my) + mz * mz)) {
        mem_wf32(A_CAM_GOAL + 0x0, eye_x);
        mem_wf32(A_CAM_GOAL + 0x4, eye_y);
        mem_wf32(A_CAM_GOAL + 0x8, eye_z);
        mem_wf32(A_CAM_GOAL + 0xC, cx);
        mem_wf32(A_CAM_GOAL + 0x10, cy);
        mem_wf32(A_CAM_GOAL + 0x14, cz);
    }
    if (250.0f <= cy)
        mem_wf32(A_CAM_GOAL + 0x10, (f32)((f64)cy * 1.15));  // 0x80154AA0
    if (!(req & 0x80)) {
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
    f32 ex = mem_f32(A_CAM_CUR + 0x0), ey = mem_f32(A_CAM_CUR + 0x4), ez = mem_f32(A_CAM_CUR + 0x8);
    f32 lx = mem_f32(A_CAM_CUR + 0xC), ly = mem_f32(A_CAM_CUR + 0x10), lz = mem_f32(A_CAM_CUR + 0x14);
    mem_wf32(A_CAM_OUT + 0x0, ex);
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
