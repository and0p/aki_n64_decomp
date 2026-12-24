// wt_camera.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_camera.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8009BA34: places a node on the floor; `place` is x, y, z, yaw (f32).
// Revenge: node_floor_place (0x8009A69C). No difference found (the in-ring test is called point_in_ring_area here,
// point_in_ring_area there; its result is tested as a full word, not s16).
// - place[1] becomes 90 (the mat) when point_in_ring_area(place x, place z) (|x| < 280 and |z| < 280: over the
//   ring) is nonzero, else 0.
// - Then the node's local matrix (node + 0x1C) becomes a turn of place[3] degrees about y, translated to
//   place[0..2]. The matrix is in RDRAM, so it is copied out and back.
void node_floor_place(u32 node, u32 place) {
    if (point_in_ring_area(mem_f32(place), mem_f32(place + 8)) != 0)
        mem_wf32(place + 4, 90.0f);
    else
        mem_wf32(place + 4, 0.0f);
    f32 matrix[16];
    for (u32 i = 0; i < 16; i++)
        matrix[i] = mem_f32(node + 28 + 4 * i);
    mtx_rotate_y(matrix, mem_f32(place + 12));
    mtx_set_translation(matrix, mem_f32(place), mem_f32(place + 4), mem_f32(place + 8));
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 28 + 4 * i, matrix[i]);
}

// N64 0x8009DD58: one step of a fade in to colour (r, g, b): while the alpha (s16 0x800F043A) is under 255 it rises by
// 8 (capped at 255), the quad is rebuilt (fade_quad_build on the node 0x800F0440) and shown (bit 0x80 cleared in the
// word the node's +0x14 points at); returns 1. Returns 0 once the alpha has reached 255.
// Revenge: fade_in_step (0x8009D7A0). The alpha is passed to fade_quad_build as the s16 (Revenge: its low byte).
s32 fade_in_step(s32 r, s32 g, s32 b) {
    if (!(mem_s16(A_FADE_ALPHA) < 255))  // the fade alpha (Revenge A_FADE_ALPHA)
        return 0;
    mem_w16(A_FADE_ALPHA, (u16)(mem_s16(A_FADE_ALPHA) + 8));
    if (!(mem_s16(A_FADE_ALPHA) < 256))
        mem_w16(A_FADE_ALPHA, 255);
    // the fade node (Revenge A_FADE_NODE)
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, mem_s16(A_FADE_ALPHA));
    u32 display_at = mem_u32(A_FADE_NODE_DISP);  // the node's +0x14 display record (Revenge A_FADE_NODE_DISP)
    mem_w32(display_at, mem_u32(display_at) & ~(u32)node_display::Hidden);
    return 1;
}

// N64 0x8009DDF0: one step of a fade out: while the alpha is 17 or more it falls by 8 and the quad is rebuilt;
// returns 1. Otherwise the quad is hidden (bit 0x80 set) and it returns 0.
// Revenge: fade_out_step (0x8009D844). The alpha is passed as the s16 re-read after the store (Revenge: its low byte).
s32 fade_out_step(s32 r, s32 g, s32 b) {
    if (mem_s16(A_FADE_ALPHA) < 17) {
        u32 display_at = mem_u32(A_FADE_NODE_DISP);
        mem_w32(display_at, mem_u32(display_at) | node_display::Hidden);
        return 0;
    }
    mem_w16(A_FADE_ALPHA, (u16)(mem_s16(A_FADE_ALPHA) - 8));
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, mem_s16(A_FADE_ALPHA));
    return 1;
}

// N64 0x8009BDD4: the match camera each frame: picks the camera routine from the request word (s16 0x800F054C:
// low 6 bits a preset, bits 8-10 a slot) and the close-up flag (s16 0x800F0584).
// Revenge: camera_update (0x8009A75C). What differs:
// - `paused` is not read: the manual camera (camera_manual) runs instead whenever s16 0x800E6794 is 0.
// - No banner request, wrestler list, low-health bytes or roll easing. The slot points and the close-up requests from
//   the animation class (class + 19) are done by its caller match_draw here, not dropped.
// - The 3-or-more test reads the wrestler count (s16 0x800F0438), and the routines take only the request word.
// - camera_preset clears the request after it runs, as Revenge's camera_preset path; camera_frame_pair and
//   camera_target clear the close-up flag; no roll goal is cleared.
// - 0x800E6794 == 0: camera_manual.
// - 3+ wrestlers and request preset < 32: camera_target, flag = 0.
// - Request preset < 20 or no slot: camera_frame_pair(request), flag = 0.
// - Else: on the close-up's first frame (flag 0) the request gets 0x40 (a cut); camera_preset(request); request
//   = 0, flag = 1.
void camera_update(s16 paused) {
    (void)paused;  // stored to the stack, never read
    if (mem_s16(0x800E6794) == 0) {  // ? not the automatic camera
        camera_manual();
        return;
    }
    // wrestler_count; request preset
    if (mem_s16(A_WRESTLER_COUNT) >= 3 && (mem_s16(A_CAM_REQUEST) & cam_request::Preset) < 32) {
        camera_target();
        mem_w16(0x800F0584, 0);
        return;
    }
    s16 request = mem_s16(A_CAM_REQUEST);
    if ((request & cam_request::Preset) < 20 || (request & cam_request::Slot) == 0) {
        camera_frame_pair(request);
        mem_w16(0x800F0584, 0);
        return;
    }
    if (mem_s16(0x800F0584) == 0) {
        mem_w16(A_CAM_REQUEST, (u16)(request | cam_request::Cut));  // a cut on the close-up's first frame
        request = mem_s16(A_CAM_REQUEST);
    }
    camera_preset(request);
    mem_w16(A_CAM_REQUEST, 0);
    mem_w16(0x800F0584, 1);
}

// N64 0x8009BAB0: the camera focus point of `slot`: the world position at +0x54 of its joint 1 record
// (g_model_joints, 0x7C each, 23 per slot), with x negated, written as three f32 to `out`.
void camera_slot_point_get(u32 out, s32 slot) {
    u32 joint = A_MODEL_JOINTS + 2852 * (u32)slot + 124;  // joint 1 (slot not checked)
    mem_wf32(out + 0, -mem_f32(joint + 84));
    mem_wf32(out + 4, mem_f32(joint + 88));
    mem_wf32(out + 8, mem_f32(joint + 92));
}

// node_draw_mode_pick's and camera_smooth's abs.s (sign bit cleared). Static helper with no N64 address of its own
// (the same as wt_camera_frame.cpp's abs_s, which is static there).
f32 fabs_s(f32 value) {
    u32 bits;
    std::memcpy(&bits, &value, 4);
    bits &= 0x7FFFFFFFu;
    std::memcpy(&value, &bits, 4);
    return value;
}

// N64 0x8009BD88: sets the camera block: eye 0x800F0520 (x, y, -z) and look-at 0x800F0530 (x, y, -z).
// Revenge: camera_set (0x8009A714). No difference found.
void camera_set(f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z) {
    mem_wf32(A_CAM_VIEW_BLOCK, eye_x);
    mem_wf32((A_CAM_VIEW_BLOCK + 0x4), eye_y);
    mem_wf32((A_CAM_VIEW_BLOCK + 0x8), -eye_z);
    mem_wf32((A_CAM_VIEW_TARGET + 0x8), -target_z);
    mem_wf32(A_CAM_VIEW_TARGET, target_x);
    mem_wf32((A_CAM_VIEW_TARGET + 0x4), target_y);
}

// N64 0x8009BEBC: eases the f32 at `cur` a tenth of the way toward the f32 at `goal`; when the step would be under 0.1
// it snaps to the goal.
void camera_smooth(u32 goal, u32 cur) {
    f32 cur_value = mem_f32(cur);
    f32 goal_value = mem_f32(goal);
    f32 step = (cur_value - goal_value) / 10.0f;
    if (0.1 <= (f64)fabs_s(step))  // f64 0x800E6C38
        mem_wf32(cur, cur_value - step);
    else
        mem_wf32(cur, goal_value);
}

// N64 0x8009BF0C: wraps an angle into [0, 2 pi]: subtracts 2 pi (f64 0x800E6C40) while it is above, adds it while
// the angle is below 0, each step in f64 and rounded back to f32.
f32 angle_wrap_f(f32 angle) {
    const f64 period = 6.283185307179586;  // 0x800E6C40
    while (period < (f64)angle)
        angle = (f32)((f64)angle - period);
    while (angle < 0.0f)
        angle = (f32)((f64)angle + period);
    return angle;
}

// N64 0x8009BF80: the match camera with three or more wrestlers: frames every present slot's focus point
// (0x800F03E8, 20 bytes each).
// - The x / z bounds and the mean y of the present slots' focus points.
// - Centre x = (max x + min x) / 2, centre z = -(max z + min z) / 2; the span is the larger of |dz| and 1.3 |dx|,
//   / 100. A span of 9 or more frames the whole ring: centre (0, 0), y 150, span 14.
// - The pull (0x800F0550) eases a tenth toward the span. Eye goal: centre x, 40 pull + 300, centre z + 400 +
//   100 pull; taken (with the look-at x and z) only when it is 80 or more from the current eye in x / z. Look-at
//   y goal: mean y - 10 pull, taken when 40 or more from the current one.
// - The six values (0x800F0554..) ease toward their goals (0x800F056C..) and go to camera_set.
// Revenge: camera_target (0x8009AAC8).
void camera_target() {
    // ? The original keeps the bounds in registers loaded from never-written stack slots (sp+48..60); they are
    // set by the first present slot, so they are only read uninitialised when no slot is present. 0 here.
    f32 max_z = 0.0f;  // f20
    f32 max_x = 0.0f;  // f18
    f32 min_z = 0.0f;  // f16
    f32 min_x = 0.0f;  // f14
    f32 sum_y = 0.0f;
    s32 first = 1;
    s16 n = 0;
    for (s32 i = 0; i < 4; i++) {
        if (mem_s32(A_ROSTER_SLOTS + 4 * (u32)i) < 0)
            continue;
        n++;
        u32 point = A_SLOT_POINTS + 20 * (u32)i;  // the slot's focus point (camera_slot_point_get)
        f32 x = mem_f32(point + 0);
        f32 z = mem_f32(point + 8);
        if (first == 1) {
            first = 0;
            min_x = x;
            min_z = z;
            max_x = x;
            max_z = z;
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
        sum_y += mem_f32(point + 4);
    }
    f32 center_x = (max_x + min_x) / 2.0f;      // sp+80
    f32 center_z = -(max_z + min_z) / 2.0f;     // sp+72
    f32 mean_y = sum_y / (f32)(s32)n;           // ? no slot present: 0 / 0
    f32 width = (f32)((f64)fabs_s(max_x - min_x) * 1.3);  // f64 0x800E6C48
    f32 depth = fabs_s(max_z - min_z);
    f32 span;
    if (depth < width)
        span = width;
    else
        span = depth;
    span = span / 100.0f;
    if (9.0 <= (f64)span) {
        center_z = 0.0f;
        mean_y = 150.0f;
        center_x = 0.0f;
        span = 14.0f;
    }
    f32 pull = mem_f32(A_CAM_PULL);  // camera pull level
    mem_wf32(A_CAM_PULL, pull - (pull - span) / 10.0f);
    pull = mem_f32(A_CAM_PULL);
    f32 eye_y = 40.0f * pull + 300.0f;  // sp+88
    f32 eye_z = (400.0f + center_z) + 100.0f * pull;
    f32 dx = mem_f32(A_CAM_CUR) - center_x;  // current eye x
    f32 dz = mem_f32((A_CAM_CUR + 0x8)) - eye_z;     // current eye z
    if (80.0f <= sqrtf_n64(dx * dx + dz * dz)) {  // sqrt.s inline
        mem_wf32(A_CAM_GOAL, center_x);  // eye goal
        mem_wf32((A_CAM_GOAL + 0x4), eye_y);
        mem_wf32((A_CAM_GOAL + 0x8), eye_z);
        mem_wf32((A_CAM_GOAL + 0xC), center_x);  // look-at goal x, z
        mem_wf32((A_CAM_GOAL + 0x14), center_z);
    }
    f32 look_y = mean_y - 10.0f * pull;
    if (40.0f <= fabs_s(mem_f32((A_CAM_CUR + 0x10)) - look_y))
        mem_wf32((A_CAM_GOAL + 0x10), look_y);
    camera_smooth(A_CAM_GOAL, A_CAM_CUR);
    camera_smooth((A_CAM_GOAL + 0x4), (A_CAM_CUR + 0x4));
    camera_smooth((A_CAM_GOAL + 0x8), (A_CAM_CUR + 0x8));
    camera_smooth((A_CAM_GOAL + 0xC), (A_CAM_CUR + 0xC));
    camera_smooth((A_CAM_GOAL + 0x10), (A_CAM_CUR + 0x10));
    camera_smooth((A_CAM_GOAL + 0x14), (A_CAM_CUR + 0x14));
    camera_set(mem_f32(A_CAM_CUR), mem_f32((A_CAM_CUR + 0x4)), mem_f32((A_CAM_CUR + 0x8)), mem_f32((A_CAM_CUR + 0xC)),
               mem_f32((A_CAM_CUR + 0x10)), mem_f32((A_CAM_CUR + 0x14)));
}

// N64 0x8009D474: the manual (free) camera, run by camera_update while s16 0x800E6794 is 0: player 1's stick
// (dead zone -5..5 on each axis) pans the orbit centre along the view while C-left is held, otherwise it turns the
// orbit (x) and raises / lowers the eye (y, not below 120). The d-pad steps two u8 values (0x800E6784 up / down,
// 0x800E6780 right / left, each held in 0..255). The eye orbits the centre at the radius 0x800E67C8; the result
// goes to camera_set.
// - Dead zone on stick x / y (pad 0's s8 +0xA / +0xB).
// - C-left held: centre x -= (x cos + y sin) / 10, centre z -= (y cos - x sin) / 10 (sin / cos of the yaw).
// - Otherwise: yaw -= x / 2000; eye height += y / 10, back to 120 when below 120 (compared in f64).
// - D-pad up / down, right / left: the two u8 steps.
// - Eye offset = (sin yaw, cos yaw) x radius, stored to 0x800E67A4 / 0x800E67AC; camera_set(eye = centre +
//   offset at the eye height, look-at = centre + look offset at the look height).
void camera_manual() {
    constexpr u32 STEP_LR = A_MATCH_LIGHT_SCALE;   // u8: the match light's scale, d-pad right (+1) / left (-1)
    constexpr u32 STEP_UD = A_MATCH_LIGHT_AMBIENT;   // u8: the match light's ambient level, d-pad up (+1) / down (-1)
    constexpr u32 EYE_OFF_X = 0x800E67A4; // f32: eye x offset from the centre (sin yaw x radius)
    constexpr u32 EYE_Y = 0x800E67A8;     // f32: eye height (300 at start)
    constexpr u32 EYE_OFF_Z = 0x800E67AC; // f32: eye z offset from the centre (cos yaw x radius)
    constexpr u32 LOOK_OFF_X = 0x800E67B0;// f32: look-at x offset from the centre
    constexpr u32 LOOK_Y = 0x800E67B4;    // f32: look-at height (180 at start)
    constexpr u32 LOOK_OFF_Z = 0x800E67B8;// f32: look-at z offset from the centre
    constexpr u32 CENTRE_X = 0x800E67BC;  // f32: orbit centre x
    constexpr u32 CENTRE_Z = 0x800E67C4;  // f32: orbit centre z
    constexpr u32 RADIUS = 0x800E67C8;    // f32: orbit radius (380 at start)
    constexpr u32 YAW = 0x800E67CC;       // f32: orbit angle (radians)

    s8 stick_x = mem_s8(A_PADS + 0xA);  // pad 0's stick x
    if (stick_x >= -5 && stick_x < 6)
        stick_x = 0;
    s8 stick_y = mem_s8(A_PADS + 0xB);  // pad 0's stick y
    if (stick_y >= -5 && stick_y < 6)
        stick_y = 0;
    u16 held = mem_u16(A_PADS + 4);  // pad 0's held buttons

    if (held & btn::CLeft) {
        // Pan the centre in the view's frame.
        f32 sine = sinf_n64(mem_f32(YAW));  // sp+44
        f32 cosine = cosf_n64(mem_f32(YAW));
        f32 x = (f32)(s32)stick_x;  // sp+36
        f32 y = (f32)(s32)stick_y;  // sp+32
        mem_wf32(CENTRE_X, mem_f32(CENTRE_X) - (x * cosine + y * sine) / 10.0f);
        sine = sinf_n64(mem_f32(YAW));
        cosine = cosf_n64(mem_f32(YAW));
        mem_wf32(CENTRE_Z, mem_f32(CENTRE_Z) - (y * cosine - x * sine) / 10.0f);
        held = mem_u16(A_PADS + 4);  // re-read (the same value)
    } else {
        // Orbit and raise / lower the eye.
        mem_wf32(YAW, mem_f32(YAW) - (f32)(s32)stick_x / 2000.0f);
        mem_wf32(EYE_Y, mem_f32(EYE_Y) + (f32)(s32)stick_y / 10.0f);
        if ((f64)mem_f32(EYE_Y) < 120.0)  // f64 120.0 built inline (the asm note's "3.46875" is its high half)
            mem_wf32(EYE_Y, 120.0f);
    }

    if (held & btn::DUp) {
        if (mem_u8(STEP_UD) < 255)
            mem_w8(STEP_UD, (u8)(mem_u8(STEP_UD) + 1));
    }
    if (held & btn::DDown) {
        if (mem_u8(STEP_UD) > 0)
            mem_w8(STEP_UD, (u8)(mem_u8(STEP_UD) - 1));
    }
    if (held & btn::DRight) {
        if (mem_u8(STEP_LR) < 255)
            mem_w8(STEP_LR, (u8)(mem_u8(STEP_LR) + 1));
    }
    if (held & btn::DLeft) {
        if (mem_u8(STEP_LR) > 0)
            mem_w8(STEP_LR, (u8)(mem_u8(STEP_LR) - 1));
    }

    mem_wf32(EYE_OFF_X, sinf_n64(mem_f32(YAW)) * mem_f32(RADIUS));
    f32 eye_off_z = cosf_n64(mem_f32(YAW)) * mem_f32(RADIUS);
    mem_wf32(EYE_OFF_Z, eye_off_z);
    camera_set(mem_f32(CENTRE_X) + mem_f32(EYE_OFF_X),   // eye x
               mem_f32(EYE_Y),                           // eye y
               mem_f32(CENTRE_Z) + eye_off_z,            // eye z
               mem_f32(CENTRE_X) + mem_f32(LOOK_OFF_X),  // look-at x
               mem_f32(LOOK_Y),                          // look-at y
               mem_f32(CENTRE_Z) + mem_f32(LOOK_OFF_Z)); // look-at z
}
}  // namespace wt
