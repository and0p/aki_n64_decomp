// vp_camera.cpp: see README.md. Ported by difference from src/nomercy/nm_camera.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F03E4: places a node on the floor: the height place[1] is 90 when camera_distance_lod(place x, place z) is
// nonzero, else 0; then the node's local matrix (node + 0x1C, in RDRAM) becomes a turn of place[3] degrees about y,
// translated to place[0..2]. `place` is x, y, z, yaw (f32).
// No Mercy: camera_floor_snap (0x800E21B8). No difference found (the matrix calls take the RDRAM address directly).
void camera_floor_snap(u32 node, u32 place) {
    if ((s16)camera_distance_lod(mem_f32(place), mem_f32(place + 8)) != 0)
        mem_wf32(place + 4, 90.0f);
    else
        mem_w32(place + 4, 0);
    mtx_rotate_y(node + 28, mem_f32(place + 12));
    mtx_set_translation(node + 28, mem_f32(place), mem_f32(place + 4), mem_f32(place + 8));
}

// N64 0x800F045C: copies six floats (eye x, y, z, look-at x, y, z) into the camera block 0x8015D8E4, both z negated.
// No Mercy: camera_set (0x800E2284). No difference found (the block is at 0x8015D8E4 here).
void camera_set(u32 src) {
    mem_wf32(0x8015D8E4, mem_f32(src));
    mem_wf32(0x8015D8E4 + 4, mem_f32(src + 4));
    mem_wf32(0x8015D8E4 + 8, -mem_f32(src + 8));
    mem_wf32(0x8015D8E4 + 12, mem_f32(src + 12));
    mem_wf32(0x8015D8E4 + 16, mem_f32(src + 16));
    mem_wf32(0x8015D8E4 + 20, -mem_f32(src + 20));
}

// N64 0x800F0528: the match camera each frame. `hold` (low 16 bits) nonzero: only the bookkeeping and the zoom ease.
// 1. Camera word 0x8016C012 == -1: it and the live flag 0x801520FC are cleared. Otherwise live = 1; a request for preset
//    33 shows a caption for its slot (func_800E8948); each loaded slot's joint-0 point is copied, x negated, into
//    0x8015D7B0 (20 bytes a slot); the slots in play are the loaded ones in wrestlers_status_bits (all four, unfiltered,
//    in matches of type 0x200). For each listed slot whose opponent is also in the mask: its animation event asks for
//    preset event + 19 (events 1-7 and 12+) when no request is pending, and its health value goes to 0x8009D5C8 + slot.
// 2. Unless held, with the camera live: with 3 or more listed slots and a request preset under 32, camera_target
//    (clears the request); otherwise a close-up camera_preset for a request preset >= 20 with a slot (0x40 added on its
//    first frame), else camera_frame_all. The zoom offset 0x8015D90C eases a tenth of the way to its goal 0x8015D908
//    (0 here), snapping to 0 under 0.1.
// No Mercy: camera_update (0x800E2344). The hold skips only step 2 (No Mercy returns before the zoom ease); preset 33
// calls func_800E8948 (new); joint_mirror is inlined; no slots_in_use override (0x01C00000 / 0x800A602C) and the list
// is not filtered at all in matches of type 0x200; the choice is only "3+ slots and preset < 32" (no camera mode / flag
// 0x800A98C0, no cage 0x10000, no guest referee 0x80000, no arena test or camera_target_b).
void camera_update(s32 hold) {
    u16 list[4];  // the stack list (sp+16) handed to camera_frame_all / camera_preset
    u16 n = 4;
    u16 word = mem_u16(0x8016C012);  // close-up request (slot + 1) << 8 | preset (0x3F), 0x40 cut; -1 holds the camera
    if ((s16)word == -1) {
        mem_w16(0x8016C012, 0);
        mem_w16(0x801520FC, 0);  // No Mercy's A_CAM_LIVE
    } else {
        mem_w16(0x801520FC, 1);
        if ((word & 0x3F) == 33) {
            // The request's slot ((s16)word >> 8, minus 1; -1 when the word has no slot, read literally) and the s16 at
            // 0x800A44D0 + 2 x slot (meaning unknown): func_800E8948 builds a text caption (text_create) from them.
            s32 slot = ((s16)word >> 8) - 1;
            func_800E8948((s16)slot, mem_s16(0x800A44D0 + 2 * slot));
        }
        for (u32 i = 0; i < 4; i++) {
            list[i] = (u16)i;
            if (mem_s16(0x80175124 + 2 * i) >= 0) {  // the slot's model is loaded (No Mercy's A_SLOT_MODEL)
                // joint_mirror inlined: the slot's joint-0 world point in its model block (2480 bytes a slot), x negated.
                u32 src = 0x8009D6F0 + 2480 * i;
                u32 dst = 0x8015D7B0 + 20 * i;
                mem_wf32(dst, -mem_f32(src));
                mem_wf32(dst + 4, mem_f32(src + 4));
                mem_wf32(dst + 8, mem_f32(src + 8));
            }
        }
        u16 bits = wrestlers_status_bits();
        if (!(g_match_type & 0x200)) {
            n = 0;
            for (u32 i = 0; i < 4; i++) {
                if (mem_s16(0x80175124 + 2 * i) < 0)
                    continue;
                if (!((u32)bits >> i & 1))
                    continue;
                list[n] = (u16)i;
                n++;
            }
        }
        u32 mask = bits;
        for (u32 k = 0; k < n; k++) {
            u16 slot = list[k];
            if (!(mask >> (slot & 31) & 1))
                continue;
            if (!(mask >> ((u32)wrestler_byte_363(slot) & 31) & 1))
                continue;
            u32 ev = anim_slot_event((s16)list[k]);
            if (mem_s16(0x8016C012) == 0 && (ev & 0xFFFF) != 0 && !((u16)(ev - 8) < 4)) {
                u32 w = ev + 19;
                mem_w16(0x8016C012, (u16)w);
                mem_w16(0x8016C012, (u16)(w | (u32)(list[k] + 1) << 8));
            }
            u8 health = (u8)hud_health_value(list[k]);
            mem_w8(0x8009D5C8 + list[k], health);  // No Mercy's A_LOW_HEALTH
        }
    }
    if ((s16)hold == 0) {
        if (mem_s16(0x801520FC) != 0) {
            if (!(n < 3) && (mem_u16(0x8016C012) & 0x3F) < 32) {
                camera_target();
                mem_w16(0x8016C012, 0);
                mem_w32(0x8015D908, 0);  // zoom goal
                mem_w16(0x8015D790, 0);  // close-up running (No Mercy's A_CAM_SHOT)
            } else {
                u16 req = mem_u16(0x8016C012);
                if ((req & 0x3F) >= 20 && (req & 0x700)) {
                    if (mem_s16(0x8015D790) == 0)
                        mem_w16(0x8016C012, (u16)(req | 0x40));
                    camera_preset(mem_s16(0x8016C012), list);
                    mem_w16(0x8016C012, 0);
                    mem_w16(0x8015D790, 1);
                } else {
                    camera_frame_all((s16)req, list);
                    mem_w32(0x8015D908, 0);
                    mem_w16(0x8015D790, 0);
                }
            }
        } else {
            mem_w32(0x8015D908, 0);
        }
    }
    f32 goal = mem_f32(0x8015D908);
    f32 zoom = mem_f32(0x8015D90C);
    if (goal == zoom)
        return;
    zoom = (f32)((f64)zoom + (f64)(goal - zoom) * 0.1);  // 0x801548F0
    mem_wf32(0x8015D90C, zoom);
    if ((f64)absf_b(zoom) < 0.1)
        mem_w32(0x8015D90C, 0);
}

// N64 0x800F08E8: the framing target.
// 1. The mask: wrestlers_status_bits, reduced to the slots not finished ((bits ^ 0x3C0) >> 6) unless the match type
//    has 0x400.
// 2. Over the loaded slots in the mask: the box of the points' x and z (0x8015D7B0) and the mean height (not guarded:
//    no slot gives 0 / 0). The centre is half the box (z negated); the spread the larger of 1.4 x the x extent and the
//    z extent, x 0.01. A spread of 9 or more with centre z >= -280 gives the wide shot: centre 0, 0, height 150,
//    spread 14.
// 3. The extent 0x8015D910 moves a tenth toward the spread. Eye y = extent x 40 + 300, eye z = centre z + 400 +
//    extent x 100. When a slot in the mask has the float at 0x8009D630 + 2480 x slot equal to 0 and its point z at 280
//    or more, and any of the four points has z at 400 or less: centre z = (centre z + 50) x 1.2, eye y + 200,
//    eye z - 200.
// 4. New goals for eye x, y, z and look-at x, z when the eye's (x, z) moves 80 or the look-at's 40; look-at y = mean
//    height - extent x 10, its goal set on a change of 40.
// 5. Each of the six values moves a tenth toward its goal (snapping under 0.1), is copied to 0x8015D948, and goes to
//    the camera block as camera_set does.
// No Mercy: camera_target (0x800E28C0). No slots_in_use, the not-finished mask is the default (No Mercy: only in
// elimination / rules 0x100000) and is skipped by match type 0x400, no "all four when empty"; the mean is not guarded;
// no arena cases at all (no arena-20 spread, no 30 threshold, no per-arena eye y or x clamps, no arena-20 lift, look-at
// always x 10); the 280 / 400 z shift is new; camera_smooth and camera_set are inlined.
void camera_target() {
    f32 min_x = 0.0f, max_x = 0.0f, min_z = 0.0f, max_z = 0.0f;  // f6, f12, f22, f24
    f32 height = 0.0f;                                          // f28: the sum, then the mean, of the points' y
    u32 count = 0;                                              // s1
    u16 mask = wrestlers_status_bits();                          // s0
    if (!(g_match_type & 0x400))
        mask = (u16)(((u32)(mask ^ 0x3C0) & 0xFFFF) >> 6);  // the slots not finished
    bool first = true;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(0x80175124 + 2 * i) < 0)  // model not loaded
            continue;
        if (!((u32)mask >> i & 1))
            continue;
        f32 x = mem_f32(0x8015D7B0 + 20 * i);
        f32 z = mem_f32(0x8015D7B0 + 20 * i + 8);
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
        height = height + mem_f32(0x8015D7B0 + 20 * i + 4);
    }
    f32 cx = (f32)((f64)(max_x + min_x) * 0.5);  // 0x801548F8
    f32 cz = (f32)((f64)(-(max_z + min_z)) * 0.5);
    height = height / (f32)(s32)(count & 0xFFFF);  // the original divides even with no slot counted
    f32 ext_x = (f32)((f64)absf_b(max_x - min_x) * 1.4);  // 0x80154900
    f32 spread = absf_b(max_z - min_z);
    if (spread < ext_x)
        spread = ext_x;
    spread = (f32)((f64)spread * 0.01);  // 0x80154908
    if (9.0 <= (f64)spread && -280.0 <= (f64)cz) {  // 0x80154910, 0x80154918
        height = 150.0f;
        cx = 0.0f;
        spread = 14.0f;
        cz = 0.0f;
    }
    f32 ext = mem_f32(0x8015D910);
    ext = (f32)((f64)ext - (f64)(ext - spread) * 0.1);  // 0x80154920
    f32 eye_y = ext * 40.0f + 300.0f;
    f32 eye_z = (cz + 400.0f) + ext * 100.0f;
    mem_wf32(0x8015D910, ext);
    // A slot in the mask with the float at +0xC0 before its joint-0 point in the model block (0x8009D630 + 2480 x slot)
    // equal to 0, standing at z 280 or more (0x80154928-40, all 280.0).
    bool far_side = false;
    for (u32 i = 0; i < 4 && !far_side; i++) {
        if ((mask >> i & 1) && mem_f32(0x8009D630 + 2480 * i) == 0.0f &&
            280.0 <= (f64)mem_f32(0x8015D7B0 + 20 * i + 8))
            far_side = true;
    }
    if (far_side) {
        // ? all four points are tested here, loaded or not and in the mask or not, as the asm does.
        bool near = false;
        for (u32 i = 0; i < 4 && !near; i++) {
            if ((f64)mem_f32(0x8015D7B0 + 20 * i + 8) <= 400.0)  // 0x80154948
                near = true;
        }
        if (near) {
            cz = cz + 50.0f;
            cz = (f32)((f64)cz * 1.2);  // 0x80154950
            eye_y = eye_y + 200.0f;
            eye_z = eye_z - 200.0f;
        }
    }
    // The camera now (0x8015D914, f32[6]: eye x, y, z, look-at x, y, z) and its goals (0x8015D92C).
    f32 dx = mem_f32(0x8015D914) - cx;
    f32 dz = mem_f32(0x8015D914 + 8) - eye_z;
    if (80.0f <= sqrtf_n64(dx * dx + dz * dz)) {
        mem_wf32(0x8015D92C, cx);
        mem_wf32(0x8015D92C + 4, eye_y);
        mem_wf32(0x8015D92C + 8, eye_z);
        mem_wf32(0x8015D92C + 12, cx);
        mem_wf32(0x8015D92C + 20, cz);
    }
    dx = mem_f32(0x8015D914 + 12) - cx;
    dz = mem_f32(0x8015D914 + 20) - cz;
    if (40.0f <= sqrtf_n64(dx * dx + dz * dz)) {
        mem_wf32(0x8015D92C, cx);
        mem_wf32(0x8015D92C + 4, eye_y);
        mem_wf32(0x8015D92C + 8, eye_z);
        mem_wf32(0x8015D92C + 12, cx);
        mem_wf32(0x8015D92C + 20, cz);
    }
    height = height - mem_f32(0x8015D910) * 10.0f;
    if (40.0f <= absf_b(mem_f32(0x8015D914 + 16) - height))
        mem_wf32(0x8015D92C + 16, height);
    // camera_smooth inlined, once per value (its 0.1 constants at 0x80154958-80, all 0.1).
    for (u32 i = 0; i < 6; i++) {
        u32 cur = 0x8015D914 + 4 * i;
        u32 gl = 0x8015D92C + 4 * i;
        f32 d = (f32)((f64)(mem_f32(cur) - mem_f32(gl)) * 0.1);
        if (0.1 <= (f64)absf_b(d))
            mem_wf32(cur, mem_f32(cur) - d);
        else
            mem_wf32(cur, mem_f32(gl));
    }
    for (u32 i = 0; i < 6; i++)
        mem_wf32(0x8015D948 + 4 * i, mem_f32(0x8015D914 + 4 * i));
    camera_set(0x8015D948);  // inlined in the original: the same six stores into 0x8015D8E4, both z negated
}

// N64 0x800F38D4: one step of a fade in to colour (r, g, b): while the alpha 0x8015D802 is under 255 it rises by 8
// (capped at 255), the quad is rebuilt (fade_quad_build on 0x8015D808) and shown (bit 0x80 cleared in the word
// 0x8015D81C points at); returns 1. Returns 0 once the alpha has reached 255.
// No Mercy: fade_in_step (0x800E5750). The step is the constant 8: there is no step argument (a3 is not read).
s32 fade_in_step(s32 r, s32 g, s32 b) {
    s16 alpha = mem_s16(0x8015D802);
    if (!(alpha < 255))
        return 0;
    s32 a = alpha + 8;
    mem_w16(0x8015D802, (u16)a);
    if (!((s16)a < 256))
        mem_w16(0x8015D802, 255);
    fade_quad_build(0x8015D808, r & 0xFF, g & 0xFF, b & 0xFF, mem_u8(0x8015D803));
    u32 p = mem_u32(0x8015D81C);  // the fade node's +20 pointer (No Mercy's A_FADE_DRAW)
    mem_w32(p, mem_u32(p) & ~0x80u);
    return 1;
}

// N64 0x800F3978: one step of a fade out: while the alpha is 17 or more it falls by 8 and the quad is rebuilt; returns
// 1. Otherwise the quad is hidden (bit 0x80 set) and it returns 0; the alpha is left as it is.
// No Mercy: fade_out_step (0x800E57F8). The step is the constant 8 (no step argument); the quad hides at alpha 16 or
// less (No Mercy: alpha <= step); the hide path does not zero the alpha (No Mercy sets it to 0).
s32 fade_out_step(s32 r, s32 g, s32 b) {
    s16 alpha = mem_s16(0x8015D802);
    if (alpha < 17) {
        u32 p = mem_u32(0x8015D81C);
        mem_w32(p, mem_u32(p) | 0x80);
        return 0;
    }
    s32 a = alpha - 8;
    mem_w16(0x8015D802, (u16)a);
    fade_quad_build(0x8015D808, r & 0xFF, g & 0xFF, b & 0xFF, a & 0xFF);
    return 1;
}

// N64 0x800FB68C: the camera's class of a slot by its state: 2 in a pin from a move (0x4D), 16 in a running shoulder
// block (0x07) with flags8c 0x10, 1 in a grapple move (0x58) with flags78 0x04, 4 countering a strike (0x6D), else 0.
// No Mercy: camera_state_class (0x800ED844). No difference found.
s32 camera_state_class(s32 slot) {
    // The original does not check the slot.
    if ((u32)slot >= 4)
        VP_UNPORTED("camera_state_class: slot past the four wrestlers");
    const Wrestler *w = &g_wrestlers[slot];
    s32 st = w->state;
    s32 cls = 0;
    if (st == 77) {  // 0x4D: pin from a move, attacker (No Mercy 0x4A PinFromMoveAttacker)
        cls = 2;
    } else if (st < 78) {
        if (st == 7 && (w->flags8c & 0x10))  // 0x07: running shoulder block
            cls = 16;
    } else if (st == 88) {  // 0x58: grapple move, attacker (No Mercy 0x55 MoveAttacker)
        if (w->flags78 & 0x4)
            cls = 1;
    } else if (st == 109) {  // 0x6D: countering a strike (No Mercy 0x64 StrikeCounterAttacker)
        cls = 4;
    }
    return cls;
}

}  // namespace vpw2
