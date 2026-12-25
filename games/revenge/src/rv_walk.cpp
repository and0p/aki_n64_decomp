// rv_walk.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_walk.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800BF1E0: a body region's condition byte (w + 0x34C + region, signed), or 50 when flags_lo 0x80000
// is set (the 64-bit test's high-word mask is 0).
// No Mercy: wrestler_region_condition (0x8011CC80).
// - The override bit is flags_lo 0x80000 (No Mercy: meter_flags finisher mode).
// - The condition is a signed byte at +0x34C + region returned as an integer, not an f32 array.
s32 wrestler_region_condition(Wrestler *w, s16 region) {
    if (w->flags_lo & flags_lo::FinisherMode)
        return 50;
    return w->region[(s32)region];
}

// N64 0x800D63F0: the walk speed (the fast one is returned; `out` gets fast in x and normal in z).
// No Mercy: walk_speed (0x80131C40). Takes an out record and a kind (s16) instead of flag bits, and
// always returns the fast speed (no flag for the normal one). The speed class is the s8 at attrs+4; its thresholds are
// s16 (tables 0x800E3F50 / 0x800E3F54 / 0x800E3F5C) against wrestler_region_condition(w, 3) as s16;
// speeds at 0x800E3F64 + 8 * class (fast, normal).
// - kind 2: both doubled; kind 3 / 4: fast 1.5. Then `out` is written.
// - On the apron (flags_lo 0x80): kind 0 fast 3.0, kind 2 fast 12.0. kind 5: 8.0.
f32 walk_speed(Wrestler *w, Vec3 *out, s16 kind) {
    s8 class_byte = mem_s8(w->attrs + offsetof(WrestlerAttrs, speed));  // the speed class (attrs is the N64 address of the attribute record)
    u32 thresholds;                        // s16 list, walked down from the class
    switch (class_byte) {
    case 1: thresholds = 0x800E3F50; break;
    case 2: thresholds = 0x800E3F54; break;
    case 3: thresholds = 0x800E3F5C; break;
    default:
        // ? Any other class leaves s2 (the threshold list) unset: the loop reads s16 thresholds through
        // whatever the caller left in s2. Not translated.
        RV_UNDECOMPILED("walk_speed: speed class other than 1-3");
    }
    s16 speed_class = (s8)mem_u8(w->attrs + offsetof(WrestlerAttrs, speed));
    for (s16 i = 0;; i++, speed_class--) {
        if (!(wrestler_region_condition(w, 3) < mem_s16(thresholds + 2 * i)))
            break;
    }
    f32 fast = mem_f32(0x800E3F64 + 8 * speed_class);
    f32 normal = mem_f32(0x800E3F68 + 8 * speed_class);
    if (kind == 2) {
        fast = (f32)((f64)fast + (f64)fast);
        normal = (f32)((f64)normal + (f64)normal);
    }
    if (kind == 3)
        fast = 1.5f;
    if (kind == 4)
        fast = 1.5f;
    if (out) {
        out->x = fast;
        out->z = normal;
    }
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        if (kind == 0)
            fast = 3.0f;
        if (kind == 2)
            fast = 12.0f;
    }
    if (kind == 5)
        fast = 8.0f;
    return fast;
}

// N64 0x800D6658: moves the wrestler with the d-pad, toward the opponent at the fast speed and away at
// the normal one, and picks the walk animation. Returns keep_in_bounds_self's result.
// No Mercy: walk_step (0x80131E08). Takes (w, o, buttons, flag, base_b) instead of a context; no cage
// wall case. On the apron: the step at walk_speed's returned speed (3.0 there), 4237 / 4225 by the side's
// d-pad tables (0x800E3F84 / 0x800E3F8C), mode 0, no keep result from wrestler_slide. flag 1 scales by
// 0.125; any nonzero flag skips the slide and animation. Pushing (flags_hi 0x8) a dazed (0x2D) opponent:
// both move at half the step; else the walk animation is anim_pick(w, 0, base_b); the push walk
// is 3679; no object_underfoot. No d-pad: input_apron_dpad, the slide always, 4225 on the apron else
// anim_pick(w, 1, base_b).
// - D-pad held: walk_speed(w, &speeds, 0); on the apron, along the apron and return.
// - Else the step per direction, diagonals by 0.7071, flag 1 by 0.125.
// - flags_hi 0x8 (pushing): facing within 256 of the d-pad direction and the opponent dazed: both
//   move at half; otherwise the bit is cleared and the walk animation set (mode 1).
// - Otherwise move; flag 0: the slide, and the push starts when it touched the dazed opponent faced
//   within 22 and pushed within 256 without flags_hi 0x10000; the animation (mode 3).
// - No d-pad: clears 0x8, input_apron_dpad, the slide, and with flag 0 the standing animation.
u32 walk_step(Wrestler *w, Wrestler *o, u16 buttons, s16 flag, s32 base_b) {
    if (buttons & btn::DPad) {
        Vec3 step;  // sp+0x10; y is not set by the original (not read)
        step.x = 0.0f;
        step.y = 0.0f;
        step.z = 0.0f;
        Vec3 speeds;  // sp+0x20: x fast, z normal
        f32 fast = walk_speed(w, &speeds, 0);
        if (w->flags_lo & flags_lo::OnApron) {
            // On the apron: the returned speed (walk_speed's apron override, 3.0).
            if (buttons & btn::DUp)
                step.z = fast;
            if (buttons & btn::DRight)
                step.x = fast;
            if (buttons & btn::DDown)
                step.z = -fast;
            if (buttons & btn::DLeft)
                step.x = -fast;
            wrestler_translate(w, &step);  // inlined in the original (same code)
            // Along the apron: the side's two d-pad masks (u16 per side at 0x800E3F84 / 0x800E3F8C).
            s16 side = w->ring_zone;
            s16 along = 1;
            if (!(mem_u16(A_APRON_DPAD_PREV + 2 * side) & buttons)) {
                along = 2;
                if (!(mem_u16(A_APRON_DPAD_NEXT + 2 * side) & buttons))
                    along = 0;
            }
            wrestler_set_anim(w, along != 0 ? 4237 : 4225, 0);
            wrestler_slide(w, 4.0f);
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
        s16 dir = dpad_dir8(buttons);
        if (!(dir & 1)) {  // a diagonal
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
        if (flag == 1) {
            step.x = (f32)((f64)step.x * 0.125);
            step.z = (f32)((f64)step.z * 0.125);
        }
        // The d-pad direction's angle: s32 per direction at 0x800E3CFC (No Mercy's A_DPAD_ANGLES).
        u32 dir_angle = A_DPAD_ANGLES + 4 * dir;
        if (w->flags_hi & flags_hi::PushingDazed) {  // pushing a dazed opponent (No Mercy's pose_flags PushingDazed)
            if (abs_i(angle_diff(w->facing, mem_s32(dir_angle))) < 257 && o->state == state::Dazed) {  // 0x2D
                step.x = (f32)((f64)step.x * 0.5);
                step.z = (f32)((f64)step.z * 0.5);
                wrestler_translate(w, &step);  // inlined in the original
                wrestler_translate(o, &step);  // inlined in the original
                return keep_in_bounds_self(w, 1.0f, 0, 2);
            }
            w->flags_hi &= ~(u32)flags_hi::PushingDazed;
            wrestler_translate(w, &step);  // inlined in the original
            wrestler_set_anim(w, anim_pick(w, 0, base_b), 1);
            return keep_in_bounds_self(w, 1.0f, 0, 2);
        }
        wrestler_translate(w, &step);  // inlined in the original
        if (flag != 0)
            return keep_in_bounds_self(w, 1.0f, 0, 2);
        s8 touched = wrestler_slide(w, 4.0f);
        // ? flags_hi 0x10000: No Mercy tests HoldingWeapon here.
        if (touched == w->opponent && o->state == state::Dazed && !(w->flags_hi & flags_hi::HoldingWeapon)) {
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } toward;  // vec_xz_dist_angle's out record (sp+0x30; the angle at +0x0C)
            vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);
            if (abs_i(angle_diff(w->facing, toward.angle)) < 23 &&
                abs_i(angle_diff(w->facing, mem_s32(dir_angle))) < 257)
                w->flags_hi |= flags_hi::PushingDazed;
        }
        if (w->flags_hi & flags_hi::PushingDazed)
            wrestler_set_anim(w, 3679, 3);  // the push walk
        else
            wrestler_set_anim(w, anim_pick(w, 0, base_b), 3);
        return keep_in_bounds_self(w, 1.0f, 0, 2);
    }

    // No direction.
    w->flags_hi &= ~(u32)flags_hi::PushingDazed;
    input_apron_dpad(w, 0, 0, 0);
    wrestler_slide(w, 4.0f);
    if (flag != 0)
        return keep_in_bounds_self(w, 1.0f, 0, 2);
    if (w->flags_lo & flags_lo::OnApron)  // on the apron
        wrestler_set_anim(w, 4225, 0);
    else
        wrestler_set_anim(w, anim_pick(w, 1, base_b), 3);
    return keep_in_bounds_self(w, 1.0f, 0, 2);
}

// N64 0x800D7A68: the d-pad as one of 8 directions (1 up, then clockwise; 0 none or another mix).
// No Mercy: dpad_dir8 (0x80132F28). No difference found (returns s16 here).
s16 dpad_dir8(u16 buttons) {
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
    return 0;
}

// N64 0x800D65D0: whether the input bits point one way along the wrestler's side (ring_zone) (1), the
// other way (2), or neither (0), from the tables 0x800E3F84 / 0x800E3F8C (u16 by ring_zone).
// No Mercy: side_input_check (0x80131DC8). No difference found beyond the table addresses.
s32 side_input_check(Wrestler *w, u16 bits) {
    u32 index = (u32)((s32)w->ring_zone * 2);
    if (mem_u16(A_APRON_DPAD_PREV + index) & bits)
        return 1;
    return (mem_u16(A_APRON_DPAD_NEXT + index) & bits) ? 2 : 0;
}

// N64 0x800D4D44: the base (idle / walk / run ...) animation id of kind `kind` for w, picked by the
// wrestler's attrs record flags (the body-type variant), the flag words and, for kinds 0 and 1, the
// weakest body region and the value `value_bits` (an f32 passed in a2, compared with 350 / 355). Returns 0 for a kind
// outside 0..12.
// - The variant (s1) is the highest of the attrs record's flags (+0x3C) 0x04 .. 0x100 that is set: 0 .. 6.
// - Kinds 2..8: the variant's entry of the s16 tables 0x800E3EA0 .. 0x800E3F00 (16 bytes apart).
// - Kinds 0 / 1: flags_hi 0x10000 gives 4108 / 4107 (flags_hi 0x20000) or 4100 / 4099; else, without
//   flags_lo 0x01, a region condition below 25 for the slot's byte at 0x800FADB9 gives that byte's entry
//   of 0x800E3F10 / 0x800E3F18; a value over 355 (or 350..355 with anim_id 0xE73) gives 3698 / 3699; else the variant's
//   entry of 0x800E3E70 / 0x800E3E80.
// - Kind 12: the variant's entry of 0x800E3E80.
// - Kinds 9 / 10 / 11: flags_lo 0x80 gives 4241 / 4239 / 4243 (flags_hi 0x80) or 4242 / 4240 / 4244;
//   flags_hi 0x10000 gives 4134 / 4135 / 4136 (flags_hi 0x20000) or 4138 / 4139 / 4140; else kind 9 gives
//   3714 for variant 6 or 3695; kind 10 gives 3694 with attrs 0x100 and run_flags 0x20, else the variant's
//   entry of 0x800E3E90; kind 11 gives 3715 (attrs 0x100), 3701 (attrs 0x200 or flags_lo 0x08) or 3696.
// No Mercy: anim_pick (0x80130364).
s16 anim_pick(Wrestler *w, s32 kind, s32 value_bits) {
    f32 value;
    std::memcpy(&value, &value_bits, 4);  // a2 is moved to f20 with mtc1: an f32 passed in an integer register
    // ? The asm leaves s1 holding the caller's value when none of the attrs bits 0x04..0x100 is set
    // (bit 0x04 sets it to 0); the decomp starts it at 0.
    s16 variant = 0;
    // The attrs record's 64-bit flags at +0x38 / +0x3C: only the low word is tested (high masks are 0).
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x4)
        variant = 0;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x8)
        variant = 1;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x10)
        variant = 2;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x20)
        variant = 3;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x40)
        variant = 4;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x80)
        variant = 5;
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x100)
        variant = 6;

    // Jump table 0x800E6CC8 on (s16)kind, unsigned below 13.
    switch ((u32)(s32)(s16)kind) {
    case 2:
        return mem_s16(0x800E3EA0 + 2 * (s32)variant);
    case 3:
        return mem_s16(0x800E3EB0 + 2 * (s32)variant);
    case 4:
        return mem_s16(0x800E3EC0 + 2 * (s32)variant);
    case 5:
        return mem_s16(0x800E3ED0 + 2 * (s32)variant);
    case 6:
        return mem_s16(0x800E3EE0 + 2 * (s32)variant);
    case 7:
        return mem_s16(0x800E3EF0 + 2 * (s32)variant);
    case 8:
        return mem_s16(0x800E3F00 + 2 * (s32)variant);
    case 0: {
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4108 : 4100;
        if (!(w->flags_lo & flags_lo::RingsideAlly)) {
            s8 region = mem_s8(A_WEAKEST_REGION + (u32)(s32)(s8)w->slot);  // ? a byte per slot at 0x800FADB9
            if ((s16)wrestler_region_condition(w, region) < 25)
                return mem_s16(0x800E3F10 + 2 * (s32)region);
            f64 value_double = (f64)value;
            if (!(value_double < 350.0)) {
                if (355.0 < value_double)
                    return 3698;
                if (w->anim_id == 0xE73)
                    return 3698;
            }
        }
        return mem_s16(0x800E3E70 + 2 * (s32)variant);
    }
    case 1: {
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4107 : 4099;
        if (!(w->flags_lo & flags_lo::RingsideAlly)) {
            s8 region = mem_s8(A_WEAKEST_REGION + (u32)(s32)(s8)w->slot);  // ? a byte per slot at 0x800FADB9
            if ((s16)wrestler_region_condition(w, region) < 25)
                return mem_s16(0x800E3F18 + 2 * (s32)region);
            f64 value_double = (f64)value;
            if (!(value_double < 350.0)) {
                if (355.0 < value_double)
                    return 3699;
                if (w->anim_id == 0xE73)
                    return 3699;
            }
        }
        return mem_s16(0x800E3E80 + 2 * (s32)variant);
    }
    case 12:
        return mem_s16(0x800E3E80 + 2 * (s32)variant);
    case 9:
        if (w->flags_lo & flags_lo::OnApron)
            return (w->flags_hi & flags_hi::CounterClockwise) ? 4241 : 4242;
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4134 : 4138;
        return (variant == 6) ? 3714 : 3695;
    case 10:
        if (w->flags_lo & flags_lo::OnApron)
            return (w->flags_hi & flags_hi::CounterClockwise) ? 4239 : 4240;
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4135 : 4139;
        if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x100) && (w->run_flags & run_flags::Whipped))
            return 3694;
        return mem_s16(0x800E3E90 + 2 * (s32)variant);
    case 11:
        if (w->flags_lo & flags_lo::OnApron)
            return (w->flags_hi & flags_hi::CounterClockwise) ? 4243 : 4244;
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4136 : 4140;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x100)
            return 3715;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x200)
            return 3701;
        if (w->flags_lo & flags_lo::NonWrestler)
            return 3701;
        return 3696;
    default:
        return 0;
    }
}

// N64 0x800D6610: the angle from w's point_120 to ring corner `side` of the f32 (x, z) table at
// 0x800E3C50 (8 bytes an entry), from vec_xz_angle.
s32 aim_at_corner(Wrestler *w, s16 side) {
    f32 dx = mem_f32(A_RING_CORNERS + 8 * (s32)side) - w->point_120.x;
    f32 dz = mem_f32(A_RING_CORNERS_Z + 8 * (s32)side) - w->point_120.z;
    return vec_xz_angle(dx, dz);
}
}  // namespace revenge
