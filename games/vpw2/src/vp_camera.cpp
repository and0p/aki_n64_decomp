// vp_camera.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_camera.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F03E4: places a node on the floor: the height place[1] is 90 when point_in_ring_area(place x, place z) is
// nonzero, else 0; then the node's local matrix (node + 0x1C, in RDRAM) becomes a turn of place[3] degrees about y,
// translated to place[0..2]. `place` is x, y, z, yaw (f32).
// No Mercy: node_floor_place (0x800E21B8). No difference found (the matrix calls take the RDRAM address directly).
void node_floor_place(u32 node, u32 place) {
    if ((s16)point_in_ring_area(mem_f32(place), mem_f32(place + 8)) != 0)
        mem_wf32(place + 4, 90.0f);
    else
        mem_w32(place + 4, 0);
    mtx_rotate_y(node + 28, mem_f32(place + 12));
    mtx_set_translation(node + 28, mem_f32(place), mem_f32(place + 4), mem_f32(place + 8));
}

// N64 0x800F045C: copies six floats (eye x, y, z, look-at x, y, z) into the camera block 0x8015D8E4, both z negated.
// No Mercy: camera_set (0x800E2284). No difference found (the block is at 0x8015D8E4 here).
void camera_set(u32 src) {
    mem_wf32(A_CAM_VIEW_BLOCK, mem_f32(src));
    mem_wf32(A_CAM_VIEW_BLOCK + 4, mem_f32(src + 4));
    mem_wf32(A_CAM_VIEW_BLOCK + 8, -mem_f32(src + 8));
    mem_wf32(A_CAM_VIEW_BLOCK + 12, mem_f32(src + 12));
    mem_wf32(A_CAM_VIEW_BLOCK + 16, mem_f32(src + 16));
    mem_wf32(A_CAM_VIEW_BLOCK + 20, -mem_f32(src + 20));
}

// N64 0x800F0528: the match camera each frame. `hold` (low 16 bits) nonzero: only the bookkeeping and the roll ease.
// No Mercy: camera_update (0x800E2344).
// - The hold skips only step 2 (No Mercy returns before the roll ease).
// - Preset 33 calls hud_slot_name_text (new); joint_mirror is inlined.
// - No slots_in_use override (0x01C00000 / 0x800A602C), and the list is not filtered at all in matches of type 0x200.
// - The choice is only "3+ slots and preset < 32" (no camera mode / flag 0x800A98C0, no cage 0x10000, no guest
//   referee 0x80000, no arena test or camera_target_b).
// - Step 1: camera word 0x8016C012 == -1: it and the live flag 0x801520FC are cleared. Otherwise:
//   - live = 1; a request for preset 33 shows a caption for its slot (hud_slot_name_text);
//   - each loaded slot's joint-0 point is copied, x negated, into 0x8015D7B0 (20 bytes a slot);
//   - the slots in play are the loaded ones in wrestlers_status_bits (all four, unfiltered, in matches of type
//     0x200);
//   - for each listed slot whose opponent is also in the mask: its animation event asks for preset event + 19
//     (events 1-7 and 12+) when no request is pending, and its low-health flag (wrestler_health_low) goes to
//     A_SLOT_LOW_HEALTH (0x8009D5C8) + slot.
// - Step 2, unless held, with the camera live: with 3 or more listed slots and a request preset under 32,
//   camera_target (clears the request); otherwise a close-up camera_preset for a request preset >= 20 with a slot
//   (0x40 added on its first frame), else camera_frame_pair.
// - Always: the camera roll 0x8015D90C (degrees) eases a tenth of the way to its goal 0x8015D908 (0 unless
//   camera_preset set it), snapping to 0 when the roll itself is under 0.1.
void camera_update(s32 hold) {
    u16 list[4];  // the stack list (sp+16) handed to camera_frame_pair / camera_preset
    u16 n = 4;
    // close-up request (slot + 1) << 8 | preset (0x3F), 0x40 cut; -1 holds the camera
    u16 request = mem_u16(A_CAM_REQUEST);
    if ((s16)request == -1) {
        mem_w16(A_CAM_REQUEST, 0);
        mem_w16(0x801520FC, 0);  // No Mercy's A_CAM_LIVE
    } else {
        mem_w16(0x801520FC, 1);
        if ((request & cam_request::Preset) == 33) {
            // The request's slot ((s16)request >> 8, minus 1; -1 when the word has no slot, read literally) and the
            // slot's name bank (attire; s16 at 0x800A44D0 + 2 x slot, set by match_setup): hud_slot_name_text makes the
            // wrestler's name caption from them.
            s32 slot = ((s16)request >> 8) - 1;
            hud_slot_name_text((s16)slot, mem_s16(A_MODEL_BANK + 2 * slot));
        }
        for (u32 i = 0; i < 4; i++) {
            list[i] = (u16)i;
            if (mem_s16(A_SLOT_ROSTER + 2 * i) >= 0) {  // the slot's model is loaded (No Mercy's A_SLOT_MODEL)
                // joint_mirror inlined: the slot's joint-0 world point in its model block (2480 bytes a slot), x negated.
                u32 src = 0x8009D6F0 + 2480 * i;
                u32 dst = A_SLOT_POINTS + 20 * i;
                mem_wf32(dst, -mem_f32(src));
                mem_wf32(dst + 4, mem_f32(src + 4));
                mem_wf32(dst + 8, mem_f32(src + 8));
            }
        }
        u16 status = wrestlers_status_bits();
        if (!(g_match_type & match_type::Tag)) {
            n = 0;
            for (u32 i = 0; i < 4; i++) {
                if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
                    continue;
                if (!((u32)status >> i & 1))
                    continue;
                list[n] = (u16)i;
                n++;
            }
        }
        u32 mask = status;
        for (u32 k = 0; k < n; k++) {
            u16 slot = list[k];
            if (!(mask >> (slot & 31) & 1))
                continue;
            if (!(mask >> ((u32)wrestler_opponent_slot(slot) & 31) & 1))
                continue;
            u32 event = anim_slot_event((s16)list[k]);
            if (mem_s16(A_CAM_REQUEST) == 0 && (event & 0xFFFF) != 0 && !((u16)(event - 8) < 4)) {
                u32 new_request = event + 19;
                mem_w16(A_CAM_REQUEST, (u16)new_request);
                mem_w16(A_CAM_REQUEST, (u16)(new_request | (u32)(list[k] + 1) << 8));
            }
            u8 health = (u8)wrestler_health_low(list[k]);
            mem_w8(A_SLOT_LOW_HEALTH + list[k], health);  // No Mercy's A_LOW_HEALTH
        }
    }
    if ((s16)hold == 0) {
        if (mem_s16(0x801520FC) != 0) {
            if (!(n < 3) && (mem_u16(A_CAM_REQUEST) & cam_request::Preset) < 32) {
                camera_target();
                mem_w16(A_CAM_REQUEST, 0);
                mem_w32(A_CAM_ROLL_GOAL, 0);  // roll goal
                mem_w16(0x8015D790, 0);  // close-up running (No Mercy's A_CAM_SHOT)
            } else {
                u16 pending = mem_u16(A_CAM_REQUEST);
                if ((pending & cam_request::Preset) >= 20 && (pending & 0x700)) {
                    if (mem_s16(0x8015D790) == 0)
                        mem_w16(A_CAM_REQUEST, (u16)(pending | cam_request::Cut));
                    camera_preset(mem_s16(A_CAM_REQUEST), list);
                    mem_w16(A_CAM_REQUEST, 0);
                    mem_w16(0x8015D790, 1);
                } else {
                    camera_frame_pair((s16)pending, list);
                    mem_w32(A_CAM_ROLL_GOAL, 0);
                    mem_w16(0x8015D790, 0);
                }
            }
        } else {
            mem_w32(A_CAM_ROLL_GOAL, 0);
        }
    }
    f32 goal = mem_f32(A_CAM_ROLL_GOAL);
    f32 roll = mem_f32(A_CAM_ROLL);
    if (goal == roll)
        return;
    roll = (f32)((f64)roll + (f64)(goal - roll) * 0.1);  // 0x801548F0
    mem_wf32(A_CAM_ROLL, roll);
    if ((f64)absf_b(roll) < 0.1)
        mem_w32(A_CAM_ROLL, 0);
}

// N64 0x800F08E8: the framing target.
// No Mercy: camera_target (0x800E28C0).
// - No slots_in_use; the not-finished mask is the default (No Mercy: only in elimination / rules 0x100000) and is
//   skipped by match type 0x400; no "all four when empty"; the mean is not guarded.
// - No arena cases at all (no arena-20 spread, no 30 threshold, no per-arena eye y or x clamps, no arena-20 lift,
//   look-at always x 10).
// - The 280 / 400 z shift is new; camera_smooth and camera_set are inlined.
// - Step 1: the mask: wrestlers_status_bits, reduced to the slots not finished ((bits ^ 0x3C0) >> 6) unless the match
//   type has 0x400.
// - Step 2: over the loaded slots in the mask: the box of the points' x and z (0x8015D7B0) and the mean height (not
//   guarded: no slot gives 0 / 0). The centre is half the box (z negated); the spread the larger of 1.4 x the x
//   extent and the z extent, x 0.01. A spread of 9 or more with centre z >= -280 gives the wide shot: centre 0, 0,
//   height 150, spread 14.
// - Step 3: the extent 0x8015D910 moves a tenth toward the spread. Eye y = extent x 40 + 300, eye z = centre z + 400
//   + extent x 100. When a slot in the mask has the float at 0x8009D630 + 2480 x slot equal to 0 and its point z at
//   280 or more, and any of the four points has z at 400 or less: centre z = (centre z + 50) x 1.2, eye y + 200,
//   eye z - 200.
// - Step 4: new goals for eye x, y, z and look-at x, z when the eye's (x, z) moves 80 or the look-at's 40; look-at
//   y = mean height - extent x 10, its goal set on a change of 40.
// - Step 5: each of the six values moves a tenth toward its goal (snapping under 0.1), is copied to 0x8015D948, and
//   goes to the camera block as camera_set does.
void camera_target() {
    f32 min_x = 0.0f, max_x = 0.0f, min_z = 0.0f, max_z = 0.0f;  // f6, f12, f22, f24
    f32 height = 0.0f;                                          // f28: the sum, then the mean, of the points' y
    u32 count = 0;                                              // s1
    u16 mask = wrestlers_status_bits();                          // s0
    if (!(g_match_type & match_type::Elimination))
        mask = (u16)(((u32)(mask ^ 0x3C0) & 0xFFFF) >> 6);  // the slots not finished
    bool first = true;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)  // model not loaded
            continue;
        if (!((u32)mask >> i & 1))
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
    f32 center_x = (f32)((f64)(max_x + min_x) * 0.5);  // 0x801548F8
    f32 center_z = (f32)((f64)(-(max_z + min_z)) * 0.5);
    height = height / (f32)(s32)(count & 0xFFFF);  // the original divides even with no slot counted
    f32 extent_x = (f32)((f64)absf_b(max_x - min_x) * 1.4);  // 0x80154900
    f32 spread = absf_b(max_z - min_z);
    if (spread < extent_x)
        spread = extent_x;
    spread = (f32)((f64)spread * 0.01);  // 0x80154908
    if (9.0 <= (f64)spread && -280.0 <= (f64)center_z) {  // 0x80154910, 0x80154918
        height = 150.0f;
        center_x = 0.0f;
        spread = 14.0f;
        center_z = 0.0f;
    }
    f32 extent = mem_f32(A_CAM_PULL);
    extent = (f32)((f64)extent - (f64)(extent - spread) * 0.1);  // 0x80154920
    f32 eye_y = extent * 40.0f + 300.0f;
    f32 eye_z = (center_z + 400.0f) + extent * 100.0f;
    mem_wf32(A_CAM_PULL, extent);
    // A slot in the mask with the float at +0xC0 before its joint-0 point in the model block (0x8009D630 + 2480 x slot)
    // equal to 0, standing at z 280 or more (0x80154928-40, all 280.0).
    bool far_side = false;
    for (u32 i = 0; i < 4 && !far_side; i++) {
        if ((mask >> i & 1) && mem_f32(A_MODEL_TRANS_Y + 2480 * i) == 0.0f &&
            280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20 * i + 8))
            far_side = true;
    }
    if (far_side) {
        // ? all four points are tested here, loaded or not and in the mask or not, as the asm does.
        bool any_near = false;
        for (u32 i = 0; i < 4 && !any_near; i++) {
            if ((f64)mem_f32(A_SLOT_POINTS + 20 * i + 8) <= 400.0)  // 0x80154948
                any_near = true;
        }
        if (any_near) {
            center_z = center_z + 50.0f;
            center_z = (f32)((f64)center_z * 1.2);  // 0x80154950
            eye_y = eye_y + 200.0f;
            eye_z = eye_z - 200.0f;
        }
    }
    // The camera now (0x8015D914, f32[6]: eye x, y, z, look-at x, y, z) and its goals (0x8015D92C).
    f32 dx = mem_f32(A_CAM_CUR) - center_x;
    f32 dz = mem_f32(A_CAM_CUR + 8) - eye_z;
    if (80.0f <= sqrtf_n64(dx * dx + dz * dz)) {
        mem_wf32(A_CAM_GOAL, center_x);
        mem_wf32(A_CAM_GOAL + 4, eye_y);
        mem_wf32(A_CAM_GOAL + 8, eye_z);
        mem_wf32(A_CAM_GOAL + 12, center_x);
        mem_wf32(A_CAM_GOAL + 20, center_z);
    }
    dx = mem_f32(A_CAM_CUR + 12) - center_x;
    dz = mem_f32(A_CAM_CUR + 20) - center_z;
    if (40.0f <= sqrtf_n64(dx * dx + dz * dz)) {
        mem_wf32(A_CAM_GOAL, center_x);
        mem_wf32(A_CAM_GOAL + 4, eye_y);
        mem_wf32(A_CAM_GOAL + 8, eye_z);
        mem_wf32(A_CAM_GOAL + 12, center_x);
        mem_wf32(A_CAM_GOAL + 20, center_z);
    }
    height = height - mem_f32(A_CAM_PULL) * 10.0f;
    if (40.0f <= absf_b(mem_f32(A_CAM_CUR + 16) - height))
        mem_wf32(A_CAM_GOAL + 16, height);
    // camera_smooth inlined, once per value (its 0.1 constants at 0x80154958-80, all 0.1).
    for (u32 i = 0; i < 6; i++) {
        u32 cur = A_CAM_CUR + 4 * i;
        u32 goal = A_CAM_GOAL + 4 * i;
        f32 step = (f32)((f64)(mem_f32(cur) - mem_f32(goal)) * 0.1);
        if (0.1 <= (f64)absf_b(step))
            mem_wf32(cur, mem_f32(cur) - step);
        else
            mem_wf32(cur, mem_f32(goal));
    }
    for (u32 i = 0; i < 6; i++)
        mem_wf32(A_CAM_OUT + 4 * i, mem_f32(A_CAM_CUR + 4 * i));
    camera_set(A_CAM_OUT);  // inlined in the original: the same six stores into 0x8015D8E4, both z negated
}

// N64 0x800F38D4: one step of a fade in to colour (r, g, b): while the alpha 0x8015D802 is under 255 it rises by 8
// (capped at 255), the quad is rebuilt (fade_quad_build on 0x8015D808) and shown (bit 0x80 cleared in the word
// 0x8015D81C points at); returns 1. Returns 0 once the alpha has reached 255.
// No Mercy: fade_in_step (0x800E5750). The step is the constant 8: there is no step argument (a3 is not read).
s32 fade_in_step(s32 r, s32 g, s32 b) {
    s16 alpha = mem_s16(A_FADE_ALPHA);
    if (!(alpha < 255))
        return 0;
    s32 raised = alpha + 8;
    mem_w16(A_FADE_ALPHA, (u16)raised);
    if (!((s16)raised < 256))
        mem_w16(A_FADE_ALPHA, 255);
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, mem_u8(0x8015D803));
    u32 display = mem_u32(A_FADE_NODE_DISP);  // the fade node's +20 pointer (No Mercy's A_FADE_DRAW)
    mem_w32(display, mem_u32(display) & ~0x80u);
    return 1;
}

// N64 0x800F3978: one step of a fade out: while the alpha is 17 or more it falls by 8 and the quad is rebuilt; returns
// 1. Otherwise the quad is hidden (bit 0x80 set) and it returns 0; the alpha is left as it is.
// No Mercy: fade_out_step (0x800E57F8). The step is the constant 8 (no step argument); the quad hides at alpha 16 or
// less (No Mercy: alpha <= step); the hide path does not zero the alpha (No Mercy sets it to 0).
s32 fade_out_step(s32 r, s32 g, s32 b) {
    s16 alpha = mem_s16(A_FADE_ALPHA);
    if (alpha < 17) {
        u32 display = mem_u32(A_FADE_NODE_DISP);
        mem_w32(display, mem_u32(display) | 0x80);
        return 0;
    }
    s32 lowered = alpha - 8;
    mem_w16(A_FADE_ALPHA, (u16)lowered);
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, lowered & 0xFF);
    return 1;
}

// N64 0x800FB68C: the camera's class of a slot by its state: 2 in a pin from a move (0x4D), 16 in a running shoulder
// block (0x07) with misc_flags 0x10, 1 in a grapple move (0x58) with grapple_flags 0x04, 4 countering a strike (0x6D),
// else 0. No Mercy: camera_state_class (0x800ED844). No difference found.
s32 camera_state_class(s32 slot) {
    // The original does not check the slot.
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("camera_state_class: slot past the four wrestlers");
    const Wrestler *w = &g_wrestlers[slot];
    s32 current = w->state;
    s32 camera_class = 0;
    // 0x4D: pin from a move, attacker (No Mercy 0x4A PinFromMoveAttacker)
    if (current == state::PinFromMoveAttacker) {
        camera_class = 2;
    } else if (current < 78) {
        // 0x07: running shoulder block
        if (current == state::RunningShoulderBlock && (w->misc_flags & misc_flags::RunStrikeCamera))
            camera_class = 16;
    } else if (current == state::MoveAttacker) {  // 0x58: grapple move, attacker (No Mercy 0x55 MoveAttacker)
        if (w->grapple_flags & grapple_flags::Strong)
            camera_class = 1;
    } else if (current == state::StrikeCounterAttacker) {
        // 0x6D: countering a strike (No Mercy 0x64 StrikeCounterAttacker)
        camera_class = 4;
    }
    return camera_class;
}

}  // namespace vpw2
