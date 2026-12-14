// rv_tag.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_tag.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800A5EA8: handler of state 0x7E: only calls its body, state_7E_illegal_man_return_body.
// No Mercy: state_92_illegal_return (0x8011F8D8). No Mercy's table points at the body itself; here the
// handler is a wrapper around it.
void state_7E_illegal_man_return() {
    state_7E_illegal_man_return_body();
}

// N64 0x800A5EC4: handler of state 0x7F: only calls its body, state_7F_tag_received_body (0x800DA158).
// No Mercy: state_93_tag_received (0x8013874C). No Mercy's table points at the body itself; here the
// handler is a wrapper around it.
void state_7F_tag_received() {
    state_7F_tag_received_body();
}

// N64 0x800A5EFC: handler of state 0x81: only calls its body, state_81_apron_partner_waiting_body (0x800D9F04).
// No Mercy: state_95_apron_partner (0x80138588). No Mercy's table points at the body itself; here the
// handler is a wrapper around it.
void state_81_apron_partner_waiting() {
    state_81_apron_partner_waiting_body();
}

// N64 0x800A7328: moves the whole wrestler (wrestler_translate) so that pos meets point_120.
// No Mercy: wrestler_move_pos_to_pelvis (0x800EBBB4). The difference's y is not zeroed, but
// wrestler_translate reads only x and z, so the result is the same.
void wrestler_move_pos_to_pelvis(Wrestler *w) {
    Vec3 offset;  // sp+16
    vec_sub(&w->pos, &w->point_120, &offset);  // offset = point_120 - pos (x, z and y)
    wrestler_translate(w, &offset);
}

// N64 0x800C1DCC: a tag partner who may not act walks back to its own side (states 0x7E); as soon as it
// may act, back to standing (0x01). The word at +0x40 is cleared and health / spirit tick each frame.
// No Mercy: state_92_illegal_return (0x8011F8D8).
// - Adds health_regen(w, 1) and wrestler_spirit_tick(w, opp, 1).
// - In the ring the walk is aimed at aim_at_side_point (side 0 for team flags_hi 0x02, else 2), the
//   animation is anim_pick, keep_in_bounds_self's result is not tested and the stop is decided by
//   nearest_corner(w, null, 3) == the side (no wall-zone test); the ring zone of point_120 is stored in
//   dir before 0x60.
// - On the apron (flags_lo 0x80) dir = ring_zone, then 0x60.
// - On the floor (flags_lo 0x100) the targets are 170 / 528 (not 180 / 530), the zone is of pos (not
//   ring_zone), no path segments, the arrival goes to 0x61 with dir = that zone, and the walk is turn +
//   step_vec + slide (no walk_to_angle, no wall stop).
// Steps:
// - May act: 0x01.
// - +0x40 = 0; health_regen(w, 1); spirit_update(w, opponent, 1).
// - In the ring (flags_lo 0x40): base animation (mode 3); zone = ring zone of point_120; the side 0 (team
//   0x02) or 2, aimed 170 angle units off it (sign by team and zone 0 / 3); step_vec from walk_speed;
//   turn toward the side point (341); slide; keep in bounds; at the side: dir = zone, 0x60, weapon flags
//   cleared.
// - On the apron (flags_lo 0x80): dir = ring_zone, 0x60.
// - On the floor (flags_lo 0x100): base animation (mode 3); zone = ring zone of pos; a target by team and
//   zone; within 10 (and not flags_lo 0x8000): dir = zone, 0x61; else turn toward it, step, slide, keep
//   in bounds.
void state_7E_illegal_man_return_body() {
    if (wrestler_may_act(g_cur_wrestler)) {
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    }
    wf<u16>(g_cur_wrestler, 0x40) = 0;  // No Mercy's down_count
    health_regen(g_cur_wrestler, 1);
    spirit_update(g_cur_wrestler, g_cur_opponent, 1);
    if (g_cur_wrestler->flags_lo & flags_lo::InRing) {  // in the ring
        // The third argument is the word at 0x800F9B0C passed in a2 (an f32 there; see rv_down.cpp).
        wrestler_set_anim(g_cur_wrestler, anim_pick(g_cur_wrestler, 0, (s32)mem_u32(A_OPP_DISTANCE)), 3);
        s32 zone = ring_zone_of(&g_cur_wrestler->point_120);
        s16 side;
        s32 aim_offset;
        bool zone_0_or_3 = (s16)zone == 0 || (s16)zone == 3;
        if (g_cur_wrestler->flags_hi & flags_hi::TeamA) {  // team
            side = ring_side::Far;
            aim_offset = zone_0_or_3 ? -170 : 170;
        } else {
            side = ring_side::Near;
            aim_offset = zone_0_or_3 ? 170 : -170;
        }
        s32 heading = angle_add(aim_at_side_point(g_cur_wrestler, side), aim_offset);
        f32 speed = walk_speed(g_cur_wrestler, nullptr, 0);
        vec_from_angle(heading, speed, &g_cur_wrestler->step_vec);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        wrestler_turn_toward(g_cur_wrestler, aim_at_side_point(g_cur_wrestler, side), 341, 0ull);
        wrestler_slide_b(g_cur_wrestler, 2.0f);
        keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);  // result not used
        if ((s16)nearest_corner(g_cur_wrestler, nullptr, 3) != side)
            return;
        g_cur_wrestler->dir = (s16)zone;
        wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // 0x60: out of the ring to the apron
        weapon_release(g_cur_wrestler);
        return;
    }
    if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {  // on the apron
        g_cur_wrestler->dir = g_cur_wrestler->ring_zone;
        wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // 0x60
        return;
    }
    if (!(g_cur_wrestler->flags_lo & flags_lo::OnFloor))  // not on the floor
        return;
    wrestler_set_anim(g_cur_wrestler, anim_pick(g_cur_wrestler, 0, (s32)mem_u32(A_OPP_DISTANCE)), 3);
    s32 zone = ring_zone_of(&g_cur_wrestler->pos);
    Vec3 target;  // sp+24; y (sp+28) is never written: vec_xz_dist_angle reads x and z only
    target.y = 0.0f;
    if (g_cur_wrestler->flags_hi & flags_hi::TeamA) {  // team
        switch ((s16)zone) {
        case ring_side::Far: target.x = 170.0f; target.z = 310.0f; break;
        case ring_side::Right: target.x = 310.0f; target.z = 170.0f; break;
        case ring_side::Near: target.x = 528.0f; target.z = -310.0f; break;
        case ring_side::Left: target.x = -310.0f; target.z = 528.0f; break;
        default:
            // Not reached: ring_zone_of masks with 3. The original would go on with x / z unwritten.
            RV_UNDECOMPILED("state_7E_illegal_man_return_body: a floor zone outside 0-3");
        }
    } else {
        switch ((s16)zone) {
        case ring_side::Far: target.x = -528.0f; target.z = 310.0f; break;
        case ring_side::Right: target.x = 310.0f; target.z = -528.0f; break;
        case ring_side::Near: target.x = -170.0f; target.z = -310.0f; break;
        case ring_side::Left: target.x = -310.0f; target.z = -170.0f; break;
        default:
            RV_UNDECOMPILED("state_7E_illegal_man_return_body: a floor zone outside 0-3");
        }
    }
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // sp+40: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&g_cur_wrestler->point_120, &target, &toward);
    if (!(g_cur_wrestler->flags_lo & flags_lo::Out) && (f64)toward.distance < 10.0) {  // f64 at 0x800E5910
        g_cur_wrestler->dir = (s16)zone;
        wrestler_set_state_now(g_cur_wrestler, state::ClimbOnto);  // 0x61: up onto the apron
        return;
    }
    f32 speed = walk_speed(g_cur_wrestler, nullptr, 0);
    wrestler_turn_toward(g_cur_wrestler, toward.angle, 341, 0ull);
    vec_from_angle(toward.angle, speed, &g_cur_wrestler->step_vec);
    wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
    wrestler_slide_b(g_cur_wrestler, 2.0f);
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
}

// N64 0x800D2670: wrestler_push_apart(w, scale, 0, -1, 2); returns its result as a signed byte.
// No Mercy: wrestler_slide_b (0x8012C0A0). No `other` argument (Revenge's wrestler_push_apart has none);
// otherwise no difference found.
s8 wrestler_slide_b(Wrestler *w, f32 scale) {
    return wrestler_push_apart(w, scale, 0, -1, 2);
}

// N64 0x800D7E80: places a wrestler for a scripted paired animation against `other`, by its state: sets
// step_vec (x, z) to cover the way to a target in `frames` frames, count_timer = frames and turn_step to
// reach the facing `face` in that time (pair_slide_step then plays it out).
// No Mercy: pair_scripted_place (0x80134420). Built differently:
// - One switch on the state (states 0x0A-0x86), every case setting a target (directly or as base + offset
//   turned by an angle), a facing and a frame count, then one shared tail.
// - No place_from_zone (the wall places are fixed coordinates by dir).
// - The d-pad for 0x0D / 0x0F is read per slot from 0x800FAF8E (no argument), and the frame count of
//   0x0D / 0x0F is anim_player[4].
// - Most states and constants differ.
// Tail: wrestler_move_pos_to_pelvis; target = base + offset turned by `along` (when an offset is used);
//   step_vec = (target - pos) / frames in x and z; turn_step = angle_diff(face, facing) / frames;
//   count_timer = frames.
void pair_scripted_place(Wrestler *w, Wrestler *other) {
    // The original never writes the y of these three (sp+20, sp+36, sp+52); point_at_offset and vec_xz_step
    // read x and z only.
    Vec3 base = {0.0f, 0.0f, 0.0f};    // sp+16
    Vec3 offset = {0.0f, 0.0f, 0.0f};  // sp+32
    Vec3 target = {0.0f, 0.0f, 0.0f};  // sp+48
    s32 face = 0;                      // s2
    s32 along = 0;                     // s4
    s32 frames = 0;                    // s3
    bool use_offset = true;            // s5
    bool offset_z_set = true;
    bool target_set = true;
    switch (w->state) {
    case state::TurnbucklePerch:               // 0x0A
    case state::AerialAttackAtDownedOpponent:  // 0x66
    case state::CatchFlyerAttacker:            // 0x7B
        // At its corner (0x800E3C50: corner x / z by dir), out along the corner's inward angle (0x800E3CC0),
        // facing out (0x800E3CB0): 73.54 in 8 frames (0x0A), 70.71 in 7 (0x66), 91.92 in 10 (0x7B).
        offset.x = 0.0f;
        offset.z = w->state == state::TurnbucklePerch ? 73.5391083f
              : (w->state == state::AerialAttackAtDownedOpponent ? 70.7106781f : 91.9238815f);
        base.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)w->dir);
        base.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)w->dir);
        frames = w->state == state::TurnbucklePerch ? 8 : (w->state == state::AerialAttackAtDownedOpponent ? 7 : 10);
        face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);   // the corner's outward angle
        along = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the corner's inward angle
        break;
    case state::CatchFlyerDefender: {  // 0x7C
        // Just inside the corner (other's flags78 0x40: 229.15, facing 0x800E3CB0) or outside it (230.85,
        // facing 0x800E3CC0), in 6 frames.
        use_offset = false;
        frames = 6;
        f32 dist;
        if (other->flags78 & flags78::Rear) {
            face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);
            dist = 229.149994f;
        } else {
            face = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
            dist = 230.850006f;
        }
        switch (w->dir) {
        case ring_corner::FarRight: target.x = dist; target.z = dist; break;
        case ring_corner::NearRight: target.x = dist; target.z = -dist; break;
        case ring_corner::NearLeft: target.x = -dist; target.z = -dist; break;
        case ring_corner::FarLeft: target.x = -dist; target.z = dist; break;
        default: target_set = false; break;  // the original goes on with target x / z unwritten
        }
        break;
    }
    case state::CatchWhippedRunnerDefender:  // 0x50
    case state::StrikeExchangeAttacker:      // 0x4B
    case state::StrikeCounterDefender:       // 0x59
    case state::WeaponTakeAwayAttacker:      // 0x5A
    case state::CornerPullDownAttacker:      // 0x34
        // In front of the other (point_120 for 0x50 / 0x4B / 0x5A, pos for 0x59 / 0x34), along its facing,
        // facing it: 80 (0x50), 130 (0x4B), 100 (0x59 / 0x5A) in 6 frames; 40 in 8 (0x34).
        offset.x = 0.0f;
        if (w->state == state::CatchWhippedRunnerDefender) {
            offset.z = 80.0f;
        } else if (w->state == state::StrikeExchangeAttacker) {
            offset.z = 130.0f;
        } else if (w->state == state::CornerPullDownAttacker) {
            offset.z = 40.0f;
        } else {
            offset.z = 100.0f;
        }
        if (w->state == state::StrikeCounterDefender || w->state == state::CornerPullDownAttacker) {
            base.x = other->pos.x;
            base.z = other->pos.z;
        } else {
            base.x = other->point_120.x;
            base.z = other->point_120.z;
        }
        frames = w->state == state::CornerPullDownAttacker ? 8 : 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::StrikeExchangeDefender:  // 0x4C
        // In front of the other's point_120 along its facing, facing it, in 6 frames; the distance by the
        // move's byte +0x17 (move_params[0x17]): 153-166 100, 1-58 73.5, 61-69 53.5.
        offset.x = 0.0f;
        offset_z_set = false;
        if ((u8)(w->move_params[0x17] + 103) < 14) {
            offset.z = 100.0f;
            offset_z_set = true;
        }
        if (w->move_params[0x17] != 0 && w->move_params[0x17] < 59) {
            offset.z = 73.5f;
            offset_z_set = true;
        }
        if ((u32)(w->move_params[0x17] - 61) < 9) {
            offset.z = 53.5f;
            offset_z_set = true;
        }
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::CrowdWeaponGrab: {  // 0x7D
        // dir without bit 0x2000 picks the side; facing the side's angle (0x800E3C90); 6 frames. With 0x2000:
        // x to +-119 for sides 1 / 3; else to the barrier line +-473 (z for sides 0 / 2, x for 1 / 3).
        s16 side = (s16)((u16)w->dir & 0xDFFF);
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side);  // the side's angle
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = false;
        frames = 6;
        if ((u16)w->dir & 0x2000) {
            if (side == ring_side::Right)
                target.x = 119.0f;
            else if (side == ring_side::Left)
                target.x = -119.0f;
        } else {
            switch (side) {
            case ring_side::Far: target.z = 473.0f; break;
            case ring_side::Right: target.x = 473.0f; break;
            case ring_side::Near: target.z = -473.0f; break;
            case ring_side::Left: target.x = -473.0f; break;
            default: break;
            }
        }
        break;
    }
    case state::RopeTaunt:           // 0x64
    case state::ApronMove:           // 0x65
    case state::DropDown:            // 0x60
    case state::KnockedOverTopRope:  // 0x62
    case state::ClimbOnto:           // 0x61
    case state::RunOffOrOntoEdge: {  // 0x86
        // To a line along side dir, staying where it is along the side: 183 (0x64) / 180 (0x65) in 7 frames,
        // 173 (0x60) / 174 (0x62) / 335 (0x61) / 150 in the ring or -335 outside it (0x86) in 6. Facing the
        // side's angle (0x800E3C90), or its inward angle (0x800E3CA0) for 0x61 and for 0x62 without
        // hit_flags 0x1000.
        f32 line;
        if (w->state == state::ClimbOnto || (w->state == state::KnockedOverTopRope && !(w->hit_flags & hit_flags::FromBehind)))
            face = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the side's inward angle
        else
            face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);  // the side's angle
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = false;
        frames = (w->state == state::RopeTaunt || w->state == state::ApronMove) ? 7 : 6;
        if (w->state == state::RopeTaunt)
            line = 183.0f;
        else if (w->state == state::ApronMove)
            line = 180.0f;
        else if (w->state == state::DropDown)
            line = 173.0f;
        else if (w->state == state::KnockedOverTopRope)
            line = 174.0f;
        else if (w->state == state::ClimbOnto)
            line = 335.0f;
        else if (w->flags_lo & flags_lo::InRing)  // 0x86 in the ring
            line = 150.0f;
        else
            line = -335.0f;
        switch (w->dir) {
        case ring_side::Far: target.z = line; break;
        case ring_side::Right: target.x = line; break;
        case ring_side::Near: target.z = -line; break;
        case ring_side::Left: target.x = -line; break;
        default: break;
        }
        break;
    }
    case state::RopesLockupPushFromRingAttacker:     // 0x0D
    case state::RopesLockupPushFromApronAttacker: {  // 0x0F
        // Across the ropes: stays put but for the d-pad (u16 per slot at 0x800FAF8E) along side dir, kept
        // within 125 of the middle; facing unchanged; frames = anim_player[4].
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        frames = w->anim_player[4];
        face = w->facing;
        use_offset = false;
        // The original does not check the slot.
        u16 dpad = mem_u16(A_DPAD_WORD + 2u * (u32)(s32)(s8)w->slot);
        if (w->dir == ring_side::Far || w->dir == ring_side::Near) {
            if ((dpad & btn::DLeft) && (f64)w->point_120.x < -125.0)  // f64 at 0x800E6FC8
                target.x = -125.0f;
            dpad = mem_u16(A_DPAD_WORD + 2u * (u32)(s32)(s8)w->slot);
            if ((dpad & btn::DRight) && 125.0 < (f64)w->point_120.x)  // f64 at 0x800E6FD0
                target.x = 125.0f;
        } else if (w->dir == ring_side::Right || w->dir == ring_side::Left) {
            if ((dpad & btn::DDown) && (f64)w->point_120.z < -125.0)  // f64 at 0x800E6FD8
                target.z = -125.0f;
            dpad = mem_u16(A_DPAD_WORD + 2u * (u32)(s32)(s8)w->slot);
            if ((dpad & btn::DUp) && 125.0 < (f64)w->point_120.z)  // f64 at 0x800E6FE0
                target.z = 125.0f;
        }
        break;
    }
    case state::TagOut:  // 0x80
        // 80 from the partner's point_120 in 8 frames: before step 2 along its side's inward angle
        // (0x800E3CA0 by its ring_zone), facing the other way; from step 2 at its corner (by its dir,
        // along 0x800E3CC0, facing 0x800E3CB0).
        offset.x = 0.0f;
        offset.z = 80.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 8;
        if (w->state_step < 2) {
            face = angle_add(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)other->ring_zone), 2048);
            along = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)other->ring_zone);
        } else {
            face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)other->dir);
            along = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)other->dir);
        }
        break;
    case state::RearLiftDefender:  // 0x73
        // 73 in front of the other's pos along its facing, facing as it does, in 6 frames.
        offset.x = 0.0f;
        offset.z = 73.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        face = other->facing;
        frames = 6;
        along = face;
        break;
    case state::CornerTaunt:  // 0x18
        // At its corner, 73.54 out along the inward angle in 8 frames, facing the corner (inward angle)
        // when the move flags have 0x18, else out of it.
        offset.x = 0.0f;
        offset.z = 73.5391083f;
        base.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)w->dir);
        base.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)w->dir);
        along = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
        frames = 8;
        if (w->move & 0x18)
            face = along;
        else
            face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);
        break;
    case state::CaughtLegHolder:  // 0x5D
        // On the spot, turning to face the other, in 6 frames.
        use_offset = false;
        frames = 6;
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        face = angle_to(&w->point_120, &other->point_120);
        break;
    case state::CaughtLegHeld:  // 0x5E
        // 100 from the other's pos, on the line from the other to w, facing the other, in 6 frames.
        offset.x = 0.0f;
        offset.z = 100.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 6;
        along = angle_to(&other->point_120, &w->point_120);
        face = angle_add(along, 2048);
        break;
    default:
        // States outside the table (and the table's empty entries) go straight to the tail with s2 / s3 / s4
        // and the stack records unset: the caller's values, which the decomp cannot reproduce.
        RV_UNDECOMPILED("pair_scripted_place: a state with no placement");
    }
    if (!offset_z_set)
        RV_UNDECOMPILED("pair_scripted_place: state 0x4C with move_params[0x17] outside the three ranges (offset z unset)");
    if (!target_set)
        RV_UNDECOMPILED("pair_scripted_place: state 0x7C with dir outside 0-3 (target unset)");
    wrestler_move_pos_to_pelvis(w);
    if (use_offset)
        point_at_offset(&base, &offset, along, &target);
    vec_xz_step(&w->pos, &target, (s16)frames, &w->step_vec);
    s32 turn = angle_diff(face, w->facing);
    w->turn_step = RV_DIV(turn, (s16)frames);  // zero frames: the original traps (break 7), as RV_DIV does
    w->count_timer = (u16)frames;
}

// N64 0x800D8D74: one step of the slide pair_scripted_place set up: while count_timer runs, moves the
// wrestler (and `other`, when given) by step_vec and turns by turn_step; then counts down. Returns 1 once
// the count has run out.
// No Mercy: pair_slide_step (0x801356A4). No difference found.
s32 pair_slide_step(Wrestler *w, Wrestler *other) {
    if ((s16)w->count_timer > 0) {  // lh
        wrestler_translate(w, &w->step_vec);
        if (other)
            wrestler_translate(other, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
    }
    w->count_timer = (u16)(w->count_timer - 1);
    return (s16)w->count_timer < 1 ? 1 : 0;
}

// N64 0x800D9568: the illegal man of a tag match going back to his apron (0x81).
// - Standing (state 1), in a tag match (type 0x200) without rule 0x40: when apron_side_ok says so.
// - Otherwise, in a tag match: not the legal man (flags_lo 0x200), on his team's side (dir 0 for team
//   flags_hi 0x02, else 2), at step 2.
// No Mercy: illegal_man_leave (0x801380F8). No difference found beyond the numbers.
s32 illegal_man_leave(Wrestler *w) {
    if (w->state == state::Standing) {
        // lhu of the upper halves of g_match_type / g_match_rules.
        if (!((u16)(g_match_type >> 16) & (match_type::Tag >> 16)))  // tag match
            return 0;
        if ((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16))
            return 0;
        if (!apron_side_ok(w))
            return 0;
        wrestler_set_state_now(w, state::ApronPartnerWaiting);  // 0x81: the partner on the apron
        return 1;
    }
    if (!((u16)(g_match_type >> 16) & (match_type::Tag >> 16)))
        return 0;
    if (w->flags_lo & flags_lo::Legal)  // legal man
        return 0;
    if (w->flags_hi & flags_hi::TeamA) {  // team
        if (w->dir != ring_side::Far)
            return 0;
    } else {
        if (w->dir != ring_side::Near)
            return 0;
    }
    wrestler_set_state_now(w, state::ApronPartnerWaiting);  // 0x81
    w->state_step = 2;
    return 1;
}

// N64 0x800D96A0: whether an illegal man may stay in the ring.
// - Always outside a tag match (type 0x200), under rule 0x40, for the legal man (flags_lo 0x200), or while
//   partner_flags[0] has 0x6000.
// - Otherwise only while some wrestler in play (+0x02 not -1), not flags_lo 0x8000, not legal, in the ring
//   (flags_lo 0x40), has flags_hi 0x200000.
// No Mercy: may_stay_inside (0x80138C54). The loop's last test is one bit (flags_hi 0x200000); No Mercy
// tests idle_flags 0x04 and not 0x02.
u8 may_stay_inside(const Wrestler *w) {
    // lhu of the upper halves of g_match_type / g_match_rules.
    if (!((u16)(g_match_type >> 16) & (match_type::Tag >> 16)))
        return 1;
    if ((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16))
        return 1;
    if (w->flags_lo & flags_lo::Legal)
        return 1;
    if (w->partner_flags[0] & flags_hi::InHold)
        return 1;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        if (other->flags_lo & flags_lo::Out)
            continue;
        if (other->flags_lo & flags_lo::Legal)
            continue;
        if (!(other->flags_lo & flags_lo::InRing))
            continue;
        if (other->flags_hi & flags_hi::TaggedOut)
            return 1;
    }
    return 0;
}

// N64 0x800D9814: whether a wrestler is where a tag can be made from:
// - In the ring (flags_lo 0x40): perched on its own team's corner (state 0x0A, dir 0 for team flags_lo
//   0x02, else 2).
// - On the apron (flags_lo 0x80): in its own team's quarter (team 0x02: x and z of point_120 both above
//   20; the other: both below -20).
// No Mercy: apron_side_ok (0x801381E0). The position read is +0x6C / +0x74 (point_120), not pos
// (+0x4C); the flag bits live in flags_lo. Otherwise no difference found.
s32 apron_side_ok(const Wrestler *w) {
    if (w->flags_lo & flags_lo::InRing) {  // in the ring
        s16 own_dir = (w->flags_lo & 0x02) ? 0 : 2;
        if (w->state == state::TurnbucklePerch && w->dir == own_dir)  // 0x0A
            return 1;
    }
    if (!(w->flags_lo & flags_lo::OnApron))  // not on the apron
        return 0;
    if (w->flags_lo & 0x02) {
        if (!((f64)w->point_120.x > 20.0))
            return 0;
        return (f64)w->point_120.z > 20.0;
    }
    if (!((f64)w->point_120.x < -20.0))
        return 0;
    return (f64)w->point_120.z < -20.0;
}

// N64 0x800D9E1C: the tag: the legal man (flags_lo 0x200) goes to 0x80 (tagging out), the other to
// 0x7F (taking the tag), both get flags_hi 0x10, b gets flags_lo 0x20000000; `at_step2` (its low 16
// bits) starts both at step 2 (the tag made from the corner, which skips the reach-out).
// No Mercy: tag_exchange (0x801384E4). States 0x80 / 0x7F here (No Mercy 0x94 / 0x93); only the low
// 16 bits of at_step2 are tested. Otherwise no difference found.
void tag_exchange(Wrestler *a, Wrestler *b, s16 at_step2) {
    wrestler_set_state(a, (a->flags_lo & flags_lo::Legal) ? state::TagOut : state::TagReceived);  // 0x80 / 0x7F
    a->flags_hi |= flags_hi::Busy;
    wrestler_set_state(b, (a->flags_lo & flags_lo::Legal) ? state::TagReceived : state::TagOut);  // the other way round
    b->flags_hi |= flags_hi::Busy;
    b->flags_lo |= flags_lo::Updated;
    if (at_step2 != 0) {
        a->state_step = 2;
        b->state_step = 2;
    }
}

// N64 0x800D9F04: the partner on the apron: tag_reach_flags_update every frame.
// No Mercy: state_95_apron_partner (0x80138588).
// - Step 1: C-up (pressed 0x08) with the partner in a hold (partner_flags[0] 0x6000) goes to 0x01
//   without No Mercy's "no partner save" test; otherwise, instead of move_event, at the end of the
//   animation anim_end_apply then state 0x2B.
// - Step 3 ends at step 4 (No Mercy 3) with anim 3859.
// - Animation ids are Revenge's (4255-4258).
// Steps:
// - Step 0: 4255 (4256 when the partner has flags_lo 0x400000, down), mode 2.
// - Step 1: C-up while the partner is in a hold steps back to 0x01 (to break it up); else at the
//   end of the animation, the last frame applied and state 0x2B.
// - Step 2: a taunt balancing on the ledge (4257; 4258 when facing 90 degrees or more off the
//   corner's direction, table 0x800E3CC0), mode 1.
// - Step 3: flags_hi 0x400000 each frame, count_timer counts up, R (pressed 0x10) sets flags_lo
//   0x1000000, and at the end it squats on the corner (3859, state 0x0A at step 4).
void state_81_apron_partner_waiting_body() {
    tag_reach_flags_update(g_cur_wrestler);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 partner_slot = w->partner;
        // the original does not check
        if ((u32)partner_slot >= 4) RV_UNDECOMPILED("state_81_apron_partner_waiting_body: partner slot out of range");
        wrestler_set_anim(g_cur_wrestler, (g_wrestlers[partner_slot].flags_lo & flags_lo::Down) ? 4256 : 4255, 2);
        g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if ((g_cur_pressed & btn::CUp) && (w->partner_flags[0] & flags_hi::InHold)) {  // C-up, partner in a hold
            wrestler_set_state_now(w, state::Standing);
            return;
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B
        return;
    case 2: {
        // The direction into the ring from each corner (s32 per dir at 0x800E3CC0; No Mercy's
        // A_CORNER_IN_ANGLES).
        s32 angle_off = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir), w->facing));
        wrestler_set_anim(g_cur_wrestler, (angle_off < 1024) ? 4257 : 4258, 1);
        g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        w->count_timer = (u16)(w->count_timer + 1);
        w->flags_hi |= flags_hi::AtCornerPost;
        if (g_cur_pressed & btn::R)  // R
            w->flags_lo |= flags_lo::MoveReversal;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_anim(g_cur_wrestler, 3859, 1);
        wrestler_set_state_now(g_cur_wrestler, state::TurnbucklePerch);  // 0x0A
        g_cur_wrestler->state_step = 4;
        return;
    default:
        return;
    }
}

// N64 0x800DA158: taking the tag (0x7F, from tag_exchange).
// No Mercy: state_93_tag_received (0x8013874C).
// - Step 0 drops the weapon by weapon_flags_clear (No Mercy weapon_release).
// - Step 1 waits for the end of the animation, then tag_in, wrestler_apply_anim_frame and state 0x2B
//   (No Mercy move_event, tag_in when it fires).
// - Step 3 ends at step 4 with 3859 (No Mercy 3, 12092).
// - Animation ids are Revenge's (4233, 4259 / 4260).
// Steps:
// - Step 0: placed on the apron line (apron_line_pos), facing into the ring from its side (table
//   0x800E3CA0 by ring_zone), the reach 4233 (mode 2), weapon flags cleared.
// - Step 1: at the end of the animation, tag_in, the last frame applied, state 0x2B.
// - Step 2 (a tag from the corner): 4259, or 4260 when facing 90 degrees or more off the corner's
//   direction (mode 2), weapon flags cleared.
// - Step 3, at the end: tag_in, then squatting on the corner (3859, state 0x0A at step 4,
//   count_timer 0).
void state_7F_tag_received_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        apron_line_pos(w);
        // The facing into the ring from each side (s32 per side at 0x800E3CA0; No Mercy's
        // A_SIDE_IN_ANGLES).
        g_cur_wrestler->facing = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)g_cur_wrestler->ring_zone);
        wrestler_set_anim(g_cur_wrestler, 4233, 2);
        weapon_release(g_cur_wrestler);
        g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        tag_in(w);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B
        return;
    case 2: {
        // The direction into the ring from each corner (s32 per dir at 0x800E3CC0).
        s32 angle_off = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir), w->facing));
        wrestler_set_anim(g_cur_wrestler, (angle_off < 1024) ? 4259 : 4260, 2);
        weapon_release(g_cur_wrestler);
        g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        tag_in(w);
        wrestler_set_anim(g_cur_wrestler, 3859, 2);
        wrestler_set_state_now(g_cur_wrestler, state::TurnbucklePerch);  // 0x0A
        g_cur_wrestler->state_step = 4;
        g_cur_wrestler->count_timer = 0;
        return;
    default:
        return;
    }
}

// N64 0x800DA3D8: the tagged-in partner becomes the legal man.
// - flags_lo 0x200 moves to it from the partner (who gets flags_hi 0x200000); the per-slot tables
//   0x800F9848 (health when tagged in) and 0x800F9850 (frames since tagged in) take its health and 0.
// - flags_lo 0x04 moves to the partner when the two differ in it.
// - Then the opponent is re-picked (slot ^ 2, or slot ^ 3 when that one is empty or not legal) and
//   both opponents (when present) now work on this wrestler.
// No Mercy: tag_in (0x80138994). The tag health / timer are global per-slot tables here (No Mercy
// +0xDE / +0xDC on the record), written health first; the empty-slot test reads +0x02. Otherwise no
// difference found.
void tag_in(Wrestler *w) {
    w->flags_lo |= flags_lo::Legal;  // legal man
    s32 partner_slot = w->partner;
    if ((u32)partner_slot >= 4) RV_UNDECOMPILED("tag_in: partner slot out of range");  // the original does not check
    Wrestler *partner = &g_wrestlers[partner_slot];
    partner->flags_lo &= ~flags_lo::Legal;
    partner->flags_hi |= flags_hi::TaggedOut;
    // 0x800F9848 / 0x800F9850: per-slot s16, the health when tagged in and the frames since (No
    // Mercy's tag_health / tag_state). The slot is read as a signed byte.
    mem_w16(A_TAG_HEALTH + 2 * (s32)(s8)w->slot, (u16)w->health);
    mem_w16(A_TAG_TIMER + 2 * (s32)(s8)w->slot, 0);
    if ((w->flags_lo & flags_lo::CpuControlled) != (partner->flags_lo & flags_lo::CpuControlled)) {
        w->flags_lo &= ~flags_lo::CpuControlled;
        partner->flags_lo |= flags_lo::CpuControlled;
    }
    u8 slot = w->slot;
    w->opponent = (s8)(slot ^ 2);
    s32 opponent_slot = (s8)(slot ^ 2);
    if ((u32)opponent_slot >= 4) RV_UNDECOMPILED("tag_in: opponent slot out of range");  // the original does not check
    // empty slot or not legal
    if (g_wrestlers[opponent_slot].roster_id == -1 || !(g_wrestlers[opponent_slot].flags_lo & flags_lo::Legal))
        w->opponent = (s8)(slot ^ 3);
    opponent_slot = w->opponent;
    if ((u32)opponent_slot >= 4) RV_UNDECOMPILED("tag_in: opponent slot out of range");  // the original does not check
    if (g_wrestlers[opponent_slot].roster_id != -1)
        g_wrestlers[opponent_slot].opponent = (s8)w->slot;
    opponent_slot = (s8)((u8)w->opponent ^ 1);  // now the opponent's partner
    // the original does not check
    if ((u32)opponent_slot >= 4) RV_UNDECOMPILED("tag_in: opponent's partner slot out of range");
    if (g_wrestlers[opponent_slot].roster_id != -1)
        g_wrestlers[opponent_slot].opponent = (s8)w->slot;
}

// N64 0x800DA6DC: whether the wrestler may keep standing where it is (1) or must head back (0).
// - The legal man (flags_lo 0x200) may.
// - With the partner in a hold (partner_flags[0] 0x6000) it may.
// - Else wrestler_may_act, then may_stay_inside (low bytes of their results).
// No Mercy: idle_check (0x80138BE0). With the partner in a hold it always returns 1 (No Mercy returns
// 0 when that hold has flags80 0x400).
s32 idle_check(Wrestler *w) {
    if (w->flags_lo & flags_lo::Legal)
        return 1;
    if (w->partner_flags[0] & flags_hi::InHold)
        return 1;
    if (wrestler_may_act(w))
        return 1;
    if (may_stay_inside(w))
        return 1;
    return 0;
}

// N64 0x800A4F9C: state 0x70, walking back to the ring to climb in: runs its body.
// No Mercy: state_7E_walk_to_climb (0x8011F2D0). The handler only calls the body (Revenge's
// state_70_walk_to_climb_body, 0x800C16BC); the walk itself (vec_xz_angle, angle_dir8_back, wrestler_turn_toward,
// walk_step, wrestler_set_state_now) is in that body, not here.
void state_70_walk_to_climb() {
    state_70_walk_to_climb_body();
}

// N64 0x800A5EE0: state 0x80, tagging out: runs its body.
// No Mercy: state_94_tag_out (0x801388B0). The handler only calls the body (Revenge's
// state_80_tag_out_body, 0x800DA2D8), which holds the tag animation, pair_scripted_place and
// pair_slide_step.
void state_80_tag_out() {
    state_80_tag_out_body();
}

// N64 0x800A5F18: state 0x82, having lost a fall: walks to its zone's ropes and drops out; runs its body.
// No Mercy: state_96_leave_after_fall (0x8011F3A4). The handler only calls the body (Revenge's
// state_82_leave_after_fall_body, 0x800C17D8), which holds ring_zone_of, wrestler_turn_toward and walk_step.
void state_82_leave_after_fall() {
    state_82_leave_after_fall_body();
}

// N64 0x800A6AF4: state 0x8F, a wrestler running in mid-match: runs its body.
// No Mercy: state_A3_run_in (0x8011D848). The handler only calls the body (Revenge's
// state_8F_run_in_body, 0x800C0354), which holds the steps (model visibility, file_read loads ...).
void state_8F_run_in() {
    state_8F_run_in_body();
}

// N64 0x800A6B10: state 0x90, the illegal man leaving the ring under tag rules: runs its body.
// No Mercy: state_A4_illegal_leave (0x8011F470). The handler only calls the body (Revenge's
// state_90_illegal_man_leave_body, 0x800C18D4), which holds ring_zone_of with the slot's side remap, wrestler_turn_toward
// and walk_step.
void state_90_illegal_man_leave() {
    state_90_illegal_man_leave_body();
}

// N64 0x800E074C: C-up pressed (bit 0x0008): try the tag; 1 when it was made, else 0.
// No Mercy: input_tag (0x8013F5D4). Takes the wrestler, held buttons and pressed buttons as arguments
// instead of a context; tag_try_partner gets the wrestler and the held buttons (masked to 16 bits) and its
// result is tested as a byte.
u8 input_tag(Wrestler *w, u16 held, u16 pressed) {
    if (!(pressed & btn::CUp))  // C-up
        return 0;
    if ((u8)tag_try_partner(w, held))
        return 1;
    return 0;
}

}  // namespace revenge
