// vp_camera_preset.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_camera_preset.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// The bearing wrap into [0, 2 pi] that camera_preset inlines at each use (No Mercy calls angle_wrap_f). No N64
// address of its own: 2 pi off in double while above 2 pi, 2 pi on while below 0, rounding to f32 after each
// step (the copies of 2 pi at 0x80154AF0 / 0x80154AF8 / 0x80154B08 / ... are all 6.283185307179586).
static f32 camera_preset_wrap(f32 a) {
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

// N64 0x800F270C: the close-up camera. `word`: bits 0-5 the preset, 0x40 forces a new preset even when it is
// the one asked for last (the camera still eases), 0x80 snaps instead of easing, bits 8-15 the slot + 1 (signed
// byte); `slots` the two slots in play.
// - Step 1, the look-at point: the slot's joint-0 point (z negated) or the origin; presets below 32 (unless the
//   HUD is held, 0x8016C010) pulled toward the two wrestlers' midpoint by their xz distance (capped at 200,
//   x 0.005).
// - Step 2: the eye's current bearing round the look-at point (atan2f_n64, wrapped).
// - Step 3, a new preset: 26 / 30 become a random 20-25, 20 / 23 become 26 one time in five; 31 / 32 aim from
//   the current bearing (A_PRESET_CLOSE when the two are over 100 apart in height and the slot is in the ring
//   area, point_in_ring_area); others a side by A_SIDE_INDEX (quarter turns less the slot's yaw), stepping it,
//   and a random roll goal (A_CAM_ROLL_GOAL from A_ROLL_GOALS: -5, 0 or 5 degrees).
// - Step 4: distance / height by preset, then:
//   - 22 / 25 lift the eye 50 near the look-at height;
//   - 31 (close: 200 closer, height 100, look +50) and 32 orbit a degree a frame, look +20;
//   - 33 from the slot's facing (with a per-slot offset angle and look-at x unless arena_variant_kind() is 4),
//     look +20, height + model y;
//   - 34 the facing + 30 degrees, look +40; 35 the facing;
//   - 36 a fixed shot (0, 200, -1250, angle 0 when arena_variant_kind() is 4, else per-slot tables).
// - Step 5: with arena_variant_kind() == 4 the bearing is 0. Else it eases halfway to the target (or jumps with
//   0x80); presets below 32 lift the eye 250 (under 120) with a wrestler outside the ring area and take a fixed
//   floor angle with one grounded at z >= 280; presets 32 and up (not 33 / 36) take angle 0 for a grounded
//   slot at z >= 280 or in a g_match_type 0x20000 match.
// - Step 6: the eye from bearing and distance; the six values eased a tenth a frame (or snapped) and handed to
//   the camera block with both z negated.
// No Mercy: camera_preset (0x800E4B60).
// - The wrap, the six eases (camera_smooth) and camera_set are inline; the atan2 is atan2f_n64.
// - The side choice has no ring-arena check (No Mercy forces side 2 / angle 0 outside ring arenas).
// - Presets 33 and 36 take per-slot tables indexed by slot - (g_match_type 0x400 ? 0 : 1) unless
//   arena_variant_kind() is 4 (new); arena_variant_kind() == 4 also zeroes the bearing and skips step 5's easing and
//   adjustments (new).
// - Presets 33 / 36 skip the 32-and-up floor / match-type test (new); the match-type bit is 0x20000 (No Mercy
//   0x10000).
// - The model blocks are read from RAM, 2480 bytes a slot. Addresses differ throughout.
void camera_preset(s16 word, u16 *slots) {
    const u32 A_CAM_ANGLE = 0x8015D798;      // f32: the preset's target bearing (No Mercy 0x80158EA8)
    const u32 A_PRESET_ASKED = 0x80152128;   // s16: the preset asked for last (No Mercy 0x80144CDC)
    const u32 A_PRESET = 0x8015212A;         // s16: the preset in use (No Mercy 0x80144CDE)
    const u32 A_PRESET_CLOSE = 0x8015212C;   // s16: presets 31 / 32 close flag (No Mercy 0x80144CE0)
    const u32 A_SIDE_INDEX = 0x8015212E;     // u16 0-3 (No Mercy 0x80144CE2)
    const u32 A_SIDE_QUARTERS = 0x80152124;  // u8[4]: quarter turns by A_SIDE_INDEX (No Mercy 0x80144CD8)
    const u32 A_FLOOR_ANGLES = 0x80152104;   // f32[4] by A_SIDE_INDEX, radians (No Mercy 0x80144CB8)
    const u32 A_ROLL_GOALS = 0x80152114;     // f32[3]: -5, 0, 5 degrees (No Mercy 0x80144CC8)
    const u32 A_PRESET_DIST = 0x80152048;    // s16 by preset (No Mercy 0x80144C38)
    const u32 A_PRESET_HEIGHT = 0x8015206C;  // s16 by preset (No Mercy 0x80144C5C)
    const u32 A_33_ANGLE = 0x801520B8;       // f32[] degrees by slot index: preset 33's bearing offset (first 15.0)
    const u32 A_33_LOOK_X = 0x801520C8;      // s16[] by slot index: preset 33's look-at x offset
    const u32 A_36_ANGLE = 0x801520D0;       // f32[] degrees by slot index: preset 36's bearing (first -45.0)
    const u32 A_36_LOOK_X = 0x801520E0;      // s16[] by slot index: preset 36's look-at x
    const u32 A_36_LOOK_Z = 0x801520E8;      // s16[] by slot index: preset 36's look-at z
    const u32 A_MODEL_YAW = 0x8009D698;      // f32: model block yaw (degrees), 2480 bytes a slot (No Mercy g_models)
    const f64 kDegToRad = 0.017453292519943295;  // 0x80154B00 / 0x80154B60 / 0x80154B80 / ...

    s32 code = word;                      // s3
    s32 slot = (s32)(s8)(code >> 8) - 1;  // s0: sll 16 / sra 24, - 1 (unchecked below except in step 1)
    s32 preset = code & cam_request::Preset;  // s2
    f32 look_x, look_y, look_z;           // f28, f22, f30
    f32 dist, height;                     // f26, f24
    f32 bearing;                          // f20

    // 1. the look-at point
    if ((u32)slot < 4) {
        u32 point = A_SLOT_POINTS + 20u * (u32)slot;
        f32 z = mem_f32(point + 8);
        look_x = mem_f32(point);
        look_y = mem_f32(point + 4);
        look_z = -z;
    } else {
        look_y = 0.0f;
        look_x = look_y;
        look_z = look_y;
    }
    if (mem_s16(A_RESULT_SHOWN) == 0 && preset < 32) {
        u32 a = A_SLOT_POINTS + 20u * slots[0], b = A_SLOT_POINTS + 20u * slots[1];
        f32 dx = mem_f32(a) - mem_f32(b);
        f32 dz = mem_f32(a + 8) - mem_f32(b + 8);
        dx = dx * dx;
        dz = dz * dz;
        f32 pull = sqrtf_n64(dx + dz);
        if (200.0f < pull)
            pull = 200.0f;
        pull = (f32)((f64)pull * 0.005);   // 0x80154AD8
        f64 keep = 1.0 - (f64)pull;        // 0x80154AE0
        f64 half = (f64)pull * 0.5;        // 0x80154AE8
        f64 kept_x = (f64)look_x * keep;
        f64 kept_y = (f64)look_y * keep;
        f64 kept_z = (f64)look_z * keep;
        f64 mid_x = (f64)(mem_f32(a) + mem_f32(b)) * half;
        f64 mid_y = (f64)(mem_f32(a + 4) + mem_f32(b + 4)) * half;
        f64 mid_z = (f64)(-(mem_f32(a + 8) + mem_f32(b + 8))) * half;
        look_x = (f32)(kept_x + mid_x);
        look_y = (f32)(kept_y + mid_y);
        look_z = (f32)(kept_z + mid_z);
    }

    // 2. the eye's current bearing round the look-at point
    bearing = camera_preset_wrap(atan2f_n64(mem_f32(A_CAM_CUR + 0x0) - mem_f32(A_CAM_CUR + 0xC),
                                           mem_f32(A_CAM_CUR + 0x8) - mem_f32(A_CAM_CUR + 0x14)));

    // 3. a new preset
    if (mem_s16(A_PRESET_ASKED) != preset || (code & cam_request::Cut)) {
        mem_w16(A_PRESET_ASKED, (u16)preset);
        mem_w16(A_PRESET, (u16)preset);
        if (preset == 0x1A || preset == 0x1E)
            mem_w16(A_PRESET, (u16)((s32)rng_main() % 6 + 20));  // 20-25
        s16 chosen = mem_s16(A_PRESET);
        if (chosen == 0x14 || chosen == 0x17) {
            if ((s32)rng_main() % 5 == 0)
                mem_w16(A_PRESET, 26);
        }
        if ((u32)((s32)mem_u16(A_PRESET) - 31) < 2u) {
            // 31 / 32: aim from where the camera is now
            mem_wf32(A_CAM_ANGLE, bearing);
            u32 a = A_SLOT_POINTS + 20u * slots[0], b = A_SLOT_POINTS + 20u * slots[1];
            u16 close = 0;
            if (100.0f < absf_b(mem_f32(a + 4) - mem_f32(b + 4))) {
                u32 point = A_SLOT_POINTS + 20u * (u32)slot;  // the original does not check the slot
                if ((s16)point_in_ring_area(mem_f32(point), mem_f32(point + 8)) != 0)  // sll 16 / beq
                    close = 1;
            }
            mem_w16(A_PRESET_CLOSE, close);
        } else {
            // a side by A_SIDE_INDEX: quarter turns off the slot's yaw
            u32 quarters = mem_u8(A_SIDE_QUARTERS + mem_u16(A_SIDE_INDEX));
            f32 turn = (f32)(s32)(90 * quarters);
            turn = turn - mem_f32(A_MODEL_YAW + 2480u * (u32)slot);
            f32 side_angle = camera_preset_wrap((f32)((f64)turn * kDegToRad));
            u16 side_index = mem_u16(A_SIDE_INDEX);
            mem_wf32(A_CAM_ANGLE, side_angle);
            mem_w16(A_SIDE_INDEX, (u16)((side_index + 1) & 3));
            if (mem_s16(A_RESULT_SHOWN) == 0 && mem_s8(A_HUD_HIDDEN) == 0) {
                s32 pick = (s32)rng_main() % 3;
                mem_wf32(A_CAM_ROLL_GOAL, mem_f32(A_ROLL_GOALS + 4u * (u32)pick));
            }
        }
    }

    // 4. distance / height by preset, then the preset's own adjustments
    {
        s16 cur_preset = mem_s16(A_PRESET);
        u32 offset = (u32)(2 * (s32)cur_preset);
        dist = (f32)mem_s16(A_PRESET_DIST + offset);
        height = (f32)mem_s16(A_PRESET_HEIGHT + offset);
        switch (cur_preset) {  // jump table 0x80154B18, presets 22-36: 22, 25, 31, 32, 33, 34, 35, 36; others none
        case 22:
        case 25:
            // the low shots: the eye 50 higher when it is within 50 of the look-at height
            if ((f64)absf_b(height - look_y) < 50.0)  // 0x80154B58
                height = (f32)((f64)height + 50.0);
            break;
        case 31:
            if (mem_s16(A_PRESET_CLOSE) != 0) {
                dist = dist - 200.0f;
                height = 100.0f;
                look_y = look_y + 50.0f;
            }
            [[fallthrough]];
        case 32: {
            // orbit: one degree a frame (0x80154B60)
            f64 orbit = (f64)mem_f32(A_CAM_ANGLE) + kDegToRad;
            look_y = look_y + 20.0f;
            mem_wf32(A_CAM_ANGLE, camera_preset_wrap((f32)orbit));
            break;
        }
        case 33: {
            // from the slot's facing, look +20, the eye raised by its model height
            if ((s16)arena_variant_kind() == 4) {
                f64 facing = (f64)(-mem_f32(A_MODEL_YAW + 2480u * (u32)slot)) * kDegToRad;  // 0x80154B98
                mem_wf32(A_CAM_ANGLE, camera_preset_wrap((f32)facing));
            } else {
                s32 table_index = slot - ((g_match_type & match_type::Elimination) == 0);  // ? a per-slot table index (slot - 1 without 0x400)
                f32 turn = mem_f32(A_33_ANGLE + 4u * (u32)table_index) - mem_f32(A_MODEL_YAW + 2480u * (u32)slot);
                f32 angle = camera_preset_wrap((f32)((f64)turn * kDegToRad));  // 0x80154BB0
                mem_wf32(A_CAM_ANGLE, angle);
                look_x = look_x + (f32)mem_s16(A_33_LOOK_X + 2u * (u32)table_index);
            }
            look_y = look_y + 20.0f;
            height = height + mem_f32(A_MODEL_TRANS_Y + 2480u * (u32)slot);
            break;
        }
        case 34: {
            // the slot's facing + 30 degrees (0x80154B78), look +40
            f64 facing = ((f64)(-mem_f32(A_MODEL_YAW + 2480u * (u32)slot)) + 30.0) * kDegToRad;
            look_y = look_y + 40.0f;
            mem_wf32(A_CAM_ANGLE, camera_preset_wrap((f32)facing));
            break;
        }
        case 35: {
            f64 facing = (f64)(-mem_f32(A_MODEL_YAW + 2480u * (u32)slot)) * kDegToRad;  // 0x80154BC8
            mem_wf32(A_CAM_ANGLE, camera_preset_wrap((f32)facing));
            break;
        }
        case 36:
            // a fixed shot, look-at height 200
            if ((s16)arena_variant_kind() == 4) {
                look_z = -1250.0f;  // 0xC49C4000
                look_x = 0.0f;
                mem_w32(A_CAM_ANGLE, 0);
            } else {
                s32 table_index = slot - ((g_match_type & match_type::Elimination) == 0);  // ? a per-slot table index (slot - 1 without 0x400)
                f64 angle = (f64)mem_f32(A_36_ANGLE + 4u * (u32)table_index) * kDegToRad;  // 0x80154BE0, not wrapped
                look_x = (f32)mem_s16(A_36_LOOK_X + 2u * (u32)table_index);
                look_z = (f32)mem_s16(A_36_LOOK_Z + 2u * (u32)table_index);
                mem_wf32(A_CAM_ANGLE, (f32)angle);
            }
            look_y = 200.0f;
            break;
        default:
            break;
        }
    }

    if ((s16)arena_variant_kind() == 4) {
        bearing = 0.0f;  // no easing and no floor / outside adjustments
    } else {
        // 5. the bearing toward the target angle
        if (!(code & cam_request::Snap)) {
            f32 diff = mem_f32(A_CAM_ANGLE) - bearing;
            f64 diff_wide = (f64)diff;
            if (3.141592653589793 < diff_wide)                // 0x80154BE8
                diff = (f32)(diff_wide - 6.283185307179586);  // 0x80154BF0
            else if (diff_wide < -3.141592653589793)          // 0x80154BF8
                diff = (f32)(diff_wide + 6.283185307179586);  // 0x80154C00
            bearing = (f32)((f64)bearing + (f64)diff * 0.5);  // 0x80154C08
        } else {
            bearing = mem_f32(A_CAM_ANGLE);
        }

        // wrestlers outside the ring area (point_in_ring_area) / on the floor
        if (preset < 32) {
            u32 a = A_SLOT_POINTS + 20u * slots[0];
            bool outside = (s16)point_in_ring_area(mem_f32(a), mem_f32(a + 8)) == 0;  // sll 16 / beq
            if (!outside) {
                u32 b = A_SLOT_POINTS + 20u * slots[1];
                outside = (s16)point_in_ring_area(mem_f32(b), mem_f32(b + 8)) == 0;  // sll 16 / bne
            }
            if (outside && (f64)height < 120.0)          // 0x80154C10
                height = (f32)((f64)height + 250.0);  // 0x80154C18
            u16 slot_a = slots[0];
            bool on_floor = false;
            if (mem_f32(A_MODEL_TRANS_Y + 2480u * slot_a) == 0.0f &&
                280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20u * slot_a + 8))  // 0x80154C20
                on_floor = true;
            else {
                u16 slot_b = slots[1];
                if (mem_f32(A_MODEL_TRANS_Y + 2480u * slot_b) == 0.0f &&
                    280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20u * slot_b + 8))  // 0x80154C28
                    on_floor = true;
            }
            if (on_floor)
                bearing = mem_f32(A_FLOOR_ANGLES + 4u * mem_u16(A_SIDE_INDEX));
        } else {
            s16 cur_preset = mem_s16(A_PRESET);
            if (cur_preset != 0x21 && cur_preset != 0x24) {
                if (mem_f32(A_MODEL_TRANS_Y + 2480u * (u32)slot) == 0.0f &&
                    280.0 <= (f64)mem_f32(A_SLOT_POINTS + 20u * (u32)slot + 8))  // 0x80154C30
                    bearing = 0.0f;
                if (g_match_type & 0x20000)
                    bearing = 0.0f;
            }
        }
    }

    // 6. the eye, then ease (or snap) and hand the camera over
    f32 sin_bearing = sinf_n64(bearing);
    f32 eye_x = look_x + dist * sin_bearing;
    f32 cos_bearing = cosf_n64(bearing);
    f32 eye_z = look_z + dist * cos_bearing;
    mem_wf32(A_CAM_GOAL + 0x4, height);
    mem_wf32(A_CAM_GOAL + 0xC, look_x);
    mem_wf32(A_CAM_GOAL + 0x10, look_y);
    mem_wf32(A_CAM_GOAL + 0x14, look_z);
    mem_wf32(A_CAM_GOAL + 0x0, eye_x);
    mem_wf32(A_CAM_GOAL + 0x8, eye_z);
    if (!(code & cam_request::Snap)) {
        // Inline in the original (No Mercy calls camera_smooth six times): each current value moves a tenth of
        // the way to its target (doubles 0x80154C38-0x80154C60, all 0.1); under a 0.1 step it snaps to it.
        for (u32 i = 0; i < 6; i++) {
            u32 cur = A_CAM_CUR + 4u * i, goal = A_CAM_GOAL + 4u * i;
            f32 step = (f32)((f64)(mem_f32(cur) - mem_f32(goal)) * 0.1);
            if (0.1 <= (f64)absf_b(step))
                mem_wf32(cur, mem_f32(cur) - step);
            else
                mem_wf32(cur, mem_f32(goal));
        }
    } else {
        mem_wf32(A_CAM_CUR + 0x0, eye_x);
        mem_wf32(A_CAM_CUR + 0x4, height);
        mem_wf32(A_CAM_CUR + 0x8, eye_z);
        mem_wf32(A_CAM_CUR + 0xC, look_x);
        mem_wf32(A_CAM_CUR + 0x10, look_y);
        mem_wf32(A_CAM_CUR + 0x14, look_z);
    }
    // Inline in the original (No Mercy: the copy to 0x80159058 and camera_set): the current block is copied to
    // A_CAM_OUT and into the camera block with both z negated.
    f32 cur_eye_x = mem_f32(A_CAM_CUR + 0x0), cur_eye_y = mem_f32(A_CAM_CUR + 0x4);
    f32 cur_eye_z = mem_f32(A_CAM_CUR + 0x8);
    f32 cur_look_x = mem_f32(A_CAM_CUR + 0xC), cur_look_y = mem_f32(A_CAM_CUR + 0x10);
    mem_wf32(A_CAM_OUT + 0x0, cur_eye_x);
    f32 cur_look_z = mem_f32(A_CAM_CUR + 0x14);
    mem_wf32(A_CAM_OUT + 0x8, cur_eye_z);
    mem_wf32(A_CAM_OUT + 0x4, cur_eye_y);
    mem_wf32(A_CAM_OUT + 0xC, cur_look_x);
    mem_wf32(A_CAM_OUT + 0x10, cur_look_y);
    mem_wf32(A_CAM_VIEW_BLOCK + 0x4, cur_eye_y);
    mem_wf32(A_CAM_VIEW_BLOCK + 0xC, cur_look_x);
    mem_wf32(A_CAM_VIEW_BLOCK + 0x10, cur_look_y);
    mem_wf32(A_CAM_VIEW_BLOCK + 0x8, -cur_eye_z);
    mem_wf32(A_CAM_OUT + 0x14, cur_look_z);
    mem_wf32(A_CAM_VIEW_BLOCK + 0x0, mem_f32(A_CAM_OUT + 0x0));
    mem_wf32(A_CAM_VIEW_BLOCK + 0x14, -cur_look_z);
}

}  // namespace vpw2
