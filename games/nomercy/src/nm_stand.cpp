// Standing (state 0x01) and the input checks it runs in priority order. Each check returns 1 when it
// took over (changed the state).
#include "nm_funcs.h"

namespace nm {

// ---- tag rules and the like (no effect outside tag and survival matches) ----

// N64 0x80137D90: whether a wrestler may act (in tag matches, a partner only while a legal
// wrestler is outside, or while its own partner is in a hold without action_flags 0x400).
s32 wrestler_may_act(const Wrestler *w) {
    if (!(g_match_type & match_type::Tag))
        return 1;
    if (g_match_rules & match_rules::NoTag)
        return 1;
    if (!(mem_s32(A_ARENA) < arena_id::FirstBackstage))
        return 1;
    if (w->role_flags & role_flags::Legal)
        return 1;
    u16 partner_flags = w->partner_action_flags;
    if ((partner_flags & action_flags::InHold) && !(partner_flags & action_flags::NoPartnerSave))
        return 1;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1 || (o->end_flags & end_flags::Out) || !(o->role_flags & role_flags::Legal))
            continue;
        if (!(o->location & (location::InRing | location::OnApron)))
            return 1;
    }
    return 0;
}

// N64 0x80137E74: the tag place flags of a wrestler who may not act; non-zero sends it to its corner.
s32 stand_flags_update(Wrestler *w) {
    if (wrestler_may_act(w)) {
        w->tag_place_flags &= (u8)~(tag_place_flags::OutOfPlace | tag_place_flags::TaggedOut);
        return 0;
    }
    if (!(w->act_flags & (act_flags::Perched | act_flags::ClimbingDown | act_flags::Taunting)) && (w->location & location::OnApron)) {
        s32 team_offset = w->slot & 2;
        if (w->ring_zone == mem_s8(0x8014DCA0 + team_offset) || w->ring_zone == mem_s8(0x8014DCA1 + team_offset)) {
            w->tag_place_flags &= (u8)~(tag_place_flags::OutOfPlace | tag_place_flags::TaggedOut);
            return 0;
        }
    }
    w->tag_place_flags |= tag_place_flags::OutOfPlace;
    return (w->tag_place_flags & tag_place_flags::OutOfPlaceTooLong) != 0;
}

// N64 0x801203D0: whether the wrestler is allowed in the ring now (1) or not (0).
s32 illegal_check(Wrestler *w) {
    u32 type = g_match_type;
    if (type & (match_type::Elimination | match_type::TripleThreat))
        return (w->role_flags & (role_flags::GuestReferee | role_flags::Legal)) != 0;
    if (type & (match_type::Singles | match_type::Handicap)) {
        s32 in_play = 0;
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *o = &g_wrestlers[i];
            if (o->roster_id == -1)
                continue;
            if (o->role_flags & role_flags::Legal)
                in_play += (o->location & location::OnFloor) != 0;
            else if (o->role_flags & role_flags::RunIn)
                in_play += (o->entrant_flags & entrant_flags::FreshRunIn) != 0;
        }
        if ((w->role_flags & role_flags::RingsideAlly) && ((w->partner_action_flags & action_flags::InHold) || in_play))
            return 1;
        if (w->role_flags & role_flags::RunIn) {
            if (w->entrant_flags & entrant_flags::FreshRunIn)
                return 1;
            if ((w->partner_action_flags & action_flags::InHold) || in_play)
                return 1;
        }
        if (w->role_flags & (role_flags::GuestReferee | role_flags::Legal))
            return 1;
    }
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (w->role_flags & role_flags::Legal)
        return 1;
    if ((w->location & location::OnFloor) && w->state != state::Running)
        return 1;
    return tag_may_be_in_ring(w) ? 1 : 0;
}

// N64 0x80137FD0: in tag matches, the illegal partner's readiness bits by state.
void tag_reach_flags_update(Wrestler *w) {
    if (!(g_match_type & match_type::Tag) || (g_match_rules & match_rules::NoTag))
        return;
    if (w->partner == w->slot)
        return;
    u8 bits = 0;
    switch (w->state) {
    case state::Standing: if (w->location & location::OnApron) bits = tag_place_flags::TagReachSide; break;
    case state::Running: if ((w->location & location::OnApron) && w->state_step < 4) bits = tag_place_flags::TagReachSide; break;
    case state::ApronDodge: bits = tag_place_flags::TagReachSide; break;
    case state::TurnbucklePerch: if (w->act_flags & (act_flags::Perched | act_flags::Taunting)) bits = tag_place_flags::TagReachCorner; break;
    case state::Taunt: if (w->state_step == 1 && (w->location & location::OnApron)) bits = tag_place_flags::TagReachSide; break;
    case state::ApronPartnerWaiting: bits = w->state_step < 2 ? tag_place_flags::TagReachSide : tag_place_flags::TagReachCorner; break;
    default: break;
    }
    w->tag_place_flags = (w->tag_place_flags & (u8)~(tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner)) | bits;
}

// N64 0x8011CD60: adds to health (capped by health_max); at 0 the run-in roll for its side. Mode 0
// and 2 also remember the amount (+0xBE) and flash on a loss; mode 2 changes nothing else.
void wrestler_add_health(Wrestler *w, s32 amount, s32 mode) {
    if (mode != 2) {
        w->health = (s16)(w->health + amount);
        if (w->health_max < w->health)
            w->health = w->health_max;
        if (!(w->health > 0)) {
            w->health = 0;
            if ((g_match_type & match_type::Singles) && w->slot < 2) {
                u16 armed = mem_u16(A_RUNIN_ARM_BITS + 2 * w->slot);
                if (g_match_type & match_type::Championship) {
                    u16 once = mem_u16(0x801465B0 + 2 * w->slot);
                    if (!(mem_u16(A_RUNIN_FLAGS) & once)) {
                        if (chance_check(250))
                            mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | armed);
                        mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | once);
                    }
                } else if (chance_check(500)) {
                    mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | armed);
                }
            }
        }
    }
    if (mode == 0 || mode == 2) {
        w->last_damage = (s16)abs_i(amount);
        if (amount < 0) {
            w->hit_flash_timer = 30;
            w->meter_flags |= meter_flags::HitFlash;
        }
    }
}

// N64 0x8011CF14: op 0 restarts, op 1 the regen tick: every 60 frames adds the attribute record's regen (the byte
// at attrs +0x03); with bonus_flags 0x02 (has bled) every 90 frames adds regen_bled (the byte at attrs +0x04).
void health_regen(Wrestler *w, s32 op) {
    if (op == 0) {
        w->regen_timer = 0;
        return;
    }
    if (op != 1)
        return;
    s32 every, amount;
    if (w->bonus_flags & bonus_flags::Bled) {
        every = 90;
        amount = mem_s8(w->attrs + offsetof(WrestlerAttrs, regen_bled));
    } else {
        every = 60;
        amount = mem_s8(w->attrs + offsetof(WrestlerAttrs, regen));
    }
    w->regen_timer++;
    if (w->regen_timer < every)
        return;
    w->regen_timer = 0;
    wrestler_add_health(w, amount, 1);
}

// N64 0x800EC484: C-right: the nearest other wrestler (not the partner or the opponent) becomes
// the opponent.
s32 opponent_switch_nearest(Wrestler *w, u16 pressed) {
    if (!(pressed & btn::CRight))
        return 0;
    struct Near {
        s32 slot;
        s32 pad;
        f32 dist;
    } list[4];
    for (s32 i = 3; i >= 0; i--)
        list[i].slot = -1;
    s32 n = 0;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1 || i == w->slot)
            continue;
        list[n].slot = i;
        list[n].dist = dist_to(&w->point_120, &o->point_120);
        n++;
    }
    for (s32 i = 0; i < n - 1; i++)
        for (s32 k = i + 1; k < n; k++)
            if (list[k].dist < list[i].dist) {
                Near swap = list[i];
                list[i] = list[k];
                list[k] = swap;
            }
    for (s32 i = 0; i < 4; i++) {
        if (list[i].slot == w->partner)
            list[i].slot = -1;
        if (list[i].slot == w->opponent)
            list[i].slot = -1;
    }
    for (s32 i = 0; i < 4; i++) {
        if (list[i].slot != -1) {
            w->opponent = list[i].slot;
            host_hud("nullsub_hud_a", (s8)w->slot, (s8)list[i].slot);
            return 1;
        }
    }
    return 0;
}

// N64 0x8012BE50: the ring corner within reach (kind 0-3: 43.84, 56.57, 73.54, 127.28) of point, or -1.
s32 nearest_corner(const Vec3 *point, s32 kind) {
    f32 reach = 0.0f;
    switch (kind) {
    case 0: reach = 43.840622f; break;
    case 1: reach = 56.5685425f; break;
    case 2: reach = 73.5391083f; break;
    case 3: reach = 127.279221f; break;
    default:
        // Any other kind leaves f20 unset (the jumps at 0x8012BE88 / 0x8012BEA0 go straight to the loop
        // at 0x8012BEF8), so the reach is whatever float the caller had in its callee-saved f20. Not
        // reached: all nine call sites pass a constant 0-3 in a1 (0x800E8940, 0x80110004,
        // 0x80110144, 0x80111174, 0x80111214, 0x8011FA50, 0x80129680, 0x80129990, 0x8013E2AC).
        NM_UNDECOMPILED("nearest_corner: kind out of range");
    }
    for (s32 i = 0; i < 4; i++) {
        Vec3 corner = {mem_f32(A_RING_CORNERS + 12 * i), mem_f32(A_RING_CORNERS_Y + 12 * i), mem_f32(A_RING_CORNERS_Z + 12 * i)};
        if (dist_to(&corner, point) <= reach)
            return i;
    }
    return ring_corner::None;
}

// N64 0x8013F820: nobody is using the corner w->dir names (the loop does not skip w itself).
s32 corner_free(const Wrestler *w) {
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1 || o->dir != w->dir)
            continue;
        if (o->state == state::SlumpedInCorner && o->state_step < 5)
            return 0;
        if (o->state == state::TurnbucklePerch || o->state == state::CornerTaunt || o->state == state::AerialAttackAtDownedOpponent)
            return 0;
        if (o->frame_flags & frame_flags::HeldUpsideDown)
            return 0;
    }
    return 1;
}

// ---- the input checks ----

// N64 0x8013D8BC: on the apron, walking along it into the next corner (state 0x02).
// - Needs the d-pad held along the apron (side_input_check: 1 or 2) for 9 frames.
// - The corner is the ring zone (one back, mod 4, for side 1, which sets pose_flags 0x04).
// - Nobody may be walking to the same corner already.
s32 input_apron_dpad(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(w->location & location::OnApron)) {
        w->apron_hold = 0;
        return 0;
    }
    s32 along = side_input_check(w, w->wall_dirs);
    if (!along || !(w->wall_dirs & ctx->buttons) || !may_act_b(w)) {
        w->apron_hold = 0;
        return 0;
    }
    if (++w->apron_hold < 9)
        return 0;
    s32 corner = w->ring_zone;
    if (along == 1)
        corner = (corner - 1) & 3;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *o = &g_wrestlers[i];
        if (o->roster_id != -1 && o->state == state::ApronCornerWalk && o->dir == corner)
            return 0;
    }
    w->pose_flags &= (u16)~pose_flags::CounterClockwise;
    if (along == 1)
        w->pose_flags |= pose_flags::CounterClockwise;
    w->dir = (s16)corner;
    w->apron_hold = 0;
    wrestler_set_state_now(w, state::ApronCornerWalk);
    return 1;
}

// N64 0x8013E280: climbing a turnbuckle, at a free corner the d-pad points at (0x8014D228 by corner).
// - In the ring, C-down with a dive available (climb_check): climbs up for it (0x0A, move_num).
// - In the ring, A with has_move_a 0x4000 (move 270) at a downed opponent in the ring: 0x74 (weapon dropped).
// - In the ring, the control stick pushed (stick_pushed): the corner taunt 0x1C, or with a weapon the plain
//   taunt 0x1B, unless role_flags 0x01.
// - On the apron, C-down with a dive available and the d-pad along it (0x8014DF6C by side): climbs the
//   corner ahead when it is free.
s32 input_climb_turnbuckle(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->location & location::InRing) {
        w->dir = (s16)nearest_corner(&w->point_120, 1);
        if (w->dir != ring_corner::None && (ctx->buttons & btn::DPad) == mem_u16(A_CORNER_DPAD + 2u * (u32)w->dir) && corner_free(w)) {
            if (ctx->pressed & btn::CDown) {
                s32 move_id = climb_check(w, ctx->rec_a);
                if (move_id) {
                    w->move_num = (s16)move_id;
                    wrestler_set_state_now(w, state::TurnbucklePerch);
                    return 1;
                }
            }
            const Wrestler *o = ctx->rec_a;
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x4000) && (ctx->pressed & btn::A) && (o->location & location::InRing) && (o->action_flags & action_flags::Down)) {
                weapon_release(w, 0);
                wrestler_set_state_now(w, state::AerialAttackAtDownedOpponent);
                return 1;
            }
            if (ctx->stick_pushed && !(w->role_flags & role_flags::RingsideAlly)) {
                wrestler_set_state_now(w, (w->weapon_flags & weapon_flags::HoldingWeapon) ? state::Taunt : state::CornerTaunt);
                return 1;
            }
        }
    }
    if (!(w->location & location::OnApron) || !(ctx->pressed & btn::CDown))
        return 0;
    s32 move_id = climb_check(w, ctx->rec_a);
    if (!move_id)
        return 0;
    if (!(ctx->buttons & w->wall_dirs & mem_u16(0x8014DF6C + 2u * (u32)w->ring_zone)))
        return 0;
    w->pose_flags &= (u16)~pose_flags::CounterClockwise;
    if (side_input_check(w, w->wall_dirs) == 1) {
        w->pose_flags |= pose_flags::CounterClockwise;
        w->dir = (s16)((w->ring_zone - 1) & 3);
    } else {
        w->dir = (s16)w->ring_zone;
    }
    if (!corner_free(w))
        return 0;
    w->move_num = (s16)move_id;
    wrestler_set_state_now(w, state::TurnbucklePerch);
    return 1;
}

// N64 0x8013B884: the apron grapple / springboard move at `o` (0 for none) by w's has_move_a.
// - At an opponent in a hold or carry (action_flags 0xC0): 274 for 0x44 / 0x45; 273 / 274 for 0x48-0x4B
//   (by the move's record flag 0x800000); 273 for 0x7F / 0x80; 281 for one in the ring starting 0x82;
//   else 273.
// - Otherwise: 275 when allowed, else 274 at a downed one and 273 at a standing one.
// - 273 needs has_move_a 0x20000, 274 0x40000, 281 0x400000 (that slot is filled).
s32 apron_grapple_start(const Wrestler *w, const Wrestler *o) {
    s32 move_id = 273;
    if (o->action_flags & action_flags::InHold) {
        switch (o->state) {
        case state::PinAttacker: case state::PinDefender:
            move_id = 274;
            break;
        case state::GroundHoldAttacker: case state::GroundHoldDefender: case state::PinFromMoveAttacker: case state::PinFromMoveDefender: {
            u32 move_rec = (o->action_flags & action_flags::Holding) ? o->move : g_wrestlers[o->opponent].move;
            move_id = (mem_u32(move_rec + 0x20) & 0x800000) ? 273 : 274;
            break;
        }
        case state::CarryDefender:
            if (o->state_step < 3 && (o->location & location::InRing))
                move_id = 281;
            break;
        default:
            break;
        }
    } else {
        if (move_allowed(w, o, 275))
            return 275;
        move_id = (o->action_flags & action_flags::Down) ? 274 : 273;
    }
    u32 bit_needed = move_id == 273 ? 0x20000 : (move_id == 274 ? 0x40000 : 0x400000);
    return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & bit_needed) ? move_id : 0;
}

// N64 0x8013D630: A at the ropes (from in the ring), on the apron or at a raised place's edge. state_01_stand asks only
// while the d-pad pushes the wrestler against a wall (wall_dirs).
// - Unless over-the-top rules (0x400), at an opponent on the floor or a raised place (0x44):
//   - From the ropes' side (+0x26 0x02): the weapon drops and the step up onto the ropes (0x72: 12104
//     the taunt at the one outside, or with has_move_a 0x1000 12103 on to the springboard aerial, move 268).
//   - With has_move_a 0x8000 (move 271) from the apron's edge (0x04 with a way down) and the d-pad toward it: the
//     jump down onto it (0x75).
// - Unless over-the-top rules, at one on the floor from a raised place's edge (0x10E0 with a way down,
//   the d-pad toward it, the opponent more than 100 degrees off the wall's normal, i.e. beyond the
//   wall): the dive from there (0xC0).
// - Then the springboard / apron grapple apron_grapple_start allows at an opponent in the ring, from
//   the apron's way in with the d-pad toward it, when w may act (0x77, move_num).
// - Last, with has_move_a 0x2000 (move 269), a straight d-pad at the ropes at a downed opponent in the ring: the
//   slingshot (0x73, dir the joint zone, weapon dropped).
s32 input_apron_moves(WrestlerCtx *ctx) {
    if (!(ctx->pressed & btn::A))
        return 0;
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u16 buttons = ctx->buttons;
    if (!(g_match_rules & match_rules::OverTheTop)) {
        if (o->location & (location::OnFloor | location::Place40)) {
            u32 zone = w->zone_info;
            u16 sides = mem_u16(zone + 0x26);
            if (sides & 2) {
                weapon_release(w, 0);
                wrestler_set_state_now(w, state::RopeTaunt);
                return 1;
            }
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x8000) && (sides & 4) && (mem_u16(zone + 0x28) & 4) && (sides & buttons & btn::DPad)) {
                wrestler_set_state_now(w, state::ApronDiveMove271);
                return 1;
            }
        }
        if (o->location & location::OnFloor) {
            u32 zone = w->zone_info;
            u16 sides = mem_u16(zone + 0x26);
            if ((sides & 0x10E0) && (mem_u16(zone + 0x28) & 4) && (sides & buttons & btn::DPad)) {
                Vec3 facing_vec, normal = {mem_f32(zone + 24), mem_f32(zone + 28), mem_f32(zone + 32)};
                vec_from_angle(w->facing_to_opponent, 1.0f, &facing_vec);
                if ((f64)vec_cos_angle(&normal, &facing_vec) < -0.173648177) {
                    wrestler_set_state_now(w, state::ApronDiveGenericMove75);
                    return 1;
                }
            }
        }
    }
    s32 move_id = apron_grapple_start(w, o);
    if (move_id) {
        u32 zone = w->zone_info;
        u16 sides = mem_u16(zone + 0x26);
        if ((sides & 4) && (mem_u16(zone + 0x28) & 8) && (sides & buttons & btn::DPad) && (o->location & location::InRing) && wrestler_may_act(w)) {
            w->move_num = (s16)move_id;
            wrestler_set_state_now(w, state::ApronToRingMove);
            return 1;
        }
    }
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x2000))
        return 0;
    u16 sides = mem_u16(w->zone_info + 0x26);
    if (!(sides & 2) || !(sides & buttons & btn::DPad))
        return 0;
    if (dpad_diagonal_quadrant(buttons) != ring_corner::None)
        return 0;
    if (!(o->location & location::InRing) || !(o->action_flags & action_flags::Down))
        return 0;
    w->dir = (s16)w->joint_zone;
    weapon_release(w, 0);
    wrestler_set_state_now(w, state::RopesAerial);
    return 1;
}

// N64 0x8013DA8C: C-up pressed with the d-pad toward the wall the wrestler stands at (zone_info:
// +0x24 id, +0x26 the sides it faces and what it is, +0x28 4 a way down / out, 8 a way up / in).
// In order:
// - A ring-side wall (0x02) with a way out: dir by the d-pad, the tag (tag_try_partner) or out (0x6E).
// - An apron wall (0x04):
//   - One who may leave, on ring side 0 / 1 beyond 175 (2 / 3 beyond -175) with that corner's ring
//     steps in place and free (climb_place_free): the d-pad of 0x8014DF60 / 0x8014DF66 goes down the
//     steps (0x6E, scratch_flags 0x04 / 0x08).
//   - A way in: in a tag match tags, or a man illegal_check does not allow in the ring waits at his
//     apron corner if he is there (apron_partner_start), while an allowed one first re-targets
//     (partner_in_move); then whoever illegal_check allows climbs in (0x6F).
//   - A way out with the side's d-pad (0x8014D218): gets down (0x6E).
// - Then a way up:
//   - From the floor onto the apron (0x10, when illegal_check allows it).
//   - The announce table / ring steps (0x08): id below 45 up onto the announce table (location 0x40),
//     scratch_flags 0x01; 47 / 52 up the corner's ring steps to the apron, scratch_flags 0x04 / 0x08,
//     when in place and free.
//   - Out of a raised place (0x10E0 with a way down, 0x6E).
//   - Onto the raised places (0x2000: id 166 0x02, 156-159 0x10, 196-199 0x20; 0x6F).
// - On the cage wall: climbing on up (0x800 with a way up: state 196) or down (0x400 with a way down:
//   0x6F), at once on the press or, without C-up, by holding the d-pad into the top or bottom for 21
//   frames (climb_counter).
s32 input_c_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u16 buttons = ctx->buttons;
    u32 zone = w->zone_info;
    u16 sides = mem_u16(zone + 0x26);
    if (!(ctx->pressed & btn::CUp))
        goto cage_wall;
    if ((sides & 2) && (mem_u16(zone + 0x28) & 4) && (sides & buttons & btn::DPad)) {
        w->dir = (s16)dpad_to_side((u16)(sides & buttons & btn::DPad));
        if (tag_try_partner(ctx))
            return 1;
        wrestler_set_state_now(w, state::DropDown);
        return 1;
    }
    sides = mem_u16(w->zone_info + 0x26);
    if ((sides & 4) && (sides & buttons & btn::DPad)) {
        if (may_leave_ring(w) && (mem_u16(w->zone_info + 0x28) & 4) && w->ring_zone >= 0) {
            s32 side = w->ring_zone;
            u32 table_dpads = 0;
            if (side < 2) {
                if (climb_place_free(0) && (mem_u8(A_TABLES_INTACT) & 1) &&
                    ((side == 0 && 175.0 < (f64)w->pos.x) || (side == 1 && 175.0 < (f64)w->pos.z)))
                    table_dpads = 0x8014DF60;
            } else if (side < 4) {
                if (climb_place_free(1) && (mem_u8(A_TABLES_INTACT) & 2) &&
                    ((side == 2 && (f64)w->pos.x < -175.0) || (side == 3 && (f64)w->pos.z < -175.0)))
                    table_dpads = 0x8014DF66;
            }
            if (table_dpads) {
                for (s32 i = 0; i < 3; i++) {
                    if ((buttons & btn::DPad) == mem_u16(table_dpads + 2u * (u32)i)) {
                        wrestler_set_state_now(w, state::DropDown);
                        w->scratch_flags |= table_dpads == 0x8014DF60 ? 4 : 8;
                        return 1;
                    }
                }
            }
        }
        if (mem_u16(w->zone_info + 0x28) & 8) {
            if (g_match_type & match_type::Tag) {
                if (tag_try_partner(ctx))
                    return 1;
                if (illegal_check(w)) {
                    partner_in_move(w);
                } else if (apron_partner_start(w)) {
                    return 1;
                }
            }
            if (illegal_check(w)) {
                wrestler_set_state_now(w, state::ClimbOnto);
                return 1;
            }
        }
        if ((mem_u16(w->zone_info + 0x28) & 4) && may_leave_ring(w) &&
            (mem_u16(A_SIDE_DPAD + 2u * (u32)w->ring_zone) & buttons)) {
            w->dir = (s16)w->ring_zone;
            wrestler_set_state_now(w, state::DropDown);
            return 1;
        }
    }
    zone = w->zone_info;
    sides = mem_u16(zone + 0x26);
    if ((sides & 0x10) && (mem_u16(zone + 0x28) & 8) && (sides & buttons & btn::DPad)) {
        if (illegal_check(w)) {
            wrestler_set_state_now(w, state::ClimbOnto);
            return 1;
        }
        zone = w->zone_info;
        sides = mem_u16(zone + 0x26);
    }
    if ((sides & 8) && (sides & buttons & btn::DPad) && (mem_u16(zone + 0x28) & 8)) {
        s16 id = mem_s16(zone + 0x24);
        if (id < 45) {
            wrestler_set_state_now(w, state::ClimbOnto);
            w->scratch_flags |= 1;
            return 1;
        }
        if (id == 47 && (mem_u8(A_TABLES_INTACT) & 1) && climb_place_free(0)) {
            wrestler_set_state_now(w, state::ClimbOnto);
            w->scratch_flags |= 4;
            return 1;
        }
        if (mem_s16(w->zone_info + 0x24) == 52 && (mem_u8(A_TABLES_INTACT) & 2) && climb_place_free(1)) {
            wrestler_set_state_now(w, state::ClimbOnto);
            w->scratch_flags |= 8;
            return 1;
        }
    }
    zone = w->zone_info;
    sides = mem_u16(zone + 0x26);
    if ((sides & 0x10E0) && (sides & buttons & btn::DPad) && (mem_u16(zone + 0x28) & 4)) {
        wrestler_set_state_now(w, state::DropDown);
        return 1;
    }
    zone = w->zone_info;
    sides = mem_u16(zone + 0x26);
    if ((sides & 0x2000) && (sides & buttons & btn::DPad) && (mem_u16(zone + 0x28) & 8)) {
        s16 id = mem_s16(zone + 0x24);
        u16 bit = 0;
        if (id == 166)
            bit = 2;
        else if ((u16)(id - 156) < 4)
            bit = 0x10;
        else if ((u16)(id - 196) < 4)
            bit = 0x20;
        if (bit) {
            wrestler_set_state_now(w, state::ClimbOnto);
            w->scratch_flags |= bit;
            return 1;
        }
    }
cage_wall:
    if (!(w->location & location::CageWall))
        return 0;
    zone = w->zone_info;
    if ((mem_u16(zone + 0x26) & buttons & btn::DUp) && (mem_u16(zone + 0x28) & 8)) {
        w->climb_counter = (u16)(w->climb_counter + 1);
        if ((ctx->pressed & btn::CUp) || (s16)w->climb_counter >= 21) {
            wrestler_set_state_now(w, state::CageTopClimbOver);
            return 1;
        }
        zone = w->zone_info;
    }
    if ((mem_u16(zone + 0x26) & buttons & btn::DDown) && (mem_u16(zone + 0x28) & 4)) {
        w->climb_counter = (u16)(w->climb_counter + 1);
        if ((ctx->pressed & btn::CUp) || (s16)w->climb_counter >= 21) {
            wrestler_set_state_now(w, state::ClimbOnto);
            return 1;
        }
    }
    return 0;
}

// N64 0x80142E80: C-left at a wall with +0x28 0x20: the ring steps or two backstage boxes are lifted (0x8C),
// else a weapon comes from the crowd or a backstage wall (0x8A).
s32 input_weapon_grab(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u32 zone = w->zone_info;
    if (!(mem_u16(zone + 0x28) & 0x20))
        return 0;
    u16 id = mem_u16(zone + 0x24);
    bool grab = w->state == state::Standing && (ctx->pressed & btn::CLeft) && (w->wall_dirs & ctx->buttons);
    if ((u32)(id - 46) < 8 || (u32)(id - 188) < 8) {
        if (!grab)
            return 0;
        // Something big to lift (0x8C), object 4 or 5 by the wall's id: the ring steps at two opposite corners
        // (46-53), or two boxes in backstage area 24 (188-195).
        weapon_release(w, 0);
        wrestler_set_state_now(w, state::LiftObject);
        bool far = (u32)(id - 46) < 8 ? mem_s16(w->zone_info + 0x24) >= 51 : mem_s16(w->zone_info + 0x24) >= 192;
        if ((u32)(id - 46) < 8)
            w->scratch_flags |= far ? 4 : 2;
        else
            w->scratch_flags |= far ? 0x10 : 8;
        w->held_obj = far ? 5 : 4;
        return 1;
    }
    if (!grab && !(w->state == state::Running && (ctx->buttons & btn::CLeft)))
        return 0;
    // A crowd weapon (0x8A) from this wall.
    w->grab_zone_info = w->zone_info;
    wrestler_set_state_now(w, state::CrowdWeaponGrab);
    return 1;
}

// N64 0x80143060: C-left at a wall with +0x28 0x40 (a ring side from the floor, or the
// edge of a raised place), the d-pad toward it.
// - Empty-handed: the pickup 0x91.
// - Holding something: 0x8E, putting it into the ring, or a carried ladder away from a 0x10 wall, stood up (0x8D).
s32 input_weapon_grab_zone(WrestlerCtx *ctx) {
    if (!(ctx->pressed & btn::CLeft))
        return 0;
    u32 zone = ctx->self->zone_info;
    if (!(mem_u16(zone + 0x28) & 0x40))
        return 0;
    if (!(mem_u16(zone + 0x26) & ctx->buttons & btn::DPad))
        return 0;
    Wrestler *w = ctx->self;
    s32 new_state = state::WeaponPickup;
    if (w->weapon_flags & weapon_flags::HoldingWeapon) {
        new_state = state::ObjectPairedMove;
        if (weapon_anim_family(w, (s32)(mem_u16(zone + 0x26) & ctx->buttons & btn::DPad)) == 3 && !(mem_u16(w->zone_info + 0x26) & 0x10))  // v1 still holds the wall sides & d-pad
            new_state = state::LadderSetUp;
    }
    wrestler_set_state_now(w, new_state);
    return 1;
}

// N64 0x800EEC9C: in the cage match, from the ring: C-right, or A / B at an opponent up the cage wall
// (location 0x400) more than 100 away or above 350 with the d-pad toward the wall, starts shaking
// the wall (0xC8).
s32 cage_shake_check(WrestlerCtx *ctx) {
    if (!(g_match_type & match_type::Cage))
        return 0;
    Wrestler *w = ctx->self;
    if (!(w->location & location::InRing))
        return 0;
    u16 pressed = ctx->pressed;
    if (!(pressed & btn::CRight)) {
        if (!(pressed & (btn::A | btn::B)))
            return 0;
        const Wrestler *o = ctx->rec_a;
        if (!(o->location & location::CageWall))
            return 0;
        if (!(100.0 < (f64)w->opp_distance) && !(350.0 < (f64)o->pos.y))
            return 0;
        if (!(mem_u16(w->zone_info + 0x26) & ctx->buttons & btn::DPad))
            return 0;
    }
    wrestler_set_state_now(w, state::CageShake);
    return 1;
}

// N64 0x8013E108: C-down held: the leapfrog over a downed wrestler ahead, otherwise the run.
s32 input_run(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::CDown))
        return 0;
    Wrestler *w = ctx->self;
    if (w->location & location::CageWall)
        return 0;
    s32 dir = dpad_dir8(ctx->buttons);
    if (dir == 0)
        w->turn_step = w->facing;
    else
        w->turn_step = mem_s32(A_DPAD_ANGLES + 4 * dir);
    for (s32 i = 0; i < 4; i++) {
        Wrestler *self = ctx->self;
        if (i == self->slot || i == self->leap_over_slot)
            continue;
        Wrestler *o = &g_wrestlers[i];
        if (!(self->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
            continue;
        if (!(o->action_flags & action_flags::Down))
            continue;
        if (wrestler_probe_contact(self, &self->step_vec, -1) == o->slot &&
            abs_i(angle_diff(angle_to(&self->point_120, &o->point_120), self->turn_step)) < 910) {
            self->leap_over_slot = o->slot;
            wrestler_set_state_now(self, state::LeapOverDownedOpponent);
            weapon_release(self, 0);
            return 1;
        }
    }
    wrestler_set_state_now(ctx->self, state::Running);
    return 1;
}

// N64 0x8013E9C4: R held: the block (and its special cases).
// R held from standing (not up on the cage); state numbers are hex:
// - On the apron: 0x09.
// - With a weapon: 0x8B.
// - At a downed opponent (action_flags 0x08 without 0x01) in the same place within 100: the pick-up pair
//   0x38 / 0x39.
// - In the ring at a corner-slumped opponent (frame_flags 0x01, not 0x02) within 120: the pair
//   0x3A / 0x3B.
// - In the ring at one with frame_flags 0x08 (held upside down) within 120: the yank-down pair
//   0x40 / 0x41.
// - Else the block 0x4C.
s32 input_r(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::R))
        return 0;
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u16 loc = w->location;
    if (loc & location::CageWall)
        return 0;
    if (loc & location::OnApron) {
        wrestler_set_state_now(w, state::ApronDodge);
        return 1;
    }
    if (w->weapon_flags & weapon_flags::HoldingWeapon) {
        wrestler_set_state_now(w, state::WeaponDrop);
        return 1;
    }
    if ((o->action_flags & action_flags::Down) && !(o->action_flags & action_flags::Busy) && (loc & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces))) {
        s32 angle;
        if (body_in_reach(w, o, 100.0f, &angle, 0)) {
            wrestler_pair_set_state_move(w, state::PickUpDownedOpponentAttacker, o, state::PickUpDownedOpponentDefender);
            return 1;
        }
    }
    if (!(w->location & o->location & location::InRing)) {
        wrestler_set_state_now(w, state::Blocking);
        return 1;
    }
    if ((o->frame_flags & frame_flags::CornerSlumped) && !(o->frame_flags & frame_flags::CornerSlumpRising) && (f64)w->opp_distance < 120.0) {
        wrestler_pair_set_state_move(w, state::CornerPullDownAttacker, o, state::CornerPullDownDefender);
        return 1;
    }
    if ((o->frame_flags & frame_flags::HeldUpsideDown) && (f64)w->opp_distance < 120.0) {
        wrestler_pair_set_state_move(w, state::YankDownAttacker, o, state::YankDownDefender);
        return 1;
    }
    wrestler_set_state_now(w, state::Blocking);
    return 1;
}

// N64 0x8013F2B4: C-left from a referee slot (role_flags 0x04) at an opponent in the same place with
// action_flags 0xC0 (not 0x600). Nothing without C-left.
// - Needs it or its opponent within 200, in the ring unless rule 0x4000, both fighters (role_flags 0x10).
// - The attacker is the opponent if in 0x44 / 0x48 / 0x4A, else its opponent.
// - A ground hold (opponent in 0x48 / 0x49) gets the hold call 0xA7 (rule 0x10 with the move's flag
//   0x80, or state_flags 0x200 on the attacker).
// - Anything else the count 0xA6 (rule 0x20, or state_flags 0x100 on the attacker).
s32 input_c_left(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::CLeft))
        return 0;
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (!(w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) || !(w->role_flags & role_flags::GuestReferee))
        return 0;
    if (!(o->action_flags & action_flags::InHold) || (o->action_flags & (action_flags::RearHold | action_flags::NoPartnerSave)))
        return 0;
    Wrestler *other = &g_wrestlers[o->opponent];
    if (!body_in_reach(w, o, 200.0f, nullptr, 0) && !body_in_reach(w, other, 200.0f, nullptr, 0))
        return 0;
    if (!(g_match_rules & match_rules::FallsCountAnywhere) && !(w->location & location::InRing))
        return 0;
    if (!(o->role_flags & other->role_flags & role_flags::Legal))
        return 0;
    const Wrestler *attacker = (o->state == state::GroundHoldAttacker || o->state == state::PinAttacker || o->state == state::PinFromMoveAttacker) ? o : other;
    s32 new_state = 0;
    if (o->state == state::GroundHoldAttacker || o->state == state::GroundHoldDefender) {
        if ((g_match_rules & match_rules::Submission) && (mem_u32(attacker->move + 0x20) & 0x80))
            new_state = state::RefereeAtHold;
        if (attacker->state_flags & state_flags::RefRopeBreak)
            new_state = state::RefereeAtHold;
    } else {
        if (g_match_rules & match_rules::Pin)
            new_state = state::RefereeCount;
        if (attacker->state_flags & state_flags::PinRefRopeBreak)
            new_state = state::RefereeCount;
    }
    if (!new_state)
        return 0;
    weapon_release(w, 0);
    wrestler_set_state(w, new_state);
    return 1;
}

// N64 0x8013E870: the ground grapple on a downed opponent (0x46 / 0x47): A, or C-left with a
// direction (the flip or drag).
s32 input_stir(Wrestler *w, Wrestler *opp, u16 held) {
    if (!(held & btn::A)) {
        if (!(held & btn::CLeft) || !(held & btn::DPad) || !(w->location & (location::InRing | location::OnFloor | location::Place80)))
            return 0;
    }
    if ((opp->action_flags & (action_flags::Busy | action_flags::Down)) != action_flags::Down)
        return 0;
    if (!(w->location & opp->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
        return 0;
    if (!body_in_reach(w, opp, 100.0f, nullptr, 0))
        return 0;
    u16 grab_buttons = held;
    if (w->role_flags & role_flags::RingsideAlly) {
        if (!(held & btn::CLeft))
            return 0;
        grab_buttons = held & ~btn::A;
    }
    w->pose_flags &= (u16)~pose_flags::FromCrouch;
    weapon_release(w, 0);
    wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, opp, state::GroundGrappleDefender);
    w->ground_side = (grab_buttons & btn::A) ? 0 : ground_side::Reposition;
    if ((grab_buttons & (btn::A | btn::B)) == (btn::A | btn::B) && (w->meter_flags & meter_flags::FinisherMode))
        w->ground_side |= ground_side::FinisherGrab;
    return 1;
}

// N64 0x8013E798: A held (the grapple attempt 0x50, after the ground grapple check, input_stir).
s32 input_a(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags &= (u16)~pose_flags::FromTaunt;
    w = ctx->self;
    if (w->location & location::CageWall) {
        if (ctx->buttons & btn::A) {
            wrestler_set_state_now(w, state::CageTopDive);
            return 1;
        }
    } else if ((ctx->buttons & btn::A) && (w->weapon_flags & weapon_flags::HoldingWeapon)) {
        wrestler_set_state_now(w, state::WeaponDrop);
        return 1;
    }
    if (input_stir(ctx->self, ctx->rec_a, ctx->buttons))
        return 1;
    if (!(ctx->buttons & btn::A))
        return 0;
    w = ctx->self;
    if (w->state == state::Taunt)
        w->pose_flags |= pose_flags::FromTaunt;
    wrestler_set_state_now(ctx->self, state::GrappleAttempt);
    return 1;
}

// N64 0x8013EB58: L held from standing; state numbers are hex.
// - With a weapon: 0x8B.
// - A wrestler with one of the three runner traits at a whipped runner (action_flags 0x20 Running
//   and run_flags 0x20 Whipped; a run the opponent started itself does not count), both in the ring,
//   the runner's facing within 113 of the line between them (toward or away): the duck 0x1D.
// - At a dazed opponent (0x32) in the same place within 85: the pair 0x97 / 0x98.
// - Not a ringside ally or run-in (role_flags 0x03), at a downed opponent (action_flags 0x08 without 0x01)
//   in the same place in reach (100): the cover 0x42 / 0x43.
// - In the ring at a corner-slumped opponent (frame_flags 0x01, not 0x02) within 120: the pair
//   0x3C / 0x3D, or one with frame_flags 0x08 the pair 0x40 / 0x41.
// - Else the L evade 0x6B (not for a ringside ally, role_flags 0x01), or on the apron 0x09.
s32 input_l(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::L))
        return 0;
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (w->weapon_flags & weapon_flags::HoldingWeapon) {
        wrestler_set_state_now(w, state::WeaponDrop);
        return 1;
    }
    if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & (trait::LeapRunner | trait::DropUnderRunner | trait::LeapOrDropRunner)) && (w->location & o->location & location::InRing) && (o->action_flags & action_flags::Running) &&
        (o->run_flags & run_flags::Whipped)) {
        s32 facing_diff = abs_i(angle_diff(o->facing, w->facing_to_opponent));
        if ((u32)(facing_diff - 113) >= 0x71F) {
            wrestler_set_state_now(w, state::DuckingRunner);
            return 1;
        }
    }
    if (o->state == state::Dazed && (w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) && (f64)w->opp_distance < 85.0) {
        wrestler_pair_set_state_move(w, state::SpinDazedOpponentAttacker, o, state::SpinDazedOpponentDefender);
        return 1;
    }
    if (!(w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) && (w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) && (o->action_flags & action_flags::Down) && !(o->action_flags & action_flags::Busy)) {
        if (body_in_reach(w, o, 100.0f, nullptr, 0)) {
            w->pose_flags &= (u16)~pose_flags::FromCrouch;
            wrestler_pair_set_state_move(w, state::CoverFromStanding, o, state::PinStartDefender);
            return 1;
        }
    }
    if (w->location & o->location & location::InRing) {
        if ((o->frame_flags & frame_flags::CornerSlumped) && !(o->frame_flags & frame_flags::CornerSlumpRising) && (f64)w->opp_distance < 120.0) {
            wrestler_pair_set_state_move(w, state::CornerTurnRoundAttacker, o, state::CornerTurnRoundDefender);
            return 1;
        }
        if ((o->frame_flags & frame_flags::HeldUpsideDown) && (f64)w->opp_distance < 120.0) {
            wrestler_pair_set_state_move(w, state::YankDownAttacker, o, state::YankDownDefender);
            return 1;
        }
    }
    if (w->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) {
        if (!(w->role_flags & role_flags::RingsideAlly)) {
            wrestler_set_state_now(w, state::GrappleEvade);
            return 1;
        }
    }
    if (w->location & location::OnApron) {
        wrestler_set_state_now(w, state::ApronDodge);
        return 1;
    }
    return 0;
}

void objects_near(const Vec3 *p, s32 idx[8], f32 dist[8]);

// N64 0x80142B28: C-left with something: not on the apron.
// - Holding it: a carried ladder is stood up (0x8D), anything else thrown (0x8F).
// - Empty-handed: the nearest loose object within 100 and from 15 below to 80 above (a set-up ladder
//   measured 124 lower), with nobody on it, is lifted (0x8C, held_obj).
s32 input_weapon_use(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->location & location::OnApron)
        return 0;
    if (w->weapon_flags & weapon_flags::HoldingWeapon) {
        wrestler_set_state(w, weapon_anim_family(w, 0) == 3 ? state::LadderSetUp : state::WeaponThrow);
        return 1;
    }
    s32 idx[8];
    f32 dist[8];
    objects_near(&w->pos, idx, dist);
    for (s32 k = 0; k < 8 && idx[k] != -1; k++) {
        if (!((f64)dist[k] < 100.0))
            continue;
        u32 obj = A_OBJECTS + 180u * (u32)idx[k];
        f32 y = mem_f32(obj + 0x48);
        if (mem_u16(obj + 0x20) & 0x100)
            y = (f32)((f64)y - 124.0);
        f64 dy = (f64)(f32)(y - w->pos.y);
        if (!(-15.0 < dy) || !(dy < 80.0))
            continue;
        if (mem_s32(obj + 0x14) != -1 || mem_s32(obj + 0x18) != -1)
            continue;
        w->held_obj = idx[k];
        wrestler_set_state(w, state::LiftObject);
        return 1;
    }
    return 0;
}

// N64 0x8013EE00: C-left held.
// - A guest referee (role_flags 0x04) calls the bout when every other fighter is beaten (misc_flags
//   0x800: end_flags 0x200 on them all, 0xA9).
// - Then the weapon use.
// - At an opponent in the same place the guest referee may end it on a beaten one (within 200) or use
//   C-left's moves.
// - Anyone at one lying down (within 100) starts 0x36 / 0x37, at one in 0x32 within 85 0x97 / 0x98,
//   in the ring at one slumped (frame_flags 0x01 without 0x02) within 120 0x3C / 0x3D.
// - A guest referee otherwise: a foul (misc_flags 0x1000 on the one that did it, opponent or its target,
//   0x2000 on the other) disqualifies (end_flags 0x400, the bell, 0xA9); a press with the count on and
//   its fighter outside starts the count (0xA8).
// - Otherwise a guest referee in the ring, on the floor or at a raised place taunts (0x1B with
//   call_flags 0x01), not again while that taunt runs. Anyone else gets 0.
s32 input_c_left_held(WrestlerCtx *ctx) {
    if (!(ctx->buttons & btn::CLeft))
        return 0;
    Wrestler *w = ctx->self;
    if (w->role_flags & role_flags::GuestReferee) {
        bool all = true;
        for (s32 i = 0; i < 4 && all; i++) {
            const Wrestler *other = &g_wrestlers[i];
            if (other->roster_id != -1 && i != w->slot && (other->role_flags & role_flags::Legal) && !(other->misc_flags & misc_flags::Beaten))
                all = false;
        }
        if (all) {
            for (s32 i = 0; i < 4; i++) {
                Wrestler *other = &g_wrestlers[i];
                if (other->roster_id != -1 && i != w->slot && (other->role_flags & role_flags::Legal))
                    other->end_flags |= end_flags::RefereeCall;
            }
            weapon_release(w, 0);
            wrestler_set_state(w, state::GuestRefereeCall);
            return 1;
        }
    }
    if (input_weapon_use(ctx))
        return 1;
    Wrestler *o = ctx->rec_a;
    if (w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) {
        if (w->role_flags & role_flags::GuestReferee) {
            if ((o->misc_flags & misc_flags::Beaten) && (o->role_flags & role_flags::Legal) && body_in_reach(w, o, 200.0f, nullptr, 0)) {
                o->end_flags |= end_flags::RefereeCall;
                weapon_release(w, 0);
                wrestler_set_state(w, state::GuestRefereeCall);
                return 1;
            }
            if (input_c_left(ctx))
                return 1;
        }
        if ((o->action_flags & (action_flags::Busy | action_flags::Down)) == action_flags::Down && body_in_reach(w, o, 100.0f, nullptr, 0)) {
            weapon_release(w, 0);
            wrestler_pair_set_state_move(w, state::FlipDownedOpponentAttacker, o, state::FlipDownedOpponentDefender);
            return 1;
        }
        if (o->state == state::Dazed && (f64)w->opp_distance < 85.0) {
            weapon_release(w, 0);
            wrestler_pair_set_state_move(w, state::SpinDazedOpponentAttacker, o, state::SpinDazedOpponentDefender);
            return 1;
        }
    }
    if ((w->location & o->location & location::InRing) && (o->frame_flags & frame_flags::CornerSlumped) && !(o->frame_flags & frame_flags::CornerSlumpRising) && (f64)w->opp_distance < 120.0) {
        weapon_release(w, 0);
        wrestler_pair_set_state_move(w, state::CornerTurnRoundAttacker, o, state::CornerTurnRoundDefender);
        return 1;
    }
    if (!(w->role_flags & role_flags::GuestReferee))
        return 0;
    Wrestler *other = &g_wrestlers[o->opponent];
    if ((o->misc_flags | other->misc_flags) & (misc_flags::Fouled | misc_flags::FoulVictim)) {
        Wrestler *fouler;
        if (o->misc_flags & (misc_flags::Fouled | misc_flags::FoulVictim))
            fouler = (o->misc_flags & misc_flags::Fouled) ? o : other;
        else
            fouler = (other->misc_flags & misc_flags::Fouled) ? other : o;
        fouler->end_flags |= end_flags::Disqualified;
        weapon_release(w, 0);
        wrestler_set_state(w, state::GuestRefereeCall);
        host_sfx(1);
        return 1;
    }
    if ((ctx->pressed & btn::CLeft) && (mem_u8(A_COUNTOUT) & countout_flags::Enabled) && (w->location & location::InRing) && (o->location & (location::OnFloor | location::RaisedPlaces)) && (o->role_flags & role_flags::Legal)) {
        weapon_release(w, 0);
        wrestler_set_state(w, state::GuestRefereeCountOut);
        return 1;
    }
    if (w->call_flags & call_flags::RefereeTaunt)
        return 0;
    if (!(w->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
        return 0;
    weapon_release(w, 0);
    wrestler_set_state(w, state::Taunt);
    w->call_flags = call_flags::RefereeTaunt;
    return 1;
}

// N64 0x8013F60C: C-up pressed at a ladder.
// - Needs to be in the ring or on the floor (location 0x05), with the object last touched (contact,
//   100 + the object; the record is read as such whatever contact holds) a standing ladder (type2 25,
//   not flags 0x4000).
// - The side it stands on (its normal points at the wrestler, within 40 degrees), when free (climber0 /
//   climber1), starts the climb (0xAA): whatever it holds it drops.
s32 input_ladder_climb(WrestlerCtx *ctx) {
    if (!(ctx->pressed & btn::CUp))
        return 0;
    Wrestler *w = ctx->self;
    if (!(w->location & (location::InRing | location::OnFloor)))
        return 0;
    u32 ladder = A_OBJECTS + 180u * (u32)(w->contact - 100);
    if (mem_s32(ladder + 4) != 25)
        return 0;
    if (mem_u16(ladder + 0x20) & 0x4000)
        return 0;
    s32 obj_id = w->contact - 100;
    object_contact_faces(obj_id, A_QUAD_SCRATCH);
    Vec3 pos = {mem_f32(ladder + 0x44), mem_f32(ladder + 0x48), mem_f32(ladder + 0x4C)}, to_ladder;
    vec_sub(&w->point_120, &pos, &to_ladder);
    to_ladder.y = 0.0f;
    for (u32 side = 0; side < 2; side++) {
        u32 face = A_QUAD_SCRATCH + 48u * side + 24;
        Vec3 normal = {mem_f32(face), mem_f32(face + 4), mem_f32(face + 8)};
        f32 cos_angle = vec_cos_angle(&normal, &to_ladder);
        if (!(cos_angle < cosf_n64(0x1.38C354p+1f)))
            continue;
        if (mem_s32(ladder + 0x14 + 4 * side) != -1) {
            if (side == 1)
                return 0;
            continue;
        }
        weapon_release(w, 0);
        w->held_obj = obj_id;
        w->ladder_side = (s32)side;
        wrestler_set_state_now(w, state::LadderGetOn);
        return 1;
    }
    return 0;
}

// N64 0x8013F538: the control stick pushed (1 when it acted), not up on the cage wall.
// - With move 94 allowed (move_allowed): the weapon is dropped and 0x50 starts at step 3 with grapple_flags
//   0x400000 (the finisher grab at a whipped runner).
// - Otherwise the taunt state 0x1B.
s32 input_stick(WrestlerCtx *ctx) {
    if (ctx->stick_pushed == 0)
        return 0;
    Wrestler *w = ctx->self;
    if (w->location & location::CageWall)
        return 0;
    if (move_allowed(w, ctx->rec_a, 94)) {
        weapon_release(w, 0);
        wrestler_set_state_now(w, state::GrappleAttempt);
        w->state_step = 3;
        w->grapple_flags = grapple_flags::FinisherCalled;
        return 1;
    }
    wrestler_set_state_now(w, state::Taunt);
    return 1;
}

// N64 0x8013D9FC: 1 when the wrestler may act (wrestler_may_act), or else when wall_dirs (the directions
// of the walls it was kept off) has no bit leading off its own team's two sides: slots 2 / 3 (ring zones 0 and 1)
// 0x200 in zone 0, 0x400 in zone 1; slots 0 / 1 (zones 2 and 3) 0x100 in zone 2, 0x800 in zone 3. Other zones
// count as clear.
s32 may_act_b(const Wrestler *w) {
    if (wrestler_may_act(w))
        return 1;
    u16 mask = 0;
    if (w->slot & 2) {
        if (w->ring_zone == ring_side::Far)
            mask = 0x200;
        else if (w->ring_zone == ring_side::Right)
            mask = 0x400;
    } else {
        if (w->ring_zone == ring_side::Near)
            mask = 0x100;
        else if (w->ring_zone == ring_side::Left)
            mask = 0x800;
    }
    return (w->wall_dirs & mask) ? 0 : 1;
}

// ---- the state ----

// N64 0x800E5EB8
void state_01_stand(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::HeadLook;
    if (g_match_flags[1] & match_flags1::MatchOver) {
        // The match is over: the fall's winner climbs in from the apron, else taunts; the others face the
        // opponent, or go to 0xC7 when in none of the ring, apron, floor and raised places.
        w = ctx->self;
        if (w->end_flags & end_flags::WonFall) {
            if (w->location & location::OnApron) {
                w->zone_info = mem_u32(0x8014D3B0 + 4 * w->ring_zone);
                wrestler_set_state_now(ctx->self, state::ClimbOnto);
            } else {
                wrestler_set_state_now(w, state::Taunt);
            }
            return;
        }
        u16 loc = w->location;
        if (!(loc & (location::InRing | location::OnApron | location::OnFloor | location::RaisedPlaces))) {
            wrestler_set_state_now(w, state::CageFallOff);
            return;
        }
        if (loc & (location::InRing | location::OnFloor | location::RaisedPlaces))
            wrestler_turn_toward(w, w->facing_to_opponent, 341, pose_flags::FaceOpponent);
        walk_step(ctx, 0, 2);
        return;
    }
    w = ctx->self;
    if (w->end_flags & end_flags::Out)
        w->end_flags |= end_flags::OutSettled;
    if (opponent_switch_nearest(ctx->self, ctx->pressed))
        return;
    w = ctx->self;
    if (w->end_flags & end_flags::Out) {
        if (w->location & location::InRing) {
            weapon_release(w, 0);
            wrestler_set_state_now(ctx->self, state::LeaveAfterFall);
            return;
        }
        if (w->location & location::OnApron)
            goto off_apron;
    }
    w = ctx->self;
    if (w->entrant_flags & entrant_flags::EliminationEntry) {
        w->entrant_flags &= ~entrant_flags::EliminationEntry;
        s32 i;
        for (i = 0; i < 4; i++) {
            if (i == ctx->self->slot)
                continue;
            const Wrestler *o = &g_wrestlers[i];
            if (!(o->location & location::OnFloor) || !(o->end_flags & end_flags::Out) || (o->entrant_flags & entrant_flags::NextEntrantPending) || o->state == state::RunIn)
                break;
        }
        if (!(i < 4)) {
            ctx->self->end_flags |= end_flags::LastStanding;
            host_sfx(1);
            return;
        }
    }
    if (stand_flags_update(ctx->self)) {
        wrestler_set_state_now(ctx->self, state::IllegalManReturn);
        return;
    }
    w = ctx->self;
    if ((w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) && !illegal_check(w)) {
        w = ctx->self;
        if (w->location & location::InRing) {
            wrestler_set_state_now(w, state::IllegalManLeave);
            return;
        }
        if (w->location & location::OnApron)
            goto off_apron;
    }
    if (ctx->self->entrant_flags & entrant_flags::NextEntrantPending) {
        ctx->buttons = 0;
        ctx->pressed = 0;
        ctx->stick_pushed = 0;
    }
    if ((g_match_rules & match_rules::OverTheTop) && (ctx->self->location & location::OnFloor) && !(ctx->self->end_flags & end_flags::Out)) {
        w = ctx->self;
        w->action_flags |= action_flags::Busy;
        w->end_flags |= end_flags::OverTheTop;
        ctx->buttons = 0;
        ctx->pressed = 0;
        ctx->stick_pushed = 0;
    }
    w = ctx->self;
    w->down_count = 0;
    w->hop_overs = 0;
    w->leap_over_slot = -1;
    w->rebounds_left = -1;
    if (w->location & (location::InRing | location::OnFloor | location::OnTop | location::RaisedPlaces))
        wrestler_turn_toward(w, w->facing_to_opponent, 341, pose_flags::FaceOpponent);
    health_regen(ctx->self, 1);
    spirit_update(ctx->self, 1);
    tag_reach_flags_update(ctx->self);
    ctx->self->wall_dirs = walk_step(ctx, ctx->buttons, 2);
    if (input_apron_dpad(ctx))
        return;
    if (ctx->self->wall_dirs) {
        if (input_climb_turnbuckle(ctx) || input_apron_moves(ctx) || input_c_up(ctx) || input_weapon_grab(ctx) ||
            input_weapon_grab_zone(ctx) || cage_shake_check(ctx))
            return;
    }
    if (input_run(ctx) || input_r(ctx) || input_a(ctx) || input_b(ctx) || input_l(ctx) ||
        input_c_left_held(ctx) || input_tag(ctx) || input_ladder_climb(ctx))
        return;
    input_stick(ctx);
    return;

off_apron:
    w = ctx->self;
    w->zone_info = mem_u32(0x8014D3B0 + 4 * w->ring_zone);
    wrestler_set_state_now(ctx->self, state::DropDown);
}



// ---- the taunt state 0x1B (also the post-match pose) ----

enum : u32 {
    A_TAUNT_ANGLE = 0x801590C0,   // s32[4]: the stick angle each slot started its taunt with
};

// N64 0x80132FCC: the d-pad as a side: up 1, down 2, left / right 3, none 0.
s32 dpad_side(u16 buttons) {
    if (buttons & btn::DUp)
        return 1;
    if (buttons & btn::DDown)
        return 2;
    return (buttons & (btn::DLeft | btn::DRight)) ? 3 : 0;
}

// N64 0x800EDA98: a taunt over an opponent that is down (0x31) or dazed (0x32; on the apron, hanging on
// the ropes) adds the length of the wrestler's current animation (anim_player.frame_count) to the opponent's
// escape time.
// - The corner and perch taunts and move 231 call it with the taunt's animation set, so it is the taunt's length.
// - 0x1B step 0 (230 / 234, or with a weapon) calls it before setting the animation, so it is the length of the one
//   before the taunt. (WM2000, VPW2 and Revenge set the animation first.)
// - During 230 started at step 0 (scratch_flags 0x10) an opponent lying down (0x31 step 3) does not count down at all, so
//   what is added there is extra; a dazed one (0x32) counts on.
void taunt_hold_opponent(WrestlerCtx *ctx) {
    Wrestler *o = ctx->rec_a;
    if ((u32)(o->state - state::LyingDown) < 2)
        o->escape = (s16)(o->escape + ctx->self->anim_player.frame_count);
}

// N64 0x800ED924: a wrestler on the apron line (pose_flags 0x800) snaps to it (apron_line_pos); 1 when it did.
s32 apron_line_snap(Wrestler *w) {
    if (!(w->pose_flags & pose_flags::ApronLine))
        return 0;
    apron_line_pos(w, &w->pos);
    return 1;
}

// N64 0x800EC238: after a taunt, an opponent in the same place that is down (action_flags 0x08), not in
// a move (0x01) and not sitting (0x10) is sent with chance 300 into 0x31 step 4, the dazed get-up
// (lying_anim_settle, then 12162 / 12163 by side and move_event, into 0x32).
void taunt_stir_check(Wrestler *w, Wrestler *o) {
    if (!(w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
        return;
    u16 o_flags = o->action_flags;
    if (!(o_flags & action_flags::Busy) && (o_flags & action_flags::Down) && !(o_flags & action_flags::Sitting) && chance_check(300)) {
        wrestler_set_state_now(o, state::LyingDown);
        o->state_step = 4;
    }
}

// N64 0x800E67F0: taunts, also on the apron, and the post-match pose (renamed from state_1B_apron_wait,
// the tag partners seen in it).
// - Step 0: with call_flags 0x01, 12958 + dpad_side (none 12958, up 12959 slamming two people's
//   heads together, down 12960, left / right 12961). Else the stick angle is kept per slot
//   (0x801590C0) and turned into a side, then:
//   - after the match (match flag 0x40): weapon_release and step 4 (flag 0x20);
//   - with a weapon (weapon_flags 0x01): the generic move 105 and 12510 + weapon_anim_family, step 1
//     with scratch_flags 0x24;
//   - anywhere but the apron with the stick down (side 2): step 7 (a crouch);
//   - else the taunt move: 234 on the apron (location 0x02), 230 (counter 0x10) with
//     spirit_update 5 (counter 0x03, taunt_hold_opponent, the opponent's down_count 0) or
//     meter_flags 0x04, else 229 / 228 / 227 by the stick (right / left / up); a tag partner
//     (rec_b) in this state on the same move within 10 frames makes it a double taunt from the
//     partner.
//   The move's animation (move_anim_id) in posing mode 3; counter 0x04 unless the move has +0x20
//   0x1000000; aux_timer takes move_record_id.
// - Step 1: on the apron pose_flags 0x800; else pushing the stick 1537 or more off the start angle in
//   the first 7 frames (not while 0x29, nor with call_flags 0x01 or an opponent with role_flags
//   0x01) switches to the opponent's own taunt: its 230 when it is in finisher mode, else its 227-229 / 231 at
//   random. Then the inputs (C-down, R, A, B,
//   L, C-left, and under call_flags 0x01 the control stick), the slide and bounds
//   (scale 1 on the apron), move_record_id restored at 90% of the animation. At its end: without
//   counter 0x04 the animation + 1 (posing mode 1) and counter 0x0C; else misc_flags 0x80, hit_move_copy /
//   spirit_exchange on itself (not across the ropes from the opponent, nor under call_flags 0x01),
//   taunt_stir_check (not 0x10), and 0x01 with 11745 (on the apron holding the ropes, posing mode 2)
//   from the apron line, else 0x01 at once.
// - Steps 2 / 3: move 231 (posing mode 1) the same way, ending in 0x30.
// - Steps 4-6: the post-match pose (move 235); count_timer 30 sets frame_bits 0x04 for the
//   winner; at its end a 195 - length (or 15) countdown with anim_pick 7, reaching 0 with
//   frame_bits 0x100 starts the replay (frame_bits 0x01, flag 0x20 off), floored at -30.
// - Steps 7 / 8: 12168 (getting into a crouch, action_flags 0x01), then back to step 2 (move 231).
void state_1B_taunt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0: {
        s32 anim;
        w->misc_flags &= (u16)~misc_flags::TauntDone;
        if (w->call_flags & call_flags::RefereeTaunt) {
            anim = dpad_side(ctx->buttons) + 12958;
        } else {
            mem_w32(A_TAUNT_ANGLE + 4u * (u32)ctx->slot, (u32)vec_xz_angle((f32)ctx->stick_x, (f32)ctx->stick_y));
            s32 side = angle_to_side(mem_s32(A_TAUNT_ANGLE + 4u * (u32)ctx->slot));
            if (g_match_flags[1] & match_flags1::MatchOver) {
                weapon_release(w, 0);
                w->state_step = 4;
                g_match_flags[1] |= match_flags1::PostMatchPose;
                return;
            }
            if (w->weapon_flags & weapon_flags::HoldingWeapon) {
                if (spirit_update(w, 5)) {
                    w->scratch_flags |= 3;
                    taunt_hold_opponent(ctx);
                }
                wrestler_set_generic_move(w, 105);
                // The carry is whatever v1 held: 0x800A6040, the move-table base wrestler_set_generic_move
                // left. It is read only when the weapon sets none of weapon_flags 0x02-0x20, and no weapon type does.
                wrestler_set_anim(w, weapon_anim_family(w, (s32)A_GENERIC_MOVES) + 12510, 3);
                w->move_record_id = 0;
                w->aux_timer = 0;
                w->state_step = 1;
                w->scratch_flags |= 0x24;
                return;
            }
            if (!(w->location & location::OnApron) && side == 2) {
                w->state_step = 7;
                return;
            }
            if (spirit_update(w, 5)) {
                w->scratch_flags |= 3;
                if (w->location & location::OnApron) {
                    wrestler_start_move(w, ctx->slot, 234);
                    anim = move_anim_id(w, 0);
                } else {
                    wrestler_start_move(w, ctx->slot, 230);
                    anim = move_anim_id(w, 0);
                    w->scratch_flags |= 0x10;
                }
                taunt_hold_opponent(ctx);
                o->down_count = 0;
            } else {
                s32 move_id;
                if (w->meter_flags & meter_flags::FinisherMode) {
                    if (w->location & location::OnApron) {
                        move_id = 234;
                    } else {
                        move_id = 230;
                        w->scratch_flags |= 0x10;
                    }
                } else if (w->location & location::OnApron) {
                    move_id = 234;
                } else if (side == 1) {
                    move_id = 229;
                } else if (side == 3) {
                    move_id = 228;
                } else {
                    move_id = 227;
                }
                wrestler_start_move(w, ctx->slot, move_id);
                anim = move_anim_id(w, 0);
                if (!(w->location & location::OnApron)) {
                    const Wrestler *partner = ctx->rec_b;
                    if (w->slot != partner->slot && !(partner->role_flags & role_flags::RingsideAlly) &&
                        partner->state == state::Taunt && partner->anim_frame < 10 && partner->move_num == move_id) {
                        wrestler_start_move(w, w->partner, move_id);
                        anim = move_anim_id(w, 0);
                    }
                }
            }
        }
        wrestler_set_anim(w, anim, 3);
        if (!(mem_u32(w->move + 0x20) & 0x1000000))
            w->scratch_flags |= 4;
        w->aux_timer = w->move_record_id;
        w->move_record_id = 0;
        w->state_step = w->state_step + 1;
        return;
    }
    case 1:
        if (w->location & location::OnApron) {
            w->pose_flags |= pose_flags::ApronLine;
        } else if (!(o->role_flags & role_flags::RingsideAlly) && !(w->call_flags & call_flags::RefereeTaunt) && !(w->scratch_flags & 0x29) && w->anim_frame < 7 &&
                   ctx->stick_pushed) {
            s32 stick_angle = vec_xz_angle((f32)ctx->stick_x, (f32)ctx->stick_y);
            if (abs_i(angle_diff(mem_s32(A_TAUNT_ANGLE + 4u * (u32)ctx->slot), stick_angle)) >= 1537) {
                s32 move_id = 230;
                if (!(o->meter_flags & meter_flags::FinisherMode)) {
                    s32 roll = rand_pool_next() & 3;
                    if (roll == 3)
                        roll = 4;
                    move_id = roll + 227;
                }
                wrestler_start_move(w, o->slot, move_id);
                wrestler_set_anim(w, move_anim_id(w, 0), 3);
                u16 counter = (u16)((w->scratch_flags | 1) & 0xFFFB);
                w->scratch_flags = counter;
                if (!(mem_u32(w->move + 0x20) & 0x1000000))
                    w->scratch_flags = counter | 4;
                w->aux_timer = w->move_record_id;
                w->move_record_id = 0;
            }
        }
        if (input_run(ctx) || input_r(ctx)) {
            apron_line_snap(w);
            return;
        }
        if (input_a(ctx))
            return;
        if (input_b(ctx) || input_l(ctx) || input_c_left_held(ctx)) {
            apron_line_snap(w);
            return;
        }
        if ((w->call_flags & call_flags::RefereeTaunt) && input_stick(ctx))
            return;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, (w->location & location::OnApron) ? 1.0f : 4.0f, 0, 0xFFFFE);
        if ((w->scratch_flags & 4) && (f64)w->anim_player.frame_count * 0.9 <= (f64)w->anim_frame)
            w->move_record_id = w->aux_timer;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (!(w->scratch_flags & 4)) {
            wrestler_set_anim(w, w->anim_id + 1, 1);
            w->scratch_flags |= 0xC;
            return;
        }
        w->misc_flags |= misc_flags::TauntDone;
        if (!((w->location & (location::OnFloor | location::RaisedPlaces)) && (o->location & (location::InRing | location::OnApron))) && !(w->call_flags & call_flags::RefereeTaunt)) {
            hit_move_copy(w, w);
            spirit_exchange(w, o, w);
        }
        if (!(w->call_flags & call_flags::RefereeTaunt) && !(w->scratch_flags & 0x10))
            taunt_stir_check(w, o);
        if (apron_line_snap(w)) {
            wrestler_set_state(w, state::Standing);
            wrestler_set_anim(w, 11745, 2);
        } else {
            wrestler_set_state_now(w, state::Standing);
        }
        return;
    case 2:
        wrestler_start_move(w, ctx->slot, 231);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        if (!(mem_u32(w->move + 0x20) & 0x1000000))
            w->scratch_flags |= 4;
        if (spirit_update(w, 5)) {
            w->scratch_flags |= 3;
            taunt_hold_opponent(ctx);
        }
        w->aux_timer = w->move_record_id;
        w->move_record_id = 0;
        w->state_step = w->state_step + 1;
        return;
    case 3:
        if (input_run(ctx))
            return;
        if ((ctx->pressed & btn::R) && input_r(ctx))
            return;
        if (input_a(ctx) || input_b(ctx) || input_l(ctx) || input_c_left_held(ctx))
            return;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if ((w->scratch_flags & 4) && (f64)w->anim_player.frame_count * 0.9 <= (f64)w->anim_frame)
            w->move_record_id = w->aux_timer;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (!(w->scratch_flags & 4)) {
            wrestler_set_anim(w, w->anim_id + 1, 1);
            w->scratch_flags |= 4;
            return;
        }
        w->misc_flags |= misc_flags::TauntDone;
        if (!((w->location & (location::OnFloor | location::RaisedPlaces)) && (o->location & (location::InRing | location::OnApron)))) {
            hit_move_copy(w, w);
            spirit_exchange(w, o, w);
        }
        taunt_stir_check(w, o);
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    case 4:
        wrestler_start_move(w, w->slot, 235);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        if (!(mem_u32(w->move + 0x20) & 0x1000000))
            w->scratch_flags |= 4;
        w->count_timer = 0;
        w->state_step = w->state_step + 1;
        return;
    case 5: {
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer == 30 && w->slot == mem_s32(A_FALL_WINNER))
            g_frame_bits |= frame_bits::RecordStopped;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (!(w->scratch_flags & 4)) {
            wrestler_set_anim(w, w->anim_id + 1, 1);
            w->scratch_flags |= 4;
            return;
        }
        s32 countdown = (w->anim_player.frame_count < 181) ? 195 - w->anim_player.frame_count : 15;
        w->count_timer = (u16)countdown;
        if (w->slot == mem_s32(A_FALL_WINNER))
            g_frame_bits |= frame_bits::RecordStopped;
        wrestler_set_anim(w, anim_pick(ctx, 7, 0), 3);
        w->state_step = w->state_step + 1;
        return;
    }
    case 6:
        w->count_timer = (u16)(w->count_timer - 1);
        if (w->count_timer == 0 && w->slot == mem_s32(A_FALL_WINNER) && (g_frame_bits & frame_bits::EndReplay)) {
            g_frame_bits |= frame_bits::ReplayRequest;
            g_match_flags[1] &= (u8)~match_flags1::PostMatchPose;
        }
        if ((s16)w->count_timer < -29)
            w->count_timer = (u16)-30;
        return;
    case 7:
        w->action_flags |= action_flags::Busy;
        wrestler_set_anim(w, 12168, 3);
        w->state_step = w->state_step + 1;
        return;
    case 8:
        w->action_flags |= action_flags::Busy;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x8011E748: state 0x6E, getting down: off the apron, out of the ring, or off a raised place
// (location 0x1000, "between", while it runs, except on the cage wall); in a cage match instead from
// the ring up onto the cage wall (location 0x400).
// - Step 0 on the apron: with scratch_flags 0x0C lets go of the ropes and runs down the corner
//   steps (11827, 11828 running to the left for an even ring_zone; location 0x04, step 4), else
//   the controlled drop off the apron from the rope hold (12128, step 3, dir the ring side).
// - Step 0 elsewhere: one who may leave the ring keeps the weapon (scratch_flags 0x01), others
//   drop it; the animation (in the cage match 12803 on the cage wall, else the stand set's 1), and
//   the slide into place (pair_scripted_place, then step 1).
// - Step 1 (action_flags 0x01) when the slide is done:
//   - on the cage wall: the bounds for its side (0x8014CFE4 / 0x8014D064), step 3;
//   - from a raised place: the drop off it (13017) with its bounds (0x80147E28 / 0x80147E30 or
//     0x8014BD0C), step 3;
//   - from the ring: the ropes' bounds (0x801470E8 / 0x801470F0) and, holding a weapon it keeps,
//     12474 + its family (step 3), else the way through the ropes by build and health (12115,
//     12129, 12112 or 12109; step 2).
// - Step 2 (bounds 8.0) when it ends: + 2 when it may go on (end_flags 0x01, C-up held by one who
//   may leave, or a ringside ally / run-in illegal_check does not allow in the ring), else + 1
//   (step 3).
// - Step 3: the slide along the side (4.0 unless location 0x200), bounds and the events, 10 spirit
//   off when the climb onto the cage wall ends.
// - Step 4: the events.
void state_6E_drop_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(w->location & location::CageWall))
        w->location |= location::BetweenPlaces;
    switch (w->state_step) {
    case 0:
        if (w->location & location::OnApron) {
            if (w->scratch_flags & 0xC) {
                w->location = location::OnFloor;
                wrestler_set_anim(w, 11827 + ((w->ring_zone & 1) == 0 ? 1 : 0), 2);
                w->state_step = 4;
            } else {
                wrestler_set_anim(w, 12128, 2);
                w->state_step = 3;
                w->dir = (s16)w->ring_zone;
            }
            return;
        }
        if (may_leave_ring(w))
            w->scratch_flags |= 1;
        else
            weapon_release(w, 0);
        {
            s32 anim;
            if (g_match_type & match_type::Cage) {
                w->location = location::CageWall;
                anim = 12803;
            } else {
                anim = anim_pick(ctx, 1, 0);
            }
            wrestler_set_anim(w, anim, 2);
        }
        pair_scripted_place(w, ctx->rec_a);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->action_flags |= action_flags::Busy;
        if (!pair_slide_step(w, nullptr))
            return;
        u16 loc = w->location;
        Vec3 normal = {mem_f32(w->zone_info + 24), mem_f32(w->zone_info + 28), mem_f32(w->zone_info + 32)};
        if (loc & location::CageWall) {
            w->wall_push_dirs = wall_push_mask(&normal);
            if (w->wall_push_dirs & 0x300)
                w->bounds_override = 0x8014CFE4;
            if (w->wall_push_dirs & 0xC00)
                w->bounds_override = 0x8014D064;
            w->state_step = 3;
            return;
        }
        if (loc & location::RaisedPlaces) {
            wrestler_set_anim(w, 13017, 2);
            w->wall_push_dirs = wall_push_mask(&normal);
            if (w->location & location::Place40) {
                if (w->wall_push_dirs & 0x300)
                    w->bounds_override = A_WALLSET_PLACE40_CLIMB_Z;
                if (w->wall_push_dirs & 0xC00)
                    w->bounds_override = A_WALLSET_PLACE40_CLIMB_X;
            } else if (w->location & location::Place80) {
                w->bounds_override = A_WALLSET_PLACE80_CLIMB;
            }
            w->state_step = 3;
            return;
        }
        w->wall_push_dirs = wall_push_mask(&normal);
        if (w->wall_push_dirs & 0x300)
            w->bounds_override = A_WALLSET_X198;
        if (w->wall_push_dirs & 0xC00)
            w->bounds_override = A_WALLSET_Z198;
        if ((w->weapon_flags & weapon_flags::HoldingWeapon) && (w->scratch_flags & 1)) {
            wrestler_set_anim(w, weapon_anim_family(w, 0) + 12474, 2);
            w->state_step = 3;
            return;
        }
        u32 build = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
        s32 anim;
        if (build & trait::EntryOverTop)
            anim = 12115;
        else if (build & trait::EntryWomen)
            anim = 12129;
        else if (wrestler_health_eff(w) >= 128 && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & (trait::EntryJump | trait::EntryOverTop | trait::EntryLeapFrog)))
            anim = 12112;
        else
            anim = 12109;
        wrestler_set_anim(w, anim, 2);
        w->state_step++;
        return;
    }
    case 2: {
        keep_in_bounds_self(w, 8.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        s32 add;
        if (w->end_flags & end_flags::Out)
            add = 2;
        else if (may_leave_ring(w) && (ctx->buttons & btn::CUp))
            add = 2;
        else if (illegal_check(w))
            add = 1;
        else
            add = (w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) ? 2 : 1;
        wrestler_set_anim(w, w->anim_id + add, 0);
        w->state_step++;
        return;
    }
    case 3:
        if (!(w->location & location::Place200))
            wrestler_move_step_b(w, w->wall_push_dirs, 4.0f);
        if (w->location & (location::InRing | location::OnApron | location::OnFloor | location::Place40 | location::Place80 | location::CageWall))
            keep_in_bounds_self(w, 4.0f, 0, 2);
        if (move_event(ctx, 0) && (w->location & location::CageWall))
            wrestler_add_spirit(w, -10);
        return;
    case 4:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}



// N64 0x8011EBC0: state 0x6F, climbing in or up.
// - Step 0 from the apron: into the ring (location 0x01) through the ropes by build (12124 for
//   trait EntryOverTop (0x10000), 12127 for 0x80000, else 12122 below 128 health or without 0x78000, else
//   12123 / 12125 / 12126 by 0x8000 / 0x20000 / 0x40000), the ropes' bounds, step 3.
// - Step 0 from the cage wall: climbs down and drops off it into the ring (12805, scratch_flags
//   0x40), the side's bounds, step 3.
// - Step 0 otherwise (the floor, up onto the apron or a raised place by scratch_flags): a ladder in
//   hand is dropped, and onto the apron (location 0x02) any weapon, unless illegal_check allows him in
//   the ring (never kept up the corner steps);
//   the stand set's 1 and the slide into place (pair_scripted_place), step 1.
// - Step 1 (action_flags 0x01) when there:
//   - onto the announce table (0x01) or another raised place (0x02, 0x10, 0x20): each
//     climbing onto it (13016), and their bounds (step 3; back to standing, location 0x04, when
//     that place is gone);
//   - up the corner steps (0x0C): step 4;
//   - onto the apron: the ropes' bounds and the climb (12470 + the weapon's family for one with
//     a weapon illegal_check allows in the ring, location 0x01, step 3;
//     else 12119 / 12132 by attrs 0x80000, step 2).
// - Step 2: the slide (4.0) and bounds; when it ends + 1, or with C-up held by one illegal_check
//   allows, in through the ropes (location 0x01; - 1 with attrs 0x10000, else + 2); step 3.
// - Step 3: the slide along the wall and bounds (8.0, 4.0 from the cage) while in the ring, on the
//   apron or a raised place, and the events; when they end with pose_flags 0x8000, location 0x04 and
//   pos.y 0.
// - Step 4 (the corner steps): 11824 setting off, then the climb up the steps, 11826 (up to the
//   left) when the d-pad holds the side's direction (0x80146790: scratch_flags 0x04
//   {0x400, 0x500, 0x100}, else {0x800, 0xA00, 0x200}) or 11825; step 5 the events.
void state_6F_climb_onto(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        u16 loc = w->location;
        Vec3 normal = {mem_f32(w->zone_info + 24), mem_f32(w->zone_info + 28), mem_f32(w->zone_info + 32)};
        if (loc & location::OnApron) {
            w->location = location::InRing;
            u32 build = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
            s32 anim;
            if (build & trait::EntryOverTop) {
                anim = 12124;
            } else if (build & trait::EntryWomen) {
                anim = 12127;
            } else if (!(build & (trait::EntryJump | trait::EntryOverTop | trait::EntryLeapFrog | trait::EntryFlipOver)) || wrestler_health_eff(w) < 128) {
                anim = 12122;
            } else {
                build = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
                anim = 0;
                if (build & trait::EntryJump)
                    anim = 12123;
                if (build & trait::EntryLeapFrog)
                    anim = 12125;
                if (build & trait::EntryFlipOver)
                    anim = 12126;
            }
            wrestler_set_anim(w, anim, 2);
            w->wall_push_dirs = wall_push_mask(&normal);
            if (w->wall_push_dirs & 0x300)
                w->bounds_override = A_WALLSET_X198;
            if (w->wall_push_dirs & 0xC00)
                w->bounds_override = A_WALLSET_Z198;
            w->state_step = 3;
            return;
        }
        if (loc & location::CageWall) {
            w->location = location::InRing;
            w->scratch_flags |= 0x40;
            wrestler_set_anim(w, 12805, 14);
            if (w->ring_zone & 1) {
                w->wall_push_dirs = 3072;
                w->bounds_override = A_WALLSET_Z230;
            } else {
                w->wall_push_dirs = 768;
                w->bounds_override = A_WALLSET_X230;
            }
            w->state_step = 3;
            return;
        }
        if (w->scratch_flags & 0x33) {
            if ((w->weapon_flags & weapon_flags::HoldingWeapon) && mem_s32(A_OBJECTS + 180u * (u32)w->held_obj + 4) == 25)
                weapon_release(w, 0);
        } else {
            w->location = location::OnApron;
            if ((w->scratch_flags & 0xC) || !illegal_check(w))
                weapon_release(w, 0);
        }
        wrestler_set_anim(w, anim_pick(ctx, 1, 0), 0);
        pair_scripted_place(w, nullptr);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        w->action_flags |= action_flags::Busy;
        if (!pair_slide_step(w, nullptr))
            return;
        u16 counter = w->scratch_flags;
        Vec3 normal = {mem_f32(w->zone_info + 24), mem_f32(w->zone_info + 28), mem_f32(w->zone_info + 32)};
        u8 tables = mem_u8(A_TABLES_INTACT);
        if ((counter & 1) || (counter & 2) || (counter & 0x10) || (counter & 0x20)) {
            u16 place;
            u8 table_bit;
            if (counter & 1) { place = location::Place40; table_bit = 4; }
            else if (counter & 2) { place = location::Place80; table_bit = 0; }
            else if (counter & 0x10) { place = location::Place100; table_bit = 8; }
            else { place = location::Place200; table_bit = 0x10; }
            if (table_bit && !(tables & table_bit)) {
                w->location = location::OnFloor;
                wrestler_set_state(w, state::Standing);
                return;
            }
            w->location = place;
            wrestler_set_anim(ctx->self, 13016, 2);
            if (place == location::Place40) {
                w->wall_push_dirs = wall_push_mask(&normal);
                if (w->wall_push_dirs & 0x300)
                    w->bounds_override = A_WALLSET_PLACE40_CLIMB_Z;
                if (w->wall_push_dirs & 0xC00)
                    w->bounds_override = A_WALLSET_PLACE40_CLIMB_X;
            } else if (place == location::Place80) {
                w->wall_push_dirs = wall_push_mask(&normal);
                w->bounds_override = A_WALLSET_PLACE80_CLIMB;
            } else if (place == location::Place100) {
                w->wall_push_dirs = wall_push_mask(&normal);
                if (w->wall_push_dirs & 0x300)
                    w->bounds_override = A_WALLSET_PLACE100_CLIMB_Z;
                if (w->wall_push_dirs & 0xC00)
                    w->bounds_override = A_WALLSET_PLACE100_CLIMB_X;
            } else {
                s16 zone_id = mem_s16(w->zone_info + 0x24);
                w->bounds_override = (zone_id == 0xC4 || zone_id == 0xC6) ? A_WALLSET_PLACE200_CLIMB_A : A_WALLSET_PLACE200_CLIMB_B;
            }
            w->state_step = 3;
            return;
        }
        if (counter & 0xC) {
            wrestler_set_step(w, 4);
            return;
        }
        w->wall_push_dirs = wall_push_mask(&normal);
        if (w->wall_push_dirs & 0x300)
            w->bounds_override = A_WALLSET_X198;
        if (w->wall_push_dirs & 0xC00)
            w->bounds_override = A_WALLSET_Z198;
        if ((w->weapon_flags & weapon_flags::HoldingWeapon) && illegal_check(w)) {
            w->location = location::InRing;
            wrestler_set_anim(w, weapon_anim_family(w, 0) + 12470, 2);
            w->state_step = 3;
            return;
        }
        wrestler_set_anim(w, (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::EntryWomen) ? 12132 : 12119, 2);
        w->state_step++;
        return;
    }
    case 2: {
        wrestler_move_step_b(w, w->wall_push_dirs, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        s32 add = 1;
        if ((ctx->buttons & btn::CUp) && illegal_check(w)) {
            w->location = location::InRing;
            add = (mem_u16(w->attrs + offsetof(WrestlerAttrs, traits)) & (trait::EntryOverTop >> 16)) ? -1 : 2;  // the upper half of the word
        }
        wrestler_set_anim(w, w->anim_id + add, 0);
        w->state_step++;
        return;
    }
    case 3:
        if (w->location & (location::InRing | location::OnApron | location::RaisedPlaces)) {
            if (!(w->location & location::Place200))
                wrestler_move_step_b(w, w->wall_push_dirs, 4.0f);
            keep_in_bounds_self(w, (w->scratch_flags & 0x40) ? 4.0f : 8.0f, 0, 0xFFFFE);
        }
        if (move_event(ctx, 0) && (w->pose_flags & pose_flags::FallingThroughTable)) {
            w->pose_flags &= (u16)~pose_flags::FallingThroughTable;
            w->location = location::OnFloor;
            w->pos.y = 0.0f;
        }
        return;
    case 4: {
        wrestler_set_anim(w, 11824, 2);
        if (w->anim_frames_left > 0)
            return;
        s32 add = 0;
        u32 dpad_table = 0x80146790 + 6u * ((w->scratch_flags & 4) ? 0u : 1u);
        for (s32 i = 0; i < 3; i++)
            if ((ctx->buttons & btn::DPad) == mem_u16(dpad_table + 2u * (u32)i))
                add = 1;
        wrestler_set_anim(w, 11825 + add, 1);
        w->state_step++;
        return;
    }
    case 5:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}



// N64 0x800E638C: on the apron, dodging back while holding the ropes (11876), then standing.
void state_09_apron_dodge(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    tag_reach_flags_update(w);
    if (w->state_step == 0) {
        wrestler_set_anim(w, 11876, 2);
        w->state_step++;
    } else if (w->state_step == 1 && w->anim_frames_left <= 0) {
        wrestler_set_state_now(w, state::Standing);
    }
}

// N64 0x800E7380: a taunt on the corner: move 232, the slide into place, spirit and the opponent's
// reaction; at its end the hit and spirit exchange, misc_flags 0x80.
void state_1C_corner_taunt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->action_flags |= action_flags::Busy;
    if (w->state_step == 0) {
        w->misc_flags &= (u16)~misc_flags::TauntDone;
        wrestler_start_move(w, w->slot, 232);
        w->pose_flags &= (u16)~pose_flags::FaceDown;
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        pair_scripted_place(w, nullptr);
        spirit_update(w, 5);
        taunt_hold_opponent(ctx);
        w->state_step++;
    } else if (w->state_step != 1) {
        return;
    }
    pair_slide_step(w, nullptr);
    if (move_event(ctx, 0)) {
        hit_move_copy(w, w);
        spirit_exchange(w, ctx->rec_a, w);
        w->misc_flags |= misc_flags::TauntDone;
    }
}

// N64 0x800E5DA0: before the bell: the idle (on the apron holding the ropes, 11745, else anim_pick 7),
// then at flags 0x01 ready, or for the guest referee (role_flags 0x04) to 0x1B with 12959.
void state_00_pre_bell(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_anim_invalidate(w);
        wrestler_set_anim(w, (w->location & location::OnApron) ? 11745 : anim_pick(ctx, 7, 0), 0);
        if (w->bonus_flags & bonus_flags::Bled)
            blood_stamp_apply(w->slot);
        w->state_step++;
    } else if (w->state_step == 1 && (g_match_flags[0] & match_flags0::BellRung)) {
        wrestler_bbox(w);
        if (w->role_flags & role_flags::GuestReferee) {
            wrestler_set_anim(w, 12959, 2);
            wrestler_set_state(w, 27);
            w->scratch_flags = 4;
            w->state_step = 1;
        } else {
            wrestler_set_state(w, state::Standing);
        }
    }
}

}  // namespace nm
