// wm_stand.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_stand.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F6124: after a taunt (state_1B_taunt calls it with the taunter and its opponent), an opponent
// in the same place who is down may be made to get up at once.
// No Mercy: taunt_stir_check (0x800EC238); the group's pairing with apron_line_snap (0x800ED924) is wrong.
// - The flag bits No Mercy reads from location and action_flags are all in the one word +0x40 here.
// - The state change is wrestler_set_state_now inlined in the original (the same stores and the same call
//   to 0x8014904C); it is written here as the call.
// - The opponent must share the place (place_action_flags 0x08 / 0x20), be down (0x200), not busy (0x01) and not
//   sitting (0x400); with chance 300 it goes into 0x34 (state_34_lying_down) at step 4, the get-up at once.
// - Returns nothing (v0 is left as it falls).
void taunt_stir_check(Wrestler *w, Wrestler *o) {
    if (!(w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))
        return;
    u16 o_flags = o->place_action_flags;
    if (!(o_flags & place_action_flags::Busy) && (o_flags & place_action_flags::Down) && !(o_flags & place_action_flags::Sitting) && (u8)chance_check(300)) {
        // ? inlined in the original: state 52, step / scratch_flags / +0x420 / +0x0E 0,
        // input_apron_dpad(o, 0, 0, 0, 0), then update_flags &= ~1 | 0x11, pose_flags &= ~0x20, misc_flags &= ~0x10,
        // +0x4C &= ~1, place_action_flags |= 1: exactly what wrestler_set_state_now(o, 52) does.
        wrestler_set_state_now(o, state::LyingDown);
        o->state_step = 4;
    }
}

// N64 0x8012A740: adds `amount` to health (capped at health_max) and keeps the last hit for the hit flash.
// No Mercy: wrestler_add_health (0x8011CD60).
// - The remembered amount (No Mercy's last_damage +0xBE) and the hit-flash timer (+0xC0) are per-slot
//   s16 arrays here, not record fields.
// - The run-in bit tables are 0x8014E2E0 (armed bits) / 0x8014E2E4 (once-per-side bits under
//   g_match_type 0x1000).
// - Modes 0 / 1: adds to health; at 0 or below in a singles match (g_match_type 0x100) for slot 0 / 1 it
//   may arm that side's run-in. Mode 2 changes no health.
// - Modes 0 and 2: keep |amount| in the slot's word at 0x8016F080 and, on a loss, start the hit flash
//   (meter_flags 0x20, the slot's timer at 0x80158A60 = 30).
void wrestler_add_health(Wrestler *w, s32 amount, s32 mode) {
    if ((s16)mode != 2) {
        w->health = (s16)((u16)w->health + amount);
        if (w->health_max < w->health)
            w->health = w->health_max;
        if (!(w->health > 0)) {
            w->health = 0;
            u32 type = g_match_type;
            if ((type & match_type::Singles) && w->slot < 2) {
                if (type & match_type::Championship) {
                    // once per side: the bit at 0x8014E2E4 marks the roll done
                    if (!(mem_u16(0x8014E2E4 + 2 * w->slot) & mem_u16(A_RUNIN_FLAGS))) {
                        if ((u8)chance_check(250))
                            mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | mem_u16(0x8014E2E0 + 2 * w->slot));
                        mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | mem_u16(0x8014E2E4 + 2 * w->slot));
                    }
                } else if ((u8)chance_check(500)) {
                    mem_w16(A_RUNIN_FLAGS, mem_u16(A_RUNIN_FLAGS) | mem_u16(0x8014E2E0 + 2 * w->slot));
                }
            }
        }
    }
    s16 add_mode = (s16)mode;
    if (add_mode == 0 || add_mode == 2) {
        s16 amount16 = (s16)amount;
        // the slot's last amount (No Mercy's last_damage)
        mem_w16(A_LAST_HIT_AMOUNT + 2 * w->slot, (u16)abs_i(amount16));
        if (amount16 < 0) {
            w->meter_flags |= meter_flags::HitFlash;                       // hit flash
            mem_w16(A_HIT_FLASH_TIMER + 2 * w->slot, 30);     // the slot's hit-flash timer (No Mercy's hit_flash_timer)
        }
    }
}

// N64 0x8012A92C: op 0 resets the slot's regen timer (0x80158A30); op 1 counts it and every 60 frames
// (90 with bonus_flags 0x02) adds the attribute record's regen (+3, or +4 with the bit) with
// wrestler_add_health mode 1.
// No Mercy: health_regen (0x8011CF14). The timer is a per-slot s16 array at 0x80158A30 here, not a
// record field.
void health_regen(Wrestler *w, s32 op) {
    s16 request = (s16)op;
    if (request == 0) {
        mem_w16(0x80158A30 + 2 * w->slot, 0);
        return;
    }
    if (request != 1)
        return;
    u32 timer = 0x80158A30 + 2 * w->slot;  // the slot's regen timer
    mem_w16(timer, (u16)(mem_u16(timer) + 1));
    s32 every;
    u8 amount;
    if (w->bonus_flags & bonus_flags::Bled) {  // bonus_flags: bled
        every = 90;
        amount = mem_u8(w->attrs + offsetof(WrestlerAttrs, regen_bled));
    } else {
        every = 60;
        amount = mem_u8(w->attrs + offsetof(WrestlerAttrs, regen));
    }
    if (mem_s16(timer) < every)
        return;
    mem_w16(timer, 0);
    wrestler_add_health(w, (s8)amount, 1);
}

// N64 0x8012D5B0: whether the wrestler may be in play as an extra man.
// - Under g_match_type 0x10400: only the legal man (role_flags 0x08).
// - In singles (0x100): counts the legal men on the floor (place_action_flags 0x20) and the fresh run-ins
//   (role_flags 0x02 with entrant_flags 0x02); role_flags 0x01 passes with the partner in a hold (partner_hold_flags
//   0x03) or any counted; a run-in (0x02) when fresh or likewise; the legal man always.
// - In tag matches (0x200): the legal man; one on the floor not running (state 3); else tag_may_be_in_ring.
// No Mercy: illegal_check (0x801203D0). The first test passes the legal man only (No Mercy: guest
// referee or legal); otherwise the same shape with this game's masks.
s32 illegal_check(Wrestler *w) {
    u32 type = g_match_type;
    if (type & (match_type::Elimination | match_type::TripleThreat))
        return (w->role_flags & role_flags::Legal) != 0;
    if (type & match_type::Singles) {
        s16 counted = 0;
        for (s16 i = 0; i < 4; i++) {
            Wrestler *o = &g_wrestlers[i];
            if (o->roster_id == -1)  // roster_id: empty slot
                continue;
            u8 role_flags = o->role_flags;
            if (role_flags & role_flags::Legal) {
                if (o->place_action_flags & place_action_flags::OnFloor)
                    counted++;
            } else if (role_flags & role_flags::RunIn) {
                if (o->entrant_flags & entrant_flags::FreshRunIn)
                    counted++;
            }
        }
        if ((w->role_flags & role_flags::RingsideAlly) && ((w->partner_hold_flags & hold_flags::InHold) != 0 || counted != 0))
            return 1;
        if (w->role_flags & role_flags::RunIn) {
            if (w->entrant_flags & entrant_flags::FreshRunIn)
                return 1;
            if ((w->partner_hold_flags & hold_flags::InHold) != 0 || counted != 0)
                return 1;
        }
        if (w->role_flags & role_flags::Legal)
            return 1;
    }
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (w->role_flags & role_flags::Legal)
        return 1;
    if ((w->place_action_flags & place_action_flags::OnFloor) && w->state != state::Running)
        return 1;
    return (u8)tag_may_be_in_ring(w) ? 1 : 0;
}

// N64 0x801431F0: 1 (may act) except in tag matches (g_match_type 0x200) without rule 0x40, for a man who
// is not legal (role_flags 0x08) and whose partner is not in a hold (partner_hold_flags 0x03 without 0x20),
// when no legal man in play (roster_id set, end_flags 0x01 clear) is on the floor (place_action_flags 0x20).
// No Mercy: wrestler_may_act (0x80137D90).
// - No arena test (No Mercy: only in the ring arenas).
// - The loop returns 1 for a legal man with place_action_flags 0x20 set where No Mercy tests neither in the ring nor
//   on the apron.
s32 wrestler_may_act(Wrestler *w) {
    if (!(g_match_type & match_type::Tag))
        return 1;
    if (g_match_rules & match_rules::NoTag)
        return 1;
    if (w->role_flags & role_flags::Legal)
        return 1;
    u8 partner_flags = w->partner_hold_flags;
    if ((partner_flags & hold_flags::InHold) && !(partner_flags & hold_flags::NoPartnerSave))
        return 1;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // roster_id: empty slot
            continue;
        if (o->end_flags & end_flags::Out)
            continue;
        if (!(o->role_flags & role_flags::Legal))
            continue;
        if (o->place_action_flags & place_action_flags::OnFloor)
            return 1;
    }
    return 0;
}

// N64 0x801432F4: the tag place flags of a man who may not act.
// No Mercy: stand_flags_update (0x80137E74). The corner-zone table holds s16 pairs (No Mercy's s8).
// - Returns 0 (clearing tag_place_flags 0x05) when wrestler_may_act, or when on the apron (place_action_flags 0x10,
//   act_flags 0x0E clear) in one of its side's two corner zones (s16 pairs at 0x8014EF60, by slot & 2).
// - Else sets tag_place_flags 0x01 and returns 0x02.
s32 stand_flags_update(Wrestler *w) {
    if ((u8)wrestler_may_act(w)) {
        w->tag_place_flags &= (u8)~(tag_place_flags::OutOfPlace | tag_place_flags::TaggedOut);
        return 0;
    }
    if (!(w->act_flags & (act_flags::Perched | act_flags::ClimbingDown | act_flags::Taunting)) && (w->place_action_flags & place_action_flags::OnApron)) {
        u32 team_offset = ((u32)(u8)w->slot << 1) & 4;  // 4 bytes a side
        if (w->ring_zone == mem_s16(0x8014EF60 + team_offset) || w->ring_zone == mem_s16(0x8014EF62 + team_offset)) {
            w->tag_place_flags &= (u8)~(tag_place_flags::OutOfPlace | tag_place_flags::TaggedOut);
            return 0;
        }
    }
    u8 flags = (u8)(w->tag_place_flags | tag_place_flags::OutOfPlace);
    w->tag_place_flags = flags;
    return (flags & tag_place_flags::OutOfPlaceTooLong) != 0;
}

// N64 0x80143488: in tag matches (g_match_type 0x200, not rule 0x40) with a partner, sets tag_place_flags 0x08
// (reach from the side) or 0x10 (from the corner) by state, clearing both otherwise.
// No Mercy: tag_reach_flags_update (0x80137FD0). No difference found.
void tag_reach_flags_update(Wrestler *w) {
    if (!(g_match_type & match_type::Tag))
        return;
    if (g_match_rules & match_rules::NoTag)
        return;
    if (w->partner == w->slot)
        return;
    u8 bits = 0;
    switch (w->state) {
    case state::Standing:
        if (w->place_action_flags & place_action_flags::OnApron)
            bits = tag_place_flags::TagReachSide;
        break;
    case state::Running:
        if ((w->place_action_flags & place_action_flags::OnApron) && w->state_step < 4)
            bits = tag_place_flags::TagReachSide;
        break;
    case state::ApronDodge:
        bits = tag_place_flags::TagReachSide;
        break;
    case state::TurnbucklePerch:
        if (w->act_flags & (act_flags::Perched | act_flags::Taunting))
            bits = tag_place_flags::TagReachCorner;
        break;
    case state::Taunt:
        if (w->state_step == 1 && (w->place_action_flags & place_action_flags::OnApron))
            bits = tag_place_flags::TagReachSide;
        break;
    case state::ApronPartnerWaiting:
        bits = w->state_step < 2 ? tag_place_flags::TagReachSide : tag_place_flags::TagReachCorner;
        break;
    default:
        break;
    }
    w->tag_place_flags = (u8)((w->tag_place_flags & (u8)~(tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner)) | bits);
}

// N64 0x80146A48: the apron grapple / springboard move at `o` (0 for none) by w's traits (attrs +0x34).
// - At an opponent in a hold (+0x58 0x03): 274 for 0x47 / 0x48; for 0x4B-0x4E 273 when the move's record
//   (its own with +0x58 0x01, else its opponent's) has +0x1C 0x800000, else 274; 273 for 0x8A / 0x8B; for
//   0x8D 281 before step 3 in the ring (place_action_flags 0x08); else 273.
// - Otherwise 275 when move_allowed allows it; else 274 at a downed one (place_action_flags 0x200), 273 standing.
// - 273 needs traits 0x20000, 274 0x40000, 281 0x400000.
// No Mercy: apron_grapple_start (0x8013B884). Traits at attrs +0x34 (No Mercy +0x38), the move flag at
// record +0x1C (+0x20); otherwise the same with this game's numbers.
s32 apron_grapple_start(Wrestler *w, Wrestler *o) {
    s32 move_id = 273;
    u32 trait_needed = 0;
    if (o->hold_flags & hold_flags::InHold) {  // in a hold (No Mercy's action_flags 0xC0)
        switch (o->state) {
        case state::PinAttacker:
        case state::PinDefender:
            move_id = 274;
            break;
        case state::GroundHoldAttacker:
        case state::GroundHoldDefender:
        case state::PinFromMoveAttacker:
        case state::PinFromMoveDefender: {
            u32 move_rec;
            if (o->hold_flags & hold_flags::Holding) {  // holding
                move_rec = o->move;
            } else {
                s8 holder_slot = o->opponent;
                if ((u32)holder_slot >= 4) WM_UNDECOMPILED("apron_grapple_start: opponent slot out of range");  // the original does not check
                move_rec = g_wrestlers[holder_slot].move;
            }
            move_id = (mem_u32(move_rec + 0x1C) & 0x800000) ? 273 : 274;
            break;
        }
        case state::RearHoldAttacker:
        case state::RearHoldDefender:
            move_id = 273;
            break;
        case state::CarryDefender:
            if (o->state_step < 3 && (o->place_action_flags & place_action_flags::InRing))
                move_id = 281;
            break;
        default:
            break;
        }
    } else {
        if ((u8)move_allowed(w, o, 275))
            return 275;
        move_id = (o->place_action_flags & place_action_flags::Down) ? 274 : 273;
    }
    if (move_id == 273)
        trait_needed = 0x20000;
    if (move_id == 274)
        trait_needed = 0x40000;
    if (move_id == 281)
        trait_needed = 0x400000;
    return (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & trait_needed) ? move_id : 0;
}

// N64 0x80148E20: A on the apron (or in the ring at the ropes). `held` is not the pad: it is the low half
// of walk_step's result, the sides the bounds pushed him off as d-pad bits. The context block (0x801588F0) gives
// self (+0x08), the opponent (+0x0C), the buttons (+0x1C), pressed (+0x1E).
// - Unless rules 0x404: in the ring (place_action_flags 0x08) at an opponent on the floor (0x20): dir from `held`
//   (dpad_ring_side), 0x7D (rope taunt), weapon_release.
// - Else unless rules 0x404, on the apron (0x10) at one on the floor with trait 0x8000, the buttons toward
//   the zone's side (0x8014E630 by ring_zone): 0x80 (apron dive).
// - On the apron at one in the ring (0x08) with `held` toward the ring (0x8014E638 by ring_zone), when w
//   may act: the move apron_grapple_start gives goes to move_num, and if not 0, 0x82.
// - Last, both in the ring, the opponent down (0x200), trait 0x2000, a straight d-pad: weapon_release, dir
//   from `held`, 0x7E (the aerial off the ropes).
// No Mercy: input_apron_moves (0x8013D630). Reorganised: no zone_info record (side tables by ring_zone
// instead), no facing test for a dive from a raised place, the rope taunt from inside the ring with the
// direction from `held`, move_num written even when apron_grapple_start gives 0, and wrestler_may_act
// tested before apron_grapple_start.
s32 input_apron_moves(u32 ctx, u16 held) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C, buttons +0x1C, pressed +0x1E
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    if (!(g_cur_pressed & btn::A))
        return 0;
    if (!(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop))) {
        if ((w->place_action_flags & place_action_flags::InRing) && (o->place_action_flags & place_action_flags::OnFloor)) {
            w->dir = dpad_ring_side(w, held);
            wrestler_set_state_now(w, state::RopeTaunt);
            weapon_release(w);
            return 1;
        }
        if (!(w->place_action_flags & place_action_flags::OnApron))
            goto last;
        if ((o->place_action_flags & place_action_flags::OnFloor) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x8000) &&
            (mem_u16(A_SIDE_DPAD + 2 * w->ring_zone) & g_cur_buttons)) {
            wrestler_set_state_now(w, state::ApronDiveMove271);
            return 1;
        }
    }
    if (!(w->place_action_flags & place_action_flags::OnApron))
        goto last;
    if (!(o->place_action_flags & place_action_flags::InRing))
        goto last;
    if (!(mem_u16(A_SIDE_IN_DPAD + 2 * w->ring_zone) & held))
        goto last;
    if (!(u8)wrestler_may_act(w))
        goto last;
    {
        s32 move_id = apron_grapple_start(w, o);
        w->move_num = (s16)move_id;
        if ((s16)move_id != 0) {
            wrestler_set_state_now(w, state::ApronToRingMove);  // handled by state_80_apron_dive_move271
            return 1;
        }
    }
last:
    if (!(w->place_action_flags & o->place_action_flags & place_action_flags::InRing))
        return 0;
    if (!(o->place_action_flags & place_action_flags::Down))
        return 0;
    if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x2000))
        return 0;
    if (!(g_cur_buttons & btn::DPad))
        return 0;
    if ((s16)dpad_diagonal_quadrant(g_cur_buttons) != -1)
        return 0;
    weapon_release(w);
    w->dir = dpad_ring_side(w, held);
    wrestler_set_state_now(w, state::RopesAerial);
    return 1;
}

// N64 0x80149364: 1 when the wrestler may act (wrestler_may_act), or else when `held` (the low half of
// walk_step's result: the sides the bounds pushed him off, not the pad) has no bit
// leading off its own team's two sides: ring zone 0 / 1 for slots 2 / 3 (0x200 / 0x400), 2 / 3 for slots 0 / 1
// (0x100 / 0x800); other zones count as clear.
// No Mercy: may_act_b (0x8013D9FC). The same bits are the second argument here, not a record field
// (No Mercy's wall_dirs).
s32 may_act_b(Wrestler *w, u16 held) {
    if ((u8)wrestler_may_act(w))
        return 1;
    u16 mask = 0;
    if ((u8)w->slot & 2) {
        if (w->ring_zone == ring_side::Far)
            mask = btn::DLeft;
        else if (w->ring_zone == ring_side::Right)
            mask = btn::DDown;
    } else {
        if (w->ring_zone == ring_side::Near)
            mask = btn::DRight;
        else if (w->ring_zone == ring_side::Left)
            mask = btn::DUp;
    }
    return (mask & held) == 0;
}

// N64 0x80149844: C-down held: sets the turn from the d-pad and starts the run (state 0x03); with a
// downed wrestler in the same place right ahead (the step's contact, within 910 of the turn) it
// leaps over him instead (state 0xA2, +0x41C set to his slot) and drops any weapon.
// No Mercy: input_run (0x8013E108). No cage-wall test; a 5.0 vector along the turn is built into a
// local that nothing reads; the place mask is 0x28 (ring / floor) and the down bit +0x40 0x200; the
// angle to him comes from 0x8013A1A8's out block (+0x0C); 0x8014BC98 (the weapon drop) comes after
// the state change.
// - C-down not held: 0.
// - turn_step: the facing with no d-pad, else the d-pad's angle (0x8014E64C by dpad_dir8).
// - Each other slot (not self, not +0x41C) sharing ring / floor, down, met by the step and within
//   910 of the turn: the leapfrog.
// - Nobody: the run.
s32 input_run(u32 ctx) {
    (void)ctx;  // the context block: buttons +0x1C, self +0x08
    if (!(g_cur_buttons & btn::CDown))
        return 0;
    s16 dir = (s16)dpad_dir8(g_cur_buttons);
    if (dir == 0)
        g_cur_wrestler->turn_step = g_cur_wrestler->facing;
    else
        g_cur_wrestler->turn_step = mem_s32(A_DPAD_ANGLES + 4 * dir);  // d-pad angles by dpad_dir8
    Vec3 ahead;
    vec_from_angle(g_cur_wrestler->turn_step, 5.0f, &ahead);  // ? the result is not read afterwards
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = g_cur_wrestler;
        if (i == w->slot)
            continue;
        if (i == w->runner_slot)  // the runner slot
            continue;
        Wrestler *o = &g_wrestlers[i];
        if (!(w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))  // ring / floor
            continue;
        if (!(o->place_action_flags & place_action_flags::Down))  // ? down
            continue;
        if ((s8)wrestler_probe_contact(w, &w->step_vec, -1) != o->slot)
            continue;
        f32 delta[4];  // dx, distance, dz, and the angle (an s32) at +0x0C
        vec_xz_offset(&g_cur_wrestler->point_120, &o->point_120, delta);
        s32 angle;
        std::memcpy(&angle, &delta[3], 4);
        if (abs_i(angle_diff(angle, g_cur_wrestler->turn_step)) < 910) {
            g_cur_wrestler->runner_slot = o->slot;
            wrestler_set_state_now(g_cur_wrestler, state::LeapOverDownedOpponent);
            weapon_release(g_cur_wrestler);         // drop any weapon
            return 1;
        }
    }
    wrestler_set_state_now(g_cur_wrestler, state::Running);
    return 1;
}

// N64 0x801499F8: climbing a turnbuckle, at a free corner the d-pad points at (0x8014F250 by corner).
// No Mercy: input_climb_turnbuckle (0x8013E280). The d-pad test and corner_free are repeated in each
// in-ring branch (C-down tests the d-pad before corner_free); A needs the opponent's +0x40 0x0208
// (in the ring, down) before the trait (attrs +0x34 bit 0x4000) and goes to 0x7F; the control
// stick goes to 0x1C only (no weapon variant) after 0x8014BC98; the apron path takes the walk bits
// as a parameter and climbs on 0x8014F258 by ring_zone.
// - In the ring: dir = nearest corner (0x80139CCC mode 1); none (-1): to the apron test.
//   - C-down pressed, the d-pad at the corner, corner free, a dive (climb_check): 0x0A, move_num.
//   - A pressed, the d-pad at the corner, the opponent in the ring and down, trait 0x4000, corner
//     free: weapon dropped, 0x7F.
//   - The control stick pushed (stick_pushed), the d-pad at the corner, corner free, not role_flags 0x01:
//     weapon dropped, 0x1C.
// - On the apron, C-down pressed with a dive and the buttons along it (walk bits & 0x8014F258 by
//   ring_zone): the corner ahead (ring_zone, or one back with pose_flags 0x04 when 0x8013DCCC says 1),
//   when free: 0x0A, move_num.
s32 input_climb_turnbuckle(u32 ctx, u16 walk_bits) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C, buttons +0x1C, pressed +0x1E, stick_pushed +0x24
    s16 move = 0;
    if (g_cur_wrestler->place_action_flags & place_action_flags::InRing) {  // in the ring
        s32 corner = nearest_corner(g_cur_wrestler, nullptr, 1);  // nearest corner (No Mercy nearest_corner)
        g_cur_wrestler->dir = (s16)corner;
        if ((s16)corner == ring_corner::None)
            goto apron;
        if ((g_cur_pressed & btn::CDown) &&
            (g_cur_buttons & btn::DPad) == mem_u16(0x8014F250 + 2 * g_cur_wrestler->dir) &&  // corner d-pad
            (u8)corner_free(g_cur_wrestler)) {
            move = (s16)climb_check(g_cur_wrestler, g_cur_opponent);
            if (move != 0)
                goto perch;
        }
        if (g_cur_pressed & btn::A) {
            Wrestler *w = g_cur_wrestler;
            if ((g_cur_buttons & btn::DPad) == mem_u16(0x8014F250 + 2 * w->dir)) {
                Wrestler *o = g_cur_opponent;
                // The asm reads the word at +0x40 (place_action_flags and update_flags); the mask covers
                // place_action_flags 0x0208 only (in the ring, down).
                if ((((u32)o->place_action_flags << 16 | o->update_flags) & 0x02080000) == 0x02080000 &&
                    (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x4000) && (u8)corner_free(w)) {
                    weapon_release(g_cur_wrestler);  // drop any weapon
                    wrestler_set_state_now(g_cur_wrestler, state::AerialAttackAtDownedOpponent);
                    return 1;
                }
            }
        }
        if ((s16)g_cur_stick_pushed == 0)  // lh
            goto apron;
        {
            Wrestler *w = g_cur_wrestler;
            if ((g_cur_buttons & btn::DPad) != mem_u16(0x8014F250 + 2 * w->dir))
                goto apron;
            if (!(u8)corner_free(w))
                goto apron;
            if (g_cur_wrestler->role_flags & role_flags::RingsideAlly)  // ? No Mercy RingsideAlly
                goto apron;
            weapon_release(g_cur_wrestler);  // drop any weapon
            wrestler_set_state_now(g_cur_wrestler, state::CornerTaunt);
            return 1;
        }
    }
apron:
    if (!(g_cur_wrestler->place_action_flags & place_action_flags::OnApron))  // on the apron
        return 0;
    if (!(g_cur_pressed & btn::CDown))
        return 0;
    move = (s16)climb_check(g_cur_wrestler, g_cur_opponent);
    if (move == 0)
        return 0;
    {
        Wrestler *w = g_cur_wrestler;
        if (!(g_cur_buttons & (walk_bits & mem_u16(0x8014F258 + 2 * w->ring_zone))))  // along-apron bits by side
            return 0;
        w->pose_flags &= (u16)~pose_flags::CounterClockwise;
        u16 corner = (u16)g_cur_wrestler->ring_zone;  // lhu
        if ((s16)side_input_check(g_cur_wrestler, walk_bits) == 1) {  // No Mercy side_input_check
            corner = (u16)((corner - 1) & 3);
            g_cur_wrestler->pose_flags |= pose_flags::CounterClockwise;  // counter-clockwise
        }
        g_cur_wrestler->dir = (s16)corner;
        if (!(u8)corner_free(g_cur_wrestler))
            return 0;
    }
perch:
    g_cur_wrestler->move_num = move;
    wrestler_set_state_now(g_cur_wrestler, state::TurnbucklePerch);
    return 1;
}

// N64 0x8014A058: the ground grapple of a lying opponent (A, or C-left with a d-pad): at an
// opponent down and not busy, sharing ring / floor, in reach (100): the pair 0x49 / 0x4A,
// ground_side 0 (A) or 0x20 (C-left), plus 0x10 with A+B in finisher mode.
// No Mercy: input_stir (0x8013E870).
// - No place test on the C-left path.
// - The down / busy bits are +0x40 0x200 / 0x01 and the place mask 0x28.
// - No weapon release here (input_a calls 0x8014BC98 on success).
// - pose_flags 0x08 is cleared before the pair call.
s32 input_stir(Wrestler *w, Wrestler *opp, u16 held) {
    u16 grab_buttons = held;
    if (!(held & btn::A)) {
        if (!(held & btn::CLeft))
            return 0;
        if (!(held & btn::DPad))
            return 0;
    }
    u16 opp_flags = opp->place_action_flags;
    if (opp_flags & place_action_flags::Busy)  // ? busy
        return 0;
    if (!(opp_flags & place_action_flags::Down))  // ? down
        return 0;
    if (!(w->place_action_flags & opp_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))  // ring / floor
        return 0;
    if (!(u8)body_in_reach(w, opp, 100.0f, nullptr, 0))
        return 0;
    if (w->role_flags & role_flags::RingsideAlly) {  // ? No Mercy RingsideAlly
        if (!(held & btn::CLeft))
            return 0;
        grab_buttons = held & (u16)~btn::A;  // A dropped
    }
    w->pose_flags &= (u16)~pose_flags::FromCrouch;
    wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, opp, state::GroundGrappleDefender);
    w->ground_side = 0;
    if (!(grab_buttons & btn::A))
        w->ground_side = 0x20;
    if ((grab_buttons & (btn::A | btn::B)) == (btn::A | btn::B) && (w->meter_flags & meter_flags::FinisherMode))  // A+B, finisher mode
        w->ground_side |= 0x10;
    return 1;
}

// N64 0x8014A364: L held from standing (each success drops any weapon through 0x8014BC98 first).
// No Mercy: input_l (0x8013EB58). No weapon-drop or apron-dodge branch; the trait mask is attrs +0x30
// 0x380000 and the runner test only the opponent's +0x40 0x800 (No Mercy also needs run_flags 0x20, whipped);
// the cover is open in the ring or with
// g_match_rules 0x100, and with trait MountOnDowned is the pair 0x60 / 0x61 instead.
// - attrs +0x30 & 0x380000, both in the ring, the opponent running (+0x40 0x800) and not within
//   113..1935 of the angle to him (ctx +0x38): 0x1D.
// - The opponent dazed (0x35), sharing ring / floor, within 85 (ctx +0x30): the pair 0x9B / 0x9C.
// - In the ring or with g_match_rules 0x100, not role_flags 0x03, sharing ring / floor, the opponent
//   down (+0x40 0x200) and not busy (0x01), in reach (100): pose_flags 0x08 cleared, the pair
//   0x60 / 0x61 with trait MountOnDowned, else the cover 0x45 / 0x46.
// - Both in the ring, the opponent corner-slumped (frame_flags 0x01, not 0x02) within 120: the
//   pair 0x3F / 0x40.
// - Both in the ring, the opponent frame_flags 0x08 within 120: the pair 0x43 / 0x44.
// - In the ring / on the floor, not role_flags 0x01: the evade 0x76.
s32 input_l(u32 ctx) {
    if (!(g_cur_buttons & btn::L))
        return 0;
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & (trait::LeapRunner | trait::DropUnderRunner | trait::LeapOrDropRunner)) && (w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (o->place_action_flags & place_action_flags::Running)) {
        s32 diff = abs_i(angle_diff(o->facing, mem_s32(ctx + 0x38)));  // ctx +0x38: the angle to the opponent
        if ((u32)(diff - 113) >= 1823) {
            weapon_release(w);  // drop any weapon
            wrestler_set_state_now(w, state::DuckingRunner);
            return 1;
        }
    }
    if (o->state == state::Dazed && (w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)) &&
        (f64)mem_f32(ctx + 0x30) < 85.0) {  // ctx +0x30: the distance to the opponent
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::SpinDazedOpponentAttacker, o, state::SpinDazedOpponentDefender);
        return 1;
    }
    if (((g_match_rules & match_rules::FallsCountAnywhere) || (w->place_action_flags & place_action_flags::InRing)) && !(w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) &&
        (w->place_action_flags & o->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)) && (o->place_action_flags & place_action_flags::Down) && !(o->place_action_flags & place_action_flags::Busy) &&
        (u8)body_in_reach(w, o, 100.0f, nullptr, 0)) {
        w->pose_flags &= (u16)~pose_flags::FromCrouch;
        weapon_release(w);
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::MountOnDowned)
            wrestler_pair_set_state_move(w, state::MountFromSideAttacker, o, state::MountFromSideDefender);
        else
            wrestler_pair_set_state_move(w, state::CoverFromStanding, o, state::PinStartDefender);
        return 1;
    }
    if ((o->frame_flags & frame_flags::CornerSlumped) && !(o->frame_flags & frame_flags::CornerSlumpRising) && (w->place_action_flags & o->place_action_flags & place_action_flags::InRing) &&
        (f64)mem_f32(ctx + 0x30) < 120.0) {
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::CornerPlaceOnTopAttacker, o, state::CornerPlaceOnTopDefender);
        return 1;
    }
    if ((o->frame_flags & frame_flags::HeldUpsideDown) && (w->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (f64)mem_f32(ctx + 0x30) < 120.0) {
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::YankDownAttacker, o, state::YankDownDefender);
        return 1;
    }
    if (!(w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)))
        return 0;
    if (w->role_flags & role_flags::RingsideAlly)
        return 0;
    weapon_release(w);
    wrestler_set_state_now(w, state::GrappleEvade);
    return 1;
}

// N64 0x8014A8CC: 1 when no wrestler in play (+0x02 not -1) with the same dir as w is slumped in the
// corner (0x18 before step 5), perched (0x0A), corner-taunting (0x1C), in 0x7F, or has frame_flags
// 0x08.
// No Mercy: corner_free (0x8013F820). No difference found.
s32 corner_free(Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // No Mercy roster_id: the slot is not in play
            continue;
        if (o->dir != w->dir)
            continue;
        if (o->state == state::SlumpedInCorner && o->state_step < 5)
            return 0;
        if (o->state == state::TurnbucklePerch || o->state == state::CornerTaunt ||
            o->state == state::AerialAttackAtDownedOpponent)
            return 0;
        if (o->frame_flags & frame_flags::HeldUpsideDown)  // ? No Mercy HeldUpsideDown
            return 0;
    }
    return 1;
}

// N64 0x8014BF70: on the floor at the barrier (the wall bits from keep_in_bounds_self's high half), the
// crowd weapon grab (0x95).
// No Mercy: input_weapon_grab (0x80142E80). C-up here (No Mercy C-left), no ring-steps branch, and the wall comes
// as bits in the second argument (No Mercy reads the zone record).
// - Never when the bits have both 0x2000 and 0x0800.
// - C-up pressed while standing (state 0x01) with the bits' direction (dpad_dir8) held on the d-pad, or
//   C-up held while running (0x03); the pad's direction is not tested then.
// - Then dir from the bits (dpad_to_side, with 0x2000 added on sides 1 / 3 when the bits have 0x2000)
//   and the grab.
s32 input_weapon_grab(u32 ctx, u16 wall_bits) {
    (void)ctx;  // the context block: self +0x08, buttons +0x1C, pressed +0x1E
    Wrestler *w = g_cur_wrestler;
    if (!(w->place_action_flags & place_action_flags::OnFloor))  // on the floor
        return 0;
    if ((wall_bits & 0x2800) == 0x2800)
        return 0;
    bool grab = false;
    if (w->state == state::Standing && (g_cur_pressed & btn::CUp)) {
        s16 dir = (s16)dpad_dir8(wall_bits);
        if (mem_u16(A_DPAD_BUTTONS + 2 * dir) & (g_cur_buttons & wall_bits))  // wall bits by d-pad direction
            grab = true;
    }
    if (!grab) {
        if (g_cur_wrestler->state != state::Running)
            return 0;
        if (!(g_cur_buttons & btn::CUp))
            return 0;
        s16 dir = (s16)dpad_dir8(wall_bits);
        if (!(mem_u16(A_DPAD_BUTTONS + 2 * dir) & wall_bits))
            return 0;
    }
    g_cur_wrestler->dir = (s16)dpad_to_side(wall_bits);
    w = g_cur_wrestler;
    s16 side = w->dir;
    if ((side == ring_side::Right || side == ring_side::Left) && (wall_bits & 0x2000))
        w->dir = (s16)(side | 0x2000);
    wrestler_set_state_now(g_cur_wrestler, state::CrowdWeaponGrab);
    return 1;
}

// N64 0x800EEA8C: before the bell: step 0 stands the wrestler in the entrance pose (5649 on the apron,
// else 5648, mode 0) and runs the two +0x5B bit calls; step 1 waits for the bell (0x8016ED29 0x01), then
// the bounds and the standing state.
// No Mercy: state_00_pre_bell (0x800E5DA0). The pose off the apron is the fixed 5648, not anim_pick 7;
// +0x5B 0x01 calls face_alt_apply and 0x02 calls blood_stamp_apply (No Mercy has one bit, Bled, and
// blood_stamp_apply); there is no guest-referee branch: the bell always leads to state 1.
// - Step 0: wrestler_anim_invalidate, the pose, the +0x5B calls, step 1.
// - Step 1: with the bell, wrestler_bbox and state 1 (stand).
void state_00_pre_bell() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        wrestler_anim_invalidate(g_cur_wrestler);
        if (g_cur_wrestler->place_action_flags & place_action_flags::OnApron)  // on the apron
            wrestler_set_anim(g_cur_wrestler, 5649, 0);
        else
            wrestler_set_anim(g_cur_wrestler, 5648, 0);
        w = g_cur_wrestler;
        if (w->bonus_flags & bonus_flags::MaskTorn)  // ? No Mercy's bonus_flags (+0xF3) by votes
            face_alt_apply(w->slot);
        w = g_cur_wrestler;
        if (w->bonus_flags & bonus_flags::Bled)
            blood_stamp_apply(w->slot);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
    } else if (step == 1) {
        if (mem_u8(A_MATCH_FLAGS) & match_flags0::BellRung) {  // the bell has rung (No Mercy g_match_flags[0] BellRung)
            wrestler_bbox(g_cur_wrestler);
            wrestler_set_state(g_cur_wrestler, state::Standing);
        }
    }
}

// N64 0x800EEB98: standing: after the match the end poses (winner) or the walk toward the opponent; else
// the fall / elimination / illegal-man / over-the-top checks, the regeneration, the walk, and the inputs.
// No Mercy: state_01_standing (0x800E5EB8). Many differences:
// - The winner (end_flags 0x04) goes to 27 in the ring, 122 (climb onto, dir = ring_zone) on the apron
//   and 27 / 137 on the floor, each tested in turn; the others walk (or 173 when not in ring / apron /
//   floor).
// - The facing comes from the context block's +0x38 (0x80158928).
// - The elimination check sets end_flags 0x200 (No Mercy 0x100) and plays no sound.
// - A new branch for the in-ring-only rule (g_match_rules 0x04) on the floor goes to 137; no weapon_release.
// - The off-apron path stores ring_zone in +0x6A and goes to 121.
// - The over-the-top branch sets Busy in place_action_flags (0x01; No Mercy action_flags 0x01).
// - walk_move on the cage wall (place_action_flags 0x80).
// - The walk's result (the sides it was stopped at, as d-pad bits) is tested only while
//   still in state 1, with input_apron_dpad first, and
//   input_weapon_grab takes the walk's high half; the input chains differ.
// This game, in order:
// - pose_flags 0x100.
// - Match over (0x8016ED2A 0x40): the end poses or the walk, then return.
// - end_flags 0x01 sets 0x02; opponent_switch_nearest (No Mercy opponent_switch_nearest).
// - Out (end_flags 0x01): 154 in the ring, off the apron on the apron.
// - entrant_flags 0x10: clear it; if every other wrestler is out on the floor, end_flags 0x200 and return.
// - stand_flags_update: 150; the in-ring-only rule on the floor: 137; ringside ally / run-in
//   that illegal_check refuses: 170 or off the apron.
// - entrant_flags 0x01 clears the inputs; the over-the-top rule on the floor: place_action_flags 0x01, end_flags 0x10.
// - Clears +0x41C, down_count, hop_overs, rebounds_left; turns to the opponent; regen; the walk.
// - Still standing: the inputs at a side the walk was stopped at (its low half),
//   input_weapon_grab, then the button inputs (cage wall or not).
void state_01_standing() {
    Wrestler *w = g_cur_wrestler;
    w->pose_flags |= pose_flags::HeadLook;
    if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) {  // the match is over (No Mercy g_match_flags[1] MatchOver)
        if (w->end_flags & end_flags::WonFall) {  // won (No Mercy end_flags WonFall)
            if (w->place_action_flags & place_action_flags::InRing)  // in the ring
                wrestler_set_state_now(w, state::Taunt);  // the post-match pose
            if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
                w->dir = w->ring_zone;  // ? lhu +0x68 -> sh +0x6A (No Mercy stores zone_info here)
                wrestler_set_state_now(w, state::ClimbOnto);
            }
            if (w->place_action_flags & place_action_flags::OnFloor) {  // on the floor
                if ((g_match_rules & match_rules::FallsCountAnywhere) || (g_match_type & match_type::Cage))
                    wrestler_set_state_now(w, state::Taunt);
                else
                    wrestler_set_state_now(w, state::WalkToClimb);
            }
            return;
        }
        u16 place = w->place_action_flags;
        if (place & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::OnFloor)) {  // ring / apron / floor
            if (place & (place_action_flags::InRing | place_action_flags::OnFloor))  // ring / floor
                wrestler_turn_toward(w, mem_s32(A_CUR_OPP_ANGLE), 341, 512);  // context block +0x38: the facing to the opponent
            // ? the original also passes a3 = the word at 0x80158920 (context block +0x30), which walk_step does not read
            walk_step(A_CUR_SLOT, 0, 0);  // the context block at 0x801588F0
        } else {
            wrestler_set_state_now(w, state::CageFallOff);
        }
        return;
    }
    if (w->end_flags & end_flags::Out)
        w->end_flags |= end_flags::OutSettled;
    if ((u8)opponent_switch_nearest(w, g_cur_pressed))
        return;
    if (w->end_flags & end_flags::Out) {  // out of the match
        if (w->place_action_flags & place_action_flags::InRing) {
            wrestler_set_state_now(w, state::LeaveAfterFall);
            return;
        }
        if (w->place_action_flags & place_action_flags::OnApron)
            goto off_apron;
    }
    if (w->entrant_flags & entrant_flags::EliminationEntry) {
        // An elimination entry: is every other wrestler out on the floor?
        w->entrant_flags = (u8)(w->entrant_flags & (u8)~entrant_flags::EliminationEntry);
        s16 i;
        for (i = 0; i < 4; i++) {
            if (i == w->slot)
                continue;
            Wrestler *o = &g_wrestlers[i];
            if (!(o->place_action_flags & place_action_flags::OnFloor) || !(o->end_flags & end_flags::Out) || (o->entrant_flags & entrant_flags::NextEntrantPending) || o->state == state::RunIn)
                break;
        }
        if (!(i < 4)) {
            w->end_flags |= end_flags::LastStanding;
            return;
        }
    }
    if ((u8)stand_flags_update(w)) {
        wrestler_set_state_now(w, state::IllegalManReturn);
        return;
    }
    if ((g_match_rules & match_rules::InRingOnly) && (w->place_action_flags & place_action_flags::OnFloor)) {
        if (((g_match_type & match_type::Singles) && (w->role_flags & role_flags::Legal)) || (g_match_type & (match_type::TripleThreat | match_type::Tag))) {
            wrestler_set_state_now(w, state::WalkToClimb);
            return;
        }
    }
    if ((w->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) && !(u8)illegal_check(w)) {
        if (w->place_action_flags & place_action_flags::InRing) {
            wrestler_set_state_now(w, state::IllegalManLeave);
            return;
        }
        if (w->place_action_flags & place_action_flags::OnApron)
            goto off_apron;
    }
    if (w->entrant_flags & entrant_flags::NextEntrantPending) {
        g_cur_buttons = 0;
        g_cur_pressed = 0;
        g_cur_stick_pushed = 0;
    }
    if ((g_match_rules & match_rules::OverTheTop) && (w->place_action_flags & place_action_flags::OnFloor) && !(w->end_flags & end_flags::Out)) {
        // Over the top: on the floor and not out yet.
        w->place_action_flags |= place_action_flags::Busy;
        w->end_flags |= end_flags::OverTheTop;
        g_cur_buttons = 0;
        g_cur_pressed = 0;
        g_cur_stick_pushed = 0;
    }
    {
        u16 place = w->place_action_flags;
        w->runner_slot = -1;  // ? No Mercy's leap_over_slot
        w->down_count = 0;
        w->hop_overs = 0;
        w->rebounds_left = -1;
        if (place & (place_action_flags::InRing | place_action_flags::OnFloor))  // ring / floor
            wrestler_turn_toward(w, mem_s32(A_CUR_OPP_ANGLE), 341, 512);  // context block +0x38: the facing to the opponent
    }
    health_regen(w, 1);
    spirit_update(w, g_cur_opponent, 1);  // ? the second argument is the opponent's record (read at +0x40 in mode 1)
    tag_reach_flags_update(w);
    u32 walk;
    u16 dpad;
    if (w->place_action_flags & place_action_flags::CageWall)  // on the cage wall
        walk = walk_move(A_CUR_SLOT, g_cur_buttons);
    else
        // ? the original also passes a3 = the word at 0x80158920 (context block +0x30), which walk_step does not read
        walk = walk_step(A_CUR_SLOT, g_cur_buttons, 0);
    if (w->state != state::Standing)  // the walk changed the state
        return;
    dpad = (u16)walk;
    w->wall_dirs = walk;  // ? No Mercy's wall_dirs
    if (dpad) {
        if ((u8)input_apron_dpad(w, g_cur_buttons, g_cur_pressed, dpad, 1))  // the fifth (stack) argument: the state, 1
            return;
        if ((u8)input_climb_turnbuckle(A_CUR_SLOT, dpad))
            return;
        if ((u8)input_apron_moves(A_CUR_SLOT, dpad))
            return;
        if ((u8)input_c_up(A_CUR_SLOT, dpad))
            return;
        if ((u8)cage_shake_check(A_CUR_SLOT, dpad))
            return;
    }
    if ((u16)(walk >> 16)) {
        if ((u8)input_weapon_grab(A_CUR_SLOT, (u16)(walk >> 16)))
            return;
    }
    if (g_cur_wrestler->place_action_flags & place_action_flags::CageWall) {  // on the cage wall
        if ((u8)input_a(A_CUR_SLOT))
            return;
        if ((u8)input_b(A_CUR_SLOT))
            return;
        if ((u8)input_r(A_CUR_SLOT))
            return;
    } else {
        if ((u8)input_run(A_CUR_SLOT))
            return;
        if ((u8)input_r(A_CUR_SLOT))
            return;
        if ((u8)input_a(A_CUR_SLOT))
            return;
        if ((u8)input_b(A_CUR_SLOT))
            return;
        if ((u8)input_l(A_CUR_SLOT))
            return;
        if ((u8)input_c_left_held(A_CUR_SLOT))
            return;
        if ((u8)input_tag(A_CUR_SLOT))
            return;
    }
    input_stick(A_CUR_SLOT);
    return;

off_apron:
    w->dir = w->ring_zone;  // ? lhu +0x68 -> sh +0x6A (No Mercy stores zone_info here)
    wrestler_set_state_now(w, state::DropDown);
}

// N64 0x800EF418: on the apron dodging back while holding the ropes (5742), then standing.
// No Mercy: state_09_apron_dodge (0x800E638C). No difference found (animation 5742, No Mercy's 11876).
void state_09_apron_dodge() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    tag_reach_flags_update(g_cur_wrestler);
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        wrestler_set_anim(g_cur_wrestler, 5742, 2);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
    } else if (step == 1) {
        if (w->anim_frames_left <= 0)
            wrestler_set_state_now(g_cur_wrestler, state::Standing);
    }
}

// N64 0x800EF684: taunts, the apron wait and the post-match pose.
// No Mercy: state_1B_taunt (0x800E67F0). Many differences:
// - No call_flags / d-pad-side branch and no weapon branch; after the match weapon_release (No Mercy
//   weapon_release).
// - The crouch (step 7) is not taken with role_flags 0x01.
// - spirit_update(w, 5) is replaced by meter_flags 0x02 (cleared, 0x04 set).
// - With role_flags 0x01 off the apron a generic move 80 and animation 6461 + attribute / meter_flags bits.
// - stats_slot_count calls; no scratch_flags 0x04 / aux_timer / move_record_id bookkeeping and no
//   animation + 1 second part.
// - Step 1 ends with apply_damage, taunt_stir_check(w, o), taunt_finisher_upgrade and apron_line_snap
//   (state 1 with 5684, or state 1 at once).
// - Step 3 ends on move_event(ctx, 0), which itself sets state 0x33 (before the damage and taunt_stir_check).
// - The post-match countdown has no scratch_flags test; the crouch is 5999 with place_action_flags 0x01.
// This game, by step:
// - Step 0: misc_flags 0x80 off; the stick angle kept per slot (0x801588E0) as a side; after the match
//   step 4 (0x8016ED2A 0x20); off the apron (ring or floor), stick down: step 7; else the taunt move and its
//   animation (speed 3), stats_slot_count 0, step 1.
// - Step 1: pose_flags 0x800 on the apron; a stick swing of 1537+ in the first 7 frames switches the move;
//   the inputs (apron_line_snap after run / R / B / L / C-left); the slide and bounds; at its end the
//   exchange and back to standing.
// - Steps 2 / 3: move 231 (speed 1); its inputs, slide and bounds; on the move's event the exchange.
// - Steps 4-6: the post-match pose (move 235); count_timer 30 sets frame bit 0x04 for the winner; at its
//   end a 195 - length (or 15) countdown with anim_pick 7; at 0 with frame bit 0x100 the replay.
// - Steps 7 / 8: 5999 (place_action_flags 0x01), then step 2.
void state_1B_taunt() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    s32 move;  // s2
    s32 anim;  // s1
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0: {
        w->misc_flags &= (u16)~misc_flags::TauntDone;
        s32 angle = vec_xz_angle((f32)g_cur_stick_x, (f32)g_cur_stick_y);
        mem_w32(0x801588E0 + 4 * (s32)g_cur_slot, (u32)angle);  // the stick angle at the start, per slot (No Mercy 0x801590C0)
        s32 side = angle_to_side(mem_s32(0x801588E0 + 4 * (s32)g_cur_slot));
        if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) {  // the match is over
            weapon_release(w);  // No Mercy weapon_release
            w->state_step = 4;
            mem_w8((A_MATCH_FLAGS + 0x1), (u8)(mem_u8((A_MATCH_FLAGS + 0x1)) | match_flags1::PostMatchPose));  // No Mercy match_flags1 PostMatchPose
            return;
        }
        if (!(w->place_action_flags & place_action_flags::OnApron) && !(w->role_flags & role_flags::RingsideAlly) && (s16)side == ring_side::Near) {
            w->state_step = 7;  // the crouch
            return;
        }
        u8 mode_flags = w->meter_flags;
        if (mode_flags & meter_flags::Special) {
            w->meter_flags = (u8)((mode_flags & (u8)~meter_flags::Special) | meter_flags::FinisherMode);
            w->scratch_flags |= 0x3;
            if (w->place_action_flags & place_action_flags::OnApron)
                wrestler_start_move(w, g_cur_slot, 234);
            else
                wrestler_start_move(w, g_cur_slot, 230);
            anim = move_anim_id(w, 0);
            wrestler_set_anim(w, (s16)anim, 3);
            stats_slot_count(w, 63);
            taunt_hold_opponent(A_CUR_SLOT);  // the context block at 0x801588F0
            o->down_count = 0;
            w->state_step = (s16)(w->state_step + 1);
            return;
        }
        move = 0;  // unset in the original on the role_flags 0x01 path; read only when role_flags 0x01 is clear on the
                   // re-read, and wrestler_set_generic_move (the only call between) does not write +0x50, so never read there
        if (mode_flags & meter_flags::FinisherMode) {  // finisher mode
            move = (w->place_action_flags & place_action_flags::OnApron) ? 234 : 230;
            wrestler_start_move(w, g_cur_slot, (s16)move);
            anim = move_anim_id(w, 0);
        } else if (w->role_flags & role_flags::RingsideAlly) {
            if (w->place_action_flags & place_action_flags::OnApron) {
                wrestler_start_move(w, g_cur_slot, 234);
                anim = move_anim_id(w, 0);
            } else {
                // The attribute record's +0x30 bit 0x200, the partner's meter_flags 0x20 (unless its opponent's
                // meter_flags 0x20 is set too) pick one of 6461-6464.
                Wrestler *partner = g_cur_partner;
                anim = (s32)((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) >> 8) & 0x2);
                if (partner->meter_flags & meter_flags::HitFlash)
                    anim |= 0x1;
                s8 partner_opp_slot = partner->opponent;
                if ((u32)partner_opp_slot >= 4) WM_UNDECOMPILED("state_1B_taunt: partner's opponent slot out of range");  // the original does not check
                if (g_wrestlers[partner_opp_slot].meter_flags & meter_flags::HitFlash)
                    anim &= 0x2;
                anim += 6461;
                wrestler_set_generic_move(w, 80);  // generic move 80
            }
        } else {
            if (w->place_action_flags & place_action_flags::OnApron)
                move = 234;
            else if ((s16)side == ring_side::Right)
                move = 229;
            else if ((s16)side == ring_side::Left)
                move = 228;
            else
                move = 227;
            wrestler_start_move(w, g_cur_slot, (s16)move);
            anim = move_anim_id(w, 0);
        }
        if (!(w->place_action_flags & place_action_flags::OnApron)) {
            // A tag partner taunting the same move within 10 frames: a double taunt.
            Wrestler *partner = g_cur_partner;
            if (w->slot != partner->slot && !(partner->role_flags & role_flags::RingsideAlly) && partner->state == state::Taunt &&
                partner->anim_frame < 10) {
                if (w->role_flags & role_flags::RingsideAlly) {
                    wrestler_start_move(w, w->slot, 227);
                    anim = move_anim_id(w, 0);
                } else if (partner->move_num == (s16)move) {
                    wrestler_start_move(w, w->partner, partner->move_num);
                    anim = move_anim_id(w, 0);
                }
            }
        }
        wrestler_set_anim(w, (s16)anim, 3);
        stats_slot_count(w, 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
        if (w->place_action_flags & place_action_flags::OnApron)
            w->pose_flags |= pose_flags::ApronLine;
        if (!(o->role_flags & role_flags::RingsideAlly) && !(w->scratch_flags & 0x1) && !(w->place_action_flags & place_action_flags::OnApron) && w->anim_frame < 7 &&
            (s16)g_cur_stick_pushed != 0) {
            // Swinging the stick away from where the taunt started switches the taunt.
            s32 angle = vec_xz_angle((f32)g_cur_stick_x, (f32)g_cur_stick_y);
            if (abs_i(angle_diff(mem_s32(0x801588E0 + 4 * (s32)g_cur_slot), angle)) >= 1537) {
                if (o->meter_flags & meter_flags::FinisherMode) {
                    move = 230;
                } else {
                    s32 roll = rand_pool_next() & 3;
                    move = roll;
                    if (roll == 3)
                        move = 4;
                    move += 227;
                }
                wrestler_start_move(w, o->slot, (s16)move);
                wrestler_set_anim(w, move_anim_id(w, 0), 3);
                w->scratch_flags |= 0x1;
            }
        }
        if ((u8)input_run(A_CUR_SLOT) || (u8)input_r(A_CUR_SLOT)) {
            apron_line_snap(w);  // No Mercy apron_line_snap
            return;
        }
        if ((u8)input_a(A_CUR_SLOT))
            return;
        if ((u8)input_b(A_CUR_SLOT) || (u8)input_l(A_CUR_SLOT) || (u8)input_c_left_held(A_CUR_SLOT)) {
            apron_line_snap(w);  // No Mercy apron_line_snap
            return;
        }
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        w->misc_flags |= misc_flags::TauntDone;
        if (!(w->place_action_flags & place_action_flags::OnFloor) || (o->place_action_flags & place_action_flags::OnFloor))  // not from the floor at an opponent off it
            apply_damage(w, w, o);
        taunt_stir_check(w, o);
        anim_end_apply(w);
        if (!(w->scratch_flags & 0x2))
            taunt_finisher_upgrade(A_CUR_SLOT);
        if ((u8)apron_line_snap(w)) {
            wrestler_set_state(w, state::Standing);
            wrestler_set_anim(w, 5684, 2);
        } else {
            wrestler_set_state_now(w, state::Standing);
        }
        stats_count_landed(w);
        return;
    case 2: {
        wrestler_start_move(w, g_cur_slot, 231);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        stats_slot_count(w, 0);
        u8 mode_flags = w->meter_flags;
        if (mode_flags & meter_flags::Special) {
            w->meter_flags = (u8)((mode_flags & (u8)~meter_flags::Special) | meter_flags::FinisherMode);
            w->scratch_flags |= 0x3;
            taunt_hold_opponent(A_CUR_SLOT);  // the context block at 0x801588F0
        }
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 3:
        if ((u8)input_run(A_CUR_SLOT))
            return;
        if ((g_cur_pressed & btn::R) && (u8)input_r(A_CUR_SLOT))
            return;
        if ((u8)input_a(A_CUR_SLOT))
            return;
        if ((u8)input_b(A_CUR_SLOT))
            return;
        if ((u8)input_l(A_CUR_SLOT))
            return;
        if ((u8)input_c_left_held(A_CUR_SLOT))
            return;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (!(u8)move_event(A_CUR_SLOT, 0))
            return;
        w->misc_flags |= misc_flags::TauntDone;
        if (!(w->place_action_flags & place_action_flags::OnFloor) || (o->place_action_flags & place_action_flags::OnFloor))  // not from the floor at an opponent off it
            apply_damage(w, w, o);
        stats_count_landed(w);
        taunt_stir_check(w, o);
        return;
    case 4:
        wrestler_start_move(w, w->slot, 235);  // the post-match pose
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->count_timer = 0;
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 5: {
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer == 30 && w->slot == mem_s8(A_FALL_WINNER))
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | frame_bits::RecordStopped);  // frame bits (No Mercy g_frame_bits RecordStopped)
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        u8 length = w->anim_player[4];  // ? No Mercy's anim_player[4] (the animation's length)
        s32 countdown = (length < 181) ? 195 - length : 15;
        w->count_timer = (u16)countdown;
        if (w->slot == mem_s8(A_FALL_WINNER))
            mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) | frame_bits::RecordStopped);  // frame bits (No Mercy RecordStopped)
        anim_end_apply(w);
        wrestler_set_anim(w, anim_pick(A_CUR_SLOT, 7, 0), 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 6:
        w->count_timer = (u16)(w->count_timer - 1);
        if (w->count_timer == 0 && w->slot == mem_s8(A_FALL_WINNER)) {
            u32 frame_word = mem_u32(A_FRAME_BITS);  // frame bits
            if (frame_word & frame_bits::EndReplay) {  // No Mercy EndReplay
                mem_w32(A_FRAME_BITS, frame_word | frame_bits::ReplayRequest);  // No Mercy ReplayRequest
                mem_w8((A_MATCH_FLAGS + 0x1), (u8)(mem_u8((A_MATCH_FLAGS + 0x1)) & (u8)~match_flags1::PostMatchPose));  // No Mercy match_flags1 PostMatchPose off
            }
        }
        if ((s16)w->count_timer < -29)
            w->count_timer = (u16)-30;
        return;
    case 7:
        w->place_action_flags |= place_action_flags::Busy;
        wrestler_set_anim(w, 5999, 3);  // the crouch
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 8:
        w->place_action_flags |= place_action_flags::Busy;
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

// N64 0x800F0138: a taunt on the corner: move 232 and its animation, the slide into place, stats_slot_count
// and stats_count_landed; at the move's event (0x2000) misc_flags 0x80.
// No Mercy: state_1C_corner_taunt (0x800E7380).
// - place_action_flags 0x01 where No Mercy sets action_flags Busy.
// - stats_slot_count(w, 0) and stats_count_landed(w) where No Mercy has spirit_update(w, 5) and
//   taunt_hold_opponent(ctx).
// - move_event's event is 0x2000 (No Mercy 0), which makes move_event itself call apply_damage(w, w, o), in place
//   of No Mercy's hit_move_copy / spirit_exchange at the event.
void state_1C_corner_taunt() {
    g_cur_wrestler->place_action_flags |= place_action_flags::Busy;
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        w->misc_flags &= (u16)~misc_flags::TauntDone;
        wrestler_start_move(g_cur_wrestler, g_cur_wrestler->slot, 232);
        g_cur_wrestler->pose_flags &= (u16)~pose_flags::FaceDown;
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 2);
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        stats_slot_count(g_cur_wrestler, 0);
        stats_count_landed(g_cur_wrestler);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
    } else if (step != 1) {
        return;
    }
    pair_slide_step(g_cur_wrestler, nullptr);
    if ((u8)move_event(A_CUR_SLOT, 0x2000))
        g_cur_wrestler->misc_flags |= misc_flags::TauntDone;
}

// N64 0x800F3A08: state 0x79, dropping down off the apron: the handler only passes the context block
// (0x801588F0) to its worker state_79_drop_down_body.
// No Mercy: state_6E_drop_down (0x8011E748). No Mercy's handler is the worker itself; here the worker is
// state_79_drop_down_body (0x8012BEF4, below), taking the context block's address.
void state_79_drop_down() {
    state_79_drop_down_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3A28: state 0x7A, climbing onto the apron / into the ring: the handler only passes the
// context block (0x801588F0) to its worker state_7A_climb_onto_body.
// No Mercy: state_6F_climb_onto (0x8011EBC0). No Mercy's handler is the worker itself; here the worker is
// state_7A_climb_onto_body (0x8012C270, below), taking the context block's address.
void state_7A_climb_onto() {
    state_7A_climb_onto_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x80149F5C: A held from standing / the taunt. Returns 1 when it acted.
// No Mercy: input_a (0x8013E798).
// - No weapon branch (No Mercy's WeaponDrop with weapon_flags 0x01).
// - A successful input_stir is followed by weapon_release(self) (No Mercy weapon_release).
// - A new apron branch (place_action_flags 0x10 with attribute +0x30 bit 0x04) calls apron_strike_start(ctx).
// Steps:
// - Clears pose_flags 0x80.
// - On the cage wall (place_action_flags 0x80): A gives 185.
// - Else input_stir (then weapon_release).
// - Then with A held: from the taunt (27) pose_flags 0x80; on the apron with the attribute record's +0x30 bit 0x04
//   apron_strike_start; else the grapple attempt 83.
s32 input_a(u32 ctx) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C, buttons +0x1C
    g_cur_wrestler->pose_flags &= (u16)~pose_flags::FromTaunt;
    Wrestler *w = g_cur_wrestler;
    if ((w->place_action_flags & place_action_flags::CageWall) && (g_cur_buttons & btn::A)) {  // on the cage wall
        wrestler_set_state_now(w, state::CageTopDive);  // cage top attack
        return 1;
    }
    if ((u8)input_stir(w, g_cur_opponent, g_cur_buttons)) {
        weapon_release(g_cur_wrestler);  // No Mercy weapon_release
        return 1;
    }
    if (!(g_cur_buttons & btn::A))
        return 0;
    w = g_cur_wrestler;
    if (w->state == state::Taunt)
        w->pose_flags |= pose_flags::FromTaunt;
    w = g_cur_wrestler;
    if ((w->place_action_flags & place_action_flags::OnApron) && (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {  // on the apron, with the attribute bit
        apron_strike_start(ctx);
        return 1;
    }
    wrestler_set_state_now(g_cur_wrestler, state::GrappleAttempt);
    return 1;
}

// N64 0x800F7C68: a taunt over an opponent that is down (0x34) or dazed (0x35) adds the taunt's length (the
// anim player's frame count, +0x42C) to the opponent's escape time, so the taunt gives it no free time.
// Takes the context block's address (callers pass 0x801588F0).
// No Mercy: taunt_hold_opponent (0x800EDA98). No difference found (states 0x34 / 0x35 are No Mercy's
// 0x31 / 0x32; the frame count is a byte at +0x42C, No Mercy's anim_player[4]).
void taunt_hold_opponent(u32 ctx) {
    (void)ctx;
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    if ((u32)((u16)o->state - state::LyingDown) < 2)  // LyingDown, Dazed (lhu, then an unsigned compare)
        o->escape = (s16)(o->escape + g_cur_wrestler->anim_player[4]);  // ctx +0x08; +0x42C: anim frame count
}

// N64 0x800F6440: C-right: the nearest other wrestler (by wrestlers_by_distance's sorted list from point_120, no
// update_flags filter) that is neither w's partner (+0x41D) nor its opponent (+0x41B) becomes the opponent;
// returns 1 then, else 0.
// No Mercy: opponent_switch_nearest (0x800EC484), not paired by the group. The list is built by the
// separate 0x800F5854 (No Mercy builds it inline); the HUD call is nullsub_hud_a (does nothing).
s32 opponent_switch_nearest(Wrestler *w, u16 pressed) {
    if (!(pressed & btn::CRight))
        return 0;
    NearbyEntry list[4];  // sp+16
    wrestlers_by_distance(w, &w->point_120, list, 0);
    for (s16 i = 0; i < 4; i++) {
        NearbyEntry *entry = &list[i];
        if (entry->slot == w->partner)
            entry->slot = -1;
        if (entry->slot == w->opponent)
            entry->slot = -1;
    }
    for (s16 i = 0; i < 4; i++) {
        s8 slot = list[i].slot;
        if (slot != -1) {
            w->opponent = slot;
            nullsub_hud_a();  // a0 = w->slot, a1 = the new opponent; does nothing (No Mercy's HUD call)
            return 1;
        }
    }
    return 0;
}

// N64 0x800F7AC0: with pose_flags 0x800, moves the wrestler to the x, z of +0xAC and then to 265 units out along
// the side its ring zone (+0x68) names (0: +z, 1: +x, 2: -z, 3: -x; any other zone keeps the point) and returns
// 1; else returns 0.
// No Mercy: apron_line_snap (0x800ED924).
s32 apron_line_snap(Wrestler *w) {
    if (!(w->pose_flags & pose_flags::ApronLine))
        return 0;
    w->pos.x = w->point_120.x;
    w->pos.z = w->point_120.z;
    switch (w->ring_zone) {
    case ring_side::Far: w->pos.z = 265.0f; break;
    case ring_side::Right: w->pos.x = 265.0f; break;
    case ring_side::Near: w->pos.z = -265.0f; break;
    case ring_side::Left: w->pos.x = -265.0f; break;
    }
    return 1;
}

// N64 0x800F8310: in a match of type 0x20000 with the wrestler in the ring (place_action_flags 0x08), starts state 171
// on a press:
// - `dpad` is the sides the bounds pushed him off (state_01_standing passes walk_step's result), as d-pad bits.
// - C-right (pressed 0x0001): faces the side dpad_ring_side picks from those sides.
// - A or B (0xC000): when the opponent is on the cage wall (place_action_flags 0x80) and either over 100 away or more
//   than 350 high, he must be against the wall of the opponent's ring zone with the d-pad held toward it; faces that
//   zone.
// - Returns 1 when it started the state.
// No Mercy: cage_shake_check (0x800EEC9C).
s32 cage_shake_check(u32 ctx, u16 dpad) {
    if (!(g_match_type & match_type::Cage))
        return 0;
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(w->place_action_flags & place_action_flags::InRing))
        return 0;
    u16 pressed = g_cur_pressed;  // ctx +0x1E
    if (pressed & btn::CRight) {
        s16 side = dpad_ring_side(w, (u16)(dpad & 0xFFFF));
        g_cur_wrestler->dir = side;
    } else {
        if (!(pressed & (btn::A | btn::B)))
            return 0;
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        if (!(o->place_action_flags & place_action_flags::CageWall))
            return 0;
        // ctx +0x30: the distance to the opponent
        if (!(100.0 < (f64)mem_f32(ctx + 0x30))) {
            if (!(350.0 < (f64)o->pos.y))
                return 0;
        }
        s16 zone = o->ring_zone;
        // 0x8014E630: the side d-pad bits by ring zone (u16)
        u16 bits = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)zone);
        if (!(g_cur_buttons & (bits & dpad)))  // ctx +0x1C
            return 0;
        w->dir = zone;
    }
    wrestler_set_state_now(g_cur_wrestler, state::CageShake);
    return 1;
}

// N64 0x8012BEF4: the worker of state 0x79 (drop down off the apron), given the context block (0x801588F0).
// - Always: place_action_flags 0x100 unless place_action_flags has 0x80.
// - Step 0: on the apron (place_action_flags 0x10): animation 5961, dir = ring_zone, straight to step 3. Otherwise
//   scratch_flags 0x01 for one who may go out (end_flags 0x01, may_leave_ring, or role_flags 0x03 when illegal_check
//   gives 0: not allowed in the ring),
//   weapon_release for the rest; animation 6481 with place_action_flags bits reset to 0x80 in match type 0x20000, else
//   anim_pick; placed against the opponent, on into step 1.
// - Step 1: place_action_flags 0x01, slide; when done: to step 3 if place_action_flags 0x80; animation 6242 to step 3
//   with weapon_flags 0x01 and scratch_flags 0x01; otherwise out through the ropes by attrs +0x30 and health (5948,
//   5962, 5942 / 5945), to step 2.
// - Step 2: hold in bounds (2.0); when the animation ends, the next animation (+1 or +2) mode 0.
// - Step 3: hold in bounds (2.0), the move's events; at the end with place_action_flags 0x80, spirit -10.
// No Mercy: state_6E_drop_down (0x8011E748).
void state_79_drop_down_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if (!(w->place_action_flags & place_action_flags::CageWall))
        w->place_action_flags |= place_action_flags::BetweenPlaces;
    w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if (w->place_action_flags & place_action_flags::OnApron) {
            wrestler_set_anim(w, 5961, 2);
            g_cur_wrestler->dir = g_cur_wrestler->ring_zone;
            g_cur_wrestler->state_step = 3;
            return;
        }
        if ((w->end_flags & end_flags::Out) || (u8)may_leave_ring(w)) {
            g_cur_wrestler->scratch_flags |= 0x1;
        } else if (!(u8)illegal_check(g_cur_wrestler) && (g_cur_wrestler->role_flags & (role_flags::RingsideAlly | role_flags::RunIn))) {
            g_cur_wrestler->scratch_flags |= 0x1;
        } else {
            weapon_release(g_cur_wrestler);
        }
        s32 anim = 6481;
        if (g_match_type & match_type::Cage) {
            g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::AnyPlace;
            g_cur_wrestler->place_action_flags |= place_action_flags::CageWall;
        } else {
            anim = anim_pick(ctx, 1, 0);
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent, 0);  // ctx +0x0C
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 1: {
        g_cur_wrestler->place_action_flags |= place_action_flags::Busy;
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        w = g_cur_wrestler;
        if (w->place_action_flags & place_action_flags::CageWall) {
            w->state_step = 3;
            return;
        }
        if ((w->weapon_flags & weapon_flags::HoldingWeapon) && (w->scratch_flags & 0x1)) {
            wrestler_set_anim(w, 6242, 2);
            g_cur_wrestler->state_step = 3;
            return;
        }
        w = g_cur_wrestler;
        u32 attr = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
        s32 anim;
        if (attr & trait::EntryOverTop) {
            anim = 5948;
        } else if (attr & trait::EntryWomen) {
            anim = 5962;
        } else {
            anim = 5942;
            if (!((s16)wrestler_health_eff(w) < 128) && (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & (trait::EntryJump | trait::EntryOverTop | trait::EntryLeapFrog)))
                anim = 5945;
            w = g_cur_wrestler;
        }
        wrestler_set_anim(w, (s16)anim, 2);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2: {
        apron_keep_in_bounds(ctx, 2.0f);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s32 anim_step;
        if (w->end_flags & end_flags::Out) {
            anim_step = 2;
        } else if ((u8)may_leave_ring(w) && (g_cur_buttons & btn::CUp)) {  // ctx +0x1C
            anim_step = 2;
        } else if ((u8)illegal_check(g_cur_wrestler)) {
            anim_step = 1;
        } else {
            anim_step = (g_cur_wrestler->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) ? 2 : 1;
        }
        w = g_cur_wrestler;
        wrestler_set_anim(w, (s16)((u16)w->anim_id + anim_step), 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        apron_keep_in_bounds(ctx, 2.0f);
        if ((u8)move_event(ctx, 0) && (g_cur_wrestler->place_action_flags & place_action_flags::CageWall))
            wrestler_add_spirit(g_cur_wrestler, -10);
        return;
    default:
        return;
    }
}

// N64 0x8012C270: the worker of state 0x7A (climb onto the apron or into the ring), given the context block
// (0x801588F0).
// - Step 0: from the apron (place_action_flags 0x10): place_action_flags 0x10 -> 0x08 and the climb-in animation by
//   attrs +0x30 (5957, 5960, 5955, or 5956 / 5958 / 5959 when healthy), to step 3. With place_action_flags 0x80: bits
//   reset to 0x08, animation 6483 mode 14, to step 3. Otherwise onto the apron (place_action_flags 0x20 -> 0x10),
//   weapon_release when illegal_check gives 0 (not allowed in the ring), anim_pick, placed, on into step 1.
// - Step 1: place_action_flags 0x01, slide; when done: animation 6241 to step 3 with weapon_flags 0x01 when
//   illegal_check allows him in the ring, otherwise 5965 (trait EntryWomen) or 5952, to step 2.
// - Step 2: hold in bounds (6.0); when the animation ends: the next animation (+1, or with C-up held and allowed
//   in the ring: +2, or -1 with attrs 0x8000, and place_action_flags 0x10 -> 0x08) mode 0.
// - Step 3: hold in bounds (6.0), the move's events.
// No Mercy: state_6F_climb_onto (0x8011EBC0).
void state_7A_climb_onto_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        u16 place = w->place_action_flags;
        if (place & place_action_flags::OnApron) {
            w->place_action_flags = (u16)(place & (u16)~place_action_flags::OnApron);
            g_cur_wrestler->place_action_flags |= place_action_flags::InRing;
            w = g_cur_wrestler;
            u32 attr = mem_u32(w->attrs + offsetof(WrestlerAttrs, traits));
            s32 anim = 0;  // ? s1 keeps the caller's value when none of 0x4000 / 0x10000 / 0x20000 is set on the
                           // second read (cannot happen while attrs +0x30 is unchanged across the call)
            if (attr & trait::EntryOverTop) {
                anim = 5957;
            } else {
                if (attr & trait::EntryWomen) {
                    anim = 5960;
                } else if (!(attr & (trait::EntryJump | trait::EntryOverTop | trait::EntryLeapFrog | trait::EntryFlipOver))) {
                    anim = 5955;
                } else if ((s16)wrestler_health_eff(w) < 128) {
                    anim = 5955;
                } else {
                    u32 attr_again = mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits));
                    if (attr_again & trait::EntryJump)
                        anim = 5956;
                    if (attr_again & trait::EntryLeapFrog)
                        anim = 5958;
                    if (attr_again & trait::EntryFlipOver)
                        anim = 5959;
                }
                w = g_cur_wrestler;
            }
            wrestler_set_anim(w, (s16)anim, 2);
            g_cur_wrestler->state_step = 3;
            return;
        }
        if (place & place_action_flags::CageWall) {
            w->place_action_flags = (u16)(place & (u16)~place_action_flags::AnyPlace);
            g_cur_wrestler->place_action_flags |= place_action_flags::InRing;
            wrestler_set_anim(g_cur_wrestler, 6483, 14);
            g_cur_wrestler->state_step = 3;
            return;
        }
        w->place_action_flags = (u16)(place & (u16)~place_action_flags::OnFloor);
        g_cur_wrestler->place_action_flags |= place_action_flags::OnApron;
        if (!(u8)illegal_check(g_cur_wrestler))
            weapon_release(g_cur_wrestler);
        s16 anim = anim_pick(ctx, 1, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 1: {
        g_cur_wrestler->place_action_flags |= place_action_flags::Busy;
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        w = g_cur_wrestler;
        if (w->weapon_flags & weapon_flags::HoldingWeapon) {
            if ((u8)illegal_check(w)) {
                wrestler_set_anim(g_cur_wrestler, 6241, 2);
                g_cur_wrestler->state_step = 3;
                return;
            }
            w = g_cur_wrestler;
        }
        // 0x174D with trait EntryWomen, else 0x1740 (the asm's -(bit) & 0x174D | 0x1740)
        u32 bit = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) >> 18) & 0x1;
        s32 anim = (s32)(((0u - bit) & 0x174D) | 0x1740);
        wrestler_set_anim(w, anim, 2);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2: {
        apron_keep_in_bounds(ctx, 6.0f);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s32 anim_step = 1;
        if (g_cur_buttons & btn::CUp) {  // ctx +0x1C
            if ((u8)illegal_check(w)) {
                g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::OnApron;
                g_cur_wrestler->place_action_flags |= place_action_flags::InRing;
                anim_step = (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & trait::EntryOverTop) ? -1 : 2;  // (0 - (bit != 0)) | 2
            }
        }
        w = g_cur_wrestler;
        wrestler_set_anim(w, (s16)((u16)w->anim_id + anim_step), 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        apron_keep_in_bounds(ctx, 6.0f);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80139CCC: the first ring corner (0..3, the (x, z) f32 pairs at 0x8014E5B0) within reach of a point
// (vec_xz_within), or -1.
// - The point is w's point_120 when point is null.
// - The reach by mode: 0 -> 31 x sqrt 2, 1 -> 40 x sqrt 2, 2 -> 52 x sqrt 2, 3 -> 70 x sqrt 2.
// No Mercy: nearest_corner (0x8012BE50).
s32 nearest_corner(Wrestler *w, Vec3 *point, s32 mode) {
    f32 reach;
    switch ((s16)mode) {
    case 0: reach = 43.84062194824219f; break;  // 0x422F5CCC
    case 1: reach = 56.56854248046875f; break;  // 0x42624630
    case 2: reach = 73.53910827636719f; break;  // 0x42931406
    case 3: reach = 98.99494934082031f; break;  // 0x42C5FD6A
    default:
        // ? the original goes on with f20 (the caller's value) unset
        WM_UNDECOMPILED("mode outside 0-3: the reach register is left unset");
        reach = 0.0f;
        break;
    }
    // sp+16: a 16-byte copy of the point (point_120 plus the word at +0xB8, or 16 bytes from point); only the
    // first 12 reach vec_xz_within, so the fourth word is not copied here.
    Vec3 target;
    if (point == nullptr)
        target = w->point_120;
    else
        target = *point;
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+32
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i);  // the ring corners, (x, z) f32 pairs
        corner.y = 0.0f;  // ? the original leaves sp+36 unwritten; vec_xz_within reads x and z only
        corner.z = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i + 4u);
        if ((s8)vec_xz_within(&corner, &target, reach, nullptr) != 0)
            return i;
    }
    return -1;
}

// N64 0x8014904C: the apron / cage-wall d-pad walk input (1 when it started state 2).
// Close to No Mercy's input_apron_dpad (0x8013D8BC), which the group does not pair: the hold counter is a
// per-slot s16 table here (No Mercy w->apron_hold), not cleared off the apron, after a failed may_act_b or
// when it fires; a taken corner falls through to the cage-wall check; and a new cage-wall branch.
// - Mode 0: only clears the slot's hold counter (0x80166D80).
// - `dpad` is the sides the bounds pushed him off (walk_step / walk_move), as d-pad bits, not the pad.
// - Mode 1, on the apron (place_action_flags 0x10): pushed off a side along the apron (side_input_check 1 / 2) with the
//   d-pad held that way for 9 frames, with may_act_b: the corner is ring_zone (one back, mod 4, for 1, which sets
//   pose_flags 0x04); unless someone present (+0x02 != -1) is in state 2 at that corner, dir = the corner and state 2
//   (apron corner walk). Not pushed off along it, or not held: the counter cleared.
// - Mode 1, on the cage wall (place_action_flags 0x80) with C-up / C-right pressed: two tables by ring_zone (0x8014F230
//   / 0x8014F240, a mask for `dpad` and one for the buttons held each) give +1 / -1; pose_flags 0x04 set for +1,
//   cleared otherwise; dir = (ring_zone + it) & 3; when cage_wall_corner_clear says so, state 2.
// No Mercy: input_apron_dpad (0x8013D8BC).
s32 input_apron_dpad(Wrestler *w, s32 held_arg, s32 pressed_arg, s32 dpad_arg, s32 mode_arg) {
    const u16 held = (u16)held_arg;        // the buttons held (a1)
    const u16 pressed = (u16)pressed_arg;  // the buttons pressed (a2)
    const u16 dpad = (u16)dpad_arg;        // the sides the bounds pushed him off, as d-pad bits (a3)
    const s16 mode = (s16)mode_arg;        // the fifth (stack) argument, read as its low half
    const u8 slot = (u8)w->slot;
    const u32 hold = 0x80166D80 + 2 * (s32)(s8)slot;  // s16[4]: frames the d-pad has been held along the apron
    if (mode == 0) {
        mem_w16(hold, 0);
        return 0;
    }
    if (mode != 1)
        return 0;
    if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
        s32 along_word = side_input_check(w, dpad);  // No Mercy side_input_check
        s16 along = (s16)along_word;
        if (along == 0 || (u16)(held & dpad) == 0) {
            mem_w16(hold, 0);
            goto cage_wall;
        }
        if (!(u8)may_act_b(w, dpad))
            goto cage_wall;
        mem_w16(hold, (u16)(mem_u16(hold) + 1));
        if (mem_s16(hold) < 9)
            goto cage_wall;
        u16 corner = (u16)w->ring_zone;  // lhu +0x68
        if (along == 1)  // the asm compares with the mode register, 1 here
            corner = (u16)((corner - 1) & 3);
        s16 i;
        for (i = 0; i < 4; i++) {
            Wrestler *o = &g_wrestlers[i];
            // +0x02: ? present (No Mercy roster_id, -1 for an empty slot)
            if (o->roster_id != -1 && o->state == state::ApronCornerWalk && o->dir == (s16)corner)  // 2: apron corner walk
                break;
        }
        if (i < 4)
            goto cage_wall;  // someone walks to that corner already
        w->pose_flags &= (u16)~pose_flags::CounterClockwise;
        if ((s16)along_word == 1)
            w->pose_flags |= pose_flags::CounterClockwise;  // the other way round (No Mercy pose_flags CounterClockwise)
        w->dir = (s16)corner;
        wrestler_set_state_now(w, state::ApronCornerWalk);  // apron corner walk (No Mercy wrestler_set_state_now)
        return 1;
    }
cage_wall:
    if (!(w->place_action_flags & place_action_flags::CageWall))  // on the cage wall
        return 0;
    if (!(pressed & (btn::CUp | btn::CRight)))  // C-up or C-right
        return 0;
    {
        u32 row = 4 * (s32)w->ring_zone;  // lh +0x68
        s32 step = 0;
        if (mem_u16(0x8014F230 + row) & dpad)
            step = (mem_u16(0x8014F232 + row) & held) != 0;
        if (mem_u16(0x8014F240 + row) & dpad) {
            if (mem_u16(0x8014F242 + row) & held)
                step = step - 1;
        }
        if ((s16)step == 0)
            return 0;
        if ((s16)step == 1)
            w->pose_flags |= pose_flags::CounterClockwise;
        else
            w->pose_flags &= (u16)~pose_flags::CounterClockwise;
        w->dir = (s16)(((u16)w->ring_zone + step) & 3);  // lhu +0x68
        if (!(u8)cage_wall_corner_clear(w))
            return 0;
        wrestler_set_state_now(w, state::ApronCornerWalk);  // apron corner walk (No Mercy wrestler_set_state_now)
        return 1;
    }
}

// N64 0x801494FC: C-up with the d-pad: getting down, climbing onto the apron or up / down the cage wall (1
// when it acted). `dpad` is the sides the bounds pushed him off (walk_step / walk_move), masked with the buttons held.
// Resembles No Mercy's input_c_up (0x8013DA8C), which the group does not pair: tables by side instead of
// zone_info, no raised places / tables.
// - In the ring (place_action_flags 0x08) with C-up: the d-pad's 8-way direction (dpad_dir8) in 0x8014E66E against
//   the held d-pad; dir = dpad_to_side; the tag (tag_try_partner), else drop down (121).
// - On the apron (0x10): dir = ring_zone_of(point_120); with C-up and the side's d-pad (0x8014E638): in a
//   tag match the tag, else apron_partner_start (state 0x99, one illegal_check does not allow in the ring) or
//   partner_in_move (one it allows); then with illegal_check climb onto
//   (122). With the side's other d-pad (0x8014E630) and may_leave_ring: dir = dpad_ring_side, drop down (121).
// - On the floor (0x20) with C-up: dir = ring_zone_of(point_120); the side's d-pad (0x8014E638) with
//   illegal_check: climb onto (122).
// - On the cage wall (0x80): up (d-pad up, at the top: dpad 0x20) counts climb_counter; at once with C-up or at 21
//   frames: 181. Down (d-pad down, at the bottom: dpad 0x10) the same, then dir = ring_zone and climb onto (122).
// No Mercy: input_c_up (0x8013DA8C). Medium confidence.
s32 input_c_up(u32 ctx, u16 dpad) {
    (void)ctx;  // the context block at 0x801588F0: self +0x08, buttons +0x1C, pressed +0x1E
    Wrestler *w = g_cur_wrestler;
    if ((w->place_action_flags & place_action_flags::InRing) && (g_cur_pressed & btn::CUp)) {  // in the ring, C-up
        u16 held_dpad = (u16)(g_cur_buttons & dpad);
        s16 direction = (s16)dpad_dir8(dpad);  // dpad_dir8's d + 1 (0 none)
        // ? a u16 table read at 0x8014E66E + 2 x direction (perhaps 0x8014E670 indexed from 1)
        if (mem_u16(A_DPAD_BUTTONS + 2 * (s32)direction) & held_dpad) {
            g_cur_wrestler->dir = (s16)dpad_to_side(held_dpad);
            if ((u8)tag_try_partner(g_cur_wrestler, g_cur_buttons))  // the tag
                return 1;
            wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // drop down (No Mercy wrestler_set_state_now)
            return 1;
        }
    }
    w = g_cur_wrestler;
    if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
        g_cur_wrestler->dir = (s16)ring_zone_of(&w->point_120);
        if (g_cur_pressed & btn::CUp) {  // C-up
            w = g_cur_wrestler;
            if (mem_u16(A_SIDE_IN_DPAD + 2 * (s32)w->dir) & (u16)(g_cur_buttons & dpad)) {
                if (g_match_type & match_type::Tag) {  // tag
                    if ((u8)tag_try_partner(w, g_cur_buttons))  // a1 still holds the buttons
                        return 1;
                    if (!(u8)illegal_check(g_cur_wrestler)) {
                        if ((u8)apron_partner_start(g_cur_wrestler))
                            return 1;
                    } else {
                        partner_in_move(g_cur_wrestler);
                    }
                }
                if ((u8)illegal_check(g_cur_wrestler))
                    goto climb_onto;
                w = g_cur_wrestler;
            }
            if (mem_u16(A_SIDE_DPAD + 2 * (s32)w->dir) & (u16)(g_cur_buttons & dpad)) {
                if ((u8)may_leave_ring(w)) {
                    g_cur_wrestler->dir = dpad_ring_side(g_cur_wrestler, dpad);
                    wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // drop down
                    return 1;
                }
            }
        }
        w = g_cur_wrestler;
    }
    if ((w->place_action_flags & place_action_flags::OnFloor) && (g_cur_pressed & btn::CUp)) {  // on the floor, C-up
        g_cur_wrestler->dir = (s16)ring_zone_of(&w->point_120);
        w = g_cur_wrestler;
        if (mem_u16(A_SIDE_IN_DPAD + 2 * (s32)w->dir) & (u16)(g_cur_buttons & dpad)) {
            if ((u8)illegal_check(w))
                goto climb_onto;
        }
    }
    w = g_cur_wrestler;
    if (!(w->place_action_flags & place_action_flags::CageWall))  // on the cage wall
        return 0;
    if ((g_cur_buttons & btn::DUp) && (dpad & 0x20)) {
        w->climb_counter = (s16)(w->climb_counter + 1);
        if ((g_cur_pressed & btn::CUp) || !(g_cur_wrestler->climb_counter < 21)) {
            wrestler_set_state_now(g_cur_wrestler, state::CageTopClimbOver);  // 0xB5: ? on up the cage
            return 1;
        }
    }
    if (!(g_cur_buttons & btn::DDown))
        return 0;
    if (!(dpad & 0x10))
        return 0;
    g_cur_wrestler->climb_counter = (s16)(g_cur_wrestler->climb_counter + 1);
    if (!(g_cur_pressed & btn::CUp) && g_cur_wrestler->climb_counter < 21)
        return 0;
    w = g_cur_wrestler;
    w->dir = (s16)(u16)w->ring_zone;  // lhu +0x68 -> sh +0x6A
climb_onto:
    wrestler_set_state_now(g_cur_wrestler, state::ClimbOnto);  // climb onto (No Mercy wrestler_set_state_now)
    return 1;
}

// N64 0x8014A194: R held from standing: the block and its special cases (1 when it acted).
// Resembles No Mercy's input_r (0x8013E9C4), which the group does not pair.
// - On the cage wall: 179 (0xB3). On the apron: 9 (apron dodge).
// - At a downed opponent (place_action_flags 0x200 without 0x01) in the same place (0x28) that
//   body_in_reach finds within 100: the weapon dropped, the pick-up pair 59 / 60.
// - At one with frame_flags 0x01 (not 0x02), both in the ring, the context distance under 120: the weapon
//   dropped, the corner pull-down pair 61 / 62.
// - At one with frame_flags 0x08, both in the ring, under 120: the weapon dropped, the yank-down pair 67 / 68.
// - Else the weapon dropped and the block (79).
// No Mercy: input_r (0x8013E9C4).
s32 input_r(u32 ctx) {
    if (!(g_cur_buttons & btn::R))
        return 0;
    Wrestler *w = g_cur_wrestler;
    u16 place = w->place_action_flags;
    if (place & place_action_flags::CageWall) {  // on the cage wall
        wrestler_set_state_now(w, state::CageWallTurnToOpponent);  // 0xB3 (No Mercy wrestler_set_state_now)
        return 1;
    }
    if (place & place_action_flags::OnApron) {  // on the apron
        wrestler_set_state_now(w, state::ApronDodge);  // apron dodge
        return 1;
    }
    Wrestler *o = g_cur_opponent;
    u16 o_place = o->place_action_flags;
    if ((o_place & place_action_flags::Down) && !(o_place & place_action_flags::Busy) && (place & o_place & (place_action_flags::InRing | place_action_flags::OnFloor))) {  // down, not busy, same place
        if ((u8)body_in_reach(g_cur_wrestler, g_cur_opponent, 100.0f, nullptr, 0)) {
            weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
            wrestler_pair_set_state_move(g_cur_wrestler, state::PickUpDownedOpponentAttacker, g_cur_opponent, state::PickUpDownedOpponentDefender);  // pick-up pair (No Mercy wrestler_pair_set_state_move)
            return 1;
        }
    }
    o = g_cur_opponent;
    // ctx +0x30 (0x80158920): ? the distance to the opponent (No Mercy w->opp_distance)
    if ((o->frame_flags & frame_flags::CornerSlumped) && !(o->frame_flags & frame_flags::CornerSlumpRising) &&
        (g_cur_wrestler->place_action_flags & o->place_action_flags & place_action_flags::InRing) && (f64)mem_f32(ctx + 0x30) < 120.0) {
        weapon_release(g_cur_wrestler);
        wrestler_pair_set_state_move(g_cur_wrestler, state::CornerPullDownAttacker, g_cur_opponent, state::CornerPullDownDefender);  // corner pull-down pair
        return 1;
    }
    o = g_cur_opponent;
    if ((o->frame_flags & frame_flags::HeldUpsideDown) && (g_cur_wrestler->place_action_flags & o->place_action_flags & place_action_flags::InRing) &&
        (f64)mem_f32(ctx + 0x30) < 120.0) {
        weapon_release(g_cur_wrestler);
        wrestler_pair_set_state_move(g_cur_wrestler, state::YankDownAttacker, g_cur_opponent, state::YankDownDefender);  // yank-down pair
        return 1;
    }
    weapon_release(g_cur_wrestler);
    wrestler_set_state_now(g_cur_wrestler, state::Blocking);  // block
    return 1;
}

// N64 0x8014A7B8: the control stick pushed (the context block's +0x24): 1 when it acted.
// - The weapon is dropped first.
// - On the cage wall: 187 (0xBB).
// - With move_allowed(w, o, 102): the grapple attempt (83) at step 3 with grapple_flags = 0x400000.
// - Else the taunt (27).
// Resembles No Mercy's input_stick (0x8013F538), which the group does not pair:
// - the weapon dropped in every case;
// - the cage wall goes to 187 (No Mercy returns 0);
// - command 102 (No Mercy move 94 through move_allowed).
// No Mercy: input_stick (0x8013F538).
s32 input_stick(u32 ctx) {
    (void)ctx;  // the context block at 0x801588F0: self +0x08, opponent +0x0C, +0x24
    if ((s16)g_cur_stick_pushed == 0)  // lh +0x24
        return 0;
    weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
    Wrestler *w = g_cur_wrestler;
    if (w->place_action_flags & place_action_flags::CageWall) {  // on the cage wall
        wrestler_set_state_now(w, state::CageWallTaunt);  // 0xBB (No Mercy wrestler_set_state_now)
        return 1;
    }
    if ((u8)move_allowed(w, g_cur_opponent, 102)) {  // No Mercy move_allowed
        wrestler_set_state_now(g_cur_wrestler, state::GrappleAttempt);  // grapple attempt
        g_cur_wrestler->state_step = 3;
        g_cur_wrestler->grapple_flags = grapple_flags::FinisherCalled;  // the finisher grab at a whipped runner
        return 1;
    }
    wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // taunt
    return 1;
}

// N64 0x800F4698: states 0x9E and 0x9F (both table entries point here): the handler only passes the
// context block (0x801588F0) to its worker (0x8012D0D0, state_9E_through_ropes_out_of_ring_body; a step
// machine that starts animation 5725).
// No Mercy: state_9A_climb (0x8011FDE8). Medium confidence.
void state_9E_through_ropes_out_of_ring() {
    state_9E_through_ropes_out_of_ring_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F5854: lists the other loaded wrestlers by distance from `point`, nearest first: fills
// list[0..3] (slot -1 for unused entries) with each wrestler that is loaded, is not w, has a update_flags bit of
// `mask` (any wrestler when mask is 0) and is not airborne (pose_flags 0x40), with its angle and distance;
// then sorts the filled entries by distance (an exchange sort, ascending; ties can change order).
// - Every entry's slot set to -1.
// - The candidates, in slot order: vec_xz_offset(point, &other->point_120, rel); the slot, the angle (word 3)
//   and the distance (word 1).
// - For each i < count - 1, each j > i: entry j before entry i when its distance is smaller.
void wrestlers_by_distance(Wrestler *w, const Vec3 *point, NearbyEntry *list, u16 mask) {
    for (s16 i = 0; i < 4; i++)
        list[i].slot = -1;

    s16 count = 0;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // the roster id: no wrestler in this slot
            continue;
        if (i == w->slot)
            continue;
        if (mask != 0 && !(mask & other->update_flags))
            continue;
        if (other->pose_flags & pose_flags::Airborne)  // No Mercy's Airborne
            continue;
        f32 rel[4];  // sp+16: dx, distance, dz, then the angle as an s32
        vec_xz_offset(point, &other->point_120, rel);  // the return value is dropped
        NearbyEntry *entry = &list[count];
        entry->slot = (s8)i;
        entry->dist = rel[1];
        std::memcpy(&entry->angle, &rel[3], 4);  // lw sp+28
        count++;
    }

    for (s16 i = 0; i < count - 1; i++) {
        for (s16 j = i + 1; j < count; j++) {
            if (list[j].dist < list[i].dist) {  // c.lt.s
                NearbyEntry swap = list[i];
                list[i] = list[j];
                list[j] = swap;
            }
        }
    }
}

// N64 0x800F5FF8: the ring side (0 far, 1 right, 2 near, 3 left) for a d-pad word `held`. A straight
// direction gives its side (up 0, right 1, down 2, left 3). A diagonal gives its first side clockwise
// (up-right 0, down-right 1, down-left 2, up-left 3) when w's facing is within -512 .. +1536 of that side's
// angle (A_SIDE_ANGLES, by angle_diff), else the next side.
// - The side is register s1, never set on entry: a word that is not exactly one of the eight directions
//   (another button held with it) returns the caller's s1. Not translated: WM_UNDECOMPILED.
s16 dpad_ring_side(Wrestler *w, u16 held) {
    s32 side = 0;  // s1
    bool known = false;
    if ((s16)dpad_diagonal_quadrant(held) != ring_corner::None) {
        if (held == (btn::DUp | btn::DRight)) { side = ring_side::Far; known = true; }  // up-right
        if (held == (btn::DDown | btn::DRight)) { side = ring_side::Right; known = true; }  // down-right
        if (held == (btn::DDown | btn::DLeft)) { side = ring_side::Near; known = true; }  // down-left
        if (held == (btn::DUp | btn::DLeft)) { side = ring_side::Left; known = true; }  // up-left
        // ? Any other word keeps s1 as the caller left it (and-ed with -1); not translatable.
        if (!known) WM_UNDECOMPILED("dpad_ring_side: diagonal word with other buttons (caller's s1)");
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4 * (s32)(s16)side), w->facing);
        if ((u32)(diff + 512) < 2049)
            return (s16)side;
        side = (side + 1) & 3;
        return (s16)side;
    }
    if (held == btn::DUp) { side = ring_side::Far; known = true; }  // up
    if (held == btn::DRight) { side = ring_side::Right; known = true; }  // right
    if (held == btn::DDown) { side = ring_side::Near; known = true; }  // down
    if (held == btn::DLeft) { side = ring_side::Left; known = true; }  // left
    // ? Any other word (no d-pad, or other buttons with it) returns the caller's s1; not translatable.
    if (!known) WM_UNDECOMPILED("dpad_ring_side: word not a single d-pad direction (caller's s1)");
    return (s16)side;
}

// N64 0x8012D0D0: the worker of states 0x9E and 0x9F, given the context block (0x801588F0).
// - Step 0: with place_action_flags 0x08: to the apron (run_flags 0x4000): placed, place_action_flags 0x08 -> 0x10,
//   animation 5725 mode 2, to step 1 and stop; otherwise a turn of a sixth of the way to turn_step each frame,
//   place_action_flags 0x08 -> 0x30, animation 5723. Without place_action_flags 0x08: to the apron: placed,
//   place_action_flags 0x20 cleared, 0x10 set, animation 5726; otherwise the turn, place_action_flags 0x20 cleared,
//   0x18 set, animation 5724. Mode 3, on into step 1.
// - Step 1: place_action_flags 0x01; to the apron: slide, to step 2 when done; otherwise turn by turn_step until
//   aux_timer reaches 6, then step 2.
// - Step 2: hold in bounds (2.0), the move's events.
// No Mercy: state_9A_climb (0x8011FDE8). Medium confidence.
void state_9E_through_ropes_out_of_ring_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (w->place_action_flags & place_action_flags::InRing) {
            if (w->run_flags & run_flags::RunToApron) {
                pair_scripted_place(w, nullptr, 0);
                g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::InRing;
                g_cur_wrestler->place_action_flags |= place_action_flags::OnApron;
                wrestler_set_anim(g_cur_wrestler, 5725, 2);
                g_cur_wrestler->state_step++;
                return;
            }
            s32 diff = angle_diff(w->turn_step, w->facing);  // angle_diff
            g_cur_wrestler->turn_step = diff / 6;
            g_cur_wrestler->aux_timer = 0;
            g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::InRing;
            g_cur_wrestler->place_action_flags |= (place_action_flags::OnApron | place_action_flags::OnFloor);
            anim = 5723;
        } else if (w->run_flags & run_flags::RunToApron) {
            pair_scripted_place(w, nullptr, 0);
            g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::OnFloor;
            g_cur_wrestler->place_action_flags |= place_action_flags::OnApron;
            anim = 5726;
        } else {
            s32 diff = angle_diff(w->turn_step, w->facing);  // angle_diff
            g_cur_wrestler->turn_step = diff / 6;
            g_cur_wrestler->aux_timer = 0;
            g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::OnFloor;
            g_cur_wrestler->place_action_flags |= (place_action_flags::InRing | place_action_flags::OnApron);
            anim = 5724;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 1:
        g_cur_wrestler->place_action_flags |= place_action_flags::Busy;
        w = g_cur_wrestler;
        if (w->run_flags & run_flags::RunToApron) {
            if (!(u8)pair_slide_step(w, nullptr))
                return;
        } else {
            g_cur_wrestler->facing = angle_add(w->facing, w->turn_step);  // angle_add
            g_cur_wrestler->aux_timer++;
            if (g_cur_wrestler->aux_timer < 6)
                return;
        }
        g_cur_wrestler->state_step++;
        return;
    case 2:
        apron_keep_in_bounds(ctx, 2.0f);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012D498: keeps the current wrestler in bounds during the apron / ring-edge states, given the context
// block (0x801588F0) and a scale. The side mask is 3072 for an odd dir, else 768.
// - With place_action_flags 0x80 (on the cage wall): ring_zone = dir, pushed apart (768, 4.0) when the opponent also
//   has place_action_flags 0x80, kept in bounds (1.0, mask | 0x2000, 0) and +0x88 = mask & the result.
// - Otherwise: pushed apart (mask, 4.0) and kept in bounds with place_action_flags 0x08 set for the call (scale, mask,
//   0xFFFFE), location restored after.
void apron_keep_in_bounds(u32 ctx, f32 scale) {
    (void)ctx;  // read through the context globals: self +0x08, opponent +0x0C
    Wrestler *w = g_cur_wrestler;
    u16 dir = (u16)w->dir;
    u32 side_mask = (dir & 0x1) ? 3072 : 768;
    if (w->place_action_flags & place_action_flags::CageWall) {
        w->ring_zone = (s16)dir;
        if (g_cur_opponent->place_action_flags & place_action_flags::CageWall)
            wrestler_move_step_b(g_cur_wrestler, 768, 4.0f);
        u32 kept = keep_in_bounds_self(g_cur_wrestler, 1.0f, (s32)(side_mask | 0x2000), 0);
        g_cur_wrestler->wall_dirs = side_mask & kept;  // No Mercy's wall_dirs word
        return;
    }
    wrestler_move_step_b(w, side_mask, 4.0f);
    u16 saved_place = g_cur_wrestler->place_action_flags;
    g_cur_wrestler->place_action_flags = (u16)(saved_place | place_action_flags::InRing);
    keep_in_bounds_self(g_cur_wrestler, scale, (s32)side_mask, 0xFFFFE);
    g_cur_wrestler->place_action_flags = saved_place;
}

// N64 0x800EA2C0: does nothing (jr ra).
// No Mercy: nullsub_hud_a (0x800E144C).
void nullsub_hud_a() {}

}  // namespace wm2000
