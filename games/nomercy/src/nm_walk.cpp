// Walking: walk_step and its speeds, the walk animations (anim_pick), objects underfoot.
#include "nm_funcs.h"

namespace nm {

// N64 0x8011CC80: a body region's condition (50 in finisher mode).
f32 wrestler_region_condition(const Wrestler *w, s32 region) {
    if (w->meter_flags & meter_flags::FinisherMode)
        return 50.0f;
    return w->region[region];
}

// N64 0x80131C40: the walk speed.
// - The speed class (attrs +0) drops one step for each threshold the legs' condition (region 3) is under.
// - flags 0x08: doubled.
// - flags 0x10 / 0x20: 1.5.
// - On the apron: flags 0x02 3.0 and 0x08 12.0.
// - flags 0x40: 8.0.
// - The overrides replace only the fast speed.
// - flags 0x01: the normal column (otherwise the fast one).
f32 walk_speed(Wrestler *w, u32 flags) {
    s32 speed_class = mem_s8(w->attrs);
    u32 thresholds;  // f32 list, walked down from the class
    switch (speed_class) {
    case 1: thresholds = 0x8014DB90; break;
    case 2: thresholds = 0x8014DB98; break;
    case 3: thresholds = 0x8014DBA4; break;
    default:
        // Any class other than 1-3 (0, or 4-7: the field is 3 bits) takes the threshold list from the
        // caller's v1 (addu s0, v1 in the delay slots at 0x80131C80 / 0x80131C94), then runs the same
        // loop and indexes 0x8014DBB0 + 8 * class. v1 differs per call site (19 callers) and is not an
        // argument; for example walk_step's first call leaves ctx->self (the Wrestler record read as
        // f32), its second 0 (walk_speed returns with v1 = flags & 8, so lwc1 from address 0, a TLB miss),
        // state_11_apron_lockup_c_down the angle table 0x8014D1D8, state_A3_run_in a byte left by
        // wrestler_set_anim. Not reached by the ROM roster: all 66 packed attribute files (505-677,
        // nomercy_models.py attrs) have class 1, 2 or 3 (11 / 35 / 20). An edited wrestler stores
        // edit choice 3's low byte + 1 (wrestler_data_from_choices 0x80006B40, 0x80006C3C) and packs it
        // in 3 bits with bits_write (0x80006FD4), so the unpacked class is (choice + 1) & 7: class 0 for
        // a choice of 7 or 0xFF, 4-7 for choices 3-6. The edit screen's range for that choice is not
        // traced, so whether a created wrestler can reach this is open.
        NM_UNDECOMPILED("walk_speed: speed class 0");
    }
    while (!(mem_f32(thresholds) <= wrestler_region_condition(w, 3))) {
        thresholds += 4;
        speed_class--;
    }
    f32 fast = mem_f32(0x8014DBB0 + 8 * speed_class);
    f32 normal = mem_f32(0x8014DBB4 + 8 * speed_class);
    if (flags & 0x08) {
        fast = (f32)((f64)fast + (f64)fast);
        normal = (f32)((f64)normal + (f64)normal);
    }
    if (flags & 0x10)
        fast = 1.5f;
    if (flags & 0x20)
        fast = 1.5f;
    if (w->location & location::OnApron) {
        if (flags & 0x02)
            fast = 3.0f;
        if (flags & 0x08)
            fast = 12.0f;
    }
    if (flags & 0x40)
        fast = 8.0f;
    if (!(flags & 0x01))
        normal = fast;
    return normal;
}

// N64 0x80132F28: the d-pad as one of 8 directions (1 up, then clockwise; 0 none).
s32 dpad_dir8(u16 buttons) {
    u16 dpad = buttons & btn::DPad;
    s32 dir = dpad == btn::DUp;
    if (dpad == (btn::DUp | btn::DRight)) dir = 2;
    if (dpad == btn::DRight) dir = 3;
    if (dpad == (btn::DDown | btn::DRight)) dir = 4;
    if (dpad == btn::DDown) dir = 5;
    if (dpad == (btn::DDown | btn::DLeft)) dir = 6;
    if (dpad == btn::DLeft) dir = 7;
    if (dpad == (btn::DUp | btn::DLeft)) dir = 8;
    return dir;
}

// N64 0x80131DC8: on the apron, whether the d-pad points along it (1) or back along it (2).
s32 side_input_check(const Wrestler *w, u16 dpad) {
    if (mem_u16(0x8014DBD0 + 2 * w->ring_zone) & dpad)
        return 1;
    return (mem_u16(0x8014DBD8 + 2 * w->ring_zone) & dpad) ? 2 : 0;
}

// N64 0x801302E0: while a walk animation is in its first steps (frame <= the table's value for
// its direction), the idle is not started over it.
s32 walk_anim_starting(const Wrestler *w) {
    u16 anim = (u16)w->anim_id;
    s32 base;
    if ((u32)(anim - 11752) < 42)
        base = 11752;
    else if ((u32)(anim - 11797) < 24)
        base = 11797;
    else
        return 0;
    s32 dir = (w->anim_id - base) % 6;
    return !(mem_s8(0x8014DB28 + dir) < w->anim_frame);
}

// N64 0x8013061C: the wrestler's animation style from trait bits attrs +0x34 (0x10-0x200 give
// styles 1-6, the highest wins).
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

// N64 0x80142E24: the held weapon's animation family. `carry` is the value the original finds in
// its v1 when none of the bits match (the caller's last v1).
s32 weapon_anim_family(const Wrestler *w, s32 carry) {
    u8 flags = w->weapon_flags;
    if (!(flags & weapon_flags::HoldingWeapon))
        return -1;
    s32 family = carry;
    if (flags & weapon_flags::Family0) family = 0;
    if (flags & weapon_flags::Family1) family = 1;
    if (flags & weapon_flags::Family2) family = 2;
    if (flags & weapon_flags::Family0Alt) family = 0;
    if (flags & weapon_flags::Ladder) family = 3;
    return family;
}

// N64 0x80130690: the walk animation for moving at `angle`.
// - The set: holding a weapon (weapon_flags 0x01) the weapon family's set 12397 + 7 x family;
//   else the weakest region's hurt set 11797 + 6 x region when its condition is under 15;
//   else the style's set 11752 + 6 x style.
// - Plus the direction against the facing in six sectors: +0 ahead, +3 behind, +1 / +2 and +5 / +4
//   to either side.
s32 walk_anim_pick(Wrestler *w, const Wrestler *opp, s32 angle) {
    (void)opp;
    s32 base = anim_style_variant(w);
    if (w->weapon_flags & weapon_flags::HoldingWeapon) {
        base = 7 * weapon_anim_family(w, 1) + 12397;
    } else if ((f64)wrestler_region_condition(w, (s8)w->weakest_region) < 15.0) {
        base = 6 * (s8)w->weakest_region + 11797;
    } else {
        base = 6 * base + 11752;
    }
    s32 delta = angle_diff(w->facing, angle);
    s32 sector = 0;
    if (!(abs_i(delta) < 341)) {
        if (!(abs_i(delta) < 1707))
            sector = 3;
        else if (delta < 0)
            sector = abs_i(delta) < 910 ? 1 : 2;
        else
            sector = abs_i(delta) < 910 ? 5 : 4;
    }
    return base + sector;
}

// N64 0x801307B8: the idle (kind 1; kind 7 always the style's plain one, without the weapon and hurt sets).
s32 idle_anim_pick(Wrestler *w, const Wrestler *opp, s32 kind) {
    (void)opp;
    s32 style = anim_style_variant(w);
    if (kind == 7)
        return style + 11737;
    if (kind != 1)
        return kind;  // the original returns its caller's saved register here (the kind)
    if (w->weapon_flags & weapon_flags::HoldingWeapon)
        return 7 * weapon_anim_family(w, (s32)mem_u32(w->attrs + offsetof(WrestlerAttrs, traits))) + 12396;
    if ((f64)wrestler_region_condition(w, (s8)w->weakest_region) < 15.0)
        return (s8)w->weakest_region + 11746;
    return style + 11737;
}

// N64 0x80130364: picks one of the generic animations: 0 walking (at `angle`), 1 / 7 idle, 2 / 3
// the block and the hit on it, 4 / 5 / 6 the run's start, run and stop.
s32 anim_pick(WrestlerCtx *ctx, s32 kind, s32 angle) {
    Wrestler *w = ctx->self;
    s32 style = anim_style_variant(w);
    u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
    switch (kind) {
    case 0:
        return walk_anim_pick(w, ctx->rec_a, angle);
    case 1:
    case 7:
        return idle_anim_pick(w, ctx->rec_a, kind);
    case 2:
        if ((f64)wrestler_region_condition(w, (s8)w->weakest_region) < 15.0)
            return (s8)w->weakest_region + 11865;
        return mem_s16(0x8014DB40 + 2 * style);
    case 3:
        if ((f64)wrestler_region_condition(w, (s8)w->weakest_region) < 15.0)
            return (s8)w->weakest_region + 11872;
        return mem_s16(0x8014DB50 + 2 * style);
    case 4:
        if (w->location & location::OnApron)
            return (w->pose_flags & pose_flags::CounterClockwise) ? 11837 : 11838;
        if (w->weapon_flags & weapon_flags::HoldingWeapon)
            return 3 * weapon_anim_family(w, (s32)traits) + 12478;
        return (traits & trait::StanceWomen) ? 11836 : 11835;
    case 5:
        if (w->location & location::OnApron)
            return (w->pose_flags & pose_flags::CounterClockwise) ? 11843 : 11844;
        if (w->weapon_flags & weapon_flags::HoldingWeapon)
            return 3 * weapon_anim_family(w, (s32)traits) + 12479;
        if ((traits & trait::StanceWomen) && (w->run_flags & run_flags::Whipped))
            return 11839;
        return mem_s16(0x8014DB30 + 2 * style);
    case 6:
        if (w->location & location::OnApron)
            return (w->pose_flags & pose_flags::CounterClockwise) ? 11848 : 11849;
        if (w->weapon_flags & weapon_flags::HoldingWeapon)
            return 3 * weapon_anim_family(w, (s32)traits) + 12480;
        if (traits & trait::StanceWomen)
            return 11847;
        return (traits & 0x400) ? 11845 : 11846;
    default:
        return 0;
    }
}

// N64 0x801445F8: an object's sound for a kind of contact; returns the sound.
s32 object_sfx(s32 slot, s32 obj, s32 kind) {
    s32 type = mem_s32(A_OBJECTS + 180 * obj + 4);
    s32 sfx = mem_u8(0x8014E0D8 + 5 * type + kind);
    host_sfx_slot((s16)(slot & -(s32)((u32)slot < 4)), sfx);
    return sfx;
}

// N64 0x80144260: steps on a loose object: its sound, for the first listed joint touching one.
void object_underfoot(Wrestler *w) {
    if (mem_s8(0x8014E0AC) == -1)
        return;
    for (u32 entry = 0x8014E0AC; mem_s8(entry) != -1; entry++) {
        s32 joint = mem_s8(entry);
        s32 obj = object_at_point(wrestler_joint(w, joint - 1), 0.0f);
        if (obj != -1) {
            object_sfx(w->slot, obj, 3);
            return;
        }
    }
}

// N64 0x800F01B4: the slip off the cage wall into the hang (played with 0xC6 CageHang, which then
// dangles in 12862): 12861, or with cage_flags 0x08 12872 (12876 with scratch_flags 0x01).
s32 turnbuckle_anim(const Wrestler *w) {
    if (!(w->cage_flags & cage_flags::AtopCage))
        return 12861;
    return (w->scratch_flags & 1) ? 12876 : 12872;
}

// N64 0x800EFFB8: on the cage wall, the opponent's attacks from below (its cage_flags).
// - 0x01 at w's side (its dir) shakes w:
//   - Already hanging (w's cage_flags 0x04): the 0x80145200 chance by the opponent's meter_flags 0x04 to
//     fall off (0xC7 CageFallOff).
//   - Else: the 0x801451F0 chance by moving / meter_flags to be knocked loose into the hang
//     (turnbuckle_anim, 0xC6 CageHang).
// - 0x02 hits w (the damage), then:
//   - Hanging: 0x80145204 to fall off 0xC7, or else hit while hanging 0xCA at step 2.
//   - Climbing: 0x801451F8 to the hang 0xC6, else 0xCA.
void turnbuckle_check(WrestlerCtx *ctx, s32 moving) {
    Wrestler *w = ctx->self;
    if (!(w->location & location::CageWall))
        return;
    Wrestler *o = ctx->rec_a;
    u32 chance_row = (u32)((moving ? 2 : 0) | ((o->meter_flags & meter_flags::FinisherMode) ? 1 : 0));
    u32 finisher_offset = (u32)((o->meter_flags >> 1) & 2);
    if ((o->cage_flags & cage_flags::ShakingClimber) && w->ring_zone == o->dir) {
        o->cage_flags &= ~cage_flags::ShakingClimber;
        if (w->cage_flags & cage_flags::HangingOffCage) {
            if (chance_check(mem_s16(0x80145200 + finisher_offset))) {
                wrestler_set_state_now(w, state::CageFallOff);
                return;
            }
        } else if (chance_check(mem_s16(0x801451F0 + 2u * chance_row))) {
            wrestler_set_anim(w, turnbuckle_anim(w), 14);
            wrestler_set_state_now(w, state::CageHang);
            return;
        }
    }
    if (!(o->cage_flags & cage_flags::HitClimber))
        return;
    o->cage_flags &= ~cage_flags::HitClimber;
    apply_damage(o, w);
    if (w->cage_flags & cage_flags::HangingOffCage) {
        if (chance_check(mem_s16(0x80145204 + finisher_offset))) {
            wrestler_set_state_now(w, state::CageFallOff);
            return;
        }
        wrestler_set_state_now(w, state::CageHangHit);
        w->state_step = 2;
        return;
    }
    if (chance_check(mem_s16(0x801451F8 + 2u * chance_row))) {
        wrestler_set_anim(w, turnbuckle_anim(w), 14);
        wrestler_set_state_now(w, state::CageHang);
        return;
    }
    wrestler_set_state_now(w, state::CageHangHit);
}

// N64 0x800EEA14: the climb's step on the cage wall for direction `dir` (0 up, 1 down, 2 / 3 along by
// the ring side), in step_vec, and its animation.
// - Up: 2.58 (3.25 in finisher mode, meter_flags 0x04), less 0.37 a step below 80 spirit (in 20s).
// - Down: -2.05 / -2.61.
// - Along: 1.65 / 2.14 or 1.77 / 2.23 by side and way.
// - Outside finisher mode the step is scaled by the conditions of body regions 2 and 3 (region[], raw:
//   their mean plus 50, in hundredths).
// - The animation: 12807 + dir (12818 + the spirit step going up); 12814 + dir in finisher mode
//   (dir 1, down, plays 12815, which the owner tags as a looping climb up).
s32 walk_vector(Wrestler *w, s32 dir) {
    u32 finisher = (w->meter_flags & meter_flags::FinisherMode) ? 1u : 0u;
    w->step_vec = {0.0f, 0.0f, 0.0f};
    s32 spirit_step = 0;
    switch (dir) {
    case 0: {
        f32 up = mem_f32(0x801451D0 + 4u * finisher);
        w->step_vec.y = up;
        if (w->meter_flags & meter_flags::FinisherMode)
            return 12814;
        spirit_step = (s16)w->spirit / 20;
        if (spirit_step >= 5)
            spirit_step = 4;
        w->step_vec.y = (f32)((f64)up - (f64)(4 - spirit_step) * 0.37);
        break;
    }
    case 1:
        w->step_vec.y = mem_f32(0x801451E0 + 4u * finisher);
        break;
    case 2:
        switch (w->ring_zone) {
        case ring_side::Far: w->step_vec.x = mem_f32(0x801451D8 + 4u * finisher); break;
        case ring_side::Right: w->step_vec.z = -mem_f32(0x801451D8 + 4u * finisher); break;
        case ring_side::Near: w->step_vec.x = -mem_f32(0x801451E8 + 4u * finisher); break;
        case ring_side::Left: w->step_vec.z = mem_f32(0x801451D8 + 4u * finisher); break;
        default: break;
        }
        break;
    case 3:
        switch (w->ring_zone) {
        case ring_side::Far: w->step_vec.x = -mem_f32(0x801451E8 + 4u * finisher); break;
        case ring_side::Right: w->step_vec.z = mem_f32(0x801451E8 + 4u * finisher); break;
        case ring_side::Near: w->step_vec.x = mem_f32(0x801451D8 + 4u * finisher); break;
        case ring_side::Left: w->step_vec.z = -mem_f32(0x801451E8 + 4u * finisher); break;
        default: break;
        }
        break;
    default:
        break;
    }
    if (w->meter_flags & meter_flags::FinisherMode)
        return dir + 12814;
    f32 scale = (f32)(((f64)(w->region[2] + w->region[3]) * 0.5 + 50.0) * 0.01);
    w->step_vec.x = w->step_vec.x * scale;
    w->step_vec.z = w->step_vec.z * scale;
    w->step_vec.y = w->step_vec.y * scale;
    return dir == 0 ? 12818 + spirit_step : dir + 12807;
}

// N64 0x800EE768: moving on the cage wall with the d-pad (up 0, down 1, along 2 / 3, those two
// swapped on side 2).
// - During a climb animation (12808-12810, 12814-12822): the step and slide, the attacks from below
//   (moving), and at its end the next step's animation (climb_counter reset when it changes).
// - Else the new step (walk_vector) with its spirit cost (5 for 12807 and 12818-12822, 3 for
//   12809 / 12810).
// - Without the d-pad: the idle hang on the wall (12804, 2 spirit at its end).
// - With spirit empty (meter_flags 0x01): the fall into the hang (12861, untagged; 0xC6 CageHang).
// - Hanging with the opponent getting down the wall at the same zone: the slide 6.0.
// - Kept in bounds (1.0); returns the walls' bits.
u16 walk_move(WrestlerCtx *ctx, u16 dpad) {
    Wrestler *w = ctx->self;
    if (dpad & 0xF00) {
        s32 base = (w->meter_flags & meter_flags::FinisherMode) ? 12814 : 12807;
        s32 dir = 0;
        if (dpad & 0x100) dir = 2;
        if (dpad & 0x200) dir = 3;
        if (dpad & 0x800) dir = 0;
        if (dpad & 0x400) dir = 1;
        if (w->ring_zone == ring_side::Near && dir >= 2)
            dir ^= 1;
        s32 anim = w->anim_id;
        bool climbing = (anim >= 12808 && anim < 12811) || (anim >= 12814 && anim < 12823);
        if (climbing) {
            wrestler_translate(w, &w->step_vec);
            wrestler_slide(w, 4.0f);
            turnbuckle_check(ctx, 1);
            if (w->anim_frames_left > 0)
                return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
            if (w->anim_id != base + dir)
                w->climb_counter = 0;
            wrestler_restart_anim(w, base + dir, 14);
        }
        wrestler_set_anim(w, walk_vector(w, dir), 14);
        wrestler_translate(w, &w->step_vec);
        wrestler_slide(w, 4.0f);
        w->climb_counter = 0;
        s32 anim_offset = (s16)(w->anim_id - 12807);
        if (anim_offset == 0 || (anim_offset >= 11 && anim_offset <= 15))
            wrestler_add_spirit(w, -5);
        else if (anim_offset == 2 || anim_offset == 3)
            wrestler_add_spirit(w, -3);
        if (w->meter_flags & meter_flags::SpiritEmpty) {
            wrestler_set_anim(w, 12861, 14);
            wrestler_set_state_now(w, state::CageHang);
        }
        return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    }
    w->climb_counter = 0;
    if (w->anim_id != 12804) {
        wrestler_translate(w, &w->step_vec);
        wrestler_slide(w, 4.0f);
        if (!(w->anim_frames_left > 0))
            wrestler_set_anim(w, 12804, 14);
        turnbuckle_check(ctx, 1);
        return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    }
    if (w->anim_frames_left == 1)
        wrestler_add_spirit(w, -2);
    if (w->meter_flags & meter_flags::SpiritEmpty) {
        wrestler_set_anim(w, 12861, 14);
        wrestler_set_state_now(w, state::CageHang);
        return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    }
    const Wrestler *o = ctx->rec_a;
    if (o->state == state::DropDown && w->joint_zone == o->joint_zone)
        wrestler_slide(w, 6.0f);
    turnbuckle_check(ctx, 0);
    return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
}

// N64 0x80131E08: moves the wrestler with the d-pad.
// - In world axes: toward the opponent at the fast speed and away at the normal one.
// - Diagonals by 0.7071, flag 4 by 0.125.
// - On the apron: along the apron line.
// - Flag 2: a walk anywhere but the apron also pushes off the others and picks the walk animation; with
//   no direction it picks the idle. The push with no direction, and moving on the apron, need no flag.
// - Returns the direction bits of the walls it was kept off (keep_in_bounds).
u16 walk_step(WrestlerCtx *ctx, u16 buttons, s32 flags) {
    Wrestler *w = ctx->self;
    if (w->location & location::CageWall)
        return walk_move(ctx, buttons);
    if (buttons & btn::DPad) {
        Vec3 step = {0.0f, 0.0f, 0.0f};
        f32 fast = walk_speed(w, 2);
        f32 normal = walk_speed(w, 3);
        if (w->location & location::OnApron) {
            // On the apron: walking along it holding the ropes (11794) with the d-pad along it, either way
            // (side_input_check), else standing holding the ropes (11745).
            if (buttons & btn::DUp) step.z = fast;
            if (buttons & btn::DRight) step.x = fast;
            if (buttons & btn::DDown) step.z = -fast;
            if (buttons & btn::DLeft) step.x = -fast;
            wrestler_translate(w, &step);
            s32 along = side_input_check(w, buttons);
            wrestler_set_anim(w, along ? 11794 : 11745, 2);
            w->bumped_slot = wrestler_slide(w, 4.0f);
            return keep_in_bounds_self(w, 1.0f, 0, 2);
        }
        const Wrestler *opp = ctx->rec_a;
        if (buttons & btn::DUp) step.z = w->point_120.z < opp->point_120.z ? fast : normal;
        if (buttons & btn::DRight) step.x = w->point_120.x < opp->point_120.x ? fast : normal;
        if (buttons & btn::DDown) step.z = opp->point_120.z < w->point_120.z ? -fast : -normal;
        if (buttons & btn::DLeft) step.x = opp->point_120.x < w->point_120.x ? -fast : -normal;
        s32 dir = dpad_dir8(buttons);
        if (!(dir & 1)) {
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
        if (flags & 4) {
            step.x = (f32)((f64)step.x * 0.125);
            step.z = (f32)((f64)step.z * 0.125);
        }
        if (w->pose_flags & pose_flags::PushingDazed) {
            // Pushing a dazed opponent (0x32): both move, at half the step.
            if (abs_i(angle_diff(w->facing, mem_s32(A_DPAD_ANGLES + 4 * dir))) < 257 && ctx->rec_a->state == state::Dazed) {
                step.x = (f32)((f64)step.x * 0.5);
                step.z = (f32)((f64)step.z * 0.5);
                wrestler_translate(w, &step);
                wrestler_translate(ctx->rec_a, &step);
                return keep_in_bounds_self(w, 1.0f, 0, 2);
            }
            w->pose_flags &= (u16)~pose_flags::PushingDazed;
            wrestler_translate(w, &step);
            wrestler_set_anim(w, anim_pick(ctx, 0, 0), 1);
            return keep_in_bounds_self(w, 1.0f, 0, 2);
        }
        s32 angle = vec_xz_angle(step.x, step.z);
        wrestler_translate(w, &step);
        if (!(flags & 2))
            return keep_in_bounds_self(w, 1.0f, 0, 2);
        w->bumped_slot = wrestler_slide(w, 4.0f);
        Wrestler *self = ctx->self;
        if (w->bumped_slot == self->opponent && ctx->rec_a->state == state::Dazed && !(self->weapon_flags & weapon_flags::HoldingWeapon)) {
            s32 to_opponent = angle_to(&self->point_120, &ctx->rec_a->point_120);
            if (abs_i(angle_diff(ctx->self->facing, to_opponent)) < 23 &&
                abs_i(angle_diff(ctx->self->facing, mem_s32(A_DPAD_ANGLES + 4 * dir))) < 257)
                ctx->self->pose_flags |= pose_flags::PushingDazed;
        }
        self = ctx->self;
        s32 anim = (self->pose_flags & pose_flags::PushingDazed) ? 11821 : anim_pick(ctx, 0, angle);
        wrestler_set_anim(ctx->self, anim, 3);
        self = ctx->self;
        if (!(self->contact_flags & contact_flags::UnderfootChecked) || self->anim_frame == 1) {
            object_underfoot(self);
            ctx->self->contact_flags |= contact_flags::UnderfootChecked;
        }
        return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    }

    // No direction: stand, still pushed off the others.
    w->pose_flags &= (u16)~pose_flags::PushingDazed;
    Wrestler *self = ctx->self;
    if (!((self->location & location::InRing) && (ctx->rec_a->location & location::CageWall)))
        ctx->self->bumped_slot = wrestler_slide(self, 4.0f);
    if (flags & 2) {
        self = ctx->self;
        if (self->location & location::OnApron)  // On the apron: standing holding the ropes (11745).
            wrestler_set_anim(self, 11745, 2);
        else if (!walk_anim_starting(self))
            wrestler_set_anim(ctx->self, anim_pick(ctx, 1, 0), 3);
    }
    return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
}

// N64 0x800EF66C: state 0xC6, hanging off the cage wall after being shaken or knocked loose.
// - Step 0, when the slip ends: the mash count and the escape time (kind 10), dangling tired (12862).
// - Step 1 (cage_flags 0x04, 2 spirit at the end of each loop):
//   - With spirit empty (meter_flags 0x01), or once the match has ended: the fall (0xC7).
//   - Otherwise the recovery by the presses pulls back up into the climb (12863, step 2), or with the
//     stay-down input held zeroes the escape time; the opponent's attacks from below (turnbuckle_check).
// - Step 2: the events.
void state_C6_cage_hang(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        if (w->anim_frames_left > 0)
            return;
        mash_count(w, 0, 0);
        w->escape = (s16)escape_time(w, nullptr, 10);
        wrestler_set_anim(w, 12862, 9);
        w->state_step++;
        return;
    case 1:
        w->cage_flags |= cage_flags::HangingOffCage;
        if (w->anim_frames_left == 1)
            wrestler_add_spirit(w, -2);
        if (!(w->meter_flags & meter_flags::SpiritEmpty)) {
            if (recover_tick(w, ctx->pressed)) {
                if (ctx->stick_pushed) {
                    w->escape = 0;
                } else {
                    wrestler_set_anim(w, 12863, 14);
                    w->state_step++;
                }
            }
            if (!(g_match_flags[1] & match_flags1::MatchOver)) {
                turnbuckle_check(ctx, 0);
                return;
            }
        }
        wrestler_set_state_now(w, state::CageFallOff);
        return;
    case 2:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800EF7D4: state 0xC7, falling off the cage wall.
// - Step 0: the let-go (12864).
// - Step 1, at its last frame: the drop (step_vec down 20, 12865, action_flags 0x01 only).
// - Step 2: the fall (bounds 4.0, the step, 3 more a frame) until point_120 is 100 up: on the floor
//   (pos.y 90), 12866.
// - Step 3: bounds and the events (0x265).
void state_C7_drop_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12864, 9);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left != 1)
            return;
        w->step_vec = {0.0f, -20.0f, 0.0f};
        wrestler_set_anim(w, 12865, 9);
        w->action_flags = action_flags::Busy;
        wrestler_set_step(w, 2);
        return;
    case 2:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        wrestler_translate(w, &w->step_vec);
        w->step_vec.y = (f32)((f64)w->step_vec.y + -3.0);
        if (!((f64)w->point_120.y <= 100.0))
            return;
        w->pos.y = 90.0f;
        wrestler_set_anim(w, 12866, 1);
        w->state_step++;
        return;
    case 3:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0x265);
        return;
    default:
        return;
    }
}

// N64 0x800EF258: state 0xC4, on top of the cage, trying to get over (0xC4 again with scratch_flags
// 0x01 after a first go; each set of animations is 4 on).
// - Step 0: the climb (12869).
// - Step 1, at its last frame: the straddle (12870) and the mash timer: 25-34 presses, 15-24 in
//   finisher mode (meter_flags 0x04).
// - Step 2 (cage_flags 0x08; once the match has ended the fall 0xC7):
//   - Each press of A, B, L or R (pressed & 0xC030) takes one off.
//   - Below 0 (no end_flags 0x1001, the opponent not on its way, 0xC5) over to the next state: 0xC5
//     from the second go, else 0xC4 anew with scratch_flags 0x01.
//   - Holding down with a press of C-up, or for 21 frames (climb_counter), climbs back down (12871,
//     step 3).
//   - 5 spirit a loop; with spirit empty (meter_flags 0x01) off the wall (turnbuckle_anim with cage_flags
//     0x08: 12872, 12876 on the second go; 0xC6).
// - Step 3: the events.
void state_C4_cage_climb(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    s32 anim_offset = (w->scratch_flags & 1) ? 4 : 0;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12869 + anim_offset, 14);
        w->state_step++;
        return;
    case 1: {
        if (w->anim_frames_left != 1)
            return;
        wrestler_set_anim(w, 12870 + anim_offset, 9);
        s32 presses = (w->meter_flags & meter_flags::FinisherMode) ? 20 : 30;
        w->aux_timer = (u16)(presses - 5 + rand_pool_next() % 10);
        w->climb_counter = 0;
        w->state_step++;
        return;
    }
    case 2:
        w->cage_flags |= cage_flags::AtopCage;
        if (g_match_flags[1] & match_flags1::MatchOver) {
            wrestler_set_state_now(w, state::CageFallOff);
        } else if ((s16)w->aux_timer < 0) {
            if ((w->end_flags & (end_flags::Out | end_flags::CageEscaped)) || ctx->rec_a->state == state::CageEscape)
                return;
            if (w->scratch_flags & 1) {
                wrestler_set_state(w, state::CageEscape);
                return;
            }
            wrestler_set_state(w, state::CageTopClimbOver);
            w->scratch_flags |= 1;
            return;
        } else if (ctx->pressed & (btn::A | btn::B | btn::L | btn::R)) {
            w->aux_timer = (u16)(w->aux_timer - 1);
        }
        if ((ctx->buttons & btn::DDown) && (ctx->pressed & btn::CUp)) {
            wrestler_set_anim(w, 12871 + anim_offset, 14);
            w->state_step++;
            return;
        }
        if (ctx->buttons & btn::DDown) {
            w->climb_counter = (u16)(w->climb_counter + 1);
            if ((s16)w->climb_counter >= 21) {
                wrestler_set_anim(w, 12871 + anim_offset, 14);
                w->state_step++;
                return;
            }
        } else {
            w->climb_counter = 0;
        }
        if (w->anim_frames_left == 1)
            wrestler_add_spirit(w, -5);
        if (w->meter_flags & meter_flags::SpiritEmpty) {
            wrestler_set_anim(w, turnbuckle_anim(w), 14);
            wrestler_set_state_now(w, state::CageHang);
        }
        return;
    case 3:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800EF4E0: state 0xC5, over the top and out: the win.
// - Step 0: climbing over the top and down the far side (12811).
// - Step 1, at its last frame: the opponent gets end_flags 0x1000 and is paired with w, w faces its
//   side's angle and drops (step_vec down 2.61, 12815).
// - Step 2: down (12815 looping) until below 218, then climbing off the cage (12806).
// - Step 3, at its end: on the floor (location 0x04, pos.y 0, then 0x30 SettleAfterAnimation).
void state_C5_cage_escape(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12811, 9);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left != 1)
            return;
        host_sfx(1);
        ctx->rec_a->end_flags |= end_flags::CageEscaped;
        ctx->rec_a->pair_other = ctx->slot;
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)w->ring_zone);
        w->step_vec = {0.0f, -2.61f, 0.0f};
        wrestler_set_anim(w, 12815, 9);
        w->state_step++;
        return;
    case 2:
        if (w->anim_frames_left == 1) {
            wrestler_restart_anim(w, 12815, 8);
            return;
        }
        wrestler_translate(w, &w->step_vec);
        if (!((f64)w->pos.y < 218.0))
            return;
        wrestler_set_anim(w, 12806, 14);
        w->state_step++;
        return;
    case 3:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w->location = location::OnFloor;
        w->pos.y = 0.0f;
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}


// N64 0x800EFDB4: state 0xCD, yanking the opponent off the cage: step 0 the slide behind it
// (pair_scripted_place) with 12850; step 1 the slide; step 2 following it (pair_follow 4.0), the events.
void state_CD_cage_yank(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        pair_scripted_place(w, ctx->rec_a);
        wrestler_set_anim(w, 12850, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(ctx->self, nullptr))
            w->state_step++;
        return;
    case 2:
        pair_follow(w, ctx->rec_a, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800EFE90: state 0xCE, yanked off the cage.
// - Step 0: 12851, 12 frames to a height of 308, the side's bounds.
// - Step 1: easing up to 308; past the player's pair frame in the ring (location 0x01, bounds 4.0);
//   the events (0x266).
void state_CE_cage_yanked(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12851, 14);
        w->aux_timer = 12;
        w->bounds_override = (w->ring_zone & 1) ? A_WALLSET_Z230 : A_WALLSET_X230;
        w->state_step++;
        return;
    case 1:
        if ((s16)w->aux_timer > 0) {
            w->pos.y = (f32)((f64)w->pos.y + (308.0 - (f64)w->pos.y) / (f64)(s16)w->aux_timer);
            w->aux_timer = (u16)(w->aux_timer - 1);
        }
        if (w->anim_player.pair_free_frame < w->anim_frame) {
            w->location = location::InRing;
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        }
        move_event(ctx, 0x266);
        return;
    default:
        return;
    }
}

}  // namespace nm
