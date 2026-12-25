// wt_aerial.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_aerial.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800AEE20: handler of states 0x5D..0x61 (top-rope dives): calls their body.
// Revenge: state_6B_turnbuckle_dive_moves256_and257 (0x800A4F80). No difference found.
void state_5D_turnbuckle_dive_moves256_and257() {
    state_5D_turnbuckle_dive_moves256_and257_body();
}

// N64 0x800BC888: aims a dive at `o` and returns the aim angle; stores the flight time and the landing
// point per slot.
// Revenge: dive_aim (0x800DACE4). What differs:
// - The flight window is anim_player +0x10..+0x11 (not +0x12..+0x13).
// - The states are 0x59-0x61 with the location bits flags_lo 0x04 ring / 0x08 apron / 0x10 floor.
// - The aim joint's point is at +0x4C + 16 x joint.
// - The dive moves are 166-182 with other cases (no counterpart of Revenge's 223; 176 aims by ring_zone
//   where Revenge's 224 does too).
// - The reach is dive_pct x 2.0 x (header byte 26 / 10.0), not (b + b) x 0.1 x header byte 27.
// What it does:
// - The flight lasts from anim_player +0x10 to +0x11 (at least 1 frame), s16 per slot at 0x800F1980.
// - By state the minimum reach and where the dive ends: 0x59 50 and 0x5A 90 to the floor; 0x5B 100 into
//   the ring; 0x5C 50; 0x5D / 0x5F / 0x60 0 into the ring; 0x5E / 0x61 apron and floor, falling 90 over
//   the flight.
// - The aim is the line from point_120 to the opponent's point by move_params +0x0E (xz only); by move:
//   - 166 / 181 (167-169 with dive_flags 0x02): within 455 of 0x800E7060 by dir; 170 / 182 (171 with
//     0x02): within 1479 of 0x800E7050 by dir.
//   - 176: the facing turned about, reach 50 off the side line (0x800E7030 by ring_zone), else across it.
//   - 177: kept within 512 of the line to a corner point (by ring_zone; which table by flags_hi 0x20).
//   - 178 / 179: the facing, reach 100 off the inward line (A_SIDE_IN_ANGLES by ring_zone), else
//     across it.
//   - 180: the side's inward angle (A_SIDE_IN_ANGLES by dir), reach 50 when the aim is within
//     1024 of the side's angle (0x800E7030 by dir), else the distance across the side's axis.
// - The reach is at most dive_pct x 2.0 x (header byte 26 / 10.0) (dive_flags 0x01 when cut short) and at
//   least the minimum; the target is point_120 plus the reach along the aim (f32 x / z per slot at
//   0x800F1988 / 0x800F1990, 16 bytes a slot).
s32 dive_aim(Wrestler *w, Wrestler *o) {
    w->dive_flags = 0;
    s8 slot = (s8)w->slot;
    // s16 per slot at 0x800F1980: the dive's flight frames (Revenge's A_DIVE_TIMER)
    u32 timer_at = A_DIVE_TIMER + (u32)((s32)slot * 2);
    mem_w16(timer_at, (u16)((s32)w->anim_player[0x11] - (s32)w->anim_player[0x10] + 1));
    if (mem_s16(timer_at) <= 0)
        mem_w16(timer_at, 1);
    // The default case leaves the minimum reach (sp+88) unset in the original; the decomp uses 0. Unreachable:
    // the only callers are the bodies of 0x5A, 0x5B, 0x5C and 0x5D-0x61 (0x59's does not call it: that case is dead).
    f32 min_reach = 0.0f;
    switch (w->state) {
    case state::ApronDiveMove271:  // 0x59
        w->flags_lo &= ~(u32)flags_lo::OnApron;  // off the apron
        w->flags_lo |= flags_lo::OnFloor;        // to the floor
        min_reach = 50.0f;
        break;
    case state::ApronDiveMove272:  // 0x5A
        w->flags_lo &= ~(u32)flags_lo::OnApron;  // off the apron
        w->flags_lo |= flags_lo::OnFloor;        // to the floor
        min_reach = 90.0f;
        break;
    case state::ApronToRingMove:  // 0x5B
        w->flags_lo &= ~(u32)flags_lo::OnApron;  // off the apron
        w->flags_lo |= flags_lo::InRing;         // into the ring
        min_reach = 100.0f;
        break;
    case state::RunningFlyingMove:  // 0x5C
        min_reach = 50.0f;
        break;
    case state::TurnbuckleDiveMoves256And257: case state::TurnbuckleDiveMoves261And262:
    case state::TurnbuckleDiveMove279:  // 0x5D / 0x5F / 0x60: dives into the ring
        w->flags_lo &= ~(u32)flags_lo::OnApron;  // off the apron
        w->flags_lo |= flags_lo::InRing;         // into the ring
        min_reach = 0.0f;
        break;
    case state::TurnbuckleDiveMoves263And264: case state::TurnbuckleDiveMove280:  // 0x5E / 0x61
        w->flags_lo &= ~(u32)flags_lo::InRing;                // out of the ring
        w->flags_lo |= (flags_lo::OnApron | flags_lo::OnFloor);  // apron and floor
        // f64 -90.0 at 0x800E86F8, over the flight frames
        w->step_vec.y = (f32)(-90.0 / (f64)(f32)(s32)mem_s16(timer_at));
        min_reach = 0.0f;
        break;
    default:
        break;
    }
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } aim;  // sp+68: vec_xz_dist_angle's out record
    s32 joint = (s32)(s8)w->move_params[0x0E];  // aim_joint
    // The opponent's points from +0x4C, 16 bytes apart (joint 1 is point_120 at +0x5C)
    // Signed offset, like the N64's 32-bit addu (a negative joint points below +0x4C)
    vec_xz_dist_angle(&w->point_120, (Vec3 *)((u8 *)o + (s32)(0x4C + 16 * joint)), &aim);
    switch (w->move_num) {
    case 167: case 168: case 169:
        w->dive_flags |= dive_flags::DownedTargetDive;  // (World Tour docs: dive_flags 2)
        [[fallthrough]];
    case 166: case 181: {
        // s32 per dir at 0x800E7060: the corner direction
        s32 center_angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
        s32 diff = angle_diff(center_angle, aim.angle);
        if (abs_i(diff) >= 456) {
            if (diff < 0)
                aim.angle = angle_add(center_angle, 455);
            else
                aim.angle = angle_add(center_angle, -455);
        }
        break;
    }
    case 171:
        w->dive_flags |= dive_flags::DownedTargetDive;  // (World Tour docs: dive_flags 2)
        [[fallthrough]];
    case 170: case 182: {
        // s32 per dir at 0x800E7050
        s32 center_angle = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);
        s32 diff = angle_diff(center_angle, aim.angle);
        if (abs_i(diff) >= 1480) {
            if (diff < 0)
                aim.angle = angle_add(center_angle, 1479);
            else
                aim.angle = angle_add(center_angle, -1479);
        }
        break;
    }
    case 176:
        // s32 per side at 0x800E7030: the side's angle, by ring_zone
        if (abs_i(angle_diff(aim.angle, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->ring_zone))) >= 1024)
            aim.distance = 50.0f;
        else if (w->ring_zone & 1)
            aim.distance = absf(aim.dx);
        else
            aim.distance = absf(aim.dz);
        aim.angle = angle_add(w->facing, 2048);
        break;
    case 177: {
        Vec3 corner;  // sp+52; y is not set in the original (vec_xz_dist_angle reads x and z only)
        corner.y = 0.0f;
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+36
        if (w->flags_hi & flags_hi::CounterClockwise) {  // flags_hi 0x20 (set by hit_side_check for the side)
            // f32 x / z pairs by ring_zone at 0x800E78DC
            corner.x = mem_f32(0x800E78DCu + 8u * (u32)(s32)w->ring_zone);
            corner.z = mem_f32(0x800E78E0u + 8u * (u32)(s32)w->ring_zone);
            vec_xz_dist_angle(&w->point_120, &corner, &toward);
            s32 diff = angle_diff(toward.angle, aim.angle);
            if (diff > 0 || diff < -512) {  // outside -512..0
                if (diff > 0)
                    aim.angle = toward.angle;
                else
                    aim.angle = angle_add(toward.angle, 512);
            }
        } else {
            // f32 x / z pairs by ring_zone at 0x800E78FC
            corner.x = mem_f32(0x800E78FCu + 8u * (u32)(s32)w->ring_zone);
            corner.z = mem_f32(0x800E7900u + 8u * (u32)(s32)w->ring_zone);
            vec_xz_dist_angle(&w->point_120, &corner, &toward);
            s32 diff = angle_diff(toward.angle, aim.angle);
            if (diff < 0 || diff >= 513) {  // outside 0..512
                if (diff < 0)
                    aim.angle = toward.angle;
                else
                    aim.angle = angle_add(toward.angle, -512);
            }
        }
        break;
    }
    case 178: case 179:
        // the side's inward angle, by ring_zone
        if (abs_i(angle_diff(aim.angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone))) >= 1024)
            aim.distance = 100.0f;
        else if (w->ring_zone & 1)
            aim.distance = absf(aim.dx);
        else
            aim.distance = absf(aim.dz);
        aim.angle = w->facing;
        break;
    case 180:
        // the side's angle (0x800E7030 by dir)
        if (abs_i(angle_diff(aim.angle, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir))) < 1025)
            aim.distance = 50.0f;
        else if (w->dir & 1)
            aim.distance = absf(aim.dx);
        else
            aim.distance = absf(aim.dz);
        aim.angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the side's inward angle
        break;
    default:
        break;
    }
    // The reach: the move's dive_pct x 2.0 x (the header's byte 26 / 10.0). The byte is converted as an
    // unsigned int (the 2^32 correction branch is never taken for a u8).
    f64 dive_pct = (f64)(u32)w->move_params[0x1A];
    f32 reach = (f32)((dive_pct * 2.0) * ((f64)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach)) / 10.0));
    if (reach <= aim.distance) {
        aim.distance = reach;
        w->dive_flags |= dive_flags::ReachCut;  // cut short
    }
    if (aim.distance <= min_reach)
        aim.distance = min_reach;
    // vec_from_angle writes over the aim record (sp+68) in the original: x at dx, z at dz
    Vec3 along;
    along.y = aim.distance;
    vec_from_angle(aim.angle, aim.distance, &along);
    // f32 x / z per slot at 0x800F1988 / 0x800F1990, 16 bytes a slot: the dive target
    mem_wf32(A_DIVE_TARGET + (u32)((s32)slot * 16), w->point_120.x + along.x);
    mem_wf32(0x800F1990u + (u32)((s32)slot * 16), w->point_120.z + along.z);
    return aim.angle;
}

// N64 0x800BD684: whether `d` catches w's dive: 1 when it does (d to 0x39 step 3, the two paired).
// Revenge: dive_counter (0x800DB72C). What differs:
// - No dodge: a diver from behind (hit_side_check's flags_lo 0x800000) is never countered.
// - The partner check applies only in team matches (g_match_type 0x200).
// - The catch needs d blocking (0x39), or in 0x29 with state_flags 0x02 winning chance_roll 15, and in
//   both cases count_timer within the window 0x800E7950[header byte 24].
// - No timed press, no noncombatant check; the sound is 279.
// What it does:
// - hit_side_check(d, w); w behind d: 0.
// - Team match and d is w's partner: 0.
// - Blocking (0x39), or 0x29 with state_flags 0x02 and chance_roll(d, -, 15); then count_timer at most
//   the window: the counter sound, the two paired, d to 0x39 step 3.
s32 dive_counter(Wrestler *d, Wrestler *w) {
    hit_side_check(d, w);
    if (d->flags_lo & flags_lo::FromBehind)  // w is behind d
        return 0;
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && w->partner == d->slot)  // two teams: partners
        return 0;
    if (d->state != state::Blocking) {
        if (d->state != state::Dazed)
            return 0;
        if (!(d->state_flags & 0x02))  // R was the last of A / R / L pressed while dazed
            return 0;
        if (!chance_roll(d, nullptr, 15))
            return 0;
    }
    // s16 per header byte 24 at 0x800E7950: the block's counter window (frames)
    if (mem_s16(A_COUNTER_WINDOWS + 2u * (u32)(s32)mem_s8(d->attrs + offsetof(WrestlerAttrs, block_window))) < d->count_timer)
        return 0;
    host_sfx_slot(d->slot, 279);  // the counter sound
    d->opponent = w->slot;
    w->pair_other = d->slot;
    w->opponent = d->slot;
    wrestler_set_state_now(d, state::Blocking);
    d->state_step = 3;
    return 1;
}

// N64 0x800BD810: w's dive lands on d.
// Revenge: dive_land_hit (0x800DB874). What differs:
// - The pin / hold pairs are states 0x31-0x38.
// - d targets w unless partners in a team match (g_match_type 0x200).
// - The weapon is dropped with weapon_drop (Revenge weapon_release).
// - Down is flags_lo 0x10000 (to 0x50).
// - The hit flags are 0x400 (0x800 from behind), with the side taken by hit_side_check(d, w).
// - Apron is flags_lo 0x08 (to 0x56).
// - Carrying is 0x66 / 0x67, and for the carried one the from-behind bit (0x800000) is set on carrier and
//   d from relative_facing(d, w) bit 2, not copied from d.
// - The knockdown is 0x24.
// What it does:
// - On a pin or hold (0x31 / 0x35 / 0x37 the attacker, 0x32 / 0x36 / 0x38 the defender's attacker)
//   state_flags 0x10 breaks it up.
// - Otherwise d is paired with w (and targets w unless team partners); d drops its weapon, w's move is counted.
// - Down (flags_lo 0x10000): 0x50. Else hit_flags 0x400 (|0x800 from behind), 10 spirit off in a taunt
//   (0x16); on the apron (flags_lo 0x08) over the ropes (0x56); carrying (0x66) state_flags 0x04;
//   carried (0x67) passes it to the carrier; else the aftermath, or knocked down (0x24).
void dive_land_hit(Wrestler *w, Wrestler *d) {
    w->hits_taken = 0;
    switch (d->state) {
    case state::PinAttacker: case state::GroundHoldAttacker: case state::PinFromMoveAttacker:
        d->state_flags |= state_flags::BrokenUp;  // broken up
        return;
    case state::PinDefender: case state::GroundHoldDefender: case state::PinFromMoveDefender: {
        s32 holder = d->opponent;
        // the original does not check the slot
        if ((u32)holder >= 4) WT_UNDECOMPILED("dive_land_hit: opponent slot out of range");
        g_wrestlers[holder].state_flags |= state_flags::BrokenUp;  // broken up
        return;
    }
    default:
        break;
    }
    d->pair_other = w->slot;
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag) || w->partner != d->slot)  // not team partners
        d->opponent = w->slot;
    weapon_drop(d);
    move_use_count(w);
    if (d->flags_lo & flags_lo::Down) {  // lying
        wrestler_set_state_now(d, state::HitWhileDown);  // 0x50
        return;
    }
    d->hit_flags = hit_flags::Dive;  // a dive
    hit_side_check(d, w);
    if (d->flags_lo & flags_lo::FromBehind)  // from behind
        d->hit_flags |= hit_flags::FromBehind;
    if (d->state == state::Taunt)
        wrestler_add_spirit(d, -10);
    if (d->flags_lo & flags_lo::OnApron) {  // on the apron
        wrestler_set_state_free_now(d, state::KnockedOverTopRope);  // 0x56
        return;
    }
    if (d->state == state::CarryAttacker) {
        d->state_flags |= 0x04;  // ?
        return;
    }
    if (d->state == state::CarryDefender) {
        for (s16 i = 0; i < 4; i++) {
            Wrestler *carrier = &g_wrestlers[i];
            if (carrier->state != state::CarryAttacker)
                continue;
            carrier->flags_lo &= ~(u32)flags_lo::FromBehind;  // not from behind
            d->flags_lo &= ~(u32)flags_lo::FromBehind;
            if (relative_facing(d, w) & 2) {  // d faces away from w
                carrier->flags_lo |= flags_lo::FromBehind;  // from behind
                d->flags_lo |= flags_lo::FromBehind;
            }
            carrier->state_flags |= 0x10;
            d->opponent = (s8)i;
            d->third_slot = w->slot;
            break;
        }
        return;
    }
    if (move_aftermath_check(w, d, 0))
        return;
    wrestler_set_state_free_now(d, state::KnockedDown);  // 0x24
}

// N64 0x800BFD00: states 0x5D-0x61, the dive off the turnbuckle (called from the state's wrapper).
// Revenge: state_6B_turnbuckle_dive_moves256_and257_body (0x800DDAC8). What differs:
// - Step 0's fixed animation is 3019 (Revenge 3858); the aim turns about on move flag 0x10 (Revenge 0x08).
//   Step 1 calls move_stat_count(w, NULL, 0) (Revenge move_stat_count(w, 0)).
// - Step 2 does not clear the slot's frame bit, and a dive onto a lying target does no hold-pair marking: one
//   strike_hit_test 12 (Revenge 14); the target counts as down on flags_lo 0x10000 alone (Revenge Down or
//   InHold). The other tests are 13 for 0x60 / 0x61 (Revenge 15) and 11 with dive_counter (Revenge 13).
// - Step 3's end: no dive_flags 0x02 -> anim_end_apply, then 0x27 when landed else dive_crash (the
//   miss Revenge writes out inline). A target that rolls clear goes to 0x28 step 5 (Revenge step 7); the
//   diver's animation is then chosen by move flag 0x20 (Revenge 0x10).
// - The target's opponent is set unless it is a two-team match (match type 0x200) and the target is the
//   diver's partner (Revenge: only the partner test).
// - State 0x5F: no side-angle or face-down test and no fall_move_param; the pin pair is taken whenever the reach
//   was not cut and the dive hit the current opponent.
// flags_hi 0x10 throughout. The dive's facing is a per-slot s32 at 0x800F19E0, the slot it hit a per-slot
// s8 at 0x800F19D8.
// - Step 0 aims: the move's animation 0, the aim (turned about by move flag 0x10 in 0x5D-0x61), 3019.
// - Step 1 turns to the aim (136 a frame), then the move's animation 0 in mode 3, the move statistics.
// - Step 2 tests for the landing: into dive_land_hit or the pin / hold break-up.
// - Step 3 flies and resolves the dive at the end of the animation, by dive_flags: 0x08 landed, 0x04 hit
//   standing, 0x10 the waiting target rolls clear, 0x20 broke up a pair, 0x01 reach cut.
// - Steps 4-6 play out the landing.
void state_5D_turnbuckle_dive_moves256_and257_body() {
    Wrestler *w = g_cur_wrestler;
    // The original ORs the 64-bit flags pair with 0x10'00000000 (flags_lo is stored back unchanged).
    w->flags_hi |= flags_hi::Aerial;  // diving
    u32 facing_at = 0x800F19E0u + 4u * (u32)(s32)g_cur_slot;  // s32 per slot: the dive's facing
    u32 hit_at = 0x800F19D8u + (u32)(s32)g_cur_slot;          // s8 per slot: the slot the dive hit, or -1
    switch ((u16)w->state_step) {  // lhu: read unsigned; jump table 0x800E888C
    case 0: {
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        mem_w32(facing_at, (u32)dive_aim(w, g_cur_opponent));
        // jump table 0x800E88A8: 0x5D-0x61 all take the same test (two identical copies of the code).
        if ((u32)(s32)(w->state - state::TurnbuckleDiveMoves256And257) < 5) {
            if (w->move & move_flags::DiveTurnedAbout)
                mem_w32(facing_at, (u32)angle_add(mem_s32(facing_at), 2048));  // turned about
        }
        wrestler_set_anim(w, 3019, 1);
        w->state_step++;
    }
        [[fallthrough]];
    case 1:
        if (wrestler_turn_toward(w, mem_s32(facing_at), 136, 0)) {
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
            move_stat_count(w, nullptr, 0);
            w->state_step++;
        }
        return;
    case 2:
        if (w->dive_flags & dive_flags::DownedTargetDive) {  // a dive onto a lying target
            mem_w8(hit_at, (u8)(s8)strike_hit_test(w, 12));
            if (mem_s8(hit_at) != -1) {
                w->dive_flags |= dive_flags::Landed;  // landed
                s8 hit_slot = mem_s8(hit_at);
                // the original does not check the slot
                if ((u32)(s32)hit_slot >= 4) WT_UNDECOMPILED("state_5D_turnbuckle_dive_moves256_and257_body: hit slot out of range");
                Wrestler *d = &g_wrestlers[hit_slot];
                // The original tests the 64-bit flags pair against 0x10000 (flags_hi mask 0).
                if (d->flags_lo & flags_lo::Down) {  // down / in a pin or hold
                    switch ((u32)(s32)(d->state - state::PinAttacker)) {  // jump table 0x800E88BC
                    case 0: case 4: case 6:  // 0x31 / 0x35 / 0x37: the attacker of a pin or hold
                        d->state_flags |= state_flags::BrokenUp;  // broken up
                        w->dive_flags |= dive_flags::BrokeUpPair;     // broke up a pair
                        break;
                    case 1: case 5: case 7: {  // 0x32 / 0x36 / 0x38: the defender
                        s8 holder = d->opponent;
                        // the original does not check the slot
                        if ((u32)(s32)holder >= 4) WT_UNDECOMPILED("state_5D_turnbuckle_dive_moves256_and257_body: opponent slot out of range");
                        g_wrestlers[holder].state_flags |= state_flags::BrokenUp;  // broken up
                        w->dive_flags |= dive_flags::BrokeUpPair;                      // broke up a pair
                        break;
                    }
                    default:  // 0x33 / 0x34 and others
                        d->count_timer = (s16)(d->count_timer + 30);
                        break;
                    }
                } else {
                    w->dive_flags |= dive_flags::HitStanding;  // hit standing
                    dive_land_hit(w, d);
                }
                w->state_step++;
            }
        } else if (w->state == state::TurnbuckleDiveMove279 || w->state == state::TurnbuckleDiveMove280) {
            // 0x60 / 0x61
            mem_w8(hit_at, (u8)(s8)strike_hit_test(w, 13));
            if (mem_s8(hit_at) != -1) {
                w->dive_flags |= dive_flags::Landed;  // landed
                s8 hit_slot = mem_s8(hit_at);
                // the original does not check the slot
                if ((u32)(s32)hit_slot >= 4) WT_UNDECOMPILED("state_5D_turnbuckle_dive_moves256_and257_body: hit slot out of range");
                dive_land_hit(w, &g_wrestlers[hit_slot]);
                w->state_step++;
            }
        } else {
            mem_w8(hit_at, (u8)(s8)strike_hit_test(w, 11));
            if (mem_s8(hit_at) != -1) {
                s8 hit_slot = mem_s8(hit_at);
                // the original does not check the slot
                if ((u32)(s32)hit_slot >= 4) WT_UNDECOMPILED("state_5D_turnbuckle_dive_moves256_and257_body: hit slot out of range");
                if (!dive_counter(&g_wrestlers[hit_slot], w)) {
                    w->dive_flags |= dive_flags::Landed;  // landed
                    hit_slot = mem_s8(hit_at);
                    dive_land_hit(w, &g_wrestlers[hit_slot]);
                    w->state_step++;
                }
            }
        }
        [[fallthrough]];
    case 3: {
        aerial_step(w, g_cur_opponent);
        if (w->anim_frames_left > 0)
            return;
        s16 state_now = w->state;
        // 0x5E / 0x61
        if (state_now == state::TurnbuckleDiveMoves263And264 || state_now == state::TurnbuckleDiveMove280) {
            // The original tests the 64-bit flags pair against 0xC (flags_hi mask 0).
            if (w->flags_lo & (flags_lo::InRing | flags_lo::OnApron))  // in the ring or on the apron
                w->pos.y = 90.0f;
            else
                w->pos.y = 0.0f;
        }
        if (!(w->dive_flags & dive_flags::DownedTargetDive)) {
            anim_end_apply(w);
            if (w->dive_flags & dive_flags::Landed)
                wrestler_set_state_now(w, state::SettleAfterAnimation);
            else
                dive_crash(w);
            return;
        }
        if (!(w->dive_flags & dive_flags::Landed)) {  // missed
            wrestler_set_anim(w, move_anim_id(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (w->dive_flags & dive_flags::HitStanding) {  // hit a standing wrestler
            wrestler_set_anim(w, move_anim_id(w, 1), 1);
            move_use_count(w);
            w->state_step = 4;
            return;
        }
        s8 hit_slot = mem_s8(hit_at);
        // the original does not check the slot
        if ((u32)(s32)hit_slot >= 4) WT_UNDECOMPILED("state_5D_turnbuckle_dive_moves256_and257_body: hit slot out of range");
        Wrestler *d = &g_wrestlers[hit_slot];
        if (w->dive_flags & dive_flags::TargetKeptDown) {  // the target waited and rolls clear: the dive fails
            wrestler_set_state_now(d, state::LyingDown);
            d->state_step = 5;
            d->opponent = g_cur_slot;
            if (w->move & move_flags::DiveSelfDamage) {
                wrestler_set_anim(w, move_anim_id(w, 2), 1);
                w->state_step = 6;
            } else {
                wrestler_set_anim(w, move_anim_id(w, 3), 1);
                w->state_step = 5;
            }
            return;
        }
        if (w->state == state::TurnbuckleDiveMoves261And262) {  // 0x5F
            move_use_count(w);
            if (w->dive_flags & dive_flags::BrokeUpPair) {  // broke up a pair
                wrestler_set_anim(w, move_anim_id(w, 4), 1);
                w->state_step = 4;
                return;
            }
            // In a two-team match a partner keeps its opponent.
            if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag) || d->partner != g_cur_slot)
                d->opponent = g_cur_slot;
            d->pair_other = g_cur_slot;
            // reach cut, or not the opponent
            if ((w->dive_flags & dive_flags::ReachCut) || mem_s8(hit_at) != g_cur_opp_slot) {
                wrestler_set_state_now(d, state::HitWhileDown);
                wrestler_set_anim(w, move_anim_id(w, 4), 1);
                w->state_step = 4;
                return;
            }
            // Into the pin pair. The original ORs the 64-bit flags pairs (0x4'06000000 and 0x4'02000000).
            wrestler_set_anim(w, move_anim_id(w, 1), 1);
            w->flags_hi |= flags_hi::Busy;                              // busy
            w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);  // updated, pair leader
            Wrestler *o = g_cur_opponent;
            o->flags_hi |= flags_hi::Busy;     // busy
            o->flags_lo |= flags_lo::Updated;  // updated
            w->pair_slot = g_cur_opp_slot;
            wrestler_set_state(w, state::PinAttacker);
            wrestler_set_state(g_cur_opponent, state::PinDefender);
            w->state_step = 3;
            g_cur_opponent->state_step = 3;
            return;
        }
        wrestler_set_anim(w, move_anim_id(w, 1), 1);
        move_use_count(w);
        if (!(w->dive_flags & dive_flags::BrokeUpPair)) {  // not a broken-up pair
            wrestler_set_state_now(d, state::HitWhileDown);
            // In a two-team match a partner keeps its opponent.
            if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag) || d->partner != g_cur_slot)
                d->opponent = g_cur_slot;
            d->pair_other = g_cur_slot;
        }
        w->state_step = 4;
        return;
    }
    case 4:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    case 5:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        dive_crash(w);
        return;
    case 6:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 36);
        apply_damage(w, g_cur_opponent, w);
        if (pose_lying_set_flags(w))
            wrestler_add_spirit(w, (s8)w->move_params[0x16]);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    default:
        return;
    }
}

// N64 0x800A9940: handler of state 0x09 (turnbuckle): calls its body.
// Revenge: state_0A_turnbuckle_perch (0x8009F80C). No difference found.
void state_09_turnbuckle_perch() {
    state_09_turnbuckle_perch_body();
}

// N64 0x800BC63C: the top-rope dive move slot for diving at `target`.
// - target carried (state 0x67) before its step 3: 182 on the floor (flags_lo 0x10), else 181.
// - target in the ring (flags_lo 0x04): standing 166; lying (0x10000): 167, except when not flags_lo 0x8000
//   and w's header trait 0x2000000, with |angle_diff(the angle toward the opponent, target facing)| in
//   797..1251: 169 when w is SPECIAL (flags_lo 0x1000), else 168.
// - target on the apron (flags_lo 0x08): 170.
// - target on the floor (flags_lo 0x10): lying 171, else 170.
// - Otherwise the original returns with v0 unset (see the comment there).
// Revenge: turnbuckle_dive_move (0x800DA9C0).
s16 dive_pick(Wrestler *w, Wrestler *target) {
    // 64-bit flag tests throughout: the flags_hi half is masked with 0.
    if (target->state == state::CarryDefender && target->state_step < 3) {  // 0x67
        if (target->flags_lo & flags_lo::OnFloor)  // on the floor
            return 182;
        return 181;
    }
    if (target->flags_lo & flags_lo::InRing) {  // in the ring
        if (!(target->flags_lo & flags_lo::Down))  // standing
            return 166;
        // attrs holds the N64 address of the move-set header; its traits word at +0x1C
        if ((target->flags_lo & flags_lo::FaceDown) || !(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x2000000))
            return 167;
        // the angle toward the opponent, as in Revenge
        s32 apart = abs_i(angle_diff(mem_s32(A_FACING_TO_OPPONENT), target->facing));  // sp+36
        if (apart >= 797 && apart < 1252) {
            if (w->flags_lo & flags_lo::Special)  // SPECIAL
                return 169;
            return 168;
        }
        return 167;
    }
    if (target->flags_lo & flags_lo::OnApron)  // on the apron
        return 170;
    if (target->flags_lo & flags_lo::OnFloor) {  // on the floor
        if (target->flags_lo & flags_lo::Down)  // lying
            return 171;
        return 170;
    }
    // ? the original returns here without setting v0 (the caller's leftover value comes back); 0 stands in
    // for it.
    return 0;
}

// N64 0x800BD244: one frame of a dive's flight: between anim_player +0x10 and +0x11 the wrestler moves
// toward the dive target over the frames left; dive_flags 0x10 (the target waits) is cleared once the opponent
// is not in 0x28 step 3; from anim_player +9 on it is kept in bounds.
// Revenge: aerial_step (0x800DB348). Numbers only: flags_hi 0x200 (in flight), flags_lo 0x08 cleared at the
// end, the window bytes anim_player +0x10 / +0x11, the point base +0x4C + 16 * move_params +0x0B, the
// tables 0x800F1980 / 0x800F1988, states 0x5E / 0x61 and 0x28; the slot is read with lb.
// - flags_hi 0x200 set.
// - In the flight window: the xz line from w's point by move_params +0x0B to the slot's target is split
//   over the frames left into step_vec; w moves by it; in 0x5E / 0x61 also y by step_vec.y; the frames
//   left count down.
// - dive_flags 0x02: unless the opponent is in 0x28 at step 3, bit 0x10 is cleared.
// - From anim_player +9: flags_hi 0x200 and flags_lo 0x08 cleared, keep_in_bounds_self(4.0, 0, 0xFFFFE).
void aerial_step(Wrestler *w, Wrestler *o) {
    w->flags_hi |= flags_hi::Airborne;  // the original also ors 0 into flags_lo
    s8 slot = w->slot;  // sp+63
    if (!(w->anim_frame < (s32)w->anim_player[0x10]) && !((s32)w->anim_player[0x11] < w->anim_frame)) {
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+40: vec_xz_dist_angle's out record
        s32 point = (s32)(s8)w->move_params[0x0B];  // lb +0x383
        // f32 x / y / z per slot at 0x800F1988, 16 bytes a slot: the dive target (copied to a host Vec3).
        u32 target_at = A_DIVE_TARGET + (u32)((s32)slot * 16);
        Vec3 target;
        target.x = mem_f32(target_at + 0);
        target.y = mem_f32(target_at + 4);
        target.z = mem_f32(target_at + 8);
        vec_xz_dist_angle(&wf<Vec3>(w, (u32)(0x4C + 16 * point)), &target, &toward);
        // s16 per slot at 0x800F1980: the dive's flight frames left (Revenge's A_DIVE_TIMER)
        f32 step = toward.distance / (f32)(s32)mem_s16(A_DIVE_TIMER + (u32)((s32)slot * 2));  // sp+56
        vec_from_angle(toward.angle, step, &w->step_vec);
        wrestler_translate(w, &w->step_vec);
        if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280)  // 0x5E / 0x61
            w->pos.y = w->pos.y + w->step_vec.y;
        u32 timer_at = A_DIVE_TIMER + (u32)((s32)slot * 2);
        mem_w16(timer_at, (u16)(mem_s16(timer_at) - 1));
    }
    if (w->dive_flags & dive_flags::DownedTargetDive) {  // dive onto a lying target
        if (o->state != state::LyingDown || o->state_step != 3)  // not 0x28 at step 3
            w->dive_flags = (u8)(w->dive_flags & ~dive_flags::TargetKeptDown);
    }
    if (!(w->anim_frame < (s32)w->anim_player[ap::HitEnd])) {
        w->flags_hi &= ~(u32)flags_hi::Airborne;
        w->flags_lo &= ~(u32)flags_lo::OnApron;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    }
}

// N64 0x800BD484: a dive that missed (or whose lying target rolled away, state 0x5D step 5): generic move 35 (the
// crash) is stamped on the wrestler being
// updated and hits it (attacker and defender both itself); when `w` is lying it gets that
// move's dive_value as spirit; then it goes to the neutral state for its pose.
void dive_crash(Wrestler *w) {
    // The stamp and the hit use the context's wrestler (g_cur_wrestler2), not the argument.
    wrestler_set_generic_move(g_cur_wrestler, 35);
    apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
    if (pose_lying_set_flags(w) != 0)
        wrestler_add_spirit(w, (s16)(s8)w->move_params[0x16]);  // dive_value (lb)
    wrestler_settle_pose(w);
}

// N64 0x800BD508: the hit test of the apron / dive states 0x57-0x5C: the strike kind by state; a hit that the
// target does not counter (dive_counter) lands (dive_land_hit) and returns 1, else 0.
// Revenge: special_move_kind (0x800DB4FC). The kind comes from the state, not the move number (state 0x57 10,
// 0x58 5, 0x59 / 0x5A 6, 0x5B 8 for move 178 else 9, 0x5C 7); no kind-11 case marking the opponent and its
// opponent; the hit test is made for g_cur_wrestler2, not `w`; returns s32.
s32 special_move_kind(Wrestler *w) {
    s16 kind;
    switch (w->state) {  // lh, state - 0x57 unsigned < 6, jump table 0x800E8744
    case state::RunningMoveOffTheSide:  // 0x57
        kind = 10;
        break;
    case state::RopeTaunt:  // 0x58
        kind = 5;
        break;
    case state::ApronDiveMove271:  // 0x59
    case state::ApronDiveMove272:  // 0x5A
        kind = 6;
        break;
    case state::ApronToRingMove:  // 0x5B
        if (w->move_num == 178)
            kind = 8;
        else
            kind = 9;
        break;
    case state::RunningFlyingMove:  // 0x5C
        kind = 7;
        break;
    default:
        // ? the original goes on with the kind's stack slot unset (whatever it held).
        WT_UNDECOMPILED("strike kind unset: state not 0x57-0x5C");
    }
    // The original tests g_cur_wrestler2 (0x800F1670), the host's g_cur_wrestler, not `w`.
    s8 target = (s8)strike_hit_test(g_cur_wrestler, kind);
    if (target == -1)
        return 0;
    if ((u32)target >= 4) WT_UNDECOMPILED("hit slot out of range");  // the original does not check
    if (dive_counter(&g_wrestlers[target], w) != 0)
        return 0;
    dive_land_hit(w, &g_wrestlers[target]);
    return 1;
}

// N64 0x800BDC60: the body of the turnbuckle state (state_09_turnbuckle_perch): climbing the corner, waiting on the
// top, and the dive, the move from the top (slot 149) or the climb down.
// Revenge: state_0A_turnbuckle_perch_body (0x800DBB80). What differs:
// - No tag_reach_flags_update or weapon_release: step 1 clears flags_lo 0x80000 instead.
// - The climb-down request is flags_lo 0x80000 (R, the winner decided, the opponent's position) and the
//   climb flag is state_flags 0x1, not a scratch_flags.
// - The input byte is g_cur_far, tested with A / B / C-down held.
// - The climb check is flags_lo 0x1000 or the header traits 0x4000 (not can_climb_turnbuckle).
// - The dive move is dive_pick (moves 166-171 / 181 / 182, climb kind from header bytes 17-22).
// - A debug shortcut (g_debug_flags 1 with Z: climb kind 0) that never passes: the remapped buttons have no Z.
// - The C-up tag try is tag_try_partner then apron_enter_try, gated on A / B / C-down held and the timer.
// - Step 4 has no move-193 hold on the opponent, step 5 has no recover call (it ends in 0x27 itself),
//   steps 6 and 7 differ in what they call.
// What it does:
// - Step 0: on the apron (flags_lo 0x8) flags_lo 0x4000; else w is moved to 73.54 from its corner
//   (0x800E6FF0 by dir) along the line from the corner. Then step 1.
// - Step 1: flags_lo 0x80000 cleared. On the apron: state_flags 0x1, climb kind 4 (flags_hi 0x20) or 5,
//   animation 3356 / 3358 or 3357 / 3359 (by flags_lo 0x4000), mode 3, step 3. Else, with flags_lo 0x1000 or
//   header traits 0x4000: state_flags 0x1, the dive move (dive_pick, kept per slot at 0x800F19D0) gives the
//   climb kind from the header; animation 3012 + kind (mode 2); an opponent in 0x28 stays down longer:
//   escape += anim_player +4 (the climb's frames). Else animation 3016 (mode 2). pair_scripted_place alone, step 2.
// - Step 2: R pressed sets flags_lo 0x80000; at the end of the slide step 3 (climbing) or 6.
// - Step 3: R the same; at the end of the animation the facing from the corner tables by kind, animation
//   3020 (mode 1), count_timer 0, step 4.
// - Step 4 (on the top): flags_hi 0x40410. The winner decided sets flags_lo 0x80000 and skips the input.
//   Else R sets 0x80000; with g_cur_far and A / B / C-down held inside 150 frames: move 149, step 7. C-up
//   with A / B / C-down held inside 150 frames and no flags_lo 0x2: tag_try_partner / apron_enter_try. Holding
//   A / B / C-down without 0x80000 counts up to 150. Then 0x80000 when w may not act and the opponent is in
//   the ring, or with the ring-out count off and the opponent on the floor. With 0x80000: the climb-down
//   animation by kind (mode 1), step 5. Else the dive: dive_pick again (168 after 169 stays 169),
//   wrestler_start_move, and the dive state 0x5D-0x61 by move.
// - Step 5: flags_hi 0x10 before busy_start (anim_player +0x0C); at the end of the animation the last frame,
//   state 0x27.
// - Step 6 (could not climb): at the end of the animation generic move 38 on itself (wrestler_set_generic_move 38,
//   self-hit), the last frame, state 0x27.
// - Step 7 (move 149 from the top): flags_hi 0x40010, count_timer up, R sets 0x80000; at the end of the
//   animation the hit on the opponent, animation 3020, step 4.
void state_09_turnbuckle_perch_body() {
    Wrestler *w;
    switch (g_cur_wrestler->state_step) {  // lhu, unsigned < 8
    case 0:
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron
            w->flags_lo |= 0x4000;  // ? picks the second climb animation in step 1
        } else {
            Vec3 corner;  // sp+56; the original leaves y (sp+60) unwritten, vec_xz_dist_angle reads x and z
            // f32 x / z pairs per dir at 0x800E6FF0: the ring corner points
            corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)g_cur_wrestler->dir);
            corner.y = 0.0f;
            corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)g_cur_wrestler->dir);
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } corner_line;  // sp+40: vec_xz_dist_angle's out record
            vec_xz_dist_angle(&corner, &g_cur_wrestler->point_120, &corner_line);
            // f64 73.53910526280188 at 0x800E87A0
            f32 shift = (f32)(73.53910526280188 - (f64)corner_line.distance);
            vec_from_angle(corner_line.angle, shift, &g_cur_wrestler->step_vec);
            wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1: {
        g_cur_wrestler->flags_lo &= 0xFFF7FFFFu;  // the climb-down request cleared
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::OnApron) {  // from the apron
            w->state_flags = (u16)(w->state_flags | 0x1);  // climbing
            s16 anim;  // sp+74
            if (g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) {
                mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), 4);
                anim = (g_cur_wrestler->flags_lo & 0x4000) ? 3358 : 3356;
            } else {
                mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), 5);
                anim = (g_cur_wrestler->flags_lo & 0x4000) ? 3359 : 3357;
            }
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            g_cur_wrestler->state_step = 3;
            return;
        }
        // flags_lo Special or the header's traits bit 0x4000 (the attribute record, RDRAM)
        if ((w->flags_lo & flags_lo::Special) || (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x4000)) {
            g_cur_wrestler->state_flags = (u16)(g_cur_wrestler->state_flags | 0x1);  // climbing
            s16 move = dive_pick(g_cur_wrestler, g_cur_opponent);
            // s16 per slot at 0x800F19D0: the dive move picked when the climb started
            mem_w16(0x800F19D0u + (u32)((s32)g_cur_slot * 2), (u16)move);
            s16 picked = mem_s16(0x800F19D0u + (u32)((s32)g_cur_slot * 2));
            switch (picked) {  // (picked - 166) unsigned < 17
            case 166: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, climb_kind))); break;
            case 167: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, climb_kind) + 1)); break;
            case 168: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, climb_kind) + 2)); break;
            case 169: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, climb_kind) + 3)); break;
            case 170: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, climb_kind) + 4)); break;
            case 171: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, climb_kind) + 5)); break;
            case 181: case 182: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), 2); break;
            default: break;  // the kind stays as it was
            }
            // Debug shortcut: g_debug_flags bit 0 with Z held climbs with kind 0.
            if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (g_cur_buttons & btn::Z))
                mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), 0);
            wrestler_set_anim(g_cur_wrestler,
                              (s16)(mem_s16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2)) + 3012), 2);
            Wrestler *o = g_cur_opponent;
            if (o->state == state::LyingDown)  // 0x28 down: he stays down longer by the climb's frames
                o->escape = (s16)(o->escape + g_cur_wrestler->anim_player[4]);  // lh +0x16 += lbu +0x35C
        } else {
            wrestler_set_anim(g_cur_wrestler, 3016, 2);  // the pose for those who cannot climb
        }
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 2:
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->flags_lo |= 0x80000;  // climb down
        if (pair_slide_step(g_cur_wrestler, nullptr) == 0)
            return;
        w = g_cur_wrestler;
        if (w->state_flags & 0x1)
            w->state_step = (s16)(w->state_step + 1);
        else
            g_cur_wrestler->state_step = 6;
        return;
    case 3: {
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->flags_lo |= 0x80000;  // climb down
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        u16 kind = mem_u16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2));
        switch (kind) {  // unsigned < 6
        case 0: case 1:
            // s32 per dir at 0x800E7050: the corner's outward angle
            g_cur_wrestler->facing = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);
            break;
        case 2: case 3: case 4: case 5:
            // s32 per dir at 0x800E7060: the corner's inward angle
            g_cur_wrestler->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);
            break;
        default:
            break;
        }
        wrestler_set_anim(g_cur_wrestler, 3020, 1);  // standing on the top
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 4: {
        // on the turnbuckle
        g_cur_wrestler->flags_hi |= (flags_hi::Aerial | flags_hi::HeadLook | flags_hi::AtCornerPost);
        if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) {  // the winner is decided
            g_cur_wrestler->flags_lo |= 0x80000;  // climb down
        } else {
            if (g_cur_pressed & btn::R)
                g_cur_wrestler->flags_lo |= 0x80000;  // climb down
            if (g_cur_far != 0 && (g_cur_buttons & (btn::A | btn::B | btn::CDown)) &&
                g_cur_wrestler->count_timer < 150) {
                // The move from the top (slot 149)
                wrestler_start_move(g_cur_wrestler, g_cur_slot, 149);
                s16 anim = move_anim_id(g_cur_wrestler, 0);
                wrestler_set_anim(g_cur_wrestler, anim, 1);
                g_cur_wrestler->state_step = 7;
                return;
            }
            if ((g_cur_pressed & btn::CUp) && (g_cur_buttons & (btn::A | btn::B | btn::CDown)) &&
                g_cur_wrestler->count_timer < 150 && !(g_cur_wrestler->flags_lo & flags_lo::Legal)) {
                if (tag_try_partner(g_cur_wrestler) != 0)
                    return;
                if (apron_enter_try(g_cur_wrestler) != 0)
                    return;
            }
            if ((g_cur_buttons & (btn::A | btn::B | btn::CDown)) && !(g_cur_wrestler->flags_lo & 0x80000)) {
                g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
                if (g_cur_wrestler->count_timer < 150)
                    return;
            }
        }
        // w may not act and the opponent is in the ring: climb down
        if (!wrestler_may_act(g_cur_wrestler) && (g_cur_opponent->flags_lo & flags_lo::InRing))
            g_cur_wrestler->flags_lo |= 0x80000;
        // the in-ring-only rule with the opponent on the floor: climb down
        if ((mem_u16(A_MATCH_RULES) & match_rules::InRingOnly) && (g_cur_opponent->flags_lo & flags_lo::OnFloor))
            g_cur_wrestler->flags_lo |= 0x80000;
        if (g_cur_wrestler->flags_lo & 0x80000) {
            // Climb down: the animation by the climb kind.
            u16 kind = mem_u16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2));
            s16 anim;  // sp+74
            switch (kind) {  // unsigned < 6
            case 0: case 1: anim = 3018; break;
            case 2: case 3: anim = 3017; break;
            case 4: anim = 3361; break;
            case 5: anim = 3360; break;
            default:
                // ? any other kind passes the stack slot sp+74 unwritten in this call.
                WT_UNDECOMPILED("climb-down animation from an unwritten stack slot (kind not 0-5)");
            }
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        // The dive: the move picked again; 168 picked after 169 at the climb stays 169.
        s16 climb_move = mem_s16(0x800F19D0u + (u32)((s32)g_cur_slot * 2));  // sp+76
        s16 move = dive_pick(g_cur_wrestler, g_cur_opponent);                 // sp+78
        if (move != climb_move && move == 168 && climb_move == 169)
            move = 169;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
        s16 dive_state;  // sp+72
        switch (move) {  // (move - 166) unsigned < 17
        case 166: case 167: dive_state = state::TurnbuckleDiveMoves256And257; break;  // 0x5D
        case 170: case 171: dive_state = state::TurnbuckleDiveMoves263And264; break;  // 0x5E
        case 168: case 169: dive_state = state::TurnbuckleDiveMoves261And262; break;  // 0x5F
        case 181: dive_state = state::TurnbuckleDiveMove279; break;                   // 0x60
        case 182: dive_state = state::TurnbuckleDiveMove280; break;                   // 0x61
        default:
            // ? any other move passes the stack slot sp+72 unwritten in this call.
            WT_UNDECOMPILED("dive state from an unwritten stack slot (move not in the table)");
        }
        wrestler_set_state_now(g_cur_wrestler, dive_state);
        return;
    }
    case 5:
        // Before AnimPlayer.busy_start (+0x0C, lbu +0x364): flags_hi Aerial.
        if (g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::BusyStart])
            g_cur_wrestler->flags_hi |= flags_hi::Aerial;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    case 6:
        // Could not climb: generic move 38 on itself.
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 38);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    case 7:
        g_cur_wrestler->flags_hi |= (flags_hi::Aerial | flags_hi::AtCornerPost);
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->flags_lo |= 0x80000;  // climb down
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        wrestler_set_anim(g_cur_wrestler, 3020, 1);
        g_cur_wrestler->state_step = 4;
        return;
    default:
        return;
    }
}
}  // namespace wt
