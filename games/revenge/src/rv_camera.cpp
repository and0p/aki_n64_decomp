// rv_camera.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_camera.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x8009A69C: places a node on the floor: the height place[1] is 90 when point_in_ring_area(place x, place z) is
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

// N64 0x8009A75C: the match camera each frame. `hold` (low 16 bits) nonzero: only the bookkeeping and the roll easing.
// No Mercy: camera_update (0x800E2344). Differences:
// - No -1 hold word and no "camera live" flag.
// - A request for preset 33 shows a name banner first.
// - The slot points are copied inline.
// - One mask (wrestlers_status_bits) instead of wrestlers_status_bits / slots_in_use.
// - No cage, guest-referee, camera-mode or arena tests.
// - The framing target is always camera_target and does not clear the request.
// - A hold still eases the roll.
// Each frame:
// - Request preset 33 (low 6 bits) with slot byte s: banner_text_set(s - 1, the s16 at 0x8007DFA8 + 2 x (s - 1)).
// - The list is filled 0..3, and each loaded slot's joint-0 point is copied to 0x800F9AA8 + 20 x slot (x negated).
// - In matches of type 0x02000000 the list stays 0..3 (4 entries); otherwise it is the loaded slots in the mask.
// - For each listed slot whose opponent is also in the mask: its animation's camera code asks for close-up preset code
//   + 19 (codes 1-7 and 12+; 8-11 do not) when no request is pending, and wrestler_health_low goes to 0x800706A0 +
//   slot.
// - Unless held: 3 or more listed and a request preset under 32 -> camera_target; else a request preset >= 20 with a
//   slot -> camera_preset (0x40 added on its first frame); else camera_frame_pair.
// - Then the roll A_CAM_ROLL (degrees) eases a tenth of the way to its goal A_CAM_ROLL_GOAL, snapping to 0 under 0.1.
void camera_update(s32 hold) {
    u16 list[4];  // the stack list (sp+16) handed to camera_frame_pair / camera_preset
    u16 n;        // s2: entries in the list
    u16 request = mem_u16(A_CAM_REQUEST);
    if ((request & cam_request::Preset) == 33) {
        // The slot byte, sign-extended, minus one; not checked (0 gives banner slot -1).
        s32 banner_slot = (s32)(s8)(request >> 8) - 1;
        // ? s16 table 0x8007DFA8, per slot
        banner_text_set((s16)banner_slot, mem_s16((u32)(A_SLOT_BANK + 2 * banner_slot)));
    }
    for (u32 i = 0; i < 4; i++) {
        list[i] = (u16)i;
        if (mem_s16(A_SLOT_ROSTER + 2 * i) >= 0) {
            // No Mercy's camera_slot_point_get, inline: the model block's joint-0 world point (+0xD0 of the 2852-byte
            // block at A_MODELS) to the slot point 0x800F9AA8 (No Mercy's A_SLOT_POINTS), x negated.
            u32 point = A_MODELS + 0xD0 + 2852 * i;
            mem_wf32(A_SLOT_POINTS + 20 * i, -mem_f32(point));
            mem_wf32(A_SLOT_POINTS + 20 * i + 4, mem_f32(point + 4));
            mem_wf32(A_SLOT_POINTS + 20 * i + 8, mem_f32(point + 8));
        }
    }
    u16 interest = wrestlers_status_bits();
    if (g_match_type & match_type::Tag) {
        n = 4;
    } else {
        n = 0;
        for (u32 i = 0; i < 4; i++) {
            if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
                continue;
            if (!((u32)interest >> i & 1))
                continue;
            list[n] = (u16)i;
            n++;
        }
    }
    u32 mask = interest;  // s3
    for (u32 k = 0; k < n; k++) {
        if (!(mask >> (list[k] & 31) & 1))
            continue;
        if (!(mask >> ((u32)wrestler_opponent_slot((s16)list[k]) & 31) & 1))
            continue;
        u32 camera_code = anim_slot_event((s16)list[k]);
        if (mem_s16(A_CAM_REQUEST) == 0 && (camera_code & 0xFFFF) != 0 && (u16)(camera_code - 8) >= 4) {
            u32 preset = camera_code + 19;
            mem_w16(A_CAM_REQUEST, (u16)preset);
            mem_w16(A_CAM_REQUEST, (u16)(preset | (u32)(list[k] + 1) << 8));
        }
        // 0x800706A0 + slot: No Mercy's A_SLOT_LOW_HEALTH (0x800A10CC), a byte per slot.
        u8 health_low = (u8)wrestler_health_low((s16)list[k]);
        mem_w8(A_SLOT_LOW_HEALTH + list[k], health_low);
    }
    if ((s16)hold == 0) {
        if (n >= 3 && (mem_u16(A_CAM_REQUEST) & cam_request::Preset) < 32) {
            camera_target();
            mem_w32(A_CAM_ROLL_GOAL, 0);
            mem_w16(0x800EB350, 0);  // No Mercy's A_CAM_CLOSE_UP: 1 while a close-up preset runs
        } else {
            u16 word = mem_u16(A_CAM_REQUEST);
            if ((word & cam_request::Preset) >= 20 && (word & 0x700) != 0) {
                if (mem_s16(0x800EB350) == 0)
                    mem_w16(A_CAM_REQUEST, (u16)(word | cam_request::Cut));  // a cut on the preset's first frame
                camera_preset(mem_s16(A_CAM_REQUEST), list);
                mem_w16(A_CAM_REQUEST, 0);
                mem_w16(0x800EB350, 1);
            } else {
                camera_frame_pair((s16)word, list);
                mem_w32(A_CAM_ROLL_GOAL, 0);
                mem_w16(0x800EB350, 0);
            }
        }
    }
    f32 goal = mem_f32(A_CAM_ROLL_GOAL);
    f32 roll = mem_f32(A_CAM_ROLL);
    if (goal == roll)
        return;
    roll = (f32)((f64)roll + (f64)(goal - roll) * 0.1);  // 0x800E4168
    mem_wf32(A_CAM_ROLL, roll);
    if ((f64)absf_b(roll) < 0.1)
        mem_w32(A_CAM_ROLL, 0);
}

// N64 0x8009AAC8: the framing target when three or more wrestlers are listed.
// No Mercy: camera_target (0x800E28C0). Differences:
// - One mask (wrestlers_status_bits, its bits 6-9 inverted and shifted down unless the match type has 0x04000000) with
//   no all-four fallback.
// - The mean height is divided even with no slot counted.
// - No arena cases (always the ring shot: eye y = extent x 40 + 300).
// - A new near-side rule (a slot on the floor at z >= 280 pulls the shot in when any point is within z 400).
// - The look-at's 40-unit test sets only the look-at y goal (the other five goals follow the eye's 80-unit test
//   alone).
// - The look-at height is always minus extent x 10.
// - camera_smooth and camera_set are inline.
// Steps:
// - Step 1: over the loaded slots in the mask, the box of the slot points' x and z and the sum of their y; the centre
//   is half the box (z negated), the spread the larger of 1.4 x the x extent and the z extent, x 0.01. A spread of 9 or
//   more with centre z >= -280 gives the wide shot: centre 0, 0, height 150, spread 14.
// - Step 2: the extent A_CAM_PULL moves a tenth toward the spread; eye y = extent x 40 + 300, eye z = centre z + 400 +
//   extent x 100.
// - Step 3: for the first slot in the mask whose model +0x10 is 0 and whose point z is 280 or more, if any of the four
//   points' z is 400 or less: centre z = (centre z + 50) x 1.2, eye y + 200, eye z - 200.
// - Step 4: when the eye's (x, z) is 80 or more from (centre x, eye z): new goals for eye x, y, z and look-at x, z.
//   Look-at y = mean height - extent x 10, its goal set on a change of 40.
// - Step 5: each of the six values eases a tenth toward its goal (snapping under 0.1), then they go to the camera
//   block 0x800EB37C (eye) / A_CAM_VIEW_TARGET (look-at), both z negated.
void camera_target() {
    u32 count = 0;                  // s1
    u32 mask = wrestlers_status_bits();   // s0
    if (!(g_match_type & match_type::Elimination))
        mask = ((mask ^ 0x3C0) & 0xFFFF) >> 6;
    f32 min_x = 0.0f, min_z = 0.0f, max_x = 0.0f, max_z = 0.0f;  // f6, f22, f12, f24
    f32 height = 0.0f;  // f28: the sum, then the mean, of the points' y
    bool first = true;
    u32 bits = mask & 0xFFFF;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            continue;
        if (!(bits >> i & 1))
            continue;
        // The slot points 0x800F9AA8 (No Mercy's A_SLOT_POINTS), 20 bytes a slot.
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
    f32 cx = (f32)((f64)(max_x + min_x) * 0.5);  // 0x800E4170
    f32 cz = (f32)((f64)(-(max_z + min_z)) * 0.5);
    // The original divides with no check: no slot counted gives 0 / 0 (NaN) here.
    height = height / (f32)(s32)(count & 0xFFFF);
    f32 x_extent = (f32)((f64)absf_b(max_x - min_x) * 1.4);  // 0x800E4178
    f32 spread = absf_b(max_z - min_z);
    if (spread < x_extent)
        spread = x_extent;
    spread = (f32)((f64)spread * 0.01);  // 0x800E4180
    if (9.0 <= (f64)spread && -280.0 <= (f64)cz) {  // 0x800E4188, 0x800E4190
        height = 150.0f;
        cx = 0.0f;
        spread = 14.0f;
        cz = cx;
    }
    f32 pull = mem_f32(A_CAM_PULL);
    f32 extent = (f32)((f64)pull - (f64)(pull - spread) * 0.1);  // 0x800E4198
    f32 eye_y = extent * 40.0f + 300.0f;
    f32 eye_z = (cz + 400.0f) + extent * 100.0f;
    mem_wf32(A_CAM_PULL, extent);
    // The near side: the original unrolls this over slots 0-3 (each with its own 280.0, 0x800E41A0-B8). Model +0x10
    // is No Mercy's ModelBlock.translation.y (the height the model is drawn at).
    bool near_side = false;
    for (u32 i = 0; i < 4; i++) {
        if (!(mask >> i & 1))
            continue;
        if (mem_f32(A_MODELS + 0x10 + 2852 * i) == 0.0f && 280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20 * i + 8)) {
            near_side = true;
            break;
        }
    }
    if (near_side) {
        // Every slot's point, loaded or not, against 400.0 (0x800E41C0).
        if ((f64)mem_f32(0x800F9AB0) <= 400.0 || (f64)mem_f32(0x800F9AC4) <= 400.0 ||
            (f64)mem_f32(0x800F9AD8) <= 400.0 || (f64)mem_f32(0x800F9AEC) <= 400.0) {
            cz = cz + 50.0f;
            eye_y = eye_y + 200.0f;
            eye_z = eye_z - 200.0f;
            cz = (f32)((f64)cz * 1.2);  // 0x800E41C8
        }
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
    height = height - mem_f32(A_CAM_PULL) * 10.0f;
    if (40.0f <= absf_b(mem_f32(A_CAM_CUR + 16) - height))
        mem_wf32(A_CAM_GOAL + 16, height);
    // No Mercy's camera_smooth, inline and unrolled over the six values (each with its own 0.1, 0x800E41D0-F8).
    for (u32 i = 0; i < 6; i++) {
        f32 step = (f32)((f64)(mem_f32(A_CAM_CUR + 4 * i) - mem_f32(A_CAM_GOAL + 4 * i)) * 0.1);
        if (0.1 <= (f64)absf_b(step))
            mem_wf32(A_CAM_CUR + 4 * i, mem_f32(A_CAM_CUR + 4 * i) - step);
        else
            mem_wf32(A_CAM_CUR + 4 * i, mem_f32(A_CAM_GOAL + 4 * i));
    }
    // No Mercy's camera_set, inline: the camera block 0x800EB37C (No Mercy's A_CAM_VIEW_BLOCK), both z negated.
    mem_wf32(A_CAM_VIEW_BLOCK, mem_f32(A_CAM_CUR));
    mem_wf32(0x800EB380, mem_f32(A_CAM_CUR + 4));
    mem_wf32(0x800EB384, -mem_f32(A_CAM_CUR + 8));
    mem_wf32(A_CAM_VIEW_TARGET, mem_f32(A_CAM_CUR + 12));
    mem_wf32(A_CAM_VIEW_TARGET + 4, mem_f32(A_CAM_CUR + 16));
    mem_wf32(A_CAM_VIEW_TARGET + 8, -mem_f32(A_CAM_CUR + 20));
}

// N64 0x8009D7A0: one step of a fade in to colour (r, g, b): while the alpha A_FADE_ALPHA is under 255 it rises by 8
// (capped at 255), the quad is rebuilt (fade_quad_build on A_FADE_NODE) and shown (bit 0x80 cleared in the word the
// node's +20 points at); returns 1. Returns 0 once the alpha has reached 255.
// No Mercy: fade_in_step (0x800E5750). The step is a fixed 8, not an argument.
s32 fade_in_step(s32 r, s32 g, s32 b) {
    s16 alpha = mem_s16(A_FADE_ALPHA);
    if (!(alpha < 255))
        return 0;
    s32 new_alpha = alpha + 8;
    mem_w16(A_FADE_ALPHA, (u16)new_alpha);
    if (!((s16)new_alpha < 256))
        mem_w16(A_FADE_ALPHA, 255);
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, mem_u8(A_FADE_ALPHA + 1));
    u32 display_record = mem_u32(A_FADE_NODE_DISP);
    mem_w32(display_record, mem_u32(display_record) & ~0x80u);
    return 1;
}

// N64 0x8009D844: one step of a fade out: while the alpha is 17 or more it falls by 8 and the quad is rebuilt;
// returns 1. Otherwise the quad is hidden (bit 0x80 set) and it returns 0.
// No Mercy: fade_out_step (0x800E57F8). The step is a fixed 8 (the test is alpha < 17, not alpha <= step), and the
// alpha is left as it is (No Mercy zeroes it) when the quad is hidden.
s32 fade_out_step(s32 r, s32 g, s32 b) {
    s16 alpha = mem_s16(A_FADE_ALPHA);
    if (alpha < 17) {
        u32 display_record = mem_u32(A_FADE_NODE_DISP);
        mem_w32(display_record, mem_u32(display_record) | 0x80);
        return 0;
    }
    s32 new_alpha = alpha - 8;
    mem_w16(A_FADE_ALPHA, (u16)new_alpha);
    fade_quad_build(A_FADE_NODE, r & 0xFF, g & 0xFF, b & 0xFF, new_alpha & 0xFF);
    return 1;
}

// N64 0x800A9028: the camera's class of a slot by its state: 2 pinning after a move (0x3E), 16 in a running attack
// (0x07) with flags_hi 0x100, 1 in an attack move (0x49) with grapple_flags 0x02, 4 countering a strike (0x58), else 0.
// No Mercy: camera_state_class (0x800ED844). Same shape; the slot is an s16; state numbers and flag bits are this
// game's.
s32 camera_state_class(s16 slot) {
    if ((u32)slot >= 4)
        RV_UNDECOMPILED("slot out of range (the original does not check)");
    const Wrestler *w = &g_wrestlers[slot];
    s32 cur_state = w->state;
    s32 framing_class = 0;
    if (cur_state == state::PinFromMoveAttacker) {  // 0x3E
        framing_class = 2;
    } else if (cur_state < state::PinFromMoveDefender) {  // < 0x3F
        // 0x07 running_attack; the original tests the 64-bit flag pair against 0x00000100'00000000.
        if (cur_state == state::RunningShoulderBlock && (w->flags_hi & flags_hi::RunStrikeCamera))
            framing_class = 16;
    } else if (cur_state == state::MoveAttacker) {  // 0x49
        if (w->grapple_flags & grapple_flags::Strong)
            framing_class = 1;
    } else if (cur_state == state::StrikeCounterAttacker) {  // 0x58
        framing_class = 4;
    }
    return framing_class;
}

// N64 0x8009A714: sets the camera block: eye 0x800EB37C (x, y, -z) and look-at A_CAM_VIEW_TARGET (x, y, -z), both
// z negated (No Mercy's camera_set; camera_target, camera_frame_pair and camera_preset write the block inline).
// No Mercy: camera_set (0x800E2284).
void camera_set(f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z) {
    mem_wf32(A_CAM_VIEW_BLOCK, eye_x);
    mem_wf32(0x800EB380, eye_y);
    mem_wf32(A_CAM_VIEW_TARGET, target_x);  // sw of the raw bits from a3
    mem_wf32(0x800EB384, -eye_z);
    mem_wf32(A_CAM_VIEW_TARGET + 4, target_y);
    mem_wf32(A_CAM_VIEW_TARGET + 8, -target_z);
}
}  // namespace revenge
