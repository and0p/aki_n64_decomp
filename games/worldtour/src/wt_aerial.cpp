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
//   - 166 / 181 (167-169 with flags_ea 0x02): within 455 of 0x800E7060 by dir; 170 / 182 (171 with
//     0x02): within 1479 of 0x800E7050 by dir.
//   - 176: the facing turned about, reach 50 off the side line (0x800E7030 by ring_zone), else across it.
//   - 177: kept within 512 of the line to a corner point (by ring_zone; which table by flags_hi 0x20).
//   - 178 / 179: the facing, reach 100 off the inward line (g_facing_quadrant_angles by ring_zone), else
//     across it.
//   - 180: the side's inward angle (g_facing_quadrant_angles by dir), reach 50 when the aim is within
//     1024 of the side's angle (0x800E7030 by dir), else the distance across the side's axis.
// - The reach is at most dive_pct x 2.0 x (header byte 26 / 10.0) (flags_ea 0x01 when cut short) and at
//   least the minimum; the target is point_120 plus the reach along the aim (f32 x / z per slot at
//   0x800F1988 / 0x800F1990, 16 bytes a slot).
s32 dive_aim(Wrestler *w, Wrestler *o) {
    w->flags_ea = 0;
    s8 slot = (s8)w->slot;
    // s16 per slot at 0x800F1980: the dive's flight frames (Revenge's A_DIVE_TIMER)
    u32 timer_at = A_DIVE_TIMER + (u32)((s32)slot * 2);
    mem_w16(timer_at, (u16)((s32)w->anim_player[0x11] - (s32)w->anim_player[0x10] + 1));
    if (mem_s16(timer_at) <= 0)
        mem_w16(timer_at, 1);
    // The default case leaves the minimum reach (sp+88) unset in the original; the decomp uses 0. Unreachable:
    // the only callers are state_5A_apron_dive_move272/5B/5C/5D_body, run from the dive states 0x59-0x61.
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
        w->flags_ea |= flags_ea::DownedTargetDive;  // (World Tour docs: dive_flags 2)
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
        w->flags_ea |= flags_ea::DownedTargetDive;  // (World Tour docs: dive_flags 2)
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
    f32 reach = (f32)((dive_pct * 2.0) * ((f64)(s32)mem_s8(w->attrs + 26) / 10.0));
    if (reach <= aim.distance) {
        aim.distance = reach;
        w->flags_ea |= flags_ea::ReachCut;  // cut short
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
        if (!(d->state_flags & 0x02))  // ?
            return 0;
        if (!chance_roll(d, nullptr, 15))
            return 0;
    }
    // s16 per header byte 24 at 0x800E7950: the block's counter window (frames)
    if (mem_s16(A_COUNTER_WINDOWS + 2u * (u32)(s32)mem_s8(d->attrs + 24)) < d->count_timer)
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
// - The weapon is dropped with weapon_drop and w's move ended with move_use_count.
// - Down is flags_lo 0x10000 (to 0x50).
// - The hit flags are 0x400 (0x800 from behind), with the side taken by hit_side_check(d, w).
// - Apron is flags_lo 0x08 (to 0x56).
// - Carrying is 0x66 / 0x67, and for the carried one the from-behind bit (0x800000) is set on carrier and
//   d from relative_facing(d, w) bit 2, not copied from d.
// - The knockdown is 0x24.
// What it does:
// - On a pin or hold (0x31 / 0x35 / 0x37 the attacker, 0x32 / 0x36 / 0x38 the defender's attacker)
//   state_flags 0x10 breaks it up.
// - Otherwise d is paired with w (and targets w unless team partners); d drops its weapon, w's move ends.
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
            d->slot_d = w->slot;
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
// - Step 3's end: no flags_ea 0x02 -> anim_end_apply, then 0x27 when landed else dive_crash (the
//   miss Revenge writes out inline). A kept-down target goes to 0x28 step 5 (Revenge step 7); the dive's
//   second animation is chosen by move flag 0x20 (Revenge 0x10). A standing hit / other hits call
//   move_use_count (Revenge move_use_count).
// - States other than 0x5F: the target's opponent is set unless it is a two-team match (match type 0x200) and
//   the target is the diver's partner (Revenge: only the partner test).
// - State 0x5F: no side-angle or face-down test and no move_link_param; the pin pair is taken whenever the reach
//   was not cut and the dive hit the current opponent. When the pair was broken up (flags_ea 0x20) it goes
//   straight to the move's animation 4, step 4, without touching the target.
// - Step 6: wrestler_set_generic_move 36, apply_damage(w, o, w), spirit, then anim_end_apply and
//   wrestler_settle_pose (same order as Revenge).
// flags_hi 0x10 throughout. The dive's facing is a per-slot s32 at 0x800F19E0, the slot it hit a per-slot
// s8 at 0x800F19D8.
// - Step 0 aims: the move's animation 0, the aim (turned about by move flag 0x10 in 0x5D-0x61), 3019.
// - Step 1 turns to the aim (136 a frame), then the move's animation 0 in mode 3, the move statistics.
// - Step 2 tests for the landing: into dive_land_hit or the pin / hold break-up.
// - Step 3 flies and resolves the dive at the end of the animation, by flags_ea: 0x08 landed, 0x04 hit
//   standing, 0x10 kept down, 0x20 broke up a pair, 0x01 reach cut.
// - Steps 4-6 play out the landing.
void state_5D_turnbuckle_dive_moves256_and257_body() {
    Wrestler *w = g_cur_wrestler;
    // The original ORs the 64-bit flags pair with 0x10'00000000 (flags_lo is stored back unchanged).
    w->flags_hi |= flags_hi::Aerial;  // diving
    u32 facing_at = 0x800F19E0u + 4u * (u32)(s32)g_cur_slot;  // s32 per slot: the dive's facing
    u32 hit_at = 0x800F19D8u + (u32)(s32)g_cur_slot;          // s8 per slot: the slot the dive hit, or -1
    switch ((u16)w->state_step) {  // lhu: read unsigned; jump table 0x800E888C
    case 0: {
        wrestler_set_anim(w, anim_style(w, 0), 1);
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
            wrestler_set_anim(w, anim_style(w, 0), 3);
            move_stat_count(w, nullptr, 0);
            w->state_step++;
        }
        return;
    case 2:
        if (w->flags_ea & flags_ea::DownedTargetDive) {  // a dive onto a lying target
            mem_w8(hit_at, (u8)(s8)strike_hit_test(w, 12));
            if (mem_s8(hit_at) != -1) {
                w->flags_ea |= flags_ea::Landed;  // landed
                s8 hit_slot = mem_s8(hit_at);
                // the original does not check the slot
                if ((u32)(s32)hit_slot >= 4) WT_UNDECOMPILED("state_5D_turnbuckle_dive_moves256_and257_body: hit slot out of range");
                Wrestler *d = &g_wrestlers[hit_slot];
                // The original tests the 64-bit flags pair against 0x10000 (flags_hi mask 0).
                if (d->flags_lo & flags_lo::Down) {  // down / in a pin or hold
                    switch ((u32)(s32)(d->state - state::PinAttacker)) {  // jump table 0x800E88BC
                    case 0: case 4: case 6:  // 0x31 / 0x35 / 0x37: the attacker of a pin or hold
                        d->state_flags |= state_flags::BrokenUp;  // broken up
                        w->flags_ea |= flags_ea::BrokeUpPair;     // broke up a pair
                        break;
                    case 1: case 5: case 7: {  // 0x32 / 0x36 / 0x38: the defender
                        s8 holder = d->opponent;
                        // the original does not check the slot
                        if ((u32)(s32)holder >= 4) WT_UNDECOMPILED("state_5D_turnbuckle_dive_moves256_and257_body: opponent slot out of range");
                        g_wrestlers[holder].state_flags |= state_flags::BrokenUp;  // broken up
                        w->flags_ea |= flags_ea::BrokeUpPair;                      // broke up a pair
                        break;
                    }
                    default:  // 0x33 / 0x34 and others
                        d->count_timer = (s16)(d->count_timer + 30);
                        break;
                    }
                } else {
                    w->flags_ea |= flags_ea::HitStanding;  // hit standing
                    dive_land_hit(w, d);
                }
                w->state_step++;
            }
        } else if (w->state == state::TurnbuckleDiveMove279 || w->state == state::TurnbuckleDiveMove280) {  // 0x60 / 0x61
            mem_w8(hit_at, (u8)(s8)strike_hit_test(w, 13));
            if (mem_s8(hit_at) != -1) {
                w->flags_ea |= flags_ea::Landed;  // landed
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
                    w->flags_ea |= flags_ea::Landed;  // landed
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
        if (state_now == state::TurnbuckleDiveMoves263And264 || state_now == state::TurnbuckleDiveMove280) {  // 0x5E / 0x61
            // The original tests the 64-bit flags pair against 0xC (flags_hi mask 0).
            if (w->flags_lo & (flags_lo::InRing | flags_lo::OnApron))  // in the ring or on the apron
                w->pos.y = 90.0f;
            else
                w->pos.y = 0.0f;
        }
        if (!(w->flags_ea & flags_ea::DownedTargetDive)) {
            anim_end_apply(w);
            if (w->flags_ea & flags_ea::Landed)
                wrestler_set_state_now(w, state::SettleAfterAnimation);
            else
                dive_crash(w);
            return;
        }
        if (!(w->flags_ea & flags_ea::Landed)) {  // missed
            wrestler_set_anim(w, anim_style(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (w->flags_ea & flags_ea::HitStanding) {  // hit a standing wrestler
            wrestler_set_anim(w, anim_style(w, 1), 1);
            move_use_count(w);
            w->state_step = 4;
            return;
        }
        s8 hit_slot = mem_s8(hit_at);
        // the original does not check the slot
        if ((u32)(s32)hit_slot >= 4) WT_UNDECOMPILED("state_5D_turnbuckle_dive_moves256_and257_body: hit slot out of range");
        Wrestler *d = &g_wrestlers[hit_slot];
        if (w->flags_ea & flags_ea::TargetKeptDown) {  // the target kept down
            wrestler_set_state_now(d, state::LyingDown);
            d->state_step = 5;
            d->opponent = g_cur_slot;
            if (w->move & move_flags::DiveSelfDamage) {
                wrestler_set_anim(w, anim_style(w, 2), 1);
                w->state_step = 6;
            } else {
                wrestler_set_anim(w, anim_style(w, 3), 1);
                w->state_step = 5;
            }
            return;
        }
        if (w->state == state::TurnbuckleDiveMoves261And262) {  // 0x5F
            move_use_count(w);
            if (w->flags_ea & flags_ea::BrokeUpPair) {  // broke up a pair
                wrestler_set_anim(w, anim_style(w, 4), 1);
                w->state_step = 4;
                return;
            }
            // In a two-team match a partner keeps its opponent.
            if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag) || d->partner != g_cur_slot)
                d->opponent = g_cur_slot;
            d->pair_other = g_cur_slot;
            if ((w->flags_ea & flags_ea::ReachCut) || mem_s8(hit_at) != g_cur_opp_slot) {  // reach cut, or not the opponent
                wrestler_set_state_now(d, state::HitWhileDown);
                wrestler_set_anim(w, anim_style(w, 4), 1);
                w->state_step = 4;
                return;
            }
            // Into the pin pair. The original ORs the 64-bit flags pairs (0x4'06000000 and 0x4'02000000).
            wrestler_set_anim(w, anim_style(w, 1), 1);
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
        wrestler_set_anim(w, anim_style(w, 1), 1);
        move_use_count(w);
        if (!(w->flags_ea & flags_ea::BrokeUpPair)) {  // not a broken-up pair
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

}  // namespace wt
