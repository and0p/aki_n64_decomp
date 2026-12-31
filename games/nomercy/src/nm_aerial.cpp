// Dives and aerial moves: off the apron, the turnbuckle, a raised place or the ladder. The state sets
// the move up; dive_aim picks where it flies (the move's reach and an aim clamped by the move), and
// aerial_step carries the wrestler there over the move's flight frames; special_move_kind tests the
// landing, dive_counter / dive_land_hit settle what it hit, special_move_land a miss.
#include "nm_funcs.h"

namespace nm {

// N64 0x80139D80: a ladder dive at an opponent at a raised place (location 0x40) when the aim lies on
// its table (the vertical line through dive_target crosses the wall 0x80147E38): down onto it (height
// 90 above 23.7), location 0x40.
static s32 dive_aim_target(Wrestler *w, const Wrestler *o) {
    if (!(o->location & location::Place40))
        return 0;
    Vec3 top = w->dive_target, bottom = w->dive_target;
    top.y = 10000.0f;
    bottom.y = -10000.0f;
    if (!segment_hit(&top, &bottom, 0x80147E38, nullptr, nullptr, 0))
        return 0;
    w->step_vec.y = (f32)((90.0 - ((f64)w->pos.y - 23.7)) / (f64)(f32)(s16)w->aux_timer);
    w->location = location::Place40;
    return 1;
}

// A dive that lands on an object knocks it over along the line from the wrestler (object_set_motion 3).
static void knock_object(Wrestler *w, s32 obj) {
    u32 pos_addr = A_OBJECTS + 180u * (u32)obj + 0x44;
    Vec3 pos = {mem_f32(pos_addr), mem_f32(pos_addr + 4), mem_f32(pos_addr + 8)}, push_dir;
    vec_from_angle(angle_to(&w->point_120, &pos), 1.0f, &push_dir);
    object_set_motion(obj, 3, &push_dir);
}

// N64 0x80138F54: aims a dive at `o`.
// - The flight lasts from the animation player's +0x12 to +0x13 frame (aux_timer, at least 1), with 6
//   turn frames (slide_frames); dive_flags keeps 0x08 and gets 0x40 (0xC0 from a ladder, location 0x08).
// - By state the minimum reach and where it ends:
//   - 0x72 / 0x75: the floor (0x04, no turn 0x40).
//   - 0x73 / 0x78: 100. 0x74: 60. 0x76: the floor, 100. 0x77: the ring, 100.
//   - 0x79 / 0x7B / 0x7C: into the ring (0x03; from a ladder 120 and the climb to 90 above 23.7 as
//     step_vec.y, else 60).
//   - 0x7A / 0x7D: onto the floor (0x06; from a ladder 120 and down to 23.7, else 60 and down 90).
//   - 0xC0: the floor, 60.
// - The aim is the line from point_120 to the opponent's joint by the record's aim byte, clamped by move:
//   - 272: within 512 of the corner past the side (0x8014D1F8, 480.83 out).
//   - 269 / 278: within 227 of the side's angle (0x8014D1E8); 270: within 227 of 0x8014D208;
//     lockup_facing turned about.
//   - 273-275 / 281: within 341 of the facing.
//   - 256 / 257 / 279 (and 261 / 262 with dive_flags 0x02): within 455 of 0x8014D208; 263 / 280 (264 with
//     0x02) within 1251 of 0x8014D1F8; unless from a ladder. lockup_facing takes the aim (turned about
//     with record flag 0x08).
// - The reach is the distance, at most twice the record's +0x02 scaled by the build (0x8014DCC0;
//   dive_flags 0x01 when cut short) and at least the minimum; dive_target = point_120 + the reach along
//   the aim.
// - From a ladder the states 0x79-0x7D go down onto the table when the opponent is at it (location 0x40)
//   and the aim lies on it (dive_aim_target); else dive_target picks the ring or the floor (over the ring's edge,
//   230-280, it is moved back 50 and w's own position decides).
void dive_aim(Wrestler *w, Wrestler *o) {
    s32 frames = (s32)w->anim_player.flight_end - (s32)w->anim_player.flight_start + 1;
    w->aux_timer = (u16)(frames > 0 ? frames : 1);
    w->slide_frames = 6;
    u8 ea_flags = w->dive_flags & dive_flags::Landed;
    ea_flags |= (w->location & location::OnLadder) ? (dive_flags::Steered | dive_flags::FromLadder) : dive_flags::Steered;
    w->dive_flags = ea_flags;
    f32 min_reach = 0.0f;
    switch (w->state) {
    case state::RopeTaunt: case state::ApronDiveMove271:
        w->location = (u16)((w->location & (u16)~location::AnyPlace) | location::OnFloor);
        w->dive_flags &= ~dive_flags::Steered;
        break;
    case state::RopesAerial: case state::RunningFlyingMove:
        min_reach = 100.0f;
        break;
    case state::AerialAttackAtDownedOpponent:
        min_reach = 60.0f;
        break;
    case state::ApronDiveMove272:
        min_reach = 100.0f;
        w->location = (u16)((w->location & (u16)~location::OnApron) | location::OnFloor);
        break;
    case state::ApronToRingMove:
        min_reach = 100.0f;
        w->location = (u16)((w->location & (u16)~location::AnyPlace) | location::InRing);
        break;
    case state::TurnbuckleDiveMoves256And257: case state::TurnbuckleDiveMoves261And262: case state::TurnbuckleDiveMove279:
        w->location = (u16)((w->location & (u16)~location::OnFloor) | (location::InRing | location::OnApron));
        if (w->dive_flags & dive_flags::FromLadder) {
            min_reach = 120.0f;
            w->step_vec.y = (f32)((90.0 - ((f64)w->pos.y - 23.7)) / (f64)(f32)(s16)w->aux_timer);
        } else {
            min_reach = 60.0f;
            w->step_vec.y = 0.0f;
        }
        break;
    case state::TurnbuckleDiveMoves263And264: case state::TurnbuckleDiveMove280:
        w->location = (u16)((w->location & (u16)~location::InRing) | (location::OnApron | location::OnFloor));
        if (w->dive_flags & dive_flags::FromLadder) {
            min_reach = 120.0f;
            w->step_vec.y = (f32)((23.7 - (f64)w->pos.y) / (f64)(f32)(s16)w->aux_timer);
        } else {
            min_reach = 60.0f;
            w->step_vec.y = (f32)(-90.0 / (f64)(f32)(s16)w->aux_timer);
        }
        break;
    case state::ApronDiveGenericMove75:
        min_reach = 60.0f;
        w->location = location::OnFloor;
        break;
    default:
        break;
    }
    f32 segment[9];
    segment_distance(&w->point_120, wrestler_joint(o, mem_s8(w->move + 0x10) - 1), segment);
    f32 aim = segment[7];
    s32 move_id = w->move_num;
    s32 dir = w->dir;
    // The clamp kinds: 1 the corner past the side, 2 the side's angle, 3 0x8014D208, 4 the facing,
    // 5 0x8014D208 wide, 6 0x8014D1F8 wide; 0 none.
    s32 kind = 0;
    switch (move_id) {
    case 272: kind = 1; break;
    case 269: case 278: kind = 2; break;
    case 270: kind = 3; break;
    case 273: case 274: case 275: case 281: kind = 4; break;
    case 261: case 262: w->dive_flags |= dive_flags::DownedTargetDive; kind = 5; break;
    case 256: case 257: case 279: kind = 5; break;
    case 264: w->dive_flags |= dive_flags::DownedTargetDive; kind = 6; break;
    case 263: case 280: kind = 6; break;
    case 75: kind = 7; break;
    default: break;
    }
    auto clamp_to = [&](s32 base, s32 limit) {
        s32 diff = angle_diff(base, (s32)aim);
        if (abs_i(diff) >= limit)
            aim = (f32)angle_add(base, diff >= 0 ? -(limit - 1) : (limit - 1));
    };
    switch (kind) {
    case 1: {
        s32 side = (w->pose_flags & pose_flags::CounterClockwise) ? ((w->ring_zone - 1) & 3) : w->ring_zone;
        Vec3 corner;
        vec_from_angle(mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)side), 480.832611f, &corner);
        s32 corner_angle = angle_to(&w->point_120, &corner);
        s32 diff = angle_diff(corner_angle, (s32)aim);
        if (w->pose_flags & pose_flags::CounterClockwise) {
            if (diff > 0)
                aim = (f32)corner_angle;
            else if (diff < -512)
                aim = (f32)angle_add(corner_angle, 512);
        } else {
            if (diff < 0)
                aim = (f32)corner_angle;
            else if (diff >= 513)
                aim = (f32)angle_add(corner_angle, -512);
        }
        w->lockup_facing = (s32)aim;
        break;
    }
    case 2:
        clamp_to(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)dir), 228);
        w->lockup_facing = angle_add((s32)aim, 2048);
        break;
    case 3:
        clamp_to(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)dir), 228);
        w->lockup_facing = angle_add((s32)aim, 2048);
        break;
    case 4:
        clamp_to(w->facing, 342);
        w->lockup_facing = (s32)aim;
        break;
    case 5: case 6:
        if (!(w->dive_flags & dive_flags::FromLadder))
            clamp_to(mem_s32((kind == 5 ? A_CORNER_IN_ANGLES : A_CORNER_OUT_ANGLES) + 4u * (u32)dir), kind == 5 ? 456 : 1252);
        w->lockup_facing = (s32)aim;
        if (mem_u32(w->move + 0x20) & 8)
            w->lockup_facing = angle_add((s32)aim, 2048);
        break;
    case 7:
        w->lockup_facing = (s32)aim;
        break;
    default:
        break;
    }
    f32 reach = (f32)((f64)mem_s16(w->move + 2) * 2.0 * (f64)mem_f32(A_BUILD_SCALES + 4u * (u32)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach))));
    f32 dist = segment[4];
    if (reach <= dist) {
        dist = reach;
        w->dive_flags |= dive_flags::ReachCut;
    }
    if (dist <= min_reach)
        dist = min_reach;
    Vec3 unit, offset;
    vec_from_angle((s32)aim, 1.0f, &unit);
    vec_scale(&unit, dist, &offset);
    vec_add(&w->point_120, &offset, &w->dive_target);
    if (!(w->dive_flags & dive_flags::FromLadder) || (u32)(w->state - state::TurnbuckleDiveMoves256And257) >= 5)
        return;
    // From a ladder: down to the place the landing is over.
    if (dive_aim_target(w, o))
        return;
    auto to_floor = [&]() {
        w->step_vec.y = (f32)((23.7 - (f64)w->pos.y) / (f64)(f32)(s16)w->aux_timer);
        w->location = (location::OnApron | location::OnFloor);
    };
    auto to_ring = [&]() {
        w->step_vec.y = (f32)((90.0 - ((f64)w->pos.y - 23.7)) / (f64)(f32)(s16)w->aux_timer);
        w->location = location::InRing;
    };
    Vec3 back;
    Vec3 *target = &w->dive_target;
    if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280) {
        if ((f64)absf(target->x) < 230.0 && (f64)absf(target->z) < 230.0) {
            to_ring();
            return;
        }
        if (!((f64)absf(target->x) < 280.0) || !((f64)absf(target->z) < 280.0))
            return;
        vec_scale(&unit, -50.0f, &back);
        vec_add(target, &back, target);
        if ((f64)absf(w->pos.x) < 280.0 && (f64)absf(w->pos.z) < 280.0)
            to_ring();
        return;
    }
    if (280.0 < (f64)absf(target->x) || 280.0 < (f64)absf(target->z)) {
        to_floor();
        return;
    }
    if (!(230.0 < (f64)absf(target->x)) && !(230.0 < (f64)absf(target->z)))
        return;
    vec_scale(&unit, -50.0f, &back);
    vec_add(target, &back, target);
    if (280.0 < (f64)absf(w->pos.x) || 280.0 < (f64)absf(w->pos.z))
        to_floor();
}

// N64 0x801399B0: one frame of a dive's flight.
// - With `aim` the aim is taken at the take-off frame (animation player +0x12).
// - pose_flags 0x40 on every call until the landing frame below.
// - From take-off to landing (player +0x12 to +0x13): location off 0x18, the ladder side it climbed
//   freed; with dive_flags 0x40:
//   - first the turn (slide_frames: about the pelvis toward lockup_facing),
//   - then the flight (aux_timer: toward dive_target, measured from the move's lead joint, or for
//     lead byte 20 the middle of joints 17 and 9, above 20 of 15 and 8,
//     a frame's share of the distance; 0x79-0x7D also climb or drop by
//     step_vec.y).
// - dive_flags 0x10 stays only while the opponent lies (0x31, step 3) for a dive_flags 0x02 dive.
// - From the animation player's +0x08 frame (0x7A) or +0x09 (others) on: off the apron (location 0x02) and the air
//   (pose_flags 0x40), and kept in bounds (4.0).
void aerial_step(Wrestler *w, Wrestler *o, s32 aim) {
    if (aim && w->anim_frame == w->anim_player.flight_start)
        dive_aim(w, o);
    w->pose_flags |= pose_flags::Airborne;
    if (!(w->anim_frame < w->anim_player.flight_start) && !(w->anim_player.flight_end < w->anim_frame)) {
        w->location &= (u16)~(location::OnLadder | location::LadderTop);
        mem_w32(0x8016AE24 + 180u * (u32)w->held_obj + 4u * (u32)w->ladder_side, (u32)-1);
        if (w->dive_flags & dive_flags::Steered) {
            if ((s16)w->slide_frames > 0) {
                Vec3 offset, unturned, local_offset, turned, shift;
                vec_sub(&w->pos, &w->point_120, &offset);
                point_at_offset(&w->pos, &offset, angle_diff(0, w->facing), &unturned);
                unturned.y = w->pos.y;
                vec_sub(&unturned, &w->pos, &local_offset);
                w->facing = angle_add(w->facing, NM_DIV(angle_diff(w->lockup_facing, w->facing), (s16)w->slide_frames));
                point_at_offset(&w->point_120, &local_offset, w->facing, &turned);
                turned.y = w->pos.y;
                vec_sub(&w->pos, &turned, &shift);
                wrestler_translate(w, &shift);
                w->slide_frames = (u16)(w->slide_frames - 1);
            }
            if ((s16)w->aux_timer > 0) {
                s32 lead_joint = mem_s8(w->move + 13);
                Vec3 lead;
                if (lead_joint >= 20) {
                    s32 a = lead_joint == 20 ? 17 : 15, b = lead_joint == 20 ? 9 : 8;
                    const Vec3 *pos_a = wrestler_joint(w, a - 1), *pos_b = wrestler_joint(w, b - 1);
                    lead.x = (f32)((f64)(pos_a->x - pos_b->x) * 0.5 + (f64)pos_b->x);
                    lead.z = (f32)((f64)(pos_a->z - pos_b->z) * 0.5 + (f64)pos_b->z);
                } else {
                    lead.x = wrestler_joint(w, lead_joint - 1)->x;
                    lead.z = wrestler_joint(w, lead_joint - 1)->z;
                }
                lead.y = 0.0f;
                f32 segment[9];
                segment_distance(&lead, &w->dive_target, segment);
                Vec3 step;
                vec_from_angle((s32)segment[7], segment[4] / (f32)(s16)w->aux_timer, &step);
                wrestler_translate(w, &step);
                if ((u32)(w->state - state::TurnbuckleDiveMoves256And257) < 5)
                    w->pos.y = w->pos.y + w->step_vec.y;
                w->aux_timer = (u16)(w->aux_timer - 1);
            }
        }
    }
    if ((w->dive_flags & dive_flags::DownedTargetDive) && !(o->state == state::LyingDown && o->state_step == 3))
        w->dive_flags &= ~dive_flags::TargetKeptDown;
    u8 land_from = w->state == state::TurnbuckleDiveMoves263And264 ? w->anim_player.hit_start : w->anim_player.hit_end;
    if (!(w->anim_frame < land_from)) {
        w->location &= (u16)~location::OnApron;
        w->pose_flags &= (u16)~pose_flags::Airborne;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    }
}

// N64 0x8013A63C: pushes a diver out of the wrestlers and objects it overlaps (wrestler_slide, horizontally),
// the push divided by 8 x a share of the frames left + 6, so it grows as the animation runs out.
// - With `always`: the share is the frames left of the player's frame count.
// - Else only past the hit window's last frame (hit_end): the frames left of the rest.
// - A lying pose sets pose_flags 0x6000.
void aerial_push_apart(Wrestler *w, s32 always) {
    f32 scale;
    if (always) {
        scale = (f32)((f64)((f32)w->anim_frames_left / (f32)w->anim_player.frame_count) * 8.0 + 6.0);
    } else {
        if (!(w->anim_player.hit_end < w->anim_frame))
            return;
        scale = (f32)((f64)((f32)w->anim_frames_left /
                            (f32)((s32)w->anim_player.frame_count - (s32)w->anim_player.hit_end)) * 8.0 + 6.0);
    }
    wrestler_slide(w, scale);
    if (pose_lying(w))
        w->pose_flags |= pose_flags::InMove | pose_flags::Sliding;
}

// N64 0x8013A1A4: whether `d` counters w's dive.
// - Not w's partner.
// - One with w behind it (pose_flags FromBehind), not being carried (0x82), with a timed press dodges (0x68).
// - One blocking (0x4C, under 3 frames in) or with a timed press, unless a ringside ally (role_flags 0x01
//   RingsideAlly), catches it (0x4C step 3, the two paired).
// - The counter sound and statistics either way.
s32 dive_counter(Wrestler *d, Wrestler *w) {
    relative_facing(w, d, 0);
    if (w->partner == d->slot)
        return 0;
    if (d->pose_flags & pose_flags::FromBehind) {
        if (d->state == state::CarryDefender)
            return 0;
        if (!timed_press_check(d, 0, 0, 2))
            return 0;
        host_sfx_slot(d->slot, 21);  // the counter sound
        stats_count(d, w, hit_stat::Reversal);
        wrestler_set_state_now(d, state::DiveDodge);
        return 1;
    }
    if (!(d->state == state::Blocking && (s16)d->count_timer < 3) && !timed_press_check(d, 0, 0, 2))
        return 0;
    if (d->role_flags & role_flags::RingsideAlly)
        return 0;
    host_sfx_slot(d->slot, 21);  // the counter sound
    stats_count(d, w, hit_stat::Reversal);
    d->opponent = w->slot;
    w->pair_other = d->slot;
    w->opponent = d->slot;
    wrestler_set_state_now(d, state::Blocking);
    d->state_step = 3;
    return 1;
}

// N64 0x8013A2F0: w's dive lands on d.
// - On a pin or ground hold (0x44 / 0x48 / 0x4A the attacker, 0x45 / 0x49 / 0x4B the defender's attacker)
//   state_flags 0x10 breaks it up.
// - Otherwise d is paired with w (and targets w unless partners), drops its weapon and takes the move
//   (hit_move_copy; x1.25 damage with dive_flags 0x80):
//   - on a ladder it falls off (0xB2);
//   - lying: the hit while down (0x63);
//   - else strike flags 0x800 (hit_flags 0x2000000 with w behind it), 10 spirit off in a taunt; on the
//     apron 0x70; a carrier (0x81) gets state_flags 0x04; one being carried (0x82) passes it to its
//     carrier (state_flags 0x10, the side); by the frame flags (0x01 knocked down 0x04,
//     0x08 0x02, 0x10 over the ropes) or the aftermath; else the stagger (0x2D).
void dive_land_hit(Wrestler *w, Wrestler *d) {
    w->hits_taken = 0;
    switch (d->state) {
    case state::PinAttacker: case state::GroundHoldAttacker: case state::PinFromMoveAttacker:
        d->state_flags |= state_flags::BrokenUp;
        return;
    case state::PinDefender: case state::GroundHoldDefender: case state::PinFromMoveDefender:
        g_wrestlers[d->opponent].state_flags |= state_flags::BrokenUp;
        return;
    default:
        break;
    }
    d->pair_other = w->slot;
    if (w->partner != d->slot)
        d->opponent = w->slot;
    weapon_release(d, 0);
    hit_move_copy(w, d);
    if (w->dive_flags & dive_flags::FromLadder)
        d->hit_move.damage = (u8)(s32)((f64)(s8)d->hit_move.damage * 1.25);
    if (d->location & location::OnLadder) {
        wrestler_set_state_free_now(d, state::LadderHit);
        d->scratch_flags |= 3;
        return;
    }
    if (d->action_flags & action_flags::Down) {
        wrestler_set_state_now(d, state::HitWhileDown);
        return;
    }
    d->strike_flags = strike_flags::Dive;
    d->hit_flags = 0;
    relative_facing(w, d, 0);
    if (d->pose_flags & pose_flags::FromBehind)
        d->hit_flags |= hit_flags::FromBehind;
    if (d->state == state::Taunt)
        wrestler_add_spirit(d, -10);
    if (d->location & location::OnApron) {
        wrestler_set_state_free_now(d, state::KnockedOverTopRope);
        return;
    }
    if (d->state == state::CarryAttacker) {
        d->state_flags |= 4;
        return;
    }
    if (d->state == state::CarryDefender) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *carrier = &g_wrestlers[i];
            if (carrier->state != state::CarryAttacker)
                continue;
            if (d->pose_flags & pose_flags::FromBehind)
                carrier->pose_flags |= pose_flags::FromBehind;
            else
                carrier->pose_flags &= (u16)~pose_flags::FromBehind;
            carrier->state_flags |= 0x10;
            d->opponent = i;
            d->third_slot = w->slot;
            return;
        }
        return;
    }
    if (d->frame_flags & frame_flags::CornerSlumped) {
        d->strike_flags &= ~strike_flags::Dive;
        d->hit_flags |= hit_flags::CornerKnockdown;
        if (d->pose_flags & pose_flags::FaceDown)
            d->hit_flags |= hit_flags::FromBehind;
        else
            d->hit_flags &= ~hit_flags::FromBehind;
    }
    if (d->frame_flags & frame_flags::HeldUpsideDown) {
        d->strike_flags &= ~strike_flags::Dive;
        d->hit_flags |= hit_flags::UpsideDownFall;
    }
    if (d->frame_flags & frame_flags::DrapedOnRopes) {
        wrestler_set_state_now(d, state::KnockedOverTopRope);
        d->scratch_flags |= 1;
        return;
    }
    if (move_aftermath_check(w, w, d, 0))
        return;
    wrestler_set_state_free_now(d, state::KnockedDown);
}

// N64 0x80139F10: the landing test of w's special / aerial move.
// - The hit kind by move (270 7, 268 5, 269 6, 271 / 272 8, 273 / 275 10, 274 11 (a held opponent too:
//   both marked lying for the test), 278 9, 281 16, 265 / 266 12, 61 31, 75 28, else `kind`) and
//   strike_hit_test.
// - A wrestler hit may counter (dive_counter: 0 returned), else the hit lands (dive_land_hit, dive_flags
//   0x08, 1 returned).
// - An object is knocked along the line from w (object_set_motion 3).
s32 special_move_kind(Wrestler *w, Wrestler *o, s32 kind) {
    switch (w->move_num) {
    case 270: kind = 7; break;
    case 268: kind = 5; break;
    case 269: kind = 6; break;
    case 265: case 266: kind = 12; break;
    case 61: kind = 31; break;
    case 75: kind = 28; break;
    case 271: case 272: kind = 8; break;
    case 273: case 275: kind = 10; break;
    case 274: kind = 11; break;
    case 278: kind = 9; break;
    case 281: kind = 16; break;
    default: break;
    }
    s32 target;
    if (kind == 11 && (o->action_flags & action_flags::InHold)) {
        o->action_flags |= action_flags::Down;
        g_wrestlers[o->opponent].action_flags |= action_flags::Down;
        target = strike_hit_test(w, 0, 11);
        o->action_flags &= (u16)~action_flags::Down;
        g_wrestlers[o->opponent].action_flags &= (u16)~action_flags::Down;
    } else {
        target = strike_hit_test(w, 0, kind);
    }
    if (target == -1)
        return 0;
    if (target >= 100) {
        knock_object(w, target - 100);
        return 1;
    }
    Wrestler *d = &g_wrestlers[target];
    if (dive_counter(d, w))
        return 0;
    dive_land_hit(w, d);
    w->dive_flags |= dive_flags::Landed;
    return 1;
}

// N64 0x80139E74: the end of a special / aerial move that did not land on its target (missed, countered
// or dodged): the move's spirit for that (record +0x18), and a landing
// on the mat (lying) hurts w itself (generic move 25, x1.25 from a ladder); then the settle.
void special_move_land(Wrestler *w) {
    wrestler_add_spirit(w, mem_s8(w->move + 0x18));
    if (pose_lying_set_flags(w)) {
        wrestler_set_generic_move(w, 25);
        hit_move_copy(w, w);
        if (w->dive_flags & dive_flags::FromLadder)
            w->hit_move.damage = (u8)(s32)((f64)(s8)w->hit_move.damage * 1.25);
        apply_damage(w, w);
    }
    wrestler_settle_pose(w);
}

// N64 0x8013B538: states 0x75 / 0x76 / 0xC0, a dive from the apron or a raised place onto the floor.
// - Step 0 (dive_flags cleared): 0xC0 generic move 75 (13069); 0x75 271, 0x76 272 (the move's animation).
// - Step 1: the landing test (special_move_kind, a hit with dive_flags 0x08 counted; step 2 on a hit).
// - Steps 1-2: without a hit the frame bits cleared, the push-apart, the flight (aerial_step, aimed); at the
//   end the settle by end pose (0x30) after a hit, else special_move_land.
void state_75_apron_dive(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        w->dive_flags = 0;
        if (w->state == state::ApronDiveGenericMove75) {
            wrestler_set_generic_move(w, 75);
            wrestler_set_anim(w, 13069, 3);
        } else {
            wrestler_start_move(w, ctx->slot, w->state == state::ApronDiveMove271 ? 271 : 272);
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
        }
        w->state_step++;
        return;
    }
    case 1:
        if (special_move_kind(w, ctx->rec_a, 0)) {
            if (w->dive_flags & dive_flags::Landed)
                stats_count(w, ctx->rec_a, hit_stat::Landed);
            w->state_step++;
        }
        [[fallthrough]];
    case 2:
        if (!(w->dive_flags & dive_flags::Landed))
            g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        aerial_push_apart(w, 0);
        aerial_step(w, ctx->rec_a, 1);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->dive_flags & dive_flags::Landed)
            wrestler_set_state_now(w, state::SettleAfterAnimation);
        else
            special_move_land(w);
        return;
    default:
        return;
    }
}




// N64 0x8013BE70: state 0xCF, the dive off the top of the cage (generic move 61), pose_flags 0x40 in the
// air.
// - Step 0: the leap (12843, tagged as probably an elbow drop off the cage).
// - Step 1: at its last frame the drop (step_vec down 8, 12844, location 0x01, a hit window open the
//   whole fall).
// - Step 2: the fall (bounds 4.0, the landing test until a hit, scratch_flags 0x01; 3 more a frame) to
//   161.5 (12845, hit window frames 1-2).
// - Step 3: the landing test, the slide (4.0, pose_flags 0x2000), bounds and the events after a hit; a miss
//   at its end costs the move's spirit and hurts w itself (generic move 25), then the settle.
void state_CF_cage_top_attack(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->pose_flags |= pose_flags::Airborne;
        wrestler_set_generic_move(w, 61);
        wrestler_set_anim(w, 12843, 14);
        w->state_step++;
        return;
    case 1:
        w->pose_flags |= pose_flags::Airborne;
        if (w->anim_frames_left != 1)
            return;
        w->step_vec = {0.0f, -8.0f, 0.0f};
        wrestler_set_anim(w, 12844, 9);
        w->location = location::InRing;
        w->anim_player.hit_start = 0;
        w->anim_player.hit_end = 255;
        wrestler_set_step(w, 2);
        return;
    case 2:
        w->pose_flags |= pose_flags::Airborne;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (!(w->scratch_flags & 1) && special_move_kind(w, ctx->rec_a, 0))
            w->scratch_flags |= 1;
        wrestler_translate(w, &w->step_vec);
        w->step_vec.y = (f32)((f64)w->step_vec.y + -3.0);
        if (!((f64)w->pos.y <= 161.5))
            return;
        w->pos.y = 161.5f;
        wrestler_set_anim(w, 12845, 9);
        w->anim_player.hit_start = 1;
        w->anim_player.hit_end = 2;
        w->state_step++;
        return;
    case 3:
        if (!(w->scratch_flags & 1) && special_move_kind(w, ctx->rec_a, 0))
            w->scratch_flags |= 1;
        w->pose_flags |= pose_flags::InMove;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->scratch_flags & 1) {
            move_event(ctx, 0);
            return;
        }
        if (w->anim_frames_left > 0)
            return;
        wrestler_add_spirit(w, mem_s8(w->move + 0x18));
        wrestler_set_generic_move(w, 25);
        hit_move_copy(w, w);
        apply_damage(w, w);
        wrestler_settle_pose(w);
        return;
    default:
        return;
    }
}

// N64 0x8013A9D4: state 0x0A, up on the turnbuckle (input_climb_turnbuckle, run_step).
// - Step 0 (weapon dropped, scratch_flags 0x01):
//   - along the apron the climb onto the turnbuckle (12093, or 12094 to the left when pose_flags 0x04 is
//     clear; the more agile 12095 / 12096 with pose_flags 0x1000, cleared either way; aux_timer 4 / 5),
//     step 2;
//   - from the ring the move's climb (12084 + climb_kind, climb_kind from record flag 0x08 and trait
//     trait PerchJump (0x1000000); a downed opponent gets the animation's length of escape time) with the slide
//     (pair_scripted_place), step 1.
// - Steps 1-2: R sets scratch_flags 0x02 (get down), the control stick pushed (stick_pushed) 0x04 (taunt).
// - Step 1: the slide.
// - Step 2: at its end the facing by climb_kind (0x8014D1F8, or 0x8014D208 from 2), the perch 12092
//   (squatting on the corner, ready to pounce; action_flags 0x01), step 3.
// - Step 3 (act_flags 0x02, action_flags 0x04, location 0x800, pose_flags 0x100), the perch:
//   - 0x04 while count_timer is below 150 taunts (move 233, step 6);
//   - it waits only while A / B / C-down is held, count_timer counting those frames (and the taunt's) up
//     to 150; with none held it goes on at once;
//   - a tag or the illegal man's way back with C-up / L;
//   - it gets down (0x02, by climb_kind 12090 / 12089 / 12098 / 12097, step 4) when told to; unable to
//     act or on end_flags 0x01, with the opponent in the ring; or, legal or the guest referee, under
//     over-the-top or cage rules with the opponent out of the ring;
//   - otherwise the dive by climb_check (states 0x79-0x7D), none also getting down.
// - Step 4: the climb down and events.
// - Step 5: the events (74).
// - Step 6: the taunt (act_flags 0x08, R gets down; object_spawn_for_move in mode 1 does
//   nothing), at its end the spirit,
//   misc_flags 0x80, back to the perch.
void state_0A_turnbuckle_perch(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0:
        weapon_release(w, 0);
        w->scratch_flags |= 1;
        if (w->location & location::OnApron) {
            s32 anim, climb_kind;
            if (w->pose_flags & pose_flags::CounterClockwise) {
                climb_kind = 4;
                anim = (w->pose_flags & pose_flags::RunningClimb) ? 12095 : 12093;
            } else {
                climb_kind = 5;
                anim = (w->pose_flags & pose_flags::RunningClimb) ? 12096 : 12094;
            }
            w->aux_timer = (u16)climb_kind;
            w->pose_flags &= (u16)~pose_flags::RunningClimb;
            wrestler_set_anim(w, anim, 3);
            w->state_step = 2;
            return;
        }
        {
            wrestler_start_move(w, ctx->slot, w->move_num);
            s32 climb_kind = ((mem_u32(w->move + 0x20) & 8) ? 0 : 2) + (mem_u8(w->attrs + offsetof(WrestlerAttrs, traits)) & (trait::PerchJump >> 24));  // the top byte of the word
            w->aux_timer = (u16)climb_kind;
            wrestler_set_anim(w, 12084 + climb_kind, 2);
            if (o->action_flags & action_flags::Down)
                o->escape = (s16)(o->escape + w->anim_player.frame_count);
            pair_scripted_place(w, nullptr);
            w->state_step++;
        }
        [[fallthrough]];
    case 1:
        if (ctx->pressed & btn::R)
            w->scratch_flags |= 2;
        if (ctx->stick_pushed)
            w->scratch_flags |= 4;
        if (!pair_slide_step(w, nullptr))
            return;
        w->state_step = (w->scratch_flags & 1) ? w->state_step + 1 : 5;
        return;
    case 2: {
        w->act_flags |= act_flags::Climbing;
        if (ctx->pressed & btn::R)
            w->scratch_flags |= 2;
        if (ctx->stick_pushed)
            w->scratch_flags |= 4;
        if (w->anim_frames_left > 0)
            return;
        s32 climb_kind = (s16)w->aux_timer;
        if (climb_kind >= 0 && climb_kind < 2)
            w->facing = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)w->dir);
        else if (climb_kind >= 2 && climb_kind < 6)
            w->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)w->dir);
        wrestler_set_anim(w, 12092, 1);
        w->count_timer = 0;
        w->action_flags |= action_flags::Busy;
        w->state_step++;
        return;
    }
    case 3: {
        w->act_flags |= act_flags::Perched;
        w->action_flags |= action_flags::Aerial;
        w->location |= location::AtCornerPost;
        w->pose_flags |= pose_flags::HeadLook;
        if (match_play_stopped())
            w->scratch_flags |= 2;
        if (ctx->pressed & btn::R)
            w->scratch_flags |= 2;
        if (ctx->stick_pushed)
            w->scratch_flags |= 4;
        if (!(w->scratch_flags & 2)) {
            if ((w->scratch_flags & 4) && (s16)w->count_timer < 150) {
                w->scratch_flags &= 0xFFFB;
                wrestler_start_move(w, ctx->slot, 233);
                wrestler_set_anim(w, move_anim_id(w, 0), 1);
                spirit_update(w, 5);
                w->misc_flags &= (u16)~misc_flags::TauntDone;
                taunt_hold_opponent(ctx);
                w->state_step = 6;
                return;
            }
            if ((ctx->pressed & (btn::L | btn::CUp)) && !(w->role_flags & role_flags::Legal)) {
                if (tag_try_partner(ctx) || apron_partner_start(w))
                    return;
            }
            if (ctx->buttons & (btn::A | btn::B | btn::CDown)) {
                w->count_timer = (u16)(w->count_timer + 1);
                if ((s16)w->count_timer < 150)
                    return;
            }
        }
        if (!wrestler_may_act(w) && (o->location & location::InRing))
            w->scratch_flags |= 2;
        if ((w->end_flags & end_flags::Out) && (o->location & location::InRing))
            w->scratch_flags |= 2;
        if (((g_match_rules & match_rules::OverTheTop) || (g_match_type & match_type::Cage)) && (o->location & (location::OnApron | location::OnFloor | location::CageWall)) && (w->role_flags & (role_flags::GuestReferee | role_flags::Legal)))
            w->scratch_flags |= 2;
        if (w->scratch_flags & 2) {
            static const s16 kDown[6] = {12090, 12090, 12089, 12089, 12098, 12097};
            u32 climb_kind = (u32)(s32)(s16)w->aux_timer;
            // Out of range the original (0x8013AEAC, beql past the table at 0x80151AB0) passes s1 as it came
            // into the function, a callee-saved register the caller left, to wrestler_set_anim. Not reached:
            // step 0 writes aux_timer (0-3 from the ring, 4 / 5 from the apron) and no routine run in steps 1-3 or 6
            // does. Of the entries at step 3, state_30_settle writes 0; 0x93 and 0x95 write nothing, but both come from
            // the perch, so the climb's own number is still there.
            if (climb_kind >= 6)
                NM_UNDECOMPILED("state_0A: getting down with an out-of-range aux_timer");
            wrestler_set_anim(w, kDown[climb_kind], 1);
            w->state_step++;
            return;
        }
        s32 move_id = climb_check(w, o);
        if (!move_id) {
            w->scratch_flags |= 2;
            return;
        }
        wrestler_start_move(w, ctx->slot, move_id);
        s32 new_state;
        switch (move_id) {
        case 256: case 257: new_state = state::TurnbuckleDiveMoves256And257; break;
        case 263: case 264: new_state = state::TurnbuckleDiveMoves263And264; break;
        case 261: case 262: new_state = state::TurnbuckleDiveMoves261And262; break;
        case 279: new_state = state::TurnbuckleDiveMove279; break;
        case 280: new_state = state::TurnbuckleDiveMove280; break;
        default:
            // The original (0x8013AF30, or a 0x80151AC8 entry to 0x8013AF70) passes s3 as it came into the
            // function, a callee-saved register the caller left, to wrestler_set_state_now. Not reached:
            // climb_check (0x8013A738) returns only 0 (handled above), 256, 257, 261-264, 279 or 280.
            NM_UNDECOMPILED("state_0A: a dive of no state");
        }
        wrestler_set_state_now(w, new_state);
        return;
    }
    case 4:
        w->act_flags |= act_flags::ClimbingDown;
        if (w->anim_frame < w->anim_player.busy_start) {
            w->action_flags |= action_flags::Aerial;
            w->location |= location::AtCornerPost;
        }
        move_event(ctx, 0);
        return;
    case 5:
        move_event(ctx, 74);
        return;
    case 6:
        object_spawn_for_move(w, nullptr, 1);
        w->act_flags |= act_flags::Taunting;
        w->count_timer = (u16)(w->count_timer + 1);
        w->action_flags |= action_flags::Aerial;
        w->location |= location::AtCornerPost;
        if (ctx->pressed & btn::R)
            w->scratch_flags |= 2;
        if (w->anim_frames_left > 0)
            return;
        w->misc_flags |= misc_flags::TauntDone;
        hit_move_copy(w, w);
        spirit_exchange(w, o, w);
        wrestler_set_anim(w, 12092, 1);
        w->state_step = 3;
        return;
    default:
        return;
    }
}

// N64 0x8013C164: states 0x79-0x7D, the dive off the turnbuckle (or a ladder, dive_flags 0x80), action_flags
// 0x04 throughout.
// - Step 0: the aim (the move's animation, set for dive_aim to read its flight frames and replaced at once
//   by 12091, which plays through the turn).
// - Step 1: the turn to lockup_facing (136 a frame), then the move's animation: the leap.
// - Step 2: the landing test into dive_hit:
//   - dive_flags 0x02 dives kind 14 (a held opponent marked lying for it): on a wrestler lying or in a
//     grapple pair dive_flags 0x08 and either breaks the pair up (0x20) or adds 30 to its count_timer; on
//     one standing 0x0C and dive_land_hit (not reached with the game's data: these dives have a one-frame window, on
//     which kind 14 takes only those lying);
//   - 0x7C / 0x7D kind 15 with dive_land_hit;
//   - the others kind 13, with dive_counter first.
// - Steps 2-3: the push-apart (aerial_push_apart, not dive_flags 0x02) and the flight
//   (aerial_step). At its end pos.y 90 in the
//   ring, on the apron or at raised place 0x40, else 0.
//   - dive_flags 0x02 dives: a miss 5 (style 3); a 0x04 hit, step 4 (style 4); with 0x10 the target
//     rolls clear (0x31 step 7) and the dive misses: step 6 (style 2) with record flag 0x10 when it
//     faces up, else 5 (style 3); record flag 0x200
//     moves that land from the side (683-1365 off the target's facing, not cut short, on the opponent,
//     face up) go into the pin pair (0x44 / 0x45 step 3), else 0x63 on the target (x1.25 damage from a
//     ladder), step 4.
//   - Others at the end the settle by end pose (0x30, with a hit) or special_move_land.
// - Steps 4-6: the push-apart (aerial_push_apart), bounds, a table breaking (move_table_break).
//   - Step 4: the events (0x80).
//   - Step 5: special_move_land at the end.
//   - Step 6: at the end hurts w too (generic move 26 from the opponent), then the settle.
void state_79_dive(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->action_flags |= action_flags::Aerial;
    auto hit_copy = [&](Wrestler *d) {
        hit_move_copy(w, d);
        if (w->dive_flags & dive_flags::FromLadder)
            d->hit_move.damage = (u8)(s32)((f64)(s8)d->hit_move.damage * 1.25);
    };
    switch (w->state_step) {
    case 0: {
        s32 mode = (w->location & location::OnLadder) ? 0 : 1;
        w->dive_flags = 0;
        wrestler_set_anim(w, move_anim_id(w, 0), mode);
        dive_aim(w, o);
        wrestler_set_anim(w, 12091, mode ? 1 : 9);
        w->state_step++;
        return;
    }
    case 1:
        if (!wrestler_turn_toward(w, w->lockup_facing, 136, 0))
            return;
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        w->state_step++;
        return;
    case 2: {
        s32 target;
        if (w->dive_flags & dive_flags::DownedTargetDive) {
            if (o->action_flags & action_flags::InHold) {
                o->action_flags |= action_flags::Down;
                g_wrestlers[o->opponent].action_flags |= action_flags::Down;
                target = strike_hit_test(w, 0, 14);
                o->action_flags &= (u16)~action_flags::Down;
                g_wrestlers[o->opponent].action_flags &= (u16)~action_flags::Down;
            } else {
                target = strike_hit_test(w, 0, 14);
            }
        } else {
            target = strike_hit_test(w, 0, (u32)(w->state - state::TurnbuckleDiveMove279) < 2 ? 15 : 13);
        }
        w->dive_hit = target;
        if (target != -1) {
            if (target >= 100) {
                if (!(w->dive_flags & dive_flags::FromLadder))
                    knock_object(w, target - 100);
            } else {
                Wrestler *d = &g_wrestlers[target];
                if (w->dive_flags & dive_flags::DownedTargetDive) {
                    u8 ea_flags = w->dive_flags;
                    w->dive_flags = ea_flags | dive_flags::Landed;
                    if (d->action_flags & (action_flags::Down | action_flags::InHold)) {
                        switch (d->state) {
                        case state::PinAttacker: case state::GroundHoldAttacker: case state::PinFromMoveAttacker:
                            d->state_flags |= state_flags::BrokenUp;
                            w->dive_flags |= dive_flags::BrokeUpPair;
                            break;
                        case state::PinDefender: case state::GroundHoldDefender: case state::PinFromMoveDefender:
                            g_wrestlers[d->opponent].state_flags |= state_flags::BrokenUp;
                            w->dive_flags |= dive_flags::BrokeUpPair;
                            break;
                        default:
                            d->count_timer = (u16)(d->count_timer + 30);
                            break;
                        }
                    } else {
                        w->dive_flags = ea_flags | (dive_flags::HitStanding | dive_flags::Landed);
                        dive_land_hit(w, d);
                    }
                } else if ((u32)(w->state - state::TurnbuckleDiveMove279) < 2) {
                    w->dive_flags |= dive_flags::Landed;
                    dive_land_hit(w, d);
                } else if (!dive_counter(d, w)) {
                    w->dive_flags |= dive_flags::Landed;
                    dive_land_hit(w, d);
                }
            }
            w->state_step++;
        }
        [[fallthrough]];
    }
    case 3: {
        if (!(w->dive_flags & dive_flags::Landed))
            g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        if (!(w->dive_flags & dive_flags::DownedTargetDive))
            aerial_push_apart(w, 0);
        aerial_step(w, o, 0);
        if (w->anim_frames_left > 0)
            return;
        w->pos.y = (w->location & (location::InRing | location::OnApron | location::Place40)) ? 90.0f : 0.0f;
        u8 ea_flags = w->dive_flags;
        if (!(ea_flags & dive_flags::DownedTargetDive)) {
            anim_end_apply(w);
            if (ea_flags & dive_flags::Landed) {
                stats_count(w, o, hit_stat::Landed);
                wrestler_set_state_now(w, state::SettleAfterAnimation);
            } else {
                special_move_land(w);
            }
            return;
        }
        if (!(ea_flags & dive_flags::Landed)) {
            wrestler_set_anim(w, move_anim_id(w, 3), 1);
            w->state_step = 5;
            return;
        }
        Wrestler *d = &g_wrestlers[w->dive_hit];
        if (ea_flags & dive_flags::HitStanding) {
            wrestler_set_anim(w, move_anim_id(w, 4), 1);
            w->state_step = 4;
            return;
        }
        if (ea_flags & dive_flags::TargetKeptDown) {
            wrestler_set_state_now(d, state::LyingDown);
            d->state_step = 7;
            d->opponent = ctx->slot;
            if (!(d->pose_flags & pose_flags::FaceDown) && (mem_u32(w->move + 0x20) & 0x10)) {
                wrestler_set_anim(w, move_anim_id(w, 2), 1);
                w->state_step = 6;
                return;
            }
            wrestler_set_anim(w, move_anim_id(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (mem_u32(w->move + 0x20) & 0x200) {
            if (!(ea_flags & dive_flags::BrokeUpPair)) {
                if (ctx->slot != d->partner)
                    d->opponent = ctx->slot;
                d->pair_other = ctx->slot;
                u32 facing_diff = (u32)abs_i(angle_diff(w->lockup_facing, o->facing));
                if (!(w->dive_flags & dive_flags::ReachCut) && w->dive_hit == ctx->slot_a && !(d->pose_flags & pose_flags::FaceDown) && facing_diff - 683 < 683) {
                    wrestler_set_anim(w, move_anim_id(w, 1), 1);
                    w->action_flags |= action_flags::Busy;
                    w->update_flags |= (update_flags::Updated | update_flags::PairLeader);
                    o->action_flags |= action_flags::Busy;
                    o->update_flags |= update_flags::Updated;
                    w->pair_slot = ctx->slot_a;
                    stats_count(w, o, hit_stat::Landed);
                    wrestler_set_state(w, state::PinAttacker);
                    wrestler_set_state(o, state::PinDefender);
                    w->state_step = 3;
                    o->state_step = 3;
                    return;
                }
                hit_copy(d);
                wrestler_set_state_now(d, state::HitWhileDown);
            }
            wrestler_set_anim(w, move_anim_id(w, 4), 1);
            w->state_step = 4;
            return;
        }
        wrestler_set_anim(w, move_anim_id(w, 1), 1);
        if (!(w->dive_flags & dive_flags::BrokeUpPair)) {
            hit_copy(d);
            wrestler_set_state_now(d, state::HitWhileDown);
            if (ctx->slot != d->partner)
                d->opponent = ctx->slot;
            d->pair_other = ctx->slot;
        }
        w->state_step = 4;
        return;
    }
    case 4:
        aerial_push_apart(w, 1);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_table_break(w);
        move_event(ctx, 128);
        return;
    case 5:
        aerial_push_apart(w, 1);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_table_break(w);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        special_move_land(w);
        return;
    case 6:
        aerial_push_apart(w, 1);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_table_break(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 26);
        hit_move_copy(w, w);
        if (w->dive_flags & dive_flags::FromLadder)
            w->hit_move.damage = (u8)(s32)((f64)(s8)w->hit_move.damage * 1.25);
        apply_damage(o, w);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    default:
        return;
    }
}

// The tail of 0x73, 0x74 and 0x77: the aerial in flight, then the landing.
static void apron_aerial_tail(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (!(w->dive_flags & dive_flags::Landed))
        g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
    aerial_push_apart(w, 0);
    aerial_step(w, o, 1);
    if (w->anim_frames_left <= 0) {
        anim_end_apply(w);
        if (w->dive_flags & dive_flags::Landed)
            wrestler_set_state_now(w, 48);
        else
            special_move_land(w);
    }
}

// N64 0x8013B704: A from the apron at an opponent in the ring: the current move as an aerial.
void state_77_apron_to_ring_move(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (w->state_step == 0) {
        w->dive_flags = 0;
        wrestler_start_move(w, ctx->slot, w->move_num);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step++;
        return;
    }
    if (w->state_step == 1) {
        if (special_move_kind(w, o, 1)) {
            if (w->dive_flags & dive_flags::Landed)
                stats_count(w, o, hit_stat::Landed);
            w->state_step++;
        }
    } else if (w->state_step != 2) {
        return;
    }
    apron_aerial_tail(ctx);
}

// N64 0x8013B34C: 0x73 / 0x74: an aerial at an opponent down in the ring, off the ropes (0x73, move 269)
// or the corner (0x74, move 270); a downed target gets half its lead-in as escape.
void state_73_ropes_aerial(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        w->dive_flags = 0;
        wrestler_start_move(w, ctx->slot, w->state == state::RopesAerial ? 269 : 270);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        if (o->action_flags & action_flags::Down)
            o->escape += w->anim_player.hit_start >> 1;
        pair_scripted_place(w, nullptr);
        w->state_step++;
        return;
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2:
        if (special_move_kind(w, o, 1)) {
            if (w->dive_flags & dive_flags::Landed)
                stats_count(w, o, hit_stat::Landed);
            w->state_step++;
        }
        apron_aerial_tail(ctx);
        return;
    case 3:
        apron_aerial_tail(ctx);
        return;
    default:
        return;
    }
}

// N64 0x8013B0B4: up on the ropes.
// - With attrs +0x38 0x1000 (12103): on to a springboard aerial (move 268, kind 5).
// - Else anim_pick(ctx, 0, 0) while sliding into place, then 12104 (stepping up onto the ropes to taunt
//   someone outside the ring) with fixed bounds along the side.
void state_72_rope_taunt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        w->dive_flags = 0;
        wrestler_set_anim(w, (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1000) ? 12103 : anim_pick(ctx, 0, 0), 2);
        pair_scripted_place(w, nullptr);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        if (!pair_slide_step(w, nullptr))
            return;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1000) {
            w->state_step++;
            return;
        }
        wrestler_set_anim(w, 12104, 2);
        u32 zone = w->zone_info;
        Vec3 normal = {mem_f32(zone + 24), mem_f32(zone + 28), mem_f32(zone + 32)};
        w->wall_push_dirs = wall_push_mask(&normal);
        if (w->wall_push_dirs & 0x300)
            w->bounds_override = A_WALLSET_X230;
        if (w->wall_push_dirs & 0xC00)
            w->bounds_override = A_WALLSET_Z230;
        w->state_step = 5;
        return;
    }
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_start_move(w, ctx->slot, 268);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        w->state_step++;
        return;
    case 3:
        if (special_move_kind(w, o, 0)) {
            if (w->dive_flags & dive_flags::Landed)
                stats_count(w, o, hit_stat::Landed);
            w->state_step++;
        }
        [[fallthrough]];
    case 4:
        if (!(w->dive_flags & dive_flags::Landed))
            g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        aerial_push_apart(w, 0);
        aerial_step(w, o, 1);
        wrestlers_knock_off_apron(w, hit_flags::OffApron);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            if (w->dive_flags & dive_flags::Landed)
                wrestler_set_state_now(w, 48);
            else
                special_move_land(w);
        }
        return;
    case 5:
        wrestler_move_step_b(w, w->wall_push_dirs, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0x4B);
        return;
    default:
        return;
    }
}

}  // namespace nm
