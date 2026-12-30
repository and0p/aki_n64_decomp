// Running: the run (state 0x03), the rope rebound (0x04), the settle state after an animation
// (0x30), and the run's helpers (start, step, collisions, exits, buttons).
#include "nm_funcs.h"

namespace nm {

namespace {

enum : u32 {
    A_RUN_DIR = 0x801590D0,   // s32[4]: each slot's run direction
};

s32 side_angle(s32 side) { return mem_s32(A_SIDE_ANGLES + 4 * side); }
s32 side_back(s32 side) { return mem_s32(A_SIDE_IN_ANGLES + 4 * side); }
s32 anim_turn(const Wrestler *w) { return w->anim_player.yaw_delta; }

}  // namespace

// ---- d-pad helpers ----

// N64 0x80132F90: the diagonal as a corner (0 up-right, 1 down-right, 2 down-left, 3 up-left), or -1.
s32 dpad_diagonal_quadrant(u16 buttons) {
    u16 dpad = buttons & btn::DPad;
    s32 corner = dpad != (btn::DUp | btn::DRight) ? ring_corner::None : ring_corner::FarRight;
    if (dpad == (btn::DDown | btn::DRight)) corner = ring_corner::NearRight;
    if (dpad == (btn::DDown | btn::DLeft)) corner = ring_corner::NearLeft;
    if (dpad == (btn::DUp | btn::DLeft)) corner = ring_corner::FarLeft;
    return corner;
}

// N64 0x80132EEC: the d-pad as a ring side (0 up, 1 right, 2 down, 3 left), or -1.
s32 dpad_to_side(u16 buttons) {
    if (buttons & btn::DUp) return ring_side::Far;
    if (buttons & btn::DRight) return ring_side::Right;
    if (buttons & btn::DDown) return ring_side::Near;
    return (buttons & btn::DLeft) ? ring_side::Left : ring_side::None;
}

// ---- probes ----

// N64 0x8012BF50: the slot the wrestler would overlap after moving by offset (it is moved back).
s32 wrestler_probe_contact(Wrestler *w, const Vec3 *offset, s32 exclude) {
    Vec3 move = {0.0f, 0.0f, 0.0f};
    if (offset)
        move = *offset;
    wrestler_translate(w, &move);
    s32 contact = wrestler_push_apart(w, nullptr, 0.0f, 0, exclude, 0);
    move.x = -move.x;
    move.y = -move.y;
    move.z = -move.z;
    wrestler_translate(w, &move);
    return contact;
}

// N64 0x8012C884: the walls the wrestler would touch after moving by offset (it is moved back).
u16 wrestler_probe_walls(Wrestler *w, u32 joints, const Vec3 *offset) {
    wrestler_translate(w, offset);
    u16 dirs = keep_in_bounds(w, nullptr, nullptr, 1.0f, nullptr, nullptr, nullptr, 0, joints, 0);
    Vec3 back = {-offset->x, -offset->y, -offset->z};
    wrestler_translate(w, &back);
    return dirs;
}

// N64 0x80132700: where a line from `start` at `angle` meets the rope square (x / z +-230, y 90);
// returns that point's ring zone.
s32 side_point(const Vec3 *start, s32 angle, Vec3 *out) {
    Vec3 point;
    if (angle == 0) {
        point.x = start->x;
        point.z = 230.0f;
    } else if (angle == 1024) {
        point.x = 230.0f;
        point.z = start->z;
    } else if (angle == 2048 || angle == -2048) {
        point.x = start->x;
        point.z = -230.0f;
    } else if (angle == -1024) {
        point.x = -230.0f;
        point.z = start->z;
    } else {
        f32 zline = (u32)(angle + 1023) < 2047 ? 230.0f : -230.0f;
        f32 dist = absf(zline - start->z);
        dist = absf(dist / cosf_n64(angle_to_float(angle)));
        f32 x = dist * sinf_n64(angle_to_float(angle)) + start->x;
        if (-230.0 <= (f64)x && (f64)x <= 230.0) {
            point.x = x;
            point.z = zline;
        } else {
            f32 xline = angle < 0 ? -230.0f : 230.0f;
            dist = absf(xline - start->x);
            dist = absf(dist / sinf_n64(angle_to_float(angle)));
            f32 z = dist * cosf_n64(angle_to_float(angle)) + start->z;
            point.x = xline;
            point.z = z;
        }
    }
    point.y = 90.0f;
    if (out)
        *out = point;
    return ring_zone_of(&point);
}

// N64 0x80110308: running at side w->dir from close to it (past 150), facing away from it.
s32 run_toward_ropes_check(const Wrestler *w) {
    if (!(w->location & location::InRing))
        return 0;
    s32 near = 0;
    switch (w->dir) {
    case ring_side::Far: near = 150.0 < (f64)w->pos.z; break;
    case ring_side::Right: near = 150.0 < (f64)w->pos.x; break;
    case ring_side::Near: near = (f64)w->pos.z < -150.0; break;
    case ring_side::Left: near = (f64)w->pos.x < -150.0; break;
    default: break;
    }
    if (!near)
        return 0;
    return abs_i(angle_diff(side_back(w->dir), w->facing)) < 967;
}

// ---- the helpers the run reaches ----

// N64 0x80110880: the whipped runner's reversal try (returns 0).
// - It needs: in the ring, not role_flags 0x01, the trait attrs +0x34 0x2000, whipped (run_flags 0x20),
//   in finisher mode or against a whipper who is not, running into a corner (run_flags 0x08 ToCorner),
//   not after a hop-over (0x80) and not tried yet (scratch_flags 0x01).
// - A press of A / B / L / R 75.27-175.27 from the ring corner it runs toward (A_RING_CORNERS
//   0x8014D1A8 by dir) uses the try.
// - A chance_roll of kind 3 then sets run_flags 0x800 (A) or 0x400 (the others).
s32 whip_run_inputs(Wrestler *w, Wrestler *opp, u16 pressed) {
    if (!(w->location & location::InRing) || (w->role_flags & role_flags::RingsideAlly) || !(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
        return 0;
    u32 side_addr = A_RING_CORNERS + 12u * (u32)w->dir;
    Vec3 side = {mem_f32(side_addr), mem_f32(side_addr + 4), mem_f32(side_addr + 8)};
    f32 dist = dist_to(&w->point_120, &side);
    if (!(w->run_flags & run_flags::Whipped))
        return 0;
    if (!(w->meter_flags & meter_flags::FinisherMode) && (opp->meter_flags & meter_flags::FinisherMode))
        return 0;
    if ((w->scratch_flags & 1) || (w->run_flags & (run_flags::ToCorner | run_flags::AfterHop)) != run_flags::ToCorner || !(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return 0;
    if (!(75.26911943162372 <= (f64)dist) || !((f64)dist <= 175.26911943162372))
        return 0;
    w->scratch_flags |= 1;
    if (chance_roll(w, nullptr, 3))
        w->run_flags |= (pressed & btn::A) ? run_flags::CornerStrikeReversal : run_flags::CornerTurnReversal;
    return 0;
}
// N64 0x80111918: along the side of w->dir, the running axis of point_120.
// - mode 0: 1 when 130-180 out on the side's way.
// - Otherwise: past 180 either way, set back to 180 and 1.
s32 run_corner_stop(Wrestler *w, s32 mode) {
    f32 axis = 0.0f;
    s32 near = 0;
    switch (w->dir) {
    case ring_side::Far: axis = w->point_120.z; near = 130.0 <= (f64)axis && (f64)axis < 180.0; break;
    case ring_side::Right: axis = w->point_120.x; near = 130.0 <= (f64)axis && (f64)axis < 180.0; break;
    case ring_side::Near: axis = w->point_120.z; near = (f64)axis <= -130.0 && -180.0 < (f64)axis; break;
    case ring_side::Left: axis = w->point_120.x; near = (f64)axis <= -130.0 && -180.0 < (f64)axis; break;
    default: break;
    }
    if (!mode)
        return near;
    f64 out = (f64)absf(axis);
    if (!(180.0 <= out))
        return 0;
    Vec3 back = {0.0f, 0.0f, 0.0f};
    switch (w->dir) {
    case ring_side::Far: back.z = (f32)(180.0 - out); break;
    case ring_side::Right: back.x = (f32)(180.0 - out); break;
    case ring_side::Near: back.z = (f32)(out - 180.0); break;
    case ring_side::Left: back.x = (f32)(out - 180.0); break;
    default: break;
    }
    wrestler_translate(w, &back);
    return 1;
}
// N64 0x80120398: 1 when the wrestler may leave the ring: a ringside ally or run-in (role_flags
// 0x03), one whose end flags have 0x01, or anyone unless match rule 0x400 (over the top).
s32 may_leave_ring(Wrestler *w) {
    if (w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn))
        return 1;
    if (w->end_flags & end_flags::Out)
        return 1;
    return (g_match_rules & match_rules::OverTheTop) ? 0 : 1;
}

// ---- collisions while running ----

// N64 0x801211F8: knocks wrestlers standing on the apron off it (state 0x70) when w, rebounding off
// the ropes or in a flying move (states 0x04, 0x71, 0x72), passes within 66.
// - The NoDamage bit it sets has no effect here: only state_2D and state_35 read it, and this goes straight to 0x70,
//   which applies the fall's landing damage (generic move 23 / 24) regardless.
void wrestlers_knock_off_apron(Wrestler *w, u32 bits) {
    for (s32 i = 0; i < 4; i++) {
        if (i == w->slot)
            continue;
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)
            continue;
        u16 loc = o->location;
        if (!(loc & location::OnApron) || (loc & location::InRing) || (o->action_flags & action_flags::Busy) || (loc & location::AtCornerPost))
            continue;
        if (!((f64)dist_to(&w->point_120, &o->point_120) <= 66.0))
            continue;
        wrestler_set_state_free(o, state::KnockedOverTopRope);
        o->hit_flags = bits | hit_flags::NoDamage;
        o->pair_other = w->slot;
    }
}

// N64 0x8012E2D8: 1 / 2 whether b is in front of / behind a, | 4 / 8 whether a is in front of /
// behind b.
u16 relative_position(const Wrestler *a, const Wrestler *b) {
    s32 a_to_b = angle_to(&a->point_120, &b->point_120);
    u16 bits = abs_i(angle_diff(a->facing, a_to_b)) < 1025 ? 1 : 2;
    if (abs_i(angle_diff(b->facing, angle_add(a_to_b, 2048))) < 1025)
        bits |= 4;
    else
        bits |= 8;
    return bits;
}

// N64 0x801117E4: with C-down held, a downed wrestler ahead of the runner: 1 the leap over it
// (it becomes the leap_over_slot), 2 when it already is.
s32 run_target_downed(Wrestler *w, Wrestler *o, u16 held) {
    if (w->run_flags & run_flags::Whipped)
        return 0;
    if (!(held & btn::CDown))
        return 0;
    if (!(w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
        return 0;
    if (!(o->action_flags & action_flags::Down))
        return 0;
    if (w->leap_over_slot == o->slot)
        return 2;
    s32 heading = (w->run_flags & run_flags::StartupTurn) ? w->run_dir_copy : w->facing;
    if (!(abs_i(angle_diff(angle_to(&w->point_120, &o->point_120), heading)) < 682))
        return 0;
    w->leap_over_slot = o->slot;
    if (w->run_flags & run_flags::StartupTurn)
        w->facing = w->run_dir_copy;
    return 1;
}

// N64 0x801112F0: what the runner runs into (another wrestler, a ladder). 1 when it took over.
s32 run_collide(Wrestler *w, s32 mode, u16 held) {
    s32 contact = wrestler_probe_contact(w, nullptr, -1);
    w->bumped_slot = contact;
    if (contact == -1) {
        w->leap_over_slot = contact;
        return 0;
    }
    if (!(contact < 100)) {
        // An object: a whipped runner (run_flags 0x20) into a ladder hurts itself (generic move 92, knocked
        // back 0x35, or knocked down 0x2D one time in ten) and knocks it (object_set_motion 10, or 11
        // with 0x40). An unwhipped run into one only shakes it. Both that
        // and a whipped run into another object stop the run (0x03 step 3).
        s32 object = w->contact - 100;
        u32 object_addr = A_OBJECTS + 180u * (u32)object;
        if (!(w->run_flags & run_flags::Whipped)) {
            object_set_motion(object, 0, nullptr);
        } else if (mem_s32(object_addr + 4) == 25) {
            wrestler_set_generic_move(w, 92);
            hit_move_copy(w, w);
            w->strike_flags = 0;
            w->hit_flags = hit_flags::IntoWall;
            wrestler_set_state_now(w, chance_check(100) ? state::KnockedDown : state::KnockedBack);
            s32 kind = (w->run_flags & run_flags::StrongWhip) ? 11 : 10;
            Vec3 pos = {mem_f32(object_addr + 0x44), mem_f32(object_addr + 0x48), mem_f32(object_addr + 0x4C)}, push;
            vec_from_angle(angle_to(&w->point_120, &pos), 1.0f, &push);
            object_set_motion(object, kind, &push);
            return 1;
        }
        wrestler_set_state_now(w, state::Running);
        w->state_step = 3;
        return 1;
    }
    Wrestler *o = &g_wrestlers[contact];
    w->pose_flags &= (u16)~pose_flags::FromBehind;
    o->pose_flags &= (u16)~pose_flags::FromBehind;
    u16 relative = relative_position(w, o);
    if (relative & 2)
        w->pose_flags |= pose_flags::FromBehind;
    if (relative & 8)
        o->pose_flags |= pose_flags::FromBehind;
    if (o->action_flags & action_flags::Running) {
        // Two runners.
        if (w->location & location::OnApron) {
            wrestler_set_state_free(w, state::KnockedDown);
            wrestler_set_state_free(o, state::KnockedDown);
            w->strike_flags = 0;
            w->hit_flags = (hit_flags::OffApron | hit_flags::NoDamage);
            w->pair_other = o->slot;
            o->strike_flags = 0;
            o->hit_flags = (hit_flags::OffApron | hit_flags::NoDamage);
            o->pair_other = w->slot;
            return 1;
        }
        weapon_release(w, 0);
        weapon_release(o, 0);
        wrestler_set_state(w, state::RunnerBump);
        wrestler_set_state(o, state::RunnerBump);
        return 1;
    }
    if ((u32)(o->state - state::Blocking) < 2 && !(o->pose_flags & pose_flags::FromBehind)) {
        // Into a blocker facing it.
        weapon_release(w, 0);
        wrestler_set_state(w, state::RunnerBump);
        wrestler_set_state(o, state::BlockHit);
        o->state_step = 2;
        return 1;
    }
    if (w->run_flags & run_flags::Whipped) {
        // A whipped runner: an opponent slumped in the corner is knocked (hit_flags 0x04); one flagged
        // frame_flags 0x10 gets 0x70, knocked over the ropes; one on a ladder is knocked off (0xB2) and the
        // runner is hurt (generic move 92, knocked back 0x35, or knocked down 0x2D one time in ten).
        if (o->state == state::SlumpedInCorner) {
            wrestler_set_state(w, state::RunnerBump);
            wrestler_set_state_free(o, state::KnockedDown);
            o->strike_flags = 0;
            o->hit_flags = hit_flags::CornerKnockdown;
            return 1;
        }
        if (o->frame_flags & frame_flags::DrapedOnRopes) {
            wrestler_set_state(w, state::RunnerBump);
            wrestler_set_state_now(o, state::KnockedOverTopRope);
            o->scratch_flags |= 1;
            return 1;
        }
        if (o->location & location::OnLadder) {
            wrestler_set_generic_move(w, 92);
            hit_move_copy(w, w);
            w->strike_flags = 0;
            w->hit_flags = hit_flags::IntoWall;
            wrestler_set_state_now(w, chance_check(100) ? state::KnockedDown : state::KnockedBack);
            wrestler_set_state_free_now(o, state::LadderHit);
            o->scratch_flags |= (w->run_flags & run_flags::StrongWhip) ? 7 : 5;
            return 1;
        }
    }
    s32 down = run_target_downed(w, o, held);
    if (down == 1) {
        weapon_release(w, 0);
        wrestler_set_state_now(w, state::RunningLeapOverDownedOpponent);
        return 1;
    }
    if (down != 0)
        return 0;
    if ((w->run_flags & run_flags::AfterHop) && contact == w->pair_other && g_wrestlers[contact].state == state::DuckingRunner)
        return 0;
    if (o->state == state::DuckingRunner && (o->scratch_flags & 1))
        return 0;
    if (!(w->location & location::OnApron)) {
        wrestler_set_state_now(w, state::Running);
        w->state_step = 3;
        return 1;
    }
    if (!(o->action_flags & action_flags::Busy) && !(o->location & location::AtCornerPost)) {
        // From the apron into a standing wrestler: both go down.
        wrestler_set_state_free(w, state::KnockedDown);
        w->strike_flags = 0;
        w->hit_flags = (hit_flags::ApronFall | hit_flags::NoDamage);
        wrestler_set_state_free(o, state::KnockedDown);
        o->strike_flags = 0;
        o->hit_flags = (hit_flags::OffApron | hit_flags::NoDamage);
        o->pair_other = w->slot;
        return 1;
    }
    if (mode != 0) {
        wrestler_set_state_now(w, state::Running);
        w->state_step = 3;
        return 1;
    }
    w->reversal_flags |= 2;
    w->step_vec.x = 0.0f;
    w->step_vec.z = 0.0f;
    return 0;
}

// N64 0x80110A90: while running, leaving or entering the ring, or getting on or off a raised
// place (C-up / C-down at a wall that allows it), or shaking the cage wall (C-right).
s32 run_exit_check(WrestlerCtx *ctx, s32 angle) {
    Wrestler *w = ctx->self;
    Vec3 probe;
    if ((g_match_type & match_type::Cage) && (w->location & location::InRing) && !(w->run_flags & run_flags::Whipped) && (ctx->buttons & btn::CRight)) {
        vec_from_angle(angle, 45.0f, &probe);
        if (wrestler_probe_walls(w, 2, &probe)) {
            wrestler_set_state_now(w, state::CageShake);
            return 1;
        }
    }
    if (w->location & location::OnApron)
        return 0;
    if (w->run_flags & (run_flags::ToCorner | run_flags::Whipped))
        return 0;
    vec_from_angle(angle, 50.0f, &probe);
    if (!wrestler_probe_walls(w, 2, &probe))
        return 0;
    u32 wall = w->zone_info;
    if (!(mem_u16(wall + 0x28) & 0x10))
        return 0;
    Vec3 normal = {mem_f32(wall + 0x18), mem_f32(wall + 0x1C), mem_f32(wall + 0x20)};
    if ((ctx->buttons & btn::CUp) && (w->run_flags & run_flags::Directed)) {
        if (g_match_type & match_type::Cage) {
            wrestler_set_state_now(w, state::DropDown);
            return 1;
        }
        u16 wall_type = mem_u16(wall + 0x26);
        bool can_exit = (wall_type & 2) != 0;
        if (!can_exit && (wall_type & 0x10))
            can_exit = illegal_check(w) || (g_match_type & match_type::Tag);
        if (can_exit && (f64)vec_cos_angle(&probe, &normal) < -0.999390827) {
            weapon_release(w, 0);
            wrestler_set_state_now(w, (mem_u16(w->zone_info + 0x26) & 2) ? state::RunOffEdge : state::RunOntoRaisedPlace);
            w->scratch_flags |= 1;
            return 1;
        }
    }
    if (g_match_type & match_type::Cage)
        return 0;
    if (!(ctx->buttons & btn::CDown))
        return 0;
    if (!((f64)vec_cos_angle(&probe, &normal) < -0.642787609))
        return 0;
    u16 wall_type = mem_u16(w->zone_info + 0x26);
    bool go;
    if ((wall_type & 2) && may_leave_ring(w) && (ctx->rec_a->location & (location::OnApron | location::OnFloor | location::OnTop | location::Place40)))
        go = true;
    else if ((wall_type & 0x10) && illegal_check(w))
        go = true;
    else
        go = (mem_u16(w->zone_info + 0x26) & 0x30E8) != 0;
    if (!go)
        return 0;
    wrestler_set_state_now(w, (mem_u16(w->zone_info + 0x26) & 0x10E2) ? state::RunOffEdge : state::RunOntoRaisedPlace);
    return 1;
}

// N64 0x801109D8: B at a downed opponent ahead: a running ground attack (0x62).
s32 run_attack_input(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::B))
        return 0;
    Wrestler *w = ctx->self, *o = ctx->rec_a;
    if (!(w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
        return 0;
    if (!(o->action_flags & action_flags::Down))
        return 0;
    s32 angle;
    if (!body_in_reach(w, o, 130.0f, &angle, 0))
        return 0;
    if (!(abs_i(angle_diff(angle, ctx->self->facing)) < 512))
        return 0;
    wrestler_set_state_now(ctx->self, state::RunningGroundAttack);
    return 1;
}

// N64 0x80110410: the buttons while running.
s32 run_inputs(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->run_flags & run_flags::Whipped) {
        whip_run_inputs(w, ctx->rec_a, ctx->pressed);
        return 0;
    }
    u32 traits38 = mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a));
    if (!(g_match_rules & match_rules::OverTheTop)) {
        if ((w->location & location::OnApron) && (ctx->rec_a->location & (location::OnFloor | location::Place40)) && (ctx->buttons & btn::A) && (traits38 & 0x10000)) {
            wrestler_set_state_now(w, state::ApronDiveMove272);
            return 1;
        }
        if ((w->location & location::InRing) && (ctx->rec_a->location & (location::OnFloor | location::Place40))) {
            s32 move = 0;
            if ((traits38 & 0x800) && ((ctx->buttons & btn::A) || ctx->stick_pushed) && (w->run_flags & (run_flags::Directed | run_flags::ToCorner)) == run_flags::Directed)
                move = 267;
            if ((traits38 & 0x200) && (ctx->buttons & btn::A) && !(w->run_flags & run_flags::Directed))
                move = 265;
            if ((traits38 & 0x400) && (ctx->buttons & btn::A) && (w->run_flags & run_flags::Directed))
                move = 266;
            if (move) {
                // In reach of the ropes ahead: within 180, 390 with the attrs' long reach, and at most 12 short of it.
                Vec3 at;
                w->run_target = (s16)side_point(&w->point_120, w->facing, &at);
                f32 reach = 180.0f;
                if (move != 267 && (traits38 & (move == 266 ? 8u : 4u)))
                    reach = 390.0f;
                f32 dist = dist_to(&w->point_120, &at);
                if (dist <= reach) {
                    if ((f64)(reach - dist) <= 12.0) {
                        w->move_num = (s16)move;
                        wrestler_set_state_now(w, 113);
                        return 1;
                    }
                }
                return 0;
            }
        }
    }
    if ((w->location & ctx->rec_a->location & location::InRing) && (traits38 & 0x80000) && (w->run_flags & (run_flags::Directed | run_flags::ToCorner)) == run_flags::Directed &&
        (ctx->pressed & btn::A) && run_corner_stop(w, 0)) {
        wrestler_set_state(w, state::RunningFlyingMove);
        return 1;
    }
    if ((w->location & ctx->rec_a->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) && (ctx->buttons & btn::B)) {
        s32 angle;
        // B at an opponent ahead (within 512 of the facing) who is pinning or holding someone (action_flags 0x40
        // without 0x200), or a guest referee counting or at a hold (stay_flags 0x05): the break-up (0x2A).
        Wrestler *o = ctx->rec_a;
        if (body_in_reach(w, o, 180.0f, &angle, 1) && abs_i(angle_diff(angle, w->facing)) < 512 &&
            ((o->stay_flags & stay_flags::OnTheMat) || (o->action_flags & (action_flags::Holding | action_flags::RearHold)) == action_flags::Holding)) {
            wrestler_set_state_now(w, state::RunningBreakUpPinOrHold);
            return 1;
        }
    }
    if (run_attack_input(ctx))
        return 1;
    if (w->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) {
        u16 held = ctx->buttons;
        if (held & btn::R) {
            wrestler_set_state_now(w, state::RunningRButtonMove);
            return 1;
        }
        if (held & btn::L) {
            w->state_step = 4;
            return 1;
        }
        if (held & btn::B) {
            if ((g_match_type & match_type::Cage) && (ctx->rec_a->location & location::CageWall))
                wrestler_set_state_now(w, state::RunAtCageClimber);
            else
                wrestler_set_state_now(w, (w->weapon_flags & weapon_flags::HoldingWeapon) ? state::RunningWeaponStrike : state::RunningShoulderBlock);
            return 1;
        }
        if ((held & btn::A) && (ctx->held_prev & btn::A) && (mem_u32(ctx->self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1800000)) {
            wrestler_set_state_now(w, state::GrappleAttempt);
            w->state_step = 8;
            return 1;
        }
    }
    if (ctx->pressed & btn::DPad)
        w->state_step = 3;
    return 0;
}

// N64 0x8010FF78: sets the run's direction from the d-pad (a side, a corner, along the apron, or
// with no d-pad toward the opponent, facing_to_opponent) and its step at walk_speed(8). 0 when the
// run cannot start.
s32 run_start(WrestlerCtx *ctx, s32 *dir) {
    Wrestler *w = ctx->self;
    w->run_flags = 0;
    w->pose_flags &= (u16)~pose_flags::CounterClockwise;
    w->reversal_flags &= 0xFD;
    u16 held = ctx->buttons;
    u16 run_flags;
    if (held & btn::DPad) {
        w->dir = (s16)dpad_diagonal_quadrant(held);
        s32 corner = w->dir;
        if (corner == ring_corner::None) {
            run_flags = w->run_flags | (run_flags::ToSide | run_flags::Directed);
        } else if (w->location & location::InRing) {
            if (corner == nearest_corner(&w->point_120, 2))
                return 0;
            run_flags = w->run_flags | (run_flags::Directed | run_flags::ToCorner);
        } else {
            run_flags = w->run_flags | (run_flags::ToSide | run_flags::Directed | run_flags::OutsideDiagonal);
        }
    } else {
        run_flags = run_flags::AtOpponent;
    }
    w->run_flags = run_flags;
    if (w->run_flags & run_flags::ToSide) {
        if (w->location & location::OnApron) {
            s32 along = side_input_check(w, ctx->buttons);
            if (!along)
                return 0;
            s32 side = w->ring_zone;
            if (along == 1) {
                side--;
                w->pose_flags |= pose_flags::CounterClockwise;
            } else {
                side++;
            }
            w->dir = (s16)(side & 3);
            *dir = side_angle(w->dir);
        } else if (w->run_flags & run_flags::OutsideDiagonal) {
            *dir = mem_s32(A_CORNER_OUT_ANGLES + 4 * w->dir);
        } else {
            w->dir = (s16)dpad_to_side(ctx->buttons);
            *dir = mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir);
            if (run_toward_ropes_check(w))
                w->run_flags |= run_flags::StartAtRopes;
        }
    }
    if (w->run_flags & run_flags::AtOpponent) {
        u16 loc = w->location;
        if (loc & location::InRing) {
            Vec3 rope_point;
            side_point(&w->point_120, w->facing_to_opponent, &rope_point);
            w->dir = (s16)nearest_corner(&rope_point, 0);
            if (w->dir == ring_corner::None) {
                w->dir = (s16)ring_zone_of(&rope_point);
                *dir = w->facing_to_opponent;
                w->run_flags |= run_flags::ToSide;
            } else {
                w->run_flags |= run_flags::ToCorner;
            }
        } else if (loc & location::OnApron) {
            s32 side = w->ring_zone;
            if (angle_diff(side_back(side), w->facing_to_opponent) >= 0) {
                side++;
            } else {
                side--;
                w->pose_flags |= pose_flags::CounterClockwise;
            }
            w->dir = (s16)(side & 3);
            *dir = side_angle(w->dir);
            w->run_flags |= run_flags::ToSide;
        } else {
            w->run_flags |= run_flags::ToSide;
            *dir = w->facing_to_opponent;
        }
    }
    if (w->run_flags & run_flags::ToCorner) {
        Vec3 corner_pos = {mem_f32(A_RING_CORNERS + 12 * w->dir), mem_f32(A_RING_CORNERS_Y + 12 * w->dir),
                           mem_f32(A_RING_CORNERS_Z + 12 * w->dir)};
        *dir = angle_to(&w->point_120, &corner_pos);
    }
    vec_from_angle(*dir, walk_speed(w, 8), &w->step_vec);
    if (wrestler_probe_contact(w, &w->step_vec, -1) != -1)
        return 0;
    if (!(w->run_flags & run_flags::ToSide))
        return 1;
    if (w->run_flags & run_flags::StartAtRopes)
        return 1;
    if (!wrestler_probe_walls(w, 2, &w->step_vec))
        return 1;
    u32 wall = w->zone_info;
    if (!(mem_u16(wall + 0x28) & 0x10))
        return 0;
    Vec3 normal = {mem_f32(wall + 0x18), mem_f32(wall + 0x1C), mem_f32(wall + 0x20)};
    if ((f64)vec_cos_angle(&w->step_vec, &normal) < -0.642787609)
        return 1;
    return 0;
}

// N64 0x80110D7C: one frame of the run: the step, what it meets, the ropes (rebound 0x04), the
// corners and walls. 1 when the state changed.
s32 run_step(WrestlerCtx *ctx, s32 mode) {
    Wrestler *w = ctx->self;
    wrestler_translate(w, &w->step_vec);
    Vec3 start = w->pos;  // after the step: the original copies it once the translate is done
    if (match_play_stopped())
        goto back_to_run;
    if (run_collide(w, mode, ctx->buttons))
        return 1;
    {
        u16 dirs = keep_in_bounds_self(w, 1.0f, 0, 2);
        if (dirs && mode == 1 && (w->run_flags & run_flags::ToSide)) {
            u32 wall = w->zone_info;
            Vec3 normal = {mem_f32(wall + 0x18), mem_f32(wall + 0x1C), mem_f32(wall + 0x20)};
            if (w->run_flags & run_flags::Whipped) {
                // A whipped runner moving into a wall at all (more than 2 degrees toward it).
                if (!((f64)vec_cos_angle(&w->step_vec, &normal) < -0.034899496))
                    goto corner;
                if ((mem_u16(wall + 0x28) & 0x200) && (w->role_flags & role_flags::Legal))
                    if (area_change(w, nullptr)) {
                        w->pos = start;
                        return 1;
                    }
                u16 wall_type = mem_u16(wall + 0x26);
                u16 wall_flags = mem_u16(wall + 0x28);
                if (wall_type & 0x30F8) {
                    if (wall_flags & 1) {
                        // 0x01: at ringside the barrier, the announce table, the steps or a side of the ring from
                        // the floor; also some backstage walls. 0x16 at a ring side (0x10) within 55 of one of the
                        // ring's four outer corners (0x80146160, x / z +-280), else 0x15.
                        if (wall_type & 0x10)
                            for (s32 i = 0; i < 4; i++) {
                                Vec3 ring_base_corner = {mem_f32(0x80146160 + 12u * (u32)i),
                                                     mem_f32(0x80146164 + 12u * (u32)i),
                                                     mem_f32(0x80146168 + 12u * (u32)i)};
                                if ((f64)dist_to(&w->point_120, &ring_base_corner) < 55.0) {
                                    wrestler_set_state_now(w, state::RunKnockoutFall);
                                    return 1;
                                }
                            }
                        wrestler_set_state_now(w, state::RunIntoWall);
                        return 1;
                    }
                    if (wall_flags & 2) {
                        // Into a full-height wall (backstage, or beside a raised place; the ringside barrier has 0x01):
                        // generic move 92 and a stagger or knockdown.
                        wrestler_set_generic_move(w, 92);
                        hit_move_copy(w, w);
                        w->strike_flags = 0;
                        w->hit_flags = hit_flags::IntoWall;
                        wrestler_set_state_now(w, chance_check(500) ? state::KnockedDown : state::KnockedBack);
                        return 1;
                    }
                    if (wall_flags & 0x400) {
                        wrestler_set_state_now(w, state::TeeteringAtEdge);
                        w->scratch_flags |= 1;
                        return 1;
                    }
                    wrestler_set_state_now(w, state::Running);
                    w->state_step = 3;
                    return 1;
                }
                if (!(wall_type & 2))
                    goto corner;
                // Into the ropes: the rebound, but a runner still in the hop-over (state 0x1E, run_flags AfterHop |
                // Hopping, 0x180) before frame 20 at a side the knockdown can go over (knockdown_dir_from_zone) sends
                // it over the top (0x70), or in the cage into the cage wall as above. The hop (11978) has 15 frames, so
                // the frame test never fails.
                if ((w->run_flags & (run_flags::AfterHop | run_flags::Hopping)) == (run_flags::AfterHop | run_flags::Hopping)) {
                    w->hit_flags = hit_flags::FromBehind;
                    if (w->anim_frame < 20 && knockdown_dir_from_zone(w)) {
                        if (g_match_type & match_type::Cage) {
                            wrestler_set_generic_move(w, 92);
                            hit_move_copy(w, w);
                            w->strike_flags = 0;
                            w->hit_flags = hit_flags::IntoWall;
                            wrestler_set_state_now(w, chance_check(500) ? state::KnockedDown : state::KnockedBack);
                        } else {
                            wrestler_set_state_now(w, state::KnockedOverTopRope);
                        }
                        return 1;
                    }
                }
                wrestler_set_state_now(w, state::RunningRopeRebound);
                return 1;
            }
            if ((f64)vec_cos_angle(&w->step_vec, &normal) < -0.034899496) {
                u16 wall_type = mem_u16(wall + 0x26);
                if (wall_type & 2) {
                    // Into the ropes at any angle past 2 degrees toward them: the rebound.
                    wrestler_set_state_now(w, state::RunningRopeRebound);
                    return 1;
                }
                if (wall_type & 4) {
                    // Along the apron into its corner with C-down held: up onto the turnbuckle (state
                    // 0x0A) for the dive climb_check allows (move_num), facing the corner ahead.
                    s32 move = climb_check(w, ctx->rec_a);
                    if (move && (ctx->buttons & btn::CDown)) {
                        s32 zone = w->ring_zone;
                        w->pose_flags &= (u16)~pose_flags::CounterClockwise;
                        if (side_input_check(w, dirs) != mode) {
                            w->dir = (s16)zone;
                        } else {
                            w->pose_flags |= pose_flags::CounterClockwise;
                            w->dir = (s16)((zone - 1) & 3);
                        }
                        if (corner_free(w)) {
                            w->move_num = (s16)move;
                            w->pose_flags |= pose_flags::RunningClimb;
                            wrestler_set_state_now(w, state::TurnbucklePerch);
                            return 1;
                        }
                    }
                }
                if (input_weapon_grab(ctx))
                    return 1;
                goto back_to_run;
            }
        }
    }
corner:
    // Running at a corner (run_flags 0x08).
    if (!(w->run_flags & run_flags::ToCorner))
        return 0;
    if (!(w->run_flags & run_flags::Whipped)) {
        s32 near_corner = nearest_corner(&w->point_120, 2);
        if (near_corner != ring_corner::None && near_corner == w->dir && corner_free(w)) {
            if (ctx->stick_pushed) {
                if (w->weapon_flags & weapon_flags::HoldingWeapon)
                    goto back_to_run;
                wrestler_set_state_now(w, state::CornerTaunt);
                return 1;
            }
            if (ctx->buttons & btn::CDown) {
                s32 move = climb_check(w, ctx->rec_a);
                if (move) {
                    w->move_num = (s16)move;
                    wrestler_set_state_now(w, state::TurnbucklePerch);
                    return 1;
                }
            }
        }
    }
    {
        s32 near_corner = nearest_corner(&w->point_120, 0);
        if (near_corner == ring_corner::None)
            return 0;
        if (!(w->run_flags & (run_flags::Whipped | run_flags::AfterHop)))
            return near_corner == w->dir ? (wrestler_set_state_now(w, state::Running), w->state_step = 3, 1) : 0;
        w->dir = (s16)near_corner;
        if (w->run_flags & run_flags::CornerTurnReversal) {
            wrestler_set_state_now(w, state::TurningInCorner);
            return 1;
        }
        if (w->run_flags & run_flags::CornerStrikeReversal) {
            wrestler_set_state_now(w, state::CornerReboundStrike);
            return 1;
        }
        if (!corner_free(w))
            goto back_to_run;
        w->pose_flags &= (u16)~pose_flags::FaceDown;
        wrestler_set_state_now(w, state::SlumpedInCorner);
        return 1;
    }

back_to_run:
    wrestler_set_state_now(w, state::Running);
    w->state_step = 3;
    return 1;
}

// ---- states ----

// N64 0x8010EFB0: state 0x03, the run.
// - Step 0: start.
// - Step 1: the start-up turn.
// - Step 2: running.
// - Step 3: the stop (anim_pick 6, sliding), then the settle (0x30): on a new d-pad press, when play is
//   stopped, when out of place too long, or with something in the way.
// - Steps 4 / 5: the L dodge to its left out of the run (11850).
// - Step 6: its finish: the spin completed, stepping behind the would-be attacker (11851).
void state_03_run(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->action_flags |= action_flags::Running;
    tag_reach_flags_update(w);
    u32 run_dir = A_RUN_DIR + 4 * ctx->slot;
    switch (w->state_step) {
    case 0: {
        s32 dir = mem_s32(run_dir);
        s32 started = run_start(ctx, &dir);
        mem_w32(run_dir, (u32)dir);
        if (!started) {
            // The run did not start: on the apron (location 2), unless already walking along it
            // holding the ropes (11794) or standing holding them (11745), back to standing on the
            // apron holding the ropes (11745); then standing (0x01).
            if ((w->location & location::OnApron) && w->anim_id != 11794 && w->anim_id != 11745)
                wrestler_set_anim(w, 11745, 2);
            wrestler_set_state(w, state::Standing);
            w->action_flags &= (u16)~action_flags::Busy;
            w->pose_flags |= pose_flags::HeadLook;
            return;
        }
        w->rebounds_left = -1;
        if (w->run_flags & run_flags::StartAtRopes) {
            wrestler_set_state_now(w, state::RunningRopeRebound);
            w->state_step = 5;
            return;
        }
        s32 mode = (w->location & location::OnApron) ? 2 : 3;
        w->run_dir_copy = mem_s32(run_dir);
        wrestler_set_anim(w, anim_pick(ctx, 4, 0), mode);
        s32 turn = angle_diff(mem_s32(run_dir), w->facing);
        // The turn is spread over the start-up: div at 0x8010F114 with the compiler's zero check,
        // a break trap at 0x8010F120 when anim_frames_left is 0 (the -1 / 0x80000000 check at
        // 0x8010F124-0x8010F138 cannot fire: angle_diff is a small angle). The game stops on the
        // trap, which the decomp cannot reproduce. Not reached by the data: the start-up animations
        // all have frames (11835-11838: 6 each; the weapon ones 12478 / 12481 / 12484 / 12487: 9, 9,
        // 9, 8, from the animation files' header words). It would take wrestler_set_anim's no-op
        // (the same start-up already current and played out at a fresh step 0); no path found
        // that leaves it so, but not ruled out exhaustively.
        if (w->anim_frames_left == 0)
            NM_UNDECOMPILED("state_03_run: a start-up animation of no frames (division by zero)");
        turn = NM_DIV(turn, w->anim_frames_left);
        w->state_step++;
        w->turn_step = turn;
    }
        [[fallthrough]];  // into the start-up
    case 1:
        w->run_flags |= run_flags::StartupTurn;
        if (w->anim_frames_left > 0) {
            if (w->location & (location::InRing | location::OnFloor | location::RaisedPlaces))
                w->facing = angle_add(w->facing, w->turn_step);
            if (run_step(ctx, 0))
                return;
            if (run_exit_check(ctx, mem_s32(run_dir)))
                w->turn_step = mem_s32(run_dir);
            return;
        }
        w->facing = mem_s32(run_dir);
        if (w->location & location::OnApron) {
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 0);
            wrestler_translate(w, &w->step_vec);
            keep_in_bounds_self(w, 1.0f, 0, 2);
        } else {
            w->update_flags |= update_flags::RunAgain;
        }
        w->state_step++;
        return;
    case 2:
        if (stand_flags_update(w)) {
            w->state_step++;
            return;
        }
        if (w->location & location::OnApron)
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 0);
        else
            wrestler_set_anim(w, anim_pick(ctx, 5, 0), 1);
        if (w->run_flags & run_flags::ToCorner) {
            Vec3 corner_pos = {mem_f32(A_RING_CORNERS + 12 * w->dir), mem_f32(A_RING_CORNERS_Y + 12 * w->dir),
                               mem_f32(A_RING_CORNERS_Z + 12 * w->dir)};
            w->facing = angle_to(&w->point_120, &corner_pos);
            vec_from_angle(w->facing, walk_speed(w, 8), &w->step_vec);
        }
        if (run_step(ctx, 1))
            return;
        if (!(w->contact_flags & contact_flags::UnderfootChecked) || w->anim_frame == 1) {
            object_underfoot(w);
            w->contact_flags |= contact_flags::UnderfootChecked;
        }
        if (run_exit_check(ctx, w->facing)) {
            w->turn_step = w->facing;
            return;
        }
        if (run_inputs(ctx)) {
            s32 new_state = w->state;
            if (new_state != state::RunningWeaponStrike) {
                if ((new_state != state::RunningGroundAttack && new_state != state::RunningBreakUpPinOrHold) || !(w->weapon_flags & weapon_flags::HoldingWeapon))
                    weapon_release(w, 0);
            }
        }
        if (w->reversal_flags & 2)
            w->state_step++;
        return;
    case 3:
        wrestler_set_anim(w, anim_pick(ctx, 6, 0), (w->location & location::OnApron) ? 0 : 1);
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
        if (run_attack_input(ctx))
            return;
        move_event(ctx, 0);
        return;
    case 4:
        wrestler_set_anim(w, 11850, 3);
        w->state_step++;
        [[fallthrough]];  // into the side-step
    case 5: {
        // The L dodge to its left out of the run (11850): carried on by the run's step and the slide.
        // Past the active window's start
        // a strike coming at it from the opponent (0x07, 0x08, 0x22 from step 2, 0x23-0x27) in its
        // hit window, within 120, from the front (facings 683+ apart) and to the side (the facing to
        // the opponent -1535..-228 off) is dodged (the opponent's contact_flags 0x40). At frame 11 with L
        // not held the finish of the dodge (11851: the spin completed, stepping behind the would-be
        // attacker, step 6); at the end back to running (step 2).
        wrestler_translate(w, &w->step_vec);
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        Wrestler *o = ctx->rec_a;
        if (!(w->anim_frame < w->anim_player.busy_start) && (w->location & o->location & (location::InRing | location::OnFloor)) &&
            o->opponent == w->slot) {
            bool strike = false;
            switch (o->state) {
            case state::Strike: strike = o->state_step >= 2; break;
            case state::RunningShoulderBlock: case state::RunningWeaponStrike: case state::StrongStrike: case state::StrikeAtRunner: case state::GetUpAttack: case state::WeaponSwingLight: case state::WeaponSwingHard: strike = true; break;
            default: break;
            }
            if (strike && !(o->anim_frame < o->anim_player.hit_start) && !(o->anim_player.hit_end < o->anim_frame) &&
                (f64)w->opp_distance < 120.0 && abs_i(angle_diff(w->facing, o->facing)) >= 683 &&
                (u32)(angle_diff(w->facing, w->facing_to_opponent) + 1535) < 1308)
                o->contact_flags |= contact_flags::StrikeDodged;
        }
        if (w->anim_frame == 11 && !(ctx->buttons & btn::L)) {
            wrestler_set_anim(w, 11851, 1);
            w->state_step++;
        }
        if (w->anim_frames_left <= 0)
            w->state_step = 2;
        return;
    }
    case 6:
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 1.0f, 0, 34);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800EC2B0: the rebound animations' slide off the ropes (per-frame tables), along w->dir:
// - 11953 (the ordinary rebound) / 11955 (a whipped runner stopping at the ropes) on the table at 0x80145060.
// - 11954 / 11956 (what follows each) on 0x80145078.
void rope_rebound_slide(Wrestler *w) {
    u32 table;
    switch (w->anim_id) {
    case 11953: case 11955: table = 0x80145060; break;
    case 11954: case 11956: table = 0x80145078; break;
    default: return;
    }
    f32 slide = mem_f32(table + 4 * w->anim_frame);
    Vec3 step = {0.0f, 0.0f, 0.0f};
    switch (w->dir) {
    case ring_side::Far: step.z = slide; break;
    case ring_side::Right: step.x = slide; break;
    case ring_side::Near: step.z = -slide; break;
    case ring_side::Left: step.x = -slide; break;
    default:
        // Any other dir stores only the y of the step (sw zero, 20(sp) at 0x800EC31C / 0x800EC334 /
        // 0x800EC3D0 / 0x800EC3E8) and calls wrestler_translate at 0x800EC470 with x and z
        // (sp+16 / sp+24) uninitialised stack, which the decomp cannot reproduce. Not reached as far
        // as traced: the only caller is state_04_run_rebound, entered only from the run (run_step
        // at a rope wall, the run's step 0 with run_flags 0x1000), and run_start sets dir to 0-3 on
        // its paths (dpad_diagonal_quadrant when not -1, dpad_to_side with a d-pad held, side & 3,
        // nearest_corner when not -1, ring_zone_of; the rebound's dir ^= 2). Not settled: with no
        // d-pad held outside the ring and off the apron run_start leaves dir as it was (other
        // states leave values outside 0-3 there), which would need a rope wall met from outside.
        NM_UNDECOMPILED("rope_rebound_slide: a direction out of range");
    }
    wrestler_translate(w, &step);
}

// N64 0x8010F624: state 0x04, the rope rebound.
// - Step 0: into the ropes 11953 (weapon: 11959 + 2 * weapon_anim_family).
// - Step 1: off them (anim + 1).
// - Step 2: the relaunch.
// - With B / L / R (not A) pressed in the first 3 frames of a whipped runner's first rebound and
//   chance_roll(3): step 3 plays 11955 (a whipped runner stopping at the ropes), step 4 11956 ending in
//   move_event 0x44 (generic move 11 on itself, by the table 0x8014DB00). A instead sets run_flags 0x200, and
//   step 2 then relaunches it as its own run (Whipped cleared). Buttons 0xC030 at 0x8010F784, A
//   0x8000 at 0x8010F7A8.
// - Steps 5-7: a run started close to the ropes, facing away from them (run_flags 0x1000): 11958 (weapon 11970-11974:
//   11971 + weapon_anim_family), then on the bounds hit anim - 1 (weapon - 4).
void state_04_run_rebound(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->leap_over_slot = -1;
    w->action_flags |= action_flags::Running;
    switch (w->state_step) {
    case 0: {
        s32 anim = (w->weapon_flags & weapon_flags::HoldingWeapon) ? 2 * weapon_anim_family(w, -1) + 11959 : 11953;
        wrestler_set_anim(w, anim, 1);
        w->facing = side_angle(w->dir);
        w->rebounds_left--;
        w->state_step++;
        w->rebound_count++;
    }
        [[fallthrough]];  // into the slide off the ropes
    case 1:
        wrestlers_knock_off_apron(w, hit_flags::OffApronByRunner);
        rope_rebound_slide(w);
        if (!(w->role_flags & role_flags::RingsideAlly) && !(w->weapon_flags & weapon_flags::HoldingWeapon) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip) &&
            (w->run_flags & run_flags::Whipped) && !(w->run_flags & (run_flags::AfterHop | run_flags::RopeReversal)) && w->rebound_count == 1 &&
            ((w->meter_flags & meter_flags::FinisherMode) || !(ctx->rec_a->meter_flags & meter_flags::FinisherMode)) && w->anim_frame < 3 && (ctx->pressed & (btn::A | btn::B | btn::L | btn::R)))
        {
            if (chance_roll(w, nullptr, 3)) {
                if (!(ctx->pressed & btn::A)) {
                    wrestler_set_anim(w, 11955, 1);  // stopping at the ropes
                    w->state_step = 3;
                    return;
                }
                w->run_flags |= run_flags::RopeReversal;
            }
        }
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, w->anim_id + 1, 1);
        w->facing = side_back(w->dir);
        w->state_step++;
        return;
    case 2: {
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        w->dir ^= 2;
        vec_from_angle(w->facing, walk_speed(w, 8), &w->step_vec);
        u16 old_run_flags = w->run_flags;
        w->run_flags = old_run_flags & (u16)~run_flags::AfterHop;
        if ((w->run_flags & (run_flags::Whipped | run_flags::RopeReversal)) == run_flags::Whipped) {
            if (!(w->rebound_count < 2)) {
                wrestler_set_state_now(w, state::Standing);
                return;
            }
        } else {
            w->run_flags = (old_run_flags & (u16)~(run_flags::AtOpponent | run_flags::Whipped | run_flags::AfterHop)) | (run_flags::ToSide | run_flags::Directed);
            if (w->rebounds_left < 0)
                w->rebounds_left = -1;
            if (w->rebounds_left == 0) {
                wrestler_set_state_now(w, state::Running);
                w->state_step = 3;
                return;
            }
        }
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        w->reversal_flags &= 0xFD;
        return;
    }
    case 3:
        rope_rebound_slide(w);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 11956, 1);
        w->facing = side_back(w->dir);
        w->state_step++;
        return;
    case 4:
        rope_rebound_slide(w);
        move_event(ctx, 0x44);
        return;
    case 5:
        wrestler_set_anim(w, (w->weapon_flags & weapon_flags::HoldingWeapon) ? weapon_anim_family(w, -1) + 11971 : 11958, 3);
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), walk_speed(w, 8), &w->step_vec);
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing) / 6;
        [[fallthrough]];
    case 6: {
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7)
            w->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate(w, &w->step_vec);
        u16 walls = keep_in_bounds_self(w, 1.0f, 0, 2);
        if (walls && (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir) & walls)) {
            wrestler_set_anim(w, w->anim_id + ((w->weapon_flags & weapon_flags::HoldingWeapon) ? -4 : -1), 3);
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);
            w->state_step++;
            w->rebound_count++;
        }
        return;
    }
    case 7:
        wrestlers_knock_off_apron(w, hit_flags::OffApronByRunner);
        if (w->anim_frames_left > 0)
            return;
        w->dir ^= 2;
        vec_from_angle(w->facing, walk_speed(w, 8), &w->step_vec);
        w->reversal_flags &= ~2;
        w->run_flags = (w->run_flags & (u16)~(run_flags::ToSide | run_flags::Directed | run_flags::AfterHop)) | (run_flags::ToSide | run_flags::Directed);
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x80130038: puts the wrestler at the height of the animation's end place, and there.
void anim_end_height(Wrestler *w) {
    switch (w->anim_player.location) {
    case 2: w->pos.y = 0.0f; break;
    case 1: case 3: case 7: w->pos.y = 90.0f; break;
    default: break;
    }
    anim_end_location(w);
    if (w->anim_player.location == 0)
        w->pos.y = (w->location & location::OnFloor) ? 0.0f : 90.0f;
}

// N64 0x8012FFF0: the animation's end: its pose, its turn, the lying side, the end place.
void anim_end_apply(Wrestler *w) {
    w->end_pose = w->anim_player.pose_class;
    w->facing = angle_add(w->facing, anim_turn(w));
    pose_lying_set_flags(w);
    anim_end_height(w);
}

// N64 0x8012F660: the common end of a move's animation (once anim_frames_left < 2): by `bits`
// its damage, a chain, a statistic, then the settle (state 0x30) or the end pose.
s32 move_event(WrestlerCtx *ctx, u32 bits) {
    Wrestler *w = ctx->self;
    if (!(w->anim_frames_left < 2))
        return 0;
    if (bits & 0x40) {
        wrestler_set_generic_move(w, mem_u8(0x8014DB00 + (bits & 0x3F)));
        hit_move_copy(w, w);
        apply_damage(ctx->rec_a, w);
    }
    if (bits & 0x2000) {
        if (bits & 0x4000) {
            hit_move_copy(ctx->rec_a, w);
            apply_damage(ctx->rec_a, w);
        } else {
            hit_move_copy(w, ctx->rec_a);
            apply_damage(w, ctx->rec_a);
        }
    }
    if ((bits & 0x400) && move_chain_check(ctx))
        return 1;
    if (bits & 0x80) {
        Wrestler *who = (bits & 0x100) ? ctx->rec_a : w;
        stats_count(who, &g_wrestlers[who->opponent], (s32)(bits & 0x3F));
    }
    anim_end_apply(ctx->self);
    wrestler_unpair(ctx->self);
    if (bits & 0x200) {
        wrestler_settle_pose(ctx->self);
        if (bits & 0x800)
            move_aftermath_check((bits & 0x1000) ? ctx->rec_a : ctx->self, ctx->rec_a, ctx->self, 2);
        return 1;
    }
    w = ctx->self;
    if (w->contact_flags & contact_flags::StrikeDodged) {
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        ctx->self->contact_flags |= contact_flags::StrikeDodged;
        return 1;
    }
    wrestler_set_state_now(w, state::SettleAfterAnimation);
    return 1;
}

// N64 0x8013F8E4: on the apron: back on the apron line of its zone.
void apron_settle_on_side(Wrestler *w) {
    w->update_flags &= ~update_flags::RunAgain;
    w->ring_zone = ring_zone_of(&w->point_120);
    w->facing = side_back(w->ring_zone);
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: w->pos.z = 265.0f; break;
    case ring_side::Right: w->pos.x = 265.0f; break;
    case ring_side::Near: w->pos.z = -265.0f; break;
    case ring_side::Left: w->pos.x = -265.0f; break;
    default: break;
    }
}

// N64 0x800E7CA0: state 0x30: after an animation, step 0 plays the end pose's idle, step 1 picks
// the next state from it.
// - Standing poses 0 / 1 / 13 / 49: weapon anim_pick, on the apron 11745 (holding the ropes), on
//   the cage 12804 (idle on the cage), else 12519 (pose 1) / 12745; with contact_flags 0x40 step 1 plays
//   12564 (looks left and right) into 0x50 step 5.
// - Pose 2: 12171 (idle crouch).
// - Pose 4 on the apron: 12558 (leaning on the ropes, hurt) into Dazed; elsewhere 12745.
// - Pose 9: 12092 (squatting on the turnbuckle) into 0x0A step 3.
// - Poses 20-47: the 0x8014DA98 table into get-up / crouch.
void state_30_settle(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->location & location::OnLadder) {
        wrestler_set_state_now(w, w->ladder_rung == 5 ? state::OnLadderTop : state::OnLadder);
        return;
    }
    w->action_flags |= action_flags::Busy;
    if (w->state_step == 0) {
        u8 pose = w->anim_player.pose_class;
        w->end_pose = pose;
        s32 anim;
        s8 signed_pose = (s8)pose;
        switch ((u32)(s32)signed_pose < 50 ? signed_pose : -1) {
        case 0: case 1: case 13: case 49:
            if (w->weapon_flags & weapon_flags::HoldingWeapon) {
                anim = anim_pick(ctx, 1, 0);
            } else if (w->location & location::OnApron) {
                apron_settle_on_side(w);
                anim = 11745;
            } else if (w->location & location::CageWall) {
                anim = 12804;
            } else {
                anim = (s8)w->end_pose == 1 ? 12519 : 12745;
            }
            break;
        case 2:
            anim = 12171;
            break;
        case 3:
            wrestler_set_state_now(w, state::OffBalance);
            return;
        case 4:
            if (w->location & location::OnApron) {
                apron_settle_on_side(w);
                anim = 12558;
            } else {
                // The machine code jumps into the standing case's tail here (0x800E7DBC to 0x800E7D80), so the
                // comparison runs, but end_pose is 4: always 12745.
                anim = (s8)w->end_pose == 1 ? 12519 : 12745;
            }
            break;
        case 9:
            anim = 12092;
            break;
        case 12:
            ctx->rec_a->misc_flags |= misc_flags::ForcedStayDown;
            anim = anim_pick(ctx, 5, 0);
            break;
        default: {
            u8 lying_pose = w->end_pose;
            if ((u32)(lying_pose - 20) < 28) {
                if (lying_pose & 1)
                    w->pose_flags |= pose_flags::FaceDown;
                else
                    w->pose_flags &= (u16)~pose_flags::FaceDown;
                anim = mem_s16(A_LYING_ANIMS + 2 * (s8)w->end_pose);
            } else {
                anim = 12519;
            }
            break;
        }
        }
        s32 mode = (w->location & location::OnApron) ? 0 : ((w->location & location::CageWall) ? 9 : 1);
        wrestler_set_anim(w, anim, mode);
        w->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    s8 signed_pose = (s8)w->end_pose;
    switch ((u32)(s32)signed_pose < 50 ? signed_pose : -1) {
    case 0: case 1: case 13: case 49:
        if (w->contact_flags & contact_flags::StrikeDodged) {
            wrestler_set_anim(ctx->self, 12564, 3);
            wrestler_set_state_now(w, state::GrappleAttempt);
            w->state_step = 5;
        } else {
            wrestler_set_state_now(w, state::Standing);
        }
        break;
    case 2:
        if (w->pose_flags & pose_flags::SettleGetUp) {
            wrestler_set_state_now(w, state::GetUp);
            w->count_timer = 60;
        } else {
            wrestler_set_state_now(w, state::CrouchAfterGetUp);
        }
        w->state_step = 2;
        break;
    case 3:
        wrestler_set_state_now(w, state::OffBalance);
        break;
    case 4:
        wrestler_set_state_now(w, state::Dazed);
        break;
    case 9:
        wrestler_set_state_now(w, state::TurnbucklePerch);
        w->state_step = 3;
        w->count_timer = 0;
        w->aux_timer = 0;
        break;
    case 12:
        wrestler_set_state_now(w, state::RunToSidePoint);
        break;
    default:
        if ((u32)(w->end_pose - 20) < 28)
            wrestler_set_state_now(w, (w->pose_flags & pose_flags::SettleGetUp) ? state::GetUp : state::CrouchAfterGetUp);
        else
            wrestler_set_state_now(w, state::Standing);
        break;
    }
    w->pose_flags &= (u16)~pose_flags::SettleGetUp;
}

// N64 0x8010FB2C: state 0x05, the runner's own bump (run_collide puts the runner here on a head-on
// with another runner (both), into a blocker, or when whipped into an opponent slumped in the corner
// or with frame_flags 0x10): kept in bounds every frame.
// - Step 0: on the apron facing its side's angle (0x8014D1E8) with animation 12907; with pose_flags
//   0x02 11861; 70% the stagger 11860 / 11861 (the run collides, then an irritated stare ahead; the
//   two look the same) (11861 with trait WeightLight); else 50 / 50 a fall (hit_flags 0x100000,
//   strike_reaction_anim: 12565 knocked hard onto the back, below 100 health 12579 onto the butt in
//   a daze; step 2) or knocked back (hit_flags 0x190000, state 0x35).
// - Step 1: the 4.0 slide until the animation ends, then standing.
// - Step 2: pose_flags 0x2000, the slide and the events (0x200).
void state_05_runner_bump(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (w->location & location::OnApron) {
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)w->ring_zone);
            anim = 12907;
        } else if (w->pose_flags & pose_flags::FromBehind) {
            anim = 11861;
        } else if (!chance_check(300)) {
            anim = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightLight) ? 11861 : 11860;
        } else if (chance_check(500)) {
            w->hit_flags = hit_flags::Reaction0;
            wrestler_set_anim(w, strike_reaction_anim(w, 0), 3);
            w->state_step = 2;
            return;
        } else {
            w->hit_flags = (hit_flags::KnockedBack | hit_flags::NoDamage | hit_flags::Reaction0);
            wrestler_set_state_now(w, state::KnockedBack);
            return;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step++;
        return;
    }
    case 1:
        wrestler_slide(w, 4.0f);
        if (w->anim_frames_left <= 0)
            wrestler_set_state_now(w, state::Standing);
        return;
    case 2:
        w->pose_flags |= pose_flags::InMove;
        wrestler_slide(w, 4.0f);
        move_event(ctx, 0x200);
        return;
    default:
        return;
    }
}

// N64 0x8011FDE8: states 0x9A / 0x9B, a run off the edge: out under the ropes or off a raised place
// (0x9A), or up into the ring / onto a table / raised place (0x9B).
// - Step 0 with scratch_flags 0x01, onto the apron (location 0x02): 0x9A steps out between the ropes
//   into the apron rope hold (11855), 0x9B climbs up from the floor into it (11857); the slide into
//   place, the ropes' bounds.
// - Step 0 otherwise: a 3-frame turn (aux_timer) toward turn_step, and by the wall:
//   - A raised place (+0x26 0x30E8): 0x9A off it (13019, scratch_flags 0x02, location 0x04; bounds
//     0x80147B7C from the announce table); 0x9B onto raised place 0x80 (id 166), the stage parts
//     (196-199, 0x200; 156-159, 0x100) or the announce table (0x40, dropping a ladder), 13018 with
//     their bounds.
//   - At the ropes: 0x9B slides up into the ring under the ropes (11853, location 0x03, no 0x04) and
//     0x9A slides out under them (11852, 0x06, no 0x01) with the ring's bounds.
// - Step 1: the slide or the turn (bounds 6.0 unless scratch_flags 0x02).
// - Step 2: the slide along (4.0) and bounds 2.0 without set bounds (none before frame 13 off a
//   raised place), else bounds 2.0 / 6.0; in under the ropes (11853) from frame 17 the ring (0x01),
//   out (11852) from frame 21 the floor (0x04); the events, and at their end with pose_flags 0x8000 the
//   floor (pos.y 0).
void state_9A_climb(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        s32 anim, mode = 3;
        Vec3 normal = {mem_f32(w->zone_info + 24), mem_f32(w->zone_info + 28), mem_f32(w->zone_info + 32)};
        if (w->scratch_flags & 1) {
            w->location |= location::OnApron;
            pair_scripted_place(w, nullptr);
            w->wall_push_dirs = wall_push_mask(&normal);
            if (w->wall_push_dirs & 0x300)
                w->bounds_override = A_WALLSET_X198;
            if (w->wall_push_dirs & 0xC00)
                w->bounds_override = A_WALLSET_Z198;
            anim = w->state == state::RunOntoRaisedPlace ? 11857 : 11855;
            mode = 2;
        } else {
            w->aux_timer = 3;
            w->wall_push_dirs = wall_push_mask(&normal);
            u32 zone = w->zone_info;
            if (mem_u16(zone + 0x26) & 0x30E8) {
                if (w->state != state::RunOntoRaisedPlace) {
                    w->scratch_flags |= 2;
                    if (w->location & location::Place40)
                        w->bounds_override = A_WALLSET_ZNEG690;
                    w->location = location::OnFloor;
                    anim = 13019;
                } else {
                    s16 place_id = mem_s16(zone + 0x24);
                    anim = 13018;
                    if (place_id == 166) {
                        w->location = location::Place80;
                        w->bounds_override = A_WALLSET_PLACE80_CLIMB;
                    } else if ((u16)(place_id - 196) < 4) {
                        w->location = location::Place200;
                        s16 stage_id = mem_s16(w->zone_info + 0x24);
                        w->bounds_override = (stage_id == 0xC4 || stage_id == 0xC6) ? A_WALLSET_PLACE200_CLIMB_A : A_WALLSET_PLACE200_CLIMB_B;
                    } else if ((u16)(place_id - 156) < 4) {
                        w->location = location::Place100;
                        if (w->wall_push_dirs & 0x300)
                            w->bounds_override = A_WALLSET_PLACE100_CLIMB_Z;
                        if (w->wall_push_dirs & 0xC00)
                            w->bounds_override = A_WALLSET_PLACE100_CLIMB_X;
                    } else {
                        w->location = location::Place40;
                        if (w->wall_push_dirs & 0x300)
                            w->bounds_override = A_WALLSET_PLACE40_CLIMB_Z;
                        if (w->wall_push_dirs & 0xC00)
                            w->bounds_override = A_WALLSET_PLACE40_CLIMB_X;
                        if ((w->weapon_flags & weapon_flags::HoldingWeapon) && mem_s32(A_OBJECTS + 180u * (u32)w->held_obj + 4) == 25)
                            weapon_release(w, 0);
                    }
                }
            } else {
                if (w->wall_push_dirs & 0x300)
                    w->bounds_override = A_WALLSET_X230;
                if (w->wall_push_dirs & 0xC00)
                    w->bounds_override = A_WALLSET_Z230;
                if (w->state == state::RunOntoRaisedPlace) {
                    anim = 11853;
                    w->location = (u16)((w->location & (u16)~location::OnFloor) | (location::InRing | location::OnApron));
                } else {
                    anim = 11852;
                    w->location = (u16)((w->location & (u16)~location::InRing) | (location::OnApron | location::OnFloor));
                }
            }
        }
        wrestler_set_anim(w, anim, mode);
        w->state_step++;
    }
        [[fallthrough]];
    case 1:
        if (w->scratch_flags & 1) {
            if (pair_slide_step(w, nullptr))
                w->state_step++;
            return;
        }
        w->facing = angle_add(w->facing, NM_DIV(angle_diff(w->turn_step, w->facing), (s16)w->aux_timer));
        w->aux_timer = (u16)(w->aux_timer - 1);
        if ((s16)w->aux_timer <= 0)
            w->state_step++;
        if (w->bounds_override && !(w->scratch_flags & 2))
            keep_in_bounds_self(w, 6.0f, 0, 46);
        return;
    case 2:
        if (w->bounds_override == 0) {
            if (!(w->scratch_flags & 2) || w->anim_frame >= 13) {
                wrestler_move_step_b(w, w->wall_push_dirs, 4.0f);
                keep_in_bounds_self(w, 2.0f, 0, 46);
            }
        } else {
            keep_in_bounds_self(w, (w->scratch_flags & 2) ? 2.0f : 6.0f, 0, 46);
        }
        if (w->anim_id == 11853 && w->anim_frame >= 17)
            w->location = location::InRing;
        if (w->anim_id == 11852 && w->anim_frame >= 21)
            w->location = location::OnFloor;
        if (move_event(ctx, 0) && (w->pose_flags & pose_flags::FallingThroughTable)) {
            w->pose_flags &= (u16)~pose_flags::FallingThroughTable;
            w->location = location::OnFloor;
            w->pos.y = 0.0f;
        }
        return;
    default:
        return;
    }
}



// N64 0x8010FCDC: state 0x06, R while running: step 0 the running move 208 (its animation by the
// move's style, speed 1); step 1 bounds (1.0) and the move's end, move_event(0), which hits nothing. The state has no
// hit test at all.
void state_06_run_r_move(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, ctx->slot, 208);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        w->state_step++;
        return;
    case 1:
        keep_in_bounds_self(w, 1.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

namespace {

// Whether the opponent is down for a dive: in a hold or carry state (action_flags 0xC0) 0x44 / 0x45, or
// 0x48-0x4B when its move (its own with action_flags 0x40, else its opponent's) lacks record flag
// 0x800000; otherwise lying (action_flags 0x08).
bool dive_target_down(const Wrestler *o) {
    if (!(o->action_flags & action_flags::InHold))
        return (o->action_flags & action_flags::Down) != 0;
    s32 cur_state = o->state;
    if (cur_state >= 68 && cur_state < 70)
        return true;
    if (cur_state < 72 || cur_state >= 76)
        return false;
    u32 move_rec = (o->action_flags & action_flags::Holding) ? o->move : g_wrestlers[o->opponent].move;
    return !(mem_u32(move_rec + 0x20) & 0x800000);
}

}  // namespace

// N64 0x8013A738: the dive w may make from the turnbuckle at `o` (0 for none), by w's trait attrs
// +0x38:
// - At a wrestler starting 0x82 (step below 3): 279 / 280 (traits 0x100000, 0x200000 when it is on
//   the floor or at raised place 0x40).
// - On the apron or the cage wall: 263 (traits 0x80).
// - In the ring: at a downed opponent 262 if allowed, else 261 (traits 0x40); at a standing one 257
//   if allowed, else 256 (traits 0x20).
// - On the floor or at raised place 0x40 (not the other three): 264 at a downed one (traits 0x100), else
//   263 (0x80).
s32 climb_check(const Wrestler *w, const Wrestler *o) {
    u32 traits = mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a));
    if (o->state == state::CarryDefender && o->state_step < 3) {
        u32 trait_bit = (o->location & (location::OnFloor | location::Place40)) ? 0x200000 : 0x100000;
        if (traits & trait_bit)
            return trait_bit == 0x200000 ? 280 : 279;
    }
    if ((o->location & (location::OnApron | location::CageWall)) && (traits & 0x80))
        return 263;
    if (o->location & location::InRing) {
        if (dive_target_down(o)) {
            if (move_allowed(w, o, 262))
                return 262;
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x40)
                return 261;
        } else {
            if (move_allowed(w, o, 257))
                return 257;
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x20)
                return 256;
        }
    }
    if (!(o->location & (location::OnFloor | location::Place40)))
        return 0;
    if (dive_target_down(o))
        return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x100) ? 264 : 0;
    return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80) ? 263 : 0;
}

// N64 0x8010EEE8: at corner `dir`: pos from 0x80146130 face down, 0x80146100 face up; with `set_facing` also
// the corner's facing (0x8014D1F8, 0x8014D208), which it returns either way.
s32 corner_place(Wrestler *w, s32 dir, s32 set_facing) {
    u32 corner_pos = ((w->pose_flags & pose_flags::FaceDown) ? 0x80146130 : 0x80146100) + 12u * (u32)dir;
    w->pos = {mem_f32(corner_pos), mem_f32(corner_pos + 4), mem_f32(corner_pos + 8)};
    s32 angle = mem_s32(((w->pose_flags & pose_flags::FaceDown) ? A_CORNER_OUT_ANGLES : A_CORNER_IN_ANGLES) + 4u * (u32)dir);
    if (set_facing)
        w->facing = angle;
    return angle;
}

// N64 0x801118D8: run_step, and when it did not change the state run_corner_stop (state 0x78). 1 only when
// run_corner_stop stopped it: a state changed by run_step returns 0, so the caller does not start its move.
static s32 corner_run_step(WrestlerCtx *ctx) {
    if (run_step(ctx, 1))
        return 0;
    return run_corner_stop(ctx->self, 1) != 0;
}

// N64 0x8011B5B0: a shove at a wall, by scratch_flags which:
// - 0x01 throws the other out over the ropes by the back of the head (11995), 0x02 up into the ring
//   (11997), both with the side's bounds.
// - 0x3FC at a raised place (bounds by the place): 13038 when the other lands up
//   on it (0x14C), else 13036 (it stays on the floor).
// The other's counter, grapple_flags and bounds follow; it is held hold_dist ahead, turned to face. 12 scale
// at places, else 4.
void state_0D_shove(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0: {
        w->hold_dist = dist_to(&w->pos, &o->pos);
        o->scratch_flags = w->scratch_flags;
        o->grapple_flags = w->grapple_flags;
        pair_scripted_place(w, nullptr);
        u32 zone = w->zone_info;
        Vec3 normal = {mem_f32(zone + 24), mem_f32(zone + 28), mem_f32(zone + 32)};
        w->wall_push_dirs = wall_push_mask(&normal);
        u16 counter = w->scratch_flags;
        s32 anim;
        auto by_side = [&](u32 wallset_300, u32 wallset_c00) {
            if (w->wall_push_dirs & 0x300)
                w->bounds_override = wallset_300;
            if (w->wall_push_dirs & 0xC00)
                w->bounds_override = wallset_c00;
        };
        if (counter & 3) {
            by_side(A_WALLSET_X230, A_WALLSET_Z230);
            anim = (counter & 1) ? 11995 : 11997;
        } else if (counter & 0x3FC) {
            if (counter & 0x28) {
                w->bounds_override = A_WALLSET_PLACE80_CLIMB;
            } else if (counter & 0xC0) {
                by_side(A_WALLSET_PLACE100_CLIMB_Z, A_WALLSET_PLACE100_CLIMB_X);
            } else if (!(counter & 0x300)) {
                by_side(A_WALLSET_PLACE40_CLIMB_Z, A_WALLSET_PLACE40_CLIMB_X);
            } else {
                s16 place_id = mem_s16(zone + 0x24);
                bool use_a = (counter & 0x100) ? (place_id == 0xC4 || place_id == 0xC6) : (place_id != 201 && place_id != 203);
                w->bounds_override = use_a ? A_WALLSET_PLACE200_CLIMB_A : A_WALLSET_PLACE200_CLIMB_B;
            }
            anim = ((counter & 0x14C) ? 2 : 0) | 0x32EC;
        } else {
            // No place bit (0x3FF clear): the branch at 0x8011B6C8 goes straight to 0x8011B800 with
            // s0 never set here, so the animation is the caller's s0. The handler is only called
            // from wrestler_update's jalr at 0x800E5D88 (g_state_handlers has no other reader),
            // where s0 is &g_wrestler_ctx (0x80159080, set at 0x800E5898); wrestler_set_anim takes
            // it as the s16 -28544 (anim_id becomes that; anim_player_set returns at once for an id
            // below 11737, and the rest of wrestler_set_anim runs on the player as it was). Not reached:
            // lockup_place_move, the only setter of 0x0D / 0x0F, always ors one of the place bits
            // 0x01-0x200 into scratch_flags.
            anim = (s32)A_WRESTLER_CTX;
        }
        o->bounds_override = w->bounds_override;
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        o->facing = angle_add(w->facing, 2048);
        Vec3 offset = {0.0f, 0.0f, w->hold_dist}, target, delta;
        point_at_offset(&w->pos, &offset, w->facing, &target);
        target.y = o->pos.y;
        vec_sub(&o->pos, &target, &delta);
        wrestler_translate(o, &delta);
        [[fallthrough]];
    }
    case 2:
        pair_follow(w, o, nullptr, (w->scratch_flags & 0x3FC) ? 12.0f : 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8011B934: shoved: over to the place the counter says (0x2B1 floor, 0x02 ring, 0x04 0x40, 0x08 0x80, 0x40
// 0x100, 0x100 0x200). Location 0x1000. Events by place and grapple_flags 0x04; at the end on the floor if pose_flags
// 0x8000.
void state_0E_shoved(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0: {
        u16 counter = w->scratch_flags;
        if (counter & 0x2B1) w->location = location::OnFloor;
        else if (counter & 2) w->location = location::InRing;
        else if (counter & 4) w->location = location::Place40;
        else if (counter & 8) w->location = location::Place80;
        else if (counter & 0x40) w->location = location::Place100;
        else if (counter & 0x100) w->location = location::Place200;
        wrestler_set_anim(w, o->anim_id + 1, 2);
        w->state_step++;
        return;
    }
    case 1: {
        w->location |= location::BetweenPlaces;
        pair_follow(w, o, nullptr, (w->scratch_flags & 0x3FC) ? 12.0f : 4.0f, 0, 0xFFFFE);
        u32 event_bits;
        if (w->scratch_flags & 0x2B1)
            event_bits = ((w->grapple_flags & grapple_flags::Strong) ? 0 : 0xC) | 0xA53;
        else
            event_bits = (w->grapple_flags & grapple_flags::Strong) ? 2644 : 2656;
        if (move_event(ctx, event_bits) && (w->pose_flags & pose_flags::FallingThroughTable)) {
            w->pose_flags &= (u16)~pose_flags::FallingThroughTable;
            w->location = location::OnFloor;
            w->pos.y = 0.0f;
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x801240F4: a running weapon strike (generic move 109, 12492 + 5 x kind; kind 3, strike_land 0x400).
void state_08_run_weapon_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 5 * weapon_anim_family(w, 0) + 12492, 1);
        wrestler_set_generic_move(w, 109);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        s32 target = strike_hit_test(w, 0, 3);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::RunningWeapon);
        }
        [[fallthrough]];
    }
    case 2:
        strike_keep_in_bounds(w);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800E6424: whipped on the floor into a wall (flag +0x28 0x01; 12005), turning off it over 6 frames. A mash (A,
// B, L, R; one try, not against a finisher mode) rolls chance_roll kind 3 to stay up (12004) rather than be knocked
// back into it (12003, the time down).
void state_15_run_into_wall(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 12005, 3);
        u32 zone = w->zone_info;
        s32 wall_angle = vec_xz_angle(mem_f32(zone + 0x18), mem_f32(zone + 0x20));
        w->count_timer = 0;
        w->state_step++;
        w->turn_step = angle_diff(wall_angle, w->facing) / 6;
        [[fallthrough]];
    }
    case 1:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer < 7)
            w->facing = angle_add(w->facing, w->turn_step);
        if (!(w->run_flags & run_flags::AfterHop) && ((w->meter_flags & meter_flags::FinisherMode) || !(ctx->rec_a->meter_flags & meter_flags::FinisherMode))) {
            if (!(w->scratch_flags & 1) && (ctx->pressed & (btn::A | btn::B | btn::L | btn::R))) {
                w->scratch_flags |= 1;
                if (chance_roll(w, nullptr, 3))
                    w->scratch_flags |= 2;
            }
        }
        if (!(w->anim_frames_left > 0)) {
            s32 anim = 12003;
            if (w->scratch_flags & 2) {
                anim = 12004;
                w->state_step = 3;
            } else {
                w->state_step++;
            }
            wrestler_set_anim(w, anim, 3);
            host_sfx_slot(w->slot, zone_landing_sound(w->zone_info));
        }
        return;
    case 2:
        if (move_event(ctx, 0x24C)) {
            w->escape = (s16)escape_time(w, nullptr, 4);
            mash_count(w, 0, 0);
        }
        return;
    case 3:
        move_event(ctx, 0x45);
        return;
    default:
        return;
    }
}

// N64 0x8010E9AC: knocked out by the run (12625: smacked hard, falls flat on the back, out cold), events 0xA4D.
void state_16_run_knockout_fall(WrestlerCtx *ctx) {
    wrestler_set_anim(ctx->self, 12625, 3);
    move_event(ctx, 0xA4D);
}

// N64 0x8010EC90: placed at corner `dir`, a quick deliberate running turn to a stop (12055) toward the corner's diagonal
// (0x8014D1F8: 512 / 1536 / -1536 / -512, 341 a frame); turned, the events 0x46.
void state_19_run_stop_turn(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        corner_place(w, w->dir, 0);
        wrestler_set_anim(w, 12055, 0);
        if (wrestler_turn_toward(w, mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)w->dir), 341, 0))
            w->state_step++;
    } else if (w->state_step == 1) {
        move_event(ctx, 0x46);
    }
}

// N64 0x800E7498 (0x1D): L at a runner: 11975 drops flat to the mat, watching it pass over.
// - 11976 (trait LeapRunner, or LeapOrDropRunner with a d-pad held) leaps over it instead.
// - Within the strike window it counts as dodging (scratch_flags 0x01), and a runner in 0x03 step 2
//   it touches goes over (0x1E).
// - After the window the slide; bounds; events.
// (IDA's chunk at 0x800E74B8 is part of this handler: checked, matches.)
void state_1D_l_vs_runner(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->scratch_flags &= 0xFFFE;
    if (w->state_step == 0) {
        u32 attr_bits = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
        u32 leap = (attr_bits & trait::LeapOrDropRunner) ? (u32)(ctx->buttons & btn::DPad) : (attr_bits & trait::LeapRunner);
        wrestler_set_anim(w, leap ? 11976 : 11975, 3);
        w->state_step++;
        return;
    }
    if (w->state_step < 0 || w->state_step > 2)
        return;
    if (w->state_step == 1 && !(w->anim_frame < w->anim_player.hit_start) && !(w->anim_player.hit_end < w->anim_frame)) {
        w->scratch_flags |= 1;
        s32 touched = wrestler_probe_contact(w, nullptr, -1);
        if (touched != -1 && touched < 4) {
            Wrestler *runner = &g_wrestlers[touched];
            if (runner->state == state::Running && runner->state_step == 2) {
                runner->opponent = w->slot;
                runner->pair_other = w->slot;
                wrestler_set_state_now(runner, state::RunnerHopOver);
                w->state_step++;
            }
        }
    }
    if (w->anim_player.hit_end < w->anim_frame)
        wrestler_slide(w, 4.0f);
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    move_event(ctx, 0);
}

// N64 0x800E7658: state 0x1E, the runner going over someone dodging it at L (0x1D) (11978: a small leap while running;
// generic move 31 applied to the runner itself, spirit_def -2; run_flags 0x1A0), running on; at its end back to the run
// (0x03 step 2). The first hop since standing (hop_overs 0) clears the rebound count and keeps AfterHop (0x80); from the
// second on the count is kept and AfterHop is cleared.
// (IDA's chunk at 0x800E76D0 is part of this handler: checked, matches.)
void state_1E_run_hop_over(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        weapon_release(w, 0);
        wrestler_set_anim(w, 11978, 2);
        w->run_flags |= (run_flags::Whipped | run_flags::AfterHop | run_flags::Hopping);
        wrestler_set_generic_move(w, 31);
        hit_move_copy(w, w);
        apply_damage(ctx->rec_a, w);
        w->state_step++;
        [[fallthrough]];
    case 1:
        run_step(ctx, 1);
        if (w->anim_frames_left > 0)
            return;
        w->run_flags &= (u16)~run_flags::Hopping;
        if (w->hop_overs > 0)
            w->run_flags &= (u16)~run_flags::AfterHop;
        else
            w->rebound_count = 0;
        w->hop_overs = (s16)(w->hop_overs + 1);
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        w->reversal_flags &= 0xFD;
        return;
    default:
        return;
    }
}

// N64 0x8013BB78: a running move at a target off the side (move_num; 267 straight to step 4, else the take-off, the
// flight by special_move_kind 1).
// - The side's bounds and direction by run_target.
// - Flags8a 0x40 until past the hit window, which also hits the others (wrestlers_knock_off_apron).
// - At the end the settle 0x30 with a hit, else special_move_land.
void state_71_running_target_move(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        w->dive_flags = 0;
        wrestler_start_move(w, ctx->slot, w->move_num);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        if (w->run_target & 1) {
            w->wall_push_dirs = 3072;
            w->bounds_override = A_WALLSET_Z230;
        } else {
            w->wall_push_dirs = 768;
            w->bounds_override = A_WALLSET_X230;
        }
        if (w->move_num == 267)
            w->state_step = 4;
        else
            w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, move_anim_id(w, 1), 1);
        w->state_step++;
        return;
    case 2:
        if (w->anim_frame >= w->anim_player.hit_start)
            w->location = (u16)((w->location & (u16)~(location::InRing | location::OnFloor)) | location::OnFloor);
        if (special_move_kind(w, ctx->rec_a, 1 /* asm: a2 left over from the dispatcher; only 265 / 266 (kind 12) reach here */)) {
            if (w->dive_flags & dive_flags::Landed)
                stats_count(w, ctx->rec_a, hit_stat::Landed);
            w->state_step++;
        }
        if (w->anim_player.location != 2)
            w->location = (u16)((w->location & (u16)~(location::InRing | location::OnFloor)) | location::InRing);
        [[fallthrough]];
    case 3:
        w->pose_flags |= pose_flags::Airborne;
        if (!(w->dive_flags & dive_flags::Landed))
            g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        wrestlers_knock_off_apron(w, hit_flags::OffApron);
        if (w->anim_frame >= w->anim_player.hit_end) {
            w->pose_flags &= (u16)~pose_flags::Airborne;
            if (w->anim_player.location == 2)
                aerial_push_apart(w, 0);
            else
                wrestler_move_step_b(w, w->wall_push_dirs, 4.0f);
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        }
        if (!(w->anim_frames_left > 0)) {
            anim_end_apply(w);
            if (w->dive_flags & dive_flags::Landed)
                wrestler_set_state_now(w, state::SettleAfterAnimation);
            else
                special_move_land(w);
        }
        return;
    case 4:
        if (w->anim_player.location != 2) {
            wrestler_move_step_b(w, w->wall_push_dirs, 4.0f);
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        }
        move_event(ctx, 0x2000);
        return;
    default:
        return;
    }
}

// N64 0x8013B9E0: the running flying move (278) off a run at a side (not to a corner): run_step until it takes off,
// then the flight (aerial_step, special_move_kind 1). At the end the settle 0x30 with a hit, else special_move_land.
void state_78_running_move(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        if (corner_run_step(ctx)) {
            w->dive_flags = 0;
            wrestler_start_move(w, ctx->slot, 278);
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            w->state_step++;
        }
        return;
    case 1:
        if (special_move_kind(w, o, 1 /* asm: a2 left over; move 278 makes it kind 9 */)) {
            if (w->dive_flags & dive_flags::Landed)
                stats_count(w, o, hit_stat::Landed);
            w->state_step++;
        }
        [[fallthrough]];
    case 2:
        if (!(w->dive_flags & dive_flags::Landed))
            g_frame_bits &= ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot);
        aerial_push_apart(w, 0);
        aerial_step(w, o, 1);
        if (!(w->anim_frames_left > 0)) {
            anim_end_apply(w);
            if (w->dive_flags & dive_flags::Landed)
                wrestler_set_state_now(w, state::SettleAfterAnimation);
            else
                special_move_land(w);
        }
        return;
    default:
        return;
    }
}

// N64 0x8011F590: rolling out of the ring or back: to the ring side `dir` (ring_zone_of).
// - Step 0: 12135 / 12137 (12136 / 12138 with pose_flags 0x01) by the angle.
// - Step 1: at its end the roll toward the next side: 12139 rolling to the right (side dir + 1) or
//   12140 rolling to the left (dir - 1), its step to the 185 line and turn spread over its length.
// - Step 2: the roll, then its anim + 2 (12141 / 12142).
// - Step 3: the events (0x200).
void state_99_roll(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        w->dir = (s16)ring_zone_of(&w->pos);
        s32 side_offset = angle_diff(w->facing, mem_s32(A_SIDE_ANGLES + 4u * (u32)w->dir));
        s32 anim;
        if (w->pose_flags & pose_flags::FaceDown)
            anim = (side_offset < 1 ? 2 : 0) | 0x2F68;
        else
            anim = side_offset > 0 ? 12137 : 12135;
        wrestler_set_anim(w, anim, 6);
        w->state_step++;
        return;
    }
    case 1: {
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        if (!(w->pose_flags & pose_flags::FaceDown))
            w->facing = angle_add(w->facing, 2048);
        anim_end_apply(w);
        s32 cur_anim = w->anim_id, anim, target_angle;
        if (cur_anim >= 12135 && cur_anim < 12137) {
            anim = 12139;
            target_angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)((w->dir + 1) & 3));
        } else if (cur_anim >= 12137 && cur_anim < 12139) {
            anim = 12140;
            target_angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)((w->dir - 1) & 3));
        } else {
            // Any other animation: the branches at 0x8011F6C0 / 0x8011F6E4 skip setting s2 (the
            // animation) and s1 (the target angle), so wrestler_set_anim at 0x8011F714 gets the
            // caller's s2 and the turn the caller's s1. Neither wrestler_update nor this handler
            // sets them; they are wrestler_tick's, which differ by path (the pad index or slot << 24
            // in s1, 7 or 56 x slot in s2, and on the g_match_type 0x2000000 path s1 is wrestler_tick's
            // own caller's), so the decomp cannot reproduce them. Not reached: state 0x99 is entered
            // only at step 0 (nm_down.cpp's wrestler_set_state_now), which always sets 12135-12138,
            // and nothing between steps 0 and 1 changes anim_id.
            NM_UNDECOMPILED("state_99_roll: an animation out of range");
        }
        wrestler_set_anim(w, anim, 1);
        s32 n = w->anim_player.frame_count;
        w->turn_step = NM_DIV(angle_diff(target_angle, w->facing), n);
        switch (w->dir) {
        case ring_side::Far:
            w->step_vec.x = 0.0f;
            w->step_vec.z = (f32)((185.0 - (f64)w->point_120.z) / (f64)n);
            break;
        case ring_side::Right:
            w->step_vec.x = (f32)((185.0 - (f64)w->point_120.x) / (f64)n);
            w->step_vec.z = 0.0f;
            break;
        case ring_side::Near:
            w->step_vec.x = 0.0f;
            w->step_vec.z = (f32)((-185.0 - (f64)w->point_120.z) / (f64)n);
            break;
        case ring_side::Left:
            w->step_vec.x = (f32)((-185.0 - (f64)w->point_120.x) / (f64)n);
            w->step_vec.z = 0.0f;
            break;
        default:
            break;
        }
        w->step_vec.y = 0.0f;
        w->state_step++;
        return;
    }
    case 2:
        w->facing = angle_add(w->facing, w->turn_step);
        wrestler_translate(w, &w->step_vec);
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (!(w->anim_frames_left > 0)) {
            wrestler_set_anim(w, w->anim_id + 2, 1);
            w->state_step++;
        }
        return;
    case 3:
        move_event(ctx, 0x200);
        return;
    default:
        return;
    }
}

// N64 0x800EAD70: C-down leapfrog over a downed wrestler ahead (leap_over_slot, from input_run; 11979 leaps over it,
// turning to face it on the way down); its time down gets the jump's length unless scratch_flags 0x02. Sliding 4, or
// 8 from frame 14 when pushed into someone down; the events.
void state_9E_leapfrog(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 11979, 3);
        Wrestler *downed = &g_wrestlers[w->leap_over_slot];
        if (!(downed->scratch_flags & 2))
            downed->escape = (s16)(downed->escape + w->anim_player.frame_count);
        w->facing = w->turn_step;
        w->state_step++;
    }
    if (w->state_step == 1) {
        s32 touched = wrestler_probe_contact(w, nullptr, -1);
        if (touched != -1 && touched < 4) {
            if (!(g_wrestlers[touched].action_flags & action_flags::Down))
                wrestler_slide(w, 4.0f);
            else if (w->anim_frame >= 14)
                wrestler_slide(w, 8.0f);
        }
        move_event(ctx, 0);
    }
    keep_in_bounds_self(w, 1.0f, 0, 2);
}

// N64 0x800EAEDC: a runner (C-down held) jumping over a downed wrestler in its path (11980; leap_over_slot is the one down,
// from run_target_downed; action_flags 0x20; its time down as 0x9E). At the end with C-down held the run on (anim_pick
// 5, 0x03 step 2), else anim_pick 6, sliding 12, the events.
void state_9F_run_dodge(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->action_flags |= action_flags::Running;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 11980, 3);
        Wrestler *downed = &g_wrestlers[w->leap_over_slot];
        if (!(downed->scratch_flags & 2))
            downed->escape = (s16)(downed->escape + w->anim_player.frame_count);
        w->state_step++;
    } else if (w->state_step == 1) {
        s32 touched = wrestler_probe_contact(w, nullptr, -1);
        if (touched != -1 && (touched >= 4 || !(g_wrestlers[touched].action_flags & action_flags::Down)))
            wrestler_slide(w, 4.0f);
        if (!(w->anim_frames_left > 0)) {
            anim_end_apply(w);
            if (ctx->buttons & btn::CDown) {
                wrestler_set_anim(w, anim_pick(ctx, 5, 0), 3);
                wrestler_set_state_now(w, state::Running);
                w->state_step = 2;
                w->reversal_flags &= 0xFD;
            } else {
                wrestler_set_anim(w, anim_pick(ctx, 6, 0), 1);
                w->state_step++;
            }
        }
    } else if (w->state_step == 2) {
        wrestler_slide(w, 12.0f);
        move_event(ctx, 0);
    }
    keep_in_bounds_self(w, 1.0f, 0, 2);
}

// N64 0x80129F04: a running grapple: style 1 or 3 by rear (grapple_flags 0x80) against the move (104 the other way);
// the move's follow-up move (+4), if it has one, set to 73 for move 104 from behind or 30 for another move from the
// front. Events 0x480.
// - The write goes into the slot's own copy of the record (g_movesets), so it would stay until the slot's move set is
//   unpacked again. It never happens with the game's data: the only running grapples are moves 104 and 105, and no move
//   that can fill those two slots has a follow-up (every code of their lists read from the ROM, 2026-12-30).
void state_A0_running_grapple_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    state_bounds(w, ctx->rec_a, nullptr, 0);
    if (w->state_step == 0) {
        bool rear = (w->grapple_flags & grapple_flags::Rear) != 0;
        s32 style = (w->move_num == 104 ? rear : !rear) ? 3 : 1;
        if (mem_u16(w->move + 4)) {
            if (w->move_num == 104) {
                if (rear)
                    mem_w16(w->move + 4, 73);
            } else if (!rear) {
                mem_w16(w->move + 4, 30);
            }
        }
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, move_anim_id(w, style), 2);
        w->state_step++;
    } else if (w->state_step == 1) {
        move_table_break(w);
        move_event(ctx, 0x480);
    }
}

// N64 0x8012A034: taken by a running grapple: the attacker's animation + 1, the slide; events 0x7A00.
void state_A1_running_grapple_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    switch (w->state_step) {
    case 0:
        pair_scripted_place(w, o);
        wrestler_set_anim(w, o->anim_id + 1, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2:
        move_table_break(w);
        move_event(ctx, 0x7A00);
        return;
    default:
        return;
    }
}

// N64 0x8010E9E8: slumped in a corner after being run into it (ids +1 when pose_flags bit 0).
// - Turns to the corner's facing in 12050, then 12052 and a move 13 hit once it ends.
// - Slumped in 12056, held by the escape count (frame_flags 0x05) until recover_tick lets it stand in
//   12058 (mode 0); once the match is over (match_flags[1] 0x40 MatchOver) and it won the fall
//   (end_flags 4 WonFall) it plays 12058 at once in mode 2.
// - run_flags 0x40 with pose_flags bit 0 clear instead plays 12060 (hit hard in the corner, stumbling
//   forward out of it) and slides out at 4.0 in step 6.
void state_18_corner_slump(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u16 face_down = w->pose_flags & pose_flags::FaceDown;
    switch (w->state_step) {
    case 0: {
        s32 angle = corner_place(w, w->dir, 0);
        wrestler_set_anim(w, face_down | 0x2F12, 2);
        if (wrestler_turn_toward(w, angle, 341, 0)) {
            if (face_down || !(w->run_flags & run_flags::StrongWhip)) {
                wrestler_set_anim(w, face_down | 0x2F14, 2);
                w->state_step++;
            } else {
                wrestler_set_anim(w, 12060, 2);
                w->state_step = 6;
            }
        }
        return;
    }
    case 1:
        w->frame_flags |= frame_flags::CornerSlumped;
        if (w->anim_frames_left <= 0) {
            wrestler_set_generic_move(w, 13);
            hit_move_copy(w, w);
            apply_damage(ctx->rec_a, w);
            wrestler_set_step(w, 2);
        }
        return;
    case 2:
        w->escape = escape_time(w, nullptr, 2);
        w->fall_chance = 0;
        mash_count(w, 0, 0);
        w->state_step++;
        // fall through
    case 3:
        corner_place(w, w->dir, 1);
        wrestler_set_anim(w, face_down | 0x2F18, 0);
        w->fall_chance++;
        w->state_step++;
        // fall through
    case 4:
        w->frame_flags |= (frame_flags::CornerSlumped | frame_flags::CornerSlumpWaiting);
        if ((g_match_flags[1] & match_flags1::MatchOver) && (w->end_flags & end_flags::WonFall)) {
            wrestler_set_anim(w, face_down | 0x2F1A, 2);
            w->state_step++;
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->stick_pushed) {
                w->escape = 0;
            } else {
                wrestler_set_anim(w, face_down | 0x2F1A, 0);
                w->state_step++;
            }
        }
        return;
    case 5:
        w->frame_flags |= (frame_flags::CornerSlumped | frame_flags::CornerSlumpRising);
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 6:
        w->misc_flags |= misc_flags::CornerStumble;
        wrestler_slide(w, 4.0f);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x800DA2F0: asks for an area change.
static void match_request(s32 area) {
    mem_w16(A_AREA_REQUEST, 1);
    mem_w32(A_AREA_REQUEST_ARENA, (u32)area);
}

// N64 0x800EDCF4: leaving for another area through zone id's door (not in ladder matches or rules 0x200000).
// - The area comes from table 0x80145140.
// - Both go to state 0xBE AreaChange (aux_timer 10000; a 0x1000 door entry sets match flag 0x04 and timer 4, 6 after
//   a run).
// - The wrestlers' order at 0x80159608: those going first, then the rest by distance.
s32 area_change(Wrestler *a, Wrestler *b) {
    if ((g_match_type & match_type::Ladder) || (g_match_rules & match_rules::NoAreaChange))
        return 0;
    a->misc_flags |= misc_flags::LeavingArea;
    mem_w32(A_PREV_ARENA, (u32)mem_s32(A_ARENA));
    u32 entry = 0x80145140;
    while (mem_s16(entry) != mem_s16(a->zone_info + 0x24)) {
        entry += 4;
        if (mem_s16(entry) == -1)
            return 0;
    }
    s16 kind = mem_s16(entry + 2);
    s32 area;
    if (kind < 0)
        area = mem_s32(A_ARENA) + 10;
    else if (kind & 0x4000)
        area = mem_s32(A_ARENA) - 10;
    else if (kind & 0x2000)
        area = mem_s32(A_ARENA_BD5A0_COPY) + 10;
    else
        area = (u8)kind;
    mem_w32(A_NEXT_ARENA, (u32)area);
    match_request(area);
    wrestler_set_state(a, state::AreaChange);
    u16 timer = 10000;
    if (kind & 0x1000) {
        g_match_flags[0] |= 4;
        timer = a->prev_state == state::Running ? 6 : 4;
    }
    a->aux_timer = timer;
    if (b) {
        wrestler_set_state(b, state::AreaChange);
        b->aux_timer = a->aux_timer;
    }
    u32 order = A_AREA_CHANGE_ORDER;
    for (s32 i = 3; i >= 0; i--)
        mem_w32(order + 4u * (u32)i, 0xFFFFFFFF);
    s32 first = 2;
    if (a->prev_state == state::Running) {
        mem_w32(order, (u32)(a->slot | area_change_order::Running));
        first = 1;
        a->scratch_flags |= 1;
    } else {
        mem_w32(order, (u32)(a->slot | area_change_order::Walking));
        mem_w32(order + 4, (u32)(b->slot | area_change_order::Partner));
    }
    f32 dist[4];
    s32 n = 0;
    for (s32 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id == -1 || i == (s32)(u8)mem_u32(order) || i == (s32)(u8)mem_u32(order + 4))
            continue;
        s32 rank = first + n++;
        mem_w32(order + 4u * (u32)rank, (u32)i);
        dist[rank] = dist_to(&a->pos, &g_wrestlers[i].pos);
    }
    for (s32 i = first; i < first + n - 1; i++) {
        for (s32 j = i + 1; j < first + n; j++) {
            if (dist[j] < dist[i]) {
                f32 swap_dist = dist[j];
                dist[j] = dist[i];
                dist[i] = swap_dist;
                u32 swap_entry = mem_u32(order + 4u * (u32)j);
                mem_w32(order + 4u * (u32)j, mem_u32(order + 4u * (u32)i));
                mem_w32(order + 4u * (u32)i, swap_entry);
            }
        }
    }
    return 1;
}

}  // namespace nm
