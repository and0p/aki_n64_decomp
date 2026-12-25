// rv_aerial.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_aerial.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800DACE4: aims a dive at `o` and returns the aim angle.
// No Mercy: dive_aim (0x80138F54). The flight timer and the target are per-slot globals (s16 at
// 0x800F9888, f32 x / z at 0x800F9890 / 0x800F9898, 16 bytes a slot), not record fields; dive_flags is
// cleared, not kept; no ladders, no lockup_facing; the aim byte and reach byte come from the record's
// copied move parameters; the move cases mostly replace the reach and the angle instead of clamping.
// - The flight lasts from anim_player +0x12 to +0x13 (at least 1 frame).
// - By state (0x65-0x6F) the minimum reach and where the dive ends (flags_lo 0x40 ring / 0x80 apron /
//   0x100 floor): 0x65 / 0x66 / 0x6A 50; 0x67 50 and 0x68 90 to the floor; 0x69 100 and 0x6B / 0x6D /
//   0x6E 0 into the ring; 0x6C / 0x6F apron and floor, falling 90 over the flight.
// - The aim is the line from point_120 to the opponent's joint by move_params +0x0E (xz only); by move:
//   - 209 / 210 / 232 (213-215 with dive_flags 0x02): within 455 of 0x800E3CC0 by dir; 216 / 233 (217
//     with 0x02): within 1479 of 0x800E3CB0 by dir.
//   - 222 / 231: the side's inward angle (0x800E3CA0 by dir), reach 50 when the aim is within 1024 of the
//     side's angle (0x800E3C90), else the distance across the side's axis.
//   - 223: 0x800E3CC0 by dir. 224: the facing turned about, reach 50 off the side line (ring_zone), else
//     across it. 226-228 / 234: the facing, reach 100 off the inward line, else across it.
//   - 225: kept within 512 of the line to a corner point (by ring_zone; which table by flags_hi 0x80).
// - The reach is at most twice move_params +0x1A x 0.1 x the build byte (attrs +27; dive_flags 0x01 when
//   cut short) and at least the minimum; the target is point_120 plus the reach along the aim.
s32 dive_aim(Wrestler *w, Wrestler *o) {
    s8 slot = (s8)w->slot;
    // s16 per slot at 0x800F9888: the dive's flight frames (No Mercy's aux_timer)
    u32 timer_at = A_DIVE_TIMER + (u32)((s32)slot * 2);
    w->dive_flags = 0;
    s32 frames = (s32)w->anim_player[0x13] - (s32)w->anim_player[0x12] + 1;
    mem_w16(timer_at, (u16)frames);
    if (frames <= 0)
        mem_w16(timer_at, 1);
    // The default case would leave f20 (the minimum reach) as the caller left it; the decomp uses 0. It is
    // not reached: the only callers are the bodies of the 0x65/0x66, 0x68, 0x69, 0x6A and 0x6B-0x6F
    // handlers (state_6B_turnbuckle_dive_moves256_and257_body is called only from
    // state_6B_turnbuckle_dive_moves256_and257), each at its step 0 without a state change.
    f32 min_reach = 0.0f;
    switch (w->state) {
    case state::RopesAerial: case state::AerialAttackAtDownedOpponent: case state::RunningFlyingMove:
        min_reach = 50.0f;
        break;
    case state::ApronDiveMove271:
        min_reach = 50.0f;
        w->flags_lo = (w->flags_lo & ~flags_lo::OnApron) | flags_lo::OnFloor;  // off the apron to the floor
        break;
    case state::ApronDiveMove272:  // apron_run_attack
        min_reach = 90.0f;
        w->flags_lo = (w->flags_lo & ~flags_lo::OnApron) | flags_lo::OnFloor;  // off the apron to the floor
        break;
    case state::ApronToRingMove:
        min_reach = 100.0f;
        w->flags_lo = (w->flags_lo & ~flags_lo::OnApron) | flags_lo::InRing;  // off the apron into the ring
        break;
    case state::TurnbuckleDiveMoves256And257: case state::TurnbuckleDiveMoves261And262:
    case state::TurnbuckleDiveMove279:  // 0x6B / 0x6D / 0x6E: dives into the ring
        min_reach = 0.0f;
        w->flags_lo = (w->flags_lo & ~flags_lo::OnApron) | flags_lo::InRing;  // into the ring
        break;
    case state::TurnbuckleDiveMoves263And264: case state::TurnbuckleDiveMove280:
        // out of the ring: apron and floor
        w->flags_lo = (w->flags_lo & ~flags_lo::InRing) | (flags_lo::OnApron | flags_lo::OnFloor);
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
    } aim;  // sp+16: vec_xz_dist_angle's out record
    s32 joint = (s32)(s8)w->move_params[0x0E];
    // The opponent's points from +0x4C, 16 bytes apart (byte 0 is +0x5C, -1 the position)
    vec_xz_dist_angle(&w->point_120, &wf<Vec3>(o, (u32)(0x5C + 16 * joint)), &aim);
    s32 dir = w->dir;
    s32 zone = w->ring_zone;
    switch (w->move_num) {
    case 213: case 214: case 215:
        w->dive_flags |= dive_flags::DownedTargetDive;
        [[fallthrough]];
    case 209: case 210: case 232: {
        // s32 per corner (No Mercy's A_CORNER_IN_ANGLES)
        s32 center_angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)dir);
        s32 diff = angle_diff(center_angle, aim.angle);
        if (abs_i(diff) >= 456)
            aim.angle = angle_add(center_angle, diff >= 0 ? -455 : 455);
        break;
    }
    case 217:
        w->dive_flags |= dive_flags::DownedTargetDive;
        [[fallthrough]];
    case 216: case 233: {
        // s32 per corner (No Mercy's A_CORNER_OUT_ANGLES)
        s32 center_angle = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)dir);
        s32 diff = angle_diff(center_angle, aim.angle);
        if (abs_i(diff) >= 1480)
            aim.angle = angle_add(center_angle, diff >= 0 ? -1479 : 1479);
        break;
    }
    case 222: case 231:
        // the side's angle (0x800E3C90 by dir)
        if (abs_i(angle_diff(aim.angle, mem_s32(A_SIDE_ANGLES + 4u * (u32)dir))) < 1025)
            aim.distance = 50.0f;
        else
            aim.distance = absf(((u16)w->dir & 1) ? aim.dx : aim.dz);
        aim.angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)dir);  // the side's inward angle
        break;
    case 223:
        aim.angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)dir);
        break;
    case 224:
        if (abs_i(angle_diff(aim.angle, mem_s32(A_SIDE_ANGLES + 4u * (u32)zone))) >= 1024)
            aim.distance = 50.0f;
        else
            aim.distance = absf(((u16)w->ring_zone & 1) ? aim.dx : aim.dz);
        aim.angle = angle_add(w->facing, 2048);
        break;
    case 225: {
        Vec3 corner;  // sp+32; y is not set (vec_xz_dist_angle reads x and z only)
        corner.y = 0.0f;
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+48
        if (w->flags_hi & flags_hi::CounterClockwise) {
            // f32 x / z pairs by ring_zone at 0x800E3FC0
            corner.x = mem_f32(0x800E3FC0u + 8u * (u32)(s32)w->ring_zone);
            corner.z = mem_f32(0x800E3FC4u + 8u * (u32)(s32)w->ring_zone);
            vec_xz_dist_angle(&w->point_120, &corner, &toward);
            s32 diff = angle_diff(toward.angle, aim.angle);
            if ((u32)(diff + 512) >= 513) {  // outside -512..0
                if (diff > 0)
                    aim.angle = toward.angle;
                else
                    aim.angle = angle_add(toward.angle, 512);
            }
        } else {
            // f32 x / z pairs by ring_zone at 0x800E3FE0
            corner.x = mem_f32(0x800E3FE0u + 8u * (u32)(s32)w->ring_zone);
            corner.z = mem_f32(0x800E3FE4u + 8u * (u32)(s32)w->ring_zone);
            vec_xz_dist_angle(&w->point_120, &corner, &toward);
            s32 diff = angle_diff(toward.angle, aim.angle);
            if ((u32)diff >= 513) {  // outside 0..512
                if (diff < 0)
                    aim.angle = toward.angle;
                else
                    aim.angle = angle_add(toward.angle, -512);
            }
        }
        break;
    }
    case 226: case 227: case 228: case 234:
        // the side's inward angle (0x800E3CA0 by ring_zone)
        if (abs_i(angle_diff(aim.angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)zone))) >= 1024)
            aim.distance = 100.0f;
        else
            aim.distance = absf(((u16)w->ring_zone & 1) ? aim.dx : aim.dz);
        aim.angle = w->facing;
        break;
    default:
        break;
    }
    // The reach: twice the move's reach byte, x 0.1, x the build byte of the wrestler's header.
    f64 reach_byte = (f64)(s32)w->move_params[0x1A];
    f32 reach = (f32)((reach_byte + reach_byte) * 0.1 * (f64)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach)));
    if (reach <= aim.distance) {
        aim.distance = reach;
        w->dive_flags |= dive_flags::ReachCut;  // cut short
    }
    if (aim.distance <= min_reach)
        aim.distance = min_reach;
    Vec3 along;  // sp+16 (over aim's first words); vec_from_angle sets x and z
    along.y = 0.0f;
    vec_from_angle(aim.angle, aim.distance, &along);
    // f32 x / z per slot at 0x800F9890 / 0x800F9898, 16 bytes a slot: the dive target (No Mercy's dive_target)
    mem_wf32(A_DIVE_TARGET + (u32)((s32)slot * 16), w->point_120.x + along.x);
    mem_wf32(0x800F9898u + (u32)((s32)slot * 16), w->point_120.z + along.z);
    return aim.angle;
}

// N64 0x800DB72C: whether `d` counters w's dive: 1 when it dodges (0x5C) or catches it (0x40 step 3).
// No Mercy: dive_counter (0x8013A1A4). No mid-carry check on the dodge and no statistics; the counter
// sound is 300; the catch is refused on flags_lo 0x01 / 0x08 (No Mercy's role_flags RingsideAlly).
// - Not w's partner.
// - With w behind it (flags_lo 0x08000000, set by relative_facing) a timed press dodges (0x5C).
// - Blocking (0x40, count_timer under 3) or a timed press catches it: the two paired, d to 0x40 step 3.
s32 dive_counter(Wrestler *d, Wrestler *w) {
    relative_facing(w, d);
    if (w->partner == (s8)d->slot)
        return 0;
    if (d->flags_lo & flags_lo::FromBehind) {  // from behind
        if (!timed_press_check(d, 0, 0, 2))
            return 0;
        host_sfx_slot((s8)d->slot, 300);  // the counter sound
        wrestler_set_state_now(d, state::DiveDodge);
        return 1;
    }
    if (!(d->state == state::Blocking &&(s16)d->count_timer < 3) && !timed_press_check(d, 0, 0, 2))
        return 0;
    if (d->flags_lo & flags_lo::Noncombatant)
        return 0;
    host_sfx_slot((s8)d->slot, 300);  // the counter sound
    d->opponent = (s8)w->slot;
    w->pair_other = (s8)d->slot;
    w->opponent = (s8)d->slot;
    wrestler_set_state_now(d, state::Blocking);
    d->state_step = 3;
    return 1;
}

// N64 0x800DB874: w's dive lands on d.
// No Mercy: dive_land_hit (0x8013A2F0). The pin / hold pairs are states 0x38-0x3F; the weapon is cleared
// with weapon_release and the move counted with move_use_count(w) (no hit_move_copy, no ladder
// damage or ladder fall); a lying d goes to 0x57; the strike flags word is hit_flags (0x800, from behind
// 0x1000); no corner-slump / upside-down / draped-on-ropes frame flags; the carried one's carrier gets
// state_flags 0x10 and d's third_slot (not pair_other) takes w's slot.
// - On a pin or hold (0x38 / 0x3C / 0x3E the attacker, 0x39 / 0x3D / 0x3F the defender's attacker)
//   state_flags 0x10 breaks it up.
// - Otherwise d is paired with w (and targets w unless partners).
// - Down (flags_lo 0x400000): 0x57. Else hit_flags 0x800 (0x1000 from behind), 10 spirit off in a taunt
//   (0x17); on the apron (flags_lo 0x80) over the ropes (0x62); carrying (0x74) state_flags 0x04;
//   carried (0x75) passes it to the carrier; else the aftermath, or knocked down (0x28).
void dive_land_hit(Wrestler *w, Wrestler *d) {
    w->hits_taken = 0;
    switch (d->state) {
    case state::PinAttacker: case state::GroundHoldAttacker: case state::PinFromMoveAttacker:
        d->state_flags |= state_flags::BrokenUp;
        return;
    case state::PinDefender: case state::GroundHoldDefender: case state::PinFromMoveDefender: {
        s32 holder = d->opponent;
        // the original does not check the slot
        if ((u32)holder >= 4) RV_UNDECOMPILED("dive_land_hit: opponent slot out of range");
        g_wrestlers[holder].state_flags |= state_flags::BrokenUp;
        return;
    }
    default:
        break;
    }
    d->pair_other = (s8)w->slot;
    if (w->partner != (s8)d->slot)
        d->opponent = (s8)w->slot;
    weapon_release(d);
    move_use_count(w);
    if (d->flags_lo & flags_lo::Down) {  // down
        wrestler_set_state_now(d, state::HitWhileDown);  // 0x57
        return;
    }
    d->hit_flags = hit_flags::Dive;
    relative_facing(w, d);
    if (d->flags_lo & flags_lo::FromBehind)  // from behind
        d->hit_flags |= hit_flags::FromBehind;
    if (d->state == state::Taunt)
        wrestler_add_spirit(d, -10);
    if (d->flags_lo & flags_lo::OnApron) {  // on the apron
        wrestler_set_state_free_now(d, state::KnockedOverTopRope);
        return;
    }
    if (d->state == state::CarryAttacker) {
        d->state_flags |= 0x04;
        return;
    }
    if (d->state == state::CarryDefender) {
        for (s16 i = 0; i < 4; i++) {
            Wrestler *carrier = &g_wrestlers[i];
            if (carrier->state != state::CarryAttacker)
                continue;
            if (d->flags_lo & flags_lo::FromBehind)
                carrier->flags_lo |= flags_lo::FromBehind;
            else
                carrier->flags_lo &= ~flags_lo::FromBehind;
            carrier->state_flags |= 0x10;
            d->opponent = (s8)i;
            d->third_slot = (s8)w->slot;
            return;
        }
        return;
    }
    if (move_aftermath_check(w, d, 0))
        return;
    wrestler_set_state_free_now(d, state::KnockedDown);
}

// N64 0x800A4F80: handler of states 0x6B..0x6F (turnbuckle dives): calls their body.
// No Mercy: state_79_dive (0x8013C164). Revenge's handler is only a call to
// state_6B_turnbuckle_dive_moves256_and257_body (0x800DDAC8), which holds the code No Mercy's handler pairs with.
void state_6B_turnbuckle_dive_moves256_and257() {
    state_6B_turnbuckle_dive_moves256_and257_body();
}

// N64 0x800DDAC8: states 0x6B-0x6F, the dive off the turnbuckle; flags_hi 0x40 throughout.
// No Mercy: state_79_dive (0x8013C164). What differs:
// - Step 0 sets the move's animation (mode 1), dive_aim, turns the aim about for moves with record flag
//   0x08, then 3858; step 1 the move's animation mode 3 and move_stat_count(w, 0) (No Mercy: no call).
// - No ladders, objects or statistics; the slot bit is cleared on every frame of step 2, that of the
//   hit too (No Mercy while not landed); the flight is aerial_step (No Mercy aerial_push_apart / aerial_step).
// - At the end of the flight pos.y is set only in 0x6C / 0x6F (90 in the ring or on the apron
//   flags_lo 0xC0, else 0).
// - dive_flags 0x02 dives: a lying target's pin or hold pair (states 0x38-0x3F) is broken up, else 30
//   added to its count_timer; with 0x10 the target rolls clear (0x2C step 7) and the dive
//   misses, step 6 by record flag 0x10 alone (no face-down test), else 5;
//   only state 0x6D tries the pin pair (797-1251 off the corner's inward angle 0x800E3CC0, not the target's
//   facing difference from lockup_facing), with o +0x46 = move_params +0x18; others hit the target
//   with 0x57 (dive_knockdown) with no hit_move copy.
// - Others: landed goes to 0x2B (settle); a miss to the move hit on itself (35) and wrestler_settle_pose.
// - Steps 4-6: keep_in_bounds_self only (no height / table break / events); 4 ends in 0x2B, 5 the
//   miss's self hit, 6 the move hit 36 from the opponent; spirit move_params +0x16 when lying.
// The dive's facing is a per-slot s32 at 0x800F9878, the slot it hit a per-slot s8 at 0x800F9870.
// - Step 0: the move's animation, the aim (turned about by record flag 0x08 in 0x6B-0x6F), 3858.
// - Step 1: the turn to the aim (136 a frame), the move's animation.
// - Step 2: the landing test (strike_hit_test 14 / 15 / 13) into dive_land_hit or the pair checks.
// - Steps 2-3: the flight; at its end by dive_flags: 0x08 landed, 0x04 hit standing, 0x10 rolls clear, 0x20
//   broke up a pair, 0x01 reach cut.
void state_6B_turnbuckle_dive_moves256_and257_body() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Aerial;  // diving
    s8 slot = (s8)g_cur_slot;
    u32 facing_at = 0x800F9878u + 4u * (u32)(s32)slot;  // s32 per slot: the dive's facing
    u32 hit_at = 0x800F9870u + (u32)(s32)slot;          // s8 per slot: the slot the dive hit, or -1
    switch ((u32)(s32)w->state_step) {  // jump table 0x800E7648
    case 0: {
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        mem_w32(facing_at, (u32)dive_aim(w, g_cur_opponent));
        // jump table 0x800E7668: 0x6B-0x6F all take the same test (two identical copies of the code).
        if ((u32)(s32)(s16)(w->state - state::TurnbuckleDiveMoves256And257) < 5) {
            if (w->move & 0x8)
                mem_w32(facing_at, (u32)angle_add(mem_s32(facing_at), 2048));  // turned about
        }
        wrestler_set_anim(w, 3858, 1);
        w->state_step++;
    }
        [[fallthrough]];
    case 1:
        if (!wrestler_turn_toward(w, mem_s32(facing_at), 136, 0))
            return;
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
        return;
    case 2: {
        // frame bits &= ~slot bit
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)(s32)slot));
        if (w->dive_flags & dive_flags::DownedTargetDive) {  // a dive onto a lying target
            Wrestler *o = g_cur_opponent;
            if (o->flags_hi & flags_hi::InHold) {  // in a hold pair: the pair marked down for the test
                s8 mate_slot = o->opponent;
                o->flags_lo |= flags_lo::Down;
                // the original does not check the slot
                if ((u32)(s32)mate_slot >= 4) RV_UNDECOMPILED("state_6B_turnbuckle_dive_moves256_and257_body: opponent slot out of range");
                g_wrestlers[mate_slot].flags_lo |= flags_lo::Down;
                mem_w8(hit_at, (u8)strike_hit_test(w, 14));
                o = g_cur_opponent;
                s8 mate_slot_again = o->opponent;
                o->flags_lo &= ~flags_lo::Down;
                // the original does not check the slot
                if ((u32)(s32)mate_slot_again >= 4)
                    RV_UNDECOMPILED("state_6B_turnbuckle_dive_moves256_and257_body: opponent slot out of range");
                g_wrestlers[mate_slot_again].flags_lo &= ~flags_lo::Down;
            } else {
                mem_w8(hit_at, (u8)strike_hit_test(w, 14));
            }
            if (mem_s8(hit_at) != -1) {
                w->dive_flags |= dive_flags::Landed;  // landed
                s8 hit_slot = mem_s8(hit_at);
                // the original does not check the slot
                if ((u32)(s32)hit_slot >= 4) RV_UNDECOMPILED("state_6B_turnbuckle_dive_moves256_and257_body: hit slot out of range");
                Wrestler *d = &g_wrestlers[hit_slot];
                if ((d->flags_lo & flags_lo::Down) || (d->flags_hi & flags_hi::InHold)) {  // down, or in a hold pair
                    switch ((u32)(s32)(s16)(d->state - state::PinAttacker)) {  // jump table 0x800E7680
                    case 0: case 4: case 6:  // 0x38 / 0x3C / 0x3E: the attacker of a pin or hold
                        d->state_flags |= state_flags::BrokenUp;  // broken up
                        w->dive_flags |= dive_flags::BrokeUpPair;
                        break;
                    case 1: case 5: case 7: {  // 0x39 / 0x3D / 0x3F: the defender
                        s8 holder = d->opponent;
                        // the original does not check the slot
                        if ((u32)(s32)holder >= 4) RV_UNDECOMPILED("state_6B_turnbuckle_dive_moves256_and257_body: opponent slot out of range");
                        g_wrestlers[holder].state_flags |= state_flags::BrokenUp;
                        w->dive_flags |= dive_flags::BrokeUpPair;
                        break;
                    }
                    default:  // 0x3A / 0x3B and others
                        d->count_timer = (u16)(d->count_timer + 30);
                        break;
                    }
                } else {
                    w->dive_flags |= dive_flags::HitStanding;  // hit standing
                    dive_land_hit(w, d);
                }
                w->state_step++;
            }
        } else if ((u32)((s32)(u16)w->state - state::TurnbuckleDiveMove279) < 2) {  // 0x6E / 0x6F
            mem_w8(hit_at, (u8)strike_hit_test(w, 15));
            if (mem_s8(hit_at) != -1) {
                w->dive_flags |= dive_flags::Landed;
                s8 hit_slot = mem_s8(hit_at);
                dive_land_hit(w, &g_wrestlers[hit_slot]);  // a slot from strike_hit_test, not -1
                w->state_step++;
            }
        } else {
            mem_w8(hit_at, (u8)strike_hit_test(w, 13));
            if (mem_s8(hit_at) != -1) {
                s8 hit_slot = mem_s8(hit_at);
                if (!(u8)dive_counter(&g_wrestlers[hit_slot], w)) {
                    w->dive_flags |= dive_flags::Landed;
                    hit_slot = mem_s8(hit_at);
                    dive_land_hit(w, &g_wrestlers[hit_slot]);
                    w->state_step++;
                }
            }
        }
    }
        [[fallthrough]];
    case 3: {
        aerial_step(w, g_cur_opponent);
        if (w->anim_frames_left > 0)
            return;
        if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280) {
            if (w->flags_lo & (flags_lo::InRing | flags_lo::OnApron))  // ring or apron
                w->pos.y = 90.0f;
            else
                w->pos.y = 0.0f;
        }
        u8 dive_flags = w->dive_flags;
        if (!(dive_flags & dive_flags::DownedTargetDive)) {
            anim_end_apply(w);
            if (w->dive_flags & dive_flags::Landed) {
                wrestler_set_state_now(w, state::SettleAfterAnimation);
                return;
            }
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);
            wrestler_settle_pose(w);
            return;
        }
        if (!(dive_flags & dive_flags::Landed)) {  // missed
            wrestler_set_anim(w, move_anim_id(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (dive_flags & dive_flags::HitStanding) {  // hit a standing wrestler
            wrestler_set_anim(w, move_anim_id(w, 1), 1);
            move_use_count(w);
            w->state_step = 4;
            return;
        }
        s8 hit_slot = mem_s8(hit_at);
        // the original does not check the slot
        if ((u32)(s32)hit_slot >= 4) RV_UNDECOMPILED("state_6B_turnbuckle_dive_moves256_and257_body: hit slot out of range");
        Wrestler *d = &g_wrestlers[hit_slot];
        if (dive_flags & dive_flags::TargetKeptDown) {  // the target waited and rolls clear: the dive misses
            wrestler_set_state_now(d, state::LyingDown);
            d->state_step = 7;
            d->opponent = slot;
            if (!(w->move & 0x10)) {
                wrestler_set_anim(w, move_anim_id(w, 3), 1);
                w->state_step = 5;
                return;
            }
            wrestler_set_anim(w, move_anim_id(w, 2), 1);
            w->state_step = 6;
            return;
        }
        if (w->state != state::TurnbuckleDiveMoves261And262) {  // not 0x6D
            wrestler_set_anim(w, move_anim_id(w, 1), 1);
            move_use_count(w);
            if (!(w->dive_flags & dive_flags::BrokeUpPair)) {
                wrestler_set_state_now(d, state::HitWhileDown);  // 0x57
                if (slot != d->partner)
                    d->opponent = slot;
                d->pair_other = slot;
            }
            w->state_step = 4;
            return;
        }
        move_use_count(w);
        if (!(w->dive_flags & dive_flags::BrokeUpPair)) {
            if (slot != d->partner)
                d->opponent = slot;
            d->pair_other = slot;
            Wrestler *o = g_cur_opponent;
            // s32 by dir at 0x800E3CC0: the corner's inward angle
            u32 side_off = (u32)abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir), o->facing));
            if (!(w->dive_flags & dive_flags::ReachCut) && mem_s8(hit_at) == (s8)g_cur_opp_slot
                && !(d->flags_lo & flags_lo::FaceDown) && side_off - 797 < 455) {
                // Into the pin pair.
                wrestler_set_anim(w, move_anim_id(w, 1), 1);
                o->fall_move_param = (s16)(s8)w->move_params[0x18];
                w->flags_hi |= flags_hi::Busy;
                w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
                o->flags_hi |= flags_hi::Busy;
                o->flags_lo |= flags_lo::Updated;
                w->pair_slot = (s8)g_cur_opp_slot;
                wrestler_set_state(w, state::PinAttacker);
                wrestler_set_state(g_cur_opponent, state::PinDefender);
                w->state_step = 3;
                g_cur_opponent->state_step = 3;
                return;
            }
            wrestler_set_state_now(d, state::HitWhileDown);  // 0x57
        }
        wrestler_set_anim(w, move_anim_id(w, 4), 1);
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
        wrestler_set_generic_move(w, 35);
        apply_damage(w, w, w);
        if (pose_lying_set_flags(w))
            wrestler_add_spirit(w, (s8)w->move_params[0x16]);
        wrestler_settle_pose(w);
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

// N64 0x8009F80C: handler of state 0x0A (turnbuckle): calls its body (World Tour's state_09_turnbuckle_perch_body).
// No Mercy: state_0A_turnbuckle_perch (0x8013A9D4).
void state_0A_turnbuckle_perch() {
    state_0A_turnbuckle_perch_body();
}

// N64 0x800DACB4: the move number of a top-rope dive for turnbuckle_dive_move: 210 when move_allowed(w, 0, 210)
// is true, else 209.
s16 dive_move_standard(Wrestler *w) {
    if (move_allowed(w, nullptr, 210))  // tested as a byte
        return 210;
    return 209;
}

// N64 0x800DB348: one frame of a dive's flight: between anim_player +0x12 and +0x13 the wrestler moves
// toward the dive target over the frames left; a lying-target flag is dropped once the opponent is not
// 0x2C step 3; from anim_player +9 on it is kept in bounds.
// - flags_hi 0x800 set (in flight).
// - In the flight window: the xz line from w's point by move_params +0x0B (16 bytes a point from +0x5C)
//   to the slot's target (f32 x / z at 0x800F9890, 16 bytes a slot) is split over the frames left (s16
//   at 0x800F9888 per slot) into step_vec; w moves by it; in 0x6C / 0x6F also y by step_vec.y; the
//   frames left count down.
// - dive_flags 0x02 (onto a lying target): unless the opponent is in 0x2C at step 3, bit 0x10 is cleared.
// - From anim_player +9: flags_hi 0x800 and flags_lo 0x80 cleared, keep_in_bounds_self(4.0, 0, 0xFFFFE).
// No Mercy: aerial_step (0x801399B0).
void aerial_step(Wrestler *w, Wrestler *o) {
    u8 slot = w->slot;  // lbu
    w->flags_hi |= flags_hi::Airborne;
    w->flags_lo |= 0;
    s32 frame = w->anim_frame;
    if (!(frame < (s32)w->anim_player[0x12]) && !((s32)w->anim_player[0x13] < frame)) {
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+16: vec_xz_dist_angle's out record
        s32 point = (s32)(s8)w->move_params[0x0B];  // lb +0x397
        // The slot's dive target in RDRAM (No Mercy's dive_target): copied to a host Vec3 for the call.
        u32 target_at = A_DIVE_TARGET + (u32)((s32)(s8)slot * 16);
        Vec3 target;
        target.x = mem_f32(target_at + 0);
        target.y = mem_f32(target_at + 4);
        target.z = mem_f32(target_at + 8);
        vec_xz_dist_angle(&wf<Vec3>(w, (u32)(0x5C + 16 * point)), &target, &toward);
        // s16 per slot at 0x800F9888: the dive's flight frames left (No Mercy's aux_timer)
        u32 timer_at = A_DIVE_TIMER + (u32)((s32)(s8)slot * 2);
        f32 step = toward.distance / (f32)(s32)mem_s16(timer_at);
        vec_from_angle(toward.angle, step, &w->step_vec);
        wrestler_translate(w, &w->step_vec);
        // 0x6C / 0x6F: dropping out of the ring
        if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280)
            w->pos.y = w->pos.y + w->step_vec.y;
        mem_w16(timer_at, (u16)(mem_u16(timer_at) - 1));
    }
    u8 dive_flags = w->dive_flags;
    if (dive_flags & dive_flags::DownedTargetDive) {
        if (o->state != state::LyingDown || o->state_step != 3)  // not 0x2C down at step 3
            w->dive_flags = (u8)(dive_flags & (u8)~dive_flags::TargetKeptDown);
    }
    if (!(w->anim_frame < (s32)w->anim_player[9])) {
        w->flags_hi &= ~(u32)flags_hi::Airborne;
        w->flags_lo &= ~(u32)flags_lo::OnApron;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    }
}

// N64 0x800DB4FC: the hit test of an apron / dive move: by move number the strike kind; kind 11 against
// an opponent with flags_hi 0x6000 marks the opponent and the opponent's opponent (flags_lo 0x400000)
// for the test. A hit that `d` does not counter (dive_counter) lands (dive_land_hit) and returns 1.
// - Kind by move_num: 218 / 219 12; 221 5; 222 6; 223 7; 224 / 225 8; 226 / 228 10; 227 11; 231 9; 234 16.
// - Other moves leave the kind in the caller's v1: not decompiled.
// No Mercy: special_move_kind (0x80139F10).
u8 special_move_kind(Wrestler *w, Wrestler *o) {
    s16 kind;
    switch ((s16)((u16)w->move_num - 218)) {  // lhu, (s16)(move_num - 218), unsigned < 17
    case 0: case 1: kind = 12; break;    // 218, 219
    case 3: kind = 5; break;             // 221
    case 4: kind = 6; break;             // 222
    case 5: kind = 7; break;             // 223
    case 6: case 7: kind = 8; break;     // 224, 225
    case 8: case 10: kind = 10; break;   // 226, 228
    case 9: kind = 11; break;            // 227
    case 13: kind = 9; break;            // 231
    case 16: kind = 16; break;           // 234
    default:
        // ? the original leaves v1 as the caller had it (no case sets it): the kind is unknown.
        RV_UNDECOMPILED("strike kind from the caller's v1 (move_num not in the table)");
    }
    s32 hit;
    if (kind == 11 && ((o->flags_hi & flags_hi::InHold) || (o->flags_lo & 0))) {
        o->flags_hi |= 0;
        o->flags_lo |= flags_lo::Down;
        s8 their_opponent = o->opponent;  // lb +0x353
        if ((u32)their_opponent >= 4) RV_UNDECOMPILED("opponent slot out of range");  // the original does not check
        g_wrestlers[their_opponent].flags_hi |= 0;
        g_wrestlers[their_opponent].flags_lo |= flags_lo::Down;
        hit = strike_hit_test(w, 11);
        o->flags_hi &= 0xFFFFFFFFu;
        o->flags_lo &= (u32)~flags_lo::Down;
        their_opponent = o->opponent;  // read again
        if ((u32)their_opponent >= 4) RV_UNDECOMPILED("opponent slot out of range");  // the original does not check
        g_wrestlers[their_opponent].flags_hi &= 0xFFFFFFFFu;
        g_wrestlers[their_opponent].flags_lo &= (u32)~flags_lo::Down;
    } else {
        hit = strike_hit_test(w, kind);
    }
    s8 target = (s8)hit;
    if (target == -1)
        return 0;
    if ((u32)target >= 4) RV_UNDECOMPILED("hit slot out of range");  // the original does not check
    Wrestler *d = &g_wrestlers[target];
    if ((u8)dive_counter(d, w) != 0)
        return 0;
    dive_land_hit(w, d);
    return 1;
}

// N64 0x800DBB80: the body of the turnbuckle state (state_0A_turnbuckle_perch): climbing the corner, standing on
// it, and the dive or the climb down.
// - Every frame first: tag_reach_flags_update.
// - Step 0: on the apron (flags_lo 0x80) flags_lo 0x100000; else w is moved to 73.54 from its corner
//   (0x800E3C50 by dir) along the line from the corner. Then step 1.
// - Step 1: weapon flags cleared. On the apron: scratch_flags 0x01; the climb kind (s16 per slot at
//   0x800F9860) 4 (flags_hi 0x80) or 5, animation 4245 / 4247 or 4246 / 4248 (by flags_lo 0x100000), mode 3,
//   step 3. Else, when can_climb_turnbuckle: scratch_flags 0x01, the dive move (turnbuckle_dive_move, kept at
//   0x800F9868 per slot) gives the climb kind from the attribute record (+17..+23) or 2; animation
//   3851 + kind (mode 2); an opponent in 0x2C gains anim_player +4 of escape. Else animation 3855 (mode 2).
//   pair_scripted_place alone, step 2.
// - Step 2: R (0x10) pressed sets scratch_flags 0x02, the input byte (0x800FAF78) 0x04; at the end of the
//   slide step 3 (climbing) or 6.
// - Step 3: the same input bits; at the end of the animation the facing from the corner tables by kind,
//   animation 3859 (mode 1), count_timer 0, flags_hi 0x10, step 4.
// - Step 4 (on the top): flags_hi 0x401040; the match over / R / input byte set bits 0x02 / 0x04. With 0x04
//   inside 150 frames: move 193 with taunt_hold_opponent on flags_lo 0x40000, step 7. With 0x28
//   pressed when not legal (0x200 clear): tag_try_partner / apron_partner_start. Holding 0xC004 counts up to 150.
//   Then 0x02 when w may not act and the opponent has flags_lo 0x40, or under rules 0x404 with the
//   opponent off the ring (flags_lo 0x180) and w legal (flags_lo 0x200). With 0x02: the climb
//   down animation by kind (mode 1), step 5. Else the dive: turnbuckle_dive_move again (214 after 215 stays 215),
//   wrestler_start_move, and the dive state 0x6B-0x6F by move.
// - Step 5: flags_hi 0x40 before anim_player +0x0E; wrestler_to_recover.
// - Step 6: at the end of the animation wrestler_set_generic_move(38), self-hit, settle (0x2B).
// - Step 7 (the move from the top): count_timer up, flags_hi 0x400040, object_spawn_for_move(w, 0, 1), R sets
//   0x02; at the end of the animation the hit on the opponent, animation 3859, move_use_count, step 4.
// No Mercy: state_0A_turnbuckle_perch (0x8013A9D4).
void state_0A_turnbuckle_perch_body() {
    tag_reach_flags_update(g_cur_wrestler);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {
            w->flags_hi |= 0;
            w->flags_lo |= flags_lo::Running;
        } else {
            Vec3 corner;  // sp+16; the original leaves y (sp+20) unwritten, vec_xz_dist_angle reads x and z
            corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)w->dir);  // the corner's x / z by dir
            corner.y = 0.0f;
            corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)w->dir);
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } seg;  // sp+32: vec_xz_dist_angle's out record
            vec_xz_dist_angle(&corner, &w->point_120, &seg);
            f32 length = (f32)(73.53910526280188 - (f64)seg.distance);
            vec_from_angle(seg.angle, length, &g_cur_wrestler->step_vec);
            wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1: {
        weapon_release(g_cur_wrestler);
        w = g_cur_wrestler;
        s32 slot = (s32)(s8)g_cur_slot;
        // s16 per slot at 0x800F9860: the climb kind (picks the climb and climb-down animations)
        u32 kind_at = 0x800F9860u + (u32)(slot * 2);
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {  // from the apron
            w->scratch_flags |= 0x1;
            s32 anim;
            if ((w->flags_hi & flags_hi::CounterClockwise) || (w->flags_lo & 0)) {
                mem_w16(kind_at, 4);
                anim = ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Running)) ? 4247 : 4245;
            } else {
                mem_w16(kind_at, 5);
                anim = ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Running)) ? 4248 : 4246;
            }
            wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
            g_cur_wrestler->state_step = 3;
            return;
        }
        if (can_climb_turnbuckle(w, g_cur_opponent)) {
            w = g_cur_wrestler;
            w->scratch_flags |= 0x1;
            s16 move = turnbuckle_dive_move(w, g_cur_opponent);
            slot = (s32)(s8)g_cur_slot;
            // s16 per slot at 0x800F9868: the dive move chosen when the climb started
            mem_w16(0x800F9868u + (u32)(slot * 2), (u16)move);
            kind_at = 0x800F9860u + (u32)(slot * 2);
            u32 attrs = g_cur_wrestler->attrs;  // the attribute record (RDRAM)
            switch ((s16)(move - 209)) {  // unsigned < 25
            case 0: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + offsetof(WrestlerAttrs, climb_kind))); break;   // 209
            case 1: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + offsetof(WrestlerAttrs, climb_kind) + 6)); break;   // 210
            case 4: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + offsetof(WrestlerAttrs, climb_kind) + 1)); break;   // 213
            case 5: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + offsetof(WrestlerAttrs, climb_kind) + 2)); break;   // 214
            case 6: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + offsetof(WrestlerAttrs, climb_kind) + 3)); break;   // 215
            case 7: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + offsetof(WrestlerAttrs, climb_kind) + 4)); break;   // 216
            case 8: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + offsetof(WrestlerAttrs, climb_kind) + 5)); break;   // 217
            case 23: case 24: mem_w16(kind_at, 2); break;                    // 232, 233
            default: break;  // the kind stays as it was
            }
            slot = (s32)(s8)g_cur_slot;
            wrestler_set_anim(g_cur_wrestler, (s16)(mem_u16(0x800F9860u + (u32)(slot * 2)) + 3851), 2);
            Wrestler *o = g_cur_opponent;
            if (o->state == state::LyingDown)  // 0x2C down: the opponent gets the climb's escape bonus
                o->escape = (s16)((u16)o->escape + g_cur_wrestler->anim_player[4]);  // lhu +0x18 += lbu +0x36C
        } else {
            wrestler_set_anim(g_cur_wrestler, 3855, 2);
        }
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 2:
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->scratch_flags |= 0x2;
        if (mem_s8(A_CUR_STICK_PUSHED) != 0)  // 0x800FAF78: an s8 input byte (No Mercy's ctx->stick_pushed?)
            g_cur_wrestler->scratch_flags |= 0x4;
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        w = g_cur_wrestler;
        if (w->scratch_flags & 0x1)
            w->state_step = (s16)(w->state_step + 1);
        else
            w->state_step = 6;
        return;
    case 3: {
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->scratch_flags |= 0x2;
        if (mem_s8(A_CUR_STICK_PUSHED) != 0)
            g_cur_wrestler->scratch_flags |= 0x4;
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s16 kind = mem_s16(0x800F9860u + (u32)((s32)(s8)g_cur_slot * 2));
        if (kind >= 0) {
            if (kind < 2)
                w->facing = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);  // the corner's outward angle
            else if (kind < 6)
                w->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the corner's inward angle
        }
        wrestler_set_anim(g_cur_wrestler, 3859, 1);
        w = g_cur_wrestler;
        w->count_timer = 0;
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= 0;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 4: {
        w = g_cur_wrestler;
        w->flags_hi |= (flags_hi::AtCornerPost | flags_hi::HeadLook | flags_hi::Aerial);
        w->flags_lo |= 0;
        if (match_play_stopped())
            g_cur_wrestler->scratch_flags |= 0x2;
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->scratch_flags |= 0x2;
        if (mem_s8(A_CUR_STICK_PUSHED) != 0)
            g_cur_wrestler->scratch_flags |= 0x4;
        w = g_cur_wrestler;
        u16 latched_input = w->scratch_flags;
        if (!(latched_input & 0x2)) {
            if ((latched_input & 0x4) && (s16)w->count_timer < 150) {
                // The move from the top (193)
                w->scratch_flags = (u16)(latched_input & 0xFFFB);
                wrestler_start_move(w, (s8)g_cur_slot, 193);
                s16 anim = move_anim_id(g_cur_wrestler, 0);
                wrestler_set_anim(g_cur_wrestler, anim, 1);
                move_stat_count(g_cur_wrestler, 0);
                w = g_cur_wrestler;
                if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Special)) {
                    w->flags_hi = (w->flags_hi & 0xFFFFFFFFu) | 0;
                    w->flags_lo = (w->flags_lo & (u32)~flags_lo::Special) | flags_lo::FinisherMode;
                    taunt_hold_opponent(w, g_cur_opponent);
                }
                g_cur_wrestler->state_step = 7;
                return;
            }
            if (g_cur_pressed & (btn::L | btn::CUp)) {
                w = g_cur_wrestler;
                if (!((w->flags_hi & 0) || (w->flags_lo & flags_lo::Legal))) {
                    if (tag_try_partner(w, g_cur_buttons))
                        return;
                    if ((u8)apron_partner_start(g_cur_wrestler))
                        return;
                }
            }
            if (g_cur_buttons & (btn::A | btn::B | btn::CDown)) {
                w = g_cur_wrestler;
                w->count_timer = (u16)(w->count_timer + 1);
                if ((s16)w->count_timer < 150)
                    return;
            }
        }
        if (!wrestler_may_act(g_cur_wrestler)) {
            Wrestler *o = g_cur_opponent;
            if ((o->flags_hi & 0) || (o->flags_lo & flags_lo::InRing))
                g_cur_wrestler->scratch_flags |= 0x2;
        }
        // lhu of g_match_rules' top halfword (0x8007F0A0), bits 0x404.
        if ((u16)(g_match_rules >> 16) & (u16)((match_rules::InRingOnly | match_rules::OverTheTop) >> 16)) {
            Wrestler *o = g_cur_opponent;
            if ((o->flags_hi & 0) || (o->flags_lo & (flags_lo::OnApron | flags_lo::OnFloor))) {
                w = g_cur_wrestler;
                if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Legal))
                    w->scratch_flags |= 0x2;
            }
        }
        w = g_cur_wrestler;
        if (w->scratch_flags & 0x2) {
            // Climb down: the animation by the climb kind.
            s16 kind = mem_s16(0x800F9860u + (u32)((s32)(s8)g_cur_slot * 2));
            s32 anim;
            switch (kind) {  // unsigned < 6
            case 0: case 1: anim = 3857; break;
            case 2: case 3: anim = 3856; break;
            case 4: anim = 4250; break;
            case 5: anim = 4249; break;
            default:
                // ? any other kind passes s0 as the caller left it (s0 is set only in step 1).
                RV_UNDECOMPILED("climb-down animation from the caller's s0 (kind not 0-5)");
            }
            wrestler_set_anim(g_cur_wrestler, (s16)anim, 1);
            w = g_cur_wrestler;
            w->state_step = (s16)(w->state_step + 1);
            return;
        }
        // The dive: the move picked again; 214 picked after 215 at the climb stays 215.
        s16 climb_move = (s16)mem_u16(0x800F9868u + (u32)((s32)(s8)g_cur_slot * 2));
        s16 move = turnbuckle_dive_move(g_cur_wrestler, g_cur_opponent);
        if (move != climb_move && move == 0xD6 && climb_move == 0xD7)
            move = 215;
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, move);
        s32 dive_state;
        switch ((s16)(move - 209)) {  // unsigned < 25
        case 0: case 1: case 4: dive_state = state::TurnbuckleDiveMoves256And257; break;  // 209, 210, 213: 0x6B dive
        case 5: case 6: dive_state = state::TurnbuckleDiveMoves261And262; break;          // 214, 215: 0x6D
        case 7: case 8: dive_state = state::TurnbuckleDiveMoves263And264; break;          // 216, 217: 0x6C
        case 23: dive_state = state::TurnbuckleDiveMove279; break;                        // 232: 0x6E
        case 24: dive_state = state::TurnbuckleDiveMove280; break;                        // 233: 0x6F
        default:
            // ? any other move passes s2 as the caller left it (s2 is never set here).
            RV_UNDECOMPILED("dive state from the caller's s2 (move not in the table)");
        }
        wrestler_set_state_now(g_cur_wrestler, (s16)dive_state);
        return;
    }
    case 5:
        w = g_cur_wrestler;
        if (w->anim_frame < (s32)w->anim_player[0x0E]) {
            w->flags_hi |= flags_hi::Aerial;
            w->flags_lo |= 0;
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    case 6:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 38);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        return;
    case 7:
        w = g_cur_wrestler;
        w->flags_hi |= (flags_hi::AtCornerPost | flags_hi::Aerial);
        w->flags_lo |= 0;
        w->count_timer = (u16)(w->count_timer + 1);
        object_spawn_for_move(w, nullptr, 1);
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->scratch_flags |= 0x2;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        wrestler_set_anim(g_cur_wrestler, 3859, 1);
        move_use_count(g_cur_wrestler);
        g_cur_wrestler->state_step = 4;
        return;
    default:
        return;
    }
}

// N64 0x800DF924: whether the wrestler may climb the turnbuckle: 1 in finisher mode (flags_lo 0x80000), with the
// header trait 0x20000 (attrs +0x3C), or when the opponent is in state 117 (0x75 carry_carried); else 0.
u8 can_climb_turnbuckle(Wrestler *w, Wrestler *o) {
    u8 may = 0;
    // The original also tests flags_hi & 0 (never set).
    if (w->flags_lo & flags_lo::FinisherMode)
        may = 1;
    // attrs holds an N64 address: the header's 64-bit traits at +0x38 (high word tested with 0, never set).
    if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x20000)
        may = 1;
    else if (o->state == state::CarryDefender)  // 0x75 carry_carried
        may = 1;
    return may;
}

// N64 0x800DA9C0: the dive move w does at o, chosen by where o is and what o is doing
// (209-217, 232 / 233; otherwise dive_move_standard's 209 / 210).
// - o in state 117 at step 0-2: 233 if o is on the floor, else 232.
// - o in the ring (flags_lo 0x40):
//   - o flags_lo 0x400000: 213 unless w's header trait word +0x3C has 0x40000000; then 215 if w's
//     flags_lo 0x80000 (finisher mode), else 214.
//   - o flags_hi 0x6000 and o's state 56 / 57: 213; states 60-63: 213 unless the move (o's own when
//     o's flags_hi 0x2000, else o's opponent's) has 0x800000.
//   - otherwise dive_move_standard(w).
// - Else: o on the apron (0x80): 216; o not on the floor (0x100): 209; o flags_hi 0x6000: states
//   56 / 57 217, states 60-63 217 or (move 0x800000) 216, other states 216; else 217 if o's flags_lo
//   0x400000, else 216.
// No Mercy: climb_check (0x8013A738).
s16 turnbuckle_dive_move(Wrestler *w, Wrestler *o) {
    if (o->state == state::CarryDefender && o->state_step < 3)
        return (o->flags_lo & flags_lo::OnFloor) ? 233 : 232;  // (flags_hi & 0 is tested too)
    if (o->flags_lo & flags_lo::InRing) {  // o in the ring
        if (o->flags_lo & flags_lo::Down) {
            // w's 64-byte header (N64 pointer): trait words at +0x38 / +0x3C (+0x38 & 0 is tested too)
            if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x40000000))
                return 213;
            return (w->flags_lo & flags_lo::FinisherMode) ? 215 : 214;
        }
        if (o->flags_hi & flags_hi::InHold) {
            s16 index = (s16)(o->state - state::PinAttacker);  // jump table 0x800E7120, 60 entries
            if ((u32)(s32)index < 60) {
                switch (index) {
                case state::PinAttacker - state::PinAttacker:
                case state::PinDefender - state::PinAttacker:  // states 56, 57
                    return 213;
                case state::GroundHoldAttacker - state::PinAttacker:
                case state::GroundHoldDefender - state::PinAttacker:
                case state::PinFromMoveAttacker - state::PinAttacker:
                case state::PinFromMoveDefender - state::PinAttacker: {  // states 60-63
                    u32 move;
                    if (o->flags_hi & flags_hi::Holding) {
                        move = o->move;
                    } else {
                        if ((u32)(s32)o->opponent >= 4)
                            RV_UNDECOMPILED("opponent out of range");  // the original does not check it
                        move = g_wrestlers[o->opponent].move;
                    }
                    if (!(move & 0x800000))
                        return 213;
                    break;
                }
                default:
                    break;
                }
            }
        }
        return dive_move_standard(w);
    }
    if (o->flags_lo & flags_lo::OnApron)  // o on the apron
        return 216;
    if (!(o->flags_lo & flags_lo::OnFloor))  // o not on the floor
        return 209;
    if (o->flags_hi & flags_hi::InHold) {
        s16 index = (s16)(o->state - state::PinAttacker);  // jump table 0x800E7210, 60 entries
        if ((u32)(s32)index >= 60)
            return 216;
        switch (index) {
        case state::PinAttacker - state::PinAttacker:
        case state::PinDefender - state::PinAttacker:  // states 56, 57
            return 217;
        case state::GroundHoldAttacker - state::PinAttacker:
        case state::GroundHoldDefender - state::PinAttacker:
        case state::PinFromMoveAttacker - state::PinAttacker:
        case state::PinFromMoveDefender - state::PinAttacker: {  // states 60-63
            u32 move;
            if (o->flags_hi & flags_hi::Holding) {
                move = o->move;
            } else {
                if ((u32)(s32)o->opponent >= 4)
                    RV_UNDECOMPILED("opponent out of range");  // the original does not check it
                move = g_wrestlers[o->opponent].move;
            }
            return (move & 0x800000) ? 216 : 217;
        }
        default:
            return 216;
        }
    }
    return (o->flags_lo & flags_lo::Down) ? 217 : 216;
}

}  // namespace revenge
