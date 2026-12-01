// The match camera's close-up presets (camera_preset), the camera match_draw runs instead of the
// framing camera when an animation event asks for a close-up. Static port from the asm and the IDA
// draft, not yet run against a recording; called from camera_update (nm_camera.cpp).
#include "nm_camera_preset.h"
#include "nm_main_models.h"

namespace nm {

namespace {

enum : u32 {
    A_JOINT0 = 0x80158EC0,         // f32[4][5]: each slot's joint-0 point (x, y, z at +0 / +4 / +8), 20 bytes a slot,
                                   // joint_mirror'd by match_draw each frame
    A_CAM_ANGLE = 0x80158EA8,      // f32: the preset's target yaw (radians) of the eye round the look-at point
    A_CAM_ZOOM = 0x80159018,       // f32: the zoom (match_draw eases it toward 0x8015901C)
    A_CAM_CUR = 0x80159024,        // f32[6]: the camera now: eye x, y, z, look-at x, y, z (z negated)
    A_CAM_TARGET = 0x8015903C,     // f32[6]: the camera wanted, same layout
    A_CAM_PARAMS = 0x80159058,     // f32[6]: the copy of A_CAM_CUR handed to camera_set
    A_FALL_OVER = 0x801594D0,      // s16: set with the fall's result message (the HUD stays quiet while it is set)
    A_PRESET_ASKED = 0x80144CDC,   // s16: the preset asked for last (code & 0x3F)
    A_PRESET = 0x80144CDE,         // s16: the preset in use (the one asked for, or a variant of it)
    A_PRESET_CLOSE = 0x80144CE0,   // s16: presets 31 / 32: 1 when the two are over 100 apart in height and the
                                   // code's slot is inside the ring
    A_SIDE_INDEX = 0x80144CE2,     // u16 0-3: which side, stepped on each new preset other than 31 / 32
    A_SIDE_QUARTERS = 0x80144CD8,  // u8[4] {0, 2, 1, 3}: quarter turns by A_SIDE_INDEX
    A_FLOOR_ANGLES = 0x80144CB8,   // f32[4] by A_SIDE_INDEX: -30, +10, -10, +30 degrees (radians)
    A_ZOOMS = 0x80144CC8,          // f32[3]: -5, 0, 5
    A_PRESET_DIST = 0x80144C38,    // s16 by preset: horizontal distance from the look-at point to the eye
    A_PRESET_HEIGHT = 0x80144C5C,  // s16 by preset: the eye's height
    A_ARENA_MAIN = 0x800A8968,     // s16 (main segment): below 10 in a ring arena (a guess: the arena id; the
                                   // same test camera_distance_lod makes)
    A_800A98C0 = 0x800A98C0,       // s8: nonzero skips the random zoom (nm_object.cpp reads it as "keep the
                                   // debris model already picked"; the shared meaning is not settled)
};

constexpr f64 kDegToRad = 0.017453292519943295;  // 0x8014E470 / 0x8014E4C0 / 0x8014E4D0 / 0x8014E4D8 / 0x8014E4E0

// absf_b (N64 0x8000567C). nm_model.cpp ports it as a file-local function, so it is repeated here.
f32 absf_b_(f32 x) {
    if ((f64)x < 0.0)
        x = -x;
    return x;
}

// The address of a slot's joint-0 point in A_JOINT0 (the original indexes it with whatever slot it has,
// in range or not).
inline u32 joint0(s32 slot) { return A_JOINT0 + 20u * (u32)slot; }

// The slot's model block fields the asm reads at 0x800A1130 + 0xB24 * slot with no range check
// (yaw +0x78, translation.y +0x10). Slots 0-3 go through the host g_models (mirrored at 0x800A1130);
// any other slot (camera_update only requires (word & 0x700) != 0, so a slot byte 5-7 would give
// slot 4-6) reads the RAM image past block 3 as the original does.
constexpr u32 A_MODELS = 0x800A1130;
inline f32 model_yaw(s32 slot) {
    if ((u32)slot < 4)
        return g_models[slot].yaw;
    return mem_f32(A_MODELS + 0xB24u * (u32)slot + 0x78);
}
inline f32 model_y(s32 slot) {
    if ((u32)slot < 4)
        return g_models[slot].translation.y;
    return mem_f32(A_MODELS + 0xB24u * (u32)slot + 0x10);
}

}  // namespace

// N64 0x800E4B60: the close-up camera. `code` is match_draw's word 0x801594D2: bits 0-5 the preset,
// 0x40 forces a new preset (a cut) even when it is the one asked for last, 0x80 snaps the camera
// instead of easing it, bits 8-15 the slot + 1 the close-up is about (as a signed byte; 0 or out of
// range = none). `slots` the two slots in play.
//  1. The look-at point: the slot's joint 0 (z negated), or the origin with no slot. Presets below 32
//     (unless 0x801594D0 is set) pull it toward the two wrestlers' midpoint by their xz distance:
//     d = min(dist, 200) * 0.005, look = look * (1 - d) + (a + b) * d / 2.
//  2. The current yaw of the eye round the look-at point (atan2f of the current camera, wrapped).
//  3. A new preset (a different one asked for, or 0x40): 26 / 30 become a random 20-25; 20 / 23 become
//     26 one time in five. 31 / 32 aim from the current yaw and set A_PRESET_CLOSE. Any other aims
//     from the side 0x80144CD8[A_SIDE_INDEX] x 90 degrees less the slot's yaw, steps A_SIDE_INDEX
//     (outside ring arenas: side 2, angle 0), and, unless 0x801594D0 / 0x800A98C0 is set, picks a
//     random zoom -5 / 0 / 5 (0x80144CC8).
//  4. Distance / height from the tables by preset (20-36: 250/350, 300/250, 300/100, 300/350,
//     350/250, 350/100, 250/400, 400/250, 400/350, 450/250, 400/400, 400/400, 300/350, 300/160,
//     220/160, 300/350, 600/100), then per preset: 22 / 25 lift the eye 50 when it is within 50 of
//     the look-at height; 31 (with A_PRESET_CLOSE: 200 closer, height 100, look 50 higher) and 32 orbit
//     one degree a frame, look 20 higher; 33 from the slot's back (its yaw), look 20 higher, eye raised
//     by the slot's model height; 34 the slot's yaw + 30 degrees, look 40 higher; 35 the slot's yaw;
//     36 a fixed shot, look-at (0, 200, -1250 negated, so z 1250), angle 0.
//  5. Without 0x80 the yaw moves half way to the target angle (the short way round), with it it jumps.
//  6. Presets below 32: the eye 250 higher (when under 120) if either wrestler is outside the ring;
//     a fixed angle 0x80144CB8[A_SIDE_INDEX] if either is at floor height (model y 0) at z >= 280.
//     Presets 32 and up: angle 0 if the slot is at floor height at z >= 280, or in a g_match_type
//     0x10000 match.
//  7. The eye from the angle and distance; the six values eased (camera_smooth) or snapped (0x80),
//     copied to 0x80159058 and handed to camera_set.
void camera_preset(s16 word, u16 *slots) {
    s32 code = word;                      // a0: only bits 0-15 are read
    s32 slot = (s32)(s8)(code >> 8) - 1;  // s1: sll 16 / sra 24
    s32 preset = code & 0x3F;             // s3
    f32 look_x, look_y, look_z;           // f28, f22, f30
    f32 dist, height;                     // f26, f24
    f32 ang;                              // f20

    // 1. the look-at point
    if ((u32)slot < 4) {
        u32 j = joint0(slot);
        f32 z = mem_f32(j + 8);
        look_x = mem_f32(j);
        look_y = mem_f32(j + 4);
        look_z = -z;
    } else {
        look_y = 0.0f;
        look_x = look_y;
        look_z = look_y;
    }
    if (mem_s16(A_FALL_OVER) == 0 && preset < 32) {
        u32 a = joint0(slots[0]), b = joint0(slots[1]);
        f32 dx = mem_f32(a) - mem_f32(b);
        f32 dz = mem_f32(a + 8) - mem_f32(b + 8);
        dx = dx * dx;
        dz = dz * dz;
        f32 d = sqrtf_n64(dx + dz);
        if (200.0f < d)
            d = 200.0f;
        d = (f32)((f64)d * 0.005);         // 0x8014E458
        f64 keep = 1.0 - (f64)d;           // 0x8014E460
        f64 half = (f64)d * 0.5;           // 0x8014E468
        f64 kx = (f64)look_x * keep;
        f64 ky = (f64)look_y * keep;
        f64 kz = (f64)look_z * keep;
        f64 mx = (f64)(mem_f32(a) + mem_f32(b)) * half;
        f64 my = (f64)(mem_f32(a + 4) + mem_f32(b + 4)) * half;
        f64 mz = (f64)(-(mem_f32(a + 8) + mem_f32(b + 8))) * half;
        look_x = (f32)(kx + mx);
        look_y = (f32)(ky + my);
        look_z = (f32)(kz + mz);
    }

    // 2. the current yaw of the eye round the look-at point
    ang = angle_wrap_f(atan2f_n64(mem_f32(A_CAM_CUR) - mem_f32(A_CAM_CUR + 12),
                                  mem_f32(A_CAM_CUR + 8) - mem_f32(A_CAM_CUR + 20)));

    // 3. a new preset
    if (mem_s16(A_PRESET_ASKED) != preset || (code & 0x40)) {
        mem_w16(A_PRESET_ASKED, (u16)preset);
        mem_w16(A_PRESET, (u16)preset);
        if (preset == 0x1A || preset == 0x1E)
            mem_w16(A_PRESET, (u16)((s32)rng_main() % 6 + 20));  // 20-25 (rng_main is below 2^30)
        s16 p = mem_s16(A_PRESET);
        if (p == 0x14 || p == 0x17) {
            if ((s32)rng_main() % 5 == 0)
                mem_w16(A_PRESET, 26);
        }
        if ((u32)((s32)mem_u16(A_PRESET) - 31) < 2u) {
            // 31 / 32: aim from where the camera is now
            mem_wf32(A_CAM_ANGLE, ang);
            u32 a = joint0(slots[0]), b = joint0(slots[1]);
            u16 close = 0;
            if (100.0f < absf_b_(mem_f32(a + 4) - mem_f32(b + 4))) {
                u32 j = joint0(slot);
                if ((s16)camera_distance_lod(mem_f32(j), mem_f32(j + 8)) != 0)  // sll 16 / beq
                    close = 1;
            }
            mem_w16(A_PRESET_CLOSE, close);
        } else {
            // a side by A_SIDE_INDEX: quarter turns off the slot's facing
            u32 q = mem_u8(A_SIDE_QUARTERS + mem_u16(A_SIDE_INDEX));
            f32 t = (f32)(s32)(90 * q);
            t = t - model_yaw(slot);
            mem_wf32(A_CAM_ANGLE, angle_wrap_f((f32)((f64)t * kDegToRad)));
            mem_w16(A_SIDE_INDEX, (u16)((mem_u16(A_SIDE_INDEX) + 1) & 3));
            if (!(mem_s16(A_ARENA_MAIN) < 10)) {
                mem_w16(A_SIDE_INDEX, 2);
                mem_w32(A_CAM_ANGLE, 0);
            }
            if (mem_s16(A_FALL_OVER) == 0 && mem_s8(A_800A98C0) == 0) {
                s32 i = (s32)rng_main() % 3;
                mem_wf32(A_CAM_ZOOM, mem_f32(A_ZOOMS + 4u * (u32)i));
            }
        }
    }

    // 4. distance / height by preset, then the preset's own adjustments
    {
        s16 p = mem_s16(A_PRESET);
        u32 off = (u32)(2 * (s32)p);
        dist = (f32)mem_s16(A_PRESET_DIST + off);
        height = (f32)mem_s16(A_PRESET_HEIGHT + off);
        switch (p) {  // jump table 0x8014E478, presets 22-36; others no adjustment
        case 22:
        case 25:
            // the low shots (height 100): the eye 50 higher when it is within 50 of the look-at height
            // (only then; it can still end up below the look-at point)
            if ((f64)absf_b_(height - look_y) < 50.0)  // 0x8014E4B8
                height = (f32)((f64)height + 50.0);
            break;
        case 31:
            if (mem_s16(A_PRESET_CLOSE) != 0) {
                dist = dist - 200.0f;
                height = 100.0f;
                look_y = look_y + 50.0f;
            }
            // fall through
        case 32: {
            // orbit: one degree a frame (0x8014E4C0 added to a radian angle)
            f64 t = (f64)mem_f32(A_CAM_ANGLE) + kDegToRad;
            look_y = look_y + 20.0f;
            mem_wf32(A_CAM_ANGLE, angle_wrap_f((f32)t));
            break;
        }
        case 33: {
            // from the slot's facing, the eye raised by its model height
            f32 a = angle_wrap_f((f32)((f64)(-model_yaw(slot)) * kDegToRad));
            look_y = look_y + 20.0f;
            mem_wf32(A_CAM_ANGLE, a);
            height = height + model_y(slot);
            break;
        }
        case 34: {
            // the slot's facing + 30 degrees (0x8014E4C8)
            f64 t = ((f64)(-model_yaw(slot)) + 30.0) * kDegToRad;
            look_y = look_y + 40.0f;
            mem_wf32(A_CAM_ANGLE, angle_wrap_f((f32)t));
            break;
        }
        case 35: {
            f64 t = (f64)(-model_yaw(slot)) * kDegToRad;
            mem_wf32(A_CAM_ANGLE, angle_wrap_f((f32)t));
            break;
        }
        case 36:
            // a fixed shot: look-at (0, 200, -1250 (0xC49C4000), negated z), angle 0
            look_y = 200.0f;
            look_z = -1250.0f;
            look_x = 0.0f;
            mem_w32(A_CAM_ANGLE, 0);
            break;
        default:
            break;
        }
    }

    // 5. the yaw toward the target angle
    if (!(code & 0x80)) {
        f32 d = mem_f32(A_CAM_ANGLE) - ang;
        f64 dd = (f64)d;
        if (3.141592653589793 < dd)          // 0x8014E4E8
            d = (f32)(dd - 6.283185307179586);  // 0x8014E4F0
        else if (dd < -3.141592653589793)    // 0x8014E4F8
            d = (f32)(dd + 6.283185307179586);  // 0x8014E500
        ang = (f32)((f64)ang + (f64)d * 0.5);  // 0x8014E508
    } else {
        ang = mem_f32(A_CAM_ANGLE);
    }

    // 6. wrestlers outside the ring / on the floor
    if (preset < 32) {
        u32 a = joint0(slots[0]);
        bool out = (s16)camera_distance_lod(mem_f32(a), mem_f32(a + 8)) == 0;  // sll 16 / beq
        if (!out) {
            u32 b = joint0(slots[1]);
            out = (s16)camera_distance_lod(mem_f32(b), mem_f32(b + 8)) == 0;  // sll 16 / bne
        }
        if (out && (f64)height < 120.0)          // 0x8014E510
            height = (f32)((f64)height + 250.0);  // 0x8014E518
        u16 sa = slots[0];
        bool floor = false;
        if (g_models[sa].translation.y == 0.0f && 280.0 <= (f64)mem_f32(joint0(sa) + 8))  // 0x8014E520
            floor = true;
        else {
            u16 sb = slots[1];
            if (g_models[sb].translation.y == 0.0f && 280.0 <= (f64)mem_f32(joint0(sb) + 8))  // 0x8014E528
                floor = true;
        }
        if (floor)
            ang = mem_f32(A_FLOOR_ANGLES + 4u * mem_u16(A_SIDE_INDEX));
    } else {
        if (model_y(slot) == 0.0f && 280.0 <= (f64)mem_f32(joint0(slot) + 8))  // 0x8014E530
            ang = 0.0f;
        if (g_match_type & 0x10000)
            ang = 0.0f;
    }

    // 7. the eye, then ease (or snap) and hand the camera over
    f32 s = sinf_n64(ang);
    f32 eye_x = look_x + dist * s;
    f32 c = cosf_n64(ang);
    f32 eye_z = look_z + dist * c;
    mem_wf32(A_CAM_TARGET + 4, height);
    mem_wf32(A_CAM_TARGET + 12, look_x);
    mem_wf32(A_CAM_TARGET + 16, look_y);
    mem_wf32(A_CAM_TARGET + 20, look_z);
    mem_wf32(A_CAM_TARGET + 0, eye_x);
    mem_wf32(A_CAM_TARGET + 8, eye_z);
    if (!(code & 0x80)) {
        for (u32 i = 0; i < 6; i++)
            camera_smooth(A_CAM_TARGET + 4 * i, A_CAM_CUR + 4 * i);
    } else {
        mem_wf32(A_CAM_CUR + 0, eye_x);
        mem_wf32(A_CAM_CUR + 4, height);
        mem_wf32(A_CAM_CUR + 8, eye_z);
        mem_wf32(A_CAM_CUR + 12, look_x);
        mem_wf32(A_CAM_CUR + 16, look_y);
        mem_wf32(A_CAM_CUR + 20, look_z);
    }
    for (u32 i = 0; i < 6; i++)
        mem_w32(A_CAM_PARAMS + 4 * i, mem_u32(A_CAM_CUR + 4 * i));
    camera_set(A_CAM_PARAMS);
}

}  // namespace nm
