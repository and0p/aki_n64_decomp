// The match camera (ovl_e 0x800E21B8-0x800E4B5C): the slots' points, the ring-arena framing target, the smoothing of
// the six camera values and the parameter block they end in, the camera mode word, plus the full-screen fade steps and
// the camera's state classes. Static port from the machine code, not yet run against a recording.
#include "nm_camera.h"
#include "nm_camera_frame.h"
#include "nm_camera_preset.h"
#include "nm_main_anim_setup.h"
#include "nm_main_models.h"
#include "nm_main_texdl.h"

namespace nm {

namespace {

enum : u32 {
    A_SLOT_POINTS = 0x80158EC0,  // 4 x 20 bytes: each slot's joint[0] world point (x, y, z), x un-mirrored
    A_SLOT_MODEL = 0x8016B920,   // s16[4]: the wrestler each slot's model is loaded for, negative = none (nm_tag writes it)
    A_CAM_LIVE = 0x80144CB0,     // s16: 1 while camera_update steers the camera, 0 after a -1 hold word
    A_CAM_WORD = 0x801594D2,     // s16: close-up request (slot + 1) << 8 | preset (0x3F), 0x40 cut; -1 holds the camera
    A_CAM_SHOT = 0x80158EA0,     // s16: 1 while a close-up preset runs, 0 after a framing shot
    A_CAM_MODE = 0x80159074,     // s16: camera mode (camera_mode_set)
    A_MODE_FLAG = 0x800A98C0,    // s8: read with the camera mode (nm_object.cpp calls it the debris-keep flag)
    A_ARENA_ID = 0x800A8968,     // s16: the arena (under 10 the rings; 10-24 backstage areas)
    A_PAD_KIND = 0x800A602C,     // s32[3]: compared with 1 in matches of type 0x01C00000 (meaning unknown)
    A_LOW_HEALTH = 0x800A10CC,   // u8[4]: hud_health_value per slot
    A_ZOOM_GOAL = 0x80159018,    // f32: zoom offset goal (always set to 0 here)
    A_ZOOM = 0x8015901C,         // f32: zoom offset, eased toward the goal
    A_CAM_EXTENT = 0x80159020,   // f32: the eased framing extent (0.01 x the wrestlers' spread)
    A_CAM_CUR = 0x80159024,      // f32[6]: the camera now: eye x, y, z, look-at x, y, z
    A_CAM_GOAL = 0x8015903C,     // f32[6]: their goals
    A_CAM_OUT = 0x80159058,      // f32[6]: the copy handed to camera_set
    A_CAM_PARAMS = 0x80158FF4,   // f32[6]: eye, look-at with z negated (the renderer's camera block)
    A_MUSIC = 0x80159070,        // s16: the picked music track
    A_FADE_NODE = 0x80158F18,    // the fade quad's node
    A_FADE_ALPHA = 0x80158F12,   // s16: the fade's alpha (its low byte at 0x80158F13)
    A_FADE_DRAW = 0x80158F2C,    // u32: the fade node's +20 pointer; bit 0x80 of the word there hides the quad (guess)
};

}  // namespace

// N64 0x800E21B8: places a node on the floor: the height place[1] is 90 when camera_distance_lod(place x, place z) is
// nonzero, else 0; then the node's local matrix (node + 0x1C) becomes a turn of place[3] degrees about y, translated to
// place[0..2]. `place` is x, y, z, yaw (f32). The matrix is in RDRAM, so it is copied out and back.
void camera_floor_snap(u32 node, u32 place) {
    if ((s16)camera_distance_lod(mem_f32(place), mem_f32(place + 8)) != 0)
        mem_wf32(place + 4, 90.0f);
    else
        mem_w32(place + 4, 0);
    f32 m[16];
    for (u32 i = 0; i < 16; i++)
        m[i] = mem_f32(node + 28 + 4 * i);
    mtx_rotate_y(m, mem_f32(place + 12));
    mtx_set_translation(m, mem_f32(place), mem_f32(place + 4), mem_f32(place + 8));
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 28 + 4 * i, m[i]);
}

// N64 0x800E2230: the slot's first joint record's world point (g_models[slot].joint[0].pt_a_world, +0xD0, 0x800A1200 + 2852 x slot) to `out`,
// x negated (the model block keeps x mirrored).
void joint_mirror(u32 out, s32 slot) {
    const Vec3 &p = g_models[slot].joint[0].pt_a_world;
    mem_wf32(out, -p.x);
    mem_wf32(out + 4, p.y);
    mem_wf32(out + 8, p.z);
}

// N64 0x800E2284: copies six floats (eye x, y, z, look-at x, y, z) into the camera block 0x80158FF4, both z negated.
void camera_set(u32 src) {
    mem_wf32(A_CAM_PARAMS, mem_f32(src));
    mem_wf32(A_CAM_PARAMS + 4, mem_f32(src + 4));
    mem_wf32(A_CAM_PARAMS + 8, -mem_f32(src + 8));
    mem_wf32(A_CAM_PARAMS + 12, mem_f32(src + 12));
    mem_wf32(A_CAM_PARAMS + 16, mem_f32(src + 16));
    mem_wf32(A_CAM_PARAMS + 20, -mem_f32(src + 20));
}

// N64 0x800E2338: the picked music track (0x80159070).
s16 music_selected() { return mem_s16(A_MUSIC); }

namespace {

// The slot-list collection camera_update does twice (inline in the original): the loaded slots (A_SLOT_MODEL >= 0)
// whose bit is set in `bits`, in slot order, into list[n...]; returns the new count.
u16 camera_collect(u16 *list, u32 bits) {
    u16 n = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_MODEL + 2 * i) < 0)
            continue;
        if (!((bits & 0xFFFF) >> i & 1))
            continue;
        list[n] = (u16)i;
        n++;
    }
    return n;
}

}  // namespace

// N64 0x800E2344: the match camera each frame. `hold` (low 16 bits) nonzero: only the bookkeeping.
// 1. Word A_CAM_WORD == -1: it and A_CAM_LIVE are cleared (the camera is left alone). Otherwise A_CAM_LIVE = 1, each
//    loaded slot's point is copied (joint_mirror into A_SLOT_POINTS), and the list of slots in play is built from
//    wrestlers_status_bits (in matches of type 0x01C00000 with one of the words 0x800A602C-34 equal to 1, from
//    slots_in_use instead). For each listed slot whose opponent is also in the mask: its animation event (anim_slot_event)
//    asks for close-up preset event + 19 (events 1-7 and 12+; 8-11 do not) when no request is pending, and its
//    low-health flag goes to 0x800A10CC + slot.
// 2. Unless held: with the camera live, either the framing target (camera_target in the rings and arena 22,
//    camera_target_b elsewhere; clears the request) or, when the listed slots are under 3 (camera mode 0, or the flag
//    0x800A98C0 set), in a cage (type 0x10000) or for a request preset >= 32, and not with a guest referee (0x80000):
//    a close-up camera_preset for a request preset >= 20 with a slot (not in a cage; 0x40 added on its first frame),
//    else camera_frame_all. The zoom offset 0x8015901C eases a tenth of the way to its goal 0x80159018 (0 here),
//    snapping to 0 under 0.1.
void camera_update(s32 hold) {
    u16 list[4];  // the stack list (sp+16) handed to camera_frame_all / camera_preset
    u16 n = 4;
    u32 bits = 0;
    if (mem_s16(A_CAM_WORD) == -1) {
        mem_w16(A_CAM_WORD, 0);
        mem_w16(A_CAM_LIVE, 0);
    } else {
        mem_w16(A_CAM_LIVE, 1);
        for (u32 i = 0; i < 4; i++) {
            list[i] = (u16)i;
            if (mem_s16(A_SLOT_MODEL + 2 * i) >= 0)
                joint_mirror(A_SLOT_POINTS + 20 * i, (s32)i);
        }
        bits = wrestlers_status_bits();
        n = camera_collect(list, bits);
        if ((g_match_type & 0x01C00000) &&
            (mem_s32(A_PAD_KIND) == 1 || mem_s32(A_PAD_KIND + 4) == 1 || mem_s32(A_PAD_KIND + 8) == 1)) {
            bits = slots_in_use();
            n = camera_collect(list, bits);
        }
        u32 mask = bits & 0xFFFF;
        for (u32 k = 0; k < n; k++) {
            u16 slot = list[k];
            if (!(mask >> (slot & 31) & 1))
                continue;
            if (!(mask >> ((u32)wrestler_byte_363(slot) & 31) & 1))
                continue;
            u32 ev = anim_slot_event((s16)list[k]);
            if (mem_s16(A_CAM_WORD) == 0 && (ev & 0xFFFF) != 0 && (u16)(ev - 8) >= 4) {
                u32 w = ev + 19;
                mem_w16(A_CAM_WORD, (u16)w);
                mem_w16(A_CAM_WORD, (u16)(w | (u32)(list[k] + 1) << 8));
            }
            u8 low = (u8)hud_health_value(list[k]);
            mem_w8(A_LOW_HEALTH + list[k], low);
        }
    }
    if ((s16)hold != 0)
        return;
    if (mem_s16(A_CAM_LIVE) != 0) {
        bool few = (mem_s16(A_CAM_MODE) == 0 || mem_s8(A_MODE_FLAG) != 0) && n < 3;
        bool close = few || (g_match_type & 0x10000) || (mem_u16(A_CAM_WORD) & 0x3F) >= 32;
        if (close && !(g_match_type & 0x80000)) {
            u16 word = mem_u16(A_CAM_WORD);
            if ((word & 0x3F) >= 20 && (word & 0x700) && !(g_match_type & 0x10000)) {
                if (mem_s16(A_CAM_SHOT) == 0)
                    mem_w16(A_CAM_WORD, (u16)(word | 0x40));
                camera_preset(mem_s16(A_CAM_WORD), list);
                mem_w16(A_CAM_WORD, 0);
                mem_w16(A_CAM_SHOT, 1);
            } else {
                camera_frame_all(mem_s16(A_CAM_WORD), list);
                mem_w32(A_ZOOM_GOAL, 0);
                mem_w16(A_CAM_SHOT, 0);
            }
        } else {
            s16 arena = mem_s16(A_ARENA_ID);
            if (arena < 10 || arena == 22)
                camera_target();
            else
                camera_target_b();
            mem_w16(A_CAM_WORD, 0);
            mem_w32(A_ZOOM_GOAL, 0);
            mem_w16(A_CAM_SHOT, 0);
        }
    } else {
        mem_w32(A_ZOOM_GOAL, 0);
    }
    f32 goal = mem_f32(A_ZOOM_GOAL);
    f32 zoom = mem_f32(A_ZOOM);
    if (goal == zoom)
        return;
    zoom = (f32)((f64)zoom + (f64)(goal - zoom) * 0.1);  // 0x8014E258
    mem_wf32(A_ZOOM, zoom);
    if ((f64)absf_b(zoom) < 0.1)
        mem_w32(A_ZOOM, 0);
}

// N64 0x800E27C0: moves the camera value at `cur` a tenth of the way to `goal` (0.1 the double 0x8014E260); once the
// step is under 0.1 it snaps to the goal.
void camera_smooth(u32 goal, u32 cur) {
    f32 step = (f32)((f64)(mem_f32(cur) - mem_f32(goal)) * 0.1);
    if (0.1 <= (f64)absf_b(step))
        mem_wf32(cur, mem_f32(cur) - step);
    else
        mem_wf32(cur, mem_f32(goal));
}

// N64 0x800E284C: wraps an angle in radians into [0, 2 pi] (2 pi from the doubles 0x8014E268 / 0x8014E270): 2 pi off
// in double while above 2 pi, 2 pi on while below 0, rounding to f32 after each step.
f32 angle_wrap_f(f32 a) {
    f64 d = (f64)a;
    while (6.283185307179586 < d) {
        d = d - 6.283185307179586;
        a = (f32)d;
        d = (f64)a;
    }
    if (a < 0.0f) {
        d = (f64)a;
        for (;;) {
            d = d + 6.283185307179586;
            a = (f32)d;
            if (!(a < 0.0f))
                break;
            d = (f64)a;
        }
    }
    return a;
}

// N64 0x800E28C0: the framing target in the rings (arena under 10) and arena 22 (camera_update's choice; the cases for
// 10-21, 23 and 24 below are not reached from there).
// 1. The mask: slots_in_use in matches of type 0x01C82000, else wrestlers_status_bits; in elimination (type 0x4000) or
//    with rules 0x100000 the slots not finished ((status ^ 0x3C0) >> 6) instead; all four when none is set.
// 2. Over the loaded slots in the mask: the box of the points' x and z (A_SLOT_POINTS) and the mean height. The centre
//    is half the box (z negated); the spread the larger of 1.4 x the x extent and the z extent (the x one in arena
//    20), x 0.01. A spread of 9 or more (30 outside the rings) with centre z >= -280 gives the wide shot: centre 0, 0,
//    height 150, spread 14.
// 3. The extent 0x80159020 moves a tenth toward the spread. Eye z = centre z + 400 + extent x 100; eye y = extent x 40
//    + 300 in the rings (per arena otherwise: x 30 + 120, or + 150 in 20); centre x clamped per arena (21: -340..240,
//    22: -500..420 with eye z under 200 -> 220, 24: +-300).
// 4. New goals for eye x, y, z and look-at x, z when the eye's (x, z) moves 80 or the look-at's 40; look-at y = mean
//    height - extent x 10 (rings) / x 5, or x 20 in 20 (which also adds extent x 50 + 350 to the eye-z goal every
//    call), its goal set on a change of 40.
// 5. camera_smooth on the six values, copied to 0x80159058 for camera_set.
void camera_target() {
    f32 min_x = 0.0f, max_x = 0.0f, min_z = 0.0f, max_z = 0.0f;  // f26, f28, f22, f30
    u32 count = 0;                                              // s1
    f32 height = 0.0f;                                          // s0: the sum, then the mean, of the points' y
    u32 mask;
    if (g_match_type & 0x01C82000)
        mask = slots_in_use();
    else
        mask = wrestlers_status_bits();
    if ((g_match_type & 0x4000) || (g_match_rules & 0x100000))
        mask = ((wrestlers_status_bits() ^ 0x3C0) & 0xFFFF) >> 6;
    if ((mask & 0xF) == 0)
        mask |= 0xF;
    mask &= 0xFFFF;
    bool first = true;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_MODEL + 2 * i) < 0)
            continue;
        if (!(mask >> i & 1))
            continue;
        f32 x = mem_f32(A_SLOT_POINTS + 20 * i);
        f32 z = mem_f32(A_SLOT_POINTS + 20 * i + 8);
        if (first) {
            first = false;
            min_x = x;
            min_z = z;
            max_x = min_x;
            max_z = min_z;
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
        height = height + mem_f32(A_SLOT_POINTS + 20 * i + 4);
    }
    f32 cx = (f32)((f64)(max_x + min_x) * 0.5);       // 0x8014E278
    f32 cz = (f32)((f64)(-(max_z + min_z)) * 0.5);
    if ((count & 0xFFFF) != 0)
        height = height / (f32)(s32)(count & 0xFFFF);
    f32 ext_x = (f32)((f64)absf_b(max_x - min_x) * 1.4);  // 0x8014E280
    f32 spread = absf_b(max_z - min_z);
    if (spread < ext_x)
        spread = ext_x;
    s16 arena = mem_s16(A_ARENA_ID);
    if (arena == 20)
        spread = ext_x;
    spread = (f32)((f64)spread * 0.01);  // 0x8014E288
    f32 wide = 9.0f;
    if (!(arena < 10))
        wide = 30.0f;
    if (wide <= spread && -280.0 <= (f64)cz) {  // 0x8014E290
        height = 150.0f;
        spread = 14.0f;
        cx = 0.0f;
        cz = 0.0f;
    }
    f32 ext = mem_f32(A_CAM_EXTENT);
    ext = (f32)((f64)ext - (f64)(ext - spread) * 0.1);  // 0x8014E298
    f32 eye_z = (cz + 400.0f) + ext * 100.0f;
    mem_wf32(A_CAM_EXTENT, ext);
    f32 eye_y;
    // Jump table 0x8014E2A0 on (s16)(arena - 10), 15 cases.
    switch ((u32)(s32)(s16)(mem_u16(A_ARENA_ID) - 10)) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:  // arenas 10-19
    case 13:                                                                     // arena 23
        eye_y = mem_f32(A_CAM_EXTENT) * 30.0f + 120.0f;
        break;
    case 11:  // arena 21
        if (cx < -340.0f)
            cx = -340.0f;
        else if (240.0f < cx)
            cx = 240.0f;
        eye_y = mem_f32(A_CAM_EXTENT) * 30.0f + 120.0f;
        break;
    case 14:  // arena 24
        if (cx < -300.0f)
            cx = -300.0f;
        else if (300.0f < cx)
            cx = 300.0f;
        eye_y = mem_f32(A_CAM_EXTENT) * 30.0f + 120.0f;
        break;
    case 12:  // arena 22
        if (cx < -500.0f)
            cx = -500.0f;
        else if (420.0f < cx)
            cx = 420.0f;
        if (eye_z < 200.0f)
            eye_z = 220.0f;
        eye_y = mem_f32(A_CAM_EXTENT) * 30.0f + 120.0f;
        break;
    case 10:  // arena 20
        eye_y = mem_f32(A_CAM_EXTENT) * 30.0f + 150.0f;
        break;
    default:  // the rings (arena under 10) and anything over 24
        eye_y = ext * 40.0f + 300.0f;
        break;
    }
    f32 dx = mem_f32(A_CAM_CUR) - cx;
    f32 dz = mem_f32(A_CAM_CUR + 8) - eye_z;
    if (80.0f <= sqrtf_n64(dx * dx + dz * dz)) {
        mem_wf32(A_CAM_GOAL, cx);
        mem_wf32(A_CAM_GOAL + 4, eye_y);
        mem_wf32(A_CAM_GOAL + 8, eye_z);
        mem_wf32(A_CAM_GOAL + 12, cx);
        mem_wf32(A_CAM_GOAL + 20, cz);
    }
    dx = mem_f32(A_CAM_CUR + 12) - cx;
    dz = mem_f32(A_CAM_CUR + 20) - cz;
    if (40.0f <= sqrtf_n64(dx * dx + dz * dz)) {
        mem_wf32(A_CAM_GOAL, cx);
        mem_wf32(A_CAM_GOAL + 4, eye_y);
        mem_wf32(A_CAM_GOAL + 8, eye_z);
        mem_wf32(A_CAM_GOAL + 12, cx);
        mem_wf32(A_CAM_GOAL + 20, cz);
    }
    arena = mem_s16(A_ARENA_ID);
    if (arena < 10) {
        height = height - mem_f32(A_CAM_EXTENT) * 10.0f;
    } else if (arena == 20) {
        f32 e = mem_f32(A_CAM_EXTENT);
        f32 lift = e * 50.0f;
        f32 drop = e * 20.0f;
        lift = lift + 350.0f;
        height = height - drop;
        mem_wf32(A_CAM_GOAL + 8, mem_f32(A_CAM_GOAL + 8) + lift);
    } else {
        height = height - mem_f32(A_CAM_EXTENT) * 5.0f;
    }
    if (40.0f <= absf_b(mem_f32(A_CAM_CUR + 16) - height))
        mem_wf32(A_CAM_GOAL + 16, height);
    for (u32 i = 0; i < 6; i++)
        camera_smooth(A_CAM_GOAL + 4 * i, A_CAM_CUR + 4 * i);
    for (u32 i = 0; i < 6; i++)
        mem_wf32(A_CAM_OUT + 4 * i, mem_f32(A_CAM_CUR + 4 * i));
    camera_set(A_CAM_OUT);
}

// N64 0x800E4B38: empty.
void nullsub_camera() {}

// N64 0x800E4B48: sets the camera mode (0x80159074).
void camera_mode_set(s16 mode) { mem_w16(A_CAM_MODE, (u16)mode); }

// N64 0x800E4B54: the camera mode (0x80159074).
s16 camera_mode_get() { return mem_s16(A_CAM_MODE); }

// N64 0x800E5750: one step of a fade in to colour (r, g, b): while the alpha 0x80158F12 is under 255 it rises by `step`
// (capped at 255), the quad is rebuilt (fade_quad_build on 0x80158F18) and shown (bit 0x80 cleared in the word the
// node's +20 points at); returns 1. Returns 0 once the alpha has reached 255.
s32 fade_in_step(s32 r, s32 g, s32 b, s32 step) {
    s16 alpha = mem_s16(A_FADE_ALPHA);
    if (!(alpha < 255))
        return 0;
    s32 a = alpha + (step & 0xFF);
    mem_w16(A_FADE_ALPHA, (u16)a);
    if (!((s16)a < 256))
        mem_w16(A_FADE_ALPHA, 255);
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, mem_u8(A_FADE_ALPHA + 1));
    u32 p = mem_u32(A_FADE_DRAW);
    mem_w32(p, mem_u32(p) & ~0x80u);
    return 1;
}

// N64 0x800E57F8: one step of a fade out: while the alpha is over `step` it falls by `step` and the quad is rebuilt;
// returns 1. Otherwise the alpha goes to 0, the quad is hidden (bit 0x80 set) and it returns 0.
s32 fade_out_step(s32 r, s32 g, s32 b, s32 step) {
    s16 alpha = mem_s16(A_FADE_ALPHA);
    if (!((step & 0xFF) < alpha)) {
        u32 p = mem_u32(A_FADE_DRAW);
        u32 f = mem_u32(p);
        mem_w16(A_FADE_ALPHA, 0);
        mem_w32(p, f | 0x80);
        return 0;
    }
    s32 a = alpha - (step & 0xFF);
    mem_w16(A_FADE_ALPHA, (u16)a);
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, a & 0xFF);
    return 1;
}

// N64 0x800ED844: the camera's class of a slot by its state: 2 in a pin from a move (0x4A), 16 in a running shoulder
// block (0x07) with flags8c 0x10, 1 in a grapple move (0x55) with flags78 0x04, 4 countering a strike (0x64), else 0.
s32 camera_state_class(s32 slot) {
    const Wrestler *w = &g_wrestlers[slot];
    s32 st = w->state;
    s32 cls = 0;
    if (st == state::PinFromMoveAttacker) {
        cls = 2;
    } else if (st < 75) {
        if (st == state::RunningShoulderBlock && (w->flags8c & 0x10))
            cls = 16;
    } else if (st == state::MoveAttacker) {
        if (w->flags78 & 0x4)
            cls = 1;
    } else if (st == state::StrikeCounterAttacker) {
        cls = 4;
    }
    return cls;
}

}  // namespace nm
