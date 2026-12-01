// The follow camera's framing targets: camera_target_b (the backstage arenas) and camera_frame_all (the two-wrestler
// framing with its scripted angles, chosen by animation events). Both set a target eye / look-at, ease the current one
// toward it and hand it to camera_set. Static port from the asm, not yet run against a recording.
#include "nm_camera_frame.h"
#include "nm_main_anim_setup.h"
#include "nm_main_models.h"

namespace nm {

namespace {

enum : u32 {
    A_CAM_POINTS = 0x80158EC0,       // 4 x 20 bytes: each slot's joint-0 point (joint_mirror): x +0, y +4, z +8
    A_SLOT_WRESTLER = 0x8016B920,    // s16[4]: each slot's wrestler id, negative when the slot is empty
    A_ARENA_ID = 0x800A8968,         // u16: the arena; 10 and up are the backstage areas (22 is framed by camera_target)
    A_CAM_PULL = 0x80159020,         // f32: camera_frame_all's pull-back level (eased; the default framing's height / distance)
    A_CAM_CUR = 0x80159024,          // f32[6]: current eye x, y, z, look-at x, y, z
    A_CAM_GOAL = 0x8015903C,         // f32[6]: target eye x, y, z, look-at x, y, z
    A_CAM_OUT = 0x80159058,          // f32[6]: copy of the current block handed to camera_set
    A_CAM_SHOT = 0x80144CB4,         // s16: camera_frame_all's scripted shot (0 = default framing; 1-18 below; 19 a flag)
    A_CAM_SHOT_ON = 0x80144CB6,      // u16: 1 while a shot picked from an event / request holds
    A_CAM_SHOT_LAST = 0x80144CB2,    // s16: the last random shot 7-11 (not repeated)
    A_CAM_SHOT_FRAMES = 0x80158EA2,  // u16: frames the shot has held
    A_CAM_SHOT_ANGLE = 0x80158EA4,   // f32: shot 13's orbit angle (radians)
};

// The six camera_smooth calls: each current value a tenth of the way toward its target.
void cam_smooth_all() {
    for (u32 i = 0; i < 6; i++)
        camera_smooth(A_CAM_GOAL + 4u * i, A_CAM_CUR + 4u * i);
}

// Copies the current block to 0x80159058 and passes it to camera_set.
void cam_publish() {
    for (u32 i = 0; i < 6; i++)
        mem_wf32(A_CAM_OUT + 4u * i, mem_f32(A_CAM_CUR + 4u * i));
    camera_set(A_CAM_OUT);
}

}  // namespace

// N64 0x800E30D8: the follow camera's target in the backstage arenas (arena 10-24; camera_update calls it for arena >= 10
// except 22, so the arena-22 case is not reached from there). Steps:
// - Slots to frame: slots_in_use in the multi-player match types (g_match_type & 0x01C82000), else
//   wrestlers_status_bits; in match type 0x4000 or with rule 0x100000 the bits are (bits ^ 0x3C0) >> 6 (the slots not
//   finished); none at all means all four.
// - Bounding box in x / z of those slots' points (0x80158EC0, slots with a wrestler id >= 0) and their mean height.
// - Per arena (0x800A8968): 10-19 eye height mean + 100 + extent x 0.5 or 0.8, distance 400 - min z + (z extent / 2 or
//   x extent x 1.2); 20 eye height mean + 200 - z extent / 80 with x held to +-90; 21 / 23 / 24 eye height mean + 50 +
//   z extent with x held to -340..240, -220..475, -310..310; 22 pulled back (900 - z extent) / 3; other arenas eye
//   height and distance 0.
// - A target value changes only when it moves by more than 40 (x, look height, eye height) or 50 (eye distance, look
//   z); then camera_smooth on all six and camera_set.
void camera_target_b() {
    u32 bits;
    s32 count = 0;  // s0 (u16)
    f32 min_z = 0.0f;
    f32 min_x = 0.0f;
    f32 max_z = 0.0f;  // s1
    f32 max_x = 0.0f;
    if (g_match_type & 0x01C82000)
        bits = slots_in_use();
    else
        bits = wrestlers_status_bits();
    if ((g_match_type & 0x4000) || (g_match_rules & 0x100000))
        bits = ((bits ^ 0x3C0) & 0xFFFF) >> 6;
    if ((bits & 0xF) == 0)
        bits |= 0xF;
    bits &= 0xFFFF;

    f32 y_sum = 0.0f;  // f26: the sum, then the mean, of the points' heights (the look-at height)
    s32 first = 1;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_WRESTLER + 2u * i) < 0 || !((bits >> i) & 1))
            continue;
        f32 x = mem_f32(A_CAM_POINTS + 20u * i);
        f32 z = mem_f32(A_CAM_POINTS + 20u * i + 8);
        if (first == 1) {
            first = 0;
            min_x = x;
            min_z = z;
            max_z = min_z;
            max_x = min_x;
        } else {
            if (x < min_x)
                min_x = x;
            if (z < min_z)
                min_z = z;
            if (max_x < x)
                max_x = x;
            if (max_z < z)
                max_z = z;
        }
        count++;
        y_sum = y_sum + mem_f32(A_CAM_POINTS + 20u * i + 4);
    }
    f32 cx = (max_x + min_x) * 0.5f;             // f24: eye and look-at x
    f32 look_z = -(max_z + min_z) * 0.5f;        // s2
    if ((u16)count)
        y_sum = y_sum / (f32)(s32)(u16)count;
    f32 ext_x = absf_b(max_x - min_x);           // f20
    f32 ext_z = absf_b(max_z - min_z);           // f12
    f32 ext = ext_x;                             // f6: the larger extent
    if (!(ext_z < ext_x))
        ext = ext_z;

    f32 eye_y;  // f28
    f32 eye_z;  // f20 (camera_set negates it)
    s32 k = (s16)(mem_u16(A_ARENA_ID) - 10);
    if ((u32)k >= 15) {
        eye_z = 0.0f;
        eye_y = eye_z;
    } else {
        switch (k + 10) {  // jump table 0x8014E2E0
        case 20:
            eye_y = (y_sum + 200.0f) - ext_z * 0.0125f;  // 0x3C4CCCCD
            y_sum = y_sum + ext_z * 0.0025f;             // 0x3B23D70A
            eye_z = (ext_z * 0.05f + 400.0f) - min_z;    // 0x3D4CCCCD
            if (90.0f < absf_b(cx)) {
                bool neg = cx < 0.0f;
                cx = 90.0f;
                if (neg)
                    cx = -90.0f;
            }
            break;
        case 21:
            eye_z = (f32)((f64)(400.0f - min_z) + (f64)ext_x * 1.2);  // 0x8014E338
            y_sum = y_sum + 50.0f;
            eye_y = y_sum + ext_z;
            if (cx < -340.0f)
                cx = -340.0f;
            else if (240.0f < cx)
                cx = 240.0f;
            break;
        case 22:
            look_z = look_z - (900.0f - ext_z) * 0.333333343f;  // 0x3EAAAAAB
            eye_z = ((500.0f - min_z) + ext * 0.05f) + (min_z + 400.0f) * 0.5f;
            eye_y = (f32)((f64)(y_sum + 50.0f) + (f64)ext * 1.4);  // 0x8014E340; the mean itself is not raised here
            break;
        case 23:
            eye_z = (f32)((f64)(400.0f - min_z) + (f64)ext_x * 1.25);  // 0x8014E350
            y_sum = y_sum + 50.0f;
            eye_y = y_sum + ext_z;
            if (475.0f < cx)  // 0x43ED8000
                cx = 475.0f;
            else if (cx < -220.0f)
                cx = -220.0f;
            break;
        case 24:
            eye_z = (f32)((f64)(400.0f - min_z) + (f64)ext_x * 1.2);  // 0x8014E348
            y_sum = y_sum + 50.0f;
            eye_y = y_sum + ext_z;
            if (310.0f < cx)
                cx = 310.0f;
            else if (cx < -310.0f)
                cx = -310.0f;
            break;
        default:  // 10-19
            if (ext_x < ext_z) {
                eye_y = (f32)((f64)(y_sum + 100.0f) + (f64)ext * 0.5);  // 0x8014E320
                eye_z = (400.0f - min_z) + ext_z * 0.5f;
            } else {
                eye_y = (f32)((f64)(y_sum + 100.0f) + (f64)ext * 0.8);       // 0x8014E328
                eye_z = (f32)((f64)(400.0f - min_z) + (f64)ext_x * 1.2);     // 0x8014E330
            }
            break;
        }
    }

    if (40.0f < absf_b(mem_f32(A_CAM_GOAL + 0xC) - cx)) {
        mem_wf32(A_CAM_GOAL + 0xC, cx);
        mem_wf32(A_CAM_GOAL + 0x0, cx);
    }
    if (40.0f < absf_b(mem_f32(A_CAM_GOAL + 0x10) - y_sum))
        mem_wf32(A_CAM_GOAL + 0x10, y_sum);
    // The look-at z test adds the box's max z, not the new value (as the original; likely a slip for - look_z).
    if (50.0f < absf_b(mem_f32(A_CAM_GOAL + 0x14) + max_z))
        mem_wf32(A_CAM_GOAL + 0x14, look_z);
    if (40.0f < absf_b(mem_f32(A_CAM_GOAL + 0x4) - eye_y))
        mem_wf32(A_CAM_GOAL + 0x4, eye_y);
    if (50.0f < absf_b(mem_f32(A_CAM_GOAL + 0x8) - eye_z))
        mem_wf32(A_CAM_GOAL + 0x8, eye_z);
    cam_smooth_all();
    cam_publish();
}

// N64 0x800E38A4: frames the two wrestlers slots[0] (a) and slots[1] (b) (camera_update's list of slots in play), with a
// scripted shot when one is running. `word` is camera_update's request word 0x801594D2: nonzero asks for shot
// word & 0x3F; bit 0x80 snaps (no easing).
// - Spread: the larger of |dx| x 1.1, |dy|, |dz| between the two points, x 0.02; the centre (cx, cy, -cz) of the two.
//   The pull-back level: 2 (close, low) or 4 under spread 5; with the centre's z >= -280: 8 under 12, 16 under 19 (and
//   the centre's x / z halved), else 21 (the centre's x / z zeroed); else spread x 0.8. Eased a tenth a frame into
//   0x80159020 (set at once with 0x80).
// - Shot choice (0x80144CB4): a request word starts its shot (or counts frames on the same one). With no request, the
//   two wrestlers' animation events (anim_slot_event, for a wrestler whose opponent's bit is set in
//   wrestlers_status_bits) are ORed: none clears the shot; while a shot holds the frame count rises; else a value under
//   9 picks a random shot 7-11 (not the last one) and then: event 8 keeps it only if either wrestler is in framing class
//   0x10 (state 7 with flags8c 0x10), turning shot 10 into 13 and aiming shot 13's orbit angle along the line between
//   them; other events drop it when the two are over 180 apart. Event 9 picks shot 15-18 at random; 10 and up clear it.
// - Shots (eye from the centre, look-at the centre, `far` = either point outside camera_distance_lod's range):
//   1-3 diagonal at 380 / 600 / 700 back, heights 300 / 500 / 800; 4 x - 100, z + 300, height 400 (130 when near);
//   5 a fixed shot from (-500, 500, -500) at (0, 200, 0) that also cuts the current block there; 6 fixed eye
//   (250, 350, 250); 7 x + 100, y + 300, z + 200; 8 side x + 400 at 300 (200 near); 9 x - 400, z + 100 at 300 (150 near);
//   10 z + 300 at 400 (130 near); 11 z + 100 at 400 (far) or 700 - cy; 12 low x + 10, z + 100 at 180 - cy (under 60:
//   z becomes cz + 300 - cy; 60 or more: height 400; far: 400), which when not far rerolls 7-11 after 40 frames;
//   13 an orbit of 300 at angle 0x80158EA4, height 400 (130 near); 14 at slot 1's point from 20 behind (look 30 - z,
//   eye height 50 - y); 15 centre high (cy >= 230): low at cx + 200, cz + 200, height 120, else cx, cz + 400 at 400;
//   16 cx, cz + 200 at cy + 400; 17 height 150 at (0, 430) when cz >= 0, else at (+-430 by cx's sign, 0); 18 centre
//   high: corner (+-430, +-430 by the signs of cx / cz) at 600, else +-480 by cx, cz + 150 at 120.
//   Default: eye height 200 + 40 x pull, distance cz + 350 + 80 x pull (cx / cz x 0.9 when the centre is outside the
//   range); when a wrestler on the ground (model translation y 0) is at z >= 280 and one is at z <= 400, raised 200,
//   brought 200 closer and the look-at z (+ 50) x 1.3.
// - A turn of more than 90 degrees between the current and new eye bearings around the look-at point swings the eye
//   only halfway (same radius); a smaller nonzero bearing sets shot 19 when no shot runs.
// - With shot word < 4 (no shot, or shots 1-3) the new target is taken only when it is 80 or more from the current
//   eye (x / z) and look-at height; otherwise always. A look-at height of 250 or more is then stored x 1.15 (even when
//   the target was not taken).
//   Then camera_smooth on all six (or a straight copy with 0x80) and camera_set.
void camera_frame_all(s16 word, u16 *slots) {
    u16 req = (u16)word;  // sh a0 / lhu 22(sp)
    u32 pa = A_CAM_POINTS + 20u * slots[0];
    u32 pb = A_CAM_POINTS + 20u * slots[1];

    f32 wx = (f32)((f64)absf_b(mem_f32(pa) - mem_f32(pb)) * 1.1);  // s0, 0x8014E358
    f32 dy = absf_b(mem_f32(pa + 4) - mem_f32(pb + 4));           // f28
    f32 dz = absf_b(mem_f32(pa + 8) - mem_f32(pb + 8));           // s6
    f32 span = dz;
    if (dz < wx)
        span = wx;
    if (span < dy)
        span = dy;
    f32 spread = (f32)((f64)span * 0.02);                                      // 0x8014E360
    f32 cx = (f32)((f64)(mem_f32(pa) + mem_f32(pb)) * 0.5);                    // s3: look-at x
    f32 cy = (f32)((f64)(mem_f32(pa + 4) + mem_f32(pb + 4)) * 0.5);            // fp: look-at y
    f32 cz = (f32)((f64)(-(mem_f32(pa + 8) + mem_f32(pb + 8))) * 0.5);         // f30: look-at z (camera_set negates it)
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
        pull = (f32)((f64)spread * 0.8);  // 0x8014E398
    }
    if (!(req & 0x80)) {
        f32 p = mem_f32(A_CAM_PULL);
        mem_wf32(A_CAM_PULL, (f32)((f64)p - (f64)(p - pull) * 0.1));  // 0x8014E3A0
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
        u32 ev = 0;  // s2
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
                    if (180.0 < (f64)gap)  // 0x8014E3A8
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
                            ang = atan2f_n64(mem_f32(qa) - mem_f32(qb), -dz);
                        } else {
                            u32 qb = A_CAM_POINTS + 20u * slots[1];
                            u32 qa = A_CAM_POINTS + 20u * slots[0];
                            ang = atan2f_n64(mem_f32(qb) - mem_f32(qa), -dz);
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
    f32 eye_z;  // f26 (camera_set negates it)
    s32 k = (s16)(mem_u16(A_CAM_SHOT) - 1);
    switch ((u32)k < 18 ? k + 1 : 0) {  // jump table 0x8014E3B0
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
    case 14: {  // from slot 1's point (0x80158ED4)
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
            cx = (f32)((f64)cx * 0.9);  // 0x8014E3F8
            cz = (f32)((f64)cz * 0.9);
        }
        f32 p = mem_f32(A_CAM_PULL);
        eye_y = p * 40.0f + 200.0f;
        f32 p80 = p * 80.0f;
        eye_x = cx;
        eye_z = (cz + 350.0f) + p80;
        bool deep = false;
        if (g_models[slots[0]].translation.y == 0.0f && 280.0 <= (f64)mem_f32(A_CAM_POINTS + 20u * slots[0] + 8))
            deep = true;  // 0x8014E400
        else if (g_models[slots[1]].translation.y == 0.0f &&
                 280.0 <= (f64)mem_f32(A_CAM_POINTS + 20u * slots[1] + 8))
            deep = true;  // 0x8014E408
        if (deep && ((f64)mem_f32(A_CAM_POINTS + 20u * slots[0] + 8) <= 400.0 ||
                     (f64)mem_f32(A_CAM_POINTS + 20u * slots[1] + 8) <= 400.0)) {  // 0x8014E410
            cz = cz + 50.0f;
            eye_y = eye_y + 200.0f;
            eye_z = eye_z - 200.0f;
            cz = (f32)((f64)cz * 1.3);  // 0x8014E418
        }
        break;
    }
    }

    // ---- limit the swing around the look-at point ----
    f32 cur_ang = angle_wrap_f(atan2f_n64(mem_f32(A_CAM_CUR + 0x0) - mem_f32(A_CAM_CUR + 0xC),
                                          mem_f32(A_CAM_CUR + 0x8) - mem_f32(A_CAM_CUR + 0x14)));  // s0
    f32 new_ang = angle_wrap_f(atan2f_n64(eye_x - cx, eye_z - cz));                                // f28
    f32 turn = cur_ang - new_ang;                                                                  // f20
    f64 td = (f64)turn;
    if (3.141592653589793 < td)
        turn = (f32)(td - 6.283185307179586);
    else if (td < -3.141592653589793)
        turn = (f32)(td + 6.283185307179586);
    if (1.5707963267948966 < (f64)absf_b(turn)) {
        f64 half = (f64)turn * 0.5;  // 0x8014E448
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
    f32 mx = mem_f32(A_CAM_CUR + 0x0) - eye_x;   // s0
    f32 my = mem_f32(A_CAM_CUR + 0x10) - cy;     // f28: the look-at height, with the eye's x / z
    f32 mz = mem_f32(A_CAM_CUR + 0x8) - eye_z;   // s6
    if (!(mem_s16(A_CAM_SHOT) < 4) || 80.0f <= sqrtf_n64((mx * mx + my * my) + mz * mz)) {
        mem_wf32(A_CAM_GOAL + 0x0, eye_x);
        mem_wf32(A_CAM_GOAL + 0x4, eye_y);
        mem_wf32(A_CAM_GOAL + 0x8, eye_z);
        mem_wf32(A_CAM_GOAL + 0xC, cx);
        mem_wf32(A_CAM_GOAL + 0x10, cy);
        mem_wf32(A_CAM_GOAL + 0x14, cz);
    }
    if (250.0f <= cy)
        mem_wf32(A_CAM_GOAL + 0x10, (f32)((f64)cy * 1.15));  // 0x8014E450
    if (!(req & 0x80)) {
        cam_smooth_all();
    } else {
        for (u32 i = 0; i < 6; i++)
            mem_wf32(A_CAM_CUR + 4u * i, mem_f32(A_CAM_GOAL + 4u * i));
    }
    cam_publish();
}

}  // namespace nm
