// wt_walk.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_walk.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A2574: the walk speed: returns the first ("fast") speed; `out`, when given, gets fast in x and the second
// ("normal") in z.
// - The speed class is the s8 at attrs+4 (1-3); the class drops by one per s16 threshold (lists 0x800E6FA0 /
//   0x800E6FA4 / 0x800E6FAC) above wrestler_region_condition(w, 3) (legs).
// - Speeds at 0x800E6FB4 + 8 * class: (fast, normal) = 4.5/3.25, 5.0/3.5, 5.5/3.75, 6.0/4.0.
// - kind 2: both doubled; kind 3 / 4: fast 1.5. Then `out` is written.
// - On the apron: kind 0 fast 3.0, kind 2 fast 12.0. kind 5: 8.0.
// Revenge: walk_speed (0x800D63F0). Kind 2 doubles by * 2.0 (Revenge adds); the apron bit is flags_lo 0x8; tables
// at this game's addresses. No other difference found.
f32 walk_speed(Wrestler *w, Vec3 *out, s16 kind) {
    s8 class_byte = mem_s8(w->attrs + offsetof(WrestlerAttrs, speed));  // the speed class (attrs is the N64 address of the attribute record)
    u32 thresholds;                        // sp+52: s16 list, walked down from the class
    switch (class_byte) {
    case 1: thresholds = 0x800E6FA0; break;
    case 2: thresholds = 0x800E6FA4; break;
    case 3: thresholds = 0x800E6FAC; break;
    default:
        // ? Any other class leaves the threshold pointer (sp+52) unset: the loop reads through whatever the stack
        // held. Not translated.
        WT_UNDECOMPILED("walk_speed: speed class other than 1-3");
    }
    s16 speed_class = mem_s8(w->attrs + offsetof(WrestlerAttrs, speed));
    s16 i = 0;
    while ((s16)wrestler_region_condition(w, 3) < mem_s16(thresholds + 2 * (s32)i)) {
        speed_class = (s16)(speed_class - 1);
        i = (s16)(i + 1);
    }
    f32 fast = mem_f32(0x800E6FB4 + 8 * (s32)speed_class);
    f32 normal = mem_f32(0x800E6FB8 + 8 * (s32)speed_class);
    if (kind == 2) {
        fast = (f32)((f64)fast * 2.0);
        normal = (f32)((f64)normal * 2.0);
    }
    if (kind == 3)
        fast = 1.5f;
    if (kind == 4)
        fast = 1.5f;
    if (out != nullptr) {
        out->x = fast;
        out->z = normal;
    }
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron (the original also tests flags_hi & 0: never)
        if (kind == 0)
            fast = 3.0f;
        if (kind == 2)
            fast = 12.0f;
    }
    if (kind == 5)
        fast = 8.0f;
    return fast;
}

// N64 0x800A2964: one frame of standing / walking: with the d-pad the wrestler moves (toward the opponent at the
// fast speed, away at the normal one) and plays the walk animation; without it the idle. Returns
// keep_in_bounds_self's result.
// Revenge: walk_step (0x800D6658). What differs:
// - The 5th argument is the f32 distance anim_pick takes (Revenge's anim_pick b).
// - Apron (flags_lo 0x8): after the step, dpad_vs_zone picks 3349 (along, both ways) or 3335, mode 0, then
//   wrestler_push_apart (Revenge: 4237 / 4225 and wrestler_slide).
// - Diagonals by 0.707106781 (f64), flag 1 divides by 8.0; the push bit is flags_hi 0x2, the dazed state 0x29.
// - Pushing and still pushing: both move at step / 2.0. Pushing stopped: the walk animation is set with mode 1.
// - The push starts without flags_hi 0x2000; the push walk is 2915, mode 1 (Revenge 3679, mode 3).
// - wrestler_push_apart (w, 0, -1, 2) where Revenge calls wrestler_slide; with no d-pad input_apron_dpad(w, 0, 0, 0)
//   and the apron idle is 3335.
u32 walk_step(Wrestler *w, Wrestler *o, u16 buttons, s16 flag, f32 dist) {
    if (buttons & btn::DPad) {
        Vec3 step;  // sp+76
        step.x = 0.0f;
        step.y = 0.0f;  // not set by the original (wrestler_translate does not read y)
        step.z = 0.0f;
        Vec3 speeds;  // sp+60: x fast, z normal (y not written)
        f32 fast = walk_speed(w, &speeds, 0);
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron (the original also tests flags_hi & 0: never)
            if (buttons & btn::DUp)
                step.z = fast;
            if (buttons & btn::DRight)
                step.x = fast;
            if (buttons & btn::DDown)
                step.z = -fast;
            if (buttons & btn::DLeft)
                step.x = -fast;
            wrestler_translate(w, &step);
            s16 along = (s16)dpad_vs_zone(w, buttons);
            s16 anim;
            if (along != 0) {
                if (along == 1)
                    anim = 3349;
                else
                    anim = 3349;  // the same for both directions along the apron
            } else {
                anim = 3335;
            }
            wrestler_set_anim(w, anim, 0);
            wrestler_push_apart(w, 0, -1, 2);
            return keep_in_bounds_self(w, 1.0f, 0, 2);
        }
        if (buttons & btn::DUp)
            step.z = w->point_120.z < o->point_120.z ? speeds.x : speeds.z;
        if (buttons & btn::DRight)
            step.x = w->point_120.x < o->point_120.x ? speeds.x : speeds.z;
        if (buttons & btn::DDown)
            step.z = o->point_120.z < w->point_120.z ? -speeds.x : -speeds.z;
        if (buttons & btn::DLeft)
            step.x = o->point_120.x < w->point_120.x ? -speeds.x : -speeds.z;
        s16 dir = (s16)dpad_dir8(buttons);
        if (!(dir & 1)) {  // a diagonal
            step.x = (f32)((f64)step.x * 0.707106781);  // f64 at 0x800E7F60
            step.z = (f32)((f64)step.z * 0.707106781);  // f64 at 0x800E7F68
        }
        if (flag == 1) {
            step.x = (f32)((f64)step.x / 8.0);
            step.z = (f32)((f64)step.z / 8.0);
        }
        // pushing a dazed opponent (the original also tests flags_lo & 0: never)
        if (w->flags_hi & flags_hi::PushingDazed) {
            if (abs_i(angle_diff(w->facing, mem_s32(A_DPAD_ANGLES + 4 * (s32)dir))) < 257 && o->state == state::Dazed) {
                step.x = (f32)((f64)step.x / 2.0);
                step.z = (f32)((f64)step.z / 2.0);
                wrestler_translate(w, &step);
                wrestler_translate(o, &step);
            } else {
                w->flags_hi &= ~(u32)flags_hi::PushingDazed;  // (the original also stores flags_lo & -1)
                wrestler_translate(w, &step);
                wrestler_set_anim(w, anim_pick(w, 0, dist), 1);
            }
        } else {
            wrestler_translate(w, &step);
            if (flag == 0) {
                s8 touched = wrestler_push_apart(w, 0, -1, 2);
                if (touched == w->opponent && o->state == state::Dazed && !(w->flags_hi & flags_hi::HoldingWeapon)) {
                    struct {
                        f32 dx;
                        f32 distance;
                        f32 dz;
                        s32 angle;
                    } toward;  // vec_xz_dist_angle's out record (sp+44; the angle at sp+56)
                    vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);
                    if (abs_i(angle_diff(w->facing, toward.angle)) < 23 &&
                        abs_i(angle_diff(w->facing, mem_s32(A_DPAD_ANGLES + 4 * (s32)dir))) < 257)
                        w->flags_hi |= flags_hi::PushingDazed;  // start pushing (the original also ORs flags_lo with 0)
                }
                if (w->flags_hi & flags_hi::PushingDazed)
                    wrestler_set_anim(w, 2915, 1);  // the push walk
                else
                    wrestler_set_anim(w, anim_pick(w, 0, dist), 3);
            }
        }
    } else {
        // No direction.
        w->flags_hi &= ~(u32)flags_hi::PushingDazed;  // (the original also stores flags_lo & -1)
        input_apron_dpad(w, 0, 0, 0);
        wrestler_push_apart(w, 0, -1, 2);
        if (flag == 0) {
            if (w->flags_lo & flags_lo::OnApron)  // on the apron
                wrestler_set_anim(w, 3335, 0);
            else
                wrestler_set_anim(w, anim_pick(w, 1, dist), 3);
        }
    }
    return keep_in_bounds_self(w, 1.0f, 0, 2);
}

// N64 0x800A4010: the d-pad as one of 8 directions (1 up, then clockwise to 8 up-left; 0 none). The headings
// are A_DPAD_ANGLES.
// Revenge: dpad_dir8 (0x800D7A68). No difference found in the values; a d-pad mix outside the nine (opposite
// directions, or three or four bits) returns whatever v0 held on entry here (Revenge returns 0).
s32 dpad_dir8(u16 buttons) {
    u16 dpad = buttons & btn::DPad;
    if (dpad == 0)
        return 0;
    if (dpad == btn::DUp)  // up
        return 1;
    if (dpad == (btn::DUp | btn::DRight))  // up right
        return 2;
    if (dpad == btn::DRight)  // right
        return 3;
    if (dpad == (btn::DDown | btn::DRight))  // down right
        return 4;
    if (dpad == btn::DDown)  // down
        return 5;
    if (dpad == (btn::DDown | btn::DLeft))  // down left
        return 6;
    if (dpad == btn::DLeft)  // left
        return 7;
    if (dpad == (btn::DUp | btn::DLeft))  // up left
        return 8;
    // ? The original falls off the end without setting v0 (it returns what the caller left in v0); the
    // decomp returns 0. Reached by any d-pad mix outside the nine: two opposite bits, or three or four bits.
    return 0;
}

// N64 0x800A04F0: a body region's condition (the signed byte at +0x33C + region), or 50 while flags_lo 0x1000
// (SPECIAL) is set (the 64-bit test's high-word mask is 0).
// Revenge: wrestler_region_condition (0x800BF1E0). The override bit is flags_lo 0x1000 (0x80000 in Revenge).
s16 wrestler_region_condition(Wrestler *w, s16 region) {
    if (w->flags_lo & flags_lo::Special)  // SPECIAL
        return 50;
    return w->region[region];  // read with lb
}

// N64 0x800A1EEC: the base animation id of kind `kind` for w: 0 walk, 1 idle, 2 block, 3..8 block-hit
// variants, picked by the stance style (the wrestler header's traits bits 0x04..0x20), the weapon flags, the
// injured body region and, for kinds 0 and 1, the distance `dist` (compared with 350 / 355 as f64).
// Revenge: anim_pick (0x800D4D44).
// - Four styles (traits bits 0x04..0x20 of the header at attrs +0x1C, not seven of attrs +0x3C); kinds 0..8
//   only (no 9..12).
// - No flags_lo 0x01 test before the injury check; the injury threshold is 26 (Revenge 25).
// - The injured rows, block rows and walk/idle rows are all in one table (g_base_anims).
// - Far walk/idle ids 2928 / 2929 and the anim_id kept is 0xB71; weapon ids 3254 / 3246 and 3253 / 3245 by
//   flags_hi 0x2000 / 0x4000.
// Here:
// - The style (sp+30) is the highest of traits bits 0x04 / 0x08 / 0x10 / 0x20 that is set: 0 .. 3.
// - Kinds 2..8: the style's entry of g_base_anims +0x20 .. +0x50 (8 bytes apart).
// - Kind 0: flags_hi 0x2000 (weapon) gives 3254 (flags_hi 0x4000) or 3246; a condition below 26 of the slot's
//   A_WEAKEST_REGION gives that region's entry of g_base_anims +0x10; dist below 350 gives the style's entry of
//   g_base_anims; above 355, or anim_id 0xB71, gives 2928; else the style's entry of g_base_anims.
// - Kind 1: the same with 3253 / 3245, g_base_anims +0x18, the style's entry of g_base_anims +0x08 and 2929.
s16 anim_pick(Wrestler *w, s16 kind, f32 dist) {
    // ? The original leaves the style (sp+30) uninitialised when none of the traits bits 0x04..0x20 is set
    // (bit 0x04 sets it to 0); the decomp starts it at 0.
    s16 style = 0;
    // WrestlerAttrs.traits (+0x1C of the header at attrs, an RDRAM address).
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x4)
        style = 0;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x8)
        style = 1;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x10)
        style = 2;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x20)
        style = 3;

    s16 region;     // sp+26
    s16 condition;  // sp+28
    // Jump table 0x800E7F18 on kind read with lhu (u16), unsigned below 9.
    switch ((u16)kind) {
    case 2:
        return mem_s16(A_BASE_ANIMS + 0x20 + 2 * (s32)style);
    case 3:
        return mem_s16(A_BASE_ANIMS + 0x28 + 2 * (s32)style);
    case 4:
        return mem_s16(A_BASE_ANIMS + 0x30 + 2 * (s32)style);
    case 5:
        return mem_s16(A_BASE_ANIMS + 0x38 + 2 * (s32)style);
    case 6:
        return mem_s16(A_BASE_ANIMS + 0x40 + 2 * (s32)style);
    case 7:
        return mem_s16(A_BASE_ANIMS + 0x48 + 2 * (s32)style);
    case 8:
        return mem_s16(A_BASE_ANIMS + 0x50 + 2 * (s32)style);
    case 0:
        // flags_hi / flags_lo as one 64-bit word; the flags_lo masks are 0.
        if (w->flags_hi & flags_hi::HoldingWeapon) {
            if (w->flags_hi & flags_hi::OneHandedWeapon)
                return 3254;
            return 3246;
            // (unreachable in the original: a branch on to kind 1's code)
        }
        region = (s16)mem_s8(A_WEAKEST_REGION + (s32)w->slot);
        condition = wrestler_region_condition(w, region);
        if (condition < 26)
            return mem_s16(A_BASE_ANIMS + 0x10 + 2 * (s32)region);  // injured walk
        if ((f64)dist < 350.0)
            return mem_s16(A_BASE_ANIMS + 2 * (s32)style);
        if (355.0 < (f64)dist)
            return 2928;
        if (w->anim_id == 0xB71)
            return 2928;
        return mem_s16(A_BASE_ANIMS + 2 * (s32)style);
    case 1:
        if (w->flags_hi & flags_hi::HoldingWeapon) {
            if (w->flags_hi & flags_hi::OneHandedWeapon)
                return 3253;
            return 3245;
            // (unreachable in the original: a branch on to the function's end)
        }
        region = (s16)mem_s8(A_WEAKEST_REGION + (s32)w->slot);
        condition = wrestler_region_condition(w, region);
        if (condition < 26)
            return mem_s16(A_BASE_ANIMS + 0x18 + 2 * (s32)region);  // injured idle
        if ((f64)dist < 350.0)
            return mem_s16(A_BASE_ANIMS + 0x08 + 2 * (s32)style);
        if (355.0 < (f64)dist)
            return 2929;
        if (w->anim_id == 0xB71)
            return 2929;
        return mem_s16(A_BASE_ANIMS + 0x08 + 2 * (s32)style);
    default:
        // ? Kinds 9 and up: the original returns without setting v0 (whatever was left there); the decomp
        // returns 0.
        return 0;
    }
}

// N64 0x800A2830: classifies d-pad bits against the two u16 direction tables of w's ring zone (+0x32):
// - 0 when `buttons` has none of either table's bits;
// - 1 when it has a bit of the first table (0x800E6FD4);
// - else 2 (a bit of the second table, 0x800E6FDC, only).
// Revenge: side_input_check (0x800D65D0).
s32 dpad_vs_zone(Wrestler *w, u16 buttons) {
    s16 zone = w->ring_zone;  // lh +0x32
    // 0x800E6FD4 / 0x800E6FDC: u16 tables indexed by the ring zone (not range-checked by the original)
    if (((mem_u16(0x800E6FDC + 2u * (u32)(s32)zone) | mem_u16(0x800E6FD4 + 2u * (u32)(s32)zone)) & buttons) == 0)
        return 0;
    if ((mem_u16(0x800E6FD4 + 2u * (u32)(s32)zone) & buttons) != 0)
        return 1;
    return 2;
}

// N64 0x800A28D4: the angle from w's point_120 to ring corner `side` (0-3; f32 x, z pairs at 0x800E6FF0,
// 8 bytes an entry, 230 from the centre on both axes), from vec_xz_angle.
// Revenge: aim_at_corner (0x800D6610). The table is 0x800E6FF0 with z at +4 of each entry (Revenge's
// table at 0x800E3C50 is read through two names).
s32 aim_at_corner(Wrestler *w, s16 side) {
    f32 dx = mem_f32(A_RING_CORNERS + 8 * (s32)side) - w->point_120.x;  // sp+28; corner x
    f32 dz = mem_f32(A_RING_CORNERS_Z + 8 * (s32)side) - w->point_120.z;  // sp+24; corner z
    return vec_xz_angle(dx, dz);
}
}  // namespace wt
