// wm_camera.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_camera.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800EB140: places a node on the floor: the height place[1] is 90 when point_in_ring_area(place x, place z) is
// nonzero, else 0; then the node's local matrix (node + 0x1C) becomes a turn of place[3] degrees about y, translated to
// place[0..2]. `place` is x, y, z, yaw (f32). The matrix is in RDRAM, so it is copied out and back.
// No Mercy: node_floor_place (0x800E21B8). No difference found.
void node_floor_place(u32 node, u32 place) {
    if ((s16)point_in_ring_area(mem_f32(place), mem_f32(place + 8)) != 0)
        mem_wf32(place + 4, 90.0f);
    else
        mem_w32(place + 4, 0);
    f32 mtx[16];
    for (u32 i = 0; i < 16; i++)
        mtx[i] = mem_f32(node + 28 + 4 * i);
    mtx_rotate_y(mtx, mem_f32(place + 12));
    mtx_set_translation(mtx, mem_f32(place), mem_f32(place + 4), mem_f32(place + 8));
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 28 + 4 * i, mtx[i]);
}

// N64 0x800EB1B8: copies six floats (eye x, y, z, look-at x, y, z) into the camera block 0x80158854, both z negated.
// No Mercy: camera_set (0x800E2284). No difference found.
void camera_set(u32 src) {
    mem_wf32(A_CAM_VIEW_BLOCK, mem_f32(src));
    mem_wf32(A_CAM_VIEW_BLOCK + 4, mem_f32(src + 4));
    mem_wf32(A_CAM_VIEW_BLOCK + 8, -mem_f32(src + 8));
    mem_wf32(A_CAM_VIEW_TARGET, mem_f32(src + 12));
    mem_wf32(A_CAM_VIEW_TARGET + 4, mem_f32(src + 16));
    mem_wf32(A_CAM_VIEW_TARGET + 8, -mem_f32(src + 20));
}

// N64 0x800EB284: the match camera each frame. `hold` (low 16 bits) nonzero: only the bookkeeping and the roll easing.
// No Mercy: camera_update (0x800E2344). What differs:
// - Request preset 33 calls banner_text_set (a banner) for the slot in its high byte.
// - The slot points are read straight from the model blocks (no camera_slot_point_get).
// - The in-play list is all four in match type 0x200, else the loaded slots in wrestlers_status_bits (no
//   slots_in_use / pad check).
// - The choice has no camera-mode / HUD / cage / guest-referee tests and always calls camera_target (no
//   camera_target_b).
// - A hold still eases the roll.
// The steps:
// - Step 1, request word == -1: it and the live flag 0x8014CCC0 are cleared.
// - Step 1, otherwise: live = 1; preset 33 shows a banner; each loaded slot's point (x negated, y, z) is copied from
//   its model block +0xD0 into 0x80158720 (20 bytes a slot); the list of slots in play is built. For each listed slot
//   whose opponent is also in the mask: its animation event asks for preset event + 19 (events 1-7 and 12+) when no
//   request is pending, with slot + 1 in the high byte; its low-health flag goes to 0x80097490 + slot.
// - Step 2, unless held, with the camera live: with 3 or more listed and a request preset under 32, camera_target
//   (clears the request); else a close-up camera_preset for a preset >= 20 with a slot (0x40 added on its first
//   frame), else camera_frame_pair.
// - Step 3: the roll 0x8015887C eases a tenth of the way to its goal 0x80158878, snapping to 0 under 0.1.
void camera_update(s32 hold) {
    u16 list[4];  // the stack list (sp+16) handed to camera_frame_pair / camera_preset
    u32 n = 0;    // s2: the count of listed slots. ? The original leaves s2 unset when the request was -1; it is not
                  // read on that path (the live flag is 0 then).
    u32 status_bits = 0;
    u16 request = mem_u16(A_CAM_REQUEST);
    if ((s16)request == -1) {
        mem_w16(A_CAM_REQUEST, 0);
        mem_w16(0x8014CCC0, 0);  // the camera-live flag (No Mercy A_CAM_LIVE)
    } else {
        mem_w16(0x8014CCC0, 1);
        if ((request & cam_request::Preset) == 33) {
            // ? Preset 33: a banner for slot (high byte - 1), with that slot's s16 from the table at 0x8009EE10
            // (the callee does not read its second argument). The slot is not checked (-1 when the high byte is 0).
            s32 index = ((s32)(s16)request >> 8) - 1;
            banner_text_set(index, mem_s16(A_MODEL_BANK + (u32)(2 * index)));
        }
        for (u32 i = 0; i < 4; i++) {
            list[i] = (u16)i;
            if (mem_s16(A_SLOT_ROSTER + 2 * i) >= 0) {
                // The slot's point (No Mercy A_SLOT_POINTS) from its model block (+0xD0, 2480 bytes a slot).
                mem_wf32(A_SLOT_POINTS + 20 * i, -mem_f32(A_MODELS + 0xD0 + 2480 * i));
                mem_wf32(A_SLOT_POINTS + 20 * i + 4, mem_f32(A_MODELS + 0xD4 + 2480 * i));
                mem_wf32(A_SLOT_POINTS + 20 * i + 8, mem_f32(A_MODELS + 0xD8 + 2480 * i));
            }
        }
        status_bits = wrestlers_status_bits();
        if (g_match_type & match_type::Tag) {
            n = 4;
        } else {
            n = 0;
            u32 in_play = status_bits & 0xFFFF;
            for (u32 i = 0; i < 4; i++) {
                if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
                    continue;
                if (!(in_play >> i & 1))
                    continue;
                list[n & 0xFFFF] = (u16)i;
                n++;
            }
        }
        u32 mask = status_bits & 0xFFFF;
        for (u32 k = 0; k < (n & 0xFFFF); k++) {
            u16 slot = list[k];
            if (!(mask >> (slot & 31) & 1))
                continue;
            if (!(mask >> ((u32)wrestler_opponent_slot((s16)slot) & 31) & 1))
                continue;
            u32 event = anim_slot_event((s16)list[k]);
            if (mem_s16(A_CAM_REQUEST) == 0 && (event & 0xFFFF) != 0 && (u16)(event - 8) >= 4) {
                u32 preset = event + 19;
                mem_w16(A_CAM_REQUEST, (u16)preset);
                mem_w16(A_CAM_REQUEST, (u16)(preset | (u32)(list[k] + 1) << 8));
            }
            u8 low_health = (u8)wrestler_health_low((s16)list[k]);
            mem_w8(A_SLOT_LOW_HEALTH + list[k], low_health);  // the slot's low-health flag (No Mercy A_SLOT_LOW_HEALTH)
        }
    }
    if ((s16)hold == 0) {
        if (mem_s16(0x8014CCC0) != 0) {
            if ((n & 0xFFFF) >= 3 && (mem_u16(A_CAM_REQUEST) & cam_request::Preset) < 32) {
                camera_target();
                mem_w16(A_CAM_REQUEST, 0);
                mem_w32(A_CAM_ROLL_GOAL, 0);
                mem_w16(0x80158700, 0);  // the close-up shot flag (No Mercy A_CAM_SHOT)
            } else {
                u16 current_request = mem_u16(A_CAM_REQUEST);
                if ((current_request & cam_request::Preset) >= 20 && (current_request & 0x700) != 0) {
                    if (mem_s16(0x80158700) == 0)  // the first frame of the shot
                        mem_w16(A_CAM_REQUEST, (u16)(current_request | cam_request::Cut));
                    camera_preset(mem_s16(A_CAM_REQUEST), list);
                    mem_w16(A_CAM_REQUEST, 0);
                    mem_w16(0x80158700, 1);
                } else {
                    camera_frame_pair((s16)current_request, list);
                    mem_w32(A_CAM_ROLL_GOAL, 0);
                    mem_w16(0x80158700, 0);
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
    roll = (f32)((f64)roll + (f64)(goal - roll) * 0.1);  // 0x8014F3C0
    mem_wf32(A_CAM_ROLL, roll);
    if ((f64)absf_b(roll) < 0.1)
        mem_w32(A_CAM_ROLL, 0);
}

// N64 0x800EB640: the framing target for the wide match camera.
// No Mercy: camera_target (0x800E28C0). What differs:
// - The mask is the not-finished slots ((status ^ 0x3C0) >> 6) unless match type 0x400 (then the status bits
//   themselves), with no slots_in_use and no "all four when none".
// - The mean height divides by the count unchecked.
// - No arena cases at all (no arena 20 / backstage values, no switch, no clamps).
// - A new step shifts the shot when a slot in the mask is at z >= 280 with its model +0x10 float 0 and any
//   slot is at z <= 400.
// - camera_smooth and camera_set are inlined.
// The steps:
// - Step 1, over the loaded slots in the mask: the box of the points' x and z (0x80158720) and the summed height.
// - Step 2: centre = half the box (z negated); height = sum / count; spread = the larger of 1.4 x the x extent and the
//   z extent, x 0.01. A spread of 9 or more with centre z >= -280 gives the wide shot: centre 0, 0, height 150,
//   spread 14.
// - Step 3: the pull 0x80158880 moves a tenth toward the spread; eye y = pull x 40 + 300, eye z = centre z + 400 +
//   pull x 100.
// - Step 4: the far-side shift (centre z + 50, x 1.2; eye y + 200; eye z - 200).
// - Step 5: new goals for eye x, y, z and look-at x, z when the eye's (x, z) moves 80 or the look-at's 40; look-at
//   y = height - pull x 10, its goal set on a change of 40.
// - Step 6: each of the six values eases a tenth toward its goal (snapping under 0.1), copied to 0x801588B8 and into
//   the view block (camera_set's work, inlined).
void camera_target() {
    u32 count = 0;                       // s1
    u32 mask = wrestlers_status_bits();  // s0
    if (!(g_match_type & match_type::Elimination))
        mask = ((mask ^ 0x3C0) & 0xFFFF) >> 6;
    f32 min_x = 0.0f, max_x = 0.0f, min_z = 0.0f, max_z = 0.0f;  // f6, f12, f22, f24
    f32 height = 0.0f;                                          // f28: the sum, then the mean, of the points' y
    bool first = true;
    u32 in_mask = mask & 0xFFFF;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            continue;
        if (!(in_mask >> i & 1))
            continue;
        f32 x = mem_f32(A_SLOT_POINTS + 20 * i);  // the slot points (No Mercy A_SLOT_POINTS)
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
    f32 center_x = (f32)((f64)(max_x + min_x) * 0.5);  // f30; 0x8014F3C8
    f32 center_z = (f32)((f64)(-(max_z + min_z)) * 0.5);  // f26
    // ? The count is not checked: with no slot in the mask this divides by 0.
    height = height / (f32)(s32)(count & 0xFFFF);
    f32 extent_x = (f32)((f64)absf_b(max_x - min_x) * 1.4);  // 0x8014F3D0
    f32 extent_z = absf_b(max_z - min_z);
    f32 spread = extent_z;
    if (extent_z < extent_x)
        spread = extent_x;
    spread = (f32)((f64)spread * 0.01);  // 0x8014F3D8
    if (9.0 <= (f64)spread && -280.0 <= (f64)center_z) {  // 0x8014F3E0, 0x8014F3E8
        height = 150.0f;
        center_x = 0.0f;
        spread = 14.0f;
        center_z = 0.0f;
    }
    f32 pull = mem_f32(A_CAM_PULL);
    pull = (f32)((f64)pull - (f64)(pull - spread) * 0.1);  // 0x8014F3F0
    f32 eye_y = pull * 40.0f + 300.0f;                     // f24
    f32 eye_z = (center_z + 400.0f) + pull * 100.0f;       // f22
    mem_wf32(A_CAM_PULL, pull);
    // ? A slot in the mask whose model block +0x10 float is 0 and whose point z is 280 or more (0x8014F3F8..F410,
    // each 280.0); the model blocks are A_MODELS + 2480 x slot.
    bool far_side = false;
    if ((mask & 1) && mem_f32(A_MODELS + 0x10) == 0.0f && 280.0 <= (f64)mem_f32(A_SLOT_POINTS + 8))
        far_side = true;
    else if ((mask & 2) && mem_f32(A_MODELS + 2480 + 0x10) == 0.0f && 280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20 + 8))
        far_side = true;
    else if ((mask & 4) && mem_f32(A_MODELS + 2 * 2480 + 0x10) == 0.0f &&
             280.0 <= (f64)mem_f32(A_SLOT_POINTS + 40 + 8))
        far_side = true;
    else if ((mask & 8) && mem_f32(A_MODELS + 3 * 2480 + 0x10) == 0.0f &&
             280.0 <= (f64)mem_f32(A_SLOT_POINTS + 60 + 8))
        far_side = true;
    if (far_side) {
        // Any of the four slot points (loaded or not, in the mask or not) at z <= 400 (0x8014F418).
        if ((f64)mem_f32(A_SLOT_POINTS + 8) <= 400.0 || (f64)mem_f32(A_SLOT_POINTS + 20 + 8) <= 400.0 ||
            (f64)mem_f32(A_SLOT_POINTS + 40 + 8) <= 400.0 || (f64)mem_f32(A_SLOT_POINTS + 60 + 8) <= 400.0) {
            center_z = center_z + 50.0f;
            eye_y = eye_y + 200.0f;
            eye_z = eye_z - 200.0f;
            center_z = (f32)((f64)center_z * 1.2);  // 0x8014F420
        }
    }
    f32 dx = mem_f32(A_CAM_CUR) - center_x;
    f32 dz = mem_f32(A_CAM_CUR + 8) - eye_z;
    f32 dx_squared = dx * dx;
    f32 dz_squared = dz * dz;
    if (80.0f <= sqrtf_n64(dx_squared + dz_squared)) {
        mem_wf32(A_CAM_GOAL, center_x);
        mem_wf32(A_CAM_GOAL + 4, eye_y);
        mem_wf32(A_CAM_GOAL + 8, eye_z);
        mem_wf32(A_CAM_GOAL + 12, center_x);
        mem_wf32(A_CAM_GOAL + 20, center_z);
    }
    dx = mem_f32(A_CAM_CUR + 12) - center_x;
    dz = mem_f32(A_CAM_CUR + 20) - center_z;
    dx_squared = dx * dx;
    dz_squared = dz * dz;
    if (40.0f <= sqrtf_n64(dx_squared + dz_squared)) {
        mem_wf32(A_CAM_GOAL, center_x);
        mem_wf32(A_CAM_GOAL + 4, eye_y);
        mem_wf32(A_CAM_GOAL + 8, eye_z);
        mem_wf32(A_CAM_GOAL + 12, center_x);
        mem_wf32(A_CAM_GOAL + 20, center_z);
    }
    height = height - mem_f32(A_CAM_PULL) * 10.0f;
    if (40.0f <= absf_b(mem_f32(A_CAM_CUR + 16) - height))
        mem_wf32(A_CAM_GOAL + 16, height);
    // No Mercy's camera_smooth, inlined (unrolled six times in the asm; the 0.1s are 0x8014F428 .. 0x8014F450).
    for (u32 i = 0; i < 6; i++) {
        f32 step = (f32)((f64)(mem_f32(A_CAM_CUR + 4 * i) - mem_f32(A_CAM_GOAL + 4 * i)) * 0.1);
        if (0.1 <= (f64)absf_b(step))
            mem_wf32(A_CAM_CUR + 4 * i, mem_f32(A_CAM_CUR + 4 * i) - step);
        else
            mem_wf32(A_CAM_CUR + 4 * i, mem_f32(A_CAM_GOAL + 4 * i));
    }
    // The values copied to 0x801588B8 (No Mercy A_CAM_OUT) and camera_set(0x801588B8), inlined.
    for (u32 i = 0; i < 6; i++)
        mem_wf32(A_CAM_OUT + 4 * i, mem_f32(A_CAM_CUR + 4 * i));
    mem_wf32(A_CAM_VIEW_BLOCK + 4, mem_f32(A_CAM_OUT + 4));
    mem_wf32(A_CAM_VIEW_TARGET, mem_f32(A_CAM_OUT + 12));
    mem_wf32(A_CAM_VIEW_TARGET + 4, mem_f32(A_CAM_OUT + 16));
    mem_wf32(A_CAM_VIEW_BLOCK + 8, -mem_f32(A_CAM_OUT + 8));
    mem_wf32(A_CAM_VIEW_BLOCK, mem_f32(A_CAM_OUT));
    mem_wf32(A_CAM_VIEW_TARGET + 8, -mem_f32(A_CAM_OUT + 20));
}

// N64 0x800EE4AC: one step of a fade in to colour (r, g, b).
// - While the alpha 0x80158772 is under 255: it rises by 8 (capped at 255), the quad is rebuilt
//   (fade_quad_build on 0x80158778) and shown (bit 0x80 cleared in the word the node's +20 points at);
//   returns 1.
// - Returns 0 once the alpha has reached 255.
// No Mercy: fade_in_step (0x800E5750). The step is a fixed 8; there is no step argument.
s32 fade_in_step(s32 r, s32 g, s32 b) {
    s16 alpha = mem_s16(A_FADE_ALPHA);
    if (!(alpha < 255))
        return 0;
    s32 new_alpha = alpha + 8;
    mem_w16(A_FADE_ALPHA, (u16)new_alpha);
    if (!((s16)new_alpha < 256))
        mem_w16(A_FADE_ALPHA, 255);
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, mem_u8(A_FADE_ALPHA + 1));
    u32 display_word_addr = mem_u32(A_FADE_NODE_DISP);
    mem_w32(display_word_addr, mem_u32(display_word_addr) & ~0x80u);
    return 1;
}

// N64 0x800EE550: one step of a fade out: while the alpha is 17 or more it falls by 8 and the quad is rebuilt;
// returns 1. Otherwise the quad is hidden (bit 0x80 set) and it returns 0, the alpha left as it is.
// No Mercy: fade_out_step (0x800E57F8). The step is a fixed 8 (no step argument), the test is alpha < 17 rather
// than alpha <= step, and the alpha is not zeroed when the quad is hidden.
s32 fade_out_step(s32 r, s32 g, s32 b) {
    s16 alpha = mem_s16(A_FADE_ALPHA);
    if (alpha < 17) {
        u32 display_word_addr = mem_u32(A_FADE_NODE_DISP);
        mem_w32(display_word_addr, mem_u32(display_word_addr) | 0x80);
        return 0;
    }
    s32 new_alpha = alpha - 8;
    mem_w16(A_FADE_ALPHA, (u16)new_alpha);
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, new_alpha & 0xFF);
    return 1;
}

// N64 0x800F799C: the camera's class of a slot by its state: 2 in a pin (0x4D), 16 in a running shoulder block (0x07)
// with misc_flags 0x10, 1 in a grapple move (0x58) with grapple_flags 0x04, 4 countering a strike (0x6F), else 0.
// No Mercy: camera_state_class (0x800ED844). No difference found beyond the state numbers.
s32 camera_state_class(s32 slot) {
    s16 index = (s16)slot;
    if ((u32)index >= 4)
        WM_UNDECOMPILED("camera_state_class: slot out of range");  // the original does not check the slot
    const Wrestler *w = &g_wrestlers[index];
    s32 cur_state = w->state;
    s32 framing_class = 0;
    if (cur_state == state::PinFromMoveAttacker) {  // 0x4D pin_attacker
        framing_class = 2;
    } else if (cur_state < state::PinFromMoveDefender) {
        if (cur_state == state::RunningShoulderBlock && (w->misc_flags & misc_flags::RunStrikeCamera))  // 0x07 running_shoulder_block
            framing_class = 16;
    } else if (cur_state == state::MoveAttacker) {  // 0x58 move_attacker
        if (w->grapple_flags & grapple_flags::Strong)
            framing_class = 1;
    } else if (cur_state == state::StrikeCounterAttacker) {  // 0x6F counter_strike
        framing_class = 4;
    }
    return framing_class;
}

}  // namespace wm2000
