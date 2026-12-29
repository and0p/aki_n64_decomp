// Tag matches (g_match_type 0x2000, without rule 0x40 "no tag"): who may tag, the tag itself (0x93 /
// 0x94), the partner on the apron (0x95), and the illegal man walking back to his corner (0x92). The
// legal man has role_flags 0x10; role_flags 0x20 picks the team: its corner is the (+x, +z) one (index 0 of
// the corner table 0x8014D1A8), the other team's the (-x, -z) one (index 2). Read from the code
// (2026-11-03) and not trace-checked: no trace has a tag match yet.
#include "nm_strings.h"

namespace nm {

namespace {


}  // namespace

// N64 0x8012C0A0: wrestler_push_apart(w, none, scale, 0, -1, 2).
s32 wrestler_slide_b(Wrestler *w, f32 scale) { return wrestler_push_apart(w, nullptr, scale, 0, -1, 2); }

// N64 0x800EBBB4: moves the whole wrestler (wrestler_translate) so that pos meets point_120 in x
// and z.
void wrestler_move_pos_to_pelvis(Wrestler *w) {
    Vec3 d;
    vec_sub(&w->pos, &w->point_120, &d);
    d.y = 0.0f;
    wrestler_translate(w, &d);
}

// N64 0x801351E4: slides the wrestler over `frames` to the point `dist` in front of its wall and
// turns it to the wall normal's direction plus `angle`.
// - The point: the wrestler's point_120 moved along the wall's normal (zone_info +0x18) so its plane distance
//   becomes dist.
// - count_timer = frames, turn_step = the turn / frames.
void place_from_zone(Wrestler *w, s32 frames, s32 angle, f32 dist) {
    u32 zone = w->zone_info;
    Vec3 origin, normal = {mem_f32(zone + 24), mem_f32(zone + 28), mem_f32(zone + 32)};
    vec_from_s16_mem(zone, &origin);
    f32 plane_dist = plane_distance(&origin, &normal, &w->point_120);
    Vec3 offset, target;
    vec_scale(&normal, dist, &offset);
    vec_scale(&offset, (f32)(1.0 - (f64)(plane_dist / dist)), &offset);
    vec_add(&w->point_120, &offset, &target);
    wrestler_move_pos_to_pelvis(w);
    target.y = w->pos.y;
    slide_vector(w, &w->pos, &target, frames);
    s32 face = angle_add(vec_xz_angle(normal.x, normal.z), angle);
    w->count_timer = (u16)frames;
    w->turn_step = NM_DIV(angle_diff(face, w->facing), frames);
}

// N64 0x8013533C: the slide to the cage wall before climbing onto it (0x6E): 6 frames to 60 in
// front of it (point_120 moved along the wall's normal), turned to face it.
// - With `other` up the same side of the wall below 400 and within 25 along it, the spot is
//   shifted to 25 from it; a spot then more than 185 along the side is pulled 50 back toward
//   the middle.
void place_from_zone_pair(Wrestler *w, Wrestler *other) {
    u32 zone = w->zone_info;
    Vec3 origin, normal = {mem_f32(zone + 24), mem_f32(zone + 28), mem_f32(zone + 32)};
    vec_from_s16_mem(zone, &origin);
    f32 plane_dist = plane_distance(&origin, &normal, &w->point_120);
    Vec3 offset, target;
    vec_scale(&normal, 60.0f, &offset);
    vec_scale(&offset, (f32)(1.0 - (f64)plane_dist * 0.016666666666666666), &offset);
    vec_add(&w->point_120, &offset, &target);
    wrestler_move_pos_to_pelvis(w);
    target.y = w->pos.y;
    if (other->location & location::CageWall) {
        s32 side = angle_to_side(angle_add(vec_xz_angle(normal.x, normal.z), 2048));
        if (other->ring_zone == side && (f64)other->point_120.y < 400.0) {
            f32 along = (side & 1) ? other->point_120.z - w->point_120.z : other->point_120.x - w->point_120.x;
            if ((f64)absf(along) < 25.0) {
                f32 *coord = (side & 1) ? &target.z : &target.x;
                if ((f64)along < 0.0)
                    *coord = (f32)((f64)*coord + ((f64)along + 25.0));
                else
                    *coord = (f32)((f64)*coord - (25.0 - (f64)along));
                if (185.0 < (f64)absf(*coord))
                    *coord = (f32)((f64)*coord < 0.0 ? (f64)*coord + 50.0 : (f64)*coord - 50.0);
            }
        }
    }
    slide_vector(w, &w->pos, &target, 6);
    s32 face = angle_add(vec_xz_angle(normal.x, normal.z), 2048);
    w->count_timer = 6;
    w->turn_step = angle_diff(face, w->facing) / 6;
}

// The last part of pair_scripted_place: `frames` frames to `target` (at the wrestler's own height), turned to `face`.
static void slide_to_target(Wrestler *w, Vec3 target, s32 face, s32 frames) {
    wrestler_move_pos_to_pelvis(w);
    target.y = w->pos.y;
    slide_vector(w, &w->pos, &target, frames);
    w->count_timer = (u16)frames;
    w->turn_step = NM_DIV(angle_diff(face, w->facing), frames);
}

// The same, with the target at `off` from `base` along the angle `along`.
static void slide_to_offset(Wrestler *w, const Vec3 &base, const Vec3 &off, s32 along, s32 face, s32 frames) {
    Vec3 target;
    wrestler_move_pos_to_pelvis(w);
    point_at_offset(&base, &off, along, &target);
    target.y = w->pos.y;
    slide_vector(w, &w->pos, &target, frames);
    w->count_timer = (u16)frames;
    w->turn_step = NM_DIV(angle_diff(face, w->facing), frames);
}

// N64 0x80134420: places a wrestler for a scripted paired animation against another, by its state
// (0xDC4 bytes; dpad is the d-pad states 0x11 / 0x13 steer by).
// - Irish whip attacker (the last case): the head slam at a corner behind it (the opponent's state_flags
//   0x04) slides the whipper over 15 frames to 56.57 in front of corner dir (0x8014D1A8), turned to face
//   the ring centre (0x8014D208), its back to the corner; otherwise place_from_zone (15 frames, 40 in front of
//   the wall, 50 for a cage whip, state_flags 0x10).
void pair_scripted_place(Wrestler *w, Wrestler *other, u16 dpad) {
    if (w->state == state::DropDown) {
        // Leaving the ring or a raised place: 6 frames to 30 in front of the wall (55 from the
        // ring), turned to face it; onto the cage wall place_from_zone_pair.
        if (w->location & (location::OnTop | location::RaisedPlaces))
            place_from_zone(w, 6, 2048, 30.0f);
        else if (w->location & location::CageWall)
            place_from_zone_pair(w, other);
        else
            place_from_zone(w, 6, 2048, 55.0f);
        return;
    }
    if (w->state == state::ClimbOnto) {
        if (w->scratch_flags & 0xC) {
            // Up the corner ring steps (0x04 corner 0, 0x08 corner 2): 6 frames to (+-370.75, y, +-370.75),
            // turning to -1536 / 512.
            f32 corner_xz = (w->scratch_flags & 4) ? 370.748749f : -370.748749f;
            s32 face = (w->scratch_flags & 4) ? -1536 : 512;
            wrestler_move_pos_to_pelvis(w);
            Vec3 target = {corner_xz, w->pos.y, corner_xz};
            slide_vector(w, &w->pos, &target, 6);
            w->count_timer = 6;
            w->turn_step = angle_diff(face, w->facing) / 6;
            return;
        }
        // Up to the apron or a raised place: 6 frames to 55 (65 for the steps and raised places,
        // scratch_flags 0x33) in front of the wall, turned to face it.
        place_from_zone(w, 6, 2048, (w->scratch_flags & 0x33) ? 65.0f : 55.0f);
        return;
    }
    if (w->state == state::RunOffEdge || w->state == state::RunOntoRaisedPlace) {
        // The run onto the apron, out from the ring (80) or up from the floor (55): 3 frames, turned to face the wall.
        place_from_zone(w, 3, 2048, w->state == state::RunOffEdge ? 80.0f : 55.0f);
        return;
    }
    if (w->state == state::DrapedOverRopes) {
        // Knocked onto the ropes: 7 frames to 30 in front of them, his back to them.
        place_from_zone(w, 7, 0, 30.0f);
        return;
    }
    if (w->state == state::KnockedOverTopRope) {
        // Knocked over the ropes: 6 frames to 55 in front of them, his back to them (facing them
        // with hit_flags 0x2000000, hit from behind).
        place_from_zone(w, 6, (s32)((w->hit_flags >> 14) & 0x800), 55.0f);
        return;
    }
    if (w->state == state::CatchRunnerDefender) {
        // Caught out of the run: 6 frames to 80 in front of the catcher, facing it.
        Vec3 base = other->point_120;
        Vec3 off = {0.0f, 0.0f, 80.0f};
        s32 face = angle_add(other->facing, 2048);
        Vec3 target;
        wrestler_move_pos_to_pelvis(w);
        point_at_offset(&base, &off, other->facing, &target);
        target.y = w->pos.y;
        slide_vector(w, &w->pos, &target, 6);
        w->count_timer = 6;
        w->turn_step = angle_diff(face, w->facing) / 6;
        return;
    }
    if (w->state == state::CageYankAttacker || w->state == state::TurnbucklePerch) {
        // 0xCD yanking `other` off the cage: 12 frames to 50 behind it, facing as it does. 0x0A up onto
        // the turnbuckle: 8 frames to 73.54 from the corner (0x8014D1A8), turning to 0x8014D1F8, the
        // offset along 0x8014D208.
        Vec3 base, off;
        s32 face, along, frames;
        if (w->state == state::CageYankAttacker) {
            base = other->point_120;
            off = {0.0f, 0.0f, 50.0f};
            face = other->facing;
            along = angle_add(face, 2048);
            frames = 12;
        } else {
            u32 corner = A_RING_CORNERS + 12u * (u32)w->dir;
            base = {mem_f32(corner), mem_f32(corner + 4), mem_f32(corner + 8)};
            off = {0.0f, 0.0f, 73.5391083f};
            face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)w->dir);
            along = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)w->dir);
            frames = 8;
        }
        Vec3 target;
        wrestler_move_pos_to_pelvis(w);
        point_at_offset(&base, &off, along, &target);
        target.y = w->pos.y;
        slide_vector(w, &w->pos, &target, frames);
        w->count_timer = (u16)frames;
        w->turn_step = NM_DIV(angle_diff(face, w->facing), frames);
        return;
    }
    if (w->state == state::StrikeCounterDefender || w->state == state::WeaponTakeAwayAttacker || w->state == state::CaughtLegHeld || w->state == state::CatchFlyerAttacker || w->state == state::CaughtLegHolder) {
        // Countered: 6 frames to 100 ahead of the other (0x65 from its pos, 0x66 its pelvis), or 0x6A held
        // from where the holder is; 0x69 on the spot turning to it; 0x88 10 frames to 91.9 from corner `dir`.
        Vec3 base, off = {0.0f, 0.0f, 100.0f}, target;
        s32 along, face, frames = 6;
        if (w->state == state::CaughtLegHolder) {
            target = w->point_120;
            face = angle_to(&w->point_120, &other->point_120);
            wrestler_move_pos_to_pelvis(w);
            target.y = w->pos.y;
            slide_vector(w, &w->pos, &target, frames);
            w->count_timer = (u16)frames;
            w->turn_step = NM_DIV(angle_diff(face, w->facing), frames);
            return;
        }
        if (w->state == state::CatchFlyerAttacker) {
            u32 corner = A_RING_CORNERS + 12u * (u32)w->dir;
            base = {mem_f32(corner), mem_f32(corner + 4), mem_f32(corner + 8)};
            off.z = 91.9238815f;
            face = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)w->dir);
            along = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)w->dir);
            frames = 10;
        } else {
            base = w->state == state::WeaponTakeAwayAttacker ? other->point_120 : other->pos;
            along = w->state == state::CaughtLegHeld ? angle_to(&other->pos, &w->point_120) : other->facing;
            face = angle_add(along, 2048);
        }
        wrestler_move_pos_to_pelvis(w);
        point_at_offset(&base, &off, along, &target);
        target.y = w->pos.y;
        slide_vector(w, &w->pos, &target, frames);
        w->count_timer = (u16)frames;
        w->turn_step = NM_DIV(angle_diff(face, w->facing), frames);
        return;
    }
    if (w->state == state::ShoveAtWallAttacker || w->state == state::PutOntoRingOrTableAttacker) {
        // A shove at a wall: 15 frames to 40 from it, his back to it.
        place_from_zone(w, 15, 0, 40.0f);
        return;
    }
    if (w->state == state::ObjectPairedMove || w->state == state::WeaponPickup) {
        // A paired move with a held object, or a pickup, at a wall: 6 frames to 55, turned to face it.
        place_from_zone(w, 6, 2048, 55.0f);
        return;
    }
    if (w->state == state::CrowdWeaponGrab) {
        // Taking a weapon from the crowd: 8 frames to 55 in front of the wall, turned to face it.
        place_from_zone(w, 8, 2048, 55.0f);
        return;
    }
    switch (w->state) {
    case state::RopesLockupPushFromRingAttacker:
    case state::RopesLockupPushFromApronAttacker: {
        // Across the ropes: stays put but for the d-pad's way along the side, kept within 125 of its middle.
        Vec3 target = w->point_120;
        if (w->dir == ring_side::Far || w->dir == ring_side::Near) {
            if ((dpad & btn::DLeft) && (f64)target.x < -125.0)
                target.x = -125.0f;
            if ((dpad & btn::DRight) && 125.0 < (f64)target.x)
                target.x = 125.0f;
        } else if (w->dir == ring_side::Right || w->dir == ring_side::Left) {
            if ((dpad & btn::DDown) && (f64)target.z < -125.0)
                target.z = -125.0f;
            if ((dpad & btn::DUp) && 125.0 < (f64)target.z)
                target.z = 125.0f;
        }
        // dir outside 0..3: no clamp, but the slide still runs.
        slide_to_target(w, target, w->facing, w->anim_player.frame_count);
        return;
    }
    case state::CornerTaunt: {
        // At its corner, 8 frames out: facing the ring centre when the move has 0x18, else facing the corner.
        u32 corner = A_RING_CORNERS + 12u * (u32)w->dir;
        Vec3 base = {mem_f32(corner), 0.0f, mem_f32(corner + 8)};
        s32 along = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)w->dir);
        s32 face = (mem_u32(w->move + 0x20) & 0x18) ? along : mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)w->dir);
        slide_to_offset(w, base, {0.0f, 0.0f, 73.5391083f}, along, face, 8);
        return;
    }
    case state::CornerPullDownAttacker:
    case state::CornerPlaceOnTopAttacker: {
        // 12 frames to 40 from the other, on the side it faces (pose_flags 0x01 behind it).
        Vec3 base = {other->pos.x, 0.0f, other->pos.z};
        Vec3 off = {0.0f, 0.0f, 40.0f};
        if (other->pose_flags & pose_flags::FaceDown)
            slide_to_offset(w, base, off, angle_add(other->facing, 2048), other->facing, 12);
        else
            slide_to_offset(w, base, off, other->facing, angle_add(other->facing, 2048), 12);
        return;
    }
    case state::YankDownAttacker:
        slide_to_offset(w, {other->pos.x, 0.0f, other->pos.z}, {0.0f, 0.0f, 40.0f}, other->facing, angle_add(other->facing, 2048), 12);
        return;
    case state::RopeTaunt:
        place_from_zone(w, 7, 2048, 47.0f);
        return;
    case state::RopesAerial:
        place_from_zone(w, 7, 2048, 50.0f);
        return;
    case state::AerialAttackAtDownedOpponent: {
        u32 corner = A_RING_CORNERS + 12u * (u32)w->dir;
        Vec3 base = {mem_f32(corner), mem_f32(corner + 4), mem_f32(corner + 8)};
        slide_to_offset(w, base, {0.0f, 0.0f, 73.5391083f}, mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)w->dir), mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)w->dir), 7);
        return;
    }
    case state::RearHoldAttacker:
        // scratch_flags 0x10 / 0x08: by the ropes at z 230: to z 266.5 (the apron side) facing in
        // by its own ring side, or z 193.5 (the ring side) facing out by the other's. Else 53.5 behind the other,
        // facing as it does.
        if (w->scratch_flags & 0x10) {
            slide_to_target(w, {w->point_120.x, 0.0f, 266.5f}, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)w->ring_zone), 6);
        } else if (w->scratch_flags & 8) {
            slide_to_target(w, {other->point_120.x, 0.0f, 193.5f}, mem_s32(A_SIDE_ANGLES + 4u * (u32)other->ring_zone), 6);
        } else {
            slide_to_offset(w, {other->point_120.x, 0.0f, other->point_120.z}, {0.0f, 0.0f, 53.5f}, angle_add(other->facing, 2048), other->facing, 6);
        }
        return;
    case state::RearHoldDefender:
        if (other->scratch_flags & 0x10) {
            slide_to_target(w, {other->pos.x, 0.0f, 193.5f}, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)other->ring_zone), 6);
        } else if (other->scratch_flags & 8) {
            slide_to_target(w, {w->point_120.x, 0.0f, 266.5f}, mem_s32(A_SIDE_ANGLES + 4u * (u32)w->ring_zone), 6);
        } else {
            slide_to_offset(w, {other->pos.x, 0.0f, other->pos.z}, {0.0f, 0.0f, 73.0f}, other->facing, other->facing, 6);
        }
        return;
    case state::CatchFlyerDefender: {
        // Caught off a corner: 6 frames to just inside or outside the corner by the catcher's grapple_flags 0x80.
        bool out = (other->grapple_flags & grapple_flags::Rear) != 0;
        f32 dist = out ? 229.15f : 230.85f;
        s32 face = mem_s32((out ? A_CORNER_OUT_ANGLES : A_CORNER_IN_ANGLES) + 4u * (u32)w->dir);
        Vec3 target = {0.0f, 0.0f, 0.0f};
        switch (w->dir) {
        case ring_corner::FarRight: target.x = dist; target.z = dist; break;
        case ring_corner::NearRight: target.x = dist; target.z = -dist; break;
        case ring_corner::NearLeft: target.x = -dist; target.z = -dist; break;
        case ring_corner::FarLeft: target.x = -dist; target.z = dist; break;
        default: break; // dir outside 0..3: slides to (0, y, 0)
        }
        slide_to_target(w, target, face, 6);
        return;
    }
    case state::TagOut: {
        // 12 frames to 80 from the partner: at its side of the apron, from step 2 at its corner.
        Vec3 base = other->point_120;
        Vec3 off = {0.0f, 0.0f, 80.0f};
        if (w->state_step < 2)
            slide_to_offset(w, base, off, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)other->ring_zone), mem_s32(A_SIDE_ANGLES + 4u * (u32)other->ring_zone), 12);
        else
            slide_to_offset(w, base, off, mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)other->dir), mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)other->dir), 12);
        return;
    }
    case state::RunningGrappleDefender: {
        // 6 frames, placed by the move's side byte (+0x17), move 104 from farther in front.
        s32 side = mem_s8(other->move + 0x17);
        Vec3 off = {0.0f, 0.0f, 0.0f};
        if (side == 0) {
            off.z = other->move_num == 104 ? 100.0f : 70.0f;
        } else if (side == 1 || side == 2) {
            off.x = side == 1 ? 33.0f : -33.0f;
            off.z = 52.0f;
        }
        s32 face = angle_add(other->facing, (other->grapple_flags & grapple_flags::Rear) ? 0 : 2048);
        slide_to_offset(w, {other->pos.x, 0.0f, other->pos.z}, off, other->facing, face, 6);
        return;
    }
    case state::CageShake:
        place_from_zone(w, 8, 2048, 60.0f);
        return;
    case state::DragAttacker:
        place_from_zone(w, 15, 0, 50.0f);
        return;
    case state::IrishWhipAttacker:
        break;
    default:
        return;
    }
    if (other->state_flags & 4) {
        u32 corner = A_RING_CORNERS + 12u * (u32)w->dir;
        Vec3 base = {mem_f32(corner), mem_f32(corner + 4), mem_f32(corner + 8)};
        Vec3 off = {0.0f, 0.0f, 56.5685425f};
        s32 corner_angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)w->dir);
        Vec3 target;
        wrestler_move_pos_to_pelvis(w);
        point_at_offset(&base, &off, corner_angle, &target);
        target.y = w->pos.y;
        slide_vector(w, &w->pos, &target, 15);
        w->count_timer = 15;
        w->turn_step = angle_diff(corner_angle, w->facing) / 15;
        return;
    }
    place_from_zone(w, 15, 0, (other->state_flags & 0x10) ? 50.0f : 40.0f);
}

// N64 0x801356A4: one step of the slide pair_scripted_place set up: while count_timer runs, move
// the wrestler (and `other`, when given) by step_vec and turn by turn_step; then count down. 1 once
// the count has run out.
s32 pair_slide_step(Wrestler *w, Wrestler *other) {
    if ((s16)w->count_timer > 0) {
        wrestler_translate(w, &w->step_vec);
        if (other)
            wrestler_translate(other, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
    }
    w->count_timer = (u16)(w->count_timer - 1);
    return (s16)w->count_timer < 1 ? 1 : 0;
}

// N64 0x801381E0: whether a wrestler is where a tag can be made from: in the ring perched on its own
// team's corner (state 0x0A, dir 0 for team 0x20, else 2), or on the apron in its own team's quarter
// (team 0x20: x and z both above 20; the other: both below -20).
s32 apron_side_ok(const Wrestler *w) {
    s32 own_dir = (w->role_flags & role_flags::TeamA) ? 0 : 2;
    if ((w->location & location::InRing) && w->state == state::TurnbucklePerch && w->dir == own_dir)
        return 1;
    if (!(w->location & location::OnApron))
        return 0;
    if (w->role_flags & role_flags::TeamA)
        return (f64)w->pos.x > 20.0 && (f64)w->pos.z > 20.0;
    return (f64)w->pos.x < -20.0 && (f64)w->pos.z < -20.0;
}

// N64 0x801384A0: the two wrestlers' point_120 within 130 of each other (the tag's reach).
s32 dist_between(const Wrestler *a, const Wrestler *b) {
    return (f64)dist_to(&a->point_120, &b->point_120) < 130.0 ? 1 : 0;
}

// N64 0x801384E4: the tag: the legal man (role_flags 0x10) goes to 0x94 (tagging out), the other to
// 0x93 (taking the tag), both action_flags 0x01, b's update_flags 0x02; `at_step2` starts both at step 2 (the
// tag made from the corner pad or the turnbuckle, which skips the reach-out).
void tag_exchange(Wrestler *a, Wrestler *b, s32 at_step2) {
    wrestler_set_state(a, (a->role_flags & role_flags::Legal) ? state::TagOut : state::TagReceived);
    a->action_flags |= action_flags::Busy;
    wrestler_set_state(b, (a->role_flags & role_flags::Legal) ? state::TagReceived : state::TagOut);
    b->action_flags |= action_flags::Busy;
    b->update_flags |= update_flags::Updated;
    if (at_step2) {
        a->state_step = 2;
        b->state_step = 2;
    }
}

// N64 0x801382BC: C-up: tries the tag (1 when made). Only in tag matches without rule 0x40, with a
// partner.
// - The legal man in the ring tags a partner who is on its own apron quarter (apron_side_ok)
//   within 130: when the partner holds its hand out (tag_place_flags 0x08) and the d-pad held points at
//   the partner's apron side, or (tag_place_flags 0x10) the d-pad holds both bits toward the own corner
//   (then from step 2).
// - Otherwise (only the partner: the legal man never tags from outside) a wrestler on its own apron
//   quarter within 130 of the partner tags it when the partner stands (0x01) in the ring and this
//   one is on the apron, or perched on the corner (0x0A, from step 2).
s32 tag_try_partner(WrestlerCtx *ctx) {
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (g_match_rules & match_rules::NoTag)
        return 0;
    Wrestler *w = ctx->self;
    if (w->partner == w->slot)
        return 0;
    Wrestler *partner = &g_wrestlers[w->partner];
    if ((w->location & location::InRing) && (w->role_flags & role_flags::Legal) && apron_side_ok(partner) && dist_between(w, partner)) {
        if ((partner->tag_place_flags & tag_place_flags::TagReachSide) && (mem_u16(A_SIDE_DPAD + 2u * (u32)partner->ring_zone) & ctx->buttons)) {
            tag_exchange(w, partner, 0);
            return 1;
        }
        if (partner->tag_place_flags & tag_place_flags::TagReachCorner) {
            u16 want = mem_u16(A_CORNER_DPAD + ((w->role_flags & role_flags::TeamA) ? 0u : 4u));
            if ((want & ctx->buttons) == want) {
                tag_exchange(w, partner, 1);
                return 1;
            }
        }
    }
    if (w->role_flags & role_flags::Legal)
        return 0;
    if (!apron_side_ok(w))
        return 0;
    if (!dist_between(w, partner))
        return 0;
    if (partner->state != state::Standing || !(partner->location & location::InRing))
        return 0;
    if (w->state == state::TurnbucklePerch) {
        tag_exchange(w, partner, 1);
        return 1;
    }
    if (!(w->location & location::OnApron))
        return 0;
    tag_exchange(w, partner, 0);
    return 1;
}

// N64 0x80138994: the tagged-in partner becomes the legal man.
// - role_flags 0x10 moves to it from the partner (who gets tag_place_flags 0x04); tag_state (+0xDC)
//   restarts at 0 and tag_health (+0xDE) takes its health.
// - When the two differ in the 0x08 bit of role_flags, it is cleared on this wrestler and set on the partner.
// - Then the opponent is re-picked (slot ^ 2, or its partner slot ^ 3 when that one is out or not
//   legal) and both opponents now work on this wrestler.
void tag_in(Wrestler *w) {
    Wrestler *partner = &g_wrestlers[w->partner];
    w->role_flags |= role_flags::Legal;
    partner->role_flags &= ~role_flags::Legal;
    partner->tag_place_flags |= tag_place_flags::TaggedOut;
    w->tag_state = 0;
    w->tag_health = w->health;
    if ((w->role_flags & role_flags::CpuControlled) != (partner->role_flags & role_flags::CpuControlled)) {
        w->role_flags &= ~role_flags::CpuControlled;
        partner->role_flags |= role_flags::CpuControlled;
    }
    s32 opp = (s16)(w->slot ^ 2);
    w->opponent = opp;
    if (g_wrestlers[opp].roster_id == -1 || !(g_wrestlers[opp].role_flags & role_flags::Legal))
        w->opponent = opp ^ 1;
    if (g_wrestlers[w->opponent].roster_id != -1)
        g_wrestlers[w->opponent].opponent = w->slot;
    s32 opp_partner = w->opponent ^ 1;
    if (g_wrestlers[opp_partner].roster_id != -1)
        g_wrestlers[opp_partner].opponent = w->slot;
}

// N64 0x80138C54: whether an illegal man may stay in the ring.
// - Always outside tag rules, for the legal man, or while its partner is in a hold
//   (partner_action_flags 0xC0).
// - Otherwise only while some other illegal wrestler still in play is in the ring with tag_place_flags
//   0x04 and not 0x02 (not yet past its time).
s32 may_stay_inside(const Wrestler *w) {
    if (!(g_match_type & match_type::Tag) || (g_match_rules & match_rules::NoTag))
        return 1;
    if (w->role_flags & role_flags::Legal)
        return 1;
    if (w->partner_action_flags & action_flags::InHold)
        return 1;
    for (s32 k = 0; k < 4; k++) {
        const Wrestler *other = &g_wrestlers[k];
        if (other->roster_id == -1 || (other->end_flags & end_flags::Out) || (other->role_flags & role_flags::Legal) || !(other->location & location::InRing))
            continue;
        if ((other->tag_place_flags & tag_place_flags::TaggedOut) && !(other->tag_place_flags & tag_place_flags::OutOfPlaceTooLong))
            return 1;
    }
    return 0;
}

// N64 0x80138BE0: whether the tag rules let the wrestler be in the ring now (1) or not (0); illegal_check's tag case.
// - The legal man may.
// - With the partner in a hold (partner_action_flags 0xC0) it may unless that hold has action_flags 0x400.
// - Else wrestler_may_act, then may_stay_inside.
s32 tag_may_be_in_ring(Wrestler *w) {
    if (w->role_flags & role_flags::Legal)
        return 1;
    if (w->partner_action_flags & action_flags::InHold)
        return (w->partner_action_flags & action_flags::NoPartnerSave) ? 0 : 1;
    if (wrestler_may_act(w))
        return 1;
    return may_stay_inside(w) ? 1 : 0;
}

// N64 0x8013F5D4: C-up pressed: the tag (1 when made).
s32 input_tag(WrestlerCtx *ctx) {
    if (!(ctx->pressed & btn::CUp))
        return 0;
    return tag_try_partner(ctx) ? 1 : 0;
}

// N64 0x8011FD20: walks toward `angle` at walk speed (class 2), turning at 341 a frame, with the
// walk animation for the direction moved, the 2.0 slide and the arena walls (1 when a wall stopped it).
s32 walk_to_angle(WrestlerCtx *ctx, s32 angle) {
    Wrestler *w = ctx->self;
    f32 speed = walk_speed(w, 2);
    wrestler_turn_toward(w, angle, 341, 0);
    Vec3 step;
    vec_from_angle(angle, speed, &step);
    wrestler_translate(w, &step);
    wrestler_set_anim(w, anim_pick(ctx, 0, vec_xz_angle(step.x, step.z)), 3);
    wrestler_slide_b(w, 2.0f);
    return keep_in_bounds_self(w, 1.0f, 0, 2);
}

// N64 0x8011F8D8: an illegal man who may not act walks back to its corner (from 0x01 through
// stand_flags_update); as soon as it may act again, back to 0x01. down_count is cleared.
// - In the ring: toward its team's corner (0x8014D1A8: index 0 for team 0x20, 2 for the other),
//   aimed 170 angle units off it (the sign by team and whether point_120 is in ring zone 0 or 3),
//   at walk speed; when a wall stops it at that corner (nearest_corner), and the wall's zone (+0x24)
//   is 1 / 2 (team 0x20) or 3 / 4, it steps out to the apron (0x6E) dropping any weapon.
// - On the apron: 0x6E (it goes on down).
// - On the floor (location 0x04 / 0x40): toward a point by its floor side (ring_zone 0-3) and team:
//   team 0x20 (180, 310) / (310, 180) for sides 0 / 1 (with the path segments 0x801475D0 /
//   0x80147660), (530, -310) / (-310, 530) for 2 / 3; the other team (-530, 310) / (310, -530) for 0 /
//   1, (-180, -310) / (-310, -180) for 2 / 3 (paths 0x801476F0 / 0x80147780). Within 10 of it (and
//   not out of the fall) it climbs up (0x6F, zone_info = the path); else walk_to_angle toward it,
//   and a wall stop on a raised place (location 0x40) drops down (0x6E).
void state_92_illegal_return(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (wrestler_may_act(w)) {
        wrestler_set_state_now(w, state::Standing);
        return;
    }
    w->down_count = 0;
    if (w->location & location::InRing) {
        s32 corner = ring_corner::FarRight;
        s32 aim_offset;
        bool in_zone_0_or_3 = w->joint_zone == ring_side::Far || w->joint_zone == ring_side::Left;
        if (w->role_flags & role_flags::TeamA) {
            aim_offset = in_zone_0_or_3 ? -170 : 170;
        } else {
            corner = ring_corner::NearLeft;
            aim_offset = in_zone_0_or_3 ? 170 : -170;
        }
        Vec3 corner_pos = {mem_f32(A_RING_CORNERS + 12u * (u32)corner), mem_f32(A_RING_CORNERS + 12u * (u32)corner + 4),
                           mem_f32(A_RING_CORNERS + 12u * (u32)corner + 8)};
        s32 to_corner = angle_to(&w->point_120, &corner_pos);
        s32 heading = angle_add(to_corner, aim_offset);
        f32 speed = walk_speed(w, 2);
        Vec3 step;
        vec_from_angle(heading, speed, &step);
        wrestler_translate(w, &step);
        wrestler_set_anim(w, anim_pick(ctx, 0, heading), 3);
        wrestler_turn_toward(w, to_corner, 341, 0);
        wrestler_slide_b(w, 2.0f);
        if (!keep_in_bounds_self(w, 1.0f, 0, 2))
            return;
        if (nearest_corner(&w->point_120, 3) != corner)
            return;
        u16 zone = mem_u16(w->zone_info + 0x24);
        bool at_side = (w->role_flags & role_flags::TeamA) ? (u16)(zone - 1) < 2 : (u16)(zone - 3) < 2;
        if (!at_side)
            return;
        wrestler_set_state_now(w, state::DropDown);
        weapon_release(w, 0);
        return;
    }
    if (w->location & location::OnApron) {
        wrestler_set_state_now(w, state::DropDown);
        return;
    }
    if (!(w->location & (location::OnFloor | location::Place40)))
        return;
    u32 path = 0;
    f32 target_x, target_z;
    bool team_a = (w->role_flags & role_flags::TeamA) != 0;
    switch (w->ring_zone) {
    case ring_side::Far:
        target_x = team_a ? 180.0f : -530.0f;
        target_z = 310.0f;
        path = team_a ? 0x801475D0u : 0;
        break;
    case ring_side::Right:
        target_x = 310.0f;
        target_z = team_a ? 180.0f : -530.0f;
        path = team_a ? A_APRON_WALL_POS_X : 0;
        break;
    case ring_side::Near:
        target_x = team_a ? 530.0f : -180.0f;
        target_z = -310.0f;
        path = team_a ? 0 : 0x801476F0u;
        break;
    case ring_side::Left:
        target_x = -310.0f;
        target_z = team_a ? 530.0f : -180.0f;
        path = team_a ? 0 : A_APRON_WALL_NEG_X;
        break;
    default:
        // Not reached: ring_zone is only ever written with ring_zone_of (0x8012EC28, masked & 3), by
        // wrestler_update every frame and by apron_settle_on_side, so it is always 0-3. On another value the
        // original jumps to 0x8011FC6C with s0 (path) 0 and calls segment_distance on a target whose x
        // (sp+16) and z (sp+24) were never written in this frame (only y, sp+20, is zeroed at
        // 0x8011FC78): stale stack the decomp cannot reproduce.
        NM_UNDECOMPILED("state_92_illegal_return: a floor side outside 0-3");
    }
    Vec3 target = {target_x, 0.0f, target_z};
    f32 seg[9];
    segment_distance(&w->point_120, &target, seg);
    if (!(w->end_flags & end_flags::Out) && (f64)seg[4] < 10.0) {
        w->zone_info = path;
        wrestler_set_state_now(w, state::ClimbOnto);
        return;
    }
    if (!walk_to_angle(ctx, (s32)seg[7]))
        return;
    if (w->location & location::Place40)
        wrestler_set_state_now(w, state::DropDown);
}

// N64 0x8013874C: taking the tag (0x93, from tag_exchange).
// - Step 0: placed on the apron line facing into the ring from its side (0x8014D1E8), the reach
//   12923 (mode 2), weapon dropped.
// - Step 1: move_event, then the tag-in (tag_in) when it reports the tag landed.
// - Step 2 (a tag from the corner): 12926, or 12927 when facing more than 90 degrees off its
//   direction, weapon dropped.
// - Step 3, at the end: tag_in, then squatting on the corner ready to pounce (0x0A at step 3,
//   12092, count_timer 0).
void state_93_tag_received(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        apron_line_pos(w, &w->pos);
        w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)w->ring_zone);
        wrestler_set_anim(w, 12923, 2);
        weapon_release(w, 0);
        w->state_step = w->state_step + 1;
        return;
    case 1:
        if (move_event(ctx, 0))
            tag_in(w);
        return;
    case 2: {
        s32 angle_off = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)w->dir), w->facing));
        wrestler_set_anim(w, (angle_off >= 1024) ? 12927 : 12926, 2);
        weapon_release(w, 0);
        w->state_step = w->state_step + 1;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        tag_in(w);
        wrestler_set_anim(w, 12092, 2);
        wrestler_set_state_now(w, state::TurnbucklePerch);
        w->state_step = 3;
        w->count_timer = 0;
        return;
    default:
        return;
    }
}

// N64 0x801388B0: tagging out (0x94, from tag_exchange).
// - Step 0 or 2: 12924 (a big smack at the air: the tag) placed against the partner
//   (pair_scripted_place), weapon dropped.
// - Steps 1 and 3 run the slide: pair_slide_step and move_event.
void state_94_tag_out(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
    case 2:
        wrestler_set_anim(w, 12924, 2);
        pair_scripted_place(w, &g_wrestlers[w->partner]);
        weapon_release(w, 0);
        w->state_step = w->state_step + 1;
        return;
    case 1:
    case 3:
        pair_slide_step(w, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80138588: the partner on the apron (0x95, from apron_partner_start): tag_reach_flags_update
// every frame.
// - Step 0: 12919 (12920 when its partner is down, action_flags 0x08), mode 2.
// - Step 1: C-up while its partner is in a hold without action_flags 0x400 steps back to 0x01 (to break
//   it up), else move_event.
// - Step 2: a taunt balancing on the ledge (12921; 12922 taunting back, when facing more than 90
//   degrees off its direction), mode 1.
// - Step 3: location 0x800 each frame, count_timer counts up, R sets reversal_flags 0x02, and at the end
//   it squats on the corner ready to pounce (0x0A at step 3, 12092).
void state_95_apron_partner(WrestlerCtx *ctx) {
    tag_reach_flags_update(ctx->self);
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, (g_wrestlers[w->partner].action_flags & action_flags::Down) ? 12920 : 12919, 2);
        w->state_step = w->state_step + 1;
        return;
    case 1:
        if ((ctx->pressed & btn::CUp) && (w->partner_action_flags & action_flags::InHold) && !(w->partner_action_flags & action_flags::NoPartnerSave)) {
            wrestler_set_state_now(w, state::Standing);
            return;
        }
        move_event(ctx, 0);
        return;
    case 2: {
        s32 angle_off = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)w->dir), w->facing));
        wrestler_set_anim(w, (angle_off < 1024) ? 12921 : 12922, 1);
        w->state_step = w->state_step + 1;
        return;
    }
    case 3:
        w->location |= location::AtCornerPost;
        w->count_timer = (u16)(w->count_timer + 1);
        if (ctx->pressed & btn::R)
            w->reversal_flags |= 2;
        if (w->anim_frames_left <= 0) {
            wrestler_set_anim(w, 12092, 1);
            wrestler_set_state_now(w, state::TurnbucklePerch);
            w->state_step = 3;
        }
        return;
    default:
        return;
    }
}

// N64 0x8010E550: state 0x02, the apron corner walk: sliding round the apron's outer corner to the
// next side holding the ropes: 11796 clockwise, or 11795 the other way round when pose_flags 0x04; then the
// animation's events (move_event) until it ends.
void state_02_apron_corner_walk(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, (w->pose_flags & pose_flags::CounterClockwise) ? 11795 : 11796, 0);
        w->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 0);
    }
}

// N64 0x800EDC84: whether nobody is going up or down the ring steps of corner `side` (0: +x, +z; 1: -x, -z): no
// wrestler in 0x6E / 0x6F with scratch_flags 0x04 / 0x08.
s32 climb_place_free(s32 side) {
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *other = &g_wrestlers[i];
        if ((u32)(other->state - state::DropDown) >= 2)
            continue;
        if (other->scratch_flags & (side ? 8 : 4))
            return 0;
    }
    return 1;
}

// N64 0x801380F8: puts the illegal man of a tag match, on his apron or perched on his corner, into state 0x95.
// - Standing (state 1, not under rule 0x40): when apron_side_ok says he is in his own corner.
// - Otherwise (the turnbuckle perch): not the legal man, on his team's corner (dir 0 for team 0x20, else 2), at
//   step 2.
s32 apron_partner_start(Wrestler *w) {
    if (w->state == state::Standing) {
        if (!(g_match_type & match_type::Tag) || (g_match_rules & match_rules::NoTag))
            return 0;
        if (!apron_side_ok(w))
            return 0;
        wrestler_set_state_now(w, state::ApronPartnerWaiting);
        return 1;
    }
    if (!(g_match_type & match_type::Tag) || (w->role_flags & role_flags::Legal))
        return 0;
    if (w->dir != ((w->role_flags & role_flags::TeamA) ? 0 : 2))
        return 0;
    wrestler_set_state_now(w, state::ApronPartnerWaiting);
    w->state_step = 2;
    return 1;
}

// N64 0x80138D40: the legal man re-targets while his partner is in a move: the opponent's partner
// when the partner is the attacker of a hold or a carry (0x44, 0x48, 0x4A, 0x7F, 0x81), the partner's
// opponent when he is its defender (0x45, 0x49, 0x4B, 0x80, 0x82).
void partner_in_move(Wrestler *w) {
    s32 partner_slot = w->partner;
    if (w->slot == partner_slot)
        return;
    const Wrestler *partner = &g_wrestlers[partner_slot];
    switch (partner->state) {
    case state::PinAttacker: case state::GroundHoldAttacker: case state::PinFromMoveAttacker: case state::RearHoldAttacker: case state::CarryAttacker:
        w->opponent = g_wrestlers[partner->opponent].partner;
        return;
    case state::PinDefender: case state::GroundHoldDefender: case state::PinFromMoveDefender: case state::RearHoldDefender: case state::CarryDefender:
        w->opponent = partner->opponent;
        return;
    default:
        return;
    }
}

// N64 0x8011F3A4: having lost a fall in the ring: walks to its zone's ropes and drops out (0x6E).
void state_96_leave_after_fall(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->action_flags |= action_flags::Busy;
    if (w->state_step == 0) {
        w->dir = (s16)ring_zone_of(&w->point_120);
        w->state_step++;
    } else if (w->state_step == 1) {
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        if (walk_step(ctx, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir), 2))
            wrestler_set_state_now(w, state::DropDown);
    }
}

// N64 0x8011F2D0: walking back to the ring to climb in (0x6F), facing its opponent.
void state_7E_walk_to_climb(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->action_flags |= action_flags::Busy;
    if (w->state_step == 0) {
        weapon_release(w, 0);
        w->dir = (s16)angle_dir8_back(vec_xz_angle(w->pos.x, w->pos.z));
        w->state_step++;
    } else if (w->state_step == 1) {
        wrestler_turn_toward(w, w->facing_to_opponent, 341, 0x200);
        if (walk_step(ctx, mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)w->dir), 2))
            wrestler_set_state_now(w, state::ClimbOnto);
    }
}

// N64 0x8011F470: tag rules: may not stay in the ring: walks to its team's ropes (slot 2 and 3 differ) and drops out.
void state_A4_illegal_leave(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        s32 side = ring_zone_of(&w->point_120);
        if (ctx->slot == 2) {
            if (side == 0)
                side = 3;
            else if (side == 1)
                side = 2;
        } else if (side == 2) {
            side = 1;
        } else if (side == 3) {
            side = 0;
        }
        w->dir = (s16)side;
        w->state_step++;
    } else if (w->state_step == 1) {
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir);
        if (dpad & walk_step(ctx, dpad, 2))
            wrestler_set_state_now(w, state::DropDown);
    }
}

// N64 0x8010FD74: running toward the side ahead, or the one before it (dir - 1) when the opponent's facing
// minus the side's angle is below 682 (signed, so not only when it faces that side), 6 frames, then the run proper.
void state_A5_run_to_side(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->action_flags |= action_flags::Running;
    if (w->state_step == 0) {
        w->run_flags = (run_flags::ToSide | run_flags::Directed);
        w->dir = (s16)side_point(&w->point_120, w->facing, nullptr);
        if (angle_diff(ctx->rec_a->facing, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir)) < 682)
            w->dir = (s16)((w->dir - 1) & 3);
        s32 side_angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        vec_from_angle(side_angle, walk_speed(w, 8), &w->step_vec);
        w->turn_step = angle_diff(side_angle, w->facing) / 6;
        w->aux_timer = 6;
        w->state_step++;
    } else if (w->state_step != 1) {
        return;
    }
    w->run_flags |= run_flags::StartupTurn;
    w->facing = angle_add(w->facing, w->turn_step);
    wrestler_translate(w, &w->step_vec);
    keep_in_bounds_self(w, 1.0f, 0, 2);
    w->aux_timer = (u16)(w->aux_timer - 1);
    if ((s16)w->aux_timer <= 0) {
        w->facing = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        w->reversal_flags &= ~2;
        w->rebounds_left = 3;
    }
}

// N64 0x800EB0DC: an area change: leaving an area (step 0) and coming in through the next one's
// door (steps 1-6).
// - Step 0 (set by area_change): moves along its step_vec, hidden once aux_timer runs out. One that
//   left running (scratch_flags 0x01, a flag area_change sets when prev_state was Running) in arenas
//   < 10 also, every frame, turns toward angle 0 and re-aims the step at walk_speed 8, on bounds
//   0x80147408.
// - In through a door (match_init_wrestlers, nm_frame door table):
//   - Steps 1-2 (entry 0x100): runs in (anim_pick 5, the run, on a walk_speed 8 step) for aux_timer
//     frames, then the run's stop (anim_pick 6).
//   - Steps 3-4 (0x200): the leader walks backwards pulling the other along (12042), then throws
//     him by the back of the head (12048).
//   - Steps 5-6 (0x400): the one dragged behind him (12043), then thrown (12049).
void state_BE_area_change(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    auto count_down = [&] {
        w->aux_timer = (u16)(w->aux_timer - 1);
        if ((s16)w->aux_timer < 0)
            w->state_step++;
    };
    switch (w->state_step) {
    case 0:
        wrestler_translate(w, &w->step_vec);
        w->aux_timer = (u16)(w->aux_timer - 1);
        if ((s16)w->aux_timer < 0)
            host_model_visible(w->slot, 0);
        if ((w->scratch_flags & 1) && mem_s32(A_ARENA) < arena_id::FirstBackstage) {
            wrestler_turn_toward(w, 0, 56, 0);
            vec_from_angle(w->facing, walk_speed(w, 8), &w->step_vec);
            w->bounds_override = 0x80147408;
            keep_in_bounds_self(w, 1.0f, 0, 2);
        }
        return;
    case 1:
        wrestler_set_anim(w, anim_pick(ctx, 5, 0), 0);
        wrestler_translate(w, &w->step_vec);
        keep_in_bounds_self(w, 1.0f, 0, 0xFFFFE);
        count_down();
        return;
    case 2:
        wrestler_set_anim(w, anim_pick(ctx, 6, 0), 1);
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    case 3: // walks backwards pulling the other along (12042) for aux_timer frames
        wrestler_set_anim(w, 12042, 0);
        wrestler_translate(w, &w->step_vec);
        count_down();
        return;
    case 4: // throws him by the back of the head (12048)
        wrestler_set_anim(w, 12048, 2);
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    case 5: // being dragged along behind the leader (12043)
        wrestler_set_anim(w, 12043, 0);
        wrestler_translate(w, &w->step_vec);
        count_down();
        return;
    case 6: // thrown by the back of the head (12049); move_event 512
        wrestler_set_anim(w, 12049, 2);
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x8011D848: a wrestler entering mid-match (run_in_try at step 13; match_init_wrestlers too).
// - Steps 2-7: the 10-second title count and theme.
// - Steps 8-12: the wrestler's data loaded.
// - Steps 13-15: the run from the entrance (anim_pick 5 at 1.25x walk_speed 8), ending in the run's
//   turn (anim_pick 6) or, in ring arenas, the slide up onto the ring under the ropes (11853).
// - Step 16: the events.
// - One at a time (g_runin_flags, bits 0x8014 65C8 + slot); the match's end before step 8 stops it.
void state_A3_run_in(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u32 clock = 0x80159260;
    w->action_flags |= action_flags::Busy;
    if ((g_match_flags[1] & match_flags1::MatchOver) && w->state_step < 8) {
        mem_w16(A_RUNIN_FLAGS, 0);
        return;
    }
    u16 my_bit = mem_u16(0x801465C8 + 2u * (u32)w->slot);
    u16 runin = mem_u16(A_RUNIN_FLAGS);
    if (runin & (my_bit ^ runin_flags::RunningIn)) {
        w->saved_end_flags &= ~end_flags::OverTheTop;
        return;
    }
    mem_w16(A_RUNIN_FLAGS, runin | my_bit);
    if (w->state_step >= 8)
        mem_w16(A_RUNIN_FLAGS, runin | my_bit | runin_flags::Arrived);
    if (!(g_match_flags[1] & match_flags1::MatchOver) && !(g_match_type & (match_type::Singles | match_type::Handicap)) && mem_s32(A_ARENA) < arena_id::FirstBackstage) {
        if (w->state_step >= 13)
            mem_w16(A_CAM_REQUEST, (u16)(mem_u32(A_CAM_REQUEST_SLOT_HI + 4u * (u32)w->slot) | 0x21));
        else if (w->state_step >= 7)
            mem_w16(A_CAM_REQUEST, (u16)(mem_u32(A_CAM_REQUEST_SLOT_HI + 4u * (u32)w->slot) | 0x24));
    }
    auto clock_seconds = [&] { return mem_s32(clock + 4); };
    auto clock_run = [&]() -> s32 {
        s32 clock_state[3] = {mem_s32(clock), mem_s32(clock + 4), mem_s32(clock + 8)};
        s32 second_passed = clock_tick(clock_state, 30);
        mem_w32(clock, (u32)clock_state[0]);
        mem_w32(clock + 4, (u32)clock_state[1]);
        mem_w32(clock + 8, (u32)clock_state[2]);
        return second_passed;
    };
    auto clock_set = [&](s32 minutes, s32 seconds) {
        s32 clock_state[3];
        clock_init(clock_state, minutes, seconds);
        mem_w32(clock, (u32)clock_state[0]);
        mem_w32(clock + 4, (u32)clock_state[1]);
        mem_w32(clock + 8, (u32)clock_state[2]);
    };
    switch (w->state_step) {
    case 0:
        if (w->saved_end_flags & end_flags::OverTheTop) {
            w->aux_timer = 85;
            w->state_step++;
        } else {
            w->state_step = 2;
        }
        return;
    case 1:
        w->aux_timer = (u16)(w->aux_timer - 1);
        if ((s16)w->aux_timer < 0)
            w->state_step++;
        return;
    case 2:
        host_hud("hud_entrance_title", 10, 0);
        clock_set(0, 0);
        w->state_step++;
        return;
    case 3:
        if (!clock_run())
            return;
        host_hud("hud_entrance_title", 10 - clock_seconds(), 0);
        if (clock_seconds() == 10)
            w->state_step++;
        return;
    case 4:
        if (w->anim_frames_left <= 0)
            w->state_step++;
        return;
    case 5:
        if (music_select(w->ally_id, (s8)w->ally_attire)) {
            clock_set(0, 0);
            w->state_step++;
        } else {
            clock_set(0, 3);
            w->state_step = 7;
        }
        return;
    case 6:
        if (!clock_run() || clock_seconds() != 3)
            return;
        if (mem_s32(A_ARENA) >= arena_id::FirstBackstage)
            w->state_step++;
        else
            w->state_step = 8;
        return;
    case 7:
        if (clock_run() && clock_seconds() == 6) {
            w->scratch_flags |= 1;
            host_hud("banner_text_set", -1, 0);
            w->state_step++;
        } else {
            host_hud("banner_text_set", w->ally_id, (s8)w->ally_attire);
        }
        return;
    case 8:
        host_model_visible(w->slot, 0);
        slot_load_b(w->slot, A_ROSTER_RECORD_DATA + 276u * (u32)w->team_member);
        w->state_step++;
        return;
    case 9:
        moveset_unpack(w->slot, A_ROSTER_RECORDS + 276u * (u32)w->team_member, A_ATTRS + ((u32)w->slot << 6));
        w->state_step++;
        return;
    case 10:
        wrestler_reset(w->slot, w->ally_id, 1);
        w->state_step++;
        return;
    case 11:
        if (move_metrics_measure(w->slot))
            w->state_step++;
        return;
    case 12:
        if (wrestler_model_set_costume(w->slot, w->ally_id, w->ally_attire))
            return;
        name_text_load(w->slot);  // the newcomer's name bitmap (0x800E1930)
        w->state_step++;
        return;
    case 13: {
        host_hud("hud_entrance_reset", 0, 0);
        host_model_visible(w->slot, 1);
        g_wrestlers[w->partner].partner = w->slot;
        if (g_match_type & (match_type::Singles | match_type::Handicap)) {
            wrestler_add_spirit(w, 100);
            spirit_update(w, 5);
            w->entrant_flags |= entrant_flags::FreshRunIn;
            if (!(g_match_type & match_type::Championship))
                w->role_flags |= role_flags::CpuControlled;
        }
        s32 arena = mem_s32(A_ARENA);
        if (arena >= arena_id::FirstBackstage) {
            s32 door_index = arena >= arena_id::FirstSharedArea ? (arena >= arena_id::Area21 ? arena : 25) : arena + 1;
            u32 door_spot = A_AREA_DOOR_SPOTS + 6u * (u32)door_index;
            w->pos.x = (f32)mem_s16(door_spot);
            w->pos.z = (f32)mem_s16(door_spot + 2);
            w->facing = mem_s16(door_spot + 4);
            Vec3 back_step;
            vec_from_angle(angle_add(w->facing, 2048), 30.0f, &back_step);
            vec_add(&w->pos, &back_step, &w->pos);
        } else {
            w->pos.x = 0.0f;
            w->facing = 2048;
            w->pos.z = (f32)mem_s16(0x801465D0 + 2u * (u32)arena);
        }
        w->location = location::OnFloor;
        w->pos.y = arena_ramp_height(w->slot);
        wrestler_set_anim(w, anim_pick(ctx, 5, 0), 0);
        vec_from_angle(w->facing, (f32)((f64)walk_speed(w, 8) * 1.25), &w->step_vec);
        w->count_timer = 0;
        w->state_step++;
        return;
    }
    case 14:
        wrestler_translate(w, &w->step_vec);
        w->pos.y = arena_ramp_height(w->slot);
        w->count_timer = (u16)(w->count_timer + 1);
        if (w->count_timer != 5)
            return;
        wrestler_bbox(w);
        if (!(g_match_type & (match_type::Singles | match_type::Handicap))) {
            mem_w16(A_SLOT_ROSTER + 2u * (u32)w->slot, (u16)w->ally_id);
            mem_w16(A_SLOT_BANK + 2u * (u32)w->slot, (u16)(s8)w->ally_attire);
            wrestler_set_size(w, w->ally_id, (s8)w->ally_attire);
        }
        w->state_step++;
        return;
    case 15: {
        s32 frames = (s16)w->count_timer;
        w->count_timer = (u16)(frames + 1);
        if (!(g_match_type & (match_type::Singles | match_type::Handicap)) && !(w->scratch_flags & 1)) {
            if ((u32)(frames - 5) < 0x59)
                host_hud("banner_text_set", w->ally_id, (s8)w->ally_attire);
            if ((s16)w->count_timer >= 95) {
                host_hud("banner_text_set", -1, 0);
                w->scratch_flags |= 1;
            }
        }
        wrestler_translate(w, &w->step_vec);
        w->pos.y = arena_ramp_height(w->slot);
        if (mem_s32(A_ARENA) >= arena_id::FirstBackstage) {
            bool stop = wrestler_slide(w, 4.0f) != -1;
            if (keep_in_bounds_self(w, 1.0f, 0, 2))
                stop = true;
            if (abs_i(angle_diff(w->facing, w->facing_to_opponent)) >= 171)
                stop = true;
            if ((f64)w->opp_distance < 400.0)
                stop = true;
            if (stop) {
                wrestler_set_anim(w, anim_pick(ctx, 6, 0), 3);
                w->state_step++;
            }
            return;
        }
        if (!(g_match_rules & match_rules::OverTheTop) && wrestler_slide(w, 4.0f) != -1) {
            wrestler_set_anim(w, anim_pick(ctx, 6, 0), 3);
            w->state_step++;
        } else if (!((f64)w->pos.z >= 320.0)) {
            w->location = location::InRing;
            wrestler_set_anim(w, 11853, 3);
            w->state_step++;
        }
        return;
    }
    case 16:
        if (move_event(ctx, 0)) {
            music_select(-1, 0);
            mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) & ~my_bit & (u16)~runin_flags::Arrived);
            if (g_match_type & match_type::Elimination)
                w->entrant_flags |= entrant_flags::EliminationEntry;
        }
        return;
    default:
        return;
    }
}

}  // namespace nm
