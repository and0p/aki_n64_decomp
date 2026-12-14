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
// the middle. Returns 1 when the word does not hold the side's way for the state (the first table in
// state 0x0D, the second otherwise).
// No Mercy: whip_ctx_steer (0x8011BF68). The end differs: No Mercy rewrites the word to exactly one way
// and returns which; here the word is left as it is and only the return value is computed (same value).
// - Mask the word with the side's two ways (tables 0x800E3A90 / 0x800E3A98 by w->dir).
// - None held: whip_ctx_targets; none or both: by w's x / z on the side, else the way without anyone.
// - Return: state 0x0D tests the 0x800E3A90 way, any other state the 0x800E3A98 way.
s32 whip_ctx_steer(Wrestler *w, Wrestler *o, u32 dpad_at) {
    u16 second_way = mem_u16(0x800E3A98 + 2u * (u32)(s32)w->dir);  // d-pad bit per side, second way
    u16 first_way = mem_u16(0x800E3A90 + 2u * (u32)(s32)w->dir);   // d-pad bit per side, first way
    u32 mask = (u32)(second_way | first_way);
    mem_w16(dpad_at, (u16)(mem_u16(dpad_at) & mask));
    if (!(mem_u16(dpad_at) & btn::DPad)) {
        u16 targets = whip_ctx_targets(w, o);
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
// No Mercy: whip_ctx_targets (0x8011C1C8). No difference found (the slots are compared as signed bytes).
u16 whip_ctx_targets(Wrestler *w, Wrestler *o) {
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
// 2 with someone (whip_ctx_targets) there.
// No Mercy: whip_ctx_dpad (0x8011C3E4). No difference found.
s32 whip_ctx_dpad(Wrestler *w, Wrestler *o, u16 dpad) {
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
    return (u16)(dpad & whip_ctx_targets(w, o)) ? 2 : 1;
}

// N64 0x800BF150: 1 when w, pushed, touches a wrestler (other than `o`) within 1024 of straight ahead.
// No Mercy: whip_push_check (0x8011C510). No `contact_slot >= 4` case: the slot is used as an index
// without a check; the angle comes from vec_xz_dist_angle's out record, not angle_to.
s32 whip_push_check(Wrestler *w, Wrestler *o) {
    s8 contact_slot = wrestler_probe_contact(w, nullptr, (s8)o->slot);
    if (contact_slot == -1)
        return 0;
    // The original does not check the slot.
    if ((u32)contact_slot >= 4) RV_UNDECOMPILED("whip_push_check: contact slot out of range");
    s32 dist_angle[4];  // dx, distance, dz (f32 bits), the angle (s32)
    vec_xz_dist_angle(&w->point_120, &g_wrestlers[contact_slot].point_120, dist_angle);
    return abs_i(angle_diff(w->facing, dist_angle[3])) < 1024;
}

// N64 0x800C8D84: one frame of walking while holding `held` (kept `dist` in front).
// No Mercy: hold_for_partner_walk (0x8011A2E4).
// - The apron test is flags78 0x10; walk_speed takes (0, 4); keep_in_bounds_pair has no third record.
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
    if (w->flags78 & flags78::FromApron) {  // on the apron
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
    if (w->flags78 & flags78::FromApron)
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
// - No stay_flags test; no grab (No Mercy flags78 0x08) pair or three-way.
// - The flyer catch has no running test and its pair is 0x7B / 0x7C (by wrestler_pair_set_state_move).
// - A whip-catch pair 0x4F / 0x50 by flags78 0x04.
// - The L evade (0x5F) is the timed R press (kind 3) and moves the attacker to step 5 and the defender
//   to 0x5F step 2, with no location / count test on a defender already evading but a count_timer < 3
//   test.
// - The clash with 0x100000 checks a per-slot s16 at 0x800FADBE.
// - A new strong-vs-strong grapple (attrs +0x38 bit 4, both health over 150, defender in its 0x44
//   attempt step 4 within its anim_player[8] - 2 .. anim_player[9] window) sets flags78 0x40000.
// - No taunt-upside-down yank or floor-to-apron case, but the floor-to-apron test (0x100 / 0x80) starts
//   the pair unless the defender is grappled (0x46).
// The steps, in order:
// - From behind (relative_position bit 0x08): flags78 0x40.
// - A defender taunting (0x17) loses 10 spirit.
// - No grapple on a defender with flags_lo 0x400000, or flags_hi 0x6000 without 0x04000000; it
//   drops its weapon.
// - Attacker not flags_lo 0x09: a defender on the turnbuckle (0x0A steps 4, 5, 7), in 0x81 step 3, or
//   in 0x6B-0x6F without flags_hi 0x10 is caught (0x7B / 0x7C) if the attacker is in the ring (flags78
//   0x04000000 when from 0x0A step 4, else 0); flags78 0x04: the 0x4F / 0x50 pair unless from behind;
//   not from behind: in the same place, the evade (0x5F) and the timed R press (kind 3); then the
//   clash with a defender in its attempt (0x44 step 2) and the timed A press (kind 4), flags78 0x100000.
// - Then: no pair with a defender in flags_hi 0x10 (unless grappled), carrying (0x74), or grappled
//   with flags78 0x100000; floor attacker on an apron defender; strong-vs-strong; the double team;
//   else grapple_start_pair unless the defender is grappled (0x46).
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def) {
    if (relative_position(att, def) & 8)  // def from behind (No Mercy: relative_position)
        att->flags78 |= flags78::Rear;
    if (def->state == state::Taunt)  // 0x17 taunt
        wrestler_add_spirit(def, -10);
    {
        u32 def_hi = def->flags_hi, def_lo = def->flags_lo;
        if (def_lo & flags_lo::Down)
            return 0;
        if ((def_hi & flags_hi::InHold) && !(def_hi & flags_hi::RearLift))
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
        if (!caught && !(def->flags_hi & flags_hi::Busy) && (u16)(cur_state - state::TurnbuckleDiveMoves256And257) < 5)  // 0x6B-0x6F
            caught = true;
        if (caught) {
            if (!(att->flags_lo & flags_lo::InRing))  // not in the ring
                return 0;
            if (def->state == state::TurnbucklePerch && def->state_step == 4)
                att->flags78 = flags78::CatchInPlace;
            else
                att->flags78 = 0;
            wrestler_pair_set_state_move(att, state::CatchFlyerAttacker, def, state::CatchFlyerDefender);  // 0x7B / 0x7C caught flying
            return 1;
        }
        u32 flags = att->flags78;
        if (flags & flags78::Grab) {
            if (flags & flags78::Rear)
                return 0;
            wrestler_pair_set_state_move(att, state::CatchWhippedRunnerAttacker, def, state::CatchWhippedRunnerDefender);  // 0x4F / 0x50
            return 1;
        }
        if (!(flags & flags78::Rear)) {
            if (att->flags_lo & def->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {  // both in the ring or both on the floor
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
            u32 att_flags78 = att->flags78;
            if (!(att_flags78 & flags78::Rear) && (att->flags_lo & def->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))) {
                if (def->state == state::GrappleAttempt && def->state_step == 2) {  // 0x44 grapple_attempt
                    // ? s16 per slot at 0x800FADBE, unchecked index (the slot is the record's own).
                    if (mem_s16(A_HELD_FRAMES_A + 2u * (u32)(s32)(s8)def->slot) < 3) {
                        att->flags78 = att_flags78 | flags78::Clash;
                        grapple_start_pair(att, def);
                        return 1;
                    }
                }
                if (timed_press_check(def, 0, 0, 4)) {
                    if (def->state != state::LockupDefender) {  // 0x46 grappled
                        att->flags78 |= flags78::Clash;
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
    if (def_state == state::LockupDefender && (def->flags78 & flags78::Clash))
        return 0;
    if ((att->flags_lo & flags_lo::OnFloor) && (def->flags_lo & flags_lo::OnApron) && def->state != state::LockupDefender) {  // floor to apron
        grapple_start_pair(att, def);
        return 1;
    }
    if (!(att->flags_lo & flags_lo::Noncombatant)) {
        u32 att_lo = att->flags_lo;
        // Both strong (the attrs record's 64-bit flags at +0x38: bit 4 of its high word; the low word
        // +0x3C is tested with mask 0), both over 150 health, the defender in its attempt (0x44) step 4
        // within its anim_player[8] - 2 .. anim_player[9] frames. attrs holds an N64 address.
        if ((mem_u32(att->attrs + 0x38) & 4) && (mem_u32(def->attrs + 0x38) & 4) &&
            att->health >= 151 && def->health >= 151 && def->state == state::GrappleAttempt && def->state_step == 4 &&
            (att_lo & def->flags_lo & flags_lo::InRing) && !(att->flags78 & (flags78::Grab | flags78::Rear)) && !(def->flags78 & flags78::Grab) &&
            !(def->anim_frame < (s32)def->anim_player[8] - 2) && !((s32)def->anim_player[9] < def->anim_frame)) {
            att->flags78 |= flags78::LockupStruggle;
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
// - Started when the defender is grappled (0x46, flags78 0x400, count_timer under 11) by its opponent,
//   all three are in the ring (or all on the floor), and the attacker is not on the apron.
// - The kind by which of the two attack from behind (flags78 0x40): 0x800 neither, 0x2000 one,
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
    if (!(def->flags78 & flags78::Lockup))
        return 0;
    if (att->flags_lo & flags_lo::OnApron)  // on the apron
        return 0;
    if ((s16)def->count_timer >= 11)
        return 0;
    u16 kind;
    if (lead->flags78 & flags78::Rear)
        kind = (att->flags78 & flags78::Rear) ? flags78::DoubleTeamBothRear : flags78::DoubleTeamOneRear;
    else
        kind = (att->flags78 & flags78::Rear) ? flags78::DoubleTeamOneRear : flags78::DoubleTeamFront;
    double_team_grapple_start(lead, att, def, kind);
    return 1;
}

// N64 0x800CD80C: sets three wrestlers on a double-team: a leads (0x76), b joins (0x77), `victim` takes it
// (0x78). Each attacker's side (flags78 0x4000 / 0x8000) by which way it faces of the other; `kind` the
// move's flags78 bit.
// No Mercy: double_team_grapple_start (0x80127214). No difference found but the numbers: the busy /
// updated bits are flags_hi 0x10 and flags_lo 0x20000000 (0x40000000 also on the leader).
void double_team_grapple_start(Wrestler *a, Wrestler *b, Wrestler *victim, u16 kind) {
    if (angle_diff(a->facing, b->facing) < 0) {
        a->flags78 |= flags78::DoubleTeamSide1;
        b->flags78 |= flags78::DoubleTeamSide0;
    } else {
        a->flags78 |= flags78::DoubleTeamSide0;
        b->flags78 |= flags78::DoubleTeamSide1;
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
    a->flags78 |= (b->flags78 & flags78::Strong) | kind;
    a->pair_slot = (s8)b->slot;
    a->pair_slot2 = (s8)victim->slot;
    a->opponent = (s8)victim->slot;
    a->slot_d = (s8)b->slot;
    b->opponent = (s8)victim->slot;
    b->flags78 &= (flags78::DoubleTeamSide0 | flags78::DoubleTeamSide1 | flags78::Rear);
    b->slot_d = (s8)a->slot;
    b->flags78 |= a->flags78 & (flags78::DoubleTeamFront | flags78::DoubleTeamBothRear | flags78::DoubleTeamOneRear);
    victim->opponent = (s8)a->slot;
    victim->pair_other = (s8)a->slot;
    victim->slot_d = (s8)b->slot;
}

// N64 0x800CDC04: the defender's lock-up pose and place, by the attacker's flags78: the facing to turn
// to (s32 per slot at 0x800EB610), the frames to turn over (s16 per slot at 0x800EB628), the animation
// (mode 2) and the turn per frame. The facing comes from the attacker's lock-up facing (s32 per slot at
// 0x800EB600, set by grapple_anim_attacker): turned half round (facing the attacker), or as it is for
// a rear hold.
// No Mercy: grapple_anim_defender (0x80127DCC). That function is No Mercy's attacker pose (called from
// state_51_grapple_attacker) and lines up with Revenge's grapple_anim_attacker (0x800CD990); this is the
// defender's side: the flags are the attacker's (`att`), no offsets but 82.5 from an attacker on the
// apron, the per-slot arrays instead of record fields, count_timer not cleared.
// - flags78 0x400 the front lock-up (3723), 0x40 the rear hold (3727, the attacker's facing), 0x80 the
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
    if (att->flags78 & flags78::Lockup) {  // the front lock-up
        anim = 3723;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->flags78 & flags78::Rear) {  // from behind: facing the same way as the attacker
        anim = 3727;
        mem_w32(facing_at, mem_u32(att_facing_at));
    }
    if (att->flags78 & flags78::CornerSlumped) {  // in the corner
        anim = 3731;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->flags78 & flags78::DefenderOnApron) {  // the defender on the apron
        anim = 3735;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        apron_line_pos(w);
    }
    if (att->flags78 & flags78::AttackerOnApron) {  // the attacker on the apron: slide to 82.5 in front of it
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        // The original leaves the offset's y (+4) unset on the stack; point_at_offset reads only x and z.
        Vec3 offset = {0.0f, 0.0f, 82.5f};
        anim = 3739;
        Vec3 target = {0.0f, 0.0f, 0.0f};  // y left unset by the original (not read)
        point_at_offset(&att->pos, &offset, angle_add(mem_s32(facing_at), 2048), &target);
        wrestler_slide_to(w, &target, mem_s16(frames_at));
    }
    if (att->flags78 & flags78::LockupStruggle) {  // strong vs strong
        anim = 3765;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        mem_w16(frames_at, 10);
    }
    if (att->flags78 & (flags78::Rear | flags78::AttackerOnApron | flags78::Lockup | flags78::LockupStruggle)) {
        // The position onto point_120 (x and z): wrestler_move_pos_to_pelvis inlined.
        Vec3 delta;
        vec_sub(&w->pos, &w->point_120, &delta);
        wrestler_translate(w, &delta);
    }
    if (att->flags78 & flags78::Clash)  // the clash
        anim = 3721;
    wrestler_set_anim(w, anim, 2);
    s32 turn = angle_diff(mem_s32(facing_at), w->facing);
    w->turn_step = RV_DIV(turn, (s32)mem_s16(frames_at));
}

// N64 0x800CE124: a double-team attacker's place by the victim `o`, by the kind (flags78 0x800 / 0x1000 /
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
// - 0x2000 one behind: x 0, z -80 (flags78 0x40 from behind, facing +0) / 80 (+2048).
void double_team_place(Wrestler *w, Wrestler *o, u32 place) {
    // ? v1 as the callers (state_76_double_team_first_attacker / state_77_double_team_partner, step 0) leave it: their state_step, 0.
    s32 facing_offset = 0;
    if (w->flags78 & flags78::DoubleTeamFront) {
        mem_wf32(place + 8, 80.0f);
        if (w->flags78 & flags78::DoubleTeamSide1) {
            facing_offset = 1707;
            mem_wf32(place, -50.0f);
        } else {
            facing_offset = 2389;
            mem_wf32(place, 50.0f);
        }
    }
    if (w->flags78 & flags78::DoubleTeamBothRear) {
        mem_wf32(place + 8, -80.0f);
        if (w->flags78 & flags78::DoubleTeamSide1) {
            facing_offset = -341;
            mem_wf32(place, 50.0f);
        } else {
            facing_offset = 341;
            mem_wf32(place, -50.0f);
        }
    }
    if (w->flags78 & flags78::DoubleTeamOneRear) {
        mem_w32(place, 0);  // x = 0.0
        if (w->flags78 & flags78::Rear) {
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
// - The states are 0x79 / 0x87; the apron bit is flags78 0x10000 and the no-move bit 0x2000000.
// - The apron offset is always -77 (no -50 variant); move 133 and the anims 4269-4278.
// - No raised-place cases; the ring edge is 345.
// - The taker from the apron also calls wrestler_move_pos_to_pelvis when the no-move bit is set, and
//   clears only step_vec x and z.
// - The slide target's y is not set.
// By who w is:
// - States 0x79 / 0x87 (the attacker): at the apron (flags78 0x10000) -77 from the opponent along the
//   side's inward angle, 4277 (0x2000000) or move 133's animation; else at the ring's edge by w's side
//   (345), 4275 from behind (flags78 0x40) / 4269.
// - The other: taken from the apron (the opponent's 0x10000): no slide, 4278 or the opponent's move
//   part 1; else to the ring's edge by the opponent's side (190), 4276 from behind / 4270 turned round.
void floor_grapple_anim(Wrestler *w, Wrestler *o, u32 facing_at) {
    Vec3 target = {0.0f, 0.0f, 0.0f};  // y left unset by the original (the slide uses x and z)
    s16 anim;
    s16 cur_state = w->state;
    // 0x79 / 0x87
    if (cur_state == state::GrappleFromFloorAttacker || cur_state == state::GrappleFromFloorToApronAttacker) {
        if (w->flags78 & flags78::FloorToApron) {  // to the apron
            // The original leaves the offset's y (+4) unset on the stack; point_at_offset reads only x and z.
            Vec3 offset = {0.0f, 0.0f, -77.0f};
            s32 facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)o->ring_zone);  // the side's inward angle
            mem_w32(facing_at, (u32)facing);
            point_at_offset(&o->point_120, &offset, facing, &target);
            anim = 4277;
            if (!(w->flags78 & flags78::CounterGrab)) {
                wrestler_start_move(w, (s8)w->slot, 133);
                anim = anim_style(w, 0);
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
            anim = (w->flags78 & flags78::Rear) ? 4275 : 4269;
        }
    } else if (o->flags78 & flags78::FloorToApron) {  // taken from the apron: no slide
        w->step_vec.x = 0.0f;
        w->step_vec.z = 0.0f;
        mem_w32(facing_at, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone));
        anim = 4278;
        if (!(o->flags78 & flags78::CounterGrab))
            anim = anim_style(o, 1);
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
        if (o->flags78 & flags78::Rear) {  // from behind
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
// - The apron sets flags78 0x10 and plays 4254 / 4238 (strong).
// - The running-opponent grab tests flags_lo 0x100000 and flags86 0x420, its moves are 86 (flags78
//   0x200000), strong 74 / 82, weak 70 / 78 (by flags86 0x40), it sets flags78 0x04 and calls
//   move_stat_count(w, 0) after; there is no from-behind grab.
// - The floor reach (floor_reach_into_ring, No Mercy's grapple_attempt_slide, which takes the angle
//   here) plays 3746.
// - The reach is 0xE84 / 0xE85 (weak / strong), 0xE9E / 0xE9F with flags78 0x01.
// In order:
// - From the apron (flags_lo 0x80): flags78 0x10, apron_line_pos, 0x109E (weak) / 0x108E (flags78 0x02)
//   in mode 2.
// - At a running opponent (flags_lo 0x100000) with flags86 0x420, both in the ring or both on the floor
//   (flags_lo 0x140): flags78 0x04 and the grab move: 86 (flags78 0x200000), else 82 / 74 (strong,
//   flags86 0x40 or not), else 78 / 70; its animation in mode 3, then move_stat_count(w, 0).
// - Else on the floor reaching toward the ring (floor_reach_into_ring): 3746; else the reach.
void grapple_attempt_start_anim(Wrestler *w, Wrestler *o, u16 buttons, s32 angle) {
    (void)buttons;  // passed in a2 by the caller (the slot's button word) but not read
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        w->flags78 |= flags78::FromApron;
        apron_line_pos(w);
        wrestler_set_anim(w, (w->flags78 & flags78::Strong) ? 0x108E : 0x109E, 2);
        return;
    }
    if ((o->flags_lo & flags_lo::Running) && (o->flags86 & (flags86::Whipped | flags86::RopeReversal)) &&
        (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))) {
        u32 flags = w->flags78 | flags78::Grab;
        w->flags78 = flags;
        s16 move;
        if (flags & flags78::FinisherCalled)
            move = 86;
        else if (flags & flags78::Strong)  // strong
            move = (o->flags86 & flags86::StrongWhip) ? 82 : 74;
        else
            move = (o->flags86 & flags86::StrongWhip) ? 78 : 70;
        wrestler_start_move(w, (s8)w->slot, move);
        wrestler_set_anim(w, anim_style(w, 0), 3);
        move_stat_count(w, 0);
        return;
    }
    if (floor_reach_into_ring(w, o, angle)) {  // on the floor, reaching into the ring
        wrestler_set_anim(w, 3746, 3);
        return;
    }
    s32 anim;
    if (w->flags78 & flags78::FinisherMode)
        anim = (w->flags78 & flags78::Strong) ? 0xE9F : 0xE9E;
    else
        anim = (w->flags78 & flags78::Strong) ? 0xE85 : 0xE84;
    wrestler_set_anim(w, anim, 3);
}

// N64 0x800D0700: the defender's reversal roll in the lock-up: with A / B / L / R pressed, once
// (flags_lo 0x4000000), not against an attacker with flags_lo 0x80000 unless the defender has it too,
// not with flags_lo 0x09: chance_roll kind 1 gives flags_lo 0x2000000.
// No Mercy: grapple_defender_input (0x8012906C). The bits are in flags_lo (No Mercy's flags_ee /
// flags_f0); a defender with flags_lo 0x09 never rolls; no trait 0x1000 (always pressed) and no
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
// - The corner walk aims with aim_at_side_point and tests the corner with nearest_corner; the wall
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
        wrestler_set_anim(w, anim_style(w, 0), 2);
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
            wrestler_set_anim(w, anim_style(o, 1), 1);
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
        wrestler_set_anim(w, anim_style(w, 0), 3);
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
            wrestler_restart_anim(w, anim_style(w, 0), 0);
        if ((w->move & 0x1000) && !(w->state_flags & 0x40)) {  // to the corner, carrying the other
            s32 angle = aim_at_side_point(w, w->dir);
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
            wrestler_set_anim(w, anim_style(w, 2), 3);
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

// N64 0x800D1B5C: where a carrying walk heads, and its angle; sets both wrestlers' dir to the side or
// corner.
// No Mercy: move_walk_target (0x80129B10).
// - The move flags are w->move itself; no anim 16847 case.
// - The side's angle is returned unturned while dir is turned (as No Mercy).
// - The blocking tests are flags_lo 0x40 (in the ring) and 0x100000 (running); the corner angle comes
//   from aim_at_side_point.
// By move:
// - Moves without 0x1000: the side ahead (side_point), turned round with 0x20000; returns the side's
//   angle (0x800E3C90).
// - With 0x1000 a corner: the one whose angle (0x800E3CB0) is nearest the facing, turned round with
//   0x20000, past corners another wrestler blocks (slumped there, state 0x14; in the ring whipped there,
//   state 0x0C with flags86 0x08; running with flags86 0x20 and 0x08); returns aim_at_side_point's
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
        if (other_state == state::IrishWhipRunner && (other->flags86 & flags86::ToCorner))
            blocked |= (u32)1 << (other->dir & 31);
        if (!(other->flags_lo & flags_lo::Running))  // running
            continue;
        if ((other->flags86 & flags86::Whipped) && (other->flags86 & flags86::ToCorner))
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
    s32 angle = aim_at_side_point(w, (s16)corner);
    if (w->move & 0x20000)
        angle = angle_add(angle, 2048);
    return angle;
}

// N64 0x800D1EA8: one step of the carrying walk, both moved by the same step: toward the corner
// (aim_at_side_point, move 0x1000) or along the side's angle (0x800E3C90); walk speed class 2 with
// move 0x10000, else 0.
// No Mercy: move_walk_step (0x80129E30). The speed classes are 2 / 0 (No Mercy 8 / 2); the corner angle
// is aim_at_side_point's; walk_speed is given the step as its out pointer.
void move_walk_step(Wrestler *w, Wrestler *o) {
    Vec3 step = {0.0f, 0.0f, 0.0f};  // y left unset by the original (wrestler_translate reads x and z)
    // ? The original passes &step as walk_speed's a1 (an out Vec3: it writes x and z when non-null);
    // vec_from_angle overwrites both right after, so 0 is passed here (the declaration takes s32).
    f32 speed = walk_speed(w, 0, (s32)((((u32)w->move >> 16) & 1) << 1));
    s32 angle;
    if (w->move & 0x1000)
        angle = aim_at_side_point(w, w->dir);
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
//   rec + 12) within 200: plays 3746 and clears flags78.
// - Else at an opponent on the apron (flags_lo 0x80) within 150: plays 3716.
u8 grapple_floor_reach(Wrestler *w, Wrestler *o, u32 rec) {
    if (!(w->flags_lo & flags_lo::OnFloor))  // on the floor
        return 0;
    if (floor_reach_into_ring(w, o, mem_s32(rec + 12)) && (f64)mem_f32(rec + 4) < 200.0) {
        wrestler_set_anim(w, 3746, 3);
        w->flags78 = 0;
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

// N64 0x800D2BAC: keep_in_bounds for w against `other` alone: no second wrestler, no animation player,
// no points, mask 0, the given joints, apply 1. Returns keep_in_bounds's result.
// No Mercy: keep_in_bounds_pair (0x8012C974). No `other2` parameter: the scale comes in a2 (moved to a3
// through f0) and keep_in_bounds gets a2 = 0; the joints word is the fourth argument.
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *o, f32 scale, s32 joints) {
    return keep_in_bounds(w, o, nullptr, scale, nullptr, 0, 0, 0, (u32)joints, 1);
}

// N64 0x800D2BEC: keep_in_bounds for a wrestler following its pair, stopping on w's animation player
// (+0x368): all arguments passed through, no points, apply 1.
// No Mercy: pair_follow (0x8012C9B0). No difference found.
u16 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, w->anim_player, 0, 0, mask, joints, 1);
}

// N64 0x800D2C2C: keep_in_bounds with a point: (w, other, other2, scale, no animation player, no pts3,
// pt, mask 0, joints, apply 1).
// No Mercy: keep_in_bounds_with_point (0x8012C9F4). No difference found (the point is passed as the
// u32 keep_in_bounds's declaration takes).
u16 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 pt, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, 0, pt, 0, joints, 1);
}

// N64 0x800D6E78: carrying: w walks by the d-pad (diagonals x 0.707106781), the carried wrestler is moved
// by the same step, A / B turn both.
// No Mercy: carry_walk (0x80125748).
// - walk_speed is called (w, 0, 3); the push-apart call is wrestler_slide_with (w, carried's slot
//   byte, 4.0).
// - The diagonal factor is the f64 0.707106781 (not sqrt(0.5) to full precision).
// - The moves are wrestler_translate inlined and the carried's step is computed in place (no vec_sub).
// - keep_in_bounds_pair takes no other2.
// In order:
// - d-pad held (0xF00): step = walk_speed on the held directions; not a pure axis: both x 0.707106781;
//   w moved by the step
// - w pushed off the carried (4.0), kept in bounds (1.0, 0, 2)
// - the carried moved by what w actually moved, kept in bounds against w (1.0, 2)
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
// - Returns 1 / 0 (No Mercy void).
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
// No Mercy: state_0B_irish_whip_attacker (0x8011A580). Revenge's handler is only a call to a separate body
// function; No Mercy's step logic lives in the body here, which this group does not decomp.
void state_0B_irish_whip_attacker() {
    state_0B_irish_whip_attacker_body();
}

// N64 0x8009F844: Handler of state 0x0C (Irish whip, runner): a wrapper that runs the body,
// state_0C_irish_whip_runner_body (0x800BD45C).
// No Mercy: state_0C_irish_whip_runner (0x8011AC94). Revenge's handler is only a call to a separate body
// function; the step logic lives in the body, which this group does not decomp.
void state_0C_irish_whip_runner() {
    state_0C_irish_whip_runner_body();
}

// N64 0x8009F860: Handler of state 0x0D: a wrapper that runs state_0D_ropes_lockup_push_from_ring_attacker_body (0x800BE4E0),
// the same body state 0x0F runs.
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4). Revenge's handler is only a call to a separate body
// function, shared with state 0x0F; the step logic lives in the body, which this group does not decomp.
void state_0D_ropes_lockup_push_from_ring_attacker() {
    state_0D_ropes_lockup_push_from_ring_attacker_body();
}

// N64 0x8009F87C: Handler of state 0x0E: a wrapper that runs state_0E_ropes_lockup_push_from_ring_defender_body (0x800BE908),
// the same body state 0x10 runs.
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8). Revenge's handler is only a call to a separate body
// function, shared with state 0x10; the step logic lives in the body, which this group does not decomp.
void state_0E_ropes_lockup_push_from_ring_defender() {
    state_0E_ropes_lockup_push_from_ring_defender_body();
}

// N64 0x8009F898: Handler of state 0x0F: a wrapper that runs state_0D_ropes_lockup_push_from_ring_attacker_body (0x800BE4E0),
// the same body state 0x0D runs.
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4). Revenge's handler is only a call to a separate body
// function, shared with state 0x0D; the step logic lives in the body, which this group does not decomp.
void state_0F_ropes_lockup_push_from_apron_attacker() {
    state_0D_ropes_lockup_push_from_ring_attacker_body();
}

// N64 0x8009F8B4: Handler of state 0x10: a wrapper that runs state_0E_ropes_lockup_push_from_ring_defender_body (0x800BE908),
// the same body state 0x0E runs.
// No Mercy: state_12_apron_lockup_pushed (0x8011BDD8). Revenge's handler is only a call to a separate body
// function, shared with state 0x0E; the step logic lives in the body, which this group does not decomp.
void state_10_ropes_lockup_push_from_apron_defender() {
    state_0E_ropes_lockup_push_from_ring_defender_body();
}

// N64 0x800A339C: Handler of state 0x44 (grapple attempt): a wrapper that runs the body,
// state_44_grapple_attempt_body (0x800CEC10).
// No Mercy: state_50_grapple_attempt (0x80125900). Revenge's handler is only a call to a separate body
// function; the step logic lives in the body, which this group does not decomp.
void state_44_grapple_attempt() {
    state_44_grapple_attempt_body();
}

// N64 0x800A37FC: Handler of state 0x4E (move follow-up, defender): a wrapper that runs the body,
// state_4E_move_follow_up_defender_body (0x800D1724).
// No Mercy: state_5A_move_follow_up_defender (0x801297E0). Revenge's handler is only a call to a separate
// body function; the step logic lives in the body, which this group does not decomp.
void state_4E_move_follow_up_defender() {
    state_4E_move_follow_up_defender_body();
}

// N64 0x800A5278: Handler of state 0x73 (carried, escape): a wrapper that runs the body at 0x800C8A10,
// named state_73_rear_lift_defender_body in Revenge's symbols.
// No Mercy: state_80_carried_escape (0x8011A06C). Revenge's handler is only a call to a separate body
// function; the step logic lives in the body, which this group does not decomp.
void state_73_rear_lift_defender() {
    state_73_rear_lift_defender_body();
}

// N64 0x800A5294: Handler of state 0x74 (carry, attacker): a wrapper that runs the body,
// state_74_carry_attacker_body (0x800C9014).
// No Mercy: state_81_carry (0x80125190). Revenge's handler is only a call to a separate body function;
// the step logic lives in the body, which this group does not decomp.
void state_74_carry_attacker() {
    state_74_carry_attacker_body();
}

// N64 0x800A7D1C: selects generic move `move` for w: move_num = move, move_slot (+0x384) = w's own slot
// byte, and unpacks the move's 24-byte record from the table at 0x8007BD78
// into move_params (+0x38C).
// No Mercy: move_texture_stamp (0x80142AE4). Paired by name only, and wrongly: No Mercy's function stamps a
// texture on the opponent; this one is a variant of wrestler_start_move (0x800A7C40) with a fixed table and
// the slot as the set byte. Nothing of the counterpart's code is used.
void wrestler_set_generic_move(Wrestler *w, s32 move) {
    u8 slot = w->slot;
    w->move_num = (s16)move;
    w->move_slot = (s8)slot;  // sb at +0x384 (as wrestler_start_move, which reads it back with lb)
    // 0x8007BD78: 24-byte move records (0x40 past A_ANIM_RECORDS), indexed by the s16 move.
    move_record_unpack(w->move_params, A_GENERIC_MOVES + (u32)((s32)(s16)move * 24));
}

// N64 0x800BE4E0: the whip-context attacker (states 0x0C / 0x0D): the grab, a walk along the ropes
// pushing the opponent, then the throw or the stop.
// No Mercy: state_11_apron_lockup_c_down (0x8011BAC4). What differs:
// - The d-pad word at 0x800FAF8E (per slot) is not written first (No Mercy copies ctx->in_0a into it).
// - The anims are 4319 (state 0x0D) / 4335, + 8 with state_flags 0x01.
// - The walk speed is walk_speed(w, -, 5).
// - The reversal bit is the opponent's flags_lo 0x2000000 and clears state_flags 0x02.
// - Steps 3 and 4 are written out (No Mercy calls move_event): step 3 at the animation's end applies
//   generic move 83 (move_stat_count), counts it, and goes to 0x2B now; step 4 at the animation's end
//   calls wrestler_settle_pose; both then clear pair_slot and flags_lo 0x40000000.
// Steps:
// - Step 0: dir = the opponent's ring_zone (state 0x0D) or w's own; whip_ctx_steer sets state_flags 0x01;
//   the grab animation (mode 2), pair_scripted_place with no other; next step.
// - Step 1: pair_slide_step with the opponent; at the animation's end: a quarter turn (+1024 with
//   state_flags 0x01, else -1024), anim + 2 (mode 1), step_vec along the side of the d-pad word; next.
// - Step 2: both moved by step_vec; whip_ctx_dpad 1 sets state_flags 0x02, any other nonzero 0x04;
//   whip_push_check sets 0x04; 0x02: against the reversal bit becomes 0x04, else anim + 2 (mode 3) and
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
        if ((u8)whip_ctx_steer(g_cur_wrestler, g_cur_opponent, dpad_word_at))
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
        s16 push_end = (s16)whip_ctx_dpad(g_cur_wrestler, g_cur_opponent, mem_u16(dpad_word_at));
        if (push_end != 0) {
            if (push_end == 1)
                g_cur_wrestler->state_flags |= 2;
            else
                g_cur_wrestler->state_flags |= 4;
        }
        if ((u8)whip_push_check(g_cur_wrestler, g_cur_opponent))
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

// N64 0x800C8A10: lifted from behind (the defender of the 0x72 / 0x73 pair, w here; the lifter 0x72 is
// g_cur_opponent).
// No Mercy: state_80_carried_escape (0x8011A06C). What differs:
// - The apron bit is the lifter's flags78 0x10 (No Mercy 0x20) and the case is reversed in step 0:
//   without it 4280 (mode 0) and step 2; with it the slide into place (pair_scripted_place with the
//   opponent) and 4262 (mode 2), not the lifter's animation + 1.
// - Step 2 plays 4264 (apron) / 4282, not the lifter's animation + 1; the escape time is escape_time
//   op 5, 1.5 times with the lifter's flags78 0x02.
// - Step 3: off the apron flags_hi 0x04004000; the lifter's state_flags 0x04 sets flags_lo 0x10000000
//   and steps on (still kept in bounds).
// - Step 4: 4266 from the apron, else 4284 (lifter 0x72 with state_flags 0x01) / 4286.
// - Step 5: flags_hi 0x10, keep_in_bounds_self and wrestler_to_recover (No Mercy's move_event).
// Steps:
// - Step 0: apron: slide into place, 4262, step 1 and on into it; else 4280 and step 2.
// - Step 1: pair_slide_step with no other; when done, the next step.
// - Step 2: at the animation's end: 4264 / 4282, the escape time, mash_count reset, next step.
// - Step 3: off the apron flags_hi 0x04004000; lifter no longer 0x72: next step. Else its state_flags 0x04:
//   flags_lo 0x10000000 and next step; else recover_tick breaks out (escape 0 with the input byte, else the
//   lifter's state_flags 0x02); off the apron kept in bounds against the lifter.
// - Step 4: the end animation, next step, and on into step 5.
// - Step 5: flags_hi 0x10, kept in bounds, wrestler_to_recover.
void state_73_rear_lift_defender_body() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        if (!(g_cur_opponent->flags78 & flags78::FromApron)) {  // the lifter not on the apron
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
        wrestler_set_anim(g_cur_wrestler, (g_cur_opponent->flags78 & flags78::FromApron) ? 4264 : 4282, 0);
        s16 escape_frames = escape_time(g_cur_wrestler, g_cur_opponent, 5);
        Wrestler *w = g_cur_wrestler;
        w->escape = escape_frames;
        if (g_cur_opponent->flags78 & flags78::Strong)  // a strong lift
            w->escape = (s16)(escape_frames + escape_frames / 2);
        mash_count(g_cur_wrestler, 0, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        if (!(g_cur_opponent->flags78 & flags78::FromApron))
            g_cur_wrestler->flags_hi |= (flags_hi::Held | flags_hi::RearLift);
        if (g_cur_opponent->state != state::RearLiftAttacker) {  // the lifter left 0x72
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_opponent->state_flags & 4) {
            g_cur_wrestler->flags_lo |= flags_lo::RunAgain;
            g_cur_wrestler->state_step++;
        } else if ((u8)recover_tick(g_cur_wrestler, g_cur_pressed)) {
            // 0x800FAF78: an s8 input byte (No Mercy's ctx->in_byte, the stick).
            if (mem_s8(A_CUR_IN_BYTE) != 0)
                g_cur_wrestler->escape = 0;
            else
                g_cur_opponent->state_flags |= 2;
        }
        if (!(g_cur_opponent->flags78 & flags78::FromApron))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 2);
        return;
    case 4: {
        Wrestler *o = g_cur_opponent;
        s32 anim;
        if (o->flags78 & flags78::FromApron)
            anim = 4266;
        else if (o->state != state::RearLiftAttacker)  // 0x72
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
// - The rear lift from the apron is only flags78 0x40 (no slumped-defender case).
// - Floor to apron is 0x87 / 0x88 (flags78 0x10000), floor to the ring 0x79 / 0x7A (0x20000, defender
//   flags_lo 0x40 only).
// - An attacker with flags_lo 0x09 starts no pair at all here.
// - Strong vs strong (flags78 0x40000) is 0x47 / 0x48.
// - The corner case needs the defender in 0x14 step 3 and does not test the apron bit.
// - The lock-up bit is 0x400, cleared and set again unless 0x40384.
// - The lock-up path (and the rear lift) copies flags78 to the defender without 0x02 and does not touch
//   its flags.
// Cases, in order:
// - Attacker on the apron (flags_lo 0x80, not 0x09) with flags78 0x40: 0x72 / 0x73.
// - Attacker on the floor (flags_lo 0x100): defender on the apron (0x80): flags78 0x10000, 0x87 / 0x88;
//   defender in the ring (0x40): flags78 0x20000, 0x79 / 0x7A; the defender gets the attacker's flags78.
// - Else, not flags_lo 0x09: flags78 0x40000: 0x47 / 0x48. Else a defender in 0x14 step 3: flags78
//   0x80 and dir copied; attacker on the apron 0x200, defender on the apron 0x100; 0x400 cleared, set
//   unless 0x40384; then with 0x40384 clear and 0x20 set: 0x8B / 0x8C, else 0x45 / 0x46.
void grapple_start_pair(Wrestler *attacker, Wrestler *defender) {
    if (!(attacker->flags_lo & flags_lo::Noncombatant) && (attacker->flags_lo & flags_lo::OnApron)) {  // on the apron
        if (attacker->flags78 & flags78::Rear) {
            // 0x72 / 0x73
            wrestler_pair_set_state_move(attacker, state::RearLiftAttacker, defender, state::RearLiftDefender);
            defender->flags78 = attacker->flags78 & ~flags78::Strong;
            return;
        }
    }
    if ((attacker->flags_lo & flags_lo::OnFloor) && (defender->flags_lo & flags_lo::OnApron)) {  // floor to apron
        attacker->flags78 |= flags78::FloorToApron;
        wrestler_pair_set_state_move(attacker, state::GrappleFromFloorToApronAttacker, defender, state::GrappleFromFloorToApronDefender);  // 0x87 / 0x88
        defender->flags78 = attacker->flags78;
        return;
    }
    if ((attacker->flags_lo & flags_lo::OnFloor) && (defender->flags_lo & flags_lo::InRing)) {  // floor to the ring
        attacker->flags78 |= flags78::FloorToRing;
        wrestler_pair_set_state_move(attacker, state::GrappleFromFloorAttacker, defender, state::GrappleFromFloorDefender);  // 0x79 / 0x7A
        defender->flags78 = attacker->flags78;
        return;
    }
    if (attacker->flags_lo & flags_lo::Noncombatant)
        return;
    if (attacker->flags78 & flags78::LockupStruggle) {  // strong vs strong
        wrestler_pair_set_state_move(attacker, state::LockupStruggleAttacker, defender, state::LockupStruggleDefender);  // 0x47 / 0x48
        return;
    }
    if (defender->state == state::SlumpedInCorner && defender->state_step == 3) {  // 0x14 corner slump, step 3
        attacker->flags78 |= flags78::CornerSlumped;
        attacker->dir = defender->dir;
    }
    if (attacker->flags_lo & flags_lo::OnApron)
        attacker->flags78 |= flags78::AttackerOnApron;
    if (defender->flags_lo & flags_lo::OnApron)
        attacker->flags78 |= flags78::DefenderOnApron;
    u32 flags = attacker->flags78 & ~flags78::Lockup;
    attacker->flags78 = flags;
    if (!(flags & (flags78::Grab | flags78::CornerSlumped | flags78::AcrossRopes | flags78::LockupStruggle))) {
        flags |= flags78::Lockup;
        attacker->flags78 = flags;
        // ? the second 0x40384 test can never be true (0x400 is not in it); kept as the asm does it.
        if (!(flags & (flags78::Grab | flags78::CornerSlumped | flags78::AcrossRopes | flags78::LockupStruggle)) &&
            (flags & flags78::Running)) {
            wrestler_pair_set_state_move(attacker, state::RunningGrappleAttacker, defender, state::RunningGrappleDefender);  // 0x8B / 0x8C
            return;
        }
    }
    wrestler_pair_set_state_move(attacker, state::LockupAttacker, defender, state::LockupDefender);  // 0x45 / 0x46, the lock-up
    defender->flags78 = attacker->flags78 & ~flags78::Strong;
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

// N64 0x800CEC10: the grapple attempt (body of Revenge's state 0x3D handler path; No Mercy's 0x50).
// No Mercy: state_50_grapple_attempt (0x80125900). By step:
// - Steps 0-2: the history cleared is two per-slot words (0x800FADBE, the A-hold count, and 0x800FAF8E,
//   the d-pad word); flags78 is 0x01 from flags_lo 0x80000; there is no aux_timer; the taunt slide is
//   flags_hi 0x200 with the apron mark flags_hi 0x08000000 and 4237; walk_step gets 0x800F9B0C's word;
//   the turn (341) sets flags_hi 0x01 on arrival; then the held d-pad is or-ed into the d-pad word, and
//   A held counts up to 8 frames (then flags78 0x02, strong); otherwise the step moves on at once; each
//   way flags_lo 0x10000000. No press-kind / double team / B strike.
// - Step 3: weapon_release, grapple_attempt_start_anim with the d-pad word and 0x800F9B14.
// - Step 4: turn 22 unless flags78 0x14 or past anim_player[9]; the target is 0x800CE748; off the apron
//   keep_in_bounds_self (1.0, not during 3746) then wrestler_slide 2.0 (bounds before slide);
//   wrestler_to_recover; no running step 5.
// - Step 5 plays 3772 and moves on.
// - Step 6 at the animation's end applies generic move 1 (wrestler_set_generic_move, apply_damage),
//   anim_end_apply, wrestler_settle_pose.
// - Step 7: 3718, flags78 0x408 (0x40B with flags_lo 0x80000); step 8: 3719 (mode 1), flags78 0x420;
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
        w->flags78 = 0;
        if (w->flags_lo & flags_lo::FinisherMode)  // ? finisher mode (No Mercy's flags_ee bit)
            w->flags78 = flags78::FinisherMode;
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    }
    case 2: {
        Wrestler *w = g_cur_wrestler;
        if (w->flags_hi & flags_hi::FromTaunt) {  // the taunt slide (No Mercy's flags8a FromTaunt)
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
            w->flags78 |= flags78::Strong;  // strong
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
        if (!(w->flags78 & (flags78::Grab | flags78::FromApron)) && !((s32)w->anim_player[9] < (s32)w->anim_frame)) {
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
        w->flags78 = flags78::FromCrouch | flags78::Lockup;  // 0x408
        if (w->flags_lo & flags_lo::FinisherMode)
            w->flags78 = flags78::FinisherMode | flags78::Strong | flags78::FromCrouch | flags78::Lockup;  // 0x40B
        g_cur_wrestler->state_step = 4;
        return;
    }
    case 8: {
        wrestler_set_anim(g_cur_wrestler, 3719, 1);
        Wrestler *w = g_cur_wrestler;
        w->flags78 = flags78::Running | flags78::Lockup;  // 0x420
        w->state_step = 4;
        return;
    }
    default:
        return;
    }
}

}  // namespace revenge
