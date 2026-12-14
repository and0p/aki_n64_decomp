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
    s8 class_byte = mem_s8(w->attrs + 4);  // the speed class (attrs is the N64 address of the attribute record)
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
    s16 speed_class = mem_s8(w->attrs + 4);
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
        if (w->flags_hi & flags_hi::PushingDazed) {  // pushing a dazed opponent (the original also tests flags_lo & 0: never)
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
// are g_dir8_angles.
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

}  // namespace wt
