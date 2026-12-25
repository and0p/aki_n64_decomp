// vp_walk.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_walk.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80130650: a body region's condition (the f32 at +0x2A4 + 4 x region), or 50 while meter_flags
// has bit 0x04 or 0x08 set (finisher mode in No Mercy's reading of bit 0x04).
// No Mercy: wrestler_region_condition (0x8011CC80). The mask is 0x0C, where No Mercy tests 0x04 only;
// the region array is at +0x2A4 (No Mercy +0x2C4).
f32 wrestler_region_condition(Wrestler *w, s32 region) {
    if (w->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost))
        return 50.0f;
    return wf<f32>(w, 0x2A4 + 4 * region);  // region[region] (No Mercy's region[5])
}

// N64 0x801416A0: true while a walk animation has not passed its footstep frame.
// - Two records of {s16 first id, s16 last id, u32 frame table} at 0x80157A20 (copied to the stack).
// - In the record whose range holds anim_id, the s8 table[anim_id - first] is compared with anim_frame
//   (true when anim_frame <= it).
// - No record matching: false.
// No Mercy: walk_anim_starting (0x801302E0).
// - The ranges and tables come from a two-record rodata list (No Mercy: the ranges 11752-11793 /
//   11797-11820 are immediates and one 6-entry table at 0x8014DB28 is indexed by (id - base) % 6); here
//   each record has its own table indexed by id - first, with no modulo.
// - anim_id is compared signed (lh), where No Mercy compares it as u16.
s32 walk_anim_starting(const Wrestler *w) {
    s16 id = w->anim_id;
    for (s32 i = 0; i < 2; i++) {
        u32 rec = 0x80157A20 + 8 * i;  // rodata: {s16 first, s16 last, u32 table}
        s16 first = mem_s16(rec);
        if (id < first)
            continue;
        if (mem_s16(rec + 2) < id)
            continue;
        u32 table = mem_u32(rec + 4);
        return !(mem_s8(table + (u32)id - (u32)first) < w->anim_frame);
    }
    return 0;
}

// N64 0x8014173C: picks one of the generic animations for the context's wrestler by kind:
// - 0: walking (at `angle`, walk_anim_pick).
// - 1 / 7: idle (0x80141C90).
// - 2 / 3: the block and the hit on it: by the weakest region (condition under 15) or the style's from the
//   tables at 0x8015439C / 0x801543AC.
// - 4 / 5 / 6: the run's start, run and stop: on the apron (place_action_flags 0x10) by pose_flags 0x04, with a
//   weapon (+0x70 bit 0) by its bit 0x02, else by the trait bits 0x200 / 0x400 (the attrs word at
//   +0x30). Kind 6 first drops the apron bit when the byte at 0x800B5D14 is 4, ring_zone is 0 and
//   |pos.x| < 130.
// - 8 and up: 0.
// No Mercy: anim_pick (0x80130364).
// - Kind 4-6 with a weapon return a fixed pair of ids by weapon_flags 0x02 (No Mercy: 3 x
//   weapon_anim_family + base).
// - Kind 6 has the apron-bit drop (0x800B5D14 == 4, ring_zone 0, |pos.x| < 130: place_action_flags &= ~0x78,
//   |= 0x40) that No Mercy does not.
// - The trait word is read inside the cases from attrs + 0x30 (No Mercy reads attrs + 0x34 once at the
//   top).
s32 anim_pick(WrestlerCtx *ctx, s32 kind, s32 angle) {
    s32 style = anim_style_variant(ctx->self);
    switch ((u32)kind < 8 ? kind : -1) {
    case 0:
        return walk_anim_pick(ctx->self, ctx->rec_a, angle);
    case 1:
    case 7:
        return idle_anim_pick(ctx->self, ctx->rec_a, kind);  // the idle (No Mercy's idle_anim_pick)
    case 2:
        if ((f64)wrestler_region_condition(ctx->self, (s8)ctx->self->weakest_region) < 15.0)
            return (s8)ctx->self->weakest_region + 6930;
        return mem_s16(0x8015439C + 2 * style);  // the style's block (s16 table)
    case 3:
        if ((f64)wrestler_region_condition(ctx->self, (s8)ctx->self->weakest_region) < 15.0)
            return (s8)ctx->self->weakest_region + 6940;
        return mem_s16(0x801543AC + 2 * style);  // the style's hit on the block (s16 table)
    case 4: {
        Wrestler *w = ctx->self;
        if (w->place_action_flags & place_action_flags::OnApron)  // on the apron
            return (w->pose_flags & pose_flags::CounterClockwise) ? 6867 : 6868;
        if (w->weapon_flags & weapon_flags::HoldingWeapon)  // holding a weapon
            return (w->weapon_flags & weapon_flags::WeaponKindBelow5) ? 7815 : 7812;
        return (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StanceWomen) ? 6866 : 6865;
    }
    case 5: {
        Wrestler *w = ctx->self;
        if (w->place_action_flags & place_action_flags::OnApron)  // on the apron
            return (w->pose_flags & pose_flags::CounterClockwise) ? 6899 : 6900;
        if (w->weapon_flags & weapon_flags::HoldingWeapon)  // holding a weapon
            return (w->weapon_flags & weapon_flags::WeaponKindBelow5) ? 7816 : 7813;
        if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StanceWomen) && (w->run_flags & run_flags::Whipped))
            return 6895;
        return mem_s16(0x8015438C + 2 * style);  // the style's run (s16 table)
    }
    case 6: {
        Wrestler *w = ctx->self;
        if (w->place_action_flags & place_action_flags::OnApron) {
            // In the arena with the raised place beside ring side 0, stopping within 130 of that side's middle puts
            // it on the place: bits 0x08-0x40 are cleared and 0x40 set, so the apron test below fails.
            if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && w->ring_zone == ring_side::Far && (f64)absf(w->pos.x) < 130.0) {
                ctx->self->place_action_flags &= (u16)~place_action_flags::AnyPlace;
                ctx->self->place_action_flags |= place_action_flags::RaisedPlace;
            }
            Wrestler *self = ctx->self;
            if (self->place_action_flags & place_action_flags::OnApron)
                return (self->pose_flags & pose_flags::CounterClockwise) ? 6904 : 6905;
            w = ctx->self;
        }
        if (w->weapon_flags & weapon_flags::HoldingWeapon)  // holding a weapon
            return (w->weapon_flags & weapon_flags::WeaponKindBelow5) ? 7817 : 7814;
        u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
        if (traits & trait::StanceWomen)
            return 6903;
        return (traits & trait::WeightLight) ? 6901 : 6902;
    }
    default:
        return 0;
    }
}

// N64 0x80141AD0: the walk animation for moving at `angle`, in four directions against the facing
// (+0 ahead within 341, +2 behind from 1707, else +3 when the difference is positive, +1 when not; the
// sets read forward / sideways / backwards / left, as 6815-6818). The set:
// - with a weapon (+0x70 bit 0) 7781 (steel chair) or 7786 (two-handed weapon, bit 0x02);
// - else the weakest region's 6846 + 4 x region (walk with head injury...) when its condition is
//   under 15;
// - else by the xz distance to the opponent (point_120 to point_120): under 340 the style's 6815 + 4 x
//   style, over 360 6835, and between the two 6835 only while already playing 6835-6838, else the
//   style's.
// No Mercy: walk_anim_pick (0x80130690).
// - Four directions, not six (no 910 split, and the sides are +1 / +3 here).
// - The sets are 4 wide (No Mercy 6 / 7) and the weapon set is a fixed pair by weapon_flags 0x02 (No Mercy
//   12397 + 7 x weapon_anim_family).
// - The distance to the opponent (No Mercy ignores the opponent) picks 6835 far away, with hysteresis
//   between 340 and 360.
// - The style is computed inline from attrs + 0x30 (No Mercy calls anim_style_variant, attrs + 0x34).
s32 walk_anim_pick(Wrestler *w, Wrestler *opp, s32 angle) {
    u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
    s32 style;
    if (traits & 0x3F8) {
        // The original starts from its caller's s0 masked by bit 0x08 clear; with any bit of 0x3F8 set
        // one of the tests below always overrides it, so it is never the result.
        style = 0;
        if (traits & trait::StanceShoot) style = 1;
        if (traits & trait::StanceMartialArts) style = 2;
        if (traits & 0x40) style = 3;
        if (traits & trait::StanceNormal) style = 4;
        if (traits & 0x100) style = 5;
        if (traits & trait::StanceWomen) style = 6;
    } else {
        style = 0;
    }
    s32 base;
    if (w->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
        base = (w->weapon_flags & weapon_flags::WeaponKindBelow5) ? 7786 : 7781;  // two-handed weapon / steel chair walk
    } else if ((f64)wrestler_region_condition(w, (s8)w->weakest_region) < 15.0) {
        base = 4 * (s8)w->weakest_region + 6846;  // the injured walks
    } else {
        f64 dist = (f64)line_xz(&w->point_120, &opp->point_120, nullptr);
        if (dist < 340.0) {
            base = 4 * style + 6815;
        } else if (360.0 < dist) {
            base = 6835;
        } else if ((u32)((u16)w->anim_id - 6835) < 4) {
            base = 6835;  // keep the far walk between 340 and 360
        } else {
            base = 4 * style + 6815;
        }
    }
    s32 diff = angle_diff(w->facing, angle);  // facing - angle, wrapped (No Mercy's angle_diff)
    s32 dir;
    if (abs_i(diff) < 341)
        dir = 0;
    else if (!(abs_i(diff) < 1707))
        dir = 2;
    else
        dir = (0 < diff) ? 3 : 1;
    return base + dir;
}

// N64 0x80144340: the d-pad as one of 8 directions (1 up, then clockwise; 0 none).
// No Mercy: dpad_dir8 (0x80132F28). No difference found (written as a chain of tests, same results).
s32 dpad_dir8(u16 buttons) {
    u16 dpad = buttons & btn::DPad;
    if (dpad == btn::DUp) return 1;
    if (dpad == (btn::DUp | btn::DRight)) return 2;
    if (dpad == btn::DRight) return 3;
    if (dpad == (btn::DDown | btn::DRight)) return 4;
    if (dpad == btn::DDown) return 5;
    if (dpad == (btn::DDown | btn::DLeft)) return 6;
    if (dpad == btn::DLeft) return 7;
    return (dpad == (btn::DUp | btn::DLeft)) << 3;
}

// N64 0x8013DE6C: state 0xAF, grappling the opponent across the ropes, one in the ring and one on the raised place
// (place_action_flags 0x40).
// - Step 0: the slide to its side of the ropes (pair_scripted_place) with 6989.
// - Step 1: the slide, then 8264 / move 88 (place_action_flags 0x08) or 8268 / move 90.
// - Step 2: following it (pair_follow 4.0, mask 0x300), restarting at anim + 3 when the opponent's
//   reversal_flags has 0x06 but not 0x01 on the frame anim_player[0x10] names, and the events 0x2480.
// No Mercy: state_CD_cage_yank (0x800EFDB4).
// - Step 1 here also sets the follow-up animation and generic move when the slide ends (No Mercy only
//   steps on).
// - Step 2's pair_follow mask is 0x300 (No Mercy 0) and it has the frame / reversal_flags restart; move_event
//   takes 0x2480 (No Mercy 0).
void state_AF_grapple_across_ropes(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        pair_scripted_place(ctx->self, ctx->rec_a, 0);
        wrestler_set_anim(ctx->self, 6989, 2);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(ctx->self, nullptr)) {
            s32 anim, move;
            if (ctx->self->place_action_flags & place_action_flags::InRing) {  // ? place_action_flags 0x08 (not the apron bit 0x10)
                anim = 8264;
                move = 88;
            } else {
                anim = 8268;
                move = 90;
            }
            wrestler_set_anim(ctx->self, anim, 3);
            wrestler_set_generic_move(ctx->self, move);
            ctx->self->state_step++;
        }
        return;
    case 2: {
        pair_follow(ctx->self, ctx->rec_a, nullptr, 4.0f, 0x300, 0xFFFFE);
        u8 opp_reversal_flags = ctx->rec_a->reversal_flags;
        if (!(opp_reversal_flags & reversal_flags::ReversalPlayed)) {
            Wrestler *self = ctx->self;
            if (self->anim_frame == (s32)self->anim_player[0x10]) {  // +0x2D8 (lbu)
                if (opp_reversal_flags & (reversal_flags::MoveReversal | reversal_flags::LockupReversal)) {
                    // ? the bit tested on the opponent's reversal_flags is set on the wrestler's own
                    self->reversal_flags |= reversal_flags::ReversalPlayed;
                    wrestler_set_anim(ctx->self, ctx->self->anim_id + 3, 1);
                }
            }
        }
        move_event(ctx, 0x2480);
        return;
    }
    default:
        return;
    }
}

// N64 0x80141A5C: the wrestler's animation style from the trait bits of the attrs word at +0x30
// (0x10-0x200 give styles 1-6, the highest wins; 0 without any of 0x3F8).
// No Mercy: anim_style_variant (0x8013061C). The trait word is at attrs + 0x30 (No Mercy + 0x34).
// The code also keeps the caller's a1 unless bit 0x08 is set, but any set bit of 0x3F8 other than
// 0x08 overwrites it, so the result never depends on a1 (as No Mercy).
s32 anim_style_variant(const Wrestler *w) {
    u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
    s32 style = 0;
    if (!(traits & 0x3F8))
        return 0;
    if (traits & trait::StanceShoot) style = 1;
    if (traits & trait::StanceMartialArts) style = 2;
    if (traits & 0x40) style = 3;
    if (traits & trait::StanceNormal) style = 4;
    if (traits & 0x100) style = 5;
    if (traits & trait::StanceWomen) style = 6;
    return style;
}

// N64 0x80142D40: the walk speed.
// - The speed class (attrs +0, 1-3) drops one step for each threshold the legs' condition (region 3)
//   is under (tables 0x801543F0 / 0x801543F8 / 0x80154404); the class gives {fast, normal} from
//   0x80154410.
// - Mode 2 doubles both, modes 3 / 4 set fast to 1.5.
// - `out` (if any) gets fast in x and normal in z.
// - Then on the apron (place_action_flags 0x10) mode 0 gives 3.0 and mode 2 gives 12.0, and mode 5 gives 8.0.
// - Returns the fast value (never the normal one).
// No Mercy: walk_speed (0x80131C40).
// - Takes a mode compared by value (2 / 3 / 4 / 0 / 5) where No Mercy takes flag bits (0x08 / 0x10 /
//   0x20 / 0x02 / 0x40).
// - Writes both speeds to `out` (No Mercy has no out).
// - Always returns the fast column (No Mercy returns the fast one too, the normal one with flags & 1).
f32 walk_speed(Wrestler *w, Vec3 *out, s32 mode) {
    s32 speed_class = mem_s8(w->attrs);
    u32 thresholds;  // f32 list, walked down from the class
    switch (speed_class) {
    case 1: thresholds = A_WALK_THRESHOLDS_1; break;
    case 2: thresholds = A_WALK_THRESHOLDS_2; break;
    case 3: thresholds = A_WALK_THRESHOLDS_3; break;
    default:
        // The list pointer is then whatever the caller left in a3.
        VP_UNDECOMPILED("walk_speed: speed class outside 1-3");
    }
    speed_class = mem_s8(w->attrs);
    for (;;) {
        f32 condition = wrestler_region_condition(w, 3);
        f32 threshold = mem_f32(thresholds);
        thresholds += 4;
        if (threshold <= condition)
            break;
        speed_class--;
    }
    f32 fast = mem_f32(A_WALK_SPEEDS + 8 * speed_class);
    f32 normal = mem_f32(A_WALK_SPEEDS_NORMAL + 8 * speed_class);
    if (mode == 2) {
        fast = (f32)((f64)fast + (f64)fast);
        normal = (f32)((f64)normal + (f64)normal);
    }
    if (mode == 3)
        fast = 1.5f;
    if (mode == 4)
        fast = 1.5f;
    if (out) {
        out->x = fast;
        out->z = normal;
    }
    if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
        if (mode == 0)
            fast = 3.0f;
        if (mode == 2)
            fast = 12.0f;
    }
    if (mode == 5)
        fast = 8.0f;
    return fast;
}

// N64 0x80142EE0: on the apron, whether the d-pad points along it (1) or back along it (2), by the
// tables at 0x80154430 / 0x80154438 for ring_zone; 0 neither.
// No Mercy: side_input_check (0x80131DC8). No difference found.
s32 side_input_check(const Wrestler *w, u16 dpad) {
    if (mem_u16(0x80154430 + 2 * w->ring_zone) & dpad)
        return 1;
    return (mem_u16(0x80154438 + 2 * w->ring_zone) & dpad) ? 2 : 0;
}

// N64 0x80142F64: moves the wrestler with the d-pad (buttons 0xF00), in world axes.
// - On the apron (place_action_flags 0x10): along it at 3.0 with 6843 (d-pad along the apron, side_input_check)
//   or 6808, pushed off the others.
// - Elsewhere: toward the opponent at the fast speed and away at the normal one, diagonals by 0.7071,
//   mode 1 by 0.125; with pose_flags 0x20 (pushing a dazed opponent, 0x35) both move at half the step,
//   else the walk animation (6862 while pushing) and, in mode 0, the push off the others and the check
//   that starts the push.
// - No direction: clears pose_flags 0x20, input_apron_dpad(ctx, 0, 0), the push off the others and in
//   mode 0 the standing animation (6808 on the apron).
// - Returns keep_in_bounds_self.
// No Mercy: walk_step (0x80131E08).
// - No walk_move branch (No Mercy's location 0x400).
// - The mode is a value (0 animates, 1 slows by 0.125, anything else neither) where No Mercy has flag
//   bits 2 / 4.
// - The speeds are walk_speed(w, &speeds, 0) inlined (fast / normal, 3.0 on the apron) where No Mercy
//   calls walk_speed 2 / 3.
// - The slide's result is not stored (No Mercy +0x68) and there is no object_underfoot / contact_flags step.
// - The pushing animation is 6862 (No Mercy 11821), the apron ones 6843 / 6808 (No Mercy 11794 /
//   11745).
// - The no-direction path calls input_apron_dpad and always slides (No Mercy skips the slide for its
//   location 1 / 0x400 case).
// - The fourth argument, the distance to the opponent (ctx +0x30) from every caller, is not used (but see below).
u32 walk_step(WrestlerCtx *ctx, u16 buttons, s32 mode, f32 opp_distance) {
    (void)opp_distance;
    if (buttons & btn::DPad) {
        Vec3 step = {0.0f, 0.0f, 0.0f};
        Wrestler *w = ctx->self;
        // walk_speed(w, &speeds, 0), inlined: speeds.x fast, speeds.z normal; apron 3.0 on the apron.
        s32 speed_class = mem_s8(w->attrs);
        u32 thresholds;
        switch (speed_class) {
        case 1: thresholds = A_WALK_THRESHOLDS_1; break;
        case 2: thresholds = A_WALK_THRESHOLDS_2; break;
        case 3: thresholds = A_WALK_THRESHOLDS_3; break;
        default:
            // the list pointer is then whatever is in a3: the bits of the opp_distance argument
            VP_UNDECOMPILED("walk_step: speed class outside 1-3 (list pointer from a3)");
        }
        speed_class = mem_s8(w->attrs);
        for (;;) {
            f32 condition = wrestler_region_condition(w, 3);
            f32 threshold = mem_f32(thresholds);
            thresholds += 4;
            if (threshold <= condition)
                break;
            speed_class--;
        }
        f32 fast = mem_f32(A_WALK_SPEEDS + 8 * speed_class);
        f32 normal = mem_f32(A_WALK_SPEEDS_NORMAL + 8 * speed_class);
        f32 apron = fast;
        if (w->place_action_flags & place_action_flags::OnApron)
            apron = 3.0f;

        if (ctx->self->place_action_flags & place_action_flags::OnApron) {
            // On the apron: along it at 3.0, then holding the ropes walking along (6843) or not (6808).
            if (buttons & btn::DUp) step.z = apron;
            if (buttons & btn::DRight) step.x = apron;
            if (buttons & btn::DDown) step.z = -apron;
            if (buttons & btn::DLeft) step.x = -apron;
            wrestler_translate(ctx->self, &step);  // inlined in the original
            s32 along = side_input_check(ctx->self, buttons);  // inlined in the original
            wrestler_set_anim(ctx->self, along ? 6843 : 6808, 2);
            wrestler_slide(ctx->self, 4.0f);
            return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
        }

        if (buttons & btn::DUp) step.z = ctx->self->point_120.z < ctx->rec_a->point_120.z ? fast : normal;
        if (buttons & btn::DRight) step.x = ctx->self->point_120.x < ctx->rec_a->point_120.x ? fast : normal;
        if (buttons & btn::DDown) step.z = ctx->rec_a->point_120.z < ctx->self->point_120.z ? -fast : -normal;
        if (buttons & btn::DLeft) step.x = ctx->rec_a->point_120.x < ctx->self->point_120.x ? -fast : -normal;
        s32 dir = dpad_dir8(buttons);
        if (!(dir & 1)) {
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
        if (mode == 1) {
            step.x = (f32)((f64)step.x * 0.125);
            step.z = (f32)((f64)step.z * 0.125);
        }
        if (ctx->self->pose_flags & pose_flags::PushingDazed) {
            // Pushing a dazed opponent: both move at half the step while the d-pad points within 257 of the
            // facing (direction angles 0x80153C6C) and the opponent is still dazed (0x35).
            if (abs_i(angle_diff(ctx->self->facing, mem_s32(A_DPAD_ANGLES + 4 * dir))) < 257 &&
                ctx->rec_a->state == state::Dazed) {
                step.x = (f32)((f64)step.x * 0.5);
                step.z = (f32)((f64)step.z * 0.5);
                wrestler_translate(ctx->self, &step);  // inlined in the original
                wrestler_translate(ctx->rec_a, &step);  // inlined in the original
                return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
            }
            ctx->self->pose_flags &= (u16)~pose_flags::PushingDazed;
            wrestler_translate(ctx->self, &step);  // inlined in the original
            wrestler_set_anim(ctx->self, anim_pick(ctx, 0, 0), 1);
            return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
        }
        s32 angle = vec_xz_angle(step.x, step.z);
        wrestler_translate(ctx->self, &step);  // inlined in the original
        if (mode != 0)
            return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
        Wrestler *self = ctx->self;
        if (self->opponent == wrestler_slide(self, 4.0f) && ctx->rec_a->state == state::Dazed &&
            !(ctx->self->weapon_flags & weapon_flags::HoldingWeapon)) {
            // Walked into the opponent (Dazed 0x35) facing it within 23 and with the d-pad within 257 of
            // the facing, no weapon: start pushing.
            Vec4 rel;  // the fourth word is the angle from the wrestler to the opponent (an s32)
            line_xz(&ctx->self->point_120, &ctx->rec_a->point_120, &rel);
            s32 to_opponent;
            std::memcpy(&to_opponent, &rel.w, 4);
            if (abs_i(angle_diff(ctx->self->facing, to_opponent)) < 23 &&
                abs_i(angle_diff(ctx->self->facing, mem_s32(A_DPAD_ANGLES + 4 * dir))) < 257)
                ctx->self->pose_flags |= pose_flags::PushingDazed;
        }
        if (ctx->self->pose_flags & pose_flags::PushingDazed)
            wrestler_set_anim(ctx->self, 6862, 3);
        else
            wrestler_set_anim(ctx->self, anim_pick(ctx, 0, angle), 3);
        return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    }

    // No direction: stand, still pushed off the others.
    ctx->self->pose_flags &= (u16)~pose_flags::PushingDazed;
    input_apron_dpad(ctx, 0, 0);
    wrestler_slide(ctx->self, 4.0f);
    if (mode == 0) {
        if (ctx->self->place_action_flags & place_action_flags::OnApron)  // on the apron: standing holding the ropes
            wrestler_set_anim(ctx->self, 6808, 2);
        else if (!walk_anim_starting(ctx->self))
            wrestler_set_anim(ctx->self, anim_pick(ctx, 1, 0), 3);
    }
    return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
}

// N64 0x80141C90: the standing idle animation for anim_pick kinds 1 and 7.
// - The stance comes from the trait word (attrs + 0x30): 0, or by the highest of bits 0x10-0x200
//   set, 1-6.
// - Kind 7: 6800 + stance (6800 "idle standing", 6801 martial artist stance, 6802 boxer stance).
// - Kind 1:
//   - holding a weapon (weapon_flags 0x01): 7780 / 7785 by weapon_flags 0x02;
//   - else the weakest region's idle (6809 + region) when its condition is under 15;
//   - else by the xz distance to the opponent: under 340 6800 + stance, over 360 6807, between the
//     two 6807 only if it is already playing.
s32 idle_anim_pick(Wrestler *w, Wrestler *opp, s32 kind) {
    u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
    s32 stance = 0;
    if (traits & 0x3F8) {
        // The original ands its saved register with 0 when bit 0x08 is set and leaves it as it was
        // otherwise; with 0x08 clear one of the bits below is set and overwrites it, so it is 0 here.
        if (traits & trait::StanceShoot)
            stance = 1;
        if (traits & trait::StanceMartialArts)
            stance = 2;
        if (traits & 0x40)
            stance = 3;
        if (traits & trait::StanceNormal)
            stance = 4;
        if (traits & 0x100)
            stance = 5;
        if (traits & trait::StanceWomen)
            stance = 6;
    }
    if (kind == 1) {
        u8 flags = w->weapon_flags;
        if (flags & weapon_flags::HoldingWeapon)  // holding a weapon
            return (flags & weapon_flags::WeaponKindBelow5) ? 7785 : 7780;
        if ((f64)wrestler_region_condition(w, (s8)w->weakest_region) < 15.0)
            return (s8)w->weakest_region + 6809;
        f64 dist = (f64)line_xz(&w->point_120, &opp->point_120, nullptr);
        if (dist < 340.0)
            return stance + 6800;
        if (360.0 < dist)
            return 6807;
        if (w->anim_id != 6807)
            return stance + 6800;
        return 6807;
    }
    if (kind == 7)
        return stance + 6800;
    // ? any other kind returns the caller's a3 register untouched; the only caller (anim_pick) passes
    // 1 or 7 only.
    VP_UNDECOMPILED("kind other than 1 / 7: the original returns its caller's a3");
}

// N64 0x80142F20: the xz angle from the wrestler (point_120) to point `dir` of the (x, z) f32 table at
// 0x80153BF0 (8 bytes a point; the first is (230, 230), so ? the ring corners).
s32 angle_to_corner(Wrestler *w, s32 dir) {
    u32 entry = A_RING_CORNERS + ((u32)dir << 3);  // not range-checked
    f32 corner_x = mem_f32(entry);
    f32 corner_z = mem_f32(entry + 4);
    return vec_xz_angle(corner_x - w->point_120.x, corner_z - w->point_120.z);
}

// N64 0x801491EC: state 0x96. Steps 0 and 2 play 8182, slide w into place against its partner's
// record (pair_scripted_place), drop w's weapon and advance; steps 1 and 3 run the slide and the
// move's events.
// ? Steps 0 and 2 run the same set-up and steps 1 and 3 the same slide, as the asm's compare chain
// does; nothing here returns the step to 0 or stops it at 3 except the move's events.
void state_96_tag_out(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
    case 2: {
        wrestler_set_anim(w, 8182, 2);
        // the original does not check the slot
        if ((u32)w->partner >= 4) VP_UNDECOMPILED("partner out of range");
        pair_scripted_place(w, &g_wrestlers[w->partner], 0);
        weapon_release(w);  // drops the weapon
        w->state_step++;
        return;
    }
    case 1:
    case 3:
        pair_slide_step(w, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8013DFE0: state 0xB0.
// - Step 0: reversal_flags 0, pair_scripted_place, 6990 (mode 2), on.
// - Step 1: unless only the other has meter_flags 0x0C, and once only (reversal_flags 0x08): with a press of
//   0xC030 (or always with trait WeightSuperHeavy) a chance_roll kind 1 against the other sets
//   reversal_flags 0x04 (not with role_flags 0x01 unless attrs 0x1000), and reversal_flags 0x08 is set. When
//   pair_slide_step ends the other's animation + 1 (mode 3), on.
// - Step 2: pair_follow (4.0, mask 0x300); when the other's reversal_flags has 0x01, its own animation + 1
//   (mode 1), stats_count 1, generic move the other's move_num + 1, states 0xAF / 0xB0 and both at
//   step 2; the events (0x1A00).
void state_B0_place_40_grapple_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->reversal_flags = 0;
        pair_scripted_place(w, ctx->rec_a, 0);
        wrestler_set_anim(w, 6990, 2);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        u16 pressed = ctx->pressed;
        Wrestler *o = ctx->rec_a;
        if (((w->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost)) || !(o->meter_flags & (meter_flags::FinisherMode | meter_flags::FinisherTauntBoost))) && !(w->reversal_flags & reversal_flags::ReversalTried)) {
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy)
                pressed = (btn::A | btn::B | btn::L | btn::R);
            if (pressed & (btn::A | btn::B | btn::L | btn::R)) {
                if (chance_roll(w, o, 1)) {
                    if (!(w->role_flags & role_flags::RingsideAlly) || (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy))
                        w->reversal_flags |= reversal_flags::LockupReversal;
                }
                w->reversal_flags |= reversal_flags::ReversalTried;  // tried
            }
        }
        if (pair_slide_step(w, nullptr)) {
            wrestler_set_anim(w, ctx->rec_a->anim_id + 1, 3);
            w->state_step++;
        }
        return;
    }
    case 2:
        pair_follow(w, ctx->rec_a, nullptr, 4.0f, 768, 0xFFFFE);
        if (ctx->rec_a->reversal_flags & reversal_flags::ReversalPlayed) {
            wrestler_set_anim(w, w->anim_id + 1, 1);
            stats_count(w, 1);
            wrestler_set_generic_move(w, ctx->rec_a->move_num + 1);
            wrestler_pair_set_state_move(w, state::RaisedPlaceRopesGrappleAttacker, ctx->rec_a, state::RaisedPlaceRopesGrappleDefender);  // states 0xAF / 0xB0
            w->state_step = 2;
            ctx->rec_a->state_step = 2;
        }
        move_event(ctx, 0x1A00);
        return;
    default:
        return;
    }
}

// N64 0x80150238: state 0xAA.
// - Step 0: clears place_action_flags bits 0x78 and sets 0x10, slides into place against rec_a
//   (pair_scripted_place), plays anim_pick(ctx, 0, 0).
// - Step 1 (every frame): sets place_action_flags bit 0 and slides w at 4.0; when the slide meets a wrestler
//   (met_slot), w goes back to standing (state 1) once it is past it toward the centre along x (w at
//   x < 0: its x < w.x; else w.x < its x). Then the scripted slide; standing (state 1) when it ends.
void state_AA_place_40_to_apron(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
        w->place_action_flags |= place_action_flags::OnApron;
        pair_scripted_place(w, ctx->rec_a, 0);
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 2);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->place_action_flags |= place_action_flags::Busy;
        s32 met_slot = wrestler_slide(w, 4.0f);
        if (met_slot != -1) {
            f32 x = w->pos.x;
            s32 past;
            // the original does not check the slot
            if ((u32)met_slot >= 4) VP_UNDECOMPILED("slide slot out of range");
            if ((f64)x < 0.0)
                past = g_wrestlers[met_slot].pos.x < x;
            else
                past = x < g_wrestlers[met_slot].pos.x;
            if (past)
                wrestler_set_state_now(w, state::Standing);  // standing
        }
        if (pair_slide_step(w, nullptr))
            wrestler_set_state_now(w, state::Standing);  // standing
        return;
    }
    default:
        return;
    }
}

// N64 0x801503B4: state 0xAB.
// - Step 0: clears place_action_flags bits 0x78 and sets 0x40.
// - Step 1 (every frame): sets place_action_flags bit 0, turns w toward the opponent (ctx's angle, step 341, 512),
//   and walks it along x only:
//   - with pose_flags 0x04 it takes the walk speed's x when w is behind rec_a in point_120.x, else its z;
//   - without, the negated x when rec_a is behind w, else the negated z.
//   The direction picks the walk animation (anim_pick(ctx, 0, angle)); w goes to standing
//   (wrestler_set_state 1) once its x is past -100.0 (pose_flags 0x04) or short of 100.0 (without).
void state_AB_apron_to_place_40(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
        w->place_action_flags |= place_action_flags::RaisedPlace;
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->place_action_flags |= place_action_flags::Busy;
        wrestler_turn_toward(w, ctx->facing_to_opponent, 341, 512);
        Vec3 delta;
        delta.x = 0.0f;
        delta.z = 0.0f;
        delta.y = 0.0f;
        Vec3 speed;
        walk_speed(w, &speed, 0);
        if (w->pose_flags & pose_flags::CounterClockwise) {
            if (w->point_120.x < ctx->rec_a->point_120.x)
                delta.x = speed.x;
            else
                delta.x = speed.z;
        } else {
            if (ctx->rec_a->point_120.x < w->point_120.x)
                delta.x = -speed.x;
            else
                delta.x = -speed.z;
        }
        s32 angle = vec_xz_angle(delta.x, delta.z);
        wrestler_translate_xyz(w, &delta);
        wrestler_set_anim(w, anim_pick(ctx, 0, angle), 3);
        s32 done;
        if (w->pose_flags & pose_flags::CounterClockwise)
            done = -100.0 < (f64)w->pos.x;
        else
            done = (f64)w->pos.x < 100.0;
        if (done)
            wrestler_set_state(w, state::Standing);  // standing
        return;
    }
    default:
        return;
    }
}
}  // namespace vpw2
