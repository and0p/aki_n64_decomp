// wm_stand.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_stand.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F6124: after a taunt (state_1B_taunt calls it with the taunter and its opponent), an opponent
// in the same place may be sent back down.
// No Mercy: taunt_stir_check (0x800EC238); the group's pairing with apron_line_snap (0x800ED924) is wrong.
// - The flag bits No Mercy reads from location and flags80 are all in the one word +0x40 here.
// - The state change is wrestler_set_state_now inlined in the original (the same stores and the same call
//   to 0x8014904C); it is written here as the call.
// - The opponent must share the place (flags40 0x08 / 0x20), be down (0x200), not busy (0x01) and not
//   sitting (0x400); with chance 300 it goes into 0x34 (state_34_lying_down) at step 4, the stay-down path.
// - Returns nothing (v0 is left as it falls).
void taunt_stir_check(Wrestler *w, Wrestler *o) {
    if (!(w->flags40 & o->flags40 & (flags40::InRing | flags40::OnFloor)))
        return;
    u16 o_flags = o->flags40;
    if (!(o_flags & flags40::Busy) && (o_flags & flags40::Down) && !(o_flags & flags40::Sitting) && (u8)chance_check(300)) {
        // ? inlined in the original: state 52, step / state_counter / +0x420 / +0x0E 0,
        // input_apron_dpad(o, 0, 0, 0, 0), then flags88 &= ~1 | 0x11, flags8a &= ~0x20, flags8c &= ~0x10,
        // +0x4C &= ~1, flags40 |= 1: exactly what wrestler_set_state_now(o, 52) does.
        wrestler_set_state_now(o, state::LyingDown);
        o->state_step = 4;
    }
}

// N64 0x8012A740: adds `amount` to health (capped at health_max) and keeps the last hit for the hit flash.
// No Mercy: wrestler_add_health (0x8011CD60).
// - The remembered amount (No Mercy's finisher_heat +0xBE) and the hit-flash timer (+0xC0) are per-slot
//   s16 arrays here, not record fields.
// - The run-in bit tables are 0x8014E2E0 (armed bits) / 0x8014E2E4 (once-per-side bits under
//   g_match_type 0x1000).
// - Modes 0 / 1: adds to health; at 0 or below in a singles match (g_match_type 0x100) for slot 0 / 1 it
//   may arm that side's run-in. Mode 2 changes no health.
// - Modes 0 and 2: keep |amount| in the slot's word at 0x8016F080 and, on a loss, start the hit flash
//   (flags_ee 0x20, the slot's timer at 0x80158A60 = 30).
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
        // the slot's last amount (No Mercy's finisher_heat)
        mem_w16(A_LAST_HIT_AMOUNT + 2 * w->slot, (u16)abs_i(amount16));
        if (amount16 < 0) {
            w->flags_ee |= flags_ee::HitFlash;                       // hit flash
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
        amount = mem_u8(w->attrs + 4);
    } else {
        every = 60;
        amount = mem_u8(w->attrs + 3);
    }
    if (mem_s16(timer) < every)
        return;
    mem_w16(timer, 0);
    wrestler_add_health(w, (s8)amount, 1);
}

// N64 0x8012D5B0: whether the wrestler may be in play as an extra man.
// - Under g_match_type 0x10400: only the legal man (flags_e9 0x08).
// - In singles (0x100): counts the legal men on the floor (flags40 0x20) and the fresh run-ins
//   (flags_e9 0x02 with flags_f1 0x02); flags_e9 0x01 passes with the partner in a hold (partner_flags80
//   0x03) or any counted; a run-in (0x02) when fresh or likewise; the legal man always.
// - In tag matches (0x200): the legal man; one on the floor not running (state 3); else idle_check.
// No Mercy: illegal_check (0x801203D0). The first test passes the legal man only (No Mercy: guest
// referee or legal); otherwise the same shape with this game's masks.
s32 illegal_check(Wrestler *w) {
    u32 type = g_match_type;
    if (type & (match_type::Elimination | match_type::TripleThreat))
        return (w->flags_e9 & flags_e9::Legal) != 0;
    if (type & match_type::Singles) {
        s16 counted = 0;
        for (s16 i = 0; i < 4; i++) {
            Wrestler *o = &g_wrestlers[i];
            if (o->roster_id == -1)  // roster_id: empty slot
                continue;
            u8 role_flags = o->flags_e9;
            if (role_flags & flags_e9::Legal) {
                if (o->flags40 & flags40::OnFloor)
                    counted++;
            } else if (role_flags & flags_e9::RunIn) {
                if (o->flags_f1 & flags_f1::FreshRunIn)
                    counted++;
            }
        }
        if ((w->flags_e9 & flags_e9::RingsideAlly) && ((w->partner_flags80 & flags_58::InHold) != 0 || counted != 0))
            return 1;
        if (w->flags_e9 & flags_e9::RunIn) {
            if (w->flags_f1 & flags_f1::FreshRunIn)
                return 1;
            if ((w->partner_flags80 & flags_58::InHold) != 0 || counted != 0)
                return 1;
        }
        if (w->flags_e9 & flags_e9::Legal)
            return 1;
    }
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (w->flags_e9 & flags_e9::Legal)
        return 1;
    if ((w->flags40 & flags40::OnFloor) && w->state != state::Running)
        return 1;
    return (u8)idle_check(w) ? 1 : 0;
}

// N64 0x801431F0: 1 (may act) except in tag matches (g_match_type 0x200) without rule 0x40, for a man who
// is not legal (flags_e9 0x08) and whose partner is not in a hold (partner_flags80 0x03 without 0x20),
// when no legal man in play (roster_id set, end_flags 0x01 clear) is on the floor (flags40 0x20).
// No Mercy: wrestler_may_act (0x80137D90).
// - No arena test (No Mercy: only in the ring arenas).
// - The loop returns 1 for a legal man with flags40 0x20 set where No Mercy tests neither in the ring nor
//   on the apron.
s32 wrestler_may_act(Wrestler *w) {
    if (!(g_match_type & match_type::Tag))
        return 1;
    if (g_match_rules & match_rules::NoTag)
        return 1;
    if (w->flags_e9 & flags_e9::Legal)
        return 1;
    u8 partner_flags = w->partner_flags80;
    if ((partner_flags & flags_58::InHold) && !(partner_flags & flags_58::NoPartnerSave))
        return 1;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)  // roster_id: empty slot
            continue;
        if (o->end_flags & end_flags::Out)
            continue;
        if (!(o->flags_e9 & flags_e9::Legal))
            continue;
        if (o->flags40 & flags40::OnFloor)
            return 1;
    }
    return 0;
}

// N64 0x801432F4: the idle flags of a man who may not act.
// No Mercy: stand_flags_update (0x80137E74). The corner-zone table holds s16 pairs (No Mercy's s8).
// - Returns 0 (clearing idle_flags 0x05) when wrestler_may_act, or when on the apron (flags40 0x10,
//   act_flags 0x0E clear) in one of its side's two corner zones (s16 pairs at 0x8014EF60, by slot & 2).
// - Else sets idle_flags 0x01 and returns 0x02.
s32 stand_flags_update(Wrestler *w) {
    if ((u8)wrestler_may_act(w)) {
        w->idle_flags &= (u8)~(idle_flags::OutOfPlace | idle_flags::TaggedOut);
        return 0;
    }
    if (!(w->act_flags & (act_flags::Perched | act_flags::ClimbingDown | act_flags::Taunting)) && (w->flags40 & flags40::OnApron)) {
        u32 team_offset = ((u32)(u8)w->slot << 1) & 4;  // 4 bytes a side
        if (w->ring_zone == mem_s16(0x8014EF60 + team_offset) || w->ring_zone == mem_s16(0x8014EF62 + team_offset)) {
            w->idle_flags &= (u8)~(idle_flags::OutOfPlace | idle_flags::TaggedOut);
            return 0;
        }
    }
    u8 flags = (u8)(w->idle_flags | idle_flags::OutOfPlace);
    w->idle_flags = flags;
    return (flags & idle_flags::OutOfPlaceTooLong) != 0;
}

// N64 0x80143488: in tag matches (g_match_type 0x200, not rule 0x40) with a partner, sets idle_flags 0x08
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
        if (w->flags40 & flags40::OnApron)
            bits = idle_flags::TagReachSide;
        break;
    case state::Running:
        if ((w->flags40 & flags40::OnApron) && w->state_step < 4)
            bits = idle_flags::TagReachSide;
        break;
    case state::ApronDodge:
        bits = idle_flags::TagReachSide;
        break;
    case state::TurnbucklePerch:
        if (w->act_flags & (act_flags::Perched | act_flags::Taunting))
            bits = idle_flags::TagReachCorner;
        break;
    case state::Taunt:
        if (w->state_step == 1 && (w->flags40 & flags40::OnApron))
            bits = idle_flags::TagReachSide;
        break;
    case state::ApronPartnerWaiting:
        bits = w->state_step < 2 ? idle_flags::TagReachSide : idle_flags::TagReachCorner;
        break;
    default:
        break;
    }
    w->idle_flags = (u8)((w->idle_flags & (u8)~(idle_flags::TagReachSide | idle_flags::TagReachCorner)) | bits);
}

// N64 0x80146A48: the apron grapple / springboard move at `o` (0 for none) by w's traits (attrs +0x34).
// - At an opponent in a hold (+0x58 0x03): 274 for 0x47 / 0x48; for 0x4B-0x4E 273 when the move's record
//   (its own with +0x58 0x01, else its opponent's) has +0x1C 0x800000, else 274; 273 for 0x8A / 0x8B; for
//   0x8D 281 before step 3 in the ring (flags40 0x08); else 273.
// - Otherwise 275 when move_allowed allows it; else 274 at a downed one (flags40 0x200), 273 standing.
// - 273 needs traits 0x20000, 274 0x40000, 281 0x400000.
// No Mercy: apron_grapple_start (0x8013B884). Traits at attrs +0x34 (No Mercy +0x38), the move flag at
// record +0x1C (+0x20); otherwise the same with this game's numbers.
s32 apron_grapple_start(Wrestler *w, Wrestler *o) {
    s32 move_id = 273;
    u32 trait_needed = 0;
    if (o->flags_58 & flags_58::InHold) {  // in a hold (No Mercy's flags80 0xC0)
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
            if (o->flags_58 & flags_58::Holding) {  // holding
                move_rec = o->move;
            } else {
                s8 holder_slot = o->opponent;
                if ((u32)holder_slot >= 4) WM_UNDECOMPILED("apron_grapple_start: opponent slot out of range");  // the original does not check
                move_rec = g_wrestlers[holder_slot].move;
            }
            move_id = (mem_u32(move_rec + 0x1C) & 0x800000) ? 273 : 274;
            break;
        }
        case state::RearLiftAttacker:
        case state::RearLiftDefender:
            move_id = 273;
            break;
        case state::CarryDefender:
            if (o->state_step < 3 && (o->flags40 & flags40::InRing))
                move_id = 281;
            break;
        default:
            break;
        }
    } else {
        if ((u8)move_allowed(w, o, 275))
            return 275;
        move_id = (o->flags40 & flags40::Down) ? 274 : 273;
    }
    if (move_id == 273)
        trait_needed = 0x20000;
    if (move_id == 274)
        trait_needed = 0x40000;
    if (move_id == 281)
        trait_needed = 0x400000;
    return (mem_u32(w->attrs + 0x34) & trait_needed) ? move_id : 0;
}

// N64 0x80148E20: A on the apron (or in the ring at the ropes). `held` is the caller's d-pad word; the
// context block (0x801588F0) gives self (+0x08), the opponent (+0x0C), the buttons (+0x1C), pressed (+0x1E).
// - Unless rules 0x404: in the ring (flags40 0x08) at an opponent on the floor (0x20): dir from the d-pad
//   (dpad_ring_side), 0x7D (rope taunt), weapon_release.
// - Else unless rules 0x404, on the apron (0x10) at one on the floor with trait 0x8000, the buttons toward
//   the zone's side (0x8014E630 by ring_zone): 0x80 (apron dive).
// - On the apron at one in the ring (0x08) with `held` toward the ring (0x8014E638 by ring_zone), when w
//   may act: the move apron_grapple_start gives goes to move_num, and if not 0, 0x82.
// - Last, both in the ring, the opponent down (0x200), trait 0x2000, a straight d-pad: weapon_release, dir
//   from the d-pad, 0x7E (apron move: the slingshot).
// No Mercy: input_apron_moves (0x8013D630). Reorganised: no zone_info record (side tables by ring_zone
// instead), no facing test for a dive from a raised place, the rope taunt from inside the ring with the
// direction from the d-pad, move_num written even when apron_grapple_start gives 0, and wrestler_may_act
// tested before apron_grapple_start.
s32 input_apron_moves(u32 ctx, u16 held) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C, buttons +0x1C, pressed +0x1E
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    if (!(g_cur_pressed & btn::A))
        return 0;
    if (!(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop))) {
        if ((w->flags40 & flags40::InRing) && (o->flags40 & flags40::OnFloor)) {
            w->dir = dpad_ring_side(w, held);
            wrestler_set_state_now(w, state::RopeTaunt);
            weapon_release(w);
            return 1;
        }
        if (!(w->flags40 & flags40::OnApron))
            goto last;
        if ((o->flags40 & flags40::OnFloor) && (mem_u32(w->attrs + 0x34) & 0x8000) &&
            (mem_u16(A_SIDE_DPAD + 2 * w->ring_zone) & g_cur_buttons)) {
            wrestler_set_state_now(w, state::ApronDiveMove271);
            return 1;
        }
    }
    if (!(w->flags40 & flags40::OnApron))
        goto last;
    if (!(o->flags40 & flags40::InRing))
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
    if (!(w->flags40 & o->flags40 & flags40::InRing))
        return 0;
    if (!(o->flags40 & flags40::Down))
        return 0;
    if (!(mem_u32(w->attrs + 0x34) & 0x2000))
        return 0;
    if (!(g_cur_buttons & btn::DPad))
        return 0;
    if ((s16)dpad_diagonal_quadrant(g_cur_buttons) != -1)
        return 0;
    weapon_release(w);
    w->dir = dpad_ring_side(w, held);
    wrestler_set_state_now(w, state::ApronMove);
    return 1;
}

// N64 0x80149364: 1 when the wrestler may act (wrestler_may_act), or else when `held` has no bit toward
// its own team's side: ring zone 0 / 1 for slots 2 / 3 (0x200 / 0x400), 2 / 3 for slots 0 / 1 (0x100 /
// 0x800); other zones count as clear.
// No Mercy: may_act_b (0x8013D9FC). The d-pad word is the second argument here, not a record field
// (No Mercy's dpad_held).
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
        if (!(w->flags40 & o->flags40 & (flags40::InRing | flags40::OnFloor)))  // ring / floor
            continue;
        if (!(o->flags40 & flags40::Down))  // ? down
            continue;
        if ((s8)wrestler_probe_contact(w, &w->step_vec, -1) != o->slot)
            continue;
        f32 delta[4];  // dx, distance, dz, and the angle (an s32) at +0x0C
        vec_xz_offset(&g_cur_wrestler->point_120, &o->point_120, delta);
        s32 angle;
        std::memcpy(&angle, &delta[3], 4);
        if (abs_i(angle_diff(angle, g_cur_wrestler->turn_step)) < 910) {
            g_cur_wrestler->runner_slot = o->slot;
            wrestler_set_state_now(g_cur_wrestler, state::LeapfrogRunner);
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
// (in the ring, down) before the trait (attrs +0x34 bit 0x4000) and goes to 0x7F; the stay-down
// input goes to 0x1C only (no weapon variant) after 0x8014BC98; the apron path takes the walk bits
// as a parameter and climbs on 0x8014F258 by ring_zone.
// - In the ring: dir = nearest corner (0x80139CCC mode 1); none (-1): to the apron test.
//   - C-down pressed, the d-pad at the corner, corner free, a dive (climb_check): 0x0A, move_num.
//   - A pressed, the d-pad at the corner, the opponent in the ring and down, trait 0x4000, corner
//     free: weapon dropped, 0x7F.
//   - The stay-down input (in_byte), the d-pad at the corner, corner free, not flags_e9 0x01:
//     weapon dropped, 0x1C.
// - On the apron, C-down pressed with a dive and the buttons along it (walk bits & 0x8014F258 by
//   ring_zone): the corner ahead (ring_zone, or one back with flags8a 0x04 when 0x8013DCCC says 1),
//   when free: 0x0A, move_num.
s32 input_climb_turnbuckle(u32 ctx, u16 walk_bits) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C, buttons +0x1C, pressed +0x1E, in_byte +0x24
    s16 move = 0;
    if (g_cur_wrestler->flags40 & flags40::InRing) {  // in the ring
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
                // The asm reads the word at +0x40 (flags40 and flags88); the mask covers flags40
                // 0x0208 only (in the ring, down).
                if ((((u32)o->flags40 << 16 | o->flags88) & 0x02080000) == 0x02080000 &&
                    (mem_u32(w->attrs + 0x34) & 0x4000) && (u8)corner_free(w)) {
                    weapon_release(g_cur_wrestler);  // drop any weapon
                    wrestler_set_state_now(g_cur_wrestler, state::AerialAttackAtDownedOpponent);
                    return 1;
                }
            }
        }
        if ((s16)g_cur_in_byte == 0)  // lh
            goto apron;
        {
            Wrestler *w = g_cur_wrestler;
            if ((g_cur_buttons & btn::DPad) != mem_u16(0x8014F250 + 2 * w->dir))
                goto apron;
            if (!(u8)corner_free(w))
                goto apron;
            if (g_cur_wrestler->flags_e9 & flags_e9::RingsideAlly)  // ? No Mercy RingsideAlly
                goto apron;
            weapon_release(g_cur_wrestler);  // drop any weapon
            wrestler_set_state_now(g_cur_wrestler, state::CornerTaunt);
            return 1;
        }
    }
apron:
    if (!(g_cur_wrestler->flags40 & flags40::OnApron))  // on the apron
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
        w->flags8a &= (u16)~flags8a::CounterClockwise;
        u16 corner = (u16)g_cur_wrestler->ring_zone;  // lhu
        if ((s16)side_input_check(g_cur_wrestler, walk_bits) == 1) {  // No Mercy side_input_check
            corner = (u16)((corner - 1) & 3);
            g_cur_wrestler->flags8a |= flags8a::CounterClockwise;  // counter-clockwise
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
// - flags8a 0x08 is cleared before the pair call.
s32 input_stir(Wrestler *w, Wrestler *opp, u16 held) {
    u16 grab_buttons = held;
    if (!(held & btn::A)) {
        if (!(held & btn::CLeft))
            return 0;
        if (!(held & btn::DPad))
            return 0;
    }
    u16 opp_flags = opp->flags40;
    if (opp_flags & flags40::Busy)  // ? busy
        return 0;
    if (!(opp_flags & flags40::Down))  // ? down
        return 0;
    if (!(w->flags40 & opp_flags & (flags40::InRing | flags40::OnFloor)))  // ring / floor
        return 0;
    if (!(u8)running_ground_attack_check(w, opp, 100.0f, nullptr, 0))
        return 0;
    if (w->flags_e9 & flags_e9::RingsideAlly) {  // ? No Mercy RingsideAlly
        if (!(held & btn::CLeft))
            return 0;
        grab_buttons = held & (u16)~btn::A;  // A dropped
    }
    w->flags8a &= (u16)~flags8a::FromCrouch;
    wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, opp, state::GroundGrappleDefender);
    w->ground_side = 0;
    if (!(grab_buttons & btn::A))
        w->ground_side = 0x20;
    if ((grab_buttons & (btn::A | btn::B)) == (btn::A | btn::B) && (w->flags_ee & flags_ee::FinisherMode))  // A+B, finisher mode
        w->ground_side |= 0x10;
    return 1;
}

// N64 0x8014A364: L held from standing (each success drops any weapon through 0x8014BC98 first).
// No Mercy: input_l (0x8013EB58). No weapon-drop or apron-dodge branch; the trait mask is attrs +0x30
// 0x380000 and the runner test the opponent's +0x40 0x800; the cover is open in the ring or with
// g_match_rules 0x100, and with attrs +0x30 bit 0x2000 is the pair 0x60 / 0x61 instead.
// - attrs +0x30 & 0x380000, both in the ring, the opponent running (+0x40 0x800) and not within
//   113..1935 of the angle to him (ctx +0x38): 0x1D.
// - The opponent dazed (0x35), sharing ring / floor, within 85 (ctx +0x30): the pair 0x9B / 0x9C.
// - In the ring or with g_match_rules 0x100, not flags_e9 0x03, sharing ring / floor, the opponent
//   down (+0x40 0x200) and not busy (0x01), in reach (100): flags8a 0x08 cleared, the pair
//   0x60 / 0x61 with attrs +0x30 0x2000, else the cover 0x45 / 0x46.
// - Both in the ring, the opponent corner-slumped (frame_flags 0x01, not 0x02) within 120: the
//   pair 0x3F / 0x40.
// - Both in the ring, the opponent frame_flags 0x08 within 120: the pair 0x43 / 0x44.
// - In the ring / on the floor, not flags_e9 0x01: the evade 0x76.
s32 input_l(u32 ctx) {
    if (!(g_cur_buttons & btn::L))
        return 0;
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    if ((mem_u32(w->attrs + 0x30) & 0x380000) && (w->flags40 & o->flags40 & flags40::InRing) && (o->flags40 & flags40::Running)) {
        s32 diff = abs_i(angle_diff(o->facing, mem_s32(ctx + 0x38)));  // ctx +0x38: the angle to the opponent
        if ((u32)(diff - 113) >= 1823) {
            weapon_release(w);  // drop any weapon
            wrestler_set_state_now(w, state::DuckingRunner);
            return 1;
        }
    }
    if (o->state == state::Dazed && (w->flags40 & o->flags40 & (flags40::InRing | flags40::OnFloor)) &&
        (f64)mem_f32(ctx + 0x30) < 85.0) {  // ctx +0x30: the distance to the opponent
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::SpinDazedOpponentAttacker, o, state::SpinDazedOpponentDefender);
        return 1;
    }
    if (((g_match_rules & match_rules::FallsCountAnywhere) || (w->flags40 & flags40::InRing)) && !(w->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn)) &&
        (w->flags40 & o->flags40 & (flags40::InRing | flags40::OnFloor)) && (o->flags40 & flags40::Down) && !(o->flags40 & flags40::Busy) &&
        (u8)running_ground_attack_check(w, o, 100.0f, nullptr, 0)) {
        w->flags8a &= (u16)~flags8a::FromCrouch;
        weapon_release(w);
        if (mem_u32(w->attrs + 0x30) & 0x2000)
            wrestler_pair_set_state_move(w, state::MountFromSideAttacker, o, state::MountFromSideDefender);
        else
            wrestler_pair_set_state_move(w, state::CoverFromStanding, o, state::PinStartDefender);
        return 1;
    }
    if ((o->frame_flags & frame_flags::CornerSlumped) && !(o->frame_flags & frame_flags::CornerSlumpRising) && (w->flags40 & o->flags40 & flags40::InRing) &&
        (f64)mem_f32(ctx + 0x30) < 120.0) {
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::CornerPlaceOnTopAttacker, o, state::CornerPlaceOnTopDefender);
        return 1;
    }
    if ((o->frame_flags & frame_flags::HeldUpsideDown) && (w->flags40 & o->flags40 & flags40::InRing) && (f64)mem_f32(ctx + 0x30) < 120.0) {
        weapon_release(w);
        wrestler_pair_set_state_move(w, state::YankDownAttacker, o, state::YankDownDefender);
        return 1;
    }
    if (!(w->flags40 & (flags40::InRing | flags40::OnFloor)))
        return 0;
    if (w->flags_e9 & flags_e9::RingsideAlly)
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
// No Mercy: input_apron_dpad (0x8013D8BC). Not the same function: No Mercy's walks the apron into a
// corner; this one is the crowd weapon grab input (the pairing is wrong).
// - Never when the bits have both 0x2000 and 0x0800.
// - C-up pressed while standing (state 0x01) with the d-pad's direction among the bits and held, or
//   C-up held while running (0x03) with the d-pad's direction among the bits.
// - Then dir from the bits (dpad_to_side, with 0x2000 added on sides 1 / 3 when the bits have 0x2000)
//   and the grab.
s32 input_weapon_grab(u32 ctx, u16 wall_bits) {
    (void)ctx;  // the context block: self +0x08, buttons +0x1C, pressed +0x1E
    Wrestler *w = g_cur_wrestler;
    if (!(w->flags40 & flags40::OnFloor))  // on the floor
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
        if (g_cur_wrestler->flags40 & flags40::OnApron)  // on the apron
            wrestler_set_anim(g_cur_wrestler, 5649, 0);
        else
            wrestler_set_anim(g_cur_wrestler, 5648, 0);
        w = g_cur_wrestler;
        if (w->bonus_flags & bonus_flags::RegionBrokenInHold)  // ? No Mercy's bonus_flags (+0xF3) by votes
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
// - The elimination check sets end_flags 0x200 (no sound) and its loop stops at a wrestler in state 169.
// - A new over-ring-rules (g_match_rules 0x04) branch goes to 137; no weapon_release.
// - The off-apron path stores ring_zone in +0x6A and goes to 121.
// - The over-the-top branch sets location 0x01.
// - walk_move on the cage wall (flags40 0x80).
// - The d-pad bits are tested only while still in state 1, with input_apron_dpad first, and
//   input_weapon_grab takes the walk's high half; the input chains differ.
// This game, in order:
// - flags8a 0x100.
// - Match over (0x8016ED2A 0x40): the end poses or the walk, then return.
// - end_flags 0x01 sets 0x02; opponent_switch_nearest (No Mercy opponent_switch_nearest).
// - Out (end_flags 0x01): 154 in the ring, off the apron on the apron.
// - flags_f1 0x10: clear it; if every other wrestler is out on the floor, end_flags 0x200 and return.
// - stand_flags_update: 150; the over-ring rule: 137; ringside ally / run-in not legal: 170 or off the apron.
// - flags_f1 0x01 clears the inputs; the over-the-top rule on the floor: flags40 0x01, end_flags 0x10.
// - Clears +0x41C, down_count, run_timer, run_counter; turns to the opponent; regen; the walk.
// - Still standing: the d-pad inputs, input_weapon_grab, then the button inputs (cage wall or not).
void state_01_standing() {
    Wrestler *w = g_cur_wrestler;
    w->flags8a |= flags8a::HeadLook;
    if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) {  // the match is over (No Mercy g_match_flags[1] MatchOver)
        if (w->end_flags & end_flags::WonFall) {  // won (No Mercy end_flags WonFall)
            if (w->flags40 & flags40::InRing)  // in the ring
                wrestler_set_state_now(w, state::Taunt);  // the post-match pose
            if (w->flags40 & flags40::OnApron) {  // on the apron
                w->dir = w->ring_zone;  // ? lhu +0x68 -> sh +0x6A (No Mercy stores zone_info here)
                wrestler_set_state_now(w, state::ClimbOnto);
            }
            if (w->flags40 & flags40::OnFloor) {  // on the floor
                if ((g_match_rules & match_rules::FallsCountAnywhere) || (g_match_type & match_type::Cage))
                    wrestler_set_state_now(w, state::Taunt);
                else
                    wrestler_set_state_now(w, state::WalkToClimb);
            }
            return;
        }
        u16 place = w->flags40;
        if (place & (flags40::InRing | flags40::OnApron | flags40::OnFloor)) {  // ring / apron / floor
            if (place & (flags40::InRing | flags40::OnFloor))  // ring / floor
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
        if (w->flags40 & flags40::InRing) {
            wrestler_set_state_now(w, state::LeaveAfterFall);
            return;
        }
        if (w->flags40 & flags40::OnApron)
            goto off_apron;
    }
    if (w->flags_f1 & flags_f1::EliminationEntry) {
        // An elimination entry: is every other wrestler out on the floor?
        w->flags_f1 = (u8)(w->flags_f1 & (u8)~flags_f1::EliminationEntry);
        s16 i;
        for (i = 0; i < 4; i++) {
            if (i == w->slot)
                continue;
            Wrestler *o = &g_wrestlers[i];
            if (!(o->flags40 & flags40::OnFloor) || !(o->end_flags & end_flags::Out) || (o->flags_f1 & flags_f1::NextEntrantPending) || o->state == state::RunIn)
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
    if ((g_match_rules & match_rules::InRingOnly) && (w->flags40 & flags40::OnFloor)) {
        if (((g_match_type & match_type::Singles) && (w->flags_e9 & flags_e9::Legal)) || (g_match_type & (match_type::TripleThreat | match_type::Tag))) {
            wrestler_set_state_now(w, state::WalkToClimb);
            return;
        }
    }
    if ((w->flags_e9 & (flags_e9::RingsideAlly | flags_e9::RunIn)) && !(u8)illegal_check(w)) {
        if (w->flags40 & flags40::InRing) {
            wrestler_set_state_now(w, state::IllegalManLeave);
            return;
        }
        if (w->flags40 & flags40::OnApron)
            goto off_apron;
    }
    if (w->flags_f1 & flags_f1::NextEntrantPending) {
        g_cur_buttons = 0;
        g_cur_pressed = 0;
        g_cur_in_byte = 0;
    }
    if ((g_match_rules & match_rules::OverTheTop) && (w->flags40 & flags40::OnFloor) && !(w->end_flags & end_flags::Out)) {
        // Over the top: on the floor and not out yet.
        w->flags40 |= flags40::Busy;
        w->end_flags |= end_flags::OverTheTop;
        g_cur_buttons = 0;
        g_cur_pressed = 0;
        g_cur_in_byte = 0;
    }
    {
        u16 place = w->flags40;
        w->runner_slot = -1;  // ? No Mercy's runner_slot
        w->down_count = 0;
        w->run_timer = 0;
        w->run_counter = -1;
        if (place & (flags40::InRing | flags40::OnFloor))  // ring / floor
            wrestler_turn_toward(w, mem_s32(A_CUR_OPP_ANGLE), 341, 512);  // context block +0x38: the facing to the opponent
    }
    health_regen(w, 1);
    spirit_update(w, g_cur_opponent, 1);  // ? the second argument is the opponent's record (read at +0x40 in mode 1)
    tag_reach_flags_update(w);
    u32 walk;
    u16 dpad;
    if (w->flags40 & flags40::CageWall)  // on the cage wall
        walk = walk_move(A_CUR_SLOT, g_cur_buttons);
    else
        // ? the original also passes a3 = the word at 0x80158920 (context block +0x30), which walk_step does not read
        walk = walk_step(A_CUR_SLOT, g_cur_buttons, 0);
    if (w->state != state::Standing)  // the walk changed the state
        return;
    dpad = (u16)walk;
    w->dpad_held = walk;  // ? No Mercy's dpad_held
    if (dpad) {
        if ((u8)input_apron_dpad(w, g_cur_buttons, g_cur_pressed, dpad, 1))  // the fifth (stack) argument: the state, 1
            return;
        if ((u8)input_climb_turnbuckle(A_CUR_SLOT, dpad))
            return;
        if ((u8)input_apron_moves(A_CUR_SLOT, dpad))
            return;
        if ((u8)input_c_up(A_CUR_SLOT, dpad))
            return;
        if ((u8)cage_climb_check(A_CUR_SLOT, dpad))
            return;
    }
    if ((u16)(walk >> 16)) {
        if ((u8)input_weapon_grab(A_CUR_SLOT, (u16)(walk >> 16)))
            return;
    }
    if (g_cur_wrestler->flags40 & flags40::CageWall) {  // on the cage wall
        if ((u8)input_a(A_CUR_SLOT))
            return;
        if ((u8)input_cup_opponent(A_CUR_SLOT))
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
        if ((u8)input_cup_opponent(A_CUR_SLOT))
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
// - The crouch (step 7) is not taken with flags_e9 0x01.
// - spirit_update(w, 5) is replaced by flags_ee 0x02 (cleared, 0x04 set).
// - With flags_e9 0x01 off the apron a generic move 80 and animation 6461 + attribute / flags_ee bits.
// - stats_slot_count calls; no state_counter 0x04 / aux_timer / move_anim2 bookkeeping and no
//   animation + 1 second part.
// - Step 1 ends with apply_damage, taunt_stir_check(w, o), taunt_finisher_upgrade and apron_line_snap
//   (state 1 with 5684, or state 1 at once).
// - Step 3 ends on move_event(ctx, 0) and does not change state.
// - The post-match countdown has no state_counter test; the crouch is 5999 with flags40 0x01.
// This game, by step:
// - Step 0: flags8c 0x80 off; the stick angle kept per slot (0x801588E0) as a side; after the match
//   step 4 (0x8016ED2A 0x20); in the ring with the stick down step 7; else the taunt move and its
//   animation (speed 3), stats_slot_count 0, step 1.
// - Step 1: flags8a 0x800 on the apron; a stick swing of 1537+ in the first 7 frames switches the move;
//   the inputs (apron_line_snap after run / R / cup / L / C-left); the slide and bounds; at its end the
//   exchange and back to standing.
// - Steps 2 / 3: move 231 (speed 1); its inputs, slide and bounds; on the move's event the exchange.
// - Steps 4-6: the post-match pose (move 235); count_timer 30 sets frame bit 0x04 for the winner; at its
//   end a 195 - length (or 15) countdown with anim_pick 7; at 0 with frame bit 0x100 the replay.
// - Steps 7 / 8: 5999 (flags40 0x01), then step 2.
void state_1B_taunt() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    s32 move;  // s2
    s32 anim;  // s1
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0: {
        w->flags8c &= (u16)~flags8c::TauntDone;
        s32 angle = vec_xz_angle((f32)g_cur_stick_x, (f32)g_cur_stick_y);
        mem_w32(0x801588E0 + 4 * (s32)g_cur_slot, (u32)angle);  // the stick angle at the start, per slot (No Mercy 0x801590C0)
        s32 side = angle_to_side(mem_s32(0x801588E0 + 4 * (s32)g_cur_slot));
        if (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver) {  // the match is over
            weapon_release(w);  // No Mercy weapon_release
            w->state_step = 4;
            mem_w8((A_MATCH_FLAGS + 0x1), (u8)(mem_u8((A_MATCH_FLAGS + 0x1)) | match_flags1::PostMatchPose));  // No Mercy match_flags1 PostMatchPose
            return;
        }
        if (!(w->flags40 & flags40::OnApron) && !(w->flags_e9 & flags_e9::RingsideAlly) && (s16)side == ring_side::Near) {
            w->state_step = 7;  // the crouch
            return;
        }
        u8 mode_flags = w->flags_ee;
        if (mode_flags & flags_ee::Special) {
            w->flags_ee = (u8)((mode_flags & (u8)~flags_ee::Special) | flags_ee::FinisherMode);
            w->state_counter |= 0x3;
            if (w->flags40 & flags40::OnApron)
                wrestler_start_move(w, g_cur_slot, 234);
            else
                wrestler_start_move(w, g_cur_slot, 230);
            anim = anim_style(w, 0);
            wrestler_set_anim(w, (s16)anim, 3);
            stats_slot_count(w, 63);
            taunt_hold_opponent(A_CUR_SLOT);  // the context block at 0x801588F0
            o->down_count = 0;
            w->state_step = (s16)(w->state_step + 1);
            return;
        }
        move = 0;  // unset in the original on the flags_e9 0x01 path; read only when flags_e9 0x01 is clear on the
                   // re-read, and wrestler_set_generic_move (the only call between) does not write +0x50, so never read there
        if (mode_flags & flags_ee::FinisherMode) {  // finisher mode
            move = (w->flags40 & flags40::OnApron) ? 234 : 230;
            wrestler_start_move(w, g_cur_slot, (s16)move);
            anim = anim_style(w, 0);
        } else if (w->flags_e9 & flags_e9::RingsideAlly) {
            if (w->flags40 & flags40::OnApron) {
                wrestler_start_move(w, g_cur_slot, 234);
                anim = anim_style(w, 0);
            } else {
                // The attribute record's +0x30 bit 0x200, the partner's flags_ee 0x20 (unless its opponent's
                // flags_ee 0x20 is set too) pick one of 6461-6464.
                Wrestler *partner = g_cur_partner;
                anim = (s32)((mem_u32(w->attrs + 0x30) >> 8) & 0x2);
                if (partner->flags_ee & flags_ee::HitFlash)
                    anim |= 0x1;
                s8 partner_opp_slot = partner->opponent;
                if ((u32)partner_opp_slot >= 4) WM_UNDECOMPILED("state_1B_taunt: partner's opponent slot out of range");  // the original does not check
                if (g_wrestlers[partner_opp_slot].flags_ee & flags_ee::HitFlash)
                    anim &= 0x2;
                anim += 6461;
                wrestler_set_generic_move(w, 80);  // generic move 80
            }
        } else {
            if (w->flags40 & flags40::OnApron)
                move = 234;
            else if ((s16)side == ring_side::Right)
                move = 229;
            else if ((s16)side == ring_side::Left)
                move = 228;
            else
                move = 227;
            wrestler_start_move(w, g_cur_slot, (s16)move);
            anim = anim_style(w, 0);
        }
        if (!(w->flags40 & flags40::OnApron)) {
            // A tag partner taunting the same move within 10 frames: a double taunt.
            Wrestler *partner = g_cur_partner;
            if (w->slot != partner->slot && !(partner->flags_e9 & flags_e9::RingsideAlly) && partner->state == state::Taunt &&
                partner->anim_frame < 10) {
                if (w->flags_e9 & flags_e9::RingsideAlly) {
                    wrestler_start_move(w, w->slot, 227);
                    anim = anim_style(w, 0);
                } else if (partner->move_num == (s16)move) {
                    wrestler_start_move(w, w->partner, partner->move_num);
                    anim = anim_style(w, 0);
                }
            }
        }
        wrestler_set_anim(w, (s16)anim, 3);
        stats_slot_count(w, 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
        if (w->flags40 & flags40::OnApron)
            w->flags8a |= flags8a::ApronLine;
        if (!(o->flags_e9 & flags_e9::RingsideAlly) && !(w->state_counter & 0x1) && !(w->flags40 & flags40::OnApron) && w->anim_frame < 7 &&
            (s16)g_cur_in_byte != 0) {
            // Swinging the stick away from where the taunt started switches the taunt.
            s32 angle = vec_xz_angle((f32)g_cur_stick_x, (f32)g_cur_stick_y);
            if (abs_i(angle_diff(mem_s32(0x801588E0 + 4 * (s32)g_cur_slot), angle)) >= 1537) {
                if (o->flags_ee & flags_ee::FinisherMode) {
                    move = 230;
                } else {
                    s32 roll = rand_pool_next() & 3;
                    move = roll;
                    if (roll == 3)
                        move = 4;
                    move += 227;
                }
                wrestler_start_move(w, o->slot, (s16)move);
                wrestler_set_anim(w, anim_style(w, 0), 3);
                w->state_counter |= 0x1;
            }
        }
        if ((u8)input_run(A_CUR_SLOT) || (u8)input_r(A_CUR_SLOT)) {
            apron_line_snap(w);  // No Mercy apron_line_snap
            return;
        }
        if ((u8)input_a(A_CUR_SLOT))
            return;
        if ((u8)input_cup_opponent(A_CUR_SLOT) || (u8)input_l(A_CUR_SLOT) || (u8)input_c_left_held(A_CUR_SLOT)) {
            apron_line_snap(w);  // No Mercy apron_line_snap
            return;
        }
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        w->flags8c |= flags8c::TauntDone;
        if (!(w->flags40 & flags40::OnFloor) || (o->flags40 & flags40::OnFloor))  // not from the floor at an opponent off it
            apply_damage(w, w, o);
        taunt_stir_check(w, o);
        anim_end_apply(w);
        if (!(w->state_counter & 0x2))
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
        wrestler_set_anim(w, anim_style(w, 0), 1);
        stats_slot_count(w, 0);
        u8 mode_flags = w->flags_ee;
        if (mode_flags & flags_ee::Special) {
            w->flags_ee = (u8)((mode_flags & (u8)~flags_ee::Special) | flags_ee::FinisherMode);
            w->state_counter |= 0x3;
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
        if ((u8)input_cup_opponent(A_CUR_SLOT))
            return;
        if ((u8)input_l(A_CUR_SLOT))
            return;
        if ((u8)input_c_left_held(A_CUR_SLOT))
            return;
        wrestler_slide(w, 4.0f);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (!(u8)move_event(A_CUR_SLOT, 0))
            return;
        w->flags8c |= flags8c::TauntDone;
        if (!(w->flags40 & flags40::OnFloor) || (o->flags40 & flags40::OnFloor))  // not from the floor at an opponent off it
            apply_damage(w, w, o);
        stats_count_landed(w);
        taunt_stir_check(w, o);
        return;
    case 4:
        wrestler_start_move(w, w->slot, 235);  // the post-match pose
        wrestler_set_anim(w, anim_style(w, 0), 3);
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
        w->flags40 |= flags40::Busy;
        wrestler_set_anim(w, 5999, 3);  // the crouch
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 8:
        w->flags40 |= flags40::Busy;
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
// and stats_count_landed; at the move's event (0x2000) flags8c 0x80.
// No Mercy: state_1C_corner_taunt (0x800E7380).
// - flags40 0x01 where No Mercy sets flags80 Busy.
// - stats_count(w, 0) and stats_count_landed(w) where No Mercy has spirit_update(w, 5) and
//   taunt_hold_opponent(ctx).
// - move_event's event is 0x2000 (No Mercy 0); no hit_move_copy / spirit_exchange at the event.
void state_1C_corner_taunt() {
    g_cur_wrestler->flags40 |= flags40::Busy;
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        w->flags8c &= (u16)~flags8c::TauntDone;
        wrestler_start_move(g_cur_wrestler, g_cur_wrestler->slot, 232);
        g_cur_wrestler->flags8a &= (u16)~flags8a::FaceDown;
        wrestler_set_anim(g_cur_wrestler, anim_style(g_cur_wrestler, 0), 2);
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
        g_cur_wrestler->flags8c |= flags8c::TauntDone;
}

// N64 0x800F3A08: state 0x79, dropping down off the apron: the handler only passes the context block
// (0x801588F0) to its worker state_79_drop_down_body.
// No Mercy: state_6E_drop_down (0x8011E748). The body is not here: No Mercy's handler is the worker
// itself; here it is state_79_drop_down_body (0x8012BEF4, not in this group), taking the context block's address.
void state_79_drop_down() {
    state_79_drop_down_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3A28: state 0x7A, climbing onto the apron / into the ring: the handler only passes the
// context block (0x801588F0) to its worker state_7A_climb_onto_body.
// No Mercy: state_6F_climb_onto (0x8011EBC0). The body is not here: No Mercy's handler is the worker
// itself; here it is state_7A_climb_onto_body (0x8012C270, not in this group), taking the context block's address.
void state_7A_climb_onto() {
    state_7A_climb_onto_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x80149F5C: A held from standing / the taunt. Returns 1 when it acted.
// No Mercy: input_a (0x8013E798).
// - No weapon branch (No Mercy's BigWeaponDrop with flags_ef 0x01).
// - A successful input_stir is followed by weapon_release(self) (No Mercy weapon_release).
// - A new apron branch (flags40 0x10 with attribute +0x30 bit 0x04) calls apron_strike_start(ctx).
// Steps:
// - Clears flags8a 0x80.
// - On the cage wall (flags40 0x80): A gives 185.
// - Else input_stir (then weapon_release).
// - Then with A held: from the taunt (27) flags8a 0x80; on the apron with the attribute record's +0x30 bit 0x04
//   apron_strike_start; else the grapple attempt 83.
s32 input_a(u32 ctx) {
    (void)ctx;  // the context block: self +0x08, opponent +0x0C, buttons +0x1C
    g_cur_wrestler->flags8a &= (u16)~flags8a::FromTaunt;
    Wrestler *w = g_cur_wrestler;
    if ((w->flags40 & flags40::CageWall) && (g_cur_buttons & btn::A)) {  // on the cage wall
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
        w->flags8a |= flags8a::FromTaunt;
    w = g_cur_wrestler;
    if ((w->flags40 & flags40::OnApron) && (mem_u32(w->attrs + 0x30) & 0x4)) {  // on the apron, with the attribute bit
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

}  // namespace wm2000
