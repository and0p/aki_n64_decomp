// rv_aerial.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_aerial.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800DACE4: aims a dive at `o` and returns the aim angle.
// No Mercy: dive_aim (0x80138F54). The flight timer and the target are per-slot globals (s16 at
// 0x800F9888, f32 x / z at 0x800F9890 / 0x800F9898, 16 bytes a slot), not record fields; flags_ea is
// cleared, not kept; no ladders, no lockup_facing; the aim byte and reach byte come from the record's
// copied move parameters; the move cases mostly replace the reach and the angle instead of clamping.
// - The flight lasts from anim_player +0x12 to +0x13 (at least 1 frame).
// - By state (0x65-0x6F) the minimum reach and where the dive ends (flags_lo 0x40 ring / 0x80 apron /
//   0x100 floor): 0x65 / 0x66 / 0x6A 50; 0x67 50 and 0x68 90 to the floor; 0x69 100 and 0x6B / 0x6D /
//   0x6E 0 into the ring; 0x6C / 0x6F apron and floor, falling 90 over the flight.
// - The aim is the line from point_120 to the opponent's joint by move_params +0x0E (xz only); by move:
//   - 209 / 210 / 232 (213-215 with flags_ea 0x02): within 455 of 0x800E3CC0 by dir; 216 / 233 (217
//     with 0x02): within 1479 of 0x800E3CB0 by dir.
//   - 222 / 231: the side's inward angle (0x800E3CA0 by dir), reach 50 when the aim is within 1024 of the
//     side's angle (0x800E3C90), else the distance across the side's axis.
//   - 223: 0x800E3CC0 by dir. 224: the facing turned about, reach 50 off the side line (ring_zone), else
//     across it. 226-228 / 234: the facing, reach 100 off the inward line, else across it.
//   - 225: kept within 512 of the line to a corner point (by ring_zone; which table by flags_hi 0x80).
// - The reach is at most twice move_params +0x1A x 0.1 x the build byte (attrs +27; flags_ea 0x01 when
//   cut short) and at least the minimum; the target is point_120 plus the reach along the aim.
s32 dive_aim(Wrestler *w, Wrestler *o) {
    s8 slot = (s8)w->slot;
    // s16 per slot at 0x800F9888: the dive's flight frames (No Mercy's aux_timer)
    u32 timer_at = A_DIVE_TIMER + (u32)((s32)slot * 2);
    w->flags_ea = 0;
    s32 frames = (s32)w->anim_player[0x13] - (s32)w->anim_player[0x12] + 1;
    mem_w16(timer_at, (u16)frames);
    if (frames <= 0)
        mem_w16(timer_at, 1);
    // The default case would leave f20 (the minimum reach) as the caller left it; the decomp uses 0. It is
    // not reached: the only callers are the bodies of the 0x65/0x66, 0x68, 0x69, 0x6A and 0x6B-0x6F
    // handlers (state_6B_turnbuckle_dive_moves256_and257_body is called only from state_6B_turnbuckle_dive_moves256_and257), each at its step 0 without a state change.
    f32 min_reach = 0.0f;
    switch (w->state) {
    case state::ApronMove: case state::AerialAttackAtDownedOpponent: case state::RunningFlyingMove:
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
        w->flags_lo = (w->flags_lo & ~flags_lo::InRing) | (flags_lo::OnApron | flags_lo::OnFloor);  // out of the ring: apron and floor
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
        w->flags_ea |= flags_ea::DownedTargetDive;
        [[fallthrough]];
    case 209: case 210: case 232: {
        // s32 per side (No Mercy's A_CORNER_IN_ANGLES)
        s32 center_angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)dir);
        s32 diff = angle_diff(center_angle, aim.angle);
        if (abs_i(diff) >= 456)
            aim.angle = angle_add(center_angle, diff >= 0 ? -455 : 455);
        break;
    }
    case 217:
        w->flags_ea |= flags_ea::DownedTargetDive;
        [[fallthrough]];
    case 216: case 233: {
        // s32 per side (No Mercy's A_CORNER_OUT_ANGLES)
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
    f32 reach = (f32)((reach_byte + reach_byte) * 0.1 * (f64)(s32)mem_s8(w->attrs + 27));
    if (reach <= aim.distance) {
        aim.distance = reach;
        w->flags_ea |= flags_ea::ReachCut;  // cut short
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
// sound is 300; the catch is refused on flags_lo 0x01 / 0x08 (No Mercy's flags_e9 RingsideAlly).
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
// state_flags 0x10 and d's slot_d (not pair_other) takes w's slot.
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
            d->slot_d = (s8)w->slot;
            return;
        }
        return;
    }
    if (move_aftermath_check(w, d, 0))
        return;
    wrestler_set_state_free_now(d, state::KnockedDown);
}

// N64 0x800A4F80: handler of states 0x6B..0x6F (turnbuckle dives): calls their body.
// No Mercy: state_79_dive (0x8013C164). Revenge's handler is only a call to state_5D_body (0x800DDAC8), which
// holds the code No Mercy's handler pairs with.
void state_6B_turnbuckle_dive_moves256_and257() {
    state_6B_turnbuckle_dive_moves256_and257_body();
}

// N64 0x800DDAC8: states 0x6B-0x6F, the dive off the turnbuckle; flags_hi 0x40 throughout.
// No Mercy: state_79_dive (0x8013C164). What differs:
// - Step 0 sets the move's animation (mode 1), dive_aim, turns the aim about for moves with record flag
//   0x08, then 3858; step 1 the move's animation mode 3 and move_stat_count(w, 0) (No Mercy: no call).
// - No ladders, objects or statistics; the slot bit is cleared once at step 2 (No Mercy every frame of
//   step 3 while not landed); the flight is dive_aim_step (No Mercy aerial_height / aerial_step).
// - At the end of the flight pos.y is set only in 0x6C / 0x6F (90 in the ring or on the apron
//   flags_lo 0xC0, else 0).
// - flags_ea 0x02 dives: a lying target's pin or hold pair (states 0x38-0x3F) is broken up, else 30
//   added to its count_timer; a 0x10 hit downs the target (0x2C step 7) without the face-down test;
//   only state 0x6D tries the pin pair (797-1251 off the side angle 0x800E3CC0 by dir, not the target's
//   facing difference from lockup_facing), with o +0x46 = move_params +0x18; others hit the target
//   with 0x57 (dive_knockdown) with no hit_move copy.
// - Others: landed goes to 0x2B (settle); a miss to the move hit on itself (35) and wrestler_settle_pose.
// - Steps 4-6: keep_in_bounds_self only (no height / table break / events); 4 ends in 0x2B, 5 the
//   miss's self hit, 6 the move hit 36 from the opponent; spirit move_params +0x16 when lying.
// The dive's facing is a per-slot s32 at 0x800F9878, the slot it hit a per-slot s8 at 0x800F9870.
// - Step 0: the move's animation, the aim (turned about by record flag 0x08 in 0x6B-0x6F), 3858.
// - Step 1: the turn to the aim (136 a frame), the move's animation.
// - Step 2: the landing test (strike_hit_test 14 / 15 / 13) into dive_land_hit or the pair checks.
// - Step 3: the flight; at its end by flags_ea: 0x08 landed, 0x04 hit standing, 0x10 kept down, 0x20
//   broke up a pair, 0x01 reach cut.
void state_6B_turnbuckle_dive_moves256_and257_body() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Aerial;  // diving
    s8 slot = (s8)g_cur_slot;
    u32 facing_at = 0x800F9878u + 4u * (u32)(s32)slot;  // s32 per slot: the dive's facing
    u32 hit_at = 0x800F9870u + (u32)(s32)slot;          // s8 per slot: the slot the dive hit, or -1
    switch ((u32)(s32)w->state_step) {  // jump table 0x800E7648
    case 0: {
        wrestler_set_anim(w, anim_style(w, 0), 1);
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
        wrestler_set_anim(w, anim_style(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
        return;
    case 2: {
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)(s32)slot));  // frame bits &= ~slot bit
        if (w->flags_ea & flags_ea::DownedTargetDive) {  // a dive onto a lying target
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
                w->flags_ea |= flags_ea::Landed;  // landed
                s8 hit_slot = mem_s8(hit_at);
                // the original does not check the slot
                if ((u32)(s32)hit_slot >= 4) RV_UNDECOMPILED("state_6B_turnbuckle_dive_moves256_and257_body: hit slot out of range");
                Wrestler *d = &g_wrestlers[hit_slot];
                if ((d->flags_lo & flags_lo::Down) || (d->flags_hi & flags_hi::InHold)) {  // down, or in a hold pair
                    switch ((u32)(s32)(s16)(d->state - state::PinAttacker)) {  // jump table 0x800E7680
                    case 0: case 4: case 6:  // 0x38 / 0x3C / 0x3E: the attacker of a pin or hold
                        d->state_flags |= state_flags::BrokenUp;  // broken up
                        w->flags_ea |= flags_ea::BrokeUpPair;
                        break;
                    case 1: case 5: case 7: {  // 0x39 / 0x3D / 0x3F: the defender
                        s8 holder = d->opponent;
                        // the original does not check the slot
                        if ((u32)(s32)holder >= 4) RV_UNDECOMPILED("state_6B_turnbuckle_dive_moves256_and257_body: opponent slot out of range");
                        g_wrestlers[holder].state_flags |= state_flags::BrokenUp;
                        w->flags_ea |= flags_ea::BrokeUpPair;
                        break;
                    }
                    default:  // 0x3A / 0x3B and others
                        d->count_timer = (u16)(d->count_timer + 30);
                        break;
                    }
                } else {
                    w->flags_ea |= flags_ea::HitStanding;  // hit standing
                    dive_land_hit(w, d);
                }
                w->state_step++;
            }
        } else if ((u32)((s32)(u16)w->state - state::TurnbuckleDiveMove279) < 2) {  // 0x6E / 0x6F
            mem_w8(hit_at, (u8)strike_hit_test(w, 15));
            if (mem_s8(hit_at) != -1) {
                w->flags_ea |= flags_ea::Landed;
                s8 hit_slot = mem_s8(hit_at);
                dive_land_hit(w, &g_wrestlers[hit_slot]);  // a slot from strike_hit_test, not -1
                w->state_step++;
            }
        } else {
            mem_w8(hit_at, (u8)strike_hit_test(w, 13));
            if (mem_s8(hit_at) != -1) {
                s8 hit_slot = mem_s8(hit_at);
                if (!(u8)dive_counter(&g_wrestlers[hit_slot], w)) {
                    w->flags_ea |= flags_ea::Landed;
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
        u8 dive_flags = w->flags_ea;
        if (!(dive_flags & flags_ea::DownedTargetDive)) {
            anim_end_apply(w);
            if (w->flags_ea & flags_ea::Landed) {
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
        if (!(dive_flags & flags_ea::Landed)) {  // missed
            wrestler_set_anim(w, anim_style(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (dive_flags & flags_ea::HitStanding) {  // hit a standing wrestler
            wrestler_set_anim(w, anim_style(w, 1), 1);
            move_use_count(w);
            w->state_step = 4;
            return;
        }
        s8 hit_slot = mem_s8(hit_at);
        // the original does not check the slot
        if ((u32)(s32)hit_slot >= 4) RV_UNDECOMPILED("state_6B_turnbuckle_dive_moves256_and257_body: hit slot out of range");
        Wrestler *d = &g_wrestlers[hit_slot];
        if (dive_flags & flags_ea::TargetKeptDown) {  // the target kept down
            wrestler_set_state_now(d, state::LyingDown);
            d->state_step = 7;
            d->opponent = slot;
            if (!(w->move & 0x10)) {
                wrestler_set_anim(w, anim_style(w, 3), 1);
                w->state_step = 5;
                return;
            }
            wrestler_set_anim(w, anim_style(w, 2), 1);
            w->state_step = 6;
            return;
        }
        if (w->state != state::TurnbuckleDiveMoves261And262) {  // not 0x6D
            wrestler_set_anim(w, anim_style(w, 1), 1);
            move_use_count(w);
            if (!(w->flags_ea & flags_ea::BrokeUpPair)) {
                wrestler_set_state_now(d, state::HitWhileDown);  // 0x57
                if (slot != d->partner)
                    d->opponent = slot;
                d->pair_other = slot;
            }
            w->state_step = 4;
            return;
        }
        move_use_count(w);
        if (!(w->flags_ea & flags_ea::BrokeUpPair)) {
            if (slot != d->partner)
                d->opponent = slot;
            d->pair_other = slot;
            Wrestler *o = g_cur_opponent;
            // s32 by dir at 0x800E3CC0: the side's angle
            u32 side_off = (u32)abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir), o->facing));
            if (!(w->flags_ea & flags_ea::ReachCut) && mem_s8(hit_at) == (s8)g_cur_opp_slot
                && !(d->flags_lo & flags_lo::FaceDown) && side_off - 797 < 455) {
                // Into the pin pair.
                wrestler_set_anim(w, anim_style(w, 1), 1);
                o->move_link_param = (s16)(s8)w->move_params[0x18];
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
        wrestler_set_anim(w, anim_style(w, 4), 1);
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

}  // namespace revenge
