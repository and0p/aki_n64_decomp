// rv_grapple.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_grapple.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800A37E0: state 0x4D, a move's follow-up with a walk, attacker: calls the body.
// No Mercy: state_59_move_walk_attacker (0x80129128). Revenge's handler is a stub: the body (named
// after No Mercy's handler, 0x800D1014) holds the code and reads the context globals itself.
void state_4D_move_follow_up_walk_attacker() {
    state_4D_move_follow_up_walk_attacker_body();
}

// N64 0x800BE450: puts the runner `o` at its point_120 moved (1.43, -, 27.77) along its facing, and the
// whipper `w` 73.5 in front of the runner.
// No Mercy: whip_place_runner (0x8011B524). No difference found (the two records come as arguments here,
// not from a context; the offsets' y is left unset, which point_at_offset does not read).
void whip_place_runner(Wrestler *w, Wrestler *o) {
    // The original leaves each offset's y (+4) unset on the stack; point_at_offset reads only x and z.
    Vec3 runner_off = {1.43f, 0.0f, 27.77f};
    point_at_offset(&o->point_120, &runner_off, o->facing, &o->pos);
    Vec3 whipper_off = {0.0f, 0.0f, 73.5f};
    point_at_offset(&o->pos, &whipper_off, o->facing, &w->pos);
}

// N64 0x800BEB14: limits the d-pad word at `dpad_at` (an N64 address: u16 per slot at 0x800FAF8E) to the
// two ways along side w->dir; with none of those held: away from anyone else on that side, else toward
// the nearer end of the ropes. Returns 1 when the word does not hold the side's way for the state (the first table in
// state 0x0D, the second otherwise).
// No Mercy: rope_push_steer (0x8011BF68). The end differs: No Mercy rewrites the word to exactly one way
// and returns which; here the word is left as it is and only the return value is computed (same value).
// - Mask the word with the side's two ways (tables 0x800E3A90 / 0x800E3A98 by w->dir).
// - None held: rope_push_targets; none or both: by w's x / z on the side, else the way without anyone.
// - Return: state 0x0D tests the 0x800E3A90 way, any other state the 0x800E3A98 way.
s32 rope_push_steer(Wrestler *w, Wrestler *o, u32 dpad_at) {
    u16 second_way = mem_u16(0x800E3A98 + 2u * (u32)(s32)w->dir);  // d-pad bit per side, second way
    u16 first_way = mem_u16(0x800E3A90 + 2u * (u32)(s32)w->dir);   // d-pad bit per side, first way
    u32 mask = (u32)(second_way | first_way);
    mem_w16(dpad_at, (u16)(mem_u16(dpad_at) & mask));
    if (!(mem_u16(dpad_at) & btn::DPad)) {
        u16 targets = rope_push_targets(w, o);
        if (targets == 0 || mask == targets) {
            switch (w->dir) {
            case ring_side::Far: mem_w16(dpad_at, w->pos.x < 0.0f ? btn::DLeft : btn::DRight); break;
            case ring_side::Right: mem_w16(dpad_at, 0.0f < w->pos.z ? btn::DUp : btn::DDown); break;
            case ring_side::Near: mem_w16(dpad_at, 0.0f < w->pos.x ? btn::DRight : btn::DLeft); break;
            case ring_side::Left: mem_w16(dpad_at, w->pos.z < 0.0f ? btn::DDown : btn::DUp); break;
            default: break;
            }
        } else {
            u16 first = mem_u16(0x800E3A90 + 2u * (u32)(s32)w->dir);
            if (first & targets)
                mem_w16(dpad_at, mem_u16(0x800E3A98 + 2u * (u32)(s32)w->dir));
            else
                mem_w16(dpad_at, first);
        }
    }
    if (w->state == state::RopesLockupPushFromRingAttacker)  // 0x0D
        return (mem_u16(0x800E3A90 + 2u * (u32)(s32)w->dir) & mem_u16(dpad_at)) == 0;
    return (mem_u16(0x800E3A98 + 2u * (u32)(s32)w->dir) & mem_u16(dpad_at)) == 0;
}

// N64 0x800BED3C: the d-pad bits along the ropes of side w->dir toward each other wrestler (not w, not
// `o`, in play, in the ring or on the apron) past 190 out on that side.
// No Mercy: rope_push_targets (0x8011C1C8). No difference found (the slots are compared as signed bytes).
u16 rope_push_targets(Wrestler *w, Wrestler *o) {
    u32 bits = 0;
    for (s16 i = 0; i < 4; i++) {
        if (i == (s8)w->slot || i == (s8)o->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        if (!(other->flags_lo & (flags_lo::InRing | flags_lo::OnApron)))  // in the ring (0x40) or on the apron (0x80)
            continue;
        bool past = false;
        switch (w->dir) {
        case ring_side::Far: past = 190.0 < (f64)other->point_120.z; break;
        case ring_side::Right: past = 190.0 < (f64)other->point_120.x; break;
        case ring_side::Near: past = (f64)other->point_120.z < -190.0; break;
        case ring_side::Left: past = (f64)other->point_120.x < -190.0; break;
        default: break;
        }
        if (!past)
            continue;
        switch (w->dir) {
        case ring_side::Far: bits |= other->point_120.x < w->point_120.x ? btn::DLeft : btn::DRight; break;
        case ring_side::Right: bits |= w->point_120.z < other->point_120.z ? btn::DUp : btn::DDown; break;
        case ring_side::Near: bits |= w->point_120.x < other->point_120.x ? btn::DRight : btn::DLeft; break;
        case ring_side::Left: bits |= other->point_120.z < w->point_120.z ? btn::DDown : btn::DUp; break;
        default: break;
        }
    }
    return (u16)bits;
}

// N64 0x800BF018: pushing along the ropes past 125 from the middle: 0 not pushing out, 1 past the end,
// 2 with someone (rope_push_targets) there.
// No Mercy: rope_push_end (0x8011C3E4). No difference found.
s32 rope_push_end(Wrestler *w, Wrestler *o, u16 dpad) {
    s32 past_end = 0;
    switch (w->dir) {
    case ring_side::Far:
    case ring_side::Near:
        if ((dpad & btn::DLeft) && (f64)w->point_120.x < -125.0)
            past_end = 1;
        else if ((dpad & btn::DRight) && 125.0 < (f64)w->point_120.x)
            past_end = 1;
        break;
    case ring_side::Right:
    case ring_side::Left:
        if ((dpad & btn::DDown) && (f64)w->point_120.z < -125.0)
            past_end = 1;
        else if ((dpad & btn::DUp) && 125.0 < (f64)w->point_120.z)
            past_end = 1;
        break;
    default:
        break;
    }
    if (!past_end)
        return 0;
    return (u16)(dpad & rope_push_targets(w, o)) ? 2 : 1;
}

// N64 0x800BF150: 1 when w, either one of a pair moving along the ropes, touches a wrestler (other than `o`)
// within 1024 of straight ahead.
// No Mercy: rope_push_blocked (0x8011C510). No `contact_slot >= 4` case: the slot is used as an index
// without a check; the angle comes from vec_xz_dist_angle's out record, not angle_to.
s32 rope_push_blocked(Wrestler *w, Wrestler *o) {
    s8 contact_slot = wrestler_probe_contact(w, nullptr, (s8)o->slot);
    if (contact_slot == -1)
        return 0;
    // The original does not check the slot.
    if ((u32)contact_slot >= 4) RV_UNDECOMPILED("rope_push_blocked: contact slot out of range");
    s32 dist_angle[4];  // dx, distance, dz (f32 bits), the angle (s32)
    vec_xz_dist_angle(&w->point_120, &g_wrestlers[contact_slot].point_120, dist_angle);
    return abs_i(angle_diff(w->facing, dist_angle[3])) < 1024;
}

// N64 0x800C8D84: one frame of walking while holding `held` (kept `dist` in front).
// No Mercy: hold_for_partner_walk (0x8011A2E4).
// - The apron test is grapple_flags 0x10; walk_speed takes (0, 4); keep_in_bounds_pair has no third record.
// - The turn reads and writes the facing of the context globals (g_cur_wrestler / g_cur_opponent), not
//   of `w` / `held`.
// - The holder is put back by point_at_offset straight into g_cur_wrestler's pos (x and z), with no
//   translate (its other points do not move).
// In order:
// - The d-pad moves the holder at walk speed: on the apron only along its side (0x800E3C10 by
//   ring_zone & 1: x for even, z for odd), else in the eight directions (diagonals x 0.707).
// - The 4.0 slide ignoring the held one, which follows by the same x / z; the pair kept in bounds.
// - Off the apron A / B turn the pair by +-34 and the holder is put `dist` behind the held one.
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist) {
    Vec3 start = w->pos;
    // The original leaves the step's y (+4) unset on the stack; wrestler_translate reads only x and z.
    Vec3 step = {0.0f, 0.0f, 0.0f};
    if (w->grapple_flags & grapple_flags::FromApron) {  // on the apron
        u32 odd = w->ring_zone & 1;
        u16 side_ways = mem_u16(0x800E3C10 + 4u * odd) | mem_u16(0x800E3C12 + 4u * odd);  // the side's two d-pad ways
        if (buttons & side_ways) {
            f32 speed = walk_speed(w, 0, 4);
            if (odd) {
                step.x = 0.0f;
                step.z = (buttons & btn::DUp) ? speed : -speed;
            } else {
                step.z = 0.0f;
                step.x = (buttons & btn::DRight) ? speed : -speed;
            }
        }
    } else if (buttons & btn::DPad) {
        f32 speed = walk_speed(w, 0, 4);
        if (buttons & btn::DUp)
            step.z = speed;
        if (buttons & btn::DRight)
            step.x = speed;
        if (buttons & btn::DDown)
            step.z = -speed;
        if (buttons & btn::DLeft)
            step.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {  // a diagonal
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
    }
    wrestler_translate(w, &step);
    wrestler_slide_with(w, (s8)held->slot, 4.0f);
    step.x = w->pos.x - start.x;
    step.z = w->pos.z - start.z;
    wrestler_translate(held, &step);
    keep_in_bounds_pair(w, held, 2.0f, 2);
    if (w->grapple_flags & grapple_flags::FromApron)
        return;
    s32 turn = (buttons & btn::A) ? 34 : 0;  // A
    if (buttons & btn::B)  // B
        turn = -34;
    s32 facing = angle_add(g_cur_wrestler->facing, turn);
    g_cur_wrestler->facing = facing;
    g_cur_opponent->facing = facing;
    Vec3 offset = {0.0f, 0.0f, dist};  // y left unset by the original (not read)
    s32 angle = angle_add(g_cur_opponent->facing, 2048);
    point_at_offset(&g_cur_opponent->pos, &offset, angle, &g_cur_wrestler->pos);
}

// N64 0x800CCE50: what a grapple attempt that reached `def` does. Returns 1 when the pair is set.
// No Mercy: grapple_attempt_resolve (0x801269DC). Much differs:
// - No stay_flags test; no three-way from a grab.
// - The flyer catch has no running test and its pair is 0x7B / 0x7C (by wrestler_pair_set_state_move).
// - The grab of a runner is grapple_flags 0x04 (No Mercy 0x08), its pair 0x4F / 0x50 (No Mercy 0x5B / 0x5C).
// - The L evade (0x5F, steps 0 / 1) and the timed L press (kind 3) both need the same place; they move the
//   attacker to step 5 and the defender to 0x5F step 2 (one already evading only with count_timer < 3, No
//   Mercy 4 or less), where No Mercy starts the pair 0x6C / 0x6D.
// - The clash with 0x100000 checks a per-slot s16 at 0x800FADBE.
// - A new strong-vs-strong grapple (attrs +0x38 bit 4, both health over 150, defender in its 0x44
//   attempt step 4 within its anim_player[8] - 2 .. anim_player[9] window) sets grapple_flags 0x40000.
// - No yank of a defender held upside down in the corner. The floor-to-apron case (0x100 / 0x80, the defender
//   not grappled 0x46) is the same but for No Mercy's test of a running attacker.
// The steps, in order:
// - From behind (relative_position bit 0x08): grapple_flags 0x40.
// - A defender taunting (0x17) loses 10 spirit.
// - No grapple on a defender with flags_lo 0x400000, or flags_hi 0x6000 without 0x04000000; it
//   drops its weapon.
// - Attacker not flags_lo 0x09: a defender on the turnbuckle (0x0A steps 4, 5, 7), in 0x81 step 3, or
//   in 0x6B-0x6F without flags_hi 0x10 is caught (0x7B / 0x7C) if the attacker is in the ring (grapple_flags
//   0x04000000 when from 0x0A step 4, else 0); grapple_flags 0x04: the 0x4F / 0x50 pair unless from behind;
//   not from behind: in the same place, the evade (0x5F) and the timed L press (kind 3); then the
//   clash with a defender in its attempt (0x44 step 2) and the timed A press (kind 4), grapple_flags 0x100000.
// - Then: no pair with a defender in flags_hi 0x10 (unless grappled), carrying (0x74), or grappled
//   with grapple_flags 0x100000; floor attacker on an apron defender; strong-vs-strong; the double team;
//   else grapple_start_pair unless the defender is grappled (0x46).
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def) {
    if (relative_position(att, def) & 8)  // def from behind (No Mercy: relative_position)
        att->grapple_flags |= grapple_flags::Rear;
    if (def->state == state::Taunt)  // 0x17 taunt
        wrestler_add_spirit(def, -10);
    {
        u32 def_hi = def->flags_hi, def_lo = def->flags_lo;
        if (def_lo & flags_lo::Down)
            return 0;
        if ((def_hi & flags_hi::InHold) && !(def_hi & flags_hi::RearHold))
            return 0;
    }
    weapon_release(def);
    s16 def_state;
    if (!(att->flags_lo & flags_lo::Noncombatant)) {
        s16 cur_state = def->state;
        bool caught = false;
        if (cur_state == state::TurnbucklePerch) {  // 0x0A turnbuckle
            u16 step = (u16)def->state_step;
            if ((u32)step - 4 < 2 || (s16)step == 7)
                caught = true;
        }
        if (!caught && cur_state == state::ApronPartnerWaiting && def->state_step == 3)  // 0x81 apron partner
            caught = true;
        // 0x6B-0x6F
        if (!caught && !(def->flags_hi & flags_hi::Busy) && (u16)(cur_state - state::TurnbuckleDiveMoves256And257) < 5)
            caught = true;
        if (caught) {
            if (!(att->flags_lo & flags_lo::InRing))  // not in the ring
                return 0;
            if (def->state == state::TurnbucklePerch && def->state_step == 4)
                att->grapple_flags = grapple_flags::CatchInPlace;
            else
                att->grapple_flags = 0;
            // 0x7B / 0x7C caught flying
            wrestler_pair_set_state_move(att, state::CatchFlyerAttacker, def, state::CatchFlyerDefender);
            return 1;
        }
        u32 flags = att->grapple_flags;
        if (flags & grapple_flags::Grab) {
            if (flags & grapple_flags::Rear)
                return 0;
            // 0x4F / 0x50
            wrestler_pair_set_state_move(att, state::CatchWhippedRunnerAttacker, def, state::CatchWhippedRunnerDefender);
            return 1;
        }
        if (!(flags & grapple_flags::Rear)) {
            // both in the ring or both on the floor
            if (att->flags_lo & def->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {
                if (def->state == state::GrappleEvade && def->state_step < 2) {  // 0x5F grapple_evade
                    if ((s16)def->count_timer < 3) {
                        att->state_step = 5;
                        def->state_step = 2;
                    }
                    return 0;
                }
                if (timed_press_check(def, 0, 0, 3)) {
                    att->state_step = 5;
                    wrestler_set_state_now(def, state::GrappleEvade);  // 0x5F grapple_evade
                    def->state_step = 2;
                    return 0;
                }
            }
            u32 att_grapple_flags = att->grapple_flags;
            if (!(att_grapple_flags & grapple_flags::Rear) && (att->flags_lo & def->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))) {
                if (def->state == state::GrappleAttempt && def->state_step == 2) {  // 0x44 grapple_attempt
                    // ? s16 per slot at 0x800FADBE, unchecked index (the slot is the record's own).
                    if (mem_s16(A_HELD_FRAMES_A + 2u * (u32)(s32)(s8)def->slot) < 3) {
                        att->grapple_flags = att_grapple_flags | grapple_flags::Clash;
                        grapple_start_pair(att, def);
                        return 1;
                    }
                }
                if (timed_press_check(def, 0, 0, 4)) {
                    if (def->state != state::LockupDefender) {  // 0x46 grappled
                        att->grapple_flags |= grapple_flags::Clash;
                        grapple_start_pair(att, def);
                        return 1;
                    }
                    def_state = def->state;
                    goto checks;
                }
            }
        }
    }
    def_state = def->state;
    if (def_state != state::LockupDefender) {  // 0x46 grappled
        if (def->flags_hi & flags_hi::Busy)
            return 0;
        def_state = def->state;
    }
checks:
    if (def_state == state::CarryAttacker)  // 0x74 carry
        return 0;
    if (def_state == state::LockupDefender && (def->grapple_flags & grapple_flags::Clash))
        return 0;
    // floor to apron
    if ((att->flags_lo & flags_lo::OnFloor) && (def->flags_lo & flags_lo::OnApron) && def->state != state::LockupDefender) {
        grapple_start_pair(att, def);
        return 1;
    }
    if (!(att->flags_lo & flags_lo::Noncombatant)) {
        u32 att_lo = att->flags_lo;
        // Both strong (the attrs record's 64-bit flags at +0x38: bit 4 of its high word; the low word
        // +0x3C is tested with mask 0), both over 150 health, the defender in its attempt (0x44) step 4
        // within its anim_player[8] - 2 .. anim_player[9] frames. attrs holds an N64 address.
        if ((mem_u32(att->attrs + offsetof(WrestlerAttrs, traits_hi)) & 4) && (mem_u32(def->attrs + offsetof(WrestlerAttrs, traits_hi)) & 4) &&
            att->health >= 151 && def->health >= 151 && def->state == state::GrappleAttempt && def->state_step == 4 &&
            (att_lo & def->flags_lo & flags_lo::InRing) && !(att->grapple_flags & (grapple_flags::Grab | grapple_flags::Rear)) && !(def->grapple_flags & grapple_flags::Grab) &&
            !(def->anim_frame < (s32)def->anim_player[8] - 2) && !((s32)def->anim_player[9] < def->anim_frame)) {
            att->grapple_flags |= grapple_flags::LockupStruggle;
            grapple_start_pair(att, def);
            return 1;
        }
        if ((s16)grapple_double_team_check(att, def))
            return 1;
    }
    if (def->state == state::LockupDefender)
        return 0;
    grapple_start_pair(att, def);
    return 1;
}

// N64 0x800CD6C4: a double-team grapple: the attacker joins the defender's opponent when it can; 1 when
// started.
// No Mercy: grapple_double_team_check (0x8012712C). No difference found but the numbers (and the
// attacker's apron test).
// - Started when the defender is grappled (0x46, grapple_flags 0x400, count_timer under 11) by its opponent,
//   all three are in the ring (or all on the floor), and the attacker is not on the apron.
// - The kind by which of the two attack from behind (grapple_flags 0x40): 0x800 neither, 0x2000 one,
//   0x1000 both.
s32 grapple_double_team_check(Wrestler *att, Wrestler *def) {
    // The original does not check the slot.
    if ((u32)def->opponent >= 4) RV_UNDECOMPILED("grapple_double_team_check: opponent slot out of range");
    Wrestler *lead = &g_wrestlers[def->opponent];
    u32 all_lo = lead->flags_lo & att->flags_lo & def->flags_lo;
    if (!(all_lo & flags_lo::InRing) && !(all_lo & flags_lo::OnFloor))  // in the ring / on the floor
        return 0;
    if (def->state != state::LockupDefender)  // 0x46 grappled
        return 0;
    if (!(def->grapple_flags & grapple_flags::Lockup))
        return 0;
    if (att->flags_lo & flags_lo::OnApron)  // on the apron
        return 0;
    if ((s16)def->count_timer >= 11)
        return 0;
    u16 kind;
    if (lead->grapple_flags & grapple_flags::Rear)
        kind = (att->grapple_flags & grapple_flags::Rear) ? grapple_flags::DoubleTeamBothRear : grapple_flags::DoubleTeamOneRear;
    else
        kind = (att->grapple_flags & grapple_flags::Rear) ? grapple_flags::DoubleTeamOneRear : grapple_flags::DoubleTeamFront;
    double_team_grapple_start(lead, att, def, kind);
    return 1;
}

// N64 0x800CD80C: sets three wrestlers on a double-team: a leads (0x76), b joins (0x77), `victim` takes it
// (0x78). Each attacker's side (grapple_flags 0x4000 / 0x8000) by which way it faces of the other; `kind` the
// move's grapple_flags bit.
// No Mercy: double_team_grapple_start (0x80127214). No difference found but the numbers: the busy /
// updated bits are flags_hi 0x10 and flags_lo 0x20000000 (0x40000000 also on the leader).
void double_team_grapple_start(Wrestler *a, Wrestler *b, Wrestler *victim, u16 kind) {
    if (angle_diff(a->facing, b->facing) < 0) {
        a->grapple_flags |= grapple_flags::DoubleTeamSide1;
        b->grapple_flags |= grapple_flags::DoubleTeamSide0;
    } else {
        a->grapple_flags |= grapple_flags::DoubleTeamSide0;
        b->grapple_flags |= grapple_flags::DoubleTeamSide1;
    }
    wrestler_set_state_free(a, state::DoubleTeamFirstAttacker);  // 0x76
    wrestler_set_state_free(b, state::DoubleTeamPartner);        // 0x77
    wrestler_set_state_free(victim, state::DoubleTeamVictim);    // 0x78
    a->flags_hi |= flags_hi::Busy;
    a->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
    b->flags_hi |= flags_hi::Busy;
    b->flags_lo |= flags_lo::Updated;
    victim->flags_hi |= flags_hi::Busy;
    victim->flags_lo |= flags_lo::Updated;
    a->grapple_flags |= (b->grapple_flags & grapple_flags::Strong) | kind;
    a->pair_slot = (s8)b->slot;
    a->pair_slot2 = (s8)victim->slot;
    a->opponent = (s8)victim->slot;
    a->third_slot = (s8)b->slot;
    b->opponent = (s8)victim->slot;
    b->grapple_flags &= (grapple_flags::DoubleTeamSide0 | grapple_flags::DoubleTeamSide1 | grapple_flags::Rear);
    b->third_slot = (s8)a->slot;
    b->grapple_flags |= a->grapple_flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear | grapple_flags::DoubleTeamOneRear);
    victim->opponent = (s8)a->slot;
    victim->pair_other = (s8)a->slot;
    victim->third_slot = (s8)b->slot;
}

// N64 0x800CDC04: the defender's lock-up pose and place, by the attacker's grapple_flags: the facing to turn
// to (s32 per slot at 0x800EB610), the frames to turn over (s16 per slot at 0x800EB628), the animation
// (mode 2) and the turn per frame. The facing comes from the attacker's lock-up facing (s32 per slot at
// 0x800EB600, set by grapple_anim_attacker): turned half round (facing the attacker), or as it is for
// a rear hold.
// No Mercy: grapple_defender_anim (0x80128014). The facing and the frames are per-slot arrays instead of
// record fields, the corner has no rear version, 0x40000 is not in No Mercy's, and the clash has its own
// animation (No Mercy: the attacker's + 1).
// - grapple_flags 0x400 the front lock-up (3723), 0x40 the rear hold (3727, the attacker's facing), 0x80 the
//   corner (3731), 0x100 the defender on the apron (3735, apron_line_pos), 0x200 the attacker on the
//   apron (3739: slid to 82.5 in front of the attacker), 0x40000 strong vs strong (3765, 10 frames),
//   0x100000 the clash (3721).
// - With 0x40 / 0x200 / 0x400 / 0x40000 the position is moved onto point_120 (x and z).
void grapple_defender_anim(Wrestler *w, Wrestler *att) {
    s8 slot = (s8)w->slot;
    s8 att_slot = (s8)att->slot;
    u32 frames_at = A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)slot;          // s16 per slot: the defender's turn frames
    u32 facing_at = A_LOCKUP_DEF_FACING + 4u * (u32)(s32)slot;          // s32 per slot: the defender's facing to reach
    u32 att_facing_at = A_LOCKUP_ATT_FACING + 4u * (u32)(s32)att_slot;  // s32 per slot: the attacker's lock-up facing
    // ? The original keeps the animation in s2 and leaves it as the caller had it when no flag below
    // is set; 0 here.
    s16 anim = 0;
    mem_w16(frames_at, 6);
    if (att->grapple_flags & grapple_flags::Lockup) {  // the front lock-up
        anim = 3723;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->grapple_flags & grapple_flags::Rear) {  // from behind: facing the same way as the attacker
        anim = 3727;
        mem_w32(facing_at, mem_u32(att_facing_at));
    }
    if (att->grapple_flags & grapple_flags::CornerSlumped) {  // in the corner
        anim = 3731;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->grapple_flags & grapple_flags::DefenderOnApron) {  // the defender on the apron
        anim = 3735;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        apron_line_pos(w);
    }
    if (att->grapple_flags & grapple_flags::AttackerOnApron) {  // the attacker on the apron: slide to 82.5 in front of it
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        // The original leaves the offset's y (+4) unset on the stack; point_at_offset reads only x and z.
        Vec3 offset = {0.0f, 0.0f, 82.5f};
        anim = 3739;
        Vec3 target = {0.0f, 0.0f, 0.0f};  // y left unset by the original (not read)
        point_at_offset(&att->pos, &offset, angle_add(mem_s32(facing_at), 2048), &target);
        wrestler_slide_to(w, &target, mem_s16(frames_at));
    }
    if (att->grapple_flags & grapple_flags::LockupStruggle) {  // strong vs strong
        anim = 3765;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        mem_w16(frames_at, 10);
    }
    if (att->grapple_flags & (grapple_flags::Rear | grapple_flags::AttackerOnApron | grapple_flags::Lockup | grapple_flags::LockupStruggle)) {
        // The position onto point_120 (x and z): wrestler_move_pos_to_pelvis inlined.
        Vec3 delta;
        vec_sub(&w->pos, &w->point_120, &delta);
        wrestler_translate(w, &delta);
    }
    if (att->grapple_flags & grapple_flags::Clash)  // the clash
        anim = 3721;
    wrestler_set_anim(w, anim, 2);
    s32 turn = angle_diff(mem_s32(facing_at), w->facing);
    w->turn_step = RV_DIV(turn, (s32)mem_s16(frames_at));
}

// N64 0x800CE124: a double-team attacker's place by the victim `o`, by the kind (grapple_flags 0x800 / 0x1000 /
// 0x2000) and side (0x4000): the offset and the facing go into `place` (an N64 address: the 16-byte
// per-slot record at 0x800F9B18, Vec3 offset then the s32 facing), then a 10-frame slide there from
// the victim's point_120 along its facing, the position snapped onto point_120 and the turn per frame.
// No Mercy: double_team_place (0x8012A114).
// - The offset and facing are kept in the per-slot record, not in dive_target / saved_facing.
// - The front distance is always 80 (no 100 for a grab).
// - The position is snapped by vec_sub + wrestler_translate; the slide target's y is not set.
// - The facing offset with no kind bit is the callers' leftover v1 (their state_step, 0), not a
//   pointer's bits.
// By kind:
// - 0x800 both in front: z 80, x -50 (0x4000, facing +1707) / 50 (+2389).
// - 0x1000 both behind: z -80, x 50 (0x4000, facing -341) / -50 (+341).
// - 0x2000 one behind: x 0, z -80 (grapple_flags 0x40 from behind, facing +0) / 80 (+2048).
void double_team_place(Wrestler *w, Wrestler *o, u32 place) {
    // ? v1 as the callers (state_76_double_team_first_attacker / state_77_double_team_partner, step 0) leave it: their
    // state_step, 0.
    s32 facing_offset = 0;
    if (w->grapple_flags & grapple_flags::DoubleTeamFront) {
        mem_wf32(place + 8, 80.0f);
        if (w->grapple_flags & grapple_flags::DoubleTeamSide1) {
            facing_offset = 1707;
            mem_wf32(place, -50.0f);
        } else {
            facing_offset = 2389;
            mem_wf32(place, 50.0f);
        }
    }
    if (w->grapple_flags & grapple_flags::DoubleTeamBothRear) {
        mem_wf32(place + 8, -80.0f);
        if (w->grapple_flags & grapple_flags::DoubleTeamSide1) {
            facing_offset = -341;
            mem_wf32(place, 50.0f);
        } else {
            facing_offset = 341;
            mem_wf32(place, -50.0f);
        }
    }
    if (w->grapple_flags & grapple_flags::DoubleTeamOneRear) {
        mem_w32(place, 0);  // x = 0.0
        if (w->grapple_flags & grapple_flags::Rear) {
            facing_offset = 0;
            mem_wf32(place + 8, -80.0f);
        } else {
            facing_offset = 2048;
            mem_wf32(place + 8, 80.0f);
        }
    }
    mem_w32(place + 12, (u32)angle_add(o->facing, facing_offset));
    // The record's offset, read by point_at_offset (x and z only; its y +4 is not written here).
    Vec3 offset = {mem_f32(place), mem_f32(place + 4), mem_f32(place + 8)};
    Vec3 at = {0.0f, 0.0f, 0.0f};  // y left unset by the original (point_at_offset and the slide use x and z)
    point_at_offset(&o->point_120, &offset, o->facing, &at);
    wrestler_slide_to(w, &at, 10);
    vec_sub(&w->pos, &w->point_120, &at);
    wrestler_translate(w, &at);
    s32 turn = angle_diff(mem_s32(place + 12), w->facing);
    w->count_timer = 0;
    w->turn_step = turn / 10;
}

// N64 0x800CE388: the animation and placement for the floor / apron grapples: the facing to reach is
// written to `facing_at` (an N64 address: the facing word +12 of the 16-byte per-slot record at
// 0x800F9B18), then a 6-frame slide (mode 3) or, for the one taken from the apron, no slide (mode 2);
// the turn per frame over 6.
// No Mercy: floor_grapple_anim (0x801336D4).
// - The states are 0x79 / 0x87; the apron bit is grapple_flags 0x10000 and the no-move bit 0x2000000.
// - The apron offset is always -77 (no -50 variant); move 133 and the anims 4269-4278.
// - No raised-place cases.
// - The one taken from the apron also calls wrestler_move_pos_to_pelvis when the no-move bit is set, and
//   clears only step_vec x and z.
// - The slide target's y is not set.
// By who w is:
// - States 0x79 / 0x87 (the attacker): at the apron (grapple_flags 0x10000) -77 from the opponent along the
//   side's inward angle, 4277 (0x2000000) or move 133's animation; else at the ring's edge by w's side
//   (345), 4275 from behind (grapple_flags 0x40) / 4269.
// - The other: taken from the apron (the opponent's 0x10000): no slide, 4278 or the opponent's move
//   part 1; else to the ring's edge by the opponent's side (190), 4276 from behind / 4270 turned round.
void floor_grapple_anim(Wrestler *w, Wrestler *o, u32 facing_at) {
    Vec3 target = {0.0f, 0.0f, 0.0f};  // y left unset by the original (the slide uses x and z)
    s16 anim;
    s16 cur_state = w->state;
    // 0x79 / 0x87
    if (cur_state == state::GrappleFromFloorAttacker || cur_state == state::GrappleFromFloorToApronAttacker) {
        if (w->grapple_flags & grapple_flags::FloorToApron) {  // to the apron
            // The original leaves the offset's y (+4) unset on the stack; point_at_offset reads only x and z.
            Vec3 offset = {0.0f, 0.0f, -77.0f};
            s32 facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)o->ring_zone);  // the side's inward angle
            mem_w32(facing_at, (u32)facing);
            point_at_offset(&o->point_120, &offset, facing, &target);
            anim = 4277;
            if (!(w->grapple_flags & grapple_flags::CounterGrab)) {
                wrestler_start_move(w, (s8)w->slot, 133);
                anim = move_anim_id(w, 0);
            }
        } else {
            target.x = o->point_120.x;
            target.z = o->point_120.z;
            switch (w->ring_zone) {
            case ring_side::Far: target.z = 345.0f; break;
            case ring_side::Right: target.x = 345.0f; break;
            case ring_side::Near: target.z = -345.0f; break;
            case ring_side::Left: target.x = -345.0f; break;
            default: break;
            }
            mem_w32(facing_at, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone));
            anim = (w->grapple_flags & grapple_flags::Rear) ? 4275 : 4269;
        }
    } else if (o->grapple_flags & grapple_flags::FloorToApron) {  // taken from the apron: no slide
        w->step_vec.x = 0.0f;
        w->step_vec.z = 0.0f;
        mem_w32(facing_at, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone));
        anim = 4278;
        if (!(o->grapple_flags & grapple_flags::CounterGrab))
            anim = move_anim_id(o, 1);
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, anim, 2);
        s32 turn = angle_diff(mem_s32(facing_at), w->facing);
        w->count_timer = 0;
        w->turn_step = turn / 6;
        return;
    } else {
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        switch (o->ring_zone) {
        case ring_side::Far: target.z = 190.0f; break;
        case ring_side::Right: target.x = 190.0f; break;
        case ring_side::Near: target.z = -190.0f; break;
        case ring_side::Left: target.x = -190.0f; break;
        default: break;
        }
        if (o->grapple_flags & grapple_flags::Rear) {  // from behind
            anim = 4276;
            mem_w32(facing_at, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)o->ring_zone));
        } else {
            anim = 4270;
            mem_w32(facing_at, (u32)angle_add(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)o->ring_zone), 2048));
        }
    }
    wrestler_slide_to(w, &target, 6);
    wrestler_set_anim(w, anim, 3);
    s32 turn = angle_diff(mem_s32(facing_at), w->facing);
    w->count_timer = 0;
    w->turn_step = turn / 6;
}

// N64 0x800CF1B8: what the attacker plays when a grapple attempt starts. `angle` is the angle toward the
// opponent (the word at 0x800F9B14 the caller passes in a3), used for the grab from the floor.
// No Mercy: grapple_attempt_start_anim (0x80125D44).
// - The apron sets grapple_flags 0x10 and plays 4254 / 4238 (strong).
// - The running-opponent grab tests flags_lo 0x100000 and run_flags 0x420, its moves are 86 (grapple_flags
//   0x200000), strong 74 / 82, weak 70 / 78 (by run_flags 0x40), it sets grapple_flags 0x04 and calls
//   move_stat_count(w, 0) after; there is no grab of an unwhipped runner coming head-on.
// - The floor reach (floor_reach_into_ring, No Mercy's grapple_attempt_from_floor, which takes the angle
//   here) plays 3746.
// - The reach is 0xE84 / 0xE85 (weak / strong), 0xE9E / 0xE9F with grapple_flags 0x01.
// In order:
// - From the apron (flags_lo 0x80): grapple_flags 0x10, apron_line_pos, 0x109E (weak) / 0x108E (grapple_flags 0x02)
//   in mode 2.
// - At a running opponent (flags_lo 0x100000) with run_flags 0x420, both in the ring or both on the floor
//   (flags_lo 0x140): grapple_flags 0x04 and the grab move: 86 (grapple_flags 0x200000), else 82 / 74 (strong,
//   run_flags 0x40 or not), else 78 / 70; its animation in mode 3, then move_stat_count(w, 0).
// - Else on the floor reaching toward the ring (floor_reach_into_ring): 3746; else the reach.
void grapple_attempt_start_anim(Wrestler *w, Wrestler *o, u16 buttons, s32 angle) {
    (void)buttons;  // passed in a2 by the caller (the slot's button word) but not read
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        w->grapple_flags |= grapple_flags::FromApron;
        apron_line_pos(w);
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::Strong) ? 0x108E : 0x109E, 2);
        return;
    }
    if ((o->flags_lo & flags_lo::Running) && (o->run_flags & (run_flags::Whipped | run_flags::RopeReversal)) &&
        (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))) {
        u32 flags = w->grapple_flags | grapple_flags::Grab;
        w->grapple_flags = flags;
        s16 move;
        if (flags & grapple_flags::FinisherCalled)
            move = 86;
        else if (flags & grapple_flags::Strong)  // strong
            move = (o->run_flags & run_flags::StrongWhip) ? 82 : 74;
        else
            move = (o->run_flags & run_flags::StrongWhip) ? 78 : 70;
        wrestler_start_move(w, (s8)w->slot, move);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        move_stat_count(w, 0);
        return;
    }
    if (floor_reach_into_ring(w, o, angle)) {  // on the floor, reaching into the ring
        wrestler_set_anim(w, 3746, 3);
        return;
    }
    s32 anim;
    if (w->grapple_flags & grapple_flags::FinisherMode)
        anim = (w->grapple_flags & grapple_flags::Strong) ? 0xE9F : 0xE9E;
    else
        anim = (w->grapple_flags & grapple_flags::Strong) ? 0xE85 : 0xE84;
    wrestler_set_anim(w, anim, 3);
}

// N64 0x800D0700: the defender's reversal roll in the lock-up: with A / B / L / R pressed, once
// (flags_lo 0x4000000), not against an attacker with flags_lo 0x80000 unless the defender has it too,
// not with flags_lo 0x09: chance_roll kind 1 gives flags_lo 0x2000000.
// No Mercy: grapple_defender_input (0x8012906C). The bits are in flags_lo (No Mercy's meter_flags /
// reversal_flags); a defender with flags_lo 0x09 never rolls; no trait 0x1000 (always pressed) and no
// ringside-ally limit.
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed) {
    if (!(d->flags_lo & flags_lo::FinisherMode) && (att->flags_lo & flags_lo::FinisherMode))
        return;
    if (d->flags_lo & flags_lo::Noncombatant)
        return;
    if (d->flags_lo & flags_lo::ReversalTried)  // already tried
        return;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // A, B, L, R
        return;
    if (chance_roll(d, att, 1))
        d->flags_lo |= flags_lo::LockupReversal;
    d->flags_lo |= flags_lo::ReversalTried;
}

// N64 0x800D1014: a move's follow-up with a walk, attacker (the body of state 0x4D's handler). The held
// one's place relative to w is the 16-byte per-slot record at 0x800EB5C0 (Vec3 offset, s32 angle).
// No Mercy: state_59_move_walk_attacker (0x80129128).
// - Sets flags_hi 0x10 only; the hold distance is vec_xz_dist_angle's.
// - The held one is placed with its target y 0 (only x and z move).
// - The reversal goes to state 0x4A with no hit copy or damage before the follow-up, which is move
//   (s8)move_params[27] + 239 in the set move_slot.
// - The corner walk aims with aim_at_corner and tests the corner with nearest_corner; the wall
//   table is 0x800E3CD0.
// - The end anim also counts the move (move_use_count); step 4 ends in state 0x2B itself (pair_slot
//   -1, flags_lo 0x40000000 cleared).
// Steps:
// - Step 0: the move's anim (mode 2), the record (0, -, distance), the walk's angle (move_walk_target)
//   and the turn per frame over the anim; on to step 1.
// - Step 1: unless state_flags 0x40, kept in bounds, turned, the other turned to face w and put at the
//   record's offset; a reversal (the other's flags_lo 0x1000000 at anim_player[16]) to 0x4A, else at
//   the anim's end the follow-up move (mode 3), step 2.
// - Step 2: the record from the distance and angle now; a walk step; step 3.
// - Step 3: the walk (restarting the anim), to the corner (move 0x1000, turning and carrying the other)
//   or along the side, until the corner or a wall sets state_flags 0x01; then the end anim (part 2),
//   step 4.
// - Step 4: the pair followed (unless anim_player[12] is 1); at the anim's end state 0x2B.
void state_4D_move_follow_up_walk_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    // 16 bytes per slot: the held one's offset from w (x, y, z) and the walk's angle (+12)
    u32 rec = 0x800EB5C0u + 16u * (u32)(s32)(s8)g_cur_slot;
    w->flags_hi |= flags_hi::Busy;
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        mem_w32(rec, 0);
        mem_wf32(rec + 8, vec_xz_dist_angle(&w->pos, &o->pos, nullptr));
        s32 target = move_walk_target(w, o);
        mem_w32(rec + 12, (u32)target);
        s32 turn = angle_diff(target, w->facing);
        w->state_step = (s16)(w->state_step + 1);
        w->turn_step = RV_DIV(turn, (s32)w->anim_frames_left);
    }
        [[fallthrough]];
    case 1:
        if (!(w->state_flags & 0x40)) {
            keep_in_bounds_pair(w, o, 1.0f, 2);
            w->facing = angle_add(w->facing, w->turn_step);
            o->facing = angle_add(w->facing, 2048);
            Vec3 offset = {mem_f32(rec), mem_f32(rec + 4), mem_f32(rec + 8)};
            Vec3 at = {0.0f, 0.0f, 0.0f};
            point_at_offset(&w->pos, &offset, w->facing, &at);
            at.y = 0.0f;
            Vec3 delta;
            vec_sub(&o->pos, &at, &delta);
            wrestler_translate(o, &delta);
        }
        if (w->anim_frame == (s16)w->anim_player[16] && (o->flags_lo & flags_lo::MoveReversal)) {  // reversal
            wrestler_set_anim(w, move_anim_id(o, 1), 1);
            wrestler_set_state(w, state::MoveDefender);  // 0x4A receive move
            w->pair_other = (s8)g_cur_opp_slot;
            w->state_flags |= 8;
            return;
        }
        if (w->anim_frames_left > 0)
            return;
        // The follow-up move: the set is move_slot (+0x384, read with lb), the number move_params[27]
        // (+0x3A7, read with lb) + 239.
        wrestler_start_move(w, w->move_slot, (s16)((s8)w->move_params[27] + 239));
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 2: {
        s32 dist_angle[4];  // dx, distance, dz (f32 bits), the angle (s32)
        vec_xz_dist_angle(&w->pos, &o->pos, dist_angle);
        f32 distance;
        std::memcpy(&distance, &dist_angle[1], 4);
        mem_wf32(rec + 8, distance);
        mem_w32(rec, 0);
        mem_w32(rec + 4, 0);
        mem_w32(rec + 12, (u32)angle_diff(dist_angle[3], w->facing));
        move_walk_step(w, o);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 3: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, move_anim_id(w, 0), 0);
        if ((w->move & 0x1000) && !(w->state_flags & 0x40)) {  // to the corner, carrying the other
            s32 angle = aim_at_corner(w, w->dir);
            if (w->move & 0x20000)
                angle = angle_add(angle, 2048);
            wrestler_turn_toward(w, angle, 22, 0);
            o->facing = angle_add(w->facing, 2048);
            s32 hold_angle = angle_add(w->facing, mem_s32(rec + 12));
            Vec3 offset = {mem_f32(rec), mem_f32(rec + 4), mem_f32(rec + 8)};
            Vec3 at = {0.0f, 0.0f, 0.0f};
            point_at_offset(&w->pos, &offset, hold_angle, &at);
            at.y = 0.0f;
            Vec3 delta;
            vec_sub(&o->pos, &at, &delta);
            wrestler_translate(o, &delta);
        }
        move_walk_step(w, o);
        if (w->move & 0x1000) {
            if (!(w->move & 0x40000)) {
                s16 corner = (s16)nearest_corner(w, nullptr, 1);  // the corner w is at, or -1
                if (corner != ring_corner::None && corner == w->dir)
                    w->state_flags |= 1;
            }
            if (!(w->state_flags & 0x40))
                keep_in_bounds_pair(w, o, 1.0f, 2);
        } else {
            u16 blocked = keep_in_bounds_pair(w, o, 1.0f, 2);
            // u16 per side at 0x800E3CD0: the d-pad bit of the wall ahead
            if (blocked && (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir) & blocked))
                w->state_flags |= 1;
        }
        if (w->state_flags & 1) {
            w->state_flags |= 2;
            wrestler_set_anim(w, move_anim_id(w, 2), 3);
            move_use_count(w);
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    }
    case 4:
        if (w->anim_player[12] != 1)
            pair_follow(w, o, nullptr, 4.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_lo &= ~flags_lo::PairLeader;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}

// N64 0x800D1B5C: where a carrying walk heads, and its angle; sets w's dir to the side, or both wrestlers'
// dir to the corner.
// No Mercy: move_walk_target (0x80129B10).
// - The move flags are w->move itself; no anim 16847 case.
// - The side's angle is returned unturned while dir is turned (as No Mercy).
// - The blocking tests are flags_lo 0x40 (in the ring) and 0x100000 (running); the corner angle comes
//   from aim_at_corner.
// By move:
// - Moves without 0x1000: the side ahead (side_point), turned round with 0x20000; returns the side's
//   angle (0x800E3C90).
// - With 0x1000 a corner: the one whose angle (0x800E3CB0) is nearest the facing, turned round with
//   0x20000, past corners another wrestler blocks (slumped there, state 0x14; in the ring whipped there,
//   state 0x0C with run_flags 0x08; running with run_flags 0x20 and 0x08); returns aim_at_corner's
//   angle, turned round with 0x20000.
s32 move_walk_target(Wrestler *w, Wrestler *o) {
    if (!(w->move & 0x1000)) {
        Vec3 point;  // side_point's out point (not read here)
        s32 side = side_point(&w->pos, w->facing, &point);
        if (w->move & 0x20000)
            w->dir = (s16)((side + 2) & 3);
        else
            w->dir = (s16)side;
        return mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)(s16)side);  // the side's angle
    }
    u32 blocked = 0;
    for (s16 i = 0; i < 4; i++) {
        if (i == (s8)w->slot || i == (s8)o->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        s16 other_state = other->state;
        if (other_state == state::SlumpedInCorner)  // 0x14 corner slump
            blocked |= (u32)1 << (other->dir & 31);
        if (!(other->flags_lo & flags_lo::InRing))  // in the ring
            continue;
        // 0x0C whip runner, to the corner
        if (other_state == state::IrishWhipRunner && (other->run_flags & run_flags::ToCorner))
            blocked |= (u32)1 << (other->dir & 31);
        if (!(other->flags_lo & flags_lo::Running))  // running
            continue;
        if ((other->run_flags & run_flags::Whipped) && (other->run_flags & run_flags::ToCorner))
            blocked |= (u32)1 << (other->dir & 31);
    }
    s32 best_diff = 2048;
    // ? The original leaves the corner (s1) unset before the loop; abs(angle_diff) <= 2048 sets it on
    // the first pass.
    s32 corner = 0;
    for (s16 i = 0; i < 4; i++) {
        // s32 per corner at 0x800E3CB0 (No Mercy's A_CORNER_OUT_ANGLES by the counterpart)
        s32 diff = abs_i(angle_diff(mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)i), w->facing));
        if (!(best_diff < diff)) {
            best_diff = diff;
            corner = i;
        }
    }
    if (w->move & 0x20000)
        corner = (corner + 2) & 3;
    u32 blocked_mask = blocked & 0xFF;
    if ((blocked_mask >> (corner & 31)) & 1) {
        corner = (corner + 1) & 3;
        if ((blocked_mask >> corner) & 1) {
            corner = (corner - 2) & 3;
            if ((blocked_mask >> corner) & 1)
                corner = (corner - 1) & 3;
        }
    }
    w->dir = (s16)corner;
    o->dir = (s16)corner;
    s32 angle = aim_at_corner(w, (s16)corner);
    if (w->move & 0x20000)
        angle = angle_add(angle, 2048);
    return angle;
}

// N64 0x800D1EA8: one step of the carrying walk, both moved by the same step: toward the corner
// (aim_at_corner, move 0x1000) or along the side's angle (0x800E3C90); walk speed class 2 with
// move 0x10000, else 0.
// No Mercy: move_walk_step (0x80129E30). The speed classes are 2 / 0 (No Mercy 8 / 2); the corner angle
// is aim_at_corner's; walk_speed is given the step as its out pointer.
void move_walk_step(Wrestler *w, Wrestler *o) {
    Vec3 step = {0.0f, 0.0f, 0.0f};  // y left unset by the original (wrestler_translate reads x and z)
    // ? The original passes &step as walk_speed's a1 (an out Vec3: it writes x and z when non-null);
    // vec_from_angle overwrites both right after, so 0 is passed here (the declaration takes s32).
    f32 speed = walk_speed(w, 0, (s32)((((u32)w->move >> 16) & 1) << 1));
    s32 angle;
    if (w->move & 0x1000)
        angle = aim_at_corner(w, w->dir);
    else
        angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);  // the side's angle
    vec_from_angle(angle, speed, &step);
    wrestler_translate(w, &step);
    wrestler_translate(o, &step);
}

// N64 0x800D23B4: a grapple reach from the floor; 1 when an animation started.
// No Mercy: grapple_timer (0x80128770). Not the same function: nothing of the lock-up clock; the
// pairing by call graph is wrong (the caller, input_a, starts state 0x44 when this returns 1).
// - `rec` is an N64 address: the distance / angle record at 0x800F9B08 (f32 distance +4, s32 angle +12).
// - w on the floor (flags_lo 0x100) reaching into the ring (floor_reach_into_ring with the angle at
//   rec + 12) within 200: plays 3746 and clears grapple_flags.
// - Else at an opponent on the apron (flags_lo 0x80) within 150: plays 3716.
u8 grapple_floor_reach(Wrestler *w, Wrestler *o, u32 rec) {
    if (!(w->flags_lo & flags_lo::OnFloor))  // on the floor
        return 0;
    if (floor_reach_into_ring(w, o, mem_s32(rec + 12)) && (f64)mem_f32(rec + 4) < 200.0) {
        wrestler_set_anim(w, 3746, 3);
        w->grapple_flags = 0;
        return 1;
    }
    if (!(o->flags_lo & flags_lo::OnApron))  // on the apron
        return 0;
    if ((f64)mem_f32(rec + 4) < 150.0) {
        wrestler_set_anim(w, 3716, 3);
        return 1;
    }
    return 0;
}

// N64 0x800D2600: wrestler_push_apart(w, amount, 0, slot, 1): a slide that ignores the wrestler in
// `slot` (the one being carried or held). Returns push_apart's result as a signed byte.
// No Mercy: wrestler_slide_with (0x8012C044). The arguments are in Revenge's order (no second record:
// the scale second, the direction mask 0 third, the slot fourth).
s8 wrestler_slide_with(Wrestler *w, s8 slot, f32 amount) {
    return wrestler_push_apart(w, amount, 0, slot, 1);
}

// N64 0x800D2BAC: keep_in_bounds for w with `o`, which gets the same push: no second wrestler, no animation player,
// no points, mask 0, the given joints, apply 1. Returns keep_in_bounds's result.
// No Mercy: keep_in_bounds_pair (0x8012C974). No `other2` parameter: the scale comes in a2 (moved to a3
// through f0) and keep_in_bounds gets a2 = 0; the joints word is the fourth argument.
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *o, f32 scale, s32 joints) {
    return keep_in_bounds(w, o, nullptr, scale, nullptr, 0, 0, 0, (u32)joints, 1);
}

// N64 0x800D2BEC: keep_in_bounds for w with its pair, which gets the same push,
// stopping on w's animation player (+0x368): all arguments passed through, no points, apply 1.
// No Mercy: pair_follow (0x8012C9B0). No difference found.
u32 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, w->anim_player, 0, 0, mask, joints, 1);
}

// N64 0x800D2C2C: keep_in_bounds with a point: (w, other, other2, scale, no animation player, no pts3,
// pt, mask 0, joints, apply 1).
// No Mercy: keep_in_bounds_with_point (0x8012C9F4). No difference found (the point is passed as the
// u32 keep_in_bounds's declaration takes).
u32 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 pt, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, 0, pt, 0, joints, 1);
}

// N64 0x800D6E78: carrying: w walks by the d-pad (diagonals x 0.707106781), the carried wrestler is moved
// by the same step, A / B turn both.
// No Mercy: carry_walk (0x80125748).
// - walk_speed is called (w, 0, 3); the push-apart call is wrestler_slide_with (w, carried's slot
//   byte, 4.0).
// - The moves are wrestler_translate inlined and the carried's step is computed in place (no vec_sub).
// - keep_in_bounds_pair takes no other2.
// In order:
// - d-pad held (0xF00): step = walk_speed on the held directions; not a pure axis: both x 0.707106781;
//   w moved by the step
// - w pushed off the others except the carried (4.0), kept in bounds (1.0, 0, 2)
// - the carried moved by what w actually moved, then kept in bounds (1.0, 2), w getting the same push
// - A (0x8000) turns +0x22, B (0x4000) turns -34, both wrestlers
void carry_walk(Wrestler *w, Wrestler *carried, u16 buttons) {
    Vec3 start = w->pos;
    s32 start_facing = w->facing;  // copied with pos (sp+0x2C); never read
    (void)start_facing;
    Vec3 delta = {0.0f, 0.0f, 0.0f};  // the asm zeros only x and z (y is never read)
    if (buttons & btn::DPad) {  // any d-pad direction
        delta.x = 0.0f;
        delta.z = 0.0f;
        f32 speed = walk_speed(w, 0, 3);
        if (buttons & btn::DUp)  // up
            delta.z = speed;
        if (buttons & btn::DRight)  // right
            delta.x = speed;
        if (buttons & btn::DDown)  // down
            delta.z = -speed;
        if (buttons & btn::DLeft)  // left
            delta.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {  // diagonal
            delta.x = (f32)((f64)delta.x * 0.707106781);
            delta.z = (f32)((f64)delta.z * 0.707106781);
        }
        // Inlined on the N64: the same code as wrestler_translate (0x800D6360): pos and joints 1..19 of
        // both joint arrays (+0x5C, +0x1CC) moved by x / z.
        wrestler_translate(w, &delta);
    }
    wrestler_slide_with(w, (s8)carried->slot, 4.0f);
    keep_in_bounds_self(w, 1.0f, 0, 2);
    delta.x = w->pos.x - start.x;
    delta.z = w->pos.z - start.z;
    // Inlined on the N64: wrestler_translate (0x800D6360) code, on the carried.
    wrestler_translate(carried, &delta);
    keep_in_bounds_pair(carried, w, 1.0f, 2);
    s32 turn = (buttons & btn::A) ? 0x22 : 0;  // A
    if (buttons & btn::B)  // B
        turn -= 34;
    w->facing = angle_add(w->facing, turn);
    carried->facing = angle_add(carried->facing, turn);
}

// N64 0x800E2500: a move that throws an object (the animation player's byte 12: 1 type 12, else 11)
// spawns it at the player's frame byte 13: 20 ahead of joint 4 (+0x9C) along w's facing, at the mean
// height of the two wrestlers' joint 5 (+0xAC), flying at the other. Returns 1 when it spawned one.
// No Mercy: object_spawn_for_move (0x8014291C).
// - The object is a 48-byte record at 0x800F98E0 with byte fields (+0 / +1 type 12 or 11, +2 = -1,
//   +3 = 2 or 4) where No Mercy writes words (32 / 31, flags 1 / 2).
// - The wrestler's object index is the byte array 0x800F99A0[slot] (No Mercy w->held_obj).
// - The flight uses vec_xz_dist_angle (out[1] distance, out[3] angle) where No Mercy uses
//   segment_distance.
// - The cleared byte is 0x8007E010 + 92 * slot (No Mercy 140 stride).
// In order:
// - mode non-zero, no object kind, or not the spawn frame: 0
// - a free object slot (s8, -1: 0); 0x800F99A0[w->slot] = obj_slot
// - type / kind bytes; position from point_at_offset and the mean joint-5 height
// - angle, forward speed (dist * 4/33), -(dist * 0.01), climb ((o.y - w.y) / 30), +0x2C = 0
s32 object_spawn_for_move(Wrestler *w, Wrestler *other, s16 mode) {
    if (mode != 0)
        return 0;
    if (w->anim_player[12] == 0)
        return 0;
    if (w->anim_frame != (s16)w->anim_player[13])
        return 0;
    s8 obj_slot = object_free_slot();
    if (obj_slot == -1)
        return 0;
    // The wrestler's held-object index, a byte per slot (weapons.md); w's slot read as a signed byte.
    mem_w8(A_HELD_OBJECT + (u32)(s32)(s8)w->slot, (u8)obj_slot);
    u32 obj = A_OBJECTS + 48u * (u32)(s32)obj_slot;  // weapon object records (weapons.md), 48 bytes
    u8 kind;
    if (w->anim_player[12] == 1) {
        mem_w8(obj, 12);
        kind = 2;
    } else {
        mem_w8(obj, 11);
        kind = 4;
    }
    mem_w8(obj + 3, kind);
    mem_w8(obj + 2, 0xFF);
    mem_w8(obj + 1, mem_u8(obj));
    Vec3 offset, at;
    offset.x = 0.0f;
    offset.y = 0.0f;  // not written by the asm (sp+0x14); point_at_offset (0x800D3E40) reads only x (+0) and z (+8)
    offset.z = 20.0f;
    point_at_offset((const Vec3 *)&wf<f32>(w, 0x9C), &offset, w->facing, &at);
    mem_wf32(obj + 4, at.x);
    mem_wf32(obj + 0xC, at.z);
    mem_wf32(obj + 8, (f32)((f64)(w->joints[3].y + other->joints[3].y) * 0.5));
    // vec_xz_dist_angle's out: dx, xz distance, dz (f32), angle (s32, trunc.w.d stored as a word).
    struct {
        f32 dx;
        f32 dist;
        f32 dz;
        s32 angle;
    } dist_angle;
    vec_xz_dist_angle((Vec3 *)&wf<f32>(w, 0xAC), (Vec3 *)&wf<f32>(other, 0xAC), &dist_angle);
    mem_w32(obj + 0x1C, (u32)dist_angle.angle);
    mem_wf32(obj + 0x20, (f32)((f64)dist_angle.dist * 0.12121212121212122));
    mem_wf32(obj + 0x24, (f32)-((f64)dist_angle.dist * 0.01));
    f32 climb = (f32)((f64)(other->joints[3].y - w->joints[3].y) * 0.03333333333333333);
    mem_w32(obj + 0x2C, 0);
    mem_wf32(obj + 0x28, climb);
    mem_w8(A_OBJ_MODELS + 92u * (u32)(s32)obj_slot, 0);  // object model record byte 0 (No Mercy A_OBJ_MODELS)
    return 1;
}

// N64 0x8009F828: Handler of state 0x0B (Irish whip, attacker): a wrapper that runs the body,
// state_0B_irish_whip_attacker_body (0x800BCA10).
// No Mercy: state_0B_whip_attacker (0x8011A580). Revenge's handler is only a call to a separate body
// function; No Mercy's step logic lives in the body here.
void state_0B_irish_whip_attacker() {
    state_0B_irish_whip_attacker_body();
}

// N64 0x8009F844: Handler of state 0x0C (Irish whip, runner): a wrapper that runs the body,
// state_0C_irish_whip_runner_body (0x800BD45C).
// No Mercy: state_0C_whip_runner (0x8011AC94). Revenge's handler is only a call to a separate body
// function; the step logic lives in the body.
void state_0C_irish_whip_runner() {
    state_0C_irish_whip_runner_body();
}

// N64 0x8009F860: Handler of state 0x0D: a wrapper that runs state_0D_ropes_lockup_push_from_ring_attacker_body
// (0x800BE4E0), the same body state 0x0F runs.
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4). Revenge's handler is only a call to a separate body
// function, shared with state 0x0F; the step logic lives in the body.
void state_0D_ropes_lockup_push_from_ring_attacker() {
    state_0D_ropes_lockup_push_from_ring_attacker_body();
}

// N64 0x8009F87C: Handler of state 0x0E: a wrapper that runs state_0E_ropes_lockup_push_from_ring_defender_body
// (0x800BE908), the same body state 0x10 runs.
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8). Revenge's handler is only a call to a separate body
// function, shared with state 0x10; the step logic lives in the body.
void state_0E_ropes_lockup_push_from_ring_defender() {
    state_0E_ropes_lockup_push_from_ring_defender_body();
}

// N64 0x8009F898: Handler of state 0x0F: a wrapper that runs state_0D_ropes_lockup_push_from_ring_attacker_body
// (0x800BE4E0), the same body state 0x0D runs.
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4). Revenge's handler is only a call to a separate body
// function, shared with state 0x0D; the step logic lives in the body.
void state_0F_ropes_lockup_push_from_apron_attacker() {
    state_0D_ropes_lockup_push_from_ring_attacker_body();
}

// N64 0x8009F8B4: Handler of state 0x10: a wrapper that runs state_0E_ropes_lockup_push_from_ring_defender_body
// (0x800BE908), the same body state 0x0E runs.
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8). Revenge's handler is only a call to a separate body
// function, shared with state 0x0E; the step logic lives in the body.
void state_10_ropes_lockup_push_from_apron_defender() {
    state_0E_ropes_lockup_push_from_ring_defender_body();
}

// N64 0x800A339C: Handler of state 0x44 (grapple attempt): a wrapper that runs the body,
// state_44_grapple_attempt_body (0x800CEC10).
// No Mercy: state_50_grapple_attempt (0x80125900). Revenge's handler is only a call to a separate body
// function; the step logic lives in the body.
void state_44_grapple_attempt() {
    state_44_grapple_attempt_body();
}

// N64 0x800A37FC: Handler of state 0x4E (move follow-up, defender): a wrapper that runs the body,
// state_4E_move_follow_up_defender_body (0x800D1724).
// No Mercy: state_5A_move_follow_up_defender (0x801297E0). Revenge's handler is only a call to a separate
// body function; the step logic lives in the body.
void state_4E_move_follow_up_defender() {
    state_4E_move_follow_up_defender_body();
}

// N64 0x800A5278: Handler of state 0x73 (held from behind, defender): a wrapper that runs the body,
// state_73_rear_hold_defender_body (0x800C8A10).
// No Mercy: state_80_rear_held (0x8011A06C). Revenge's handler is only a call to a separate body
// function; the step logic lives in the body.
void state_73_rear_hold_defender() {
    state_73_rear_hold_defender_body();
}

// N64 0x800A5294: Handler of state 0x74 (carry, attacker): a wrapper that runs the body,
// state_74_carry_attacker_body (0x800C9014).
// No Mercy: state_81_carry (0x80125190). Revenge's handler is only a call to a separate body function;
// the step logic lives in the body.
void state_74_carry_attacker() {
    state_74_carry_attacker_body();
}

// N64 0x800A7D1C: selects generic move `move` for w: move_num = move, move_slot (+0x384) = w's own slot
// byte, and unpacks the move's 24-byte record from the table at 0x8007BD78
// into move_params (+0x38C).
// No Mercy: wrestler_set_generic_move (0x800EC880), which points w->move into its shared table and picks moves 107-111
// by the held object's form. Here it is a variant of wrestler_start_move (0x800A7C40) with a fixed table and
// the slot as the set byte.
void wrestler_set_generic_move(Wrestler *w, s32 move) {
    u8 slot = w->slot;
    w->move_num = (s16)move;
    w->move_slot = (s8)slot;  // sb at +0x384 (as wrestler_start_move, which reads it back with lb)
    // 0x8007BD78: 24-byte move records (0x40 past A_ANIM_RECORDS), indexed by the s16 move.
    move_record_unpack(w->move_params, A_GENERIC_MOVES + (u32)((s32)(s16)move * 24));
}

// N64 0x800BE4E0: the across-the-ropes push attacker (states 0x0D / 0x0F): the grab, a walk along the ropes
// pushing the opponent, then the hit at their end or the stop.
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4). What differs:
// - The d-pad word at 0x800FAF8E (per slot) is not written first (No Mercy copies ctx->held2 into it).
// - The anims are 4319 (state 0x0D) / 4335, + 8 with state_flags 0x01.
// - The walk speed is walk_speed(w, -, 5).
// - The reversal bit is the opponent's flags_lo 0x2000000 and clears state_flags 0x02.
// - Steps 3 and 4 are written out (No Mercy calls move_event): step 3 at the animation's end sets
//   statistics category 83 (move_stat_count), counts the use, and goes to 0x2B now; step 4 at the animation's end
//   calls wrestler_settle_pose; both then clear pair_slot and flags_lo 0x40000000.
// Steps:
// - Step 0: dir = the opponent's ring_zone (state 0x0D) or w's own; rope_push_steer sets state_flags 0x01;
//   the grab animation (mode 2), pair_scripted_place with no other; next step.
// - Step 1: pair_slide_step with the opponent; at the animation's end: a quarter turn (+1024 with
//   state_flags 0x01, else -1024), anim + 2 (mode 1), step_vec along the side of the d-pad word; next.
// - Step 2: both moved by step_vec; rope_push_end 1 sets state_flags 0x02, any other nonzero 0x04;
//   rope_push_blocked sets 0x04; 0x02: against the reversal bit becomes 0x04, else anim + 2 (mode 3) and
//   step 3; 0x04: anim + 4 (mode 3) and step 4.
void state_0D_ropes_lockup_push_from_ring_attacker_body() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        Wrestler *w = g_cur_wrestler;
        if (w->state == state::RopesLockupPushFromRingAttacker)  // 0x0D
            w->dir = g_cur_opponent->ring_zone;
        else
            w->dir = w->ring_zone;
        // 0x800FAF8E: u16 per slot, the d-pad word (No Mercy's 0x80159250); the slot read with lb.
        u32 dpad_word_at = A_DPAD_WORD + 2u * (u32)(s32)(s8)g_cur_slot;
        if ((u8)rope_push_steer(g_cur_wrestler, g_cur_opponent, dpad_word_at))
            g_cur_wrestler->state_flags |= 1;
        w = g_cur_wrestler;
        s32 anim = 4335;
        if (w->state == state::RopesLockupPushFromRingAttacker)  // 0x0D
            anim = 4319;
        if (w->state_flags & 1)
            anim += 8;
        wrestler_set_anim(w, (s16)anim, 2);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        pair_slide_step(g_cur_wrestler, g_cur_opponent);
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->facing = angle_add(w->facing, (w->state_flags & 1) ? 1024 : -1024);
        w = g_cur_wrestler;
        wrestler_set_anim(w, (s16)(w->anim_id + 2), 1);
        u32 dpad_word_at = A_DPAD_WORD + 2u * (u32)(s32)(s8)g_cur_slot;  // the d-pad word
        s16 side = (s16)dpad_to_side(mem_u16(dpad_word_at));
        f32 speed = walk_speed(g_cur_wrestler, nullptr, 5);
        // 0x800E3C90: s32 angle per side (No Mercy's A_SIDE_ANGLES).
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side), speed, &g_cur_wrestler->step_vec);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2: {
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        wrestler_translate(g_cur_opponent, &g_cur_wrestler->step_vec);
        u32 dpad_word_at = A_DPAD_WORD + 2u * (u32)(s32)(s8)g_cur_slot;  // the d-pad word
        s16 push_end = (s16)rope_push_end(g_cur_wrestler, g_cur_opponent, mem_u16(dpad_word_at));
        if (push_end != 0) {
            if (push_end == 1)
                g_cur_wrestler->state_flags |= 2;
            else
                g_cur_wrestler->state_flags |= 4;
        }
        if ((u8)rope_push_blocked(g_cur_wrestler, g_cur_opponent))
            g_cur_wrestler->state_flags |= 4;
        Wrestler *w = g_cur_wrestler;
        u16 flags = w->state_flags;
        if (flags & 2) {
            if (g_cur_opponent->flags_lo & flags_lo::LockupReversal) {  // the reversal bit (grapple_defender_input)
                w->state_flags = (u16)((flags & 0xFFFD) | 4);
            } else {
                wrestler_set_anim(w, (s16)(w->anim_id + 2), 3);
                g_cur_wrestler->state_step++;
                return;
            }
        }
        w = g_cur_wrestler;
        if (w->state_flags & 4) {
            wrestler_set_anim(w, (s16)(w->anim_id + 4), 3);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 2);
        }
        return;
    }
    case 3:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        move_stat_count(g_cur_wrestler, 83);
        move_use_count(g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        break;
    case 4:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        break;
    default:
        return;
    }
    // Steps 3 and 4 end here.
    g_cur_wrestler->pair_slot = -1;
    g_cur_wrestler->flags_lo &= ~flags_lo::PairLeader;
}

// N64 0x800C8A10: held from behind (the defender of the 0x72 / 0x73 pair, w here; the holder 0x72 is
// g_cur_opponent).
// No Mercy: state_80_rear_held (0x8011A06C). What differs:
// - The apron bit is the holder's grapple_flags 0x10 (No Mercy 0x20) and the case is reversed in step 0:
//   without it 4280 (mode 0) and step 2; with it the slide into place (pair_scripted_place with the
//   opponent) and 4262 (mode 2), not the holder's animation + 1.
// - Step 2 plays 4264 (apron) / 4282, not the holder's animation + 1; the escape time is escape_time
//   op 5, 1.5 times with the holder's grapple_flags 0x02.
// - Step 3: off the apron flags_hi 0x04004000; the holder's state_flags 0x04 sets flags_lo 0x10000000
//   and steps on (still kept in bounds).
// - Step 4: 4266 from the apron, else 4284 (holder 0x72 with state_flags 0x01) / 4286.
// - Step 5: flags_hi 0x10, keep_in_bounds_self and wrestler_to_recover (No Mercy's move_event).
// Steps:
// - Step 0: apron: slide into place, 4262, step 1 and on into it; else 4280 and step 2.
// - Step 1: pair_slide_step with no other; when done, the next step.
// - Step 2: at the animation's end: 4264 / 4282, the escape time, mash_count reset, next step.
// - Step 3: off the apron flags_hi 0x04004000; holder no longer 0x72: next step. Else its state_flags 0x04:
//   flags_lo 0x10000000 and next step; else when recover_tick runs out: with the stick pushed escape is put
//   back to 0 and the hold goes on, else it breaks out (the holder's state_flags 0x02); off the apron kept in
//   bounds against the holder.
// - Step 4: the end animation, next step, and on into step 5.
// - Step 5: flags_hi 0x10, kept in bounds, wrestler_to_recover.
void state_73_rear_hold_defender_body() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        if (!(g_cur_opponent->grapple_flags & grapple_flags::FromApron)) {  // the holder not on the apron
            wrestler_set_anim(g_cur_wrestler, 4280, 0);
            g_cur_wrestler->state_step = 2;
            return;
        }
        pair_scripted_place(g_cur_wrestler, g_cur_opponent);  // a1 still holds g_cur_opponent
        wrestler_set_anim(g_cur_wrestler, 4262, 2);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)pair_slide_step(g_cur_wrestler, nullptr) == 0)
            return;
        g_cur_wrestler->state_step++;
        return;
    case 2: {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_anim(g_cur_wrestler, (g_cur_opponent->grapple_flags & grapple_flags::FromApron) ? 4264 : 4282, 0);
        s16 escape_frames = escape_time(g_cur_wrestler, g_cur_opponent, 5);
        Wrestler *w = g_cur_wrestler;
        w->escape = escape_frames;
        if (g_cur_opponent->grapple_flags & grapple_flags::Strong)  // a strong grapple
            w->escape = (s16)(escape_frames + escape_frames / 2);
        mash_count(g_cur_wrestler, 0, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        if (!(g_cur_opponent->grapple_flags & grapple_flags::FromApron))
            g_cur_wrestler->flags_hi |= (flags_hi::Held | flags_hi::RearHold);
        if (g_cur_opponent->state != state::RearHoldAttacker) {  // the holder left 0x72
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_opponent->state_flags & 4) {
            g_cur_wrestler->flags_lo |= flags_lo::RunAgain;
            g_cur_wrestler->state_step++;
        } else if ((u8)recover_tick(g_cur_wrestler, g_cur_pressed)) {
            // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed, the stick).
            if (mem_s8(A_CUR_STICK_PUSHED) != 0)
                g_cur_wrestler->escape = 0;
            else
                g_cur_opponent->state_flags |= 2;
        }
        if (!(g_cur_opponent->grapple_flags & grapple_flags::FromApron))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 2);
        return;
    case 4: {
        Wrestler *o = g_cur_opponent;
        s32 anim;
        if (o->grapple_flags & grapple_flags::FromApron)
            anim = 4266;
        else if (o->state != state::RearHoldAttacker)  // 0x72
            anim = 4286;
        else
            anim = (o->state_flags & 1) ? 4284 : 4286;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    }
    case 5:
        g_cur_wrestler->flags_hi |= flags_hi::Busy;
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
        wrestler_to_recover(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800CD3F8: what the attempt that caught `defender` becomes, by where both stand.
// No Mercy: grapple_start_pair (0x80126EEC). What differs:
// - No ladder or cage cases.
// - The rear hold from the apron is only grapple_flags 0x40 (no slumped-defender case).
// - Floor to apron is 0x87 / 0x88 (grapple_flags 0x10000), floor to the ring 0x79 / 0x7A (0x20000, defender
//   flags_lo 0x40 only).
// - An attacker with flags_lo 0x09 can start only the two floor pairs here.
// - Strong vs strong (grapple_flags 0x40000) is 0x47 / 0x48.
// - The corner case needs the defender in 0x14 step 3 and does not test the apron bit.
// - The lock-up bit is 0x400, cleared and set again unless 0x40384.
// - The lock-up path (and the rear hold) copies grapple_flags to the defender without 0x02 and does not touch
//   its flags.
// Cases, in order:
// - Attacker on the apron (flags_lo 0x80, not 0x09) with grapple_flags 0x40: 0x72 / 0x73.
// - Attacker on the floor (flags_lo 0x100): defender on the apron (0x80): grapple_flags 0x10000, 0x87 / 0x88;
//   defender in the ring (0x40): grapple_flags 0x20000, 0x79 / 0x7A; the defender gets the attacker's grapple_flags.
// - Else, not flags_lo 0x09: grapple_flags 0x40000: 0x47 / 0x48. Else a defender in 0x14 step 3: grapple_flags
//   0x80 and dir copied; attacker on the apron 0x200, defender on the apron 0x100; 0x400 cleared, set
//   unless 0x40384; then with 0x40384 clear and 0x20 set: 0x8B / 0x8C, else 0x45 / 0x46.
void grapple_start_pair(Wrestler *attacker, Wrestler *defender) {
    if (!(attacker->flags_lo & flags_lo::Noncombatant) && (attacker->flags_lo & flags_lo::OnApron)) {  // on the apron
        if (attacker->grapple_flags & grapple_flags::Rear) {
            // 0x72 / 0x73
            wrestler_pair_set_state_move(attacker, state::RearHoldAttacker, defender, state::RearHoldDefender);
            defender->grapple_flags = attacker->grapple_flags & ~grapple_flags::Strong;
            return;
        }
    }
    if ((attacker->flags_lo & flags_lo::OnFloor) && (defender->flags_lo & flags_lo::OnApron)) {  // floor to apron
        attacker->grapple_flags |= grapple_flags::FloorToApron;
        // 0x87 / 0x88
        wrestler_pair_set_state_move(attacker, state::GrappleFromFloorToApronAttacker, defender, state::GrappleFromFloorToApronDefender);
        defender->grapple_flags = attacker->grapple_flags;
        return;
    }
    if ((attacker->flags_lo & flags_lo::OnFloor) && (defender->flags_lo & flags_lo::InRing)) {  // floor to the ring
        attacker->grapple_flags |= grapple_flags::FloorToRing;
        // 0x79 / 0x7A
        wrestler_pair_set_state_move(attacker, state::GrappleFromFloorAttacker, defender, state::GrappleFromFloorDefender);
        defender->grapple_flags = attacker->grapple_flags;
        return;
    }
    if (attacker->flags_lo & flags_lo::Noncombatant)
        return;
    if (attacker->grapple_flags & grapple_flags::LockupStruggle) {  // strong vs strong
        // 0x47 / 0x48
        wrestler_pair_set_state_move(attacker, state::LockupStruggleAttacker, defender, state::LockupStruggleDefender);
        return;
    }
    if (defender->state == state::SlumpedInCorner && defender->state_step == 3) {  // 0x14 corner slump, step 3
        attacker->grapple_flags |= grapple_flags::CornerSlumped;
        attacker->dir = defender->dir;
    }
    if (attacker->flags_lo & flags_lo::OnApron)
        attacker->grapple_flags |= grapple_flags::AttackerOnApron;
    if (defender->flags_lo & flags_lo::OnApron)
        attacker->grapple_flags |= grapple_flags::DefenderOnApron;
    u32 flags = attacker->grapple_flags & ~grapple_flags::Lockup;
    attacker->grapple_flags = flags;
    if (!(flags & (grapple_flags::Grab | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes | grapple_flags::LockupStruggle))) {
        flags |= grapple_flags::Lockup;
        attacker->grapple_flags = flags;
        // ? the second 0x40384 test can never be true (0x400 is not in it); kept as the asm does it.
        if (!(flags & (grapple_flags::Grab | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes | grapple_flags::LockupStruggle)) &&
            (flags & grapple_flags::Running)) {
            // 0x8B / 0x8C
            wrestler_pair_set_state_move(attacker, state::RunningGrappleAttacker, defender, state::RunningGrappleDefender);
            return;
        }
    }
    // 0x45 / 0x46, the lock-up
    wrestler_pair_set_state_move(attacker, state::LockupAttacker, defender, state::LockupDefender);
    defender->grapple_flags = attacker->grapple_flags & ~grapple_flags::Strong;
}

// N64 0x800CE2C8: one frame of the double-team slide: step_vec and turn_step for 10 frames (count_timer),
// kept in bounds; after that the facing and position are set from the 16-byte placement record `rec`
// (offset x, y, z and facing; per slot at 0x800F9B18) around `victim_rec` (the victim's record there),
// turned by o's facing. Returns 0 while sliding, 1 once placed.
// No Mercy: double_team_slide (0x8012A308). What differs:
// - Takes the records and the two placement records as arguments (rec_a, rec_d and the points are in the
//   context there).
// - The counter is count_timer (+0x16).
// - The end writes point_at_offset straight into w->pos (x and z) with no correction translate; the
//   facing comes from rec +0x0C.
u8 double_team_slide(Wrestler *w, Wrestler *o, Wrestler *other2, u32 rec, u32 victim_rec) {
    if ((s16)w->count_timer < 10) {  // read with lh
        wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        keep_in_bounds_with_point(w, o, other2, 4.0f, victim_rec, 0xFFFFE);
        w->count_timer = (u16)(w->count_timer + 1);
        return 0;
    }
    w->facing = mem_s32(rec + 0xC);
    // The two points live in RDRAM (0x800F9B18 table): copied to host temporaries for point_at_offset,
    // which reads only their x and z.
    Vec3 origin = {mem_f32(victim_rec), mem_f32(victim_rec + 4), mem_f32(victim_rec + 8)};
    Vec3 offset = {mem_f32(rec), mem_f32(rec + 4), mem_f32(rec + 8)};
    point_at_offset(&origin, &offset, o->facing, &w->pos);
    return 1;
}

// N64 0x800CEC10: the grapple attempt (body of Revenge's state 0x44; No Mercy's 0x50).
// No Mercy: state_50_grapple_attempt (0x80125900). By step:
// - Steps 0-2: the history cleared is two per-slot words (0x800FADBE, the A-hold count, and 0x800FAF8E,
//   the d-pad word); grapple_flags is 0x01 from flags_lo 0x80000; there is no aux_timer; the taunt slide is
//   flags_hi 0x200 with the apron mark flags_hi 0x08000000 and 4237; walk_step gets 0x800F9B0C's word;
//   the turn (341) sets flags_hi 0x01 on arrival; then the held d-pad is or-ed into the d-pad word, and
//   A held counts up to 8 frames (then grapple_flags 0x02, strong); otherwise the step moves on at once; each
//   way flags_lo 0x10000000. No press-kind / double team / B strike.
// - Step 3: weapon_release, grapple_attempt_start_anim with the d-pad word and 0x800F9B14.
// - Step 4: turn 22 unless grapple_flags 0x14 or past anim_player[9]; the target is 0x800CE748; off the apron
//   keep_in_bounds_self (1.0, not during 3746) then wrestler_slide 2.0 (bounds before slide);
//   wrestler_to_recover; no running step 5.
// - Step 5 plays 3772 and moves on.
// - Step 6 at the animation's end applies generic move 1 (wrestler_set_generic_move, apply_damage),
//   anim_end_apply, wrestler_settle_pose.
// - Step 7: 3718, grapple_flags 0x408 (0x40B with flags_lo 0x80000); step 8: 3719 (mode 1), grapple_flags 0x420;
//   both to step 4.
void state_44_grapple_attempt_body() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        u32 slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
        // ? 0x800FADBE: s16 per slot (the A-hold count here; grapple_attempt_resolve reads it).
        mem_w16(A_HELD_FRAMES_A + slot_offset, 0);
        // 0x800FAF8E: u16 per slot, the d-pad word.
        mem_w16(A_DPAD_WORD + slot_offset, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    }
    case 1: {
        Wrestler *w = g_cur_wrestler;
        w->grapple_flags = 0;
        if (w->flags_lo & flags_lo::FinisherMode)  // ? finisher mode (No Mercy's meter_flags bit)
            w->grapple_flags = grapple_flags::FinisherMode;
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    }
    case 2: {
        Wrestler *w = g_cur_wrestler;
        if (w->flags_hi & flags_hi::FromTaunt) {  // the taunt slide (No Mercy's pose_flags FromTaunt)
            if (w->flags_lo & flags_lo::OnApron)  // on the apron
                w->flags_hi |= flags_hi::ApronLine;
            wrestler_slide(g_cur_wrestler, 4.0f);
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
            w = g_cur_wrestler;
            if (w->anim_frames_left <= 0) {
                w->flags_hi &= ~flags_hi::FromTaunt;
                if (w->flags_hi & flags_hi::ApronLine) {
                    apron_line_pos(w);
                    wrestler_set_anim(g_cur_wrestler, 4237, 2);
                    return;
                }
            }
        }
        w = g_cur_wrestler;
        if (!(w->flags_hi & flags_hi::FromTaunt)) {
            // 0x800F9B0C: its word passed as walk_step's fifth argument (lwc1 / swc1: the bits).
            walk_step(w, g_cur_opponent, g_cur_buttons, 0, (s32)mem_u32(A_OPP_DISTANCE));
            w = g_cur_wrestler;
            if (!(w->flags_lo & flags_lo::OnApron))  // not on the apron
                // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
                wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_hi::FaceOpponent << 32);
        }
        u32 slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
        u16 buttons = g_cur_buttons;
        // held d-pad
        mem_w16(A_DPAD_WORD + slot_offset, (u16)(mem_u16(A_DPAD_WORD + slot_offset) | (buttons & btn::DPad)));
        if (buttons & btn::A) {  // A held
            u16 held_frames = (u16)(mem_u16(A_HELD_FRAMES_A + slot_offset) + 1);
            mem_w16(A_HELD_FRAMES_A + slot_offset, held_frames);
            if ((s16)held_frames < 8)
                return;
            w = g_cur_wrestler;
            w->grapple_flags |= grapple_flags::Strong;  // strong
            w->state_step++;
        } else {
            w = g_cur_wrestler;
            w->state_step++;
        }
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    case 3: {
        weapon_release(g_cur_wrestler);
        u32 slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
        grapple_attempt_start_anim(g_cur_wrestler, g_cur_opponent, mem_u16(A_DPAD_WORD + slot_offset),
                                   mem_s32(A_FACING_TO_OPPONENT));
        g_cur_wrestler->state_step++;
        return;
    }
    case 4: {
        Wrestler *w = g_cur_wrestler;
        // anim_player[9] (+0x371, lbu): the last frame of the hit window.
        if (!(w->grapple_flags & (grapple_flags::Grab | grapple_flags::FromApron)) && !((s32)w->anim_player[9] < (s32)w->anim_frame)) {
            wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 22, 0);
            w = g_cur_wrestler;
        }
        s8 target = grapple_attempt_target(w);  // No Mercy's grapple_attempt_target
        if (target != -1) {
            // The original does not check the slot.
            if ((u32)(s32)target >= 4) RV_UNDECOMPILED("grapple target slot out of range");
            if ((u8)grapple_attempt_resolve(g_cur_wrestler, &g_wrestlers[target]))
                return;
        }
        w = g_cur_wrestler;
        if (!(w->flags_lo & flags_lo::OnApron)) {  // not on the apron
            if (w->anim_id != 3746)  // the reach from the floor
                keep_in_bounds_self(w, 1.0f, 0, 2);
            wrestler_slide(g_cur_wrestler, 2.0f);
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    case 5:
        wrestler_set_anim(g_cur_wrestler, 3772, 3);
        g_cur_wrestler->state_step++;
        return;
    case 6:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 1);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    case 7: {
        wrestler_set_anim(g_cur_wrestler, 3718, 3);
        Wrestler *w = g_cur_wrestler;
        w->grapple_flags = grapple_flags::FromCrouch | grapple_flags::Lockup;  // 0x408
        if (w->flags_lo & flags_lo::FinisherMode)
            w->grapple_flags = grapple_flags::FinisherMode | grapple_flags::Strong | grapple_flags::FromCrouch | grapple_flags::Lockup;  // 0x40B
        g_cur_wrestler->state_step = 4;
        return;
    }
    case 8: {
        wrestler_set_anim(g_cur_wrestler, 3719, 1);
        Wrestler *w = g_cur_wrestler;
        w->grapple_flags = grapple_flags::Running | grapple_flags::Lockup;  // 0x420
        w->state_step = 4;
        return;
    }
    default:
        return;
    }
}

// N64 0x800A33B8: handler of state 0x45; only calls its body, state_45_lockup_attacker_body.
// No Mercy: state_51_grapple_attacker (0x80127390).
void state_45_lockup_attacker() {
    state_45_lockup_attacker_body();
}

// N64 0x800A33D4: handler of state 0x46; only calls its body, state_46_lockup_defender_body.
// No Mercy: state_52_grapple_defender (0x801278C4).
void state_46_lockup_defender() {
    state_46_lockup_defender_body();
}

// N64 0x800A33F0: handler of state 0x47; only calls its body, state_47_lockup_struggle_attacker_body.
void state_47_lockup_struggle_attacker() {
    state_47_lockup_struggle_attacker_body();
}

// N64 0x800A340C: handler of state 0x48: only calls its body.
void state_48_lockup_struggle_defender() {
    state_48_lockup_struggle_defender_body();
}

// N64 0x800A3428: handler of state 0x49 (attack move): the attacker's side of a paired move.
// - Unless its own grapple_flags has a 0x380 bit, the pair follows the opponent (scale 4.0).
// - Reversal: while the opponent's flags_lo lacks 0x800000, at anim_frame == anim_player[16] with the
//   opponent's flags_lo 0x1000000 set, it sets its own flags_lo 0x800000, takes the opponent's move
//   animation 1, goes to 0x4A receive_move and points pair_other at the opponent.
// - Otherwise: the hit lands at anim_frames_left == 1, objects and the texture stamp are handled every frame,
//   and at the animation's end the move is counted and, unless move_chain_check keeps it going, the pair is
//   released and the state goes to 0x2B.
// No Mercy: state_55_move_attacker (0x800E8F1C).
void state_49_move_attacker() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o;
    // The asm reloads g_cur_wrestler / g_cur_opponent after every call; the callees do not change them.
    if ((w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)) == 0)
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    o = g_cur_opponent;
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (!(o->flags_lo & flags_lo::ReversalPlayed) && w->anim_frame == (s32)w->anim_player[16] &&  // +0x378
        (o->flags_lo & flags_lo::MoveReversal)) {
        w->flags_lo |= flags_lo::ReversalPlayed;
        s16 anim = move_anim_id(o, 1);  // the opponent's record (a0 still holds it)
        wrestler_set_anim(w, anim, 1);
        wrestler_set_state(w, state::MoveDefender);
        w->pair_other = (s8)g_cur_opp_slot;
        return;
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left == 1)
        apply_damage(w, w, g_cur_opponent);
    object_spawn_for_move(w, g_cur_opponent, 0);
    move_texture_stamp(w, g_cur_opponent);
    if (w->anim_frames_left > 0)
        return;
    move_use_count(w);
    if (move_chain_check(w, g_cur_opponent) != 0)
        return;
    w->pair_slot = -1;
    w->flags_lo &= (u32)~flags_lo::PairLeader;  // drop the grapple lead (flags_hi half of the mask is all ones)
    anim_end_apply(w);
    wrestler_set_state_now(w, state::SettleAfterAnimation);
}

// N64 0x800A3610: handler of state 0x4A (receive move): the defender's side of a paired move.
// - Unless the opponent's grapple_flags has a 0x380 bit, the pair follows the opponent (scale 4.0).
// - Reversal: when the opponent's flags_lo has 0x800000, it clears the opponent's grapple lead and
//   pair_slot, takes the lead itself (flags_lo 0x40000000, pair_slot = the opponent), copies the
//   opponent's grapple_flags, takes its own move animation 0, goes to 0x49 attack_move and calls
//   move_stat_count(w, 0).
// - Otherwise at the animation's end: anim_end_apply, wrestler_settle_pose, then, unless anim_id is
//   0x16B7 or 0x16B9, move_aftermath_check(opponent, w, 2).
// No Mercy: state_56_move_defender (0x800E9174).
void state_4A_move_defender() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    if ((o->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)) == 0)
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
    o = g_cur_opponent;
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (o->flags_lo & flags_lo::ReversalPlayed) {
        w = g_cur_wrestler;
        o->flags_lo &= (u32)~flags_lo::PairLeader;  // flags_hi half of the mask is all ones
        w->flags_lo |= flags_lo::PairLeader;  // flags_hi half of the mask is 0
        o->pair_slot = -1;
        w->pair_slot = (s8)g_cur_opp_slot;
        w->grapple_flags = o->grapple_flags;
        s16 anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 1);
        wrestler_set_state(w, state::MoveAttacker);
        move_stat_count(w, 0);
        return;
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    anim_end_apply(w);
    wrestler_settle_pose(w);
    w = g_cur_wrestler;
    if (w->anim_id != 0x16B7 && w->anim_id != 0x16B9)
        move_aftermath_check(g_cur_opponent, w, 2);
}

// N64 0x800A37A8: handler of state 0x4B (strike combo): only calls its body.
void state_4B_strike_exchange_attacker() {
    state_4B_strike_exchange_attacker_body();
}

// N64 0x800A37C4: handler of state 0x4C (strike combo received): only calls its body.
void state_4C_strike_exchange_defender() {
    state_4C_strike_exchange_defender_body();
}

// N64 0x800A3818: handler of state 0x4F (catch runner): the catcher's side of a move on a running
// opponent.
// - Step 0: starts move move_num + 1 for this slot, sets its animation 0 (mode 3), next step.
// - Step 1: the pair follows the opponent (scale 2.0); at the animation's end the hit lands, the move is
//   counted and, unless move_chain_check keeps it going, pair_slot is cleared, the state goes to 0x2B now,
//   the frame is applied and the grapple lead dropped.
// No Mercy: state_5B_counter_runner (0x800E93D8).
void state_4F_catch_whipped_runner_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        wrestler_start_move(w, (s8)g_cur_slot, (s16)(w->move_num + 1));
        w = g_cur_wrestler;
        s16 anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        move_use_count(w);
        if (move_chain_check(w, g_cur_opponent) != 0)
            return;
        w->pair_slot = -1;
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        anim_end_apply(w);
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // drop the grapple lead (flags_hi half of the mask is all ones)
        return;
    default:
        return;
    }
}

// N64 0x800A3970: handler of state 0x50 (caught runner): the runner's side of state 0x4F.
// - Step 0: takes the opponent's move animation 1 (mode 2), places the pair with pair_scripted_place,
//   next step, and runs step 1 in the same frame.
// - Step 1: pair_slide_step(w, null), the pair follows the opponent (scale 2.0); at the animation's end
//   anim_end_apply, wrestler_settle_pose, move_aftermath_check(opponent, w, 2).
// No Mercy: state_5C_runner_countered (0x800E9480).
void state_50_catch_whipped_runner_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 anim = move_anim_id(g_cur_opponent, 1);
        w = g_cur_wrestler;
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(w, g_cur_opponent);
        w->state_step = (s16)(w->state_step + 1);
    }
        // fall through
    case 1:
        w = g_cur_wrestler;
        pair_slide_step(w, nullptr);  // a1 = 0: only w slides (the callee null-checks a1)
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        return;
    default:
        return;
    }
}

// N64 0x800A3A74: handler of state 0x51 (combo move): the attacker's side of a combo move.
// - The pair follows the opponent (scale 4.0) every frame.
// - While the opponent's flags_lo lacks 0x800000, at anim_frame == anim_player[16] with the opponent's
//   flags_lo 0x1000000 set, it sets its own flags_lo 0x800000 and takes the opponent's move animation 1
//   (no state change here: state_52_chain_move_defender on the other side reacts to the bit).
// - The hit lands at anim_frames_left == 1; at the animation's end the move is counted and, unless
//   move_chain_check keeps it going, the pair is released and the state goes to 0x2B.
// No Mercy: state_5D_chain_move (0x800E9534).
void state_51_chain_move_attacker() {
    Wrestler *w = g_cur_wrestler;
    pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    Wrestler *o = g_cur_opponent;
    w = g_cur_wrestler;
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (!(o->flags_lo & flags_lo::ReversalPlayed) && w->anim_frame == (s32)w->anim_player[16] &&  // +0x378
        (o->flags_lo & flags_lo::MoveReversal)) {
        w->flags_lo |= flags_lo::ReversalPlayed;
        s16 anim = move_anim_id(o, 1);  // the opponent's record (a0 still holds it)
        wrestler_set_anim(w, anim, 1);
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left == 1)
        apply_damage(w, w, g_cur_opponent);
    if (w->anim_frames_left > 0)
        return;
    move_use_count(w);
    if (move_chain_check(w, g_cur_opponent) != 0)
        return;
    w->pair_slot = -1;
    w->flags_lo &= (u32)~flags_lo::PairLeader;  // drop the grapple lead (flags_hi half of the mask is all ones)
    anim_end_apply(w);
    wrestler_set_state_now(w, state::SettleAfterAnimation);
}

// N64 0x800A3BFC: handler of state 0x52 (combo received): the defender's side of a combo move.
// - The pair follows the opponent (scale 4.0) every frame.
// - When the opponent's flags_lo has 0x800000 (it reversed), the two swap: this wrestler takes its move
//   animation 0, goes to 0x51 combo_move with the grapple lead and pair_slot = the opponent; the opponent
//   goes to 0x52, loses the lead, pair_slot -1, pair_other = this slot.
// - At the animation's end: anim_end_apply, wrestler_settle_pose, move_aftermath_check(opponent, w, 2).
// No Mercy: state_5E_chain_move_defender (0x800E95E0).
void state_52_chain_move_defender() {
    Wrestler *w = g_cur_wrestler;
    pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (g_cur_opponent->flags_lo & flags_lo::ReversalPlayed) {
        w = g_cur_wrestler;
        s16 anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 1);
        wrestler_set_state(w, state::ChainMoveAttacker);
        wrestler_set_state(g_cur_opponent, state::ChainMoveDefender);
        w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        w->flags_lo |= flags_lo::PairLeader;  // flags_hi half of the mask is 0
        o->flags_lo &= (u32)~flags_lo::PairLeader;  // flags_hi half of the mask is all ones
        w->pair_slot = (s8)g_cur_opp_slot;
        o->pair_slot = -1;
        o->pair_other = (s8)g_cur_slot;
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    anim_end_apply(w);
    wrestler_settle_pose(w);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
}

// N64 0x800A3D74: handler of state 0x53 (carry move, attacker): the pair follows the opponent (scale
// 4.0), the hit lands at anim_frames_left == 1, and at the animation's end, unless move_chain_check keeps
// it going, the pair is released and the state goes to 0x2B. No move_use_count here.
// No Mercy: state_5F_carry_move (0x800E9680).
void state_53_carry_move_attacker() {
    Wrestler *w = g_cur_wrestler;
    pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    w = g_cur_wrestler;
    if (w->anim_frames_left == 1)
        apply_damage(w, w, g_cur_opponent);
    if (w->anim_frames_left > 0)
        return;
    if (move_chain_check(w, g_cur_opponent) != 0)
        return;
    w->pair_slot = -1;
    w->flags_lo &= (u32)~flags_lo::PairLeader;  // drop the grapple lead (flags_hi half of the mask is all ones)
    anim_end_apply(w);
    wrestler_set_state_now(w, state::SettleAfterAnimation);
}

// N64 0x800A3E54: chain-move receiver (state 0x54): follows the opponent and, when the animation ends,
// applies the last frame, runs wrestler_settle_pose and the move's aftermath with the opponent as attacker.
// No Mercy: state_60_carry_move_defender (0x800E9724).
void state_54_carry_move_defender()
{
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    if (g_cur_wrestler->anim_frames_left > 0) return;
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
}

// N64 0x800A525C: handler of state 0x72 (holding for the partner): only calls its body,
// state_72_rear_hold_attacker_body (0x800C86C8).
// No Mercy: state_7F_rear_hold (0x80119E00).
void state_72_rear_hold_attacker() {
    state_72_rear_hold_attacker_body();
}

// N64 0x800A52B0: handler of state 0x75 (carried): only calls its body, state_75_carry_defender_body
// (0x800C94CC).
// No Mercy: state_82_carried (0x801254C4).
void state_75_carry_defender() {
    state_75_carry_defender_body();
}

// N64 0x800A52CC: state 0x76, a double-team move's attacker: placed by the victim, its own move, then the
// slide in and the move with both partners (pair_slot / pair_slot2), then unpaired into state 0x2B.
// - Step 0: double_team_place into the slot's 0x800F9B18 record; the move 138 / 139 / 140 by grapple_flags 0x800 /
//   0x1000 / 0x2000 (the last bit set wins); the move animation part by grapple_flags (0x1800: bit 0x4000; 0x2000:
//   bit 0x40), mode 2; move_stat_count(65), move_use_count; on into step 1.
// - Step 1: double_team_slide toward the opponent's record; done: step 2.
// - Step 2: pair_follow with the two pair records (4.0, 0, 0xFFFFE); when the animation is over: pair_slot
//   -1, flags_lo 0x40000000 cleared, pair_slot2 -1, anim_end_apply, state 0x2B now.
// No Mercy: state_83_double_team_a (0x800EA574).
void state_76_double_team_first_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        double_team_place(w, g_cur_opponent, A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot);
        w = g_cur_wrestler;
        u32 team_flags = w->grapple_flags;
        s32 move = 0;
        bool move_set = false;
        if (team_flags & grapple_flags::DoubleTeamFront) { move = 138; move_set = true; }
        if (team_flags & grapple_flags::DoubleTeamBothRear) { move = 139; move_set = true; }
        if (team_flags & grapple_flags::DoubleTeamOneRear) { move = 140; move_set = true; }
        // ? With none of the three bits the original passes the caller's s0.
        if (!move_set) RV_UNDECOMPILED("state_76_double_team_first_attacker: move from the caller's s0 (no grapple_flags 0x800/0x1000/0x2000)");
        wrestler_start_move(w, (s8)g_cur_slot, (s16)move);
        w = g_cur_wrestler;
        team_flags = w->grapple_flags;
        s32 anim_part = 0;
        bool part_set = false;
        if (team_flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear)) { anim_part = (team_flags >> 14) & 1; part_set = true; }
        if (team_flags & grapple_flags::DoubleTeamOneRear) { anim_part = (team_flags >> 6) & 1; part_set = true; }
        // ? With neither 0x1800 nor 0x2000 the original passes the caller's s1.
        if (!part_set) RV_UNDECOMPILED("state_76_double_team_first_attacker: animation part from the caller's s1");
        s16 anim = move_anim_id(w, (s16)anim_part);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        move_stat_count(g_cur_wrestler, 65);
        move_use_count(g_cur_wrestler);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
    }
    // fall through
    case 1: {
        u8 done = double_team_slide(g_cur_wrestler, g_cur_opponent, g_cur_rec_d,
                                    A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot,
                                    A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_opp_slot);
        if (done != 0) {
            w = g_cur_wrestler;
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    }
    case 2: {
        s32 first_slot = w->pair_slot;
        s32 second_slot = w->pair_slot2;
        // The original does not check the pair slots.
        if ((u32)first_slot >= 4) RV_UNDECOMPILED("state_76_double_team_first_attacker: pair_slot out of range");
        if ((u32)second_slot >= 4) RV_UNDECOMPILED("state_76_double_team_first_attacker: pair_slot2 out of range");
        pair_follow(w, &g_wrestlers[first_slot], &g_wrestlers[second_slot], 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        g_cur_wrestler->pair_slot2 = -1;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    }
    default:
        return;
    }
}

// N64 0x800A553C: state 0x77, a double-team move's partner: placed by the victim, the animation of the
// partner record's (g_cur_rec_d) move, the slide in, then the move alongside the opponent and rec_d, with
// rec_d's spirit gain on the last frame, then state 0x2B.
// - Step 0: double_team_place; the move animation part by grapple_flags (0x1800: bit 0x4000; 0x2000: bit 0x40)
//   from g_cur_rec_d's move, mode 2; move_stat_count(65), move_use_count; on into step 1.
// - Step 1: double_team_slide toward the opponent's record; done: step 2.
// - Step 2: pair_follow(opponent, rec_d, 4.0, 0, 0xFFFFE); on the last frame (1) the spirit from rec_d's
//   byte +0x391; when the animation is over, anim_end_apply and state 0x2B now.
// No Mercy: state_84_double_team_b (0x800EA6E4).
void state_77_double_team_partner() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        double_team_place(w, g_cur_opponent, A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot);
        u32 team_flags = g_cur_wrestler->grapple_flags;
        s32 anim_part = 0;
        bool part_set = false;
        if (team_flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear)) { anim_part = (team_flags >> 14) & 1; part_set = true; }
        if (team_flags & grapple_flags::DoubleTeamOneRear) { anim_part = (team_flags >> 6) & 1; part_set = true; }
        // ? With neither 0x1800 nor 0x2000 the original passes the caller's s0.
        if (!part_set) RV_UNDECOMPILED("state_77_double_team_partner: animation part from the caller's s0");
        s16 anim = move_anim_id(g_cur_rec_d, (s16)anim_part);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        move_stat_count(g_cur_wrestler, 65);
        move_use_count(g_cur_wrestler);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
    }
    // fall through
    case 1: {
        u8 done = double_team_slide(g_cur_wrestler, g_cur_opponent, g_cur_rec_d,
                                    A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot,
                                    A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_opp_slot);
        if (done != 0) {
            w = g_cur_wrestler;
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, g_cur_rec_d, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left == 1) {
            // rec_d +0x391: s8 in its move parameters, the spirit the move gives
            wrestler_add_spirit(w, (s8)g_cur_rec_d->move_params[5]);
            w = g_cur_wrestler;
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A572C: state 0x78: plays part 2 of rec_c's move alongside rec_c and rec_d; the move's hit lands
// on this wrestler with 1 frame left, and at the end the aftermath check, or wrestler_settle_pose when it says no.
// - Step 0: move_anim_id(rec_c, 2), mode 0; the position snapped onto point_120 (vec_sub +
//   wrestler_translate); position and facing copied into the slot's 0x800F9B18 record; step 1.
// - Step 1: pair_follow(rec_c, rec_d, 4.0, 0, 0xFFFFE); on frame 1 apply_damage(rec_c, rec_c, w); when the
//   animation is over, anim_end_apply, then move_aftermath_check(rec_c, w, 2), wrestler_settle_pose if 0.
// No Mercy: state_85_double_team_victim (0x800EA814).
void state_78_double_team_victim() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        s16 anim = move_anim_id(g_cur_rec_c, 2);
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        w = g_cur_wrestler;
        Vec3 delta;
        vec_sub(&w->pos, &w->point_120, &delta);
        wrestler_translate(g_cur_wrestler, &delta);
        w = g_cur_wrestler;
        // The slot's 16-byte record at 0x800F9B18: position x, y, z, then the facing (word copies).
        u32 rec = A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot;
        mem_wf32(rec, w->pos.x);
        mem_wf32(rec + 4, w->pos.y);
        mem_wf32(rec + 8, w->pos.z);
        mem_w32(rec + 12, (u32)w->facing);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
    } else if (step == 1) {
        pair_follow(w, g_cur_rec_c, g_cur_rec_d, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left == step)
            apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if ((u8)move_aftermath_check(g_cur_rec_c, g_cur_wrestler, 2) == 0)
            wrestler_settle_pose(g_cur_wrestler);
    }
}

// N64 0x800A58BC: state 0x79, on the floor grappling one in the ring, or catching an apron strike (move 182):
// the floor-grapple placement and animation, the slide, then the move kept in bounds from frame 44, the hit on
// the opponent at the end, unpaired into 0x2B.
// - Step 0: floor_grapple_anim with the slot's facing word (0x800F9B18 record +12); move_stat_count(84),
//   move_use_count; on into step 1.
// - Step 1: scripted_slide_step to that facing; done: step 2.
// - Step 2: from anim frame 44 keep_in_bounds_self(2.0, 0, 0xFFFFE); when the animation is over,
//   apply_damage(w, w, opponent), pair_slot -1, flags_lo 0x40000000 cleared, anim_end_apply,
//   state 0x2B now.
// No Mercy: state_86_floor_grapple_attacker (0x801332F0).
void state_79_grapple_from_floor_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        floor_grapple_anim(w, g_cur_opponent, A_SLOT_PLACE_FACING + 16u * (u32)(s32)(s8)g_cur_slot);
        move_stat_count(g_cur_wrestler, 84);
        move_use_count(g_cur_wrestler);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
        // fall through
    case 1:
        if ((u8)scripted_slide_step(g_cur_wrestler, mem_s32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)(s8)g_cur_slot)) != 0) {
            w = g_cur_wrestler;
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    case 2:
        if (w->anim_frame >= 44)
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A5A40: state 0x7A, the defender of the floor-to-ring grapple (pair 0x79 / 0x7A from grapple_start_pair):
// placed and animated by floor_grapple_anim, slides there over 6 frames, and at the end of the animation takes
// the move's hit by the animation it played, then the move's end.
// - Step 0: floor_grapple_anim(self, opponent, the facing word +12 of this slot's 16-byte record at 0x800F9B18).
// - Step 1: scripted_slide_step toward that facing; on its done result, step 2.
// - Step 2: when the animation ends: anims 4276 / 4270 / 4278 give generic moves 32 / 31 / 30, selected
//   and their hit applied (apply_damage(self, opponent, self)); then anim_end_apply and wrestler_settle_pose.
// No Mercy: state_87_pulled_from_above (0x801333E4).
void state_7A_grapple_from_floor_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // the facing word of this slot's record in the 0x800F9B18 table (16 bytes per slot; lb: signed slot)
        floor_grapple_anim(w, g_cur_opponent, A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4));
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)scripted_slide_step(g_cur_wrestler, mem_s32(A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4))) != 0)
            g_cur_wrestler->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s32 move = 0;
        s16 anim = w->anim_id;
        if (anim == 4276)
            move = 32;
        else if (anim < 4277) {
            if (anim == 4270)
                move = 31;
        } else if (anim == 4278) {
            move = 30;
        }
        if (move != 0) {
            wrestler_set_generic_move(g_cur_wrestler, move);
            apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        }
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800A627C: state 0x87, the attacker of the floor-to-apron grapple (pair 0x87 / 0x88 from
// grapple_start_pair; not an elimination state): placed and animated by floor_grapple_anim, slides over 6
// frames, and at the end of the animation applies the move's hit, unlinks and settles.
// - Step 0: floor_grapple_anim(self, opponent, the facing word of this slot's 0x800F9B18 record);
//   move_stat_count(self, 84), move_use_count.
// - Step 1: scripted_slide_step toward that facing; on its done result, step 2.
// - Step 2: at the end of the animation apply_damage(self, self, opponent), pair_slot -1, flags_lo
//   0x40000000 cleared, anim_end_apply, 0x2B.
// No Mercy: state_9C_floor_to_apron_grapple (0x80133584).
void state_87_grapple_from_floor_to_apron_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // the facing word of this slot's record in the 0x800F9B18 table (16 bytes per slot; lb: signed slot)
        floor_grapple_anim(w, g_cur_opponent, A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4));
        move_stat_count(g_cur_wrestler, 84);
        move_use_count(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)scripted_slide_step(g_cur_wrestler, mem_s32(A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4))) != 0)
            g_cur_wrestler->state_step++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A63D8: state 0x88, the defender of the floor-to-apron grapple (pair 0x87 / 0x88; not an elimination
// state): placed and animated by floor_grapple_anim, slides over 6 frames, and at the end of the animation the
// move's end (anim_end_apply, wrestler_settle_pose).
// No Mercy: state_9D_floor_to_apron_grappled (0x80133624).
void state_88_grapple_from_floor_to_apron_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // the facing word of this slot's record in the 0x800F9B18 table (16 bytes per slot; lb: signed slot)
        floor_grapple_anim(w, g_cur_opponent, A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4));
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)scripted_slide_step(g_cur_wrestler, mem_s32(A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4))) != 0)
            g_cur_wrestler->state_step++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800A7D64: unpacks a 24-byte packed move record (RDRAM at rec, six words) into the move parameter bytes
// at params (w->move_params, N64 byte order) and the word at params + 32 (w->move).
// - The 6-bit fields at +5, +6, +22, +28, +29 are sign-extended (bit 0x20 copies into 0xC0).
void move_record_unpack(u8 *params, u32 rec) {
    u32 half;
    half = mem_u32(rec + 0) & 0x7FF;  // sh +0
    params[0] = (u8)(half >> 8);
    params[1] = (u8)half;
    half = (mem_u32(rec + 20) >> 5) & 0xFFF;  // sh +2
    params[2] = (u8)(half >> 8);
    params[3] = (u8)half;
    params[4] = (u8)((mem_u32(rec + 0) >> 11) & 0x3F);
    params[5] = (u8)((mem_u32(rec + 0) >> 17) & 0x3F);
    params[6] = (u8)((mem_u32(rec + 0) >> 23) & 0x3F);
    params[7] = (u8)(mem_u32(rec + 4) & 0x7);
    params[8] = (u8)((mem_u32(rec + 4) >> 3) & 0x7);
    params[9] = (u8)((mem_u32(rec + 4) >> 6) & 0x7);
    params[10] = (u8)((mem_u32(rec + 4) >> 9) & 0x7);
    params[11] = (u8)(mem_u32(rec + 8) & 0x1F);
    params[12] = (u8)((mem_u32(rec + 8) >> 5) & 0x1F);
    params[13] = (u8)((mem_u32(rec + 8) >> 10) & 0x1F);
    params[14] = (u8)(mem_u32(rec + 20) & 0x1F);
    params[15] = (u8)((mem_u32(rec + 12) >> 22) & 0x7);
    params[16] = (u8)((mem_u32(rec + 12) >> 28) & 0x7);
    params[17] = (u8)(mem_u32(rec + 16) & 0x7);
    params[18] = (u8)((mem_u32(rec + 16) >> 3) & 0x7);
    params[19] = (u8)(mem_u32(rec + 4) >> 28);
    params[20] = (u8)((mem_u32(rec + 4) >> 12) & 0xF);
    params[21] = (u8)((mem_u32(rec + 12) >> 25) & 0x7);
    params[22] = (u8)(mem_u16(rec + 12) & 0x3F);  // lhu: the word's upper half
    params[23] = (u8)mem_u32(rec + 12);
    params[24] = (u8)((mem_u32(rec + 8) >> 20) & 0x3F);
    params[25] = (u8)((mem_u32(rec + 8) >> 15) & 0x1F);
    params[26] = (u8)(mem_u32(rec + 12) >> 8);
    params[27] = (u8)(mem_u32(rec + 8) >> 26);
    params[28] = (u8)(mem_u16(rec + 4) & 0x3F);  // lhu: the word's upper half
    params[29] = (u8)((mem_u32(rec + 4) >> 22) & 0x3F);
    // sw +32: past move_params, the Wrestler's `move` word (host order, a named field)
    u32 move_word = mem_u32(rec + 16) >> 6;
    std::memcpy(params + 32, &move_word, 4);
    if (params[5] & 0x20)
        params[5] = (u8)(params[5] | 0xC0);
    if (params[6] & 0x20)
        params[6] = (u8)(params[6] | 0xC0);
    if (params[28] & 0x20)
        params[28] = (u8)(params[28] | 0xC0);
    if (params[29] & 0x20)
        params[29] = (u8)(params[29] | 0xC0);
    if (params[22] & 0x20)
        params[22] = (u8)(params[22] | 0xC0);
}

// N64 0x800A7F6C: sets w's stat category (+0x388) for the move just used and counts it: `move` (as s16) when
// nonzero, else from move_num; category 87 means none and is not counted. The count is the u32 at
// 0x8007F0E0 + 8 x (slot x 87 + category), saturating at 0xFFFFFFFF.
// - From move_num (default 87): with trait 0x1 (word +0x3C of w's attrs record), moves 33, 35, 38,
//   40, 43, 45, 48, 50, 53, 55 are 9; without it, 33 / 38 / 43 are 11 and 35 / 40 / 45 are 27.
// - With flags_lo 0x9: moves 0-3 are 1, 4 is 3, 5-6 are 4, 147-150 are 0. Without: 0-3 are 10, 4-7 are 26,
//   147-148 are 0, 149-150 are 1.
// - Then moves 8-234 by table; slot-dependent ones (196 / 198: 46 or 47, 200 / 202: 48 or 49) compare the byte
//   at +0x384 with w's slot.
void move_stat_count(Wrestler *w, s32 move) {
    s32 category = 87;  // none
    if ((s16)move != 0) {
        category = move;
    } else {
        // attrs: N64 address of w's attribute record; the 64-bit word at +56 is tested (hi & 0) / (lo & 1).
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 1) {
            switch (w->move_num) {  // (s16)(move_num - 33) < 23 unsigned
            case 33: case 35: case 38: case 40: case 43: case 45: case 48: case 50: case 53: case 55:
                category = 9;
                break;
            default:
                break;
            }
        } else {
            switch (w->move_num) {  // (s16)(move_num - 33) < 13 unsigned
            case 33: case 38: case 43:
                category = 11;
                break;
            case 35: case 40: case 45:
                category = 27;
                break;
            default:
                break;
            }
        }
        s32 move_num = w->move_num;
        if ((w->flags_hi & 0) != 0 || (w->flags_lo & flags_lo::Noncombatant) != 0) {
            if (move_num < 7) {
                if (move_num >= 5)
                    category = 4;
                else if (move_num < 0)
                    ;
                else if (move_num < 4)
                    category = 1;
                else
                    category = 3;  // 4 (the original sets 1, then 3)
            } else if (move_num < 151) {
                if (move_num >= 147)
                    category = 0;  // a2 &= -(move_num < 147)
            }
        } else {
            if (move_num < 8) {
                if (move_num >= 4)
                    category = 26;
                else if (move_num >= 0)
                    category = 10;
            } else if (move_num >= 147) {
                if (move_num < 149)
                    category = 0;
                else if (move_num < 151)
                    category = 1;
            }
        }
        switch (w->move_num) {  // (s16)(move_num - 8) < 227 unsigned: the jump table 0x800E4798
        case 181: case 182: case 183: case 184:
            category = 1;
            break;
        case 151: case 152:
            category = 2;
            break;
        case 172:
            category = 3;
            break;
        case 157: case 159:
            category = 4;
            break;
        case 161:
            category = 5;
            break;
        case 163:
            category = 6;
            break;
        case 165:
            category = 7;
            break;
        case 180:
            category = 8;
            break;
        case 8: case 13:
            category = 10;
            break;
        case 18: case 23: case 28:
            category = 11;
            break;
        case 58: case 60:
            category = 12;
            break;
        case 61: case 62:
            category = 13;
            break;
        case 63: case 64:
            category = 14;
            break;
        case 65: case 67:
            category = 15;
            break;
        case 70: case 74:
            category = 16;
            break;
        case 78: case 82:
            category = 17;
            break;
        case 86:
            category = 18;
            break;
        case 90: case 95:
            category = 20;
            break;
        case 100: case 105:
            category = 21;
            break;
        case 110:
            category = 22;
            break;
        case 124: case 128:
            category = 23;
            break;
        case 125: case 129:
            category = 24;
            break;
        case 126: case 130:
            category = 25;
            break;
        case 9: case 10: case 11: case 12: case 14: case 15: case 16: case 17:
            category = 26;
            break;
        case 19: case 20: case 21: case 22: case 24: case 25: case 26: case 27: case 29: case 30: case 31: case 32:
        case 34: case 36: case 37: case 39: case 41: case 42: case 44: case 46: case 47:
            category = 27;
            break;
        case 68:
            category = 28;
            break;
        case 69:
            category = 29;
            break;
        case 91: case 92: case 93: case 94: case 96: case 97: case 98: case 99:
            category = 30;
            break;
        case 101: case 102: case 103: case 104: case 106: case 107: case 108: case 109:
            category = 31;
            break;
        case 127: case 131:
            category = 32;
            break;
        case 153:
            category = 33;
            break;
        case 154:
            category = 34;
            break;
        case 158: case 160:
            category = 35;
            break;
        case 162: case 164:
            category = 36;
            break;
        case 166:
            category = 37;
            break;
        case 173:
            category = 40;
            break;
        case 197: case 199:
            category = 41;
            break;
        case 201: case 203:
            category = 42;
            break;
        case 175: case 176:
            category = 44;
            break;
        case 177:
            category = 45;
            break;
        case 196: case 198:
            // move_slot (lb +0x384) against w's slot (lb): 47 when they differ.
            category = (w->move_slot != (s8)w->slot) ? 47 : 46;
            break;
        case 200: case 202:
            category = (w->move_slot != (s8)w->slot) ? 49 : 48;
            break;
        case 209: case 213: case 216: case 217:
            category = 50;
            break;
        case 210:
            category = 51;
            break;
        case 214:
            category = 52;
            break;
        case 215:
            category = 53;
            break;
        case 218: case 219:
            category = 54;
            break;
        case 221: case 222: case 223:
            category = 55;
            break;
        case 224:
            category = 56;
            break;
        case 225:
            category = 57;
            break;
        case 226: case 227:
            category = 58;
            break;
        case 228:
            category = 59;
            break;
        case 231:
            category = 60;
            break;
        case 189: case 191: case 192: case 193: case 194: case 220:
            category = 62;
            break;
        case 190:
            category = 63;
            break;
        case 232: case 233: case 234:
            category = 66;
            break;
        case 143:
            category = 67;
            break;
        case 120: case 121:
            category = 68;
            break;
        case 174:
            category = 69;
            break;
        case 185: case 186:
            category = 70;
            break;
        default:  // the other entries of 8-234 and everything outside keep the category
            break;
        }
    }
    w->stat_category = (s16)category;
    s16 counted = (s16)category;
    if (counted == 87)
        return;
    // u32 per slot (87 categories, 8-byte entries; only the first word is counted here).
    u32 counter = A_MOVE_STATS + 8u * (u32)((s32)(s8)w->slot * 87 + counted);
    u32 count = mem_u32(counter);
    if (count < 0xFFFFFFFFu)
        mem_w32(counter, count + 1);
}

// N64 0x800A837C: counts a use of the current move: the u32 at 0x8007F0E4 + (slot * 87 + stat_category) * 8 goes
// up by one, saturating at 0xFFFFFFFF; nothing when stat_category is 87.
void move_use_count(Wrestler *w) {
    s32 category = w->stat_category;
    if (category == 87)
        return;
    s32 slot = (s8)w->slot;  // lb
    // 0x8007F0E4: per-wrestler move-use counters, 87 entries of 8 bytes per wrestler
    u32 counter_addr = 0x8007F0E4u + (u32)((slot * 87 + category) * 8);
    u32 uses = mem_u32(counter_addr);
    if (uses < 0xFFFFFFFFu)
        mem_w32(counter_addr, uses + 1);
}

// N64 0x800A83DC: the end of a move's animation: decides the follow-up for the attacker w and the defender o
// from the end pose, the move's flags and the move's follow-up byte (+0x3A3), puts both into the follow-up
// states and returns 1; returns 0 when there is none (follow-up byte 0 and no other case).
// - Both: flags_lo 0x03800000 cleared (the asm ands the 64-bit pair; the high word with -1).
// - End pose (+0x36F) 5 and no follow-up byte: frame applied to both; w to state 69 (0x45), step 2,
//   grapple_flags = 0x440 | the defender's grapple_flags bit 0x02, +0x16 = 90 with that bit else 60, animation 3726;
//   o to state 70 (0x46), step 2, +0x16 = 0, grapple_flags = 0, animation 3727.
// - Move flags 0x1E00: location applied to both; o +0x44 = the move's u16 at +0x38E, o +0x46 = its s8 at
//   +0x3A4; with 0x200 states 62 / 63, else 60 / 61, both rerun this frame.
// - Follow-up byte 0x9F / 0x9D: unlinked (pair_slot -1, flags_lo 0x40000000 off), frame applied, state 31
//   step 1, rerun. 0xA1 / 0xA3: the same with state 7.
// - Otherwise frame applied to both, then by the byte: 153-166 sets counter_bits (+0x3A) to a bit and
//   states 88 / 89; 90-105 makes it w's move, both animations from it, grapple_flags 0x80, states 73 / 74;
//   anything else makes it w's move, both animations, states 83 / 84. All rerun this frame.
// No Mercy: move_chain_check (0x800ECEEC).
u8 move_chain_check(Wrestler *w, Wrestler *o) {
    // 64-bit and of each pair with 0xFFFFFFFF_FC7FFFFF: only flags_lo changes.
    w->flags_lo &= (u32)~(flags_lo::ReversalPlayed | flags_lo::MoveReversal | flags_lo::LockupReversal);
    o->flags_lo &= (u32)~(flags_lo::ReversalPlayed | flags_lo::MoveReversal | flags_lo::LockupReversal);
    if (w->anim_player[7] == 5 && w->move_params[0x17] == 0) {  // +0x36F end pose 5, +0x3A3 no follow-up
        anim_end_apply(w);
        anim_end_apply(o);
        wrestler_set_state(w, state::LockupAttacker);  // inlined in the original
        w->state_step = 2;
        w->grapple_flags = (o->grapple_flags & grapple_flags::Strong) | (grapple_flags::Rear | grapple_flags::Lockup);
        w->count_timer = (w->grapple_flags & grapple_flags::Strong) ? 90 : 60;  // +0x16, sh
        wrestler_set_anim(w, 3726, 1);
        wrestler_set_state(o, state::LockupDefender);  // inlined in the original
        o->state_step = 2;
        o->count_timer = 0;
        o->grapple_flags = 0;
        wrestler_set_anim(o, 3727, 1);
        return 1;
    }
    if (w->move & 0x1E00) {
        anim_end_height(w);
        anim_end_height(o);
        // the move's u16 at +0x38E (lhu; move_params holds N64-order bytes)
        wf<u16>(o, 0x44) = (u16)(w->move_params[2] << 8 | w->move_params[3]);
        o->fall_move_param = (s16)(s8)w->move_params[0x18];  // +0x3A4, lbu then sign-extended
        if (w->move & 0x200) {
            wrestler_set_state_now(w, state::PinFromMoveAttacker);  // inlined in the original
            wrestler_set_state_now(o, state::PinFromMoveDefender);
        } else {
            wrestler_set_state_now(w, state::GroundHoldAttacker);  // inlined in the original
            wrestler_set_state_now(o, state::GroundHoldDefender);
        }
        return 1;
    }
    u8 follow_up = w->move_params[0x17];  // +0x3A3, lbu
    if (follow_up == 0)
        return 0;
    if (follow_up == 0x9F || follow_up == 0x9D) {
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // grapple lead off (high word and -1)
        anim_end_apply(w);
        wrestler_set_state(w, state::StrongStrike);  // inlined in the original
        w->state_step = 1;
        w->flags_lo |= flags_lo::RunAgain;  // rerun this frame
        return 1;
    }
    if (follow_up == 0xA1 || follow_up == 0xA3) {
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // grapple lead off (high word and -1)
        anim_end_apply(w);
        wrestler_set_state(w, state::RunningShoulderBlock);  // inlined in the original
        w->state_step = 1;
        w->flags_lo |= flags_lo::RunAgain;  // rerun this frame
        return 1;
    }
    anim_end_apply(w);
    anim_end_apply(o);
    s32 follow_move = w->move_params[0x17];  // reread, lbu
    if ((u8)(follow_move + 103) < 14) {  // 153 .. 166
        u16 counter_bit = 0;
        switch (follow_move - 153) {  // jump table 0x800E4B28
            case 0: counter_bit = 0; break;
            case 2: case 3: counter_bit = counter_bits::Kick; break;
            case 5: counter_bit = counter_bits::StrongStrike157; break;
            case 7: counter_bit = counter_bits::StrongStrike159; break;
            case 9: counter_bit = counter_bits::RunningStrike161; break;
            case 11: counter_bit = counter_bits::RunningStrike163; break;
            case 13: counter_bit = counter_bits::RunningStrike165; break;
            default:
                // ? 154, 165 (157-163 odd returned above): the original leaves s2 unset and stores the caller's s2
                // into +0x3A. No caller up to wrestlers_update_all (0x800BBA00) touches s2 (state handler via
                // wrestler_update's jalr, wrestler_tick), and there s2 is a loop counter: 0 / 1 while ticking
                // the flags_lo 0x40000000 wrestler and its two pair_slot entries (0, 0, 1), then 2 for the
                // later passes if that pass ticked anyone, else 4. Needs that value from wrestlers_update_all.
                RV_UNDECOMPILED("follow-up 154/165: counter_bits from an unset register");
        }
        w->counter_bits = counter_bit;  // +0x3A, sh
        wrestler_set_state_now(w, state::StrikeCounterAttacker);  // inlined in the original
        wrestler_set_state_now(o, state::StrikeCounterDefender);
        return 1;
    }
    if ((u32)(follow_move - 90) < 16) {  // 90 .. 105
        wrestler_start_move(w, (s8)w->slot, (s16)follow_move);  // inlined in the original
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        wrestler_set_anim(o, move_anim_id(w, 1), 1);
        w->grapple_flags |= grapple_flags::CornerSlumped;
        wrestler_set_state_now(w, state::MoveAttacker);  // inlined in the original
        wrestler_set_state_now(o, state::MoveDefender);
        return 1;
    }
    wrestler_start_move(w, (s8)w->slot, (s16)follow_move);  // inlined in the original
    wrestler_set_anim(w, move_anim_id(w, 0), 1);
    wrestler_set_anim(o, move_anim_id(w, 1), 1);
    wrestler_set_state_now(w, state::CarryMoveAttacker);  // inlined in the original
    wrestler_set_state_now(o, state::CarryMoveDefender);
    return 1;
}

// N64 0x800A8D14: the move slot to use for a reversal of w's current move: w's move_num plus 1..4, from the 2-bit
// entry for w's move id (move_params +0) in other's 400-byte table at 0x80064AE0 (index: the s8 at +32 of the
// record other->attrs points to).
// No Mercy: move_anim_offset (0x800EC7D8).
s16 move_anim_offset(Wrestler *w, Wrestler *other) {
    s32 table_index = mem_s8(other->attrs + offsetof(WrestlerAttrs, move_variant));  // attrs holds an N64 pointer
    // 0x80064AE0: 400 bytes per entry, four 2-bit fields per byte
    u32 table = A_BUILD_MOVE_VARIANTS + (u32)(table_index * 400);
    s32 move_id = (s16)(u16)(w->move_params[0] << 8 | w->move_params[1]);  // lh +0x38C
    s32 variant_bits = mem_u8(table + (u32)(move_id / 4)) >> ((move_id & 3) * 2);  // division rounds toward zero
    return (s16)((u16)w->move_num + (u32)((variant_bits & 3) + 1));  // lhu move_num
}

// N64 0x800A94B4: whether w can use the special move `kind` now: by kind, a trait bit in w's header
// (attrs +0x38 high word) and flag tests on w (and o for 86 / 87 / 228). Returns 1 or 0.
// - 110 / 119: grapple_flags 0x80, trait 0x4000, grapple_flags & 3 == 3.
// - 126 / 130: grapple_flags 0x300 (any), trait 0x8000, grapple_flags & 3 == 3.
// - 86 / 87: trait 0x1000, w flags_lo 0x80000, o flags_lo 0x100000, o run_flags 0x420 (any), then w and o
//   sharing a flags_lo bit of 0x140.
// - 88 / 89: trait 0x2000, w flags_lo 0x80000.
// - 228: trait 0x80000, w flags_lo 0x80000, o not flags_lo 0x400000.
// - 210: trait 0x40000, w flags_lo 0x80000.
// - Others: 0.
// No Mercy: move_allowed (0x800EDACC).
u8 move_allowed(Wrestler *w, Wrestler *o, s16 kind) {
    // attrs is an N64 pointer to the wrestler's header; the trait words are the 64-bit pair at +0x38.
    // Every test below masks the low word (+0x3C) with 0.
    switch (kind) {
        case 110:
        case 119:
            if (!(w->grapple_flags & grapple_flags::CornerSlumped))
                return 0;
            if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x4000))
                return 0;
            return (w->grapple_flags & (grapple_flags::FinisherMode | grapple_flags::Strong)) == (grapple_flags::FinisherMode | grapple_flags::Strong) ? 1 : 0;
        case 126:
        case 130:
            if (!(w->grapple_flags & grapple_flags::AcrossRopes))
                return 0;
            if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x8000))
                return 0;
            return (w->grapple_flags & (grapple_flags::FinisherMode | grapple_flags::Strong)) == (grapple_flags::FinisherMode | grapple_flags::Strong) ? 1 : 0;
        case 86:
        case 87:
            if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x1000))
                return 0;
            if (!(w->flags_lo & flags_lo::FinisherMode))
                return 0;
            if (!(o->flags_lo & flags_lo::Running))
                return 0;
            if (!(o->run_flags & (run_flags::Whipped | run_flags::RopeReversal)))  // +0x28, lhu
                return 0;
            // 64-bit and of both pairs with 0x00000000_00000140
            return (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) ? 1 : 0;
        case 88:
        case 89:
            if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x2000))
                return 0;
            return (w->flags_lo & flags_lo::FinisherMode) ? 1 : 0;
        case 228:
            if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x80000))
                return 0;
            if (!(w->flags_lo & flags_lo::FinisherMode))
                return 0;
            return (o->flags_lo & flags_lo::Down) ? 0 : 1;
        case 210:
            if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x40000))
                return 0;
            return (w->flags_lo & flags_lo::FinisherMode) ? 1 : 0;
        default:
            return 0;
    }
}

// The wrestler record an N64 pointer in RDRAM points at (one of g_wrestlers). A helper of this file
// (no N64 address of its own); the original reads through the pointer directly.
Wrestler *wrestler_from_ptr(u32 ptr) {
    u32 index = (ptr - A_WRESTLERS) / 944u;
    if (index >= 4)
        RV_UNDECOMPILED("pointer outside the wrestler records (the original does not check)");
    return &g_wrestlers[index];
}

// N64 0x800BCA10: the Irish whip, attacker (body of state 0x0B's handler): the grab and the choice of the
// side to send the runner to, the turn and release, then the reversal, whip_target's throw or the
// refused whip.
// - Step 0: clears flags_lo 0x2000000; grapple_flags 0x800000 / 0x1000000 from w's / the opponent's attribute
//   bit 0x400 (+0x3C word of the record at attrs), both cleared with grapple_flags 0x01 unless the opponent has
//   flags_lo 0x80000; the opponent's run_flags 34 (98 with grapple_flags 0x02); the distance (0x800EB480 per slot);
//   anim 3801 (3817 with grapple_flags 0x80), mode 2. The direction: with grapple_flags 0x80 the opponent's corner + 2
//   (odd); else the d-pad's eight-way direction (0x800FAF8E per slot) - 1, or with none the even direction
//   nearest the facing turned 180; within 768 of the facing it becomes the nearest even (or, when odd, corner)
//   direction. whip_target can take over. Then generic move 75; with grapple_flags 0x1000000 anim 3809
//   (3819 with 0x80) and step 6; else an odd direction with flags_lo 0x40 sets the opponent's run_flags 0x08
//   (clears 0x02), or turn_step = the turn to the direction / anim_player byte 4; the opponent's dir =
//   direction / 2; next step.
// - Step 1: unless grapple_flags 0x800000: with the opponent's run_flags 0x08, turn_step toward its corner over the
//   frames left; both turn by turn_step; w is put at the distance in front of the opponent. At the
//   animation's end: grapple_flags 0x80 places the runner; the opponent's flags_lo 0x2000000 → anim 3806 (stays
//   in the step); else anim 3803 (3807 with grapple_flags 0x800000), counted, next step. keep_in_bounds_pair
//   unless grapple_flags 0x80.
// - Step 2: keep_in_bounds_pair unless grapple_flags 0x80; at the animation's end the settle.
// - Step 3: at the animation's end: generic move 4 hit, both turn 180, the runner placed, anim 3807 (move
//   5 first, with the opponent's grapple_flags 0x800000) or 3803; back to step 2. keep_in_bounds_pair unless
//   grapple_flags 0x80.
// - Step 4: the distance again, then step 5.
// - Step 5: count_timer counts down; while 0 or more: w moved by step_vec and turned by turn_step, the
//   opponent faces the other way and is put at the distance in front of w. pair_follow unless the
//   opponent's state_flags 0x04; at the animation's end the settle.
// - Step 6: pair_follow; at the animation's end generic move 6 on itself and the settle.
// - The settle: the last frame applied, state 43 now, pair_slot -1, flags_lo 0x40000000 cleared.
// No Mercy: state_0B_whip_attacker (0x8011A580).
void state_0B_irish_whip_attacker_body() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        Wrestler *w = g_cur_wrestler;
        w->flags_lo &= ~(u32)flags_lo::LockupReversal;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x400)
            w->grapple_flags |= grapple_flags::WhipTrip;
        if (mem_u32(g_cur_opponent->attrs + offsetof(WrestlerAttrs, traits)) & 0x400)
            g_cur_wrestler->grapple_flags |= grapple_flags::WhipResisted;
        w = g_cur_wrestler;
        u32 own_grapple_flags = w->grapple_flags;
        if ((own_grapple_flags & grapple_flags::FinisherMode) && !(g_cur_opponent->flags_lo & flags_lo::FinisherMode))
            w->grapple_flags = own_grapple_flags & ~(u32)grapple_flags::WhipTrip & ~(u32)grapple_flags::WhipResisted;
        g_cur_opponent->run_flags = run_flags::Whipped | run_flags::ToSide;
        if (g_cur_wrestler->grapple_flags & grapple_flags::Strong)
            g_cur_opponent->run_flags = run_flags::StrongWhip | run_flags::Whipped | run_flags::ToSide;
        f32 dist = vec_xz_dist_angle(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr);
        mem_wf32(0x800EB480u + 4u * (u32)(s32)(s8)g_cur_slot, dist);  // f32 per slot: the whip distance
        w = g_cur_wrestler;
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::CornerSlumped) ? 3817 : 3801, 2);
        s32 dir;            // s1
        s32 best_even = -1; // s3: ? the caller's register until a direction is under 2048 away
        s32 best_odd = -1;  // s4: ? likewise
        if (g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped) {
            dir = (((s32)g_cur_opponent->dir + 2) & 3) << 1 | 1;
        } else {
            s32 best_gap = 2048;  // s2
            // 0x800E3D00: s32 angle per eight-way direction.
            for (s16 i = 0; i < 8; i += 2) {
                s32 back_angle = angle_add(g_cur_wrestler->facing, 2048);
                s32 gap = abs_i(angle_diff(back_angle, mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)i)));
                if (gap < best_gap) {
                    best_gap = gap;
                    best_even = i;
                }
            }
            best_gap = 2048;
            for (s16 i = 1; i < 8; i += 2) {
                s32 back_angle = angle_add(g_cur_wrestler->facing, 2048);
                s32 side_angle = aim_at_corner(g_cur_wrestler, (s16)(i / 2));
                s32 gap = abs_i(angle_diff(back_angle, side_angle));
                if (gap < best_gap) {
                    best_gap = gap;
                    best_odd = i;
                }
            }
            // 0x800FAF8E: u16 per slot, the d-pad word.
            s16 dpad = dpad_dir8(mem_u16(A_DPAD_WORD + 2u * (u32)(s32)(s8)g_cur_slot));
            dir = dpad - 1;
            if (dpad == 0) {
                if (best_even < 0) RV_UNDECOMPILED("no even direction under 2048 away: s3 unset");
                dir = best_even;
            }
        }
        s32 gap = abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)dir), g_cur_wrestler->facing));
        if (gap < 768) {
            s32 pick = (dir & 1) ? best_odd : best_even;
            // ? with grapple_flags 0x80 both are the caller's s3 / s4 (never set in this function).
            if (pick < 0) RV_UNDECOMPILED("direction within 768 of the facing: s3 / s4 unset");
            dir = pick;
        }
        if ((u8)whip_target(g_cur_wrestler, g_cur_opponent, (s16)dir))
            return;
        move_stat_count(g_cur_wrestler, 75);
        w = g_cur_wrestler;
        u32 flags = w->grapple_flags;
        if (flags & grapple_flags::WhipResisted) {
            wrestler_set_anim(w, (flags & grapple_flags::CornerSlumped) ? 3819 : 3809, 2);  // (0xEEB | 0xEE1) : 0xEE1
            g_cur_wrestler->state_step = 6;
            return;
        }
        if ((dir & 1) && (w->flags_lo & flags_lo::InRing)) {
            g_cur_opponent->run_flags = (u16)((g_cur_opponent->run_flags & (u16)~run_flags::ToSide) | run_flags::ToCorner);
        } else {
            s32 target = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)dir);
            s32 back_angle = angle_add(g_cur_wrestler->facing, 2048);
            s32 turn = angle_diff(target, back_angle);
            w = g_cur_wrestler;
            s32 frames = w->anim_player[4];  // lbu +0x36C
            // anim_player byte 4 of 0: the original traps (break 7), as RV_DIV does.
            w->turn_step = RV_DIV(turn, frames);
        }
        g_cur_opponent->dir = (s16)((s16)dir / 2);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        if (!(g_cur_wrestler->grapple_flags & grapple_flags::WhipTrip)) {
            Wrestler *o = g_cur_opponent;
            if (o->run_flags & run_flags::ToCorner) {
                s32 side_angle = aim_at_corner(o, o->dir);
                s32 turn = angle_diff(side_angle, g_cur_opponent->facing);
                Wrestler *w = g_cur_wrestler;
                s16 frames = w->anim_frames_left;
                if (frames == 0)
                    frames = 1;
                w->turn_step = RV_DIV(turn, (s32)frames);
            }
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
            g_cur_opponent->facing = angle_add(g_cur_opponent->facing, g_cur_wrestler->turn_step);
            // offset (0, -, distance): y is not written (point_at_offset reads x and z only).
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(0x800EB480u + 4u * (u32)(s32)(s8)g_cur_slot);
            point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &g_cur_wrestler->pos);
        }
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            goto bounds;
        if (w->grapple_flags & grapple_flags::CornerSlumped)
            whip_place_runner(w, g_cur_opponent);
        if (g_cur_opponent->flags_lo & flags_lo::LockupReversal) {  // reversed
            wrestler_set_anim(g_cur_wrestler, 3806, 0);
            return;
        }
        w = g_cur_wrestler;
        wrestler_set_anim(w, ((w->grapple_flags >> 23) & 1) ? 3807 : 3803, 0);  // (0xEDF | 0xEDB) : 0xEDB
        move_use_count(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        goto bounds;
    }
    case 2: {
        Wrestler *w = g_cur_wrestler;
        if (!(w->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left <= 0)
            goto settle;
        return;
    }
    case 3: {
        if (g_cur_wrestler->anim_frames_left > 0)
            goto bounds;
        wrestler_set_generic_move(g_cur_wrestler, 4);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, 2048);
        g_cur_opponent->facing = angle_add(g_cur_opponent->facing, 2048);
        whip_place_runner(g_cur_wrestler, g_cur_opponent);
        s32 anim = 3807;
        if (g_cur_opponent->grapple_flags & grapple_flags::WhipTrip)
            wrestler_set_generic_move(g_cur_wrestler, 5);
        else
            anim = 3803;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step--;
        goto bounds;
    }
    case 4: {
        f32 dist = vec_xz_dist_angle(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr);
        mem_wf32(0x800EB480u + 4u * (u32)(s32)(s8)g_cur_slot, dist);  // the whip distance
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 5: {
        Wrestler *w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer >= 0) {
            wrestler_translate(w, &w->step_vec);
            s32 facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
            g_cur_wrestler->facing = facing;
            g_cur_opponent->facing = angle_add(facing, 2048);
            // offset (0, -, distance): y is not written (point_at_offset reads x and z only).
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(0x800EB480u + 4u * (u32)(s32)(s8)g_cur_slot);
            point_at_offset(&g_cur_wrestler->pos, &offset, g_cur_wrestler->facing, &g_cur_opponent->pos);
        }
        if (!(g_cur_opponent->state_flags & 0x4)) {
            u16 mask = (g_cur_wrestler->dir & 1) ? 3072 : 768;  // lhu +0x3E
            pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 2.0f, mask, 0xFFFFE);
        }
        if (g_cur_wrestler->anim_frames_left <= 0)
            goto settle;
        return;
    }
    case 6:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 6);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        goto settle;
    default:
        return;
    }
bounds:
    if (!(g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped))
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
    return;
settle:
    anim_end_apply(g_cur_wrestler);
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
    g_cur_wrestler->pair_slot = -1;
    g_cur_wrestler->flags_lo &= ~(u32)flags_lo::PairLeader;
}

// N64 0x800BD45C: the whipped runner's side of an Irish whip (step by step on g_cur_wrestler against
// g_cur_opponent).
// - Overview: step 0 picks the run animation (a set state_flags bit 0x1-0x8 goes straight to the hit at step 4,
//   opponent grapple_flags 0x1000000 to step 5); steps 1-3 are the swing and the release, ending in state 3 (run), a
//   reversal (flags_lo 0x2000000: the pair swaps into states 0x0B / 0x0C) or a trip (anim 3808); step 4 takes
//   the attacker's hit, step 5 settles into state 0x2B.
// - Step 0, state_flags & 0xF: anim 3812 (bit 0x1), 3814 (bit 0x2, also flags_lo &= ~0x100, |= 0x40) or 3816,
//   mode 2, step 4. Else opponent grapple_flags 0x1000000: anim 3810 / 3820 (opponent grapple_flags 0x80), step 5; else
//   anim 3802 / 3818, step 1.
// - Steps 1-2: keep_in_bounds_pair unless the opponent has grapple_flags 0x80.
// - Step 1, at the animation's end: reverses (flags_lo 0x2000000: anim 3805,
//   wrestler_pair_set_state_move(w, 0x0B, o, 0x0C), both to step 3, w->grapple_flags = o's & 0x80, the opponent takes
//   w's run_flags and dir) or plays 3804 / 3808 (opponent grapple_flags 0x800000) and goes on to step 2.
// - Step 2, at the animation's end: clears flags_lo 0x1000000 and, after anim 3808, settles, with move 5 landed on
//   the opponent (the whipper, passed as both attacker and defender); otherwise it zeroes the
//   slot's rebound count, sets the run vector and changes to state 3 at step 2.
// - Step 3: keep_in_bounds_pair unless w has grapple_flags 0x80; at the end anim 3804 / 3808 (w's grapple_flags
//   0x800000), back to step 2.
// - Step 4: pair_follow (unless state_flags 0x4), at the end the hit: stamp 7 / 8 / 9 / 9 by state_flags bit 0x1 /
//   0x2 / 0x4 / 0x8, apply_damage, move_aftermath_check.
// - Step 5: pair_follow, at the end state 0x2B.
// No Mercy: state_0C_whip_runner (0x8011AC94).
void state_0C_irish_whip_runner_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        u16 state_bits = w->state_flags;
        if (state_bits & 0xF) {
            if (state_bits & 0x1) {
                anim = 3812;
            } else if (!(state_bits & 0x2)) {
                anim = 3816;
            } else {
                w->flags_lo = (w->flags_lo & ~(u32)flags_lo::OnFloor) | flags_lo::InRing;
                anim = 3814;
            }
            g_cur_wrestler->state_step = 4;
        } else {
            u32 opp_flags = g_cur_opponent->grapple_flags;
            if (opp_flags & grapple_flags::WhipResisted) {
                anim = (opp_flags & grapple_flags::CornerSlumped) ? 3820 : 3810;
                wrestler_set_anim(w, anim, 2);
                g_cur_wrestler->state_step = 5;
                break;
            }
            anim = (opp_flags & grapple_flags::CornerSlumped) ? 3818 : 3802;
            w->state_step = (s16)(w->state_step + 1);
        }
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        break;
    }
    case 1:
        if (!(g_cur_opponent->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        if (w->flags_lo & flags_lo::LockupReversal) {
            // The runner reverses the whip: the pair swaps roles.
            wrestler_set_anim(w, 3805, 0);
            // 0x0B whip_attacker / 0x0C whip_runner
            wrestler_pair_set_state_move(g_cur_wrestler, state::IrishWhipAttacker, g_cur_opponent, state::IrishWhipRunner);
            {
                Wrestler *self = g_cur_wrestler;
                Wrestler *o = g_cur_opponent;
                self->state_step = 3;
                o->state_step = 3;
                u32 opp_flags = o->grapple_flags;
                u16 run_flags = self->run_flags;
                self->grapple_flags = opp_flags & grapple_flags::CornerSlumped;
                o->run_flags = run_flags;
                o->dir = self->dir;
            }
        } else {
            wrestler_set_anim(w, (g_cur_opponent->grapple_flags & grapple_flags::WhipTrip) ? 3808 : 3804, 0);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        break;
    case 2:
        if (!(g_cur_opponent->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        {
            s16 anim = w->anim_id;
            w->flags_lo &= ~(u32)flags_lo::MoveReversal;
            if (anim == 3808) {
                wrestler_set_generic_move(w, 5);
                apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_opponent);
                anim_end_apply(g_cur_wrestler);
                wrestler_settle_pose(g_cur_wrestler);
            } else {
                // The slot's rebound count (s16 per slot at 0x800FADC6), by the signed slot byte.
                mem_w16(A_REBOUND_COUNT + 2u * (u32)(s32)(s8)g_cur_slot, 0);
                f32 speed = walk_speed(w, nullptr, 2);
                vec_from_angle(g_cur_wrestler->facing, speed, &g_cur_wrestler->step_vec);
                wrestler_set_state_now(g_cur_wrestler, state::Running);  // run
                g_cur_wrestler->state_step = 2;
            }
        }
        break;
    case 3:
        // Reads the wrestler's own grapple_flags here (steps 1-2 read the opponent's).
        if (!(w->grapple_flags & grapple_flags::CornerSlumped)) {
            keep_in_bounds_pair(w, g_cur_opponent, 1.0f, 2);
            w = g_cur_wrestler;
        }
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::WhipTrip) ? 3808 : 3804, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step - 1);
        break;
    case 4: {
        if (!(w->state_flags & 0x4)) {
            pair_follow(w, g_cur_opponent, nullptr, 2.0f, (u16)((w->dir & 1) ? 3072 : 768), 0xFFFFE);
            w = g_cur_wrestler;
        }
        if (w->anim_frames_left > 0)
            break;
        u16 state_bits = w->state_flags;
        // ? the original keeps the stamp in s0 and sets it only for a set bit 0x1-0x8; with none set it passes
        // whatever s0 held on entry (the caller's register). Step 4 is entered only with one of them set.
        s32 stamp = 0;
        if (state_bits & 0x1)
            stamp = 7;
        if (state_bits & 0x2)
            stamp = 8;
        if (state_bits & 0x4)
            stamp = 9;
        if (state_bits & 0x8)
            stamp = 9;
        wrestler_set_generic_move(w, (s16)stamp);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_wrestler, g_cur_wrestler, 2);
        break;
    }
    case 5:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        break;
    default:
        break;
    }
}

// N64 0x800BD980: the whipper's choice of where to send the runner, for side / corner `dir` (the runner's
// direction, halved to index the side angles 0x800E3CA0 and corner angles 0x800E3CC0). Needs grapple_flags 0x2.
// Returns 1 when a throw is set up: the animation (mode 2), a 15-frame step from the position to a target, both
// dir fields set to dir / 2, the turn per frame toward the side / corner angle, count_timer 15, step 4.
// - flags_lo 0x40 and an odd dir (into a corner): facing within 768 of the corner angle and point_120 past
//   +-150 on both axes in that corner; target +-190 on both axes, anim 3815, o->state_flags |= 4,
//   move_stat_count(w, 83).
// - flags_lo 0x40, even dir (off the ropes), not with match rule 0x04000000: facing within 1536 of the side angle
//   and point_120 past 130 toward that side; target 190 on that axis, anim 3811, o->state_flags |= 1,
//   move_stat_count(w, 80).
// - flags_lo 0x100, even dir (on the floor): facing within 1536 of the side angle; point_120 280-380 out on the
//   opposite side of the ring, within 230 along it:
//   target 320 out there, anim 3813, o->state_flags |= 2 (no move_stat_count). Otherwise,
//   z past 528: side 0 z past 1150 (target z 1210), side 1 x past 74 (134), side 3 x below -74 (-134); z up to
//   528: side 0 z past 428 with |x| past 174 (z 488), side 1 x past 428 (488), side 2 z below -428 (-488), side 3 x
//   below -380 (-488); anim 3815, o->state_flags |= 8, move_stat_count(w, 81).
// - move_stat_count is followed by move_use_count(w).
// No Mercy: whip_target (0x8011B320).
u8 whip_target(Wrestler *w, Wrestler *o, s16 dir) {
    if (!(w->grapple_flags & grapple_flags::Strong))
        return 0;
    s32 ok = 0;
    s32 anim;
    s32 aim;  // the side / corner angle the turn aims at
    // ? the original's target is 4 words on the stack (x, y, z and, on the even-dir paths, a copy of the facing);
    // the corner path leaves y and the fourth word unset. vec_xz_step reads x and z only.
    Vec3 target;
    s32 side = dir / 2;  // (dir + sign) >> 1: rounds toward zero
    if (w->flags_lo & flags_lo::InRing) {
        if (dir & 1) {
            // Into a corner: facing within 768 of the corner's angle (s32 per corner at 0x800E3CC0).
            if (abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)side), w->facing)) >= 768)
                return 0;
            switch (side) {
            case ring_corner::FarRight:
                if (150.0 < (f64)w->point_120.x && 150.0 < (f64)w->point_120.z) {
                    ok = 1;
                    target.x = 190.0f;
                    target.z = 190.0f;
                }
                break;
            case ring_corner::NearRight:
                if (150.0 < (f64)w->point_120.x && (f64)w->point_120.z < -150.0) {
                    ok = 1;
                    target.x = 190.0f;
                    target.z = -190.0f;
                }
                break;
            case ring_corner::NearLeft:
                if ((f64)w->point_120.x < -150.0 && (f64)w->point_120.z < -150.0) {
                    ok = 1;
                    target.x = -190.0f;
                    target.z = -190.0f;
                }
                break;
            case ring_corner::FarLeft:
                if ((f64)w->point_120.x < -150.0 && 150.0 < (f64)w->point_120.z) {
                    ok = 1;
                    target.x = -190.0f;
                    target.z = 190.0f;
                }
                break;
            default:
                break;
            }
            if (!ok)
                return 0;
            anim = 3815;
            o->state_flags |= 0x4;
            aim = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
            move_stat_count(w, 83);
            move_use_count(w);
        } else {
            // lhu of g_match_rules' top halfword, bit 0x400 (0x04000000 of the word).
            if ((u16)(g_match_rules >> 16) & (match_rules::OverTheTop >> 16))
                return 0;
            // Facing within 1536 of the side's angle (s32 per side at 0x800E3CA0).
            if (abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side), w->facing)) >= 1536)
                return 0;
            target = w->pos;  // (the original also copies the facing into the word after it)
            switch (side) {
            case ring_side::Far:
                if (130.0 < (f64)w->point_120.z) {
                    ok = 1;
                    target.z = 190.0f;
                }
                break;
            case ring_side::Right:
                if (130.0 < (f64)w->point_120.x) {
                    ok = 1;
                    target.x = 190.0f;
                }
                break;
            case ring_side::Near:
                if ((f64)w->point_120.z < -130.0) {
                    ok = 1;
                    target.z = -190.0f;
                }
                break;
            case ring_side::Left:
                if ((f64)w->point_120.x < -130.0) {
                    ok = 1;
                    target.x = -190.0f;
                }
                break;
            default:
                break;
            }
            if (!ok)
                return 0;
            anim = 3811;
            o->state_flags |= 0x1;
            aim = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
            move_stat_count(w, 80);
            move_use_count(w);
        }
    } else {
        if (!(w->flags_lo & flags_lo::OnFloor))
            return 0;
        if (dir & 1)
            return 0;
        if (abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side), w->facing)) >= 1536)
            return 0;
        target = w->pos;  // (the original also copies the facing into the word after it)
        switch (side) {
        case ring_side::Far: {
            f64 z = (f64)w->point_120.z;
            if (-380.0 < z && z < -280.0) {
                f64 x = (f64)w->point_120.x;
                if (-230.0 < x && x < 230.0) {
                    ok = 1;
                    target.z = -320.0f;
                }
            }
            break;
        }
        case ring_side::Right: {
            f64 x = (f64)w->point_120.x;
            if (-380.0 < x && x < -280.0) {
                f64 z = (f64)w->point_120.z;
                if (-230.0 < z && z < 230.0) {
                    ok = 1;
                    target.x = -320.0f;
                }
            }
            break;
        }
        case ring_side::Near: {
            f64 z = (f64)w->point_120.z;
            if (z < 380.0 && 280.0 < z) {
                f64 x = (f64)w->point_120.x;
                if (-230.0 < x && x < 230.0) {
                    ok = 1;
                    target.z = 320.0f;
                }
            }
            break;
        }
        case ring_side::Left: {
            f64 x = (f64)w->point_120.x;
            if (x < 380.0 && 280.0 < x) {
                f64 z = (f64)w->point_120.z;
                if (-230.0 < z && z < 230.0) {
                    ok = 1;
                    target.x = 320.0f;
                }
            }
            break;
        }
        default:
            break;
        }
        if (ok) {
            anim = 3813;
            o->state_flags |= 0x2;
            aim = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
        } else {
            f64 z = (f64)w->point_120.z;
            s32 floor_side = dir / 2;
            if (528.0 < z) {
                switch (floor_side) {
                case ring_side::Far:
                    if (1150.0 < z) {
                        ok = 1;
                        target.z = 1210.0f;
                    }
                    break;
                case ring_side::Right:
                    if (74.0 < (f64)w->point_120.x) {
                        ok = 1;
                        target.x = 134.0f;
                    }
                    break;
                case ring_side::Left:
                    if ((f64)w->point_120.x < -74.0) {
                        ok = 1;
                        target.x = -134.0f;
                    }
                    break;
                default:  // 2 and negative: nothing
                    break;
                }
            } else {
                switch (floor_side) {
                case ring_side::Far:
                    if (428.0 < z) {
                        f64 x = (f64)w->point_120.x;
                        if (x < -174.0 || 174.0 < x) {
                            ok = 1;
                            target.z = 488.0f;
                        }
                    }
                    break;
                case ring_side::Right:
                    if (428.0 < (f64)w->point_120.x) {
                        ok = 1;
                        target.x = 488.0f;
                    }
                    break;
                case ring_side::Near:
                    if (z < -428.0) {
                        ok = 1;
                        target.z = -488.0f;
                    }
                    break;
                case ring_side::Left:
                    // ? -380 here where the other sides use 428 (constant 0x800E5820)
                    if ((f64)w->point_120.x < -380.0) {
                        ok = 1;
                        target.x = -488.0f;
                    }
                    break;
                default:
                    break;
                }
            }
            if (!ok)
                return 0;
            anim = 3815;
            o->state_flags |= 0x8;
            aim = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
            move_stat_count(w, 81);
            move_use_count(w);
        }
    }
    wrestler_set_anim(w, (s16)anim, 2);
    vec_xz_step(&w->pos, &target, 15, &w->step_vec);
    s16 half_dir = (s16)(dir / 2);
    o->dir = half_dir;
    w->dir = half_dir;
    // The original divides by a register (s4, 15 on every path) with IDO's checks, so it is RV_DIV here; it
    // cannot trap.
    w->turn_step = RV_DIV(angle_diff(aim, w->facing), 15);
    w->count_timer = 15;
    w->state_step = 4;
    return 1;
}

// N64 0x800BE908: states 0x0E / 0x10, the defender pushed along the ropes from a lock-up across them
// (g_cur_wrestler against g_cur_opponent): it plays the animation after the attacker's (opponent anim_id + 1),
// steered by the attacker's state_flags, then
// takes the hit and settles into state 0x2B.
// - Step 0: anim o->anim_id + 1, mode 3, step 1.
// - Step 1, at the animation's end: facing turned by 0x400 (-0x400 with the opponent's state_flags 0x1), anim
//   o->anim_id + 1, mode 1, step 2.
// - Step 2: opponent state_flags 0x2: anim o->anim_id + 1 (mode 3), step 3; 0x4: the same, step 4; otherwise
//   rope_push_blocked sets the opponent's state_flags 0x4 when it passes.
// - Step 3, at the end: stamp 39 (state 0x0E) / 40, apply_damage, move_aftermath_check.
// - Step 4, at the end: state 0x2B.
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8).
void state_0E_ropes_lockup_push_from_ring_defender_body() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    case 1: {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        // 0x400, or -0x400 when the attacker's state_flags has 0x1: (-(bit) & -1024) | 0x400.
        s32 turn = (s32)((-(s32)(g_cur_opponent->state_flags & 0x1) & -1024) | 0x400);
        s32 facing = angle_add(w->facing, turn);
        g_cur_wrestler->facing = facing;
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    }
    case 2: {
        Wrestler *o = g_cur_opponent;
        u16 opp_state_flags = o->state_flags;
        if (opp_state_flags & 0x2) {
            wrestler_set_anim(g_cur_wrestler, (s16)(o->anim_id + 1), 3);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        } else if (opp_state_flags & 0x4) {
            wrestler_set_anim(g_cur_wrestler, (s16)(o->anim_id + 1), 3);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 2);
        } else if ((u8)rope_push_blocked(g_cur_wrestler, o) != 0) {
            g_cur_opponent->state_flags |= 0x4;
        }
        break;
    }
    case 3: {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        // 0x0E apron_lockup_pushed
        wrestler_set_generic_move(w, (w->state == state::RopesLockupPushFromRingDefender) ? 39 : 40);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_wrestler, g_cur_wrestler, 2);
        break;
    }
    case 4: {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        break;
    }
    default:
        break;
    }
}

// N64 0x800C86C8: body of state 0x72 (hold for partner): holds the opponent for the partner to hit.
// - Step 0: flags_hi 0x10, animation 4261 (grapple_flags 0x10) or 4279 in mode 2, next step.
// - Step 1: at the animation's end, stores the distance to the opponent for this slot (0x800EB540),
//   animation 4263 (grapple_flags 0x10) or 4281 in mode 0, next step.
// - Step 2: without grapple_flags 0x10, flags_hi 0x04002000. If the opponent left state 0x73: pair_slot -1,
//   drops flags_lo 0x40000000, next step. Else hold_for_partner_walk; a new press of 0x10 or a decided
//   match sets state_flags 0x01; with state_flags 0x03 set: state_flags 0x04, flags_lo 0x10000000, next step.
// - Step 3: animation 4265 (grapple_flags 0x10), else 4283 (opponent in 0x73 and state_flags 0x01) or 4285,
//   mode 0, next step; step 4 runs in the same frame.
// - Step 4: flags_hi 0x10, keeps in the ring; at the animation's end pair_slot -1, drops flags_lo
//   0x40000000, anim_end_apply and state 0x2B at once.
// No Mercy: state_7F_rear_hold (0x80119E00).
void state_72_rear_hold_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    // lh state_step, below 5 unsigned (jump table 0x800E6910).
    switch (w->state_step) {
    case 0: {
        w = g_cur_wrestler;
        // The flag pair is ORed as one 64-bit mask; its flags_lo half is 0.
        w->flags_hi |= flags_hi::Busy;
        s32 anim = ((w->grapple_flags & grapple_flags::FromApron) == 0 ? 0x10B7 : 0) | 0x10A5;  // 4279 or 4261
        wrestler_set_anim(w, anim, 2);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        f32 dist = vec_xz_dist_angle(&w->pos, &g_cur_opponent->pos, nullptr);
        // 0x800EB540: f32 per slot, the hold distance.
        mem_wf32(0x800EB540u + 4u * (u32)(s32)(s8)g_cur_slot, dist);
        w = g_cur_wrestler;
        s32 anim = (w->grapple_flags & grapple_flags::FromApron) ? 4263 : 4281;
        wrestler_set_anim(w, anim, 0);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 2: {
        w = g_cur_wrestler;
        // The flag pair is ORed as one 64-bit mask; its flags_lo half is 0.
        if (!(w->grapple_flags & grapple_flags::FromApron))
            w->flags_hi |= flags_hi::RearHold | flags_hi::Holding;
        Wrestler *o = g_cur_opponent;
        if (o->state != state::RearHoldDefender) {  // 0x73
            w = g_cur_wrestler;
            w->pair_slot = -1;
            w->flags_lo &= ~flags_lo::PairLeader;  // the flags_hi half of the mask is all ones
            w->state_step = (s16)((u16)w->state_step + 1);
            return;
        }
        // The distance is passed as raw bits in a3 (lw).
        hold_for_partner_walk(g_cur_wrestler, o, g_cur_buttons,
                              mem_f32(0x800EB540u + 4u * (u32)(s32)(s8)g_cur_slot));
        if ((g_cur_pressed & btn::R) || match_play_stopped() != 0) {
            w = g_cur_wrestler;
            w->state_flags = (u16)(w->state_flags | 0x1);
        }
        w = g_cur_wrestler;
        u16 flags = w->state_flags;
        if ((flags & 0x3) == 0)
            return;
        w->state_flags = (u16)(flags | 0x4);
        // The flag pair is ORed as one 64-bit mask; its flags_hi half is 0.
        w->flags_lo |= flags_lo::RunAgain;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 3: {
        w = g_cur_wrestler;
        s32 anim = 4265;
        if (!(w->grapple_flags & grapple_flags::FromApron)) {
            anim = 4285;
            if (g_cur_opponent->state == state::RearHoldDefender && (w->state_flags & 0x1))  // 0x73
                anim = 4283;
        }
        wrestler_set_anim(w, anim, 0);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
    }
        // fall through
    case 4: {
        w = g_cur_wrestler;
        // The flag pair is ORed as one 64-bit mask; its flags_lo half is 0.
        w->flags_hi |= flags_hi::Busy;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_lo &= ~flags_lo::PairLeader;  // the flags_hi half of the mask is all ones
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        return;
    }
    default:
        return;
    }
}

// N64 0x800C9014: the carrier of the carry pair (state 0x74 carry; World Tour's state 0x66): picks the
// opponent up, walks with it (carry_walk) and puts it down, drops it, or ends in one of the endings signalled
// in its state_flags: 0x02 by the carried one (reversal), 0x04 by a dive or break-up hit on the carrier, 0x10 by one
// on the carried one.
// - Step 0: the carried slot (0x800EB550[slot]) = the opponent's slot; chance_roll(11) passes: 4288, step 1;
//   fails: 4304, step 6, state_flags 0x08 (the carried one escapes) (mode 3).
// - Step 1: follows the opponent; at the end 4290 (mode 1), state_flags 0x04 / 0x10 cleared, step 2.
// - Step 2: flags_hi 0x2000. state_flags 0x01, R (pressed 0x10) or the match decided: state_flags 0x01, 4292,
//   step 3. Else by state_flags: 0x10: 4302 / 4298 (flags_lo 0x08000000 set / clear), step 4; 0x04: 4294,
//   step 5; 0x02: the opponent's move animation 1; otherwise carry_walk with the carried record.
// - Steps 3 / 4: follow / stay in bounds; at the end state 0x2B and unpair.
// - Step 5: follows the carried record; at the end apply_damage(rec_c, rec_c, self), the frame, wrestler_settle_pose,
//   unpair.
// - Step 6: follows the opponent; at the end move 37 (wrestler_set_generic_move), apply_damage(self, opponent, self),
//   the frame, wrestler_settle_pose, unpair.
// No Mercy: state_81_carry (0x80125190).
void state_74_carry_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch (w->state_step) {
    case 0: {
        // 0x800EB550: s8 per slot, the slot of the wrestler being carried.
        mem_w8(0x800EB550 + (s32)(s8)g_cur_slot, g_cur_opp_slot);
        s32 anim;
        if (chance_roll(w, o, 11) != 0) {
            w->state_step++;
            anim = 4288;
        } else {
            anim = 4304;
            w->state_step = 6;
            w->state_flags |= 0x8;
        }
        wrestler_set_anim(w, anim, 3);
        return;
    }
    case 1:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 4290, 1);
        w->state_flags &= 0xFFEB;
        w->state_step++;
        return;
    case 2: {
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        if ((w->state_flags & 0x1) || (g_cur_pressed & btn::R) || match_play_stopped() != 0) {
            w->state_flags |= 0x1;
            wrestler_set_anim(w, 4292, 1);
            w->state_step++;
            return;
        }
        u16 flags = w->state_flags;
        if (flags & 0x10) {
            s32 anim = (w->flags_lo & flags_lo::FromBehind) ? 4302 : 4298;
            wrestler_set_anim(w, anim, 1);
            w->state_step = 4;
            return;
        }
        if (flags & 0x4) {
            wrestler_set_anim(w, 4294, 1);
            w->state_step = 5;
            return;
        }
        if (flags & 0x2) {
            wrestler_set_anim(w, move_anim_id(o, 1), 1);
            return;
        }
        s32 carried = mem_s8(0x800EB550 + (s32)(s8)g_cur_slot);
        // The original does not check the carried slot.
        if ((u32)carried >= 4) RV_UNDECOMPILED("state_74_carry_attacker_body: carried slot out of range");
        carry_walk(w, &g_wrestlers[carried], g_cur_buttons);
        return;
    }
    case 3:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        break;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        break;
    case 5: {
        s32 carried = mem_s8(0x800EB550 + (s32)(s8)g_cur_slot);
        // The original does not check the carried slot.
        if ((u32)carried >= 4) RV_UNDECOMPILED("state_74_carry_attacker_body: carried slot out of range");
        pair_follow(w, &g_wrestlers[carried], nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        break;
    }
    case 6:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 37);
        apply_damage(w, o, w);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        break;
    default:
        return;
    }
    // Unpair.
    w->pair_slot = -1;
    w->flags_hi &= 0xFFFFFFFFu;
    w->flags_lo &= ~flags_lo::PairLeader;
}

// N64 0x800C94CC: the one being carried (state 0x75 carry_carried; World Tour's state 0x67): follows the
// carrier, mashes to get free, and signals the carrier through the carrier's state_flags.
// - Step 0: the carrier's state_flags 0x08 (escaped at the pick-up): 4305, step 6; else 4289, step 1 (mode 3).
// - Step 1: at the end 4291 (mode 1), escape = escape_time(6), mash_count(self, 0, 0), step 2.
// - Step 2: flags_hi 0x4000, follows the carrier. By the carrier's state_flags: 0x01: 4293, step 3; 0x10:
//   4303 / 4299 (own flags_lo 0x08000000), step 4; 0x04: 4295, step 5; 0x02: the move animation 0, the pair
//   0x53 / 0x54 the other way round (self takes the carrier); otherwise recover_tick: free with 0x800FAF78
//   set clears escape; else flags_lo 0x09 sets the carrier's state_flags 0x01, otherwise its 0x02 and move 143.
// - Step 4: stays in bounds; at the end opponent = third_slot, apply_damage(rec_c, rec_c, self), the frame,
//   wrestler_settle_pose, move_aftermath_check(rec_c, self, 2).
// - Steps 3 / 5 / 6: follow the carrier; at the end state 0x2B.
// No Mercy: state_82_carried (0x801254C4).
void state_75_carry_defender_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (o->state_flags & 0x8) {
            anim = 4305;
            w->state_step = 6;
        } else {
            anim = 4289;
            w->state_step++;
        }
        wrestler_set_anim(w, anim, 3);
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 4291, 1);
        w->escape = escape_time(w, o, 6);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    case 2: {
        w->flags_hi |= flags_hi::Held;
        w->flags_lo |= 0;
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        u16 flags = o->state_flags;
        if (flags & 0x1) {
            wrestler_set_anim(w, 4293, 1);
            w->state_step++;
            return;
        }
        if (flags & 0x10) {
            s32 anim = (w->flags_lo & flags_lo::FromBehind) ? 4303 : 4299;
            wrestler_set_anim(w, anim, 1);
            w->state_step = 4;
            return;
        }
        if (flags & 0x4) {
            wrestler_set_anim(w, 4295, 1);
            w->state_step = 5;
            return;
        }
        if (flags & 0x2) {
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_state(w, state::CarryMoveAttacker);  // 0x53
            wrestler_set_state(o, state::CarryMoveDefender);  // 0x54
            w->flags_hi |= 0;
            w->flags_lo |= flags_lo::PairLeader;
            o->flags_hi &= 0xFFFFFFFFu;
            o->flags_lo &= ~flags_lo::PairLeader;
            w->pair_slot = (s8)g_cur_opp_slot;
            o->pair_slot = -1;
            o->pair_other = (s8)g_cur_slot;
            o->opponent = (s8)g_cur_slot;
            move_stat_count(w, 0);
            move_use_count(w);
            return;
        }
        if (recover_tick(w, g_cur_pressed) == 0)
            return;
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed?)
        if (mem_s8(A_CUR_STICK_PUSHED) != 0) {
            w->escape = 0;
            return;
        }
        if (w->flags_lo & flags_lo::Noncombatant) {
            o->state_flags |= 0x1;
            return;
        }
        o->state_flags |= 0x2;
        wrestler_start_move(w, (s8)g_cur_slot, 143);
        return;
    }
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        w->opponent = w->third_slot;
        apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        move_aftermath_check(g_cur_rec_c, w, 2);
        return;
    case 3:
    case 5:
    case 6:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}

// N64 0x800CD990: the attacker's lock-up pose and place, by its own grapple_flags: the facing to turn to
// (s32 per slot at 0x800EB600), the frames to turn over (s16 per slot at 0x800EB620), the animation
// (mode 2) and the turn per frame; count_timer cleared. The defender's side is grapple_defender_anim
// (0x800CDC04), which reads this facing.
// - The facing starts as the angle from w's point_120 to o's, the offset from o's point_120 as
//   (0, distance, dz) from vec_xz_dist_angle, 6 frames.
// - grapple_flags 0x400 the front lock-up (3722, 73.5), 0x40 the rear hold (3726, 53.5), 0x80 the corner
//   (3730, 72.1, o's facing turned half round), 0x100 the defender on the apron (3734, 76.0, the side
//   angle at 0x800E3C90 by o's ring_zone), 0x200 the attacker on the apron (3738, own facing, no slide:
//   step_vec x / z cleared), 0x40000 strong vs strong (3764, 80.0, 10 frames), 0x100000 the clash (3720).
// - Without 0x200: slides to the offset from o's point_120 at the facing turned half round, then moves
//   the position by point_120 - pos (onto point_120).
// No Mercy: grapple_anim_attacker (0x80127DCC).
void grapple_anim_attacker(Wrestler *w, Wrestler *o) {
    s8 slot = (s8)w->slot;
    struct {
        Vec3 off;   // dx, distance, dz: used as the offset (x cleared, z replaced by the flags)
        s32 angle;  // sp+28
    } rec;  // sp+16: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&w->point_120, &o->point_120, &rec);
    u32 facing_at = A_LOCKUP_ATT_FACING + 4u * (u32)(s32)slot;  // s32 per slot: the attacker's lock-up facing
    u32 frames_at = A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)slot;  // s16 per slot: the attacker's turn frames
    mem_w32(facing_at, (u32)rec.angle);
    rec.off.x = 0.0f;  // stored as integer zero
    mem_w16(frames_at, 6);
    // ? The original keeps the animation in s2 and leaves it as the caller had it when no flag below
    // is set; 0 here.
    s32 anim = 0;
    if (w->grapple_flags & grapple_flags::Lockup) {  // the front lock-up
        rec.off.z = 73.5f;
        anim = 3722;
    }
    if (w->grapple_flags & grapple_flags::Rear) {  // the rear hold
        rec.off.z = 53.5f;
        anim = 3726;
    }
    if (w->grapple_flags & grapple_flags::CornerSlumped) {  // in the corner: facing the opponent's facing turned half round
        mem_w32(facing_at, (u32)angle_add(o->facing, 2048));
        rec.off.z = 72.1f;  // 0x42903333
        anim = 3730;
    }
    if (w->grapple_flags & grapple_flags::DefenderOnApron) {  // the defender on the apron: the side's angle by its ring_zone
        mem_w32(facing_at, mem_u32(A_SIDE_ANGLES + 4u * (u32)(s32)o->ring_zone));  // the side angles
        rec.off.z = 76.0f;
        anim = 3734;
    }
    if (w->grapple_flags & grapple_flags::AttackerOnApron) {  // the attacker on the apron: keeps its facing, no slide
        mem_w32(facing_at, (u32)w->facing);
        anim = 3738;
        w->step_vec.x = 0.0f;  // stored as integer zero
        w->step_vec.z = 0.0f;
    }
    if (w->grapple_flags & grapple_flags::LockupStruggle) {  // strong vs strong
        rec.off.z = 80.0f;
        anim = 3764;
        mem_w16(frames_at, 10);
    }
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Clash)  // the clash
        anim = 3720;
    if (!(flags & grapple_flags::AttackerOnApron)) {
        Vec3 target;  // sp+32
        point_at_offset(&o->point_120, &rec.off, angle_add(mem_s32(facing_at), 2048), &target);
        wrestler_slide_to(w, &target, mem_s16(frames_at));
        // The position moved by point_120 - pos, onto point_120 (into the same stack record)
        vec_sub(&w->pos, &w->point_120, &rec.off);
        wrestler_translate(w, &rec.off);
    }
    s32 turn = angle_diff(mem_s32(facing_at), w->facing);
    w->turn_step = RV_DIV(turn, (s32)mem_s16(frames_at));  // the original traps on 0
    wrestler_set_anim(w, (s16)anim, 2);
    w->count_timer = 0;
}

// N64 0x800CDEE4: the frames of the lock-up struggle: 30 against an opponent with flags_lo 0x80000;
// else 60, 90 with w's grapple_flags 0x2, 60 again with grapple_flags 0x300.
// No Mercy: lockup_time_limit (0x80128328).
s32 grapple_struggle_frames(Wrestler *w, Wrestler *o) {
    // ? The original also masks o->flags_hi with 0 (a 64-bit test of flags_hi:flags_lo); always false.
    if (o->flags_lo & flags_lo::FinisherMode)
        return 30;
    s32 frames = 60;
    if (w->grapple_flags & grapple_flags::Strong)
        frames = 90;
    if (w->grapple_flags & grapple_flags::AcrossRopes)
        frames = 60;
    return frames;
}

// N64 0x800CEAE0: whether the midpoint (x/z) of two of w's joint points (+0xEC and +0x16C) touches
// target: within target's joint radius 3 + 10 of target's point +0x8C, or within 0.8 x radius 1 + 10 of
// target->point_120.
u8 grapple_hand_reach(Wrestler *w, Wrestler *target) {
    Vec3 mid;  // sp+16
    f32 joint7_x = w->joints[7].x;
    mid.x = (f32)((f64)(w->joints[15].x - joint7_x) * 0.5 + (f64)joint7_x);  // f64 0.5 at 0x800E6A10
    f32 joint7_z = w->joints[7].z;
    mid.z = (f32)((f64)(w->joints[15].z - joint7_z) * 0.5 + (f64)joint7_z);
    mid.y = 0.0f;  // ? the original leaves sp+20 unset; point_in_reach reads x and z only
    u32 radii = A_JOINT_RADIUS + 92u * (u32)(s32)(s8)target->slot;  // target's joint radii (wrestler_bbox)
    f32 reach = (f32)((f64)mem_f32(radii + 0xC) + 10.0);  // f64 10.0 at 0x800E6A18
    if (point_in_reach(&mid, (const Vec3 *)&wf<f32>(target, 0x8C), reach, nullptr))
        return 1;
    reach = (f32)((f64)mem_f32(radii + 0x4) * 0.8 + 10.0);  // f64 0.8 at 0x800E6A20
    return point_in_reach(&mid, &target->point_120, reach, nullptr) != 0 ? 1 : 0;
}

// N64 0x800CF3A0: body of state 0x45 (grapple, the attacker's side of the lock-up), by state_step.
// - 0: clears flags_lo 0x07800000, grapple_anim_attacker, on to 1.
// - 1: the turn and slide into the lock-up for the frames at 0x800EB620; then the facing at 0x800EB600
//   and, for the clash (grapple_flags 0x100000), on to 8; else the struggle frames, on to 2.
// - 2: grapple_timer with the d-pad word of the slot: 1 sets state_flags 0x2 and on to 3, 2 sets 0x1
//   and step 7, 3 sets 0x8 and step 10.
// - 3/4: the move input (lockup_input): 2 back to 2 clearing state_flags 0x2; 3 sets 0x4 and plays the
//   opponent's move animation; 0 with grapple_flags 0x80 and move 0x100000 plays 3777 (on to 5), else step 6
//   with flags_lo 0x10000000.
// - 5: on to 6 at the animation's last frame.
// - 6: the move animation (mode 1 with grapple_flags 0xC0, else 3), state 0x49 (attack move).
// - 7: follows the pair (unless grapple_flags 0x380); at the animation's end clears pair_slot and flags_lo
//   0x40000000, then 4142 and step 9 with grapple_flags 0x100, else wrestler_settle_pose.
// - 8: at the end, the move's stamp and hit, then 3727.
// - 9: at the end, wrestler_settle_pose.
// - 10: 3744, clears state_flags 0x8, on to 11.
// - 11: follows the pair; at the end grapple_flags 0x40, the struggle frames, 3726, back to 2.
// No Mercy: state_51_grapple_attacker (0x80127390).
void state_45_lockup_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // ? The original also ANDs flags_hi with 0xFFFFFFFF and stores it back.
        w->flags_lo &= ~flags_lo::ReversalState;
        grapple_anim_attacker(w, g_cur_opponent);
        w->state_step++;
        // fall through
    case 1: {
        Wrestler *o = g_cur_opponent;
        s8 slot = (s8)w->slot;
        s32 done;
        if ((s16)w->count_timer < mem_s16(A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)slot)) {  // the turn frames
            wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
            if (w->grapple_flags & grapple_flags::Lockup)  // the front lock-up: kept in bounds against the opponent
                keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE);
            w->count_timer++;
            done = 0;
        } else {
            w->facing = mem_s32(A_LOCKUP_ATT_FACING + 4u * (u32)(s32)slot);  // the lock-up facing
            if (w->grapple_flags & grapple_flags::Clash)  // the clash
                w->state_step = 7;      // (8 after the increment below)
            else
                w->count_timer = (u16)grapple_struggle_frames(w, o);
            done = 1;
        }
        if (done)
            w->state_step++;
        break;
    }
    case 2: {
        // 0x800FAF78: the s8 input byte; 0x800FAF8E: the d-pad word, u16 per slot
        s16 timer_result = grapple_timer(w, g_cur_buttons, g_cur_pressed, mem_s8(A_CUR_STICK_PUSHED),
                                         A_DPAD_WORD + 2u * (u32)(s32)(s8)g_cur_slot);
        if (timer_result == 0)
            break;
        if (timer_result == 2) {
            w->state_step = 7;
            w->state_flags |= 0x1;
        } else if (timer_result < 3) {
            if (timer_result == 1) {
                w->state_flags |= 0x2;
                w->state_step++;
            }
        } else if (timer_result == 3) {
            w->state_step = 10;
            w->state_flags |= 0x8;
        }
        break;
    }
    case 3:
        w->state_step++;
        // fall through
    case 4: {
        s16 input_result = lockup_input(w, g_cur_opponent, mem_u16(A_DPAD_WORD + 2u * (u32)(s32)(s8)g_cur_slot));
        if (input_result != 0) {
            if (input_result == 2) {
                w->state_flags &= 0xFFFD;
                w->state_step -= 2;
            }
            if (input_result == 3) {
                w->state_flags |= 0x4;
                s16 anim = move_anim_id(g_cur_opponent, 1);
                wrestler_set_anim(w, anim, 1);
            }
            break;
        }
        if ((w->grapple_flags & grapple_flags::CornerSlumped) && (w->move & 0x100000)) {
            // ? The original loads the 64-bit word at attrs+0x38, masks it with 0x10 and drops the result.
            (void)(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x10);
            wrestler_set_anim(w, 3777, 1);
            w->state_step++;
        } else {
            w->state_step = 6;
            // ? The original also ORs flags_hi with 0.
            w->flags_lo |= flags_lo::RunAgain;
        }
        break;
    }
    case 5:
        if (w->anim_frames_left == 1)
            w->state_step++;
        break;
    case 6:
        if (w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::Rear)) {
            s16 anim = move_anim_id(w, 0);
            wrestler_set_anim(w, anim, 1);
        } else {
            s16 anim = move_anim_id(w, 0);
            wrestler_set_anim(w, anim, 3);
        }
        wrestler_set_state(w, state::MoveAttacker);  // attack move (0x49)
        break;
    case 7:
        if (!(w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))
            pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        w->pair_slot = -1;
        // ? The original also ANDs flags_hi with 0xFFFFFFFF.
        w->flags_lo &= ~flags_lo::PairLeader;
        if (w->grapple_flags & grapple_flags::DefenderOnApron) {
            wrestler_set_anim(w, 4142, 3);
            w->state_step = 9;
        } else {
            wrestler_settle_pose(w);
        }
        break;
    case 8:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_generic_move(w, 0);
        apply_damage(w, g_cur_opponent, w);
        anim_end_apply(w);
        wrestler_set_anim(w, 3727, 1);
        break;
    case 9:
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        break;
    case 10:
        wrestler_set_anim(w, 3744, 3);
        w->state_flags &= 0xFFF7;
        w->state_step++;
        break;
    case 11:
        pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        w->grapple_flags |= grapple_flags::Rear;
        // grapple_struggle_frames inlined in the original (with the grapple_flags just set)
        w->count_timer = (u16)grapple_struggle_frames(w, g_cur_opponent);
        wrestler_set_anim(w, 3726, 1);
        w->state_step = 2;
        break;
    default:
        break;
    }
}

// N64 0x800CFA50: body of state 0x46 (grappled, the defender's side of the lock-up), by state_step;
// follows the attacker's state_flags.
// - 0: clears flags_lo 0x07800000, grapple_defender_anim, count_timer 0, on to 1.
// - 1: the reversal input; the turn (and, with the attacker's grapple_flags 0x200, the slide) for the frames at
//   0x800EB628; then the facing at 0x800EB610, step 7 (+1) for the clash, on to 2.
// - 2: the reversal input; attacker's state_flags 0x1: its animation + 1 and step 7; 0x2: on to 3;
//   0x8: step 9.
// - 3/4: back to 2 while the attacker is in state 0x45 without state_flags 0x2; 0x4: the move (w to state
//   0x49, the attacker to 0x4A, the pair swapped: the reversal); the attacker's grapple_flags 0x80 with move
//   0x100000: 3778, on to 5; else step 6 with flags_lo 0x10000000.
// - 5: on to 6 at the animation's last frame.
// - 6: the attacker's move animation, state 0x4A.
// - 7: follows the pair (unless the attacker's grapple_flags 0x380); at the end state 0x2B now.
// - 8: at the end 3726, both clear flags_lo 0x07800000, wrestler_pair_set_state_move 0x45 / 0x46 (the roles
//   swapped), both at step 2, the struggle frames 90 / 60.
// - 9: 3745, on to 10.
// - 10: follows the pair; at the end 3727, back to 2.
// No Mercy: state_52_grapple_defender (0x801278C4).
void state_46_lockup_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // ? The original also ANDs flags_hi with 0xFFFFFFFF and stores it back.
        w->flags_lo &= ~flags_lo::ReversalState;
        grapple_defender_anim(w, g_cur_opponent);
        w->count_timer = 0;
        w->state_step++;
        // fall through
    case 1: {
        grapple_defender_input(w, g_cur_opponent, g_cur_pressed);
        Wrestler *o = g_cur_opponent;
        s8 slot = (s8)w->slot;
        w->count_timer++;
        s32 done;
        if (mem_s16(A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)slot) < (s16)w->count_timer) {  // the turn frames
            w->facing = mem_s32(A_LOCKUP_DEF_FACING + 4u * (u32)(s32)slot);  // the facing to reach
            if (o->grapple_flags & grapple_flags::Clash)  // the clash
                w->state_step = 7;      // (8 after the increment below)
            done = 1;
        } else {
            if (o->grapple_flags & grapple_flags::AttackerOnApron)  // the attacker on the apron: the slide
                wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
            done = 0;
        }
        if (done)
            w->state_step++;
        break;
    }
    case 2: {
        grapple_defender_input(w, g_cur_opponent, g_cur_pressed);
        Wrestler *o = g_cur_opponent;
        w->count_timer++;
        if (o->state_flags & 0x1) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 1);
            w->state_step = 7;
        }
        if (g_cur_opponent->state_flags & 0x2)
            w->state_step++;
        if (g_cur_opponent->state_flags & 0x8)
            w->state_step = 9;
        break;
    }
    case 3:
        w->state_step++;
        // fall through
    case 4: {
        Wrestler *o = g_cur_opponent;
        if (o->state == state::LockupAttacker && !(o->state_flags & 0x2)) {  // the attacker still in grapple (0x45)
            w->state_step -= 2;
            break;
        }
        if (o->state_flags & 0x4) {
            s16 anim = move_anim_id(w, 0);
            wrestler_set_anim(w, anim, 1);
            wrestler_set_state(w, state::MoveAttacker);               // attack move (0x49)
            wrestler_set_state(g_cur_opponent, state::MoveDefender);  // receive move (0x4A)
            // ? The original also ORs flags_hi with 0 and ANDs the opponent's with 0xFFFFFFFF.
            w->flags_lo |= flags_lo::PairLeader;
            g_cur_opponent->flags_lo &= ~flags_lo::PairLeader;
            w->pair_slot = (s8)g_cur_opp_slot;
            g_cur_opponent->pair_slot = -1;
            g_cur_opponent->pair_other = (s8)g_cur_slot;
            w->grapple_flags = g_cur_opponent->grapple_flags;
            break;
        }
        if ((o->grapple_flags & grapple_flags::CornerSlumped) && (o->move & 0x100000)) {
            // ? The original loads the 64-bit word at the attacker's attrs+0x38, masks it with 0x10 and
            // drops the result.
            (void)(mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & 0x10);
            wrestler_set_anim(w, 3778, 1);
            w->state_step++;
        } else {
            w->state_step = 6;
            // ? The original also ORs flags_hi with 0.
            w->flags_lo |= flags_lo::RunAgain;
        }
        break;
    }
    case 5:
        if (w->anim_frames_left == 1)
            w->state_step++;
        break;
    case 6: {
        Wrestler *o = g_cur_opponent;
        if (o->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::Rear)) {
            s16 anim = move_anim_id(o, 1);
            wrestler_set_anim(w, anim, 1);
        } else {
            s16 anim = move_anim_id(o, 1);
            wrestler_set_anim(w, anim, 3);
        }
        wrestler_set_state(w, state::MoveDefender);  // receive move (0x4A)
        break;
    }
    case 7:
        if (!(g_cur_opponent->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))
            pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle (0x2B)
        break;
    case 8: {
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_anim(w, 3726, 1);
        Wrestler *o = g_cur_opponent;
        // ? The original also ANDs both flags_hi words with 0xFFFFFFFF.
        w->flags_lo &= ~flags_lo::ReversalState;
        o->flags_lo &= ~flags_lo::ReversalState;
        // w to grapple (0x45), the opponent to grappled (0x46)
        wrestler_pair_set_state_move(w, state::LockupAttacker, o, state::LockupDefender);
        w = g_cur_wrestler;
        o = g_cur_opponent;
        w->state_step = 2;
        o->state_step = 2;
        o->count_timer = 0;
        u32 kept = o->grapple_flags & (grapple_flags::Lockup | grapple_flags::Strong);
        o->grapple_flags = kept;
        w->grapple_flags = kept | grapple_flags::Rear;
        // grapple_struggle_frames' tail, inlined
        if (w->grapple_flags & grapple_flags::Strong)
            w->count_timer = 90;
        else
            w->count_timer = 60;
        break;
    }
    case 9:
        wrestler_set_anim(w, 3745, 3);
        w->state_step++;
        break;
    case 10:
        pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        w->count_timer = 0;
        // ? The original also ANDs flags_hi with 0xFFFFFFFF.
        w->flags_lo &= ~flags_lo::ReversalState;
        wrestler_set_anim(w, 3727, 1);
        w->state_step = 2;
        break;
    default:
        break;
    }
}

// N64 0x800D00FC: the grapple-input step of a holding wrestler w against o: by w's
// hold flags (grapple_flags) and the d-pad / button bits `dpad`, sets a move (wrestler_start_move) or a pair state.
// Returns 0 (move set), 1 (pair state set), 2 (no input taken), 3 (grapple_reversal_start turned it into a
// reversal).
// - grapple_flags 0x40: dpad 0x8 -> pair states 116 / 117; 0x20 -> 114 / 115.
// - grapple_flags 0x300: with 0x200000 a move 126 / 130 (by 0x100); dpad 0xC000 a move 124/125 or 128/129 (by 0x100 and
//   0x2), then the reversal check, then (move bits 0x1800 and flags_lo 0x80) pair states 77 / 78; dpad 0x4 pair
//   states 13 / 14 or 15 / 16.
// - grapple_flags 0x80: with 0x200000 move 110; dpad 0xC000 a move 90 / 95 / 100 / 105, then the reversal check.
// - dpad 0x4 without grapple_flags 0x300 / 0x40: pair states 11 / 12.
// - grapple_flags 0x400: 0x200003 -> moves 58 / 65; 0x1 with both 0xC000 bits on an o without flags_lo 0x9 -> moves 60
//   / 67 (slot argument o's); attrs +0x3C bit 0x1 with grapple_flags & 0x42 == 2 and dpad 0x4000 -> pair states 75 /
//   76; else dpad 0xC000 a move from the u16 tables at 0x800E3C38 (grapple_flags 0x40) or 0x800E3C20, then move bits
//   0x1800 with flags_lo 0x40 -> reversal check, else pair states 77 / 78; move bits 0x1800 without -> that move + 5.
// No Mercy: lockup_input (0x8012888C).
s16 lockup_input(Wrestler *w, Wrestler *o, u16 dpad) {
    if (w->grapple_flags & grapple_flags::Rear) {
        if (dpad & btn::CUp) {
            wrestler_pair_set_state_move(w, state::CarryAttacker, o, state::CarryDefender);
            return 1;
        }
        if (dpad & btn::L) {
            wrestler_pair_set_state_move(w, state::RearHoldAttacker, o, state::RearHoldDefender);
            return 1;
        }
    }
    u32 hold_flags = w->grapple_flags;
    if (hold_flags & grapple_flags::AcrossRopes) {
        if (hold_flags & grapple_flags::FinisherCalled) {
            s16 move = (hold_flags & grapple_flags::DefenderOnApron) ? 126 : 130;
            wrestler_start_move(w, (s8)w->slot, move);
            return 0;
        }
        if (dpad & (btn::A | btn::B)) {
            s16 move;
            if (hold_flags & grapple_flags::DefenderOnApron)
                move = (s16)(((hold_flags & grapple_flags::Strong) ? 0x7D : 0) | 0x7C);
            else
                move = (s16)(((hold_flags & grapple_flags::Strong) ? 0x81 : 0) | 0x80);
            wrestler_start_move(w, (s8)w->slot, move);
            move_stat_count(w, 0);
            if (grapple_reversal_start(w, o))
                return 3;
            if (!(w->move & 0x1800))
                return 0;
            if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {
                wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
                return 1;
            }
            return 0;
        }
        if (dpad & btn::CDown) {
            if (hold_flags & grapple_flags::DefenderOnApron)
                wrestler_pair_set_state_move(w, state::RopesLockupPushFromRingAttacker, o,
                                             state::RopesLockupPushFromRingDefender);
            else
                wrestler_pair_set_state_move(w, state::RopesLockupPushFromApronAttacker, o,
                                             state::RopesLockupPushFromApronDefender);
            return 1;
        }
        hold_flags = w->grapple_flags;
    }
    if (hold_flags & grapple_flags::CornerSlumped) {
        if (hold_flags & grapple_flags::FinisherCalled) {
            wrestler_start_move(w, (s8)w->slot, 110);
            move_stat_count(w, 0);
            return 0;
        }
        if (dpad & (btn::A | btn::B)) {
            s16 move;
            if (hold_flags & grapple_flags::Strong)
                move = (dpad & btn::A) ? 100 : 105;
            else
                move = (dpad & btn::A) ? 90 : 95;  // (-(no 0x8000) & 0x5F) | 0x5A
            wrestler_start_move(w, (s8)w->slot, move);
            move_stat_count(w, 0);
            return grapple_reversal_start(w, o) ? 3 : 0;
        }
    }
    if (dpad & btn::CDown) {
        u32 whip_flags = w->grapple_flags;
        if (!(whip_flags & grapple_flags::AcrossRopes) && !(whip_flags & grapple_flags::Rear)) {
            wrestler_pair_set_state_move(w, state::IrishWhipAttacker, o, state::IrishWhipRunner);
            return 1;
        }
    }
    u32 lockup_flags = w->grapple_flags;
    if (!(lockup_flags & grapple_flags::Lockup))
        return 2;
    if ((lockup_flags & (grapple_flags::FinisherCalled | grapple_flags::Strong | grapple_flags::FinisherMode)) == (grapple_flags::FinisherCalled | grapple_flags::Strong | grapple_flags::FinisherMode)) {
        s16 move = (lockup_flags & grapple_flags::Rear) ? 65 : 58;
        wrestler_start_move(w, (s8)w->slot, move);
        move_stat_count(w, 0);
        return 0;
    }
    if ((lockup_flags & grapple_flags::FinisherMode) && (dpad & (btn::A | btn::B)) == (btn::A | btn::B) && !((o->flags_hi & 0) || (o->flags_lo & flags_lo::Noncombatant))) {
        s16 move = (lockup_flags & grapple_flags::Rear) ? 67 : 60;
        wrestler_start_move(w, (s8)o->slot, move);  // lb 0(o): o's slot
        move_stat_count(w, 0);
        return 0;
    }
    // attrs +0x38 / +0x3C: a 64-bit bit word; bit 0x1 of the low half.
    if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0) || (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x1)) {
        if ((w->grapple_flags & (grapple_flags::Rear | grapple_flags::Strong)) == grapple_flags::Strong && (dpad & btn::B)) {
            wrestler_pair_set_state_move(w, state::StrikeExchangeAttacker, o, state::StrikeExchangeDefender);
            return 1;
        }
    }
    if (!(dpad & (btn::A | btn::B)))
        return 2;
    u32 table_flags = w->grapple_flags;
    u32 entry;
    if (table_flags & grapple_flags::Rear) {
        // u16 [2][2][2] at 0x800E3C38: by grapple_flags 0x2, no 0x8000, any of 0xF00.
        entry = 0x800E3C38u + ((table_flags << 2) & 0x8) + ((dpad & btn::A) == 0 ? 4u : 0u) + ((dpad & btn::DPad) != 0 ? 2u : 0u);
    } else {
        // u16 [2][2][3] at 0x800E3C20: by grapple_flags 0x2, no 0x8000, then 0x800 -> 1, else dpad bit 0x400 -> 2, else
        // 0.
        u32 row = (table_flags >> 1) & 0x1;
        u32 without_a = (dpad & btn::A) == 0 ? 1u : 0u;
        u32 column = (dpad & btn::DUp) ? 1u : (((u32)dpad >> 9) & 0x2);
        entry = 0x800E3C20u + row * 12u + without_a * 6u + column * 2u;
    }
    u16 move = mem_u16(entry);
    wrestler_start_move(w, (s8)w->slot, (s16)move);
    if (w->move & 0x1800) {
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::InRing)) {
            move_stat_count(w, 0);
            if (grapple_reversal_start(w, o))
                return 3;
            wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
            return 1;
        }
        wrestler_start_move(w, (s8)w->slot, (s16)(move + 5));
    }
    move_stat_count(w, 0);
    if (grapple_reversal_start(w, o))
        return 3;
    return 0;
}

// N64 0x800D05E4: the reversal check after w set a grapple move on o: when o has flags_lo 0x02000000 and
// w's move has bit 0x1, o takes the move over.
// - grapple_flags 0x400 with 0x40: o's move 68, or 69 with grapple_flags 0x2 (o's grapple_flags then set to 2).
// - grapple_flags 0x400 without 0x40, or 0x80: o gets flags_lo 0x01000000 and a move from
//   move_anim_offset(w, o) in w's slot, return 0.
// - Else 127 (0x100) / 131 (0x200) / w->stat_category (neither).
// - The taken-over move is started with move_stat_count(o, 0) and returns 1.
// No Mercy: grapple_reversal_start (0x80128F5C).
u8 grapple_reversal_start(Wrestler *w, Wrestler *o) {
    u32 o_hi = o->flags_hi;
    u32 o_lo = o->flags_lo;
    if (!((o_hi & 0) || (o_lo & flags_lo::LockupReversal)))
        return 0;
    if (!(w->move & 0x1))
        return 0;
    u32 hold_flags = w->grapple_flags;
    s16 move = 0;
    bool take_over;
    if (hold_flags & grapple_flags::Lockup) {
        if (hold_flags & grapple_flags::Rear) {
            if (hold_flags & grapple_flags::Strong) {
                move = 69;
                o->grapple_flags = grapple_flags::Strong;
            } else {
                move = 68;
            }
            take_over = true;
        } else {
            take_over = false;
        }
    } else if (hold_flags & grapple_flags::CornerSlumped) {
        take_over = false;
    } else {
        // With neither 0x100 nor 0x200 the original passes whatever a2 holds on entry (not an argument). Its only
        // caller, lockup_input, always calls move_stat_count(w, 0) just before; that is a leaf whose last a2 is the
        // value it stores (sh) to w->stat_category (+0x388), and nothing in between touches a2 or that field.
        move = w->stat_category;
        if (hold_flags & grapple_flags::DefenderOnApron)
            move = 127;
        if (hold_flags & grapple_flags::AttackerOnApron)
            move = 131;
        take_over = true;
    }
    if (!take_over) {
        o->flags_hi = o_hi | 0;
        o->flags_lo = o_lo | flags_lo::MoveReversal;
        s16 reversal_move = move_anim_offset(w, o);
        wrestler_start_move(o, (s8)w->slot, reversal_move);
        return 0;
    }
    wrestler_start_move(o, (s8)o->slot, move);
    move_stat_count(o, 0);
    return 1;
}

// N64 0x800D0804: body of state 0x47 (the attacker's side of the test of strength: the press counts
// decide, spirit only who is pushed back in between), by state_step.
// Every frame: flags_hi 0x10 and kept in bounds against the opponent (4.0).
// - 0: grapple_anim_attacker, move_stat_count(61), on to 1.
// - 1: the turn and slide for the frames at 0x800EB620; then the facing at 0x800EB600; the clash gives
//   step 7 (+1), else the struggle frames; on to 2.
// - 2: at the end 3766, the mash count reset, 30 frames, on to 3.
// - 3: counts presses; past the 30 frames state_flags 0x1. At the animation's end: with 0x1 set
//   (state_flags 0x2), unless the weaker one's (lower spirit) attrs word bit 0 is set, 0x4 (and 0x8
//   when w is the weaker): then 3769 (0x8) / 3768 and on to 4, else step 5; without 0x1 the animation
//   restarts.
// - 4: counts presses; on to 5 at the end.
// - 5: w's count against the opponent's: lower, state_flags 0x10, the opponent's move 132 and its
//   animation; else w's move 132, its animation and state 0x53 now.
void state_47_lockup_struggle_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    // ? The original also ORs flags_lo with 0.
    w->flags_hi |= flags_hi::Busy;
    keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
    w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_anim_attacker(w, g_cur_opponent);
        move_stat_count(w, 61);
        w->state_step++;
        // fall through
    case 1: {
        Wrestler *o = g_cur_opponent;
        s8 slot = (s8)w->slot;
        s32 done;
        if ((s16)w->count_timer < mem_s16(A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)slot)) {  // the turn frames
            wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
            if (w->grapple_flags & grapple_flags::Lockup)
                keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE);
            w->count_timer++;
            done = 0;
        } else {
            w->facing = mem_s32(A_LOCKUP_ATT_FACING + 4u * (u32)(s32)slot);  // the lock-up facing
            if (w->grapple_flags & grapple_flags::Clash)
                w->state_step = 7;  // (8 after the increment below)
            else
                w->count_timer = (u16)grapple_struggle_frames(w, o);
            done = 1;
        }
        if (done)
            w->state_step++;
        break;
    }
    case 2:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, 3766, 1);
        mash_count(w, 0, 0);
        w->count_timer = 30;
        w->state_step++;
        break;
    case 3: {
        mash_count(w, g_cur_pressed, 2);
        w->count_timer--;
        if ((s16)w->count_timer < 0)
            w->state_flags |= 0x1;
        if (w->anim_frames_left > 0)
            break;
        u16 flags = w->state_flags;
        if (!(flags & 0x1)) {
            wrestler_restart_anim(w, w->anim_id, 1);
            break;
        }
        w->state_flags = flags | 0x2;
        Wrestler *o = g_cur_opponent;
        Wrestler *weaker = o;
        if (w->spirit < o->spirit)
            weaker = w;
        // The 64-bit attrs word at +0x38 masked with 1 (the high word is masked with 0)
        if (!(mem_u32(weaker->attrs + offsetof(WrestlerAttrs, traits)) & 0x1)) {
            w->state_flags = flags | 0x6;
            if (weaker == w)
                w->state_flags = flags | 0xE;
        }
        if (w->state_flags & 0x4) {
            wrestler_set_anim(w, (w->state_flags & 0x8) ? 3769 : 3768, 1);
            w->state_step++;
        } else {
            w->state_step = 5;
        }
        break;
    }
    case 4:
        mash_count(w, g_cur_pressed, 2);
        if (w->anim_frames_left > 0)
            break;
        w->state_step++;
        break;
    case 5: {
        s16 mine = (s16)mash_count(w, 0, 3);
        s16 theirs = (s16)mash_count(g_cur_opponent, 0, 3);
        if (mine < theirs) {
            w->state_flags |= 0x10;
            move_use_count(g_cur_opponent);
            wrestler_start_move(g_cur_opponent, (s8)g_cur_opp_slot, 132);
            s16 anim = move_anim_id(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        } else {
            move_use_count(w);
            wrestler_start_move(w, (s8)g_cur_slot, 132);
            s16 anim = move_anim_id(w, 0);
            wrestler_set_anim(w, anim, 1);
            wrestler_set_state_now(w, state::CarryMoveAttacker);  // the carry / follow-up move, attacker (0x53)
        }
        break;
    }
    default:
        break;
    }
}

// N64 0x800D0C68: body of state 0x48 (the defender's side of state 0x47's push), by state_step; follows
// the attacker's state_flags. Every frame: flags_hi 0x10 and kept in bounds against the opponent (4.0).
// - 0: grapple_defender_anim, move_stat_count(61), count_timer 0, on to 1.
// - 1: the turn (and the slide with the attacker's grapple_flags 0x200) for the frames at 0x800EB628; then the
//   facing at 0x800EB610, step 7 (+1) for the clash, on to 2.
// - 2: at the end 3767, the mash count reset, on to 3.
// - 3: counts presses; the attacker's state_flags 0x2: with 0x4, 3769 (no 0x8) / 3768 and on to 4, else
//   step 5; without 0x2 the animation restarts at its end.
// - 4: counts presses; on to 5 at the end.
// - 5: the attacker's state_flags 0x10 (w won): w's move animation, w to 0x53 and the attacker to 0x54,
//   the pair swapped; else the attacker's move animation and state 0x54 now.
void state_48_lockup_struggle_defender_body() {
    Wrestler *w = g_cur_wrestler;
    // ? The original also ORs flags_lo with 0.
    w->flags_hi |= flags_hi::Busy;
    keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
    w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, g_cur_opponent);
        move_stat_count(w, 61);
        w->count_timer = 0;
        w->state_step++;
        // fall through
    case 1: {
        Wrestler *o = g_cur_opponent;
        s8 slot = (s8)w->slot;
        w->count_timer++;
        s32 done;
        if (mem_s16(A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)slot) < (s16)w->count_timer) {  // the turn frames
            w->facing = mem_s32(A_LOCKUP_DEF_FACING + 4u * (u32)(s32)slot);  // the facing to reach
            if (o->grapple_flags & grapple_flags::Clash)
                w->state_step = 7;  // (8 after the increment below)
            done = 1;
        } else {
            if (o->grapple_flags & grapple_flags::AttackerOnApron)
                wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
            done = 0;
        }
        if (done)
            w->state_step++;
        break;
    }
    case 2:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, 3767, 1);
        mash_count(w, 0, 0);
        w->state_step++;
        break;
    case 3: {
        mash_count(w, g_cur_pressed, 2);
        u16 attacker_flags = g_cur_opponent->state_flags;
        if (attacker_flags & 0x2) {
            if (attacker_flags & 0x4) {
                wrestler_set_anim(w, (attacker_flags & 0x8) ? 3768 : 3769, 1);
                w->state_step++;
            } else {
                w->state_step = 5;
            }
            break;
        }
        if (w->anim_frames_left > 0)
            break;
        wrestler_restart_anim(w, w->anim_id, 1);
        break;
    }
    case 4:
        mash_count(w, g_cur_pressed, 2);
        if (w->anim_frames_left > 0)
            break;
        w->state_step++;
        break;
    case 5: {
        Wrestler *o = g_cur_opponent;
        if (o->state_flags & 0x10) {  // the attacker lost the push: w takes the move
            s16 anim = move_anim_id(w, 0);
            wrestler_set_anim(w, anim, 1);
            wrestler_set_state(w, state::CarryMoveAttacker);               // carry / follow-up move, attacker (0x53)
            wrestler_set_state(g_cur_opponent, state::CarryMoveDefender);  // the same, defender (0x54)
            // ? The original also ORs flags_hi with 0 and ANDs the opponent's with 0xFFFFFFFF.
            w->flags_lo |= flags_lo::PairLeader;
            g_cur_opponent->flags_lo &= (u32)~flags_lo::PairLeader;
            w->pair_slot = (s8)g_cur_opp_slot;
            g_cur_opponent->pair_slot = -1;
            g_cur_opponent->pair_other = (s8)g_cur_slot;
        } else {
            s16 anim = move_anim_id(o, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            wrestler_set_state_now(g_cur_wrestler, state::CarryMoveDefender);  // carry move, defender (0x54)
        }
        break;
    }
    default:
        break;
    }
}

// N64 0x800D1724: the defender's side of a walking move (the attacker carries or walks the defender): sets
// flags_hi 0x10 every frame, takes the opponent's move animation and keeps the pair in bounds until the
// opponent's state_flags say the move hits, then plays the hit and the aftermath.
// - Step 0: animation move_anim_id(opponent, 1) (mode 2); +0x46 = the opponent's move byte +0x3A4 (s8).
// - Step 1: keep_in_bounds_pair(1.0, 2) unless the opponent's state_flags has 0x40; opponent state_flags 0x8:
//   the opponent's flags_lo loses 0x40000000, this wrestler's gains it, the pair link moves to this wrestler
//   (opponent +0x362 = -1, own +0x362 = g_cur_opp_slot), animation move_anim_id(self, 0) (mode 1) and
//   state 73. Otherwise, at the animation's end, restart move_anim_id(opponent, 1) (mode 3), step 2.
// - Step 2: restart the opponent's move animation (mode 0) at its end; the bounds check: opponent move 0x1000
//   uses nearest_corner (corner post in reach of the body point the opponent's move byte +0x39A picks,
//   0x40000 only) and flags the opponent's state_flags 0x1 when it is this wrestler's dir; otherwise the walls
//   keep_in_bounds_pair hits, with move 0x40000, against the opponent's dir mask (u16 per dir at 0x800E3CD0).
//   Opponent state_flags 0x2: animation move_anim_id(opponent, 3) (mode 3), step 3.
// - Step 3: pair_follow (4.0, joints 2) unless byte +0x374 is 1; apply_damage on the last frame; at the end
//   anim_end_apply, wrestler_settle_pose and move_aftermath_check(opponent, self, 2) with +0x46 kept.
// No Mercy: state_5A_move_follow_up_defender (0x801297E0).
void state_4E_move_follow_up_defender_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o;
    w->flags_hi |= flags_hi::Busy;  // the 64-bit flags |= 0x10_00000000
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 2);
        // opponent +0x3A4, lbu then sign-extended
        g_cur_wrestler->fall_move_param = (s16)(s8)g_cur_opponent->move_params[0x18];
        g_cur_wrestler->state_step++;
        // fall through
    case 1:
        o = g_cur_opponent;
        if ((o->state_flags & 0x40) == 0)
            keep_in_bounds_pair(g_cur_wrestler, o, 1.0f, 2);
        o = g_cur_opponent;
        if ((o->state_flags & 0x8) != 0) {
            // The move passes to this wrestler: the flag and the pair link change hands.
            o->flags_lo &= (u32)~flags_lo::PairLeader;  // flags_hi &= 0xFFFFFFFF (no change)
            g_cur_wrestler->flags_lo |= flags_lo::PairLeader;
            o->pair_slot = -1;  // +0x362
            g_cur_wrestler->pair_slot = (s8)g_cur_opp_slot;
            wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 1);
            wrestler_set_state(g_cur_wrestler, state::MoveAttacker);  // 0x49
            return;
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_restart_anim(g_cur_wrestler, (s16)move_anim_id(o, 1), 3);
        g_cur_wrestler->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 0);
        o = g_cur_opponent;
        u32 move = o->move;  // +0x3AC
        if ((move & 0x1000) != 0) {
            if ((move & 0x40000) != 0) {
                // ? the body point index is the opponent's signed move byte +0x39A, not range-checked by the
                // original; points are 16 bytes apart from +0x5C (1 is point_120)
                s8 point = (s8)o->move_params[0x0E];
                Wrestler *self = g_cur_wrestler;
                s16 corner = (s16)nearest_corner(self, (const Vec3 *)((u8 *)self + 0x5C + 16 * (s32)point), 1);
                if (corner != ring_corner::None && corner == g_cur_wrestler->dir)
                    g_cur_opponent->state_flags |= 0x1;
                o = g_cur_opponent;
            }
            if ((o->state_flags & 0x40) == 0)
                keep_in_bounds_pair(g_cur_wrestler, o, 1.0f, 2);
            o = g_cur_opponent;
        } else {
            u32 hit = keep_in_bounds_pair(g_cur_wrestler, o, 1.0f, 2);
            if ((hit & 0xFFFF) != 0) {
                o = g_cur_opponent;
                // the walls hit, against the opponent's dir mask (u16 per dir at 0x800E3CD0)
                if ((o->move & 0x40000) != 0 && (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)o->dir) & hit) != 0)
                    o->state_flags |= 0x1;
            } else {
                o = g_cur_opponent;
            }
        }
        if ((o->state_flags & 0x2) == 0)
            return;
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(o, 3), 3);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3: {
        if (w->anim_player[0x374 - 0x368] != 1)  // byte +0x374
            pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left == 1)
            apply_damage(g_cur_opponent, g_cur_opponent, g_cur_wrestler);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        u16 kept = (u16)g_cur_wrestler->fall_move_param;  // +0x46 survives move_aftermath_check
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        wf<u16>(g_cur_wrestler, 0x46) = kept;
        return;
    }
    default:
        return;
    }
}

// N64 0x800D24C8: whether w, on the floor, can reach o in the ring along `angle`: w must be on the
// floor (flags_lo 0x100), o in the ring (flags_lo 0x40), w's facing within 1024 of angle, and w's
// point_120 inside -320 < x < 320 and -320 < z < 320 (f64 compares). 1 if so, else 0.
// No Mercy: grapple_attempt_from_floor (0x80125F5C). Medium confidence.
u8 floor_reach_into_ring(Wrestler *w, Wrestler *o, s32 angle) {
    if (!(w->flags_lo & flags_lo::OnFloor))  // on the floor (flags_hi & 0 is tested too)
        return 0;
    if (!(o->flags_lo & flags_lo::InRing))  // in the ring
        return 0;
    if (abs_i(angle_diff(angle, w->facing)) >= 1024)
        return 0;
    f64 x = (f64)w->point_120.x;
    if (!(-320.0 < x))
        return 0;
    if (!(x < 320.0))
        return 0;
    f64 z = (f64)w->point_120.z;
    if (!(-320.0 < z))
        return 0;
    if (z < 320.0)
        return 1;
    return 0;
}

// N64 0x800E2768: On the frame (byte +0x375) + 7 of the current animation, when byte +0x374 is set, repaints
// the other wrestler's texture masks (wrestler_masks_paint_colour) with the colour picked by w's object index
// (0x800F99A0[w->slot]). wrestler_masks_paint_colour only calls tex_paint_mask.
void move_texture_stamp(Wrestler *w, Wrestler *other)
{
    if (w->anim_player[12] == 0) return;
    if (w->anim_frame != (s32)w->anim_player[13] + 7) return;
    // 0x800F99A0: per-slot object (weapon) index byte, read signed; the original does not check w->slot.
    s8 object = mem_s8(A_HELD_OBJECT + (u32)(s32)(s8)w->slot);
    wrestler_masks_paint_colour((s8)other->slot, object);
}

// N64 0x800A72FC: sets up a slide of w's point_120 to *target over `frames` frames: vec_xz_step writes the
// per-frame step into step_vec.
// No Mercy: slide_vector (0x800EBB28).
void wrestler_slide_to(Wrestler *w, Vec3 *target, s16 frames) {
    vec_xz_step(&w->point_120, target, frames, &w->step_vec);
}

// N64 0x800AC3A0: the body of state 0x4B, the strike combo (the attacker's side). Kept in bounds with the
// opponent (2.0, joints 0xFFFFE) every frame. Per-slot tables in RDRAM: 0x800EB420 the hits left, 0x800EB428 ..
// 0x800EB450 the two animations of moves 236 / 237 / 238, 0x800FAF8E the combo input word, 0x800F9B78 the meter.
// - Step 0: set moves 236, 237, 238 in turn and keep each one's animations 0 and 1; play 236's first; the hits
//   left are 10 with grapple_flags 0x01 (SPECIAL), else 6 (the meter / 10 is stored first and overwritten); clear the
//   input word; step 1.
// - Step 1: at one frame left, step 2.
// - Step 2: play 237's first animation; on into step 3.
// - Step 3: with state_flags 0x01 (a buffered input) clear it and go to step 4; else read the input (step 4 when
//   given); at the end of the animation, clear pair_slot and flags_lo 0x40000000, the opponent to step 3, the
//   meter, the last frame and the settle state (43).
// - Step 4: strike_combo_next_move picks the next move; when it set grapple_flags 0x80000 (a finishing move), placed
//   against the opponent, 238's first animation, one hit less, step 6 and the opponent step 7; else on the pelvis,
//   the move's animation 0, one hit less, input cleared, step 5 and the opponent to step 4 with state_flags 0x02
//   cleared.
// - Step 5: up to the hit frame (anim_player[9]) slide in front of the opponent (130 ahead of him, facing him);
//   at the hit frame tell the opponent (state_flags 0x04); if he did not counter (0x02 clear) count the move's
//   use, else on the last hit without grapple_flags 0x400000 the opponent's countering animation; from 4 frames before
//   the end read the input (state_flags 0x01); at the end, with hits left, the opponent still in state 76 and no
//   grapple_flags 0x400000, back to step 2 this frame; else the meter, the last frame, settle (43).
// - Step 6: slide with the pair; at the end the meter, the move's animation 0 and state 81.
void state_4B_strike_exchange_attacker_body() {
    keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 0x000FFFFE);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 slot;
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 236);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        mem_w16(0x800EB428u + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        anim = move_anim_id(g_cur_wrestler, 1);
        mem_w16(A_COMBO_OPEN_DEF_ANIM + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 237);
        anim = move_anim_id(g_cur_wrestler, 0);
        mem_w16(0x800EB438u + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        anim = move_anim_id(g_cur_wrestler, 1);
        mem_w16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 238);
        anim = move_anim_id(g_cur_wrestler, 0);
        mem_w16(0x800EB448u + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        anim = move_anim_id(g_cur_wrestler, 1);
        slot = (s8)g_cur_slot;
        mem_w16(A_COMBO_FINISH_DEF_ANIM + (u32)(slot * 2), (u16)anim);
        wrestler_set_anim(g_cur_wrestler, mem_s16(0x800EB428u + (u32)(slot * 2)), 3);
        slot = (s8)g_cur_slot;
        // The hits left: first the meter (0x800F9B78, s16 per slot) / 10, then overwritten by 10 or 6.
        u32 hits_at = A_COMBO_HITS_LEFT + (u32)(slot * 2);
        mem_w16(hits_at, (u16)((s16)mem_u16(A_COMBO_METER + (u32)(slot * 2)) / 10));
        mem_w16(hits_at, (g_cur_wrestler->grapple_flags & grapple_flags::FinisherMode) ? 10 : 6);  // grapple_flags 0x01: SPECIAL
        mem_w16(A_DPAD_WORD + (u32)((s32)(s8)g_cur_slot * 2), 0);  // the combo input word
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left == 1)
            w->state_step++;
        return;
    case 2:
        wrestler_set_anim(w, mem_s16(0x800EB438u + (u32)((s32)(s8)g_cur_slot * 2)), 3);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 3: {
        w = g_cur_wrestler;
        u16 bits = w->state_flags;
        if (bits & 0x1) {
            w->state_flags = bits & 0xFFFE;
            w->state_step++;
            return;
        }
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed?).
        if (strike_combo_input(w, g_cur_buttons, g_cur_pressed, mem_s8(A_CUR_STICK_PUSHED),
                               A_DPAD_WORD + (u32)((s32)(s8)g_cur_slot * 2)) != 0)
            g_cur_wrestler->state_step++;
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        // 64-bit flag clear: the flags_hi half is ANDed with -1 (unchanged).
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        g_cur_opponent->state_step = 3;
        strike_combo_meter(g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    }
    case 4: {
        s32 slot = (s8)g_cur_slot;
        strike_combo_next_move(w, g_cur_opponent, mem_u16(A_DPAD_WORD + (u32)(slot * 2)),
                            mem_s16(A_COMBO_HITS_LEFT + (u32)(slot * 2)));
        w = g_cur_wrestler;
        if (w->grapple_flags & grapple_flags::ExchangeFinish) {
            pair_scripted_place(w, g_cur_opponent);
            wrestler_set_anim(g_cur_wrestler, mem_s16(0x800EB448u + (u32)((s32)(s8)g_cur_slot * 2)), 2);
            u32 hits_at = A_COMBO_HITS_LEFT + (u32)((s32)(s8)g_cur_slot * 2);
            mem_w16(hits_at, (u16)(mem_u16(hits_at) - 1));
            g_cur_wrestler->state_step = 6;
            g_cur_opponent->state_step = 7;
            return;
        }
        wrestler_move_pos_to_pelvis(w);
        wrestler_restart_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 2);
        slot = (s8)g_cur_slot;
        u32 hits_at = A_COMBO_HITS_LEFT + (u32)(slot * 2);
        mem_w16(hits_at, (u16)(mem_u16(hits_at) - 1));
        mem_w16(A_DPAD_WORD + (u32)(slot * 2), 0);
        g_cur_wrestler->state_step++;
        Wrestler *o = g_cur_opponent;
        o->state_step = 4;
        o->state_flags &= 0xFFFD;
        return;
    }
    case 5: {
        s16 frame = w->anim_frame;
        s32 hit_frame = w->anim_player[9];  // +0x371, lbu
        if (!(hit_frame < frame)) {
            // Slide to 130 in front of the opponent by the hit frame, turning to face him.
            Vec3 offset;
            Vec3 target = {};  // y is never set by the original (point_at_offset writes x and z only)
            Wrestler *o = g_cur_opponent;
            offset.x = 0.0f;
            offset.z = 130.0f;
            offset.y = 0.0f;  // ? not set by the original (sp+28 is left as it was); point_at_offset reads x and z only
            s16 frames = (s16)(hit_frame - frame + 1);
            point_at_offset(&o->point_120, &offset, o->facing, &target);
            vec_xz_step(&g_cur_wrestler->pos, &target, frames, &g_cur_wrestler->step_vec);
            wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
            s32 facing_him = angle_add(g_cur_opponent->facing, 2048);
            s32 turn = angle_diff(facing_him, g_cur_wrestler->facing);
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, RV_DIV(turn, frames));
        }
        w = g_cur_wrestler;
        if (w->anim_frame == w->anim_player[9]) {
            Wrestler *o = g_cur_opponent;
            o->state_flags |= 0x4;  // the hit lands this frame
            if (o->state_flags & 0x2) {  // the opponent countered
                if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)(s8)g_cur_slot * 2)) == 0 && !(w->grapple_flags & grapple_flags::ExchangeLastBlow)) {
                    // ? reads the opponent's move_params byte 0x17 (+0x3A3), where state 0x4C reads its own
                    if (o->move_params[0x17] != 0) {
                        wrestler_move_pos_to_pelvis(w);
                        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 2);
                    } else {
                        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(o, 1), 1);
                    }
                }
            } else {
                move_use_count(w);
            }
        }
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[4] - 4)) {  // +0x36C, lbu
            if (strike_combo_input(w, g_cur_buttons, g_cur_pressed, mem_s8(A_CUR_STICK_PUSHED),
                                   A_DPAD_WORD + (u32)((s32)(s8)g_cur_slot * 2)) != 0)
                g_cur_wrestler->state_flags |= 0x1;  // input buffered for step 3
        }
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)(s8)g_cur_slot * 2)) != 0 && g_cur_opponent->state == state::StrikeExchangeDefender &&
            !(w->grapple_flags & grapple_flags::ExchangeLastBlow)) {
            // Another hit: step 2, run again this frame (64-bit or: flags_hi | 0).
            w->state_step = 2;
            w->flags_lo |= flags_lo::RunAgain;
            return;
        }
        strike_combo_meter(g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // 64-bit clear: flags_hi ANDed with -1
        return;
    }
    case 6:
        pair_slide_step(w, nullptr);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        strike_combo_meter(w);
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 1);
        wrestler_set_state(g_cur_wrestler, state::ChainMoveAttacker);
        return;
    default:
        return;
    }
}

// N64 0x800ACC48: the body of state 0x4C, receiving the strike combo (the defender's side). Kept in bounds with
// the opponent (2.0, joints 0xFFFFE) every frame. The animations come from the attacker's per-slot table entries
// (0x800EB430 / 0x800EB440 / 0x800EB450, by g_cur_opp_slot).
// - Step 0: the attacker's 236 animation 1; step 1.
// - Step 1: at its end 237's animation 1; step 2.
// - Step 2: replay 237's animation 1 at its end (waits for the attacker to move it on).
// - Step 3: the last frame and wrestler_settle_pose.
// - Step 4: replay as step 2; strike_combo_counter reads a counter; when the attacker's hit lands
//   (state_flags 0x04, cleared): countered (0x02) on the attacker's last hit without his grapple_flags 0x400000 ->
//   the move's animation 0 (placed against him with move_params byte 0x17), step 6; countered otherwise -> the
//   move's animation 0 and apply_damage, step 5; either way move_stat_count(43) and move_use_count. Not
//   countered: the hit; when move_aftermath_check takes over, clear flags_lo 0x08000000 and stop; else the
//   attacker's animation 1, step 5. Then state_flags 0x02 cleared and the state runs again this frame.
// - Step 5: at the end of the animation, with hits left and the attacker still in state 75 without grapple_flags
//   0x400000: 237's animation 1, step 2, run again; else the last frame and wrestler_settle_pose.
// - Step 6: (with move_params byte 0x17, after the slide) states 83 / 84 for the pair, flags_lo 0x40000000
//   moved to self, pair_slot / pair_other set.
// - Step 7: clear flags_lo 0x07800000, 238's animation 1; step 8.
// - Step 8: strike_combo_reversal; at the end the attacker's move animation 1 and state 82.
void state_4C_strike_exchange_defender_body() {
    keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 0x000FFFFE);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, mem_s16(A_COMBO_OPEN_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, mem_s16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        g_cur_wrestler->state_step++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_restart_anim(w, mem_s16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        return;
    case 3:
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    case 4: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, mem_s16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        strike_combo_counter(g_cur_opponent, g_cur_wrestler, g_cur_buttons, g_cur_pressed);
        w = g_cur_wrestler;
        u16 bits = w->state_flags;
        if (!(bits & 0x4))  // the attacker's hit has not landed yet
            return;
        w->state_flags = bits & 0xFFFB;
        if (bits & 0x2) {  // countered
            if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)(s8)g_cur_opp_slot * 2)) == 0 &&
                !(g_cur_opponent->grapple_flags & grapple_flags::ExchangeLastBlow)) {
                if (w->move_params[0x17] != 0) {  // +0x3A3
                    wrestler_restart_anim(w, (s16)move_anim_id(w, 0), 2);
                    pair_scripted_place(g_cur_wrestler, g_cur_opponent);
                } else {
                    wrestler_restart_anim(w, (s16)move_anim_id(w, 0), 1);
                }
                g_cur_wrestler->state_step = 6;
            } else {
                wrestler_restart_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_wrestler, 0), 1);
                apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
                g_cur_wrestler->state_step++;
            }
            move_stat_count(g_cur_wrestler, 43);
            move_use_count(g_cur_wrestler);
        } else {
            apply_damage(g_cur_opponent, g_cur_opponent, w);
            if ((u8)move_aftermath_check(g_cur_opponent, g_cur_wrestler, 0) != 0) {
                g_cur_wrestler->flags_lo &= (u32)~flags_lo::FromBehind;  // 64-bit clear: flags_hi ANDed with -1
                return;
            }
            wrestler_restart_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 1);
            g_cur_wrestler->state_step++;
        }
        w = g_cur_wrestler;
        w->state_flags &= 0xFFFD;
        w->flags_lo |= flags_lo::RunAgain;  // run the state again this frame (64-bit or: flags_hi | 0)
        return;
    }
    case 5: {
        if (w->anim_frames_left > 0)
            return;
        u32 slot_offset = (u32)((s32)(s8)g_cur_opp_slot * 2);
        if (mem_s16(A_COMBO_HITS_LEFT + slot_offset) != 0 && g_cur_opponent->state == state::StrikeExchangeAttacker &&
            !(g_cur_opponent->grapple_flags & grapple_flags::ExchangeLastBlow)) {
            // Another hit coming: back to step 2, run again this frame.
            wrestler_set_anim(w, mem_s16(A_COMBO_STRIKE_DEF_ANIM + slot_offset), 3);
            w = g_cur_wrestler;
            w->state_step = 2;
            w->flags_lo |= flags_lo::RunAgain;
            return;
        }
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    }
    case 6: {
        if (w->move_params[0x17] != 0) {  // +0x3A3
            if ((u8)pair_slide_step(w, nullptr) == 0)
                return;
            w = g_cur_wrestler;
        }
        wrestler_set_state(w, state::CarryMoveAttacker);
        wrestler_set_state(g_cur_opponent, state::CarryMoveDefender);
        w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        w->flags_lo |= flags_lo::PairLeader;  // 64-bit or: flags_hi | 0
        u8 opp_slot = g_cur_opp_slot;
        o->flags_lo &= (u32)~flags_lo::PairLeader;  // 64-bit clear: flags_hi ANDed with -1
        w->pair_slot = (s8)opp_slot;
        g_cur_opponent->pair_slot = -1;
        g_cur_opponent->pair_other = (s8)g_cur_slot;
        return;
    }
    case 7:
        w->flags_lo &= (u32)~flags_lo::ReversalState;  // 64-bit clear: flags_hi ANDed with -1
        wrestler_set_anim(w, mem_s16(A_COMBO_FINISH_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 8:
        strike_combo_reversal(g_cur_opponent, g_cur_wrestler, g_cur_pressed);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_anim(g_cur_wrestler, (s16)move_anim_id(g_cur_opponent, 1), 1);
        wrestler_set_state(g_cur_wrestler, state::ChainMoveDefender);
        return;
    default:
        return;
    }
}

// N64 0x800CE6E4: one frame of a 6-frame scripted slide: while count_timer is under 6, moves by
// step_vec, turns by turn_step and counts, returning 0; after that sets the facing to `facing` and
// returns 1.
// No Mercy: floor_grapple_slide (0x80133C58). Medium confidence.
s32 scripted_slide_step(Wrestler *w, s32 facing) {
    if ((s16)w->count_timer >= 6) {
        w->facing = facing;
        return 1;
    }
    wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    w->count_timer++;
    return 0;
}

// N64 0x800AD218: reads the strike combo's next input.
// - Returns 0 once the match is decided.
// - With grapple_flags 0x01 (SPECIAL) and the input byte set: sets grapple_flags 0x200000 (the special finish), returns
//   1.
// - Else with A or B pressed (0xC000): stores the pressed A/B bits with the held d-pad (0x0F00) in the per-slot
//   input word at `input_word_at` (an N64 address) and returns 1; else 0.
u8 strike_combo_input(Wrestler *w, u16 buttons, u16 pressed, s8 stick_pushed, u32 input_word_at) {
    if (match_play_stopped() != 0)
        return 0;
    u32 flags = w->grapple_flags;
    if ((flags & grapple_flags::FinisherMode) & (u32)((u8)stick_pushed != 0)) {
        w->grapple_flags = flags | grapple_flags::FinisherCalled;
        return 1;
    }
    u16 attack_buttons = pressed & (btn::A | btn::B);
    if (attack_buttons == 0)
        return 0;
    mem_w16(input_word_at, (u16)(attack_buttons | (buttons & btn::DPad)));
    return 1;
}

// N64 0x800AD6D0: sets the slot's combo meter (s16 per slot at 0x800F9B78) to 10 x its hits left
// (0x800EB420), at least 30.
void strike_combo_meter(Wrestler *w) {
    s32 slot = (s8)w->slot;
    s16 hits = mem_s16(A_COMBO_HITS_LEFT + (u32)(slot * 2));
    mem_w16(A_COMBO_METER + (u32)(slot * 2), (u16)(hits * 10));
    u32 meter_at = A_COMBO_METER + (u32)((s32)(s8)w->slot * 2);
    if (mem_s16(meter_at) < 30)
        mem_w16(meter_at, 30);
}

}  // namespace revenge
